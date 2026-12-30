/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (APD) Arduino Pod
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  ARDUINO_BACKUP
 *
 *  \brief    Arduino Pod source file
 */

#include "remote.h"

#include <Arduino.h>
#include <Preferences.h>

namespace {

constexpr int PinIrTx = 6;
constexpr int PinIrRx = 7;
constexpr int PinRfTx = 10;
constexpr int PinRfRx = 3;

constexpr uint32_t TickHz = 1000000;  // 1 tick = 1 us
constexpr size_t MaxSymbols = 128;

struct Code {
  uint8_t medium;
  uint16_t count;
  rmt_data_t symbols[MaxSymbols];
};

uint16_t learned = 0;

String slot(uint8_t key) { return "k" + String(key); }

size_t codeBytes(const Code &code) { return offsetof(Code, symbols) + code.count * sizeof(rmt_data_t); }

/// Captures one frame; returns the number of symbols, or 0 on timeout.
size_t capture(int pin, rmt_data_t *symbols, uint32_t timeoutMs) {
  // Static: after a timeout the driver still holds this pointer until the channel is released.
  static size_t count;
  count = MaxSymbols;
  if (!rmtReadAsync(pin, symbols, &count)) return 0;
  const uint32_t start = millis();
  while (!rmtReceiveCompleted(pin)) {
    if (millis() - start > timeoutMs) return 0;
    delay(5);
  }
  return count;
}

/// Radio receivers output noise, so require two near-identical frames.
bool similar(const rmt_data_t *a, size_t na, const rmt_data_t *b, size_t nb) {
  if (na != nb) return false;
  auto close = [](uint32_t x, uint32_t y) { return (x > y ? x - y : y - x) <= (x + y) / 8 + 60; };
  for (size_t i = 0; i + 1 < na; i++) {
    if (!close(a[i].duration0, b[i].duration0) || !close(a[i].duration1, b[i].duration1)) return false;
  }
  return true;
}

bool clean(const rmt_data_t *s, size_t n) {
  if (n < 12 || n >= MaxSymbols) return false;  // too short (noise, repeat code) or truncated
  for (size_t i = 0; i + 1 < n; i++) {
    if (s[i].duration0 < 100 || s[i].duration1 < 100) return false;
  }
  return true;
}

}  // namespace

void remoteBegin() {
  rmtInit(PinIrTx, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, TickHz);
  rmtSetCarrier(PinIrTx, true, false, 38000, 0.33f);
  rmtSetEOT(PinIrTx, 0);
  rmtInit(PinRfTx, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, TickHz);
  rmtSetEOT(PinRfTx, 0);
  pinMode(PinIrRx, INPUT_PULLUP);
  pinMode(PinRfRx, INPUT_PULLDOWN);

  Preferences p;
  p.begin("remote", false);
  learned = p.getUShort("mask", 0);
  p.end();
}

bool remoteLearn(uint8_t key, knob::Medium medium, uint32_t timeoutMs) {
  const bool radio = medium == knob::Medium::Rf433;
  const int pin = radio ? PinRfRx : PinIrRx;
  if (!rmtInit(pin, RMT_RX_MODE, RMT_MEM_NUM_BLOCKS_1, TickHz)) return false;
  rmtSetRxMaxThreshold(pin, radio ? 5000 : 12000);  // silence that ends a frame
  rmtSetRxMinThreshold(pin, 3);

  static Code code;
  static rmt_data_t previous[MaxSymbols];
  size_t previousCount = 0;
  bool found = false;
  const uint32_t start = millis();
  while (!found && millis() - start < timeoutMs) {
    const size_t n = capture(pin, code.symbols, timeoutMs - (millis() - start));
    if (!clean(code.symbols, n)) continue;
    if (radio && !similar(code.symbols, n, previous, previousCount)) {
      memcpy(previous, code.symbols, n * sizeof(rmt_data_t));
      previousCount = n;
      continue;
    }
    code.medium = static_cast<uint8_t>(medium);
    code.count = n;
    found = true;
  }
  rmtDeinit(pin);
  if (!found) return false;

  // Receivers invert (IR) or follow (RF) the carrier: store "carrier on" as level 1.
  if (!radio) {
    for (size_t i = 0; i < code.count; i++) {
      code.symbols[i].level0 = !code.symbols[i].level0;
      code.symbols[i].level1 = !code.symbols[i].level1;
    }
  }
  // The final gap is reported as zero, which would end the transmission early.
  rmt_data_t &last = code.symbols[code.count - 1];
  if (last.duration1 == 0) {
    last.duration1 = radio ? 10000 : 1000;
    last.level1 = 0;
  }

  Preferences p;
  p.begin("remote", false);
  const bool stored = p.putBytes(slot(key).c_str(), &code, codeBytes(code)) == codeBytes(code);
  if (stored) {
    learned |= 1u << key;
    p.putUShort("mask", learned);
  }
  p.end();
  return stored;
}

bool remoteSend(uint8_t key) {
  if (!(learned & (1u << key))) return false;
  static Code code;
  Preferences p;
  p.begin("remote", true);
  const size_t n = p.getBytes(slot(key).c_str(), &code, sizeof(code));
  p.end();
  if (n < offsetof(Code, symbols) || code.count > MaxSymbols || n != codeBytes(code)) return false;

  if (code.medium == static_cast<uint8_t>(knob::Medium::Rf433)) {
    // Fixed-code OOK receivers expect the frame several times.
    for (int i = 0; i < 8; i++) rmtWrite(PinRfTx, code.symbols, code.count, 500);
  } else {
    // Sent once: repeating a power-toggle frame would switch the fan straight back.
    rmtWrite(PinIrTx, code.symbols, code.count, 500);
  }
  return true;
}

uint16_t remoteLearnedMask() { return learned; }
