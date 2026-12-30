/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (KNC) Knob Control Logic
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  LIBRARY
 *
 *  \brief    Public definitions and declarations for the Knob Control Logic module
 */

#pragma once
// Hardware-independent control logic shared by the knob and the room pod.
#include <stddef.h>
#include <stdint.h>

namespace knob {

enum class FanType : uint8_t { Capacitor, IrRemote, RfRemote, AtombergWifi };

enum RemoteKey : uint8_t {
  KeyPower, KeyOn, KeyOff, KeyUp, KeyDown,
  KeySpeed1, KeySpeed2, KeySpeed3, KeySpeed4, KeySpeed5, KeySpeed6,
  KeyCount
};

enum class Medium : uint8_t { Infrared, Rf433 };

const char *keyName(uint8_t key);

/// Number of speed steps (excluding off) for a fan type.
int levelsFor(FanType type, int remoteLevels);

// ---------------------------------------------------------------- relays

constexpr uint8_t RelayCapA = 1;    // K1, 2.2 uF
constexpr uint8_t RelayCapB = 2;    // K2, 3.3 uF
constexpr uint8_t RelayBypass = 4;  // K3, full mains

uint8_t relayMaskFor(int level);

/// Drives the three relays break-before-make so a charged capacitor is never
/// switched onto another one or shorted by the bypass relay.
class CapacitorSequencer {
 public:
  static constexpr uint32_t DeadTimeMs = 1500;
  static constexpr uint32_t KickMs = 2000;
  static constexpr int MaxLevel = 4;

  explicit CapacitorSequencer(bool kickStart = true) : kickStart_(kickStart) {}

  void setLevel(int level);
  int level() const { return target_; }
  /// Call often; returns the relay mask that must be energised now.
  uint8_t update(uint32_t nowMs);

 private:
  bool kickStart_;
  int target_ = 0;
  uint8_t mask_ = 0;
  bool kicking_ = false;
  bool everOpened_ = false;
  uint32_t openedAt_ = 0;
  uint32_t kickAt_ = 0;
};

// ---------------------------------------------------------------- auto mode

/// Chooses a speed from the room temperature, with hysteresis and a minimum dwell time.
class AutoController {
 public:
  static constexpr float StepC = 0.75f;
  static constexpr uint32_t DwellMs = 60000;

  int update(float roomC, float targetC, int levels, uint32_t nowMs);
  void reset(int level) { level_ = level; changed_ = false; }

 private:
  int level_ = 0;
  bool changed_ = false;
  uint32_t changedAt_ = 0;
};

// ---------------------------------------------------------------- air quality

enum class Air : uint8_t { NoData, Good, Stuffy, Poor, Dangerous };

const char *airText(Air air);

/// Classifies CO2 readings and decides when to nag the occupants to open a window.
class AirMonitor {
 public:
  static constexpr uint32_t StaleMs = 90000;
  static constexpr uint32_t SnoozeMs = 15UL * 60UL * 1000UL;

  void addReading(uint16_t co2ppm, uint32_t nowMs);
  Air state(uint32_t nowMs) const;
  uint16_t co2() const { return co2_; }
  bool openWindows(uint32_t nowMs) const;
  /// True once per alarm period while the air is poor and not snoozed.
  bool beepDue(uint32_t nowMs);
  void snooze(uint32_t nowMs);
  bool snoozed(uint32_t nowMs) const;

 private:
  Air level_ = Air::NoData;
  uint16_t co2_ = 0;
  uint32_t readingAt_ = 0;
  bool beeped_ = false;
  uint32_t beepedAt_ = 0;
  bool snooze_ = false;
  uint32_t snoozeAt_ = 0;
  Air snoozedLevel_ = Air::NoData;
};

// ---------------------------------------------------------------- remote fans

struct KeySequence {
  static constexpr int Max = 8;
  uint8_t key[Max];
  uint8_t count = 0;
  bool complete = true;  // false if a needed key has not been learned
};

/// Plans the remote button presses that move a fan to `target`.
/// `wasOn` / `lastSpeed` describe what we believe the fan is doing.
KeySequence planRemote(bool wasOn, int lastSpeed, int target, uint16_t learnedMask);

// ---------------------------------------------------------------- schedules

enum class RuleAction : uint8_t { Off, FixedSpeed, AutoTemperature };

/// "On these days, from start to end, do this." A window may cross midnight.
struct Rule {
  uint8_t enabled;
  uint8_t days;  // bit 0 = Sunday ... bit 6 = Saturday, the day the window starts
  uint16_t startMinute, endMinute;  // minutes after midnight; equal means all day
  RuleAction action;
  uint8_t speed;
  int16_t targetCx10;
};

constexpr int MaxRules = 8;

/// Index of the first enabled rule covering this moment, or -1.
int activeRule(const Rule *rules, int count, int weekday, int minute);

// ---------------------------------------------------------------- knob <-> pod protocol

enum class Msg : uint8_t { PairRequest = 1, PairAccept, Telemetry, Send, Learn, LearnResult };

#pragma pack(push, 1)
struct Header {
  uint16_t magic;
  uint8_t version;
  uint8_t type;
  uint64_t seq;
};
struct Telemetry {
  uint16_t co2ppm;
  int16_t tempCx100;
  uint16_t rhx100;
  uint16_t learnedMask;
  uint8_t flags;  // TelemetryFlags
};
struct KeyCommand {
  uint8_t key;
  uint8_t medium;
};
struct LearnResult {
  uint8_t key;
  uint8_t ok;
  uint16_t learnedMask;
};
struct PairAccept {
  uint8_t secret[16];
};
#pragma pack(pop)

enum TelemetryFlags : uint8_t { FlagCo2Valid = 1, FlagTempValid = 2 };

constexpr uint16_t Magic = 0x4B53;
constexpr uint8_t ProtocolVersion = 1;
constexpr size_t TagLen = 8;
constexpr size_t MaxFrame = 64;

/// Writes a truncated HMAC of `data` under the 16-byte pairing secret.
using MacFn = void (*)(const uint8_t *secret, const uint8_t *data, size_t len, uint8_t *tag);

/// Builds a frame. Pairing frames are unauthenticated (secret == nullptr).
size_t encodeFrame(Msg type, uint64_t seq, const void *payload, size_t payloadLen,
                   const uint8_t *secret, MacFn mac, uint8_t *out, size_t capacity);

/// Verifies magic, version, length, tag and (if authenticated) that `seq` is newer than `lastSeq`.
bool decodeFrame(const uint8_t *data, size_t len, const uint8_t *secret, MacFn mac, uint64_t &lastSeq,
                 Msg &type, const uint8_t *&payload, size_t &payloadLen);

/// Message type of a frame without authenticating it (0 if it is not ours).
uint8_t peekType(const uint8_t *data, size_t len);

}  // namespace knob
