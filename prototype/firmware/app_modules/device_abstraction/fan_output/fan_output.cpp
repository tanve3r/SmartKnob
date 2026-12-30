/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (FOA) Fan Output
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_ABSTRACTION
 *
 *  \brief    Fan Output source file
 */

#include "fan_output.h"

#include <stdio.h>

#include "esp_timer.h"
#include "ir_driver.h"
#include "relay_driver.h"
#include "settings_store.h"
#include "triac_driver.h"

static knob::CapacitorSequencer sequencer;
static FanKind kind = FanKind::Ordinary;
static int level = 0, sentLevel = 0, lastSpeed = 1, triacLevel = 0;
static uint8_t relays = 0;
static knob::KeySequence keys;
static int nextKey = 0;
static int64_t changedAt = 0, keyAt = 0;
static IrCode code;

static void slot(uint8_t key, char *out) { snprintf(out, 8, "ir%d", key); }

void fanOutputInit() {
  relayDriverInit();
  triacDriverInit();
  irDriverInit();
  kind = static_cast<FanKind>(settingsGet("fankind", 0));
}

FanKind fanOutputKind() { return kind; }
int fanOutputLevel() { return level; }
uint8_t fanOutputRelays() { return relays; }
uint16_t fanOutputLearnedMask() { return settingsGet("irmask", 0); }

void fanOutputSetKind(FanKind next) {
  fanOutputStop();
  kind = next;
  settingsSet("fankind", static_cast<uint32_t>(kind));
}

void fanOutputStop() {
  fanOutputSet(0);
  triacDriverSet(0);
  triacLevel = 0;
}

void fanOutputSet(int next) {
  next = next < 0 ? 0 : (next > FanLevels ? FanLevels : next);
  if (next == level) return;
  level = next;
  changedAt = esp_timer_get_time();
}

bool fanOutputLearn(uint8_t key, uint32_t timeoutMs) {
  if (!irDriverLearn(code, timeoutMs)) return false;
  char name[8];
  slot(key, name);
  settingsSetBlob(name, &code, sizeof(code));
  settingsSet("irmask", fanOutputLearnedMask() | (1u << key));
  return true;
}

bool fanOutputSendKey(uint8_t key) {
  char name[8];
  slot(key, name);
  if (!(fanOutputLearnedMask() & (1u << key)) || !settingsGetBlob(name, &code, sizeof(code))) return false;
  irDriverSend(code);
  return true;
}

void fanOutputTick() {
  const int64_t now = esp_timer_get_time();
  if (kind == FanKind::Ordinary) {
    sequencer.setLevel(level);
    // Only on a change, so the TRIAC test screen can set its own value.
    if (level != triacLevel) {
      triacDriverSet(level * 25);
      triacLevel = level;
    }
    sentLevel = level;
  } else {
    // BLDC fans must stay on full mains: relays and TRIAC are not used.
    sequencer.setLevel(0);
    if (level != sentLevel && now - changedAt > 600000 && nextKey >= keys.count) {
      keys = knob::planRemote(sentLevel > 0, lastSpeed, level, fanOutputLearnedMask());
      if (!keys.complete) printf("learn more remote keys\n");
      nextKey = 0;
      sentLevel = level;
      if (level > 0) lastSpeed = level;
    }
    if (nextKey < keys.count && now - keyAt > 400000) {
      fanOutputSendKey(keys.key[nextKey++]);
      keyAt = now;
    }
  }
  relays = sequencer.update(static_cast<uint32_t>(now / 1000));
  relayDriverWrite(relays);
}
