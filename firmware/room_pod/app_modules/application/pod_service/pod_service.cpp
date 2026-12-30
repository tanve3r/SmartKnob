/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (POS) Pod Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Pod Service source file
 */

#include "pod_service.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "board_config.h"
#include "esp_app_desc.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c_bus.h"
#include "knobcore.h"
#include "ota_service.h"
#include "radio_link.h"
#include "remote_driver.h"
#include "scd41_driver.h"
#include "settings_store.h"
#include "sht40_driver.h"

static constexpr uint32_t TelemetryMs = 10000;
static constexpr uint32_t InfoEvery = 6;  // send the version once a minute
static constexpr uint32_t TrialMs = 180000;  // a new image must reach the knob within this

struct PodOtaSink : knob::OtaSink {
  const char *begin(uint32_t size) override { return otaServiceBegin(size); }
  const char *write(const uint8_t *data, size_t len) override { return otaServiceWrite(data, len); }
  const char *end() override { return otaServiceEnd(); }
  void abort() override { otaServiceAbort(); }
};

static PodOtaSink sink;
static knob::OtaReceiver updater(sink);

static bool paired = false;
static uint8_t knobMac[6];
static uint8_t secret[16];
static uint8_t channel = 1;
static uint64_t lastSeq = 0;
static int missed = 0;
static bool linked = false;  // the knob has acknowledged a message since start-up

static uint16_t co2 = 0;
static uint32_t co2At = 0;
static float temperature = NAN, humidity = NAN;
static uint32_t pairingUntil = 0;
static uint32_t restartAt = 0;

static uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

static void setChannel(uint8_t next) {
  channel = next;
  esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
}

static bool transmit(knob::Msg type, const void *payload, size_t len) {
  return radioSend(knobMac, type, payload, len, secret, 1);
}

/// The knob follows its router's channel; search for it if it stops answering.
static bool deliver(knob::Msg type, const void *payload, size_t len) {
  for (int attempt = 0; attempt < 3; attempt++) {
    if (transmit(type, payload, len)) {
      missed = 0;
      linked = true;
      return true;
    }
  }
  if (++missed < 2) return false;
  const uint8_t previous = channel;
  for (uint8_t ch = 1; ch <= 13; ch++) {
    setChannel(ch);
    if (transmit(type, payload, len)) {
      settingsSet("channel", ch);
      missed = 0;
      linked = true;
      return true;
    }
  }
  setChannel(previous);
  return false;
}

static void sendInfo() {
  knob::PodInfo info = {};
  strlcpy(info.version, esp_app_get_description()->version, sizeof(info.version));
  deliver(knob::Msg::Info, &info, sizeof(info));
}

static void sendTelemetry() {
  knob::Telemetry t = {};
  if (co2At && nowMs() - co2At < 30000) {
    t.co2ppm = co2;
    t.flags |= knob::FlagCo2Valid;
  }
  if (!isnan(temperature)) {
    t.tempCx100 = static_cast<int16_t>(temperature * 100);
    t.rhx100 = static_cast<uint16_t>(humidity * 100);
    t.flags |= knob::FlagTempValid;
  }
  t.learnedMask = remoteDriverLearnedMask();
  const bool ok = deliver(knob::Msg::Telemetry, &t, sizeof(t));
  gpio_set_level(board::LedGreen, ok);
  vTaskDelay(pdMS_TO_TICKS(30));
  gpio_set_level(board::LedGreen, 0);
}

static void readSensors() {
  float t, h;
  if (sht40DriverRead(t, h)) {
    temperature = t + board::TemperatureOffsetC;
    humidity = h;
  } else {
    temperature = NAN;
  }
  uint16_t ppm;
  if (scd41DriverRead(ppm)) {
    co2 = ppm;
    co2At = nowMs();
  }
  gpio_set_level(board::LedRed, co2At && co2 >= 1400);
}

static void startPairing() {
  printf("pairing: searching for the knob\n");
  pairingUntil = nowMs() + 60000;
}

static void pairingStep() {
  static uint32_t stepAt = 0;
  static bool blink = false;
  if (nowMs() - stepAt < 400) return;
  stepAt = nowMs();
  setChannel(channel % 13 + 1);
  radioSend(RadioBroadcast, knob::Msg::PairRequest, nullptr, 0, nullptr);
  blink = !blink;
  gpio_set_level(board::LedGreen, blink);
  gpio_set_level(board::LedRed, blink);
}

static void acceptPairing(const RadioFrame &frame) {
  knob::Msg type;
  const uint8_t *payload;
  size_t len;
  uint64_t ignored = 0;
  if (!radioDecode(frame, nullptr, ignored, type, payload, len) || len != sizeof(knob::PairAccept)) return;
  memcpy(knobMac, frame.mac, 6);
  memcpy(secret, payload, sizeof(secret));
  paired = true;
  pairingUntil = 0;
  lastSeq = 0;
  radioAddPeer(knobMac);
  settingsSetBlob("mac", knobMac, sizeof(knobMac));
  settingsSetBlob("secret", secret, sizeof(secret));
  settingsSet("channel", channel);
  settingsSet("paired", 1);
  printf("paired\n");
  gpio_set_level(board::LedGreen, 0);
  gpio_set_level(board::LedRed, 0);
}

