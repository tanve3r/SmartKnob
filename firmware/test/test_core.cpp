/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (TST) Logic Tests
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  TEST
 *
 *  \brief    Logic Tests source file
 */

// Logic tests that run on a PC:  python tools/build_firmware.py --test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "knobcore.h"

using namespace knob;

static int failures = 0;
#define CHECK(condition)                                        \
  do {                                                          \
    if (!(condition)) {                                         \
      printf("%s:%d: failed: %s\n", __FILE__, __LINE__, #condition); \
      failures++;                                               \
    }                                                           \
  } while (0)
#define TEST_ASSERT_TRUE(c) CHECK(c)
#define TEST_ASSERT_TRUE_MESSAGE(c, message) CHECK((c) && message)
#define TEST_ASSERT_FALSE(c) CHECK(!(c))
#define TEST_ASSERT_EQUAL(expected, actual) CHECK((expected) == (actual))
#define TEST_ASSERT_EQUAL_UINT8(expected, actual) CHECK((expected) == (actual))

// Random knob twiddling must never move directly between two energised states,
// and a new state may only close after the dead time.
static void test_relays_always_break_before_make() {
  CapacitorSequencer seq;
  uint8_t previous = 0;
  uint32_t openedAt = 0;
  bool opened = false;
  srand(1);
  for (uint32_t now = 0; now < 2000000; now += 50) {
    if (rand() % 20 == 0) seq.setLevel(rand() % 5);
    const uint8_t mask = seq.update(now);
    if (mask != previous) {
      TEST_ASSERT_TRUE_MESSAGE(mask == 0 || previous == 0, "relays switched without opening first");
      if (mask == 0) {
        openedAt = now;
        opened = true;
      } else if (opened) {
        TEST_ASSERT_TRUE(now - openedAt >= CapacitorSequencer::DeadTimeMs);
      }
      TEST_ASSERT_FALSE((mask & RelayBypass) && (mask & (RelayCapA | RelayCapB)));
      previous = mask;
    }
  }
}

static void test_low_speed_from_stop_is_kick_started() {
  CapacitorSequencer seq;
  seq.setLevel(1);
  TEST_ASSERT_EQUAL_UINT8(RelayBypass, seq.update(10000));
  TEST_ASSERT_EQUAL_UINT8(0, seq.update(10000 + CapacitorSequencer::KickMs));
  TEST_ASSERT_EQUAL_UINT8(RelayCapA,
                          seq.update(10000 + CapacitorSequencer::KickMs + CapacitorSequencer::DeadTimeMs));
}

static void test_auto_mode_uses_hysteresis_and_dwell() {
  AutoController autoMode;
  TEST_ASSERT_EQUAL(0, autoMode.update(26.0f, 27.0f, 4, 0));
  TEST_ASSERT_EQUAL(2, autoMode.update(27.8f, 27.0f, 4, 1000));
  TEST_ASSERT_EQUAL(2, autoMode.update(31.0f, 27.0f, 4, 2000));  // still dwelling
  TEST_ASSERT_EQUAL(4, autoMode.update(31.0f, 27.0f, 4, 70000));
  TEST_ASSERT_EQUAL(4, autoMode.update(29.1f, 27.0f, 4, 140000));  // inside hysteresis band
  TEST_ASSERT_EQUAL(1, autoMode.update(26.8f, 27.0f, 4, 210000));
  TEST_ASSERT_EQUAL(0, autoMode.update(26.0f, 27.0f, 4, 280000));
}

static void test_co2_warnings_snooze_and_stale_data() {
  AirMonitor air;
  TEST_ASSERT_TRUE(air.state(0) == Air::NoData);
  air.addReading(700, 1000);
  TEST_ASSERT_TRUE(air.state(1000) == Air::Good);
  air.addReading(1450, 2000);
  TEST_ASSERT_TRUE(air.openWindows(2000));
  TEST_ASSERT_TRUE(air.beepDue(2000));
  TEST_ASSERT_FALSE(air.beepDue(3000));
  air.addReading(1350, 4000);  // hysteresis keeps it "poor"
  TEST_ASSERT_TRUE(air.state(4000) == Air::Poor);
  air.snooze(5000);
  TEST_ASSERT_TRUE(air.snoozed(6000));
  air.addReading(2200, 7000);  // much worse: snooze no longer applies
  TEST_ASSERT_FALSE(air.snoozed(7000));
  TEST_ASSERT_TRUE(air.beepDue(7000));
  TEST_ASSERT_TRUE(air.state(7000 + AirMonitor::StaleMs + 1) == Air::NoData);
}

static void test_remote_planning() {
  const uint16_t steps = (1 << KeyPower) | (1 << KeyUp) | (1 << KeyDown);
  KeySequence plan = planRemote(false, 2, 4, steps);
  TEST_ASSERT_EQUAL(3, plan.count);
  TEST_ASSERT_EQUAL(KeyPower, plan.key[0]);
  TEST_ASSERT_EQUAL(KeyUp, plan.key[2]);

  plan = planRemote(true, 3, 5, steps | (1 << KeySpeed5));
  TEST_ASSERT_EQUAL(1, plan.count);
  TEST_ASSERT_EQUAL(KeySpeed5, plan.key[0]);

  plan = planRemote(false, 3, 0, steps);
  TEST_ASSERT_EQUAL(0, plan.count);  // a toggle must not switch an off fan back on

  plan = planRemote(true, 3, 0, 0);
  TEST_ASSERT_FALSE(plan.complete);
}

static void fakeMac(const uint8_t *secret, const uint8_t *data, size_t len, uint8_t *tag) {
  memcpy(tag, secret, TagLen);
  for (size_t i = 0; i < len; i++) tag[i % TagLen] = static_cast<uint8_t>((tag[i % TagLen] ^ data[i]) * 31 + 7);
}

static void test_frames_reject_tampering_replay_and_wrong_key() {
  uint8_t secret[16] = {1, 2, 3, 4, 5, 6, 7, 8};
  uint8_t other[16] = {9};
  const KeyCommand command{KeyPower, 0};
  uint8_t frame[MaxFrame];
  const size_t n = encodeFrame(Msg::Send, 10, &command, sizeof(command), secret, fakeMac, frame, sizeof(frame));
  TEST_ASSERT_TRUE(n > 0);

  uint64_t last = 0;
  Msg type;
  const uint8_t *payload;
  size_t len;
  TEST_ASSERT_FALSE(decodeFrame(frame, n, other, fakeMac, last, type, payload, len));
  TEST_ASSERT_TRUE(decodeFrame(frame, n, secret, fakeMac, last, type, payload, len));
  TEST_ASSERT_TRUE(type == Msg::Send);
  TEST_ASSERT_EQUAL(sizeof(command), len);
  TEST_ASSERT_FALSE(decodeFrame(frame, n, secret, fakeMac, last, type, payload, len));  // replay
  frame[sizeof(Header)] ^= 1;
  last = 0;
  TEST_ASSERT_FALSE(decodeFrame(frame, n, secret, fakeMac, last, type, payload, len));  // tampered
  TEST_ASSERT_FALSE(decodeFrame(frame, 3, secret, fakeMac, last, type, payload, len));  // truncated
}

static void test_schedule_windows_and_midnight() {
  const uint8_t monday = 1 << 1;
  const Rule rules[] = {
      {1, monday, 22 * 60, 6 * 60, RuleAction::FixedSpeed, 2, 0},  // Monday night into Tuesday
      {1, 127, 9 * 60, 17 * 60, RuleAction::Off, 0, 0},
      {0, 127, 0, 0, RuleAction::FixedSpeed, 4, 0},  // disabled
  };
  TEST_ASSERT_EQUAL(0, activeRule(rules, 3, 1, 23 * 60));
  TEST_ASSERT_EQUAL(0, activeRule(rules, 3, 2, 5 * 60 + 59));  // Tuesday early morning
  TEST_ASSERT_EQUAL(-1, activeRule(rules, 3, 2, 6 * 60));
  TEST_ASSERT_EQUAL(-1, activeRule(rules, 3, 1, 5 * 60));  // Monday morning belongs to Sunday night
  TEST_ASSERT_EQUAL(1, activeRule(rules, 3, 4, 9 * 60));
  TEST_ASSERT_EQUAL(-1, activeRule(rules, 3, 4, 17 * 60));
}

// A pod that stores what it is given, over a radio that loses and repeats messages.
struct FakeSink : OtaSink {
  uint8_t data[5000];
  uint32_t length = 0;
  int begins = 0;
  bool finished = false;
  const char *begin(uint32_t size) override {
    begins++;
    length = 0;
    return size <= sizeof(data) ? nullptr : "too big";
  }
  const char *write(const uint8_t *bytes, size_t n) override {
    memcpy(data + length, bytes, n);
    length += n;
    return nullptr;
  }
  const char *end() override {
    finished = true;
    return nullptr;
  }
  void abort() override {}
};

static uint32_t runUpdate(OtaSender &sender, OtaReceiver &receiver, const uint8_t *image, int lossPercent) {
  OtaDataMsg chunk;
  OtaStatusMsg reply;
  uint32_t now = 1000;
  for (; sender.active() && now < 4000000; now += 10) {
    const OtaSender::Step step = sender.next(now);
    if (!step.send || rand() % 100 < lossPercent) continue;
    const OtaBeginMsg begin{sender.size()};
    chunk.offset = step.offset;
    if (step.type == Msg::OtaData) memcpy(chunk.data, image + step.offset, step.length);
    const uint8_t *payload = step.type == Msg::OtaBegin ? reinterpret_cast<const uint8_t *>(&begin)
                                                        : reinterpret_cast<const uint8_t *>(&chunk);
    const size_t len = step.type == Msg::OtaBegin ? sizeof(begin)
                       : step.type == Msg::OtaData ? sizeof(chunk.offset) + step.length
                                                   : 0;
    const int copies = rand() % 10 == 0 ? 2 : 1;
    for (int i = 0; i < copies; i++) {
      if (receiver.handle(step.type, payload, len, reply) && rand() % 100 >= lossPercent) sender.status(reply, now);
    }
  }
  return now;
}

static void test_pod_update_survives_a_lossy_link() {
  static uint8_t image[4321];
  srand(2);
  for (size_t i = 0; i < sizeof(image); i++) image[i] = static_cast<uint8_t>(rand());
  static FakeSink sink;
  OtaReceiver receiver(sink);
  OtaSender sender;
  sender.begin(sizeof(image), 1000);
  runUpdate(sender, receiver, image, 25);
  TEST_ASSERT_TRUE(sender.done());
  TEST_ASSERT_TRUE(sink.finished);
  TEST_ASSERT_EQUAL(sizeof(image), sink.length);
  TEST_ASSERT_TRUE(memcmp(sink.data, image, sizeof(image)) == 0);
}

static void test_pod_update_reports_failures() {
  static uint8_t image[6000];
  static FakeSink sink;
  OtaReceiver receiver(sink);
  OtaSender sender;
  sender.begin(sizeof(image), 1000);
  runUpdate(sender, receiver, image, 0);
  TEST_ASSERT_FALSE(sender.done());
  TEST_ASSERT_TRUE(strcmp(sender.error(), "too big") == 0);

  sender.begin(100, 1000);
  const uint32_t ended = runUpdate(sender, receiver, image, 100);
  TEST_ASSERT_FALSE(sender.done());
  TEST_ASSERT_FALSE(sender.active());
  TEST_ASSERT_TRUE(ended >= 1000 + OtaSender::GiveUpMs);
}

static void test_remote_changes_are_held_until_delivered() {
  const uint16_t mask = (1 << KeyOn) | (1 << KeySpeed3) | (1 << KeySpeed4);
  RemoteSender remote;
  remote.reset(0, 1);
  remote.request(3, 1000);
  // Just after a restart the pod has not reported yet: nothing is sent, nothing is forgotten.
  TEST_ASSERT_EQUAL(-1, remote.next(false, 0, 5000));
  TEST_ASSERT_TRUE(remote.waiting(false));
  TEST_ASSERT_EQUAL(KeyOn, remote.next(true, mask, 6000));
  remote.sent(false);
  TEST_ASSERT_TRUE(remote.waiting(true));
  TEST_ASSERT_EQUAL(-1, remote.next(true, mask, 6100));      // keys are spaced out
  TEST_ASSERT_EQUAL(KeyOn, remote.next(true, mask, 6500));  // the same key again
  remote.sent(true);
  remote.request(4, 6600);  // a turn while keys are still going out follows them
  TEST_ASSERT_EQUAL(KeySpeed3, remote.next(true, mask, 7000));
  remote.sent(true);
  TEST_ASSERT_EQUAL(KeySpeed4, remote.next(true, mask, 7500));
  remote.sent(true);
  TEST_ASSERT_FALSE(remote.waiting(true));
  TEST_ASSERT_EQUAL(-1, remote.next(true, mask, 9000));
  TEST_ASSERT_EQUAL(4, remote.lastSpeed());
}

int main() {
  test_relays_always_break_before_make();
  test_low_speed_from_stop_is_kick_started();
  test_auto_mode_uses_hysteresis_and_dwell();
  test_co2_warnings_snooze_and_stale_data();
  test_remote_planning();
  test_frames_reject_tampering_replay_and_wrong_key();
  test_schedule_windows_and_midnight();
  test_pod_update_survives_a_lossy_link();
  test_pod_update_reports_failures();
  test_remote_changes_are_held_until_delivered();
  printf(failures ? "%d check(s) FAILED\n" : "all logic tests passed\n", failures);
  return failures ? 1 : 0;
}
