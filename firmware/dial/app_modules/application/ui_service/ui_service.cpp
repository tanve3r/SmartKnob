/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (UIS) UI Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    UI Service source file
 */

#include "ui_service.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "command_service.h"
#include "esp_timer.h"
#include "fan_controller_service.h"
#include "room_pod.h"
#include "screen.h"
#include "wifi_service.h"

enum class Screen : uint8_t { Home, Menu, FanType, Learn, Learning, Pairing, Info };

static const char *const MenuItems[] = {"Fan type", "Learn remote", "Pair room pod", "Phone / Wi-Fi",
                                        "Setup hotspot", "Back"};
static constexpr int MenuCount = 6;
static const char *const FanTypeNames[] = {"Normal fan", "IR remote", "433 MHz remote", "Atomberg Wi-Fi"};
static constexpr int Cx = 120;

static Screen current = Screen::Home;
static int selection = 0;
static int learnKey = 0;
static uint32_t activeAt = 0;
static uint32_t drawnAt = 0;
static bool dimmed = false;

static uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

static void text(const char *s, int y, const lgfx::IFont *font, int color) {
  M5Canvas &canvas = screenCanvas();
  canvas.setFont(font);
  canvas.setTextColor(static_cast<uint16_t>(color));
  canvas.drawString(s, Cx, y);
}

static int airColor(knob::Air state) {
  switch (state) {
    case knob::Air::Good: return TFT_GREEN;
    case knob::Air::Stuffy: return TFT_YELLOW;
    case knob::Air::Poor: return TFT_ORANGE;
    case knob::Air::Dangerous: return TFT_RED;
    default: return TFT_DARKGREY;
  }
}

static bool isRemote(knob::FanType type) {
  return type == knob::FanType::IrRemote || type == knob::FanType::RfRemote;
}

