#include <unity.h>

#include "config.h"
#include "light_gate.h"

using autopot::GateState;
using autopot::LightFault;
using autopot::LightGate;
using autopot::LightGateOutput;
using autopot::LightGateSettings;

namespace {

constexpr uint64_t kMinuteMs = 60ULL * 1000ULL;
constexpr uint64_t kHourMs = 60ULL * kMinuteMs;
constexpr int32_t kNoClock = -1;

LightGateSettings settings() {
    LightGateSettings s;
    s.dark_pct = 30;
    s.confirm_samples = 2;
    s.dark_abs_mv = 300;
    s.saturated_mv = 3000;
    s.failsafe = autopot::LightFailsafe::kTimeWindow;
    s.window_start_min = 60;  // 01:00
    s.window_end_min = 300;   // 05:00
    return s;
}

// Feeds one sample per hour from start_h (inclusive) to end_h (exclusive).
LightGateOutput feed_hourly(LightGate& gate, uint64_t start_h, uint64_t end_h, int32_t mv) {
    LightGateOutput out{};
    for (uint64_t h = start_h; h < end_h; ++h) {
        out = gate.update(mv, h * kHourMs, kNoClock);
    }
    return out;
}

// 24 h history with one real day/night change: 18 h at bright_mv, 6 h dark (100 mV),
// then bright again at hour 24. Afterwards the rolling max is bright_mv and no fault is set.
void feed_day_with_night(LightGate& gate, int32_t bright_mv) {
    feed_hourly(gate, 0, 18, bright_mv);
    feed_hourly(gate, 18, 24, 100);
    feed_hourly(gate, 24, 25, bright_mv);
}

// 18 h bright (2000 mV) / 6 h dark (100 mV) photoperiod, one sample every 30 min.
LightGateOutput feed_photoperiod(LightGate& gate, uint64_t days, int32_t clock_offset_min = 0) {
    LightGateOutput out{};
    for (uint64_t step = 0; step < days * 48; ++step) {
        const uint64_t t = step * 30 * kMinuteMs;
        const uint64_t hour_of_day = (t / kHourMs) % 24;
        const int32_t mv = hour_of_day < 18 ? 2000 : 100;
        const int32_t minute = static_cast<int32_t>((t / kMinuteMs + clock_offset_min) % 1440);
        out = gate.update(mv, t, minute);
    }
    return out;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_light_gate_settings_come_from_config() {
    const autopot::Config& config = autopot::default_config();
    const LightGateSettings s = autopot::light_gate_settings(config);
    TEST_ASSERT_EQUAL_INT32(config.light_dark_pct, s.dark_pct);
    TEST_ASSERT_EQUAL_INT32(config.light_confirm, s.confirm_samples);
    TEST_ASSERT_EQUAL_INT32(config.light_dark_mv, s.dark_abs_mv);
    TEST_ASSERT_EQUAL_INT32(config.light_sat_mv, s.saturated_mv);
    TEST_ASSERT_EQUAL(config.light_failsafe(), s.failsafe);
    TEST_ASSERT_EQUAL_INT32(config.fs_win_start, s.window_start_min);
    TEST_ASSERT_EQUAL_INT32(config.fs_win_end, s.window_end_min);
}

void test_light_gate_starts_bright_and_blocks_watering() {
    LightGate gate(settings());
    const LightGateOutput out = gate.update(2000, 0, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kBright, out.state);
    TEST_ASSERT_FALSE(out.watering_allowed);
    TEST_ASSERT_EQUAL(LightFault::kNone, out.fault);
}

void test_light_gate_dark_below_fraction_of_24h_max_needs_two_confirmations() {
    LightGate gate(settings());
    feed_day_with_night(gate, 2000);  // 24 h history, max 2000 -> threshold 600 mV
    LightGateOutput out = gate.update(500, 25 * kHourMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kBright, out.state);
    out = gate.update(500, 25 * kHourMs + 10 * kMinuteMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kDark, out.state);
    TEST_ASSERT_TRUE(out.watering_allowed);
}

void test_light_gate_value_above_fraction_stays_bright() {
    LightGate gate(settings());
    feed_day_with_night(gate, 2000);
    gate.update(700, 25 * kHourMs, kNoClock);
    const LightGateOutput out = gate.update(700, 26 * kHourMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kBright, out.state);
}

void test_light_gate_single_bright_reading_resets_confirmation() {
    LightGate gate(settings());
    feed_day_with_night(gate, 2000);
    gate.update(500, 25 * kHourMs, kNoClock);
    gate.update(1800, 25 * kHourMs + kMinuteMs, kNoClock);
    const LightGateOutput out = gate.update(500, 25 * kHourMs + 2 * kMinuteMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kBright, out.state);
}

void test_light_gate_bright_reading_ends_dark_immediately() {
    LightGate gate(settings());
    feed_day_with_night(gate, 2000);
    gate.update(100, 25 * kHourMs, kNoClock);
    gate.update(100, 25 * kHourMs + kMinuteMs, kNoClock);
    const LightGateOutput out = gate.update(1800, 25 * kHourMs + 2 * kMinuteMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kBright, out.state);
    TEST_ASSERT_FALSE(out.watering_allowed);
}

void test_light_gate_values_older_than_24h_drop_out_of_max() {
    LightGate gate(settings());
    gate.update(3000, 0, kNoClock);
    feed_hourly(gate, 1, 24, 1000);
    TEST_ASSERT_EQUAL_INT32(3000, gate.rolling_max_mv(23 * kHourMs));
    feed_hourly(gate, 24, 26, 1000);
    TEST_ASSERT_EQUAL_INT32(1000, gate.rolling_max_mv(25 * kHourMs));
}

void test_light_gate_old_max_no_longer_drives_threshold() {
    LightGate gate(settings());
    gate.update(3000, 0, kNoClock);
    feed_hourly(gate, 1, 18, 1000);
    feed_hourly(gate, 18, 24, 100);   // night: real day/night change, no fault
    feed_hourly(gate, 24, 26, 1000);  // 3000 from hour 0 has dropped out -> threshold 300 mV
    gate.update(400, 26 * kHourMs, kNoClock);
    const LightGateOutput out = gate.update(400, 26 * kHourMs + kMinuteMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kBright, out.state);
}

void test_light_gate_absolute_limit_applies_without_24h_history() {
    LightGate gate(settings());
    gate.update(2000, 0, kNoClock);
    // 30 % of 2000 would be 600, but without 24 h history only the absolute 300 mV counts.
    gate.update(500, kHourMs, kNoClock);
    LightGateOutput out = gate.update(500, 2 * kHourMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kBright, out.state);
    gate.update(250, 3 * kHourMs, kNoClock);
    out = gate.update(250, 4 * kHourMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kDark, out.state);
}

void test_light_gate_open_circuit_zero_volt_counts_as_dark() {
    LightGate gate(settings());
    gate.update(0, 0, kNoClock);
    const LightGateOutput out = gate.update(0, kMinuteMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kDark, out.state);
    TEST_ASSERT_TRUE(out.watering_allowed);
}

void test_light_gate_normal_photoperiod_has_no_fault() {
    LightGate gate(settings());
    const LightGateOutput out = feed_photoperiod(gate, 4);
    TEST_ASSERT_EQUAL(LightFault::kNone, out.fault);
    TEST_ASSERT_EQUAL(GateState::kDark, out.state);  // last sample is in the dark phase
}

void test_light_gate_no_change_for_24h_while_bright_sets_fault_and_failsafe() {
    LightGate gate(settings());
    LightGateOutput out = feed_hourly(gate, 0, 24, 1500);
    TEST_ASSERT_EQUAL(LightFault::kNone, out.fault);
    out = gate.update(1500, 24 * kHourMs, kNoClock);
    TEST_ASSERT_EQUAL(LightFault::kNoDayNightChange, out.fault);
    TEST_ASSERT_EQUAL(GateState::kFailsafe, out.state);
}

void test_light_gate_saturated_for_24h_sets_saturated_fault() {
    LightGate gate(settings());
    const LightGateOutput out = feed_hourly(gate, 0, 25, 3200);
    TEST_ASSERT_EQUAL(LightFault::kSaturated, out.fault);
    TEST_ASSERT_EQUAL(GateState::kFailsafe, out.state);
}

void test_light_gate_stuck_dark_sets_fault_but_keeps_watering_allowed() {
    LightGate gate(settings());
    const LightGateOutput out = feed_hourly(gate, 0, 25, 0);
    TEST_ASSERT_EQUAL(LightFault::kNoDayNightChange, out.fault);
    TEST_ASSERT_EQUAL(GateState::kDark, out.state);
    TEST_ASSERT_TRUE(out.watering_allowed);
}

void test_light_gate_failsafe_time_window_allows_only_inside_window() {
    LightGate gate(settings());
    feed_hourly(gate, 0, 25, 1500);
    TEST_ASSERT_FALSE(gate.update(1500, 25 * kHourMs, 59).watering_allowed);
    TEST_ASSERT_TRUE(gate.update(1500, 25 * kHourMs + 1, 60).watering_allowed);
    TEST_ASSERT_TRUE(gate.update(1500, 25 * kHourMs + 2, 299).watering_allowed);
    TEST_ASSERT_FALSE(gate.update(1500, 25 * kHourMs + 3, 300).watering_allowed);
}

void test_light_gate_failsafe_window_can_wrap_past_midnight() {
    LightGateSettings s = settings();
    s.window_start_min = 22 * 60;
    s.window_end_min = 2 * 60;
    LightGate gate(s);
    feed_hourly(gate, 0, 25, 1500);
    TEST_ASSERT_TRUE(gate.update(1500, 25 * kHourMs, 23 * 60).watering_allowed);
    TEST_ASSERT_TRUE(gate.update(1500, 25 * kHourMs + 1, 30).watering_allowed);
    TEST_ASSERT_FALSE(gate.update(1500, 25 * kHourMs + 2, 12 * 60).watering_allowed);
}

void test_light_gate_failsafe_time_window_without_clock_blocks() {
    LightGate gate(settings());
    feed_hourly(gate, 0, 25, 1500);
    const LightGateOutput out = gate.update(1500, 25 * kHourMs, kNoClock);
    TEST_ASSERT_EQUAL(GateState::kFailsafe, out.state);
    TEST_ASSERT_FALSE(out.watering_allowed);
}

void test_light_gate_failsafe_block_never_allows() {
    LightGateSettings s = settings();
    s.failsafe = autopot::LightFailsafe::kBlock;
    LightGate gate(s);
    feed_hourly(gate, 0, 25, 1500);
    TEST_ASSERT_FALSE(gate.update(1500, 25 * kHourMs, 120).watering_allowed);
}

void test_light_gate_fault_clears_after_day_night_change() {
    LightGate gate(settings());
    feed_hourly(gate, 0, 25, 1500);
    gate.update(100, 25 * kHourMs, kNoClock);
    const LightGateOutput out = gate.update(100, 25 * kHourMs + kMinuteMs, kNoClock);
    TEST_ASSERT_EQUAL(LightFault::kNone, out.fault);
    TEST_ASSERT_EQUAL(GateState::kDark, out.state);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_light_gate_settings_come_from_config);
    RUN_TEST(test_light_gate_starts_bright_and_blocks_watering);
    RUN_TEST(test_light_gate_dark_below_fraction_of_24h_max_needs_two_confirmations);
    RUN_TEST(test_light_gate_value_above_fraction_stays_bright);
    RUN_TEST(test_light_gate_single_bright_reading_resets_confirmation);
    RUN_TEST(test_light_gate_bright_reading_ends_dark_immediately);
    RUN_TEST(test_light_gate_values_older_than_24h_drop_out_of_max);
    RUN_TEST(test_light_gate_old_max_no_longer_drives_threshold);
    RUN_TEST(test_light_gate_absolute_limit_applies_without_24h_history);
    RUN_TEST(test_light_gate_open_circuit_zero_volt_counts_as_dark);
    RUN_TEST(test_light_gate_normal_photoperiod_has_no_fault);
    RUN_TEST(test_light_gate_no_change_for_24h_while_bright_sets_fault_and_failsafe);
    RUN_TEST(test_light_gate_saturated_for_24h_sets_saturated_fault);
    RUN_TEST(test_light_gate_stuck_dark_sets_fault_but_keeps_watering_allowed);
    RUN_TEST(test_light_gate_failsafe_time_window_allows_only_inside_window);
    RUN_TEST(test_light_gate_failsafe_window_can_wrap_past_midnight);
    RUN_TEST(test_light_gate_failsafe_time_window_without_clock_blocks);
    RUN_TEST(test_light_gate_failsafe_block_never_allows);
    RUN_TEST(test_light_gate_fault_clears_after_day_night_change);
    return UNITY_END();
}
