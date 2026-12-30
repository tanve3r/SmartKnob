/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (AKN) Arduino Knob
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  ARDUINO_BACKUP
 *
 *  \brief    Arduino Knob source file
 */

// Round 240x240 screen, rotary ring and face button.
#include <M5Dial.h>

#include "app.h"

namespace {

enum class Screen : uint8_t { Home, Menu, FanType, Learn, Learning, Pairing, Info };

const char *const MenuItems[] = {"Fan type", "Learn remote", "Pair room pod", "Phone / Wi-Fi", "Setup hotspot",
                                 "Back"};
constexpr int MenuCount = 6;

M5Canvas canvas(&M5Dial.Display);
Screen screen = Screen::Home;
int selection = 0;
int learnKey = 0;
long encoderAt = 0;
uint32_t activeAt = 0;
uint32_t drawnAt = 0;
bool dimmed = false;

constexpr int Cx = 120;

void text(const String &s, int y, const lgfx::IFont *font, uint16_t color) {
  canvas.setFont(font);
  canvas.setTextColor(color);
  canvas.drawString(s, Cx, y);
}

uint16_t airColor(knob::Air state) {
  switch (state) {
    case knob::Air::Good: return TFT_GREEN;
    case knob::Air::Stuffy: return TFT_YELLOW;
    case knob::Air::Poor: return TFT_ORANGE;
    case knob::Air::Dangerous: return TFT_RED;
    default: return TFT_DARKGREY;
  }
}

bool alarmShowing() { return air.openWindows(millis()) && !air.snoozed(millis()); }

void drawHome() {
  const uint32_t now = millis();
  const knob::Air state = air.state(now);

  if (alarmShowing() && (now / 700) % 2 == 0) {
    canvas.fillScreen(state == knob::Air::Dangerous ? TFT_RED : TFT_ORANGE);
    text("OPEN THE", 70, &fonts::FreeSansBold18pt7b, TFT_BLACK);
    text("WINDOWS", 108, &fonts::FreeSansBold18pt7b, TFT_BLACK);
    text("CO2 " + String(air.co2()) + " ppm", 148, &fonts::FreeSans12pt7b, TFT_BLACK);
    text("press to snooze", 188, &fonts::FreeSans9pt7b, TFT_BLACK);
    return;
  }

  // Speed ring: one segment per step, from lower left to lower right.
  const int levels = fanLevels();
  const float span = 270.0f / levels;
  for (int i = 0; i < levels; i++) {
    const float start = 135 + i * span + 2;
    canvas.fillArc(Cx, Cx, 118, 104, start, start + span - 4, i < fanLevel() ? TFT_CYAN : 0x2104);
  }

  text(settings.autoMode ? "AUTO " + String(settings.targetC, 1) + "C" : String("MANUAL"), 48,
       &fonts::FreeSansBold9pt7b, settings.autoMode ? TFT_GREEN : TFT_LIGHTGREY);
  const bool haveTemp = podOnline() && !isnan(pod.tempC);
  text(haveTemp ? String(pod.tempC, 1) : String("--.-"), 100, &fonts::FreeSansBold24pt7b, TFT_WHITE);
  text(haveTemp ? "C  " + String(pod.humidity, 0) + "% RH" : String("room pod offline"), 136,
       &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  if (state == knob::Air::NoData) {
    text("CO2 --", 166, &fonts::FreeSansBold12pt7b, TFT_DARKGREY);
  } else {
    text("CO2 " + String(air.co2()), 166, &fonts::FreeSansBold12pt7b, airColor(state));
  }
  const bool unlearned = (settings.fanType == knob::FanType::IrRemote ||
                          settings.fanType == knob::FanType::RfRemote) && pod.learnedMask == 0;
  text(unlearned ? String("learn remote first")
                 : (fanLevel() ? "SPEED " + String(fanLevel()) + "/" + String(levels) : String("OFF")),
       196, &fonts::FreeSansBold9pt7b, unlearned ? TFT_YELLOW : TFT_CYAN);
}

void drawList(const char *title, int count, int selected, String (*label)(int)) {
  text(title, 34, &fonts::FreeSansBold9pt7b, TFT_CYAN);
  for (int row = -2; row <= 2; row++) {
    const int index = selected + row;
    if (index < 0 || index >= count) continue;
    text(label(index), 120 + row * 30, row ? &fonts::FreeSans9pt7b : &fonts::FreeSansBold12pt7b,
         row ? TFT_DARKGREY : TFT_WHITE);
  }
}

String menuLabel(int i) { return MenuItems[i]; }
String fanLabel(int i) { return fanTypeName(static_cast<knob::FanType>(i)); }
String keyLabel(int i) {
  if (i >= knob::KeyCount) return "Back";
  return String(knob::keyName(i)) + ((pod.learnedMask & (1u << i)) ? " *" : "");
}

void drawInfo() {
  text(netHotspot() ? "Join hotspot:" : "Web page:", 40, &fonts::FreeSans9pt7b, TFT_CYAN);
  text(netHotspot() ? deviceName() : netAddress(), 66, &fonts::FreeSansBold9pt7b, TFT_WHITE);
  if (netHotspot()) text("then open 192.168.4.1", 88, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  text("user: admin", 118, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  text("password:", 138, &fonts::FreeSans9pt7b, TFT_LIGHTGREY);
  text(settings.webPassword, 162, &fonts::FreeMonoBold12pt7b, TFT_YELLOW);
  text("Bluetooth:", 190, &fonts::FreeSans9pt7b, TFT_CYAN);
  text(deviceName(), 210, &fonts::FreeSans9pt7b, TFT_WHITE);
}

void draw() {
  canvas.fillScreen(TFT_BLACK);
  uint32_t passkey;
  if (blePasskey(passkey)) {
    char code[8];
    snprintf(code, sizeof(code), "%06lu", static_cast<unsigned long>(passkey));
    text("Bluetooth code", 80, &fonts::FreeSans12pt7b, TFT_CYAN);
    text(code, 130, &fonts::FreeSansBold24pt7b, TFT_WHITE);
  } else {
    switch (screen) {
      case Screen::Home: drawHome(); break;
      case Screen::Menu: drawList("MENU", MenuCount, selection, menuLabel); break;
      case Screen::FanType: drawList("FAN TYPE", 4, selection, fanLabel); break;
      case Screen::Learn: drawList("LEARN REMOTE", knob::KeyCount + 1, selection, keyLabel); break;
      case Screen::Learning: {
        const int status = podLearnStatus();
        text(knob::keyName(learnKey), 80, &fonts::FreeSansBold18pt7b, TFT_WHITE);
        text(status < 0 ? "Point the remote at" : status ? "Learned!" : "Not learned", 130,
             &fonts::FreeSans12pt7b, status == 0 ? TFT_RED : TFT_GREEN);
        text(status < 0 ? "the pod and press" : "press to continue", 158, &fonts::FreeSans12pt7b,
             TFT_LIGHTGREY);
        break;
      }
      case Screen::Pairing:
        text(podPairing() ? "Hold pod BOOT" : (settings.paired ? "Pod paired" : "No pod found"), 100,
             &fonts::FreeSans12pt7b, TFT_WHITE);
        text(podPairing() ? "button for 3 s" : "press to continue", 132, &fonts::FreeSans12pt7b,
             TFT_LIGHTGREY);
        break;
      case Screen::Info: drawInfo(); break;
    }
  }
  canvas.pushSprite(0, 0);
}

void open(Screen next, int selected = 0) {
  screen = next;
  selection = selected;
}

void rotate(int steps) {
  switch (screen) {
    case Screen::Home:
      if (settings.autoMode) setTarget(settings.targetC + 0.5f * steps);
      else setFanLevel(fanLevel() + steps);
      break;
    case Screen::Menu: selection = constrain(selection + steps, 0, MenuCount - 1); break;
    case Screen::FanType: selection = constrain(selection + steps, 0, 3); break;
    case Screen::Learn: selection = constrain(selection + steps, 0, static_cast<int>(knob::KeyCount)); break;
    default: break;
  }
}

void click() {
  switch (screen) {
    case Screen::Home:
      if (alarmShowing()) air.snooze(millis());
      else setAutoMode(!settings.autoMode);
      break;
    case Screen::Menu:
      if (selection == 0) open(Screen::FanType, static_cast<int>(settings.fanType));
      else if (selection == 1) {
        const bool remote = settings.fanType == knob::FanType::IrRemote ||
                            settings.fanType == knob::FanType::RfRemote;
        open(remote ? Screen::Learn : Screen::FanType, remote ? 0 : static_cast<int>(settings.fanType));
      } else if (selection == 2) {
        podStartPairing();
        open(Screen::Pairing);
      } else if (selection == 3) open(Screen::Info);
      else if (selection == 4) {
        netStartHotspot();
        open(Screen::Info);
      } else open(Screen::Home);
      break;
    case Screen::FanType:
      setFanType(static_cast<knob::FanType>(selection));
      open(Screen::Home);
      break;
    case Screen::Learn:
      if (selection >= knob::KeyCount) {
        open(Screen::Home);
      } else {
        learnKey = selection;
        podLearn(learnKey);
        open(Screen::Learning);
      }
      break;
    case Screen::Learning:
      if (podLearnStatus() >= 0) open(Screen::Learn, learnKey);
      break;
    default: open(Screen::Home); break;
  }
}

}  // namespace

void uiBegin() {
  auto config = M5.config();
  M5Dial.begin(config, true, false);
  M5Dial.Display.setBrightness(150);
  canvas.setColorDepth(8);  // no PSRAM: keep the frame buffer small
  canvas.createSprite(240, 240);
  canvas.setTextDatum(middle_center);
  encoderAt = M5Dial.Encoder.read();
}

void uiTick() {
  const uint32_t now = millis();
  bool input = false;

  const long steps = (M5Dial.Encoder.read() - encoderAt) / 4;  // 4 counts per detent
  if (steps) {
    encoderAt += steps * 4;
    rotate(steps);
    input = true;
  }
  if (M5Dial.BtnA.wasClicked()) {
    click();
    input = true;
  }
  if (M5Dial.BtnA.wasHold()) {
    open(screen == Screen::Home ? Screen::Menu : Screen::Home);
    input = true;
  }

  if (air.beepDue(now)) {
    for (int i = 0; i < 3; i++) {
      M5Dial.Speaker.tone(air.state(now) == knob::Air::Dangerous ? 3000 : 2200, 150);
      delay(220);
    }
    open(Screen::Home);
    activeAt = now;
  }

  uint32_t passkey;
  if (input || alarmShowing() || blePasskey(passkey)) activeAt = now;
  const bool dim = now - activeAt > 30000;
  if (dim != dimmed) {
    dimmed = dim;
    M5Dial.Display.setBrightness(dim ? 25 : 150);
  }
  if (dim && screen != Screen::Home) open(Screen::Home);

  if (input || now - drawnAt > 200) {
    drawnAt = now;
    draw();
  }
}
