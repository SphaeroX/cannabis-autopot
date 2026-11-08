#include <unity.h>

#include "pump_safety.h"

using autopot::PumpSafety;

namespace {
constexpr uint32_t kMaxRuntimeMs = 30000;
}

void setUp() {}
void tearDown() {}

void test_pump_safety_starts_off() {
    const PumpSafety safety(kMaxRuntimeMs);
    TEST_ASSERT_FALSE(safety.is_on(0));
    TEST_ASSERT_FALSE(safety.is_on(1000000));
}

void test_pump_safety_runs_for_requested_time_below_maximum() {
    PumpSafety safety(kMaxRuntimeMs);
    TEST_ASSERT_EQUAL_UINT32(5000, safety.start(5000, 100));
    TEST_ASSERT_TRUE(safety.is_on(100));
    TEST_ASSERT_TRUE(safety.is_on(5099));
    TEST_ASSERT_FALSE(safety.is_on(5100));
}

void test_pump_safety_clamps_requested_time_to_maximum() {
    PumpSafety safety(kMaxRuntimeMs);
    TEST_ASSERT_EQUAL_UINT32(kMaxRuntimeMs, safety.start(10 * kMaxRuntimeMs, 0));
    TEST_ASSERT_TRUE(safety.is_on(kMaxRuntimeMs - 1));
}

void test_pump_safety_zero_request_is_off() {
    PumpSafety safety(kMaxRuntimeMs);
    TEST_ASSERT_EQUAL_UINT32(0, safety.start(0, 0));
    TEST_ASSERT_FALSE(safety.is_on(0));
}

void test_pump_safety_negative_request_is_off() {
    PumpSafety safety(kMaxRuntimeMs);
    TEST_ASSERT_EQUAL_UINT32(0, safety.start(-500, 0));
    TEST_ASSERT_FALSE(safety.is_on(0));
}

void test_pump_safety_negative_request_stops_a_running_pump() {
    PumpSafety safety(kMaxRuntimeMs);
    safety.start(5000, 0);
    safety.start(-1, 10);
    TEST_ASSERT_FALSE(safety.is_on(10));
}

void test_pump_safety_turns_off_after_maximum_without_stop_command() {
    PumpSafety safety(kMaxRuntimeMs);
    safety.start(kMaxRuntimeMs, 1000);
    TEST_ASSERT_TRUE(safety.is_on(1000 + kMaxRuntimeMs - 1));
    TEST_ASSERT_FALSE(safety.is_on(1000 + kMaxRuntimeMs));
    TEST_ASSERT_FALSE(safety.is_on(1000 + 100 * static_cast<uint64_t>(kMaxRuntimeMs)));
}

void test_pump_safety_stop_turns_off_immediately() {
    PumpSafety safety(kMaxRuntimeMs);
    safety.start(5000, 0);
    safety.stop();
    TEST_ASSERT_FALSE(safety.is_on(1));
}

void test_pump_safety_zero_maximum_never_runs() {
    PumpSafety safety(0);
    TEST_ASSERT_EQUAL_UINT32(0, safety.start(5000, 0));
    TEST_ASSERT_FALSE(safety.is_on(0));
}

void test_pump_safety_restart_does_not_extend_beyond_new_maximum_window() {
    PumpSafety safety(kMaxRuntimeMs);
    safety.start(kMaxRuntimeMs, 0);
    TEST_ASSERT_EQUAL_UINT32(kMaxRuntimeMs, safety.start(10 * kMaxRuntimeMs, 20000));
    TEST_ASSERT_TRUE(safety.is_on(20000 + kMaxRuntimeMs - 1));
    TEST_ASSERT_FALSE(safety.is_on(20000 + kMaxRuntimeMs));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_pump_safety_starts_off);
    RUN_TEST(test_pump_safety_runs_for_requested_time_below_maximum);
    RUN_TEST(test_pump_safety_clamps_requested_time_to_maximum);
    RUN_TEST(test_pump_safety_zero_request_is_off);
    RUN_TEST(test_pump_safety_negative_request_is_off);
    RUN_TEST(test_pump_safety_negative_request_stops_a_running_pump);
    RUN_TEST(test_pump_safety_turns_off_after_maximum_without_stop_command);
    RUN_TEST(test_pump_safety_stop_turns_off_immediately);
    RUN_TEST(test_pump_safety_zero_maximum_never_runs);
    RUN_TEST(test_pump_safety_restart_does_not_extend_beyond_new_maximum_window);
    return UNITY_END();
}
