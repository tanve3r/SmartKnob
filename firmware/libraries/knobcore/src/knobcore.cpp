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
 *  \brief    Knob Control Logic source file
 */

#include "knobcore.h"

#include <stdio.h>
#include <string.h>

namespace knob {

const char *keyName(uint8_t key) {
  static const char *const names[KeyCount] = {"Power", "On", "Off", "Speed +", "Speed -", "Speed 1",
                                              "Speed 2", "Speed 3", "Speed 4", "Speed 5", "Speed 6"};
  return key < KeyCount ? names[key] : "?";
}

int levelsFor(FanType type, int remoteLevels) {
  switch (type) {
    case FanType::Capacitor:
      return CapacitorSequencer::MaxLevel;
    case FanType::AtombergWifi:
      return 6;
    default:
      return remoteLevels < 1 ? 1 : (remoteLevels > 6 ? 6 : remoteLevels);
  }
}

uint8_t relayMaskFor(int level) {
  static const uint8_t masks[] = {0, RelayCapA, RelayCapB, RelayCapA | RelayCapB, RelayBypass};
  return level >= 0 && level <= CapacitorSequencer::MaxLevel ? masks[level] : 0;
}

void CapacitorSequencer::setLevel(int level) {
  if (level < 0) level = 0;
  if (level > MaxLevel) level = MaxLevel;
  if (level == target_) return;
  // Low speeds may not overcome a stopped fan's friction, so start it at full power briefly.
  kicking_ = kickStart_ && target_ == 0 && (level == 1 || level == 2);
  target_ = level;
}

uint8_t CapacitorSequencer::update(uint32_t nowMs) {
  if (kicking_ && mask_ == RelayBypass && nowMs - kickAt_ >= KickMs) kicking_ = false;
  const uint8_t desired = kicking_ ? RelayBypass : relayMaskFor(target_);
  if (desired == mask_) return mask_;
  if (mask_ != 0) {
    mask_ = 0;
    everOpened_ = true;
    openedAt_ = nowMs;
  } else if (!everOpened_ || nowMs - openedAt_ >= DeadTimeMs) {
    mask_ = desired;
    if (kicking_) kickAt_ = nowMs;
  }
  return mask_;
}

int AutoController::update(float roomC, float targetC, int levels, uint32_t nowMs) {
  if (level_ > levels) level_ = levels;
  if (changed_ && nowMs - changedAt_ < DwellMs) return level_;
  const float error = roomC - targetC;
  int next = level_;
  while (next < levels && error >= next * StepC) next++;
  while (next > 0 && error < (next - 1) * StepC - (next == 1 ? 0.5f : 0.3f)) next--;
  if (next != level_) {
    level_ = next;
    changed_ = true;
    changedAt_ = nowMs;
  }
  return level_;
}

const char *airText(Air air) {
  switch (air) {
    case Air::Good: return "GOOD";
    case Air::Stuffy: return "STUFFY";
    case Air::Poor: return "POOR";
    case Air::Dangerous: return "VERY POOR";
    default: return "NO SENSOR";
  }
}

void AirMonitor::addReading(uint16_t co2ppm, uint32_t nowMs) {
  static const uint16_t enter[] = {0, 0, 1000, 1400, 2000};  // indexed by Air
  int level = level_ == Air::NoData ? static_cast<int>(Air::Good) : static_cast<int>(level_);
  while (level < static_cast<int>(Air::Dangerous) && co2ppm >= enter[level + 1]) level++;
  while (level > static_cast<int>(Air::Good) && co2ppm < enter[level] - 100) level--;
  level_ = static_cast<Air>(level);
  co2_ = co2ppm;
  readingAt_ = nowMs;
}

Air AirMonitor::state(uint32_t nowMs) const {
  if (level_ == Air::NoData || nowMs - readingAt_ > StaleMs) return Air::NoData;
  return level_;
}

bool AirMonitor::openWindows(uint32_t nowMs) const {
  const Air air = state(nowMs);
  return air == Air::Poor || air == Air::Dangerous;
}

bool AirMonitor::snoozed(uint32_t nowMs) const {
  // Getting worse than when the user pressed snooze cancels it.
  return snooze_ && nowMs - snoozeAt_ < SnoozeMs && state(nowMs) <= snoozedLevel_;
}

bool AirMonitor::beepDue(uint32_t nowMs) {
  if (!openWindows(nowMs)) {
    beeped_ = false;
    return false;
  }
  if (snoozed(nowMs)) return false;
  const uint32_t period = state(nowMs) == Air::Dangerous ? 120000UL : 600000UL;
  if (beeped_ && nowMs - beepedAt_ < period) return false;
  beeped_ = true;
  beepedAt_ = nowMs;
  return true;
}

void AirMonitor::snooze(uint32_t nowMs) {
  snooze_ = true;
  snoozeAt_ = nowMs;
  snoozedLevel_ = state(nowMs);
  beeped_ = false;
}

KeySequence planRemote(bool wasOn, int lastSpeed, int target, uint16_t learnedMask) {
  KeySequence plan;
  auto has = [learnedMask](int key) { return (learnedMask & (1u << key)) != 0; };
  auto press = [&plan](int key) {
    if (plan.count < KeySequence::Max) plan.key[plan.count++] = static_cast<uint8_t>(key);
  };

  if (target <= 0) {
    if (has(KeyOff)) press(KeyOff);  // discrete "off" is safe to repeat
    else if (!wasOn) return plan;
    else if (has(KeyPower)) press(KeyPower);
    else plan.complete = false;
    return plan;
  }
  if (target > 6) target = 6;

  if (!wasOn) {
    if (has(KeyOn)) press(KeyOn);
    else if (has(KeyPower)) press(KeyPower);
    else if (has(KeyOff)) plan.complete = false;
  }
  if (has(KeySpeed1 + target - 1)) {
    press(KeySpeed1 + target - 1);
    return plan;
  }
  // No direct key: step from the speed the fan resumes at.
  const int delta = target - (lastSpeed > 0 ? lastSpeed : 1);
  const int key = delta > 0 ? KeyUp : KeyDown;
  if (delta != 0) {
    if (!has(key)) {
      plan.complete = false;
      return plan;
    }
    for (int i = 0; i < (delta > 0 ? delta : -delta); i++) press(key);
  }
  return plan;
}

void RemoteSender::reset(int level, int lastSpeed) {
  requested_ = planned_ = level;
  lastSpeed_ = lastSpeed > 0 ? lastSpeed : 1;
  plan_.count = 0;
  index_ = 0;
  failed_ = false;
}

void RemoteSender::request(int level, uint32_t nowMs) {
  if (level == requested_) return;
  requested_ = level;
  requestedAt_ = nowMs;
}

int RemoteSender::next(bool ready, uint16_t learnedMask, uint32_t nowMs) {
  if (!ready) return -1;
  if (index_ >= plan_.count) {
    if (requested_ == planned_ || nowMs - requestedAt_ < SettleMs) return -1;
    plan_ = planRemote(planned_ > 0, lastSpeed_, requested_, learnedMask);
    index_ = 0;
    planned_ = requested_;
    if (planned_ > 0) lastSpeed_ = planned_;
  }
  if (index_ >= plan_.count || nowMs - keyAt_ < KeyGapMs) return -1;
  keyAt_ = nowMs;
  return plan_.key[index_];
}

void RemoteSender::sent(bool delivered) {
  failed_ = !delivered;
  if (delivered) index_++;
}

bool RemoteSender::waiting(bool ready) const {
  const bool pending = requested_ != planned_ || index_ < plan_.count;
  return pending && (!ready || failed_);
}

int activeRule(const Rule *rules, int count, int weekday, int minute) {
  const int yesterday = (weekday + 6) % 7;
  for (int i = 0; i < count; i++) {
    const Rule &r = rules[i];
    if (!r.enabled) continue;
    const bool today = r.days & (1u << weekday);
    bool inside;
    if (r.startMinute == r.endMinute) {
      inside = today;
    } else if (r.startMinute < r.endMinute) {
      inside = today && minute >= r.startMinute && minute < r.endMinute;
    } else {
      inside = (today && minute >= r.startMinute) || ((r.days & (1u << yesterday)) && minute < r.endMinute);
    }
    if (inside) return i;
  }
  return -1;
}

void OtaReceiver::fail(const char *reason) {
  if (state_ == OtaState::Receiving) sink_.abort();
  state_ = OtaState::Failed;
  snprintf(error_, sizeof(error_), "%s", reason);
}

void OtaReceiver::abort() {
  if (state_ == OtaState::Receiving) fail("timed out");
}

bool OtaReceiver::handle(Msg type, const uint8_t *payload, size_t len, OtaStatusMsg &reply) {
  if (type == Msg::OtaBegin) {
    OtaBeginMsg message;
    if (len != sizeof(message)) return false;
    memcpy(&message, payload, sizeof(message));
    // A repeated request (our reply was lost) must not erase what already arrived.
    if (!(state_ == OtaState::Receiving && message.size == size_ && offset_ == 0)) {
      if (state_ == OtaState::Receiving) sink_.abort();
      size_ = message.size;
      offset_ = 0;
      error_[0] = 0;
      state_ = OtaState::Receiving;
      if (const char *problem = sink_.begin(size_)) {
        state_ = OtaState::Failed;
        snprintf(error_, sizeof(error_), "%s", problem);
      }
    }
  } else if (type == Msg::OtaData) {
    if (len <= sizeof(uint32_t) || len > sizeof(OtaDataMsg)) return false;
    uint32_t offset;
    memcpy(&offset, payload, sizeof(offset));
    const size_t n = len - sizeof(offset);
    if (state_ == OtaState::Receiving && offset == offset_) {
      if (n > size_ - offset_) {
        fail("too much data");
      } else if (const char *problem = sink_.write(payload + sizeof(offset), n)) {
        fail(problem);
      } else {
        offset_ += n;
      }
    }
  } else if (type == Msg::OtaEnd) {
    if (state_ == OtaState::Receiving) {
      if (offset_ != size_) {
        fail("incomplete");
      } else if (const char *problem = sink_.end()) {
        state_ = OtaState::Failed;
        snprintf(error_, sizeof(error_), "%s", problem);
      } else {
        state_ = OtaState::Done;
      }
    }
  } else if (type == Msg::OtaAbort) {
    abort();
    return false;
  } else {
    return false;
  }
  reply = {};
  reply.offset = offset_;
  reply.state = static_cast<uint8_t>(state_);
  memcpy(reply.error, error_, sizeof(reply.error));
  if (state_ == OtaState::Idle) snprintf(reply.error, sizeof(reply.error), "no update running");
  return true;
}

void OtaSender::begin(uint32_t size, uint32_t nowMs) {
  active_ = true;
  done_ = accepted_ = false;
  sendNow_ = true;
  size_ = size;
  offset_ = 0;
  progressAt_ = nowMs;
  error_[0] = 0;
}

void OtaSender::finish(const char *error) {
  active_ = false;
  done_ = !error;
  snprintf(error_, sizeof(error_), "%s", error ? error : "");
}

OtaSender::Step OtaSender::next(uint32_t nowMs) {
  Step step;
  if (!active_) return step;
  if (nowMs - progressAt_ >= GiveUpMs) {
    finish("the pod stopped answering");
    return step;
  }
  const bool slow = !accepted_ || offset_ == size_;
  if (!sendNow_ && nowMs - sentAt_ < (slow ? SlowRetryMs : RetryMs)) return step;
  sendNow_ = false;
  sentAt_ = nowMs;
  step.send = true;
  step.offset = offset_;
  if (!accepted_) {
    step.type = Msg::OtaBegin;
  } else if (offset_ < size_) {
    step.type = Msg::OtaData;
    step.length = size_ - offset_ < OtaChunk ? size_ - offset_ : OtaChunk;
  } else {
    step.type = Msg::OtaEnd;
  }
  return step;
}

void OtaSender::status(const OtaStatusMsg &status, uint32_t nowMs) {
  if (!active_) return;
  const OtaState state = static_cast<OtaState>(status.state);
  if (state == OtaState::Failed || state == OtaState::Idle) {
    char reason[sizeof(status.error) + 1] = {};
    memcpy(reason, status.error, sizeof(status.error));
    // Before the pod accepted this update, a report belongs to an earlier one.
    if (accepted_) finish(reason[0] ? reason : "the pod refused the update");
    else if (state == OtaState::Failed) finish(reason);
    return;
  }
  if (state == OtaState::Done) {
    if (accepted_ && offset_ == size_) finish(nullptr);
    return;
  }
  if (!accepted_) {
    if (status.offset != 0) return;
    accepted_ = true;
  } else if (status.offset <= offset_ || status.offset > size_) {
    return;  // a repeat of something already known
  }
  offset_ = status.offset;
  progressAt_ = nowMs;
  sendNow_ = true;
}

size_t encodeFrame(Msg type, uint64_t seq, const void *payload, size_t payloadLen,
                   const uint8_t *secret, MacFn mac, uint8_t *out, size_t capacity) {
  const size_t body = sizeof(Header) + payloadLen;
  const size_t total = body + (secret ? TagLen : 0);
  if (total > capacity || total > MaxFrame) return 0;
  const Header header{Magic, ProtocolVersion, static_cast<uint8_t>(type), seq};
  memcpy(out, &header, sizeof(header));
  if (payloadLen) memcpy(out + sizeof(header), payload, payloadLen);
  if (secret) mac(secret, out, body, out + body);
  return total;
}

uint8_t peekType(const uint8_t *data, size_t len) {
  Header header;
  if (len < sizeof(header) || len > MaxFrame) return 0;
  memcpy(&header, data, sizeof(header));
  return header.magic == Magic && header.version == ProtocolVersion ? header.type : 0;
}

bool decodeFrame(const uint8_t *data, size_t len, const uint8_t *secret, MacFn mac, uint64_t &lastSeq,
                 Msg &type, const uint8_t *&payload, size_t &payloadLen) {
  if (!peekType(data, len)) return false;
  const size_t tag = secret ? TagLen : 0;
  if (len < sizeof(Header) + tag) return false;
  Header header;
  memcpy(&header, data, sizeof(header));
  const size_t body = len - tag;
  if (secret) {
    uint8_t expected[TagLen];
    mac(secret, data, body, expected);
    uint8_t difference = 0;
    for (size_t i = 0; i < TagLen; i++) difference |= expected[i] ^ data[body + i];
    if (difference || header.seq <= lastSeq) return false;
    lastSeq = header.seq;
  }
  type = static_cast<Msg>(header.type);
  payload = data + sizeof(Header);
  payloadLen = body - sizeof(Header);
  return true;
}

}  // namespace knob