static void handleKey(knob::Msg type, const uint8_t *payload, size_t len) {
  knob::KeyCommand command;
  if (len != sizeof(command)) return;
  memcpy(&command, payload, sizeof(command));
  if (command.key >= knob::KeyCount) return;

  if (type == knob::Msg::Send) {
    remoteDriverSend(command.key);
  } else {
    gpio_set_level(board::LedGreen, 1);
    gpio_set_level(board::LedRed, 1);
    const bool ok = remoteDriverLearn(command.key, static_cast<knob::Medium>(command.medium), 15000);
    gpio_set_level(board::LedGreen, 0);
    gpio_set_level(board::LedRed, 0);
    const knob::LearnResult result{command.key, static_cast<uint8_t>(ok), remoteDriverLearnedMask()};
    deliver(knob::Msg::LearnResult, &result, sizeof(result));
  }
}

static void handle(const RadioFrame &frame) {
  // A pairing reply is only honoured while the user is holding a pairing session open.
  if (knob::peekType(frame.data, frame.len) == static_cast<uint8_t>(knob::Msg::PairAccept)) {
    if (pairingUntil) acceptPairing(frame);
    return;
  }
  if (!paired || memcmp(frame.mac, knobMac, 6) != 0) return;
  knob::Msg type;
  const uint8_t *payload;
  size_t len;
  if (!radioDecode(frame, secret, lastSeq, type, payload, len)) return;

  if (type == knob::Msg::Send || type == knob::Msg::Learn) {
    handleKey(type, payload, len);
    return;
  }
  knob::OtaStatusMsg status;
  if (updater.handle(type, payload, len, status)) {
    deliver(knob::Msg::OtaStatus, &status, sizeof(status));
    if (updater.state() == knob::OtaState::Done && !restartAt) {
      restartAt = nowMs() + 8000;  // time to answer a repeated request first
    }
  }
}

static void buttonTick() {
  static uint32_t pressedAt = 0;
  if (gpio_get_level(board::Button) == 0) {
    if (!pressedAt) pressedAt = nowMs();
    else if (nowMs() - pressedAt > 3000 && !pairingUntil) startPairing();
  } else {
    pressedAt = 0;
  }
}

static void gpioInit() {
  gpio_config_t out = {};
  out.pin_bit_mask = (1ULL << board::LedGreen) | (1ULL << board::LedRed);
  out.mode = GPIO_MODE_OUTPUT;
  gpio_config(&out);
  gpio_config_t in = {};
  in.pin_bit_mask = 1ULL << board::Button;
  in.mode = GPIO_MODE_INPUT;
  in.pull_up_en = GPIO_PULLUP_ENABLE;
  gpio_config(&in);
}

static void radioStart() {
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&init));
  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_start());
  ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
  setChannel(channel);
  if (!radioInit()) {
    printf("ESP-NOW init failed\n");
    vTaskDelay(pdMS_TO_TICKS(3000));
    esp_restart();
  }
}

void podServiceRun() {
  gpioInit();
  i2cBusInit(board::Sda, board::Scl);
  if (!sht40DriverInit()) printf("SHT40 not responding\n");
  if (!scd41DriverInit()) printf("SCD41 not responding\n");
  remoteDriverInit();
  otaServiceInit();

  paired = settingsGet("paired", 0) && settingsGetBlob("mac", knobMac, sizeof(knobMac)) &&
           settingsGetBlob("secret", secret, sizeof(secret));
  channel = settingsGet("channel", 1);
  radioStart();
  if (paired) radioAddPeer(knobMac);
  else printf("not paired: hold BOOT for 3 s\n");

  esp_ota_img_states_t imageState = ESP_OTA_IMG_UNDEFINED;
  esp_ota_get_state_partition(esp_ota_get_running_partition(), &imageState);
  const bool onTrial = imageState == ESP_OTA_IMG_PENDING_VERIFY;

  uint32_t sensedAt = 0, reportedAt = 0, reports = 0;
  RadioFrame frame;
  while (true) {
    while (radioReceive(frame)) handle(frame);
    buttonTick();
    otaServiceTick(linked);
    // The update stopped arriving and was dropped: forget it, so the next one starts clean.
    if (updater.state() == knob::OtaState::Receiving && !otaServiceActive()) updater.abort();
    // Restarting an unconfirmed image makes the bootloader return to the previous one.
    if (onTrial && !linked && nowMs() > TrialMs) esp_restart();
    if (restartAt && nowMs() > restartAt) esp_restart();

    if (pairingUntil) {
      pairingStep();
      if (static_cast<int32_t>(nowMs() - pairingUntil) > 0) {
        pairingUntil = 0;
        if (paired) setChannel(channel);
      }
    } else if (!otaServiceActive() && !restartAt) {  // the old image stays quiet once replaced
      if (nowMs() - sensedAt >= 5000) {
        sensedAt = nowMs();
        readSensors();
        printf("CO2 %u ppm, %.1f C, %.0f %%RH\n", co2, temperature, humidity);
      }
      if (paired && nowMs() - reportedAt >= TelemetryMs) {
        reportedAt = nowMs();
        if (reports++ % InfoEvery == 0) sendInfo();
        sendTelemetry();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}
