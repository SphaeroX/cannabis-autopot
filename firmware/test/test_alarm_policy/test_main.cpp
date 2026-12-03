#include <unity.h>

#include <cstring>
#include <vector>

#include "alarm_policy.h"

using autopot::Alarm;
using autopot::AlarmMessage;
using autopot::AlarmPolicy;
using autopot::AlarmPolicySettings;
using autopot::MessageKind;

namespace {

constexpr uint64_t kSecondMs = 1000;
constexpr uint64_t kMinuteMs = 60 * kSecondMs;
constexpr uint64_t kHourMs = 60 * kMinuteMs;

AlarmPolicySettings settings() {
    AlarmPolicySettings s;
    s.debounce_ms = 30 * kSecondMs;
    s.max_per_hour = 6;
    s.repeat_ms = 12 * kHourMs;
    return s;
}

std::vector<AlarmMessage> poll(AlarmPolicy& policy, uint64_t now) {
    AlarmMessage out[8];
    const size_t n = policy.poll(now, out, 8);
    return std::vector<AlarmMessage>(out, out + n);
}

// Polls every second from start to end and collects all messages.
std::vector<AlarmMessage> run(AlarmPolicy& policy, uint64_t start, uint64_t end) {
    std::vector<AlarmMessage> all;
    for (uint64_t t = start; t < end; t += kSecondMs) {
        for (const AlarmMessage& m : poll(policy, t)) {
            all.push_back(m);
        }
    }
    return all;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_alarm_policy_event_reported_repeatedly_gives_one_message() {
    AlarmPolicy policy(settings());
    for (int i = 0; i < 10; ++i) {
        policy.set_alarm(Alarm::kTankEmpty, true, i * kSecondMs);
    }
    const auto messages = run(policy, 0, 2 * kHourMs);
    TEST_ASSERT_EQUAL(1, static_cast<int>(messages.size()));
    TEST_ASSERT_EQUAL(Alarm::kTankEmpty, messages[0].alarm);
    TEST_ASSERT_EQUAL(MessageKind::kRaised, messages[0].kind);
}

void test_alarm_policy_raise_waits_for_debounce() {
    AlarmPolicy policy(settings());
    policy.set_alarm(Alarm::kTankEmpty, true, 0);
    TEST_ASSERT_EQUAL(0, static_cast<int>(run(policy, 0, 30 * kSecondMs).size()));
    TEST_ASSERT_EQUAL(1, static_cast<int>(poll(policy, 30 * kSecondMs).size()));
}

void test_alarm_policy_flapping_shorter_than_debounce_sends_nothing() {
    AlarmPolicy policy(settings());
    policy.set_alarm(Alarm::kMoistureSensor, true, 0);
    policy.set_alarm(Alarm::kMoistureSensor, false, 10 * kSecondMs);
    policy.set_alarm(Alarm::kMoistureSensor, true, 20 * kSecondMs);
    policy.set_alarm(Alarm::kMoistureSensor, false, 40 * kSecondMs);
    TEST_ASSERT_EQUAL(0, static_cast<int>(run(policy, 0, 2 * kHourMs).size()));
}

void test_alarm_policy_resolve_sends_all_clear() {
    AlarmPolicy policy(settings());
    policy.set_alarm(Alarm::kTankEmpty, true, 0);
    run(policy, 0, kMinuteMs);
    policy.set_alarm(Alarm::kTankEmpty, false, 10 * kMinuteMs);
    const auto messages = run(policy, 10 * kMinuteMs, 11 * kMinuteMs);
    TEST_ASSERT_EQUAL(1, static_cast<int>(messages.size()));
    TEST_ASSERT_EQUAL(MessageKind::kResolved, messages[0].kind);
}

void test_alarm_policy_persistent_alarm_is_repeated_after_interval() {
    AlarmPolicy policy(settings());
    policy.set_alarm(Alarm::kLightSensor, true, 0);
    const auto first = run(policy, 0, 12 * kHourMs);
    TEST_ASSERT_EQUAL(1, static_cast<int>(first.size()));
    const auto later = run(policy, 12 * kHourMs, 25 * kHourMs);
    TEST_ASSERT_EQUAL(2, static_cast<int>(later.size()));
    TEST_ASSERT_EQUAL(MessageKind::kReminder, later[0].kind);
    TEST_ASSERT_EQUAL(MessageKind::kReminder, later[1].kind);
}

void test_alarm_policy_more_than_limit_per_hour_are_held_back() {
    AlarmPolicySettings s = settings();
    s.max_per_hour = 2;
    s.debounce_ms = 0;
    AlarmPolicy policy(s);
    policy.set_alarm(Alarm::kTankEmpty, true, 0);
    policy.set_alarm(Alarm::kMoistureSensor, true, 0);
    policy.set_alarm(Alarm::kLightSensor, true, 0);
    const auto first_hour = run(policy, 0, kHourMs);
    TEST_ASSERT_EQUAL(2, static_cast<int>(first_hour.size()));
    const auto next = run(policy, kHourMs, kHourMs + kMinuteMs);
    TEST_ASSERT_EQUAL(1, static_cast<int>(next.size()));  // held message goes out later
    TEST_ASSERT_EQUAL(Alarm::kLightSensor, next[0].alarm);
}

void test_alarm_policy_resolve_before_raise_was_sent_sends_nothing() {
    AlarmPolicySettings s = settings();
    s.max_per_hour = 1;
    s.debounce_ms = 0;
    AlarmPolicy policy(s);
    policy.set_alarm(Alarm::kTankEmpty, true, 0);
    policy.set_alarm(Alarm::kLightSensor, true, 0);
    run(policy, 0, kMinuteMs);  // tank empty sent, light held by the rate limit
    policy.set_alarm(Alarm::kLightSensor, false, 2 * kMinuteMs);
    const auto later = run(policy, 2 * kMinuteMs, 3 * kHourMs);
    for (const AlarmMessage& m : later) {
        TEST_ASSERT_TRUE(m.alarm != Alarm::kLightSensor);
    }
}

void test_alarm_policy_reraise_after_resolve_sends_again() {
    AlarmPolicy policy(settings());
    policy.set_alarm(Alarm::kTankEmpty, true, 0);
    run(policy, 0, kMinuteMs);
    policy.set_alarm(Alarm::kTankEmpty, false, 2 * kMinuteMs);
    run(policy, 2 * kMinuteMs, 3 * kMinuteMs);
    policy.set_alarm(Alarm::kTankEmpty, true, 5 * kMinuteMs);
    const auto again = run(policy, 5 * kMinuteMs, 7 * kMinuteMs);
    TEST_ASSERT_EQUAL(1, static_cast<int>(again.size()));
    TEST_ASSERT_EQUAL(MessageKind::kRaised, again[0].kind);
}

void test_alarm_policy_sim_messages_start_with_prefix() {
    char text[200];
    const AlarmMessage m{Alarm::kTankEmpty, MessageKind::kRaised};
    autopot::format_alarm_message(m, true, text, sizeof(text));
    TEST_ASSERT_EQUAL(0, std::strncmp(text, "[SIM] ", 6));
    autopot::format_alarm_message(m, false, text, sizeof(text));
    TEST_ASSERT_NOT_EQUAL(0, std::strncmp(text, "[SIM]", 5));
}

void test_alarm_policy_texts_exist_for_every_alarm_and_kind_without_secrets() {
    const Alarm alarms[] = {Alarm::kTankEmpty, Alarm::kMoistureSensor, Alarm::kLightSensor};
    const MessageKind kinds[] = {MessageKind::kRaised, MessageKind::kReminder,
                                 MessageKind::kResolved};
    char text[200];
    for (const Alarm a : alarms) {
        for (const MessageKind k : kinds) {
            const size_t len = autopot::format_alarm_message({a, k}, true, text, sizeof(text));
            TEST_ASSERT_TRUE(len > 10);
            TEST_ASSERT_NULL(std::strstr(text, "token"));
            TEST_ASSERT_NULL(std::strstr(text, "chat"));
            TEST_ASSERT_NULL(std::strstr(text, "bot"));
        }
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_alarm_policy_event_reported_repeatedly_gives_one_message);
    RUN_TEST(test_alarm_policy_raise_waits_for_debounce);
    RUN_TEST(test_alarm_policy_flapping_shorter_than_debounce_sends_nothing);
    RUN_TEST(test_alarm_policy_resolve_sends_all_clear);
    RUN_TEST(test_alarm_policy_persistent_alarm_is_repeated_after_interval);
    RUN_TEST(test_alarm_policy_more_than_limit_per_hour_are_held_back);
    RUN_TEST(test_alarm_policy_resolve_before_raise_was_sent_sends_nothing);
    RUN_TEST(test_alarm_policy_reraise_after_resolve_sends_again);
    RUN_TEST(test_alarm_policy_sim_messages_start_with_prefix);
    RUN_TEST(test_alarm_policy_texts_exist_for_every_alarm_and_kind_without_secrets);
    return UNITY_END();
}
