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

/// Turns speed requests into remote key presses, and holds each one until it can be delivered,
/// so a change made while the blaster is unreachable is not lost.
class RemoteSender {
 public:
  static constexpr uint32_t SettleMs = 600;  // act after the knob stops turning
  static constexpr uint32_t KeyGapMs = 400;

  /// What the fan is already doing; nothing is sent for it.
  void reset(int level, int lastSpeed);
  void request(int level, uint32_t nowMs);
  /// The key to send now, or -1. `ready` means the blaster has reported its learned keys.
  int next(bool ready, uint16_t learnedMask, uint32_t nowMs);
  /// Whether the key from next() arrived; if not, next() offers it again.
  void sent(bool delivered);
  /// True while a change is held back because it cannot be delivered.
  bool waiting(bool ready) const;
  /// The speed the fan resumes at when switched on.
  int lastSpeed() const { return lastSpeed_; }

 private:
  KeySequence plan_;
  int index_ = 0;
  int requested_ = 0, planned_ = 0, lastSpeed_ = 1;
  uint32_t requestedAt_ = 0, keyAt_ = 0;
  bool failed_ = false;
};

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

enum class Msg : uint8_t {
  PairRequest = 1, PairAccept, Telemetry, Send, Learn, LearnResult,
  Info, OtaBegin, OtaData, OtaEnd, OtaAbort, OtaStatus
};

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
struct PodInfo {
  char version[32];  // the pod's firmware version, zero-terminated
};
#pragma pack(pop)

enum TelemetryFlags : uint8_t { FlagCo2Valid = 1, FlagTempValid = 2 };

constexpr uint16_t Magic = 0x4B53;
constexpr uint8_t ProtocolVersion = 1;
constexpr size_t TagLen = 8;
constexpr size_t MaxFrame = 250;  // the largest ESP-NOW v1 packet

// ---------------------------------------------------------------- pod firmware update

// Stop-and-wait: the knob repeats a message until the pod's status shows it arrived.
constexpr size_t OtaChunk = 200;

enum class OtaState : uint8_t { Idle, Receiving, Done, Failed };

#pragma pack(push, 1)
struct OtaBeginMsg {
  uint32_t size;
};
struct OtaDataMsg {
  uint32_t offset;
  uint8_t data[OtaChunk];  // only the used bytes are sent
};
struct OtaStatusMsg {
  uint32_t offset;  // bytes stored so far
  uint8_t state;    // OtaState
  char error[40];
};
#pragma pack(pop)

/// Where the pod writes an incoming image. Each call returns nullptr or a reason.
struct OtaSink {
  virtual const char *begin(uint32_t size) = 0;
  virtual const char *write(const uint8_t *data, size_t len) = 0;
  virtual const char *end() = 0;
  virtual void abort() = 0;
  virtual ~OtaSink() = default;
};

/// Pod side: applies update messages in order and builds the status to send back.
class OtaReceiver {
 public:
  explicit OtaReceiver(OtaSink &sink) : sink_(sink) {}
  /// Returns true if `reply` should be sent.
  bool handle(Msg type, const uint8_t *payload, size_t len, OtaStatusMsg &reply);
  OtaState state() const { return state_; }
  /// Gives up on an update that stopped arriving.
  void abort();

 private:
  void fail(const char *reason);
  OtaSink &sink_;
  OtaState state_ = OtaState::Idle;
  uint32_t size_ = 0, offset_ = 0;
  char error_[40] = {};
};

/// Knob side: decides what to send next and when to give up.
class OtaSender {
 public:
  static constexpr uint32_t RetryMs = 300;
  static constexpr uint32_t SlowRetryMs = 3000;  // while the pod erases or verifies
  static constexpr uint32_t GiveUpMs = 30000;

  struct Step {
    bool send = false;
    Msg type = Msg::OtaBegin;
    uint32_t offset = 0;
    size_t length = 0;  // bytes of the image to put in an OtaData message
  };

  void begin(uint32_t size, uint32_t nowMs);
  /// Call often.
  Step next(uint32_t nowMs);
  void status(const OtaStatusMsg &status, uint32_t nowMs);
  void abort() { active_ = false; }
  bool active() const { return active_; }
  bool done() const { return done_; }
  uint32_t sent() const { return offset_; }
  uint32_t size() const { return size_; }
  const char *error() const { return error_; }

 private:
  void finish(const char *error);
  bool active_ = false, done_ = false, accepted_ = false, sendNow_ = false;
  uint32_t size_ = 0, offset_ = 0, sentAt_ = 0, progressAt_ = 0;
  char error_[40] = {};
};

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
