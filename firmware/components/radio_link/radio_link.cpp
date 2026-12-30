/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (RAD) Radio Link
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Radio Link source file
 */

#include "radio_link.h"

#include <string.h>

#include "esp_now.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "psa/crypto.h"

const uint8_t RadioBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static QueueHandle_t inbox;
static SemaphoreHandle_t sentSignal;
static volatile bool delivered = false;
static uint64_t sequence = 0;

static void hmacTag(const uint8_t *secret, const uint8_t *data, size_t len, uint8_t *tag) {
  psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
  psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_MESSAGE);
  psa_set_key_algorithm(&attributes, PSA_ALG_HMAC(PSA_ALG_SHA_256));
  psa_set_key_type(&attributes, PSA_KEY_TYPE_HMAC);
  psa_key_id_t key = 0;
  uint8_t full[32] = {};
  size_t fullLength = 0;
  if (psa_import_key(&attributes, secret, 16, &key) == PSA_SUCCESS) {
    psa_mac_compute(key, PSA_ALG_HMAC(PSA_ALG_SHA_256), data, len, full, sizeof(full), &fullLength);
    psa_destroy_key(key);
  }
  memcpy(tag, full, knob::TagLen);
}

/// Message numbers keep increasing across restarts, so old messages cannot be replayed.
static void startSequence() {
  nvs_handle_t handle;
  uint32_t boot = 0;
  ESP_ERROR_CHECK(nvs_open("seq", NVS_READWRITE, &handle));
  nvs_get_u32(handle, "boot", &boot);
  nvs_set_u32(handle, "boot", ++boot);
  nvs_commit(handle);
  nvs_close(handle);
  sequence = static_cast<uint64_t>(boot) << 32;
}

static void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len <= 0 || len > static_cast<int>(knob::MaxFrame)) return;
  RadioFrame frame;
  memcpy(frame.mac, info->src_addr, 6);
  frame.len = len;
  memcpy(frame.data, data, len);
  xQueueSend(inbox, &frame, 0);
}

static void onSent(const esp_now_send_info_t *, esp_now_send_status_t status) {
  delivered = status == ESP_NOW_SEND_SUCCESS;
  xSemaphoreGive(sentSignal);
}

bool radioInit() {
  inbox = xQueueCreate(8, sizeof(RadioFrame));
  sentSignal = xSemaphoreCreateBinary();
  psa_crypto_init();
  startSequence();
  if (esp_now_init() != ESP_OK) return false;
  esp_now_register_recv_cb(onReceive);
  esp_now_register_send_cb(onSent);
  radioAddPeer(RadioBroadcast);
  return true;
}

bool radioReceive(RadioFrame &out) { return inbox && xQueueReceive(inbox, &out, 0) == pdTRUE; }

void radioAddPeer(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.ifidx = WIFI_IF_STA;
  esp_now_add_peer(&peer);
}

bool radioSend(const uint8_t *mac, knob::Msg type, const void *payload, size_t len, const uint8_t *secret,
               int attempts) {
  uint8_t frame[knob::MaxFrame];
  const size_t n = knob::encodeFrame(type, ++sequence, payload, len, secret, hmacTag, frame, sizeof(frame));
  if (!n) return false;
  if (!attempts) return esp_now_send(mac, frame, n) == ESP_OK;
  for (int i = 0; i < attempts; i++) {
    xSemaphoreTake(sentSignal, 0);
    if (esp_now_send(mac, frame, n) != ESP_OK) continue;
    if (xSemaphoreTake(sentSignal, pdMS_TO_TICKS(200)) == pdTRUE && delivered) return true;
  }
  return false;
}

bool radioDecode(const RadioFrame &frame, const uint8_t *secret, uint64_t &lastSeq, knob::Msg &type,
                 const uint8_t *&payload, size_t &len) {
  return knob::decodeFrame(frame.data, frame.len, secret, hmacTag, lastSeq, type, payload, len);
}