static void drawHome() {
  M5Canvas &canvas = screenCanvas();
  const ControllerState c = controllerState();
  const RoomPod &pod = roomPod();
  char line[32];

  if (c.alarm && (nowMs() / 700) % 2 == 0) {
    canvas.fillScreen(c.air == knob::Air::Dangerous ? TFT_RED : TFT_ORANGE);
    text("OPEN THE", 70, &fonts::FreeSansBold18pt7b, TFT_BLACK);
    text("WINDOWS", 108, &fonts::FreeSansBold18pt7b, TFT_BLACK);
    snprintf(line, sizeof(line), "CO2 %u ppm", c.co2);
    text(line, 148, &fonts::FreeSans12pt7b, TFT_BLACK);
    text("press to snooze", 188, &fonts::FreeSans9pt7b, TFT_BLACK);
    return;
  }

  // Speed ring: one segment per step, from lower left to lower right.
  const float span = 270.0f / c.levels;
  for (int i = 0; i < c.levels; i++) {
    const float start = 135 + i * span + 2;
    canvas.fillArc(Cx, Cx, 118, 104, start, start + span - 4, static_cast<uint16_t>(i < c.level ? TFT_CYAN : 0x2104));
  }

  if (c.mode == FanMode::Auto) {
    snprintf(line, sizeof(line), "AUTO %.1fC", c.target);
    text(line, 48, &fonts::FreeSansBold9pt7b, TFT_GREEN);
  } else {
    text(c.mode == FanMode::Schedule ? "SCHEDULE" : "MANUAL", 48, &fonts::FreeSansBold9pt7b,
         c.mode == FanMode::Schedule ? TFT_GREEN : TFT_LIGHTGREY);
  }
  if (pod.online && !isnan(pod.tempC)) {
    snprintf(line, sizeof(line), "%.1f", pod.tempC);
    text(line, 100, &fonts::FreeSansBold24pt7b, TFT_WHITE);
    snprintf(line, sizeof(line), "C  %.0f%% RH", pod.humidity);
    text(line, 136, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  } else {
    text("--.-", 100, &fonts::FreeSansBold24pt7b, TFT_WHITE);
    text("room pod offline", 136, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  }
  if (c.air == knob::Air::NoData) {
    text("CO2 --", 166, &fonts::FreeSansBold12pt7b, TFT_DARKGREY);
  } else {
    snprintf(line, sizeof(line), "CO2 %u", c.co2);
    text(line, 166, &fonts::FreeSansBold12pt7b, airColor(c.air));
  }
  if (c.waiting) {
    text(c.fanType == knob::FanType::AtombergWifi ? "waiting for fan" : "waiting for pod", 196,
         &fonts::FreeSansBold9pt7b, TFT_YELLOW);
  } else if (isRemote(c.fanType) && pod.reported && pod.learnedMask == 0) {
    text("learn remote first", 196, &fonts::FreeSansBold9pt7b, TFT_YELLOW);
  } else {
    if (c.level) snprintf(line, sizeof(line), "SPEED %d/%d", c.level, c.levels);
    else snprintf(line, sizeof(line), "OFF");
    text(line, 196, &fonts::FreeSansBold9pt7b, TFT_CYAN);
  }
}

static void drawList(const char *title, int count, const char *(*label)(int)) {
  text(title, 34, &fonts::FreeSansBold9pt7b, TFT_CYAN);
  for (int row = -2; row <= 2; row++) {
    const int index = selection + row;
    if (index < 0 || index >= count) continue;
    text(label(index), 120 + row * 30, row ? &fonts::FreeSans9pt7b : &fonts::FreeSansBold12pt7b,
         row ? TFT_DARKGREY : TFT_WHITE);
  }
}

static const char *menuLabel(int i) { return MenuItems[i]; }
static const char *fanLabel(int i) { return FanTypeNames[i]; }
static const char *keyLabel(int i) {
  static char label[24];
  if (i >= knob::KeyCount) return "Back";
  snprintf(label, sizeof(label), "%s%s", knob::keyName(i), (roomPod().learnedMask & (1u << i)) ? " *" : "");
  return label;
}

static void drawInfo() {
  const bool hotspot = wifiServiceHotspot();
  const WifiInfo w = wifiServiceInfo();
  const char *address = w.state == WifiState::Connected ? w.ip : "not connected";
  text(hotspot ? "Join hotspot:" : "Web page:", 40, &fonts::FreeSans9pt7b, TFT_CYAN);
  text(hotspot ? commandServiceDeviceName() : address, 66, &fonts::FreeSansBold9pt7b, TFT_WHITE);
  if (hotspot) text("then open 192.168.4.1", 88, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  text("user: admin", 118, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  text("password:", 138, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  text(commandServiceWebPassword(), 162, &fonts::FreeMonoBold12pt7b, TFT_YELLOW);
  text("Bluetooth:", 190, &fonts::FreeSans9pt7b, TFT_CYAN);
  text(commandServiceDeviceName(), 210, &fonts::FreeSans9pt7b, TFT_WHITE);
}

static bool drawProgress() {
  int percent = commandServiceKnobUpdate();
  const char *what = "Updating knob";
  if (percent < 0) {
    const PodUpdateState pod = roomPodUpdate();
    if (pod.state != PodUpdate::Sending || !pod.size) return false;
    percent = static_cast<int>(pod.sent * 100ULL / pod.size);
    what = "Updating pod";
  }
  char line[8];
  snprintf(line, sizeof(line), "%d%%", percent);
  screenCanvas().fillArc(Cx, Cx, 118, 104, 270, 270 + percent * 3.6f, static_cast<uint16_t>(TFT_GREEN));
  text(what, 90, &fonts::FreeSans12pt7b, TFT_CYAN);
  text(line, 135, &fonts::FreeSansBold24pt7b, TFT_WHITE);
  text("keep power on", 175, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  return true;
}

static void draw() {
  screenCanvas().fillScreen(TFT_BLACK);
  uint32_t passkey;
  if (commandServicePasskey(passkey)) {
    char code[8];
    snprintf(code, sizeof(code), "%06lu", static_cast<unsigned long>(passkey % 1000000));
    text("Bluetooth code", 80, &fonts::FreeSans12pt7b, TFT_CYAN);
    text(code, 130, &fonts::FreeSansBold24pt7b, TFT_WHITE);
  } else if (!drawProgress()) {
    switch (current) {
      case Screen::Home: drawHome(); break;
      case Screen::Menu: drawList("MENU", MenuCount, menuLabel); break;
      case Screen::FanType: drawList("FAN TYPE", 4, fanLabel); break;
      case Screen::Learn: drawList("LEARN REMOTE", knob::KeyCount + 1, keyLabel); break;
      case Screen::Learning: {
        const int status = roomPodLearnStatus();
        text(knob::keyName(learnKey), 80, &fonts::FreeSansBold18pt7b, TFT_WHITE);
        text(status < 0 ? "Point the remote at" : status ? "Learned!" : "Not learned", 130, &fonts::FreeSans12pt7b,
             status == 0 ? TFT_RED : TFT_GREEN);
        text(status < 0 ? "the pod and press" : "press to continue", 158, &fonts::FreeSans12pt7b, TFT_LIGHTGREY);
        break;
      }
      case Screen::Pairing:
        text(roomPodPairing() ? "Hold pod BOOT" : (roomPod().paired ? "Pod paired" : "No pod found"), 100,
             &fonts::FreeSans12pt7b, TFT_WHITE);
        text(roomPodPairing() ? "button for 3 s" : "press to continue", 132, &fonts::FreeSans12pt7b, TFT_LIGHTGREY);
        break;
      case Screen::Info: drawInfo(); break;
    }
  }
  screenShow();
}

static void open(Screen next, int selected = 0) {
  current = next;
  selection = selected;
}

static int limit(int value, int max) { return value < 0 ? 0 : (value > max ? max : value); }

static void rotate(int steps) {
  const ControllerState c = controllerState();
  switch (current) {
    case Screen::Home:
      if (c.mode == FanMode::Auto) controllerSetTarget(c.target + 0.5f * steps);
      else controllerSetLevel(c.level + steps);
      break;
    case Screen::Menu: selection = limit(selection + steps, MenuCount - 1); break;
    case Screen::FanType: selection = limit(selection + steps, 3); break;
    case Screen::Learn: selection = limit(selection + steps, knob::KeyCount); break;
    default: break;
  }
}

static void click() {
  const ControllerState c = controllerState();
  switch (current) {
    case Screen::Home:
      if (c.alarm) controllerSnooze();
      else controllerSetMode(c.mode == FanMode::Manual ? FanMode::Auto : FanMode::Manual);
      break;
    case Screen::Menu:
      if (selection == 0) {
        open(Screen::FanType, static_cast<int>(c.fanType));
      } else if (selection == 1) {
        if (isRemote(c.fanType)) open(Screen::Learn);
        else open(Screen::FanType, static_cast<int>(c.fanType));
      } else if (selection == 2) {
        roomPodStartPairing();
        open(Screen::Pairing);
      } else if (selection == 3) {
        open(Screen::Info);
      } else if (selection == 4) {
        commandServiceStartHotspot();
        open(Screen::Info);
      } else {
        open(Screen::Home);
      }
      break;
    case Screen::FanType:
      controllerSetFanType(static_cast<knob::FanType>(selection));
      open(Screen::Home);
      break;
    case Screen::Learn:
      if (selection >= knob::KeyCount) {
        open(Screen::Home);
      } else {
        learnKey = selection;
        roomPodLearn(learnKey, c.fanType == knob::FanType::RfRemote ? knob::Medium::Rf433 : knob::Medium::Infrared);
        open(Screen::Learning);
      }
      break;
    case Screen::Learning:
      if (roomPodLearnStatus() >= 0) open(Screen::Learn, learnKey);
      break;
    default: open(Screen::Home); break;
  }
}

void uiServiceInit() { activeAt = nowMs(); }

void uiServiceTick(const Input &input) {
  const uint32_t now = nowMs();
  if (input.turn) rotate(input.turn);
  if (input.click) click();
  if (input.hold) open(current == Screen::Home ? Screen::Menu : Screen::Home);
  const bool used = input.turn || input.click || input.hold;

  static bool alarmed = false;
  const bool alarm = controllerState().alarm;
  if (alarm && !alarmed) open(Screen::Home);
  alarmed = alarm;

  uint32_t passkey;
  if (used || alarm || commandServicePasskey(passkey) || commandServiceKnobUpdate() >= 0 || roomPodUpdating()) {
    activeAt = now;
  }
  const bool dim = now - activeAt > 30000;
  if (dim != dimmed) {
    dimmed = dim;
    screenDim(dim);
  }
  if (dim && current != Screen::Home) open(Screen::Home);

  if (used || now - drawnAt > 200) {
    drawnAt = now;
    draw();
  }
}
