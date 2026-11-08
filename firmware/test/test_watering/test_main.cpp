#include <unity.h>

#include "../support/fake_pump_driver.h"
#include "../support/fake_sensor_reader.h"
#include "config.h"
#include "watering.h"

using autopot::TickResult;
using autopot::WateringController;
using autopot::WateringEvent;
using autopot::WateringInputs;
using autopot::WateringSettings;
using autopot::WateringState;
using autopot::test::FakePumpDriver;
using autopot::test::FakeSensorReader;

namespace {

constexpr uint64_t kSecondMs = 1000;
constexpr uint64_t kMinuteMs = 60 * kSecondMs;

constexpr WateringInputs kDarkAllowed{true, true};
constexpr WateringInputs kBrightAllowed{false, true};
constexpr WateringInputs kDarkBlocked{true, false};

WateringSettings settings() {
    WateringSettings s = autopot::watering_settings(autopot::default_config());
    s.moisture.samples = 1;
    s.threshold_mv = 1900;
    s.hysteresis_mv = 120;
    s.rise_min_mv = 50;
    s.settle_ms = 15 * kMinuteMs;
    s.cycle_ms = 30 * kMinuteMs;
    s.portion_ml = 50;
    s.flow_ml_min = 120;  // 50 ml -> 25 s
    s.max_run_ms = 30 * kSecondMs;
    s.ramp_ms = 500;
    return s;
}

struct Rig {
    FakeSensorReader sensor;
    FakePumpDriver pump;
    WateringController controller;
    explicit Rig(const WateringSettings& s) : controller(s, sensor, pump) {}
    void soil(int32_t mv) { sensor.samples = {mv}; }
};

// Ticks every step_ms from start to end (exclusive); counts events of one kind.
int run(Rig& rig, uint64_t start, uint64_t end, uint64_t step_ms, const WateringInputs& in,
        WateringEvent count_event) {
    int count = 0;
    for (uint64_t t = start; t < end; t += step_ms) {
        if (rig.controller.tick(t, in).event == count_event) {
            ++count;
        }
    }
    return count;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_watering_settings_come_from_config() {
    const autopot::Config& c = autopot::default_config();
    const WateringSettings s = autopot::watering_settings(c);
    TEST_ASSERT_EQUAL_INT32(c.moist_thr_mv, s.threshold_mv);
    TEST_ASSERT_EQUAL_INT32(c.moist_hyst_mv, s.hysteresis_mv);
    TEST_ASSERT_EQUAL_INT32(c.rise_min_mv, s.rise_min_mv);
    TEST_ASSERT_EQUAL_UINT64(static_cast<uint64_t>(c.settle_s) * 1000, s.settle_ms);
    TEST_ASSERT_EQUAL_UINT64(static_cast<uint64_t>(c.cycle_s) * 1000, s.cycle_ms);
    TEST_ASSERT_EQUAL_INT32(c.portion_ml, s.portion_ml);
    TEST_ASSERT_EQUAL_INT32(c.pump_flow_mlmin, s.flow_ml_min);
    TEST_ASSERT_EQUAL_UINT32(c.pump_max_run_ms(), s.max_run_ms);
    TEST_ASSERT_EQUAL_UINT32(static_cast<uint32_t>(c.pump_ramp_ms), s.ramp_ms);
}

void test_watering_portion_runtime_from_flow() {
    TEST_ASSERT_EQUAL_UINT32(25000, autopot::portion_runtime_ms(50, 120));
    TEST_ASSERT_EQUAL_UINT32(60000, autopot::portion_runtime_ms(120, 120));
    TEST_ASSERT_EQUAL_UINT32(0, autopot::portion_runtime_ms(0, 120));
    TEST_ASSERT_EQUAL_UINT32(0, autopot::portion_runtime_ms(50, 0));
}

void test_watering_ramp_rises_linearly_to_full_power() {
    TEST_ASSERT_EQUAL_INT32(0, autopot::ramp_power_pct(0, 500));
    TEST_ASSERT_EQUAL_INT32(50, autopot::ramp_power_pct(250, 500));
    TEST_ASSERT_EQUAL_INT32(100, autopot::ramp_power_pct(500, 500));
    TEST_ASSERT_EQUAL_INT32(100, autopot::ramp_power_pct(9000, 500));
    TEST_ASSERT_EQUAL_INT32(100, autopot::ramp_power_pct(0, 0));
}

void test_watering_dry_and_dark_pumps_exactly_one_portion_then_waits() {
    Rig rig(settings());
    rig.soil(2100);
    const TickResult first = rig.controller.tick(0, kDarkAllowed);
    TEST_ASSERT_EQUAL(WateringEvent::kPumpStarted, first.event);
    TEST_ASSERT_EQUAL_UINT32(25000, first.run_ms);

    const int stops = run(rig, 100, 30 * kSecondMs, 100, kDarkAllowed, WateringEvent::kPumpStopped);
    TEST_ASSERT_EQUAL(1, stops);
    TEST_ASSERT_EQUAL(WateringState::kWaiting, rig.controller.state());
    TEST_ASSERT_EQUAL_INT32(0, rig.pump.power_pct);
    // no second start while waiting
    TEST_ASSERT_EQUAL(0, run(rig, 30 * kSecondMs, 10 * kMinuteMs, kSecondMs, kDarkAllowed,
                             WateringEvent::kPumpStarted));
}

void test_watering_pump_power_ramps_up_at_start() {
    Rig rig(settings());
    rig.soil(2100);
    rig.controller.tick(0, kDarkAllowed);
    rig.controller.tick(100, kDarkAllowed);
    const int32_t early = rig.pump.power_pct;
    rig.controller.tick(300, kDarkAllowed);
    const int32_t mid = rig.pump.power_pct;
    rig.controller.tick(600, kDarkAllowed);
    const int32_t full = rig.pump.power_pct;
    TEST_ASSERT_TRUE(early < mid);
    TEST_ASSERT_TRUE(mid < full);
    TEST_ASSERT_EQUAL_INT32(100, full);
}

void test_watering_never_exceeds_hard_max_runtime_even_for_large_portion() {
    WateringSettings s = settings();
    s.portion_ml = 500;  // 250 s at 120 ml/min
    Rig rig(s);
    rig.soil(2100);
    const TickResult first = rig.controller.tick(0, kDarkAllowed);
    TEST_ASSERT_EQUAL_UINT32(30 * kSecondMs, first.run_ms);
    run(rig, 100, 30 * kSecondMs, 100, kDarkAllowed, WateringEvent::kNone);
    TEST_ASSERT_TRUE(rig.pump.power_pct > 0);
    rig.controller.tick(30 * kSecondMs, kDarkAllowed);
    TEST_ASSERT_EQUAL_INT32(0, rig.pump.power_pct);
}

void test_watering_dry_and_bright_defers_and_pumps_in_next_dark_phase() {
    Rig rig(settings());
    rig.soil(2100);
    const TickResult first = rig.controller.tick(0, kBrightAllowed);
    TEST_ASSERT_EQUAL(WateringEvent::kDeferred, first.event);
    TEST_ASSERT_EQUAL_INT32(50, rig.controller.pending_water_ml());
    TEST_ASSERT_EQUAL(0, rig.pump.nonzero_commands);
    TEST_ASSERT_EQUAL(0, run(rig, kMinuteMs, 20 * kMinuteMs, kMinuteMs, kBrightAllowed,
                             WateringEvent::kPumpStarted));
    const TickResult dark = rig.controller.tick(20 * kMinuteMs, kDarkAllowed);
    TEST_ASSERT_EQUAL(WateringEvent::kPumpStarted, dark.event);
    TEST_ASSERT_EQUAL_INT32(0, rig.controller.pending_water_ml());
}

void test_watering_wet_soil_does_not_pump() {
    Rig rig(settings());
    rig.soil(1500);
    TEST_ASSERT_EQUAL(
        0, run(rig, 0, 6 * 60 * kMinuteMs, kMinuteMs, kDarkAllowed, WateringEvent::kPumpStarted));
    TEST_ASSERT_EQUAL(0, rig.pump.nonzero_commands);
}

void test_watering_values_inside_hysteresis_do_not_toggle() {
    Rig rig(settings());
    rig.soil(1950);  // inside 1780..2020, starting without demand
    TEST_ASSERT_EQUAL(
        0, run(rig, 0, 4 * 60 * kMinuteMs, kMinuteMs, kDarkAllowed, WateringEvent::kPumpStarted));
    TEST_ASSERT_FALSE(rig.controller.demand());
}

void test_watering_demand_stays_on_inside_hysteresis_until_below_band() {
    Rig rig(settings());
    rig.soil(2100);
    rig.controller.tick(0, kBrightAllowed);  // demand on
    TEST_ASSERT_TRUE(rig.controller.demand());
    rig.soil(1850);  // inside band: keep demand
    rig.controller.tick(30 * kMinuteMs, kBrightAllowed);
    TEST_ASSERT_TRUE(rig.controller.demand());
    rig.soil(1700);  // below band: demand off, pending cleared
    rig.controller.tick(60 * kMinuteMs, kBrightAllowed);
    TEST_ASSERT_FALSE(rig.controller.demand());
    TEST_ASSERT_EQUAL_INT32(0, rig.controller.pending_water_ml());
}

void test_watering_evaluate_reports_moisture_rose() {
    Rig rig(settings());
    rig.soil(2100);
    rig.controller.tick(0, kDarkAllowed);
    run(rig, 100, 30 * kSecondMs, 100, kDarkAllowed, WateringEvent::kNone);
    rig.soil(1800);
    const int rose = run(rig, 30 * kSecondMs, 20 * kMinuteMs, kSecondMs, kDarkAllowed,
                         WateringEvent::kMoistureRose);
    TEST_ASSERT_EQUAL(1, rose);
    TEST_ASSERT_EQUAL(WateringState::kCooldown, rig.controller.state());
}

void test_watering_evaluate_reports_no_rise() {
    Rig rig(settings());
    rig.soil(2100);
    rig.controller.tick(0, kDarkAllowed);
    run(rig, 100, 30 * kSecondMs, 100, kDarkAllowed, WateringEvent::kNone);
    rig.soil(2080);  // fell by only 20 mV < rise_min_mv
    const int no_rise =
        run(rig, 30 * kSecondMs, 20 * kMinuteMs, kSecondMs, kDarkAllowed, WateringEvent::kNoRise);
    TEST_ASSERT_EQUAL(1, no_rise);
}

void test_watering_evaluate_waits_for_settle_time() {
    Rig rig(settings());
    rig.soil(2100);
    rig.controller.tick(0, kDarkAllowed);
    run(rig, 100, 30 * kSecondMs, 100, kDarkAllowed, WateringEvent::kNone);
    rig.soil(1800);
    // pump stopped at 25 s, settle 15 min -> no evaluation before 15:25
    TEST_ASSERT_EQUAL(0, run(rig, 30 * kSecondMs, 15 * kMinuteMs + 24 * kSecondMs, kSecondMs,
                             kDarkAllowed, WateringEvent::kMoistureRose));
}

void test_watering_next_measurement_after_cycle_time() {
    Rig rig(settings());
    rig.soil(1500);
    TEST_ASSERT_EQUAL(WateringEvent::kMeasured, rig.controller.tick(0, kDarkAllowed).event);
    TEST_ASSERT_EQUAL(WateringEvent::kNone,
                      rig.controller.tick(30 * kMinuteMs - 1, kDarkAllowed).event);
    TEST_ASSERT_EQUAL(WateringEvent::kMeasured,
                      rig.controller.tick(30 * kMinuteMs, kDarkAllowed).event);
}

void test_watering_blocked_pump_never_starts() {
    Rig rig(settings());
    rig.soil(2100);
    const TickResult first = rig.controller.tick(0, kDarkBlocked);
    TEST_ASSERT_EQUAL(WateringEvent::kBlocked, first.event);
    run(rig, kMinuteMs, 3 * 60 * kMinuteMs, kMinuteMs, kDarkBlocked, WateringEvent::kNone);
    TEST_ASSERT_EQUAL(0, rig.pump.nonzero_commands);
}

void test_watering_block_during_run_stops_pump_immediately() {
    Rig rig(settings());
    rig.soil(2100);
    rig.controller.tick(0, kDarkAllowed);
    rig.controller.tick(1000, kDarkAllowed);
    TEST_ASSERT_TRUE(rig.pump.power_pct > 0);
    rig.controller.tick(1100, kDarkBlocked);
    TEST_ASSERT_EQUAL_INT32(0, rig.pump.power_pct);
}

void test_watering_sensor_fault_reports_and_does_not_pump() {
    Rig rig(settings());
    rig.soil(20);  // unplugged
    const TickResult r = rig.controller.tick(0, kDarkAllowed);
    TEST_ASSERT_EQUAL(WateringEvent::kSensorFault, r.event);
    TEST_ASSERT_TRUE(r.has_reading);
    TEST_ASSERT_EQUAL(0, rig.pump.nonzero_commands);
}

void test_pumped_ml_from_runtime() {
    TEST_ASSERT_EQUAL_INT32(50, autopot::pumped_ml(25000, 120));
    TEST_ASSERT_EQUAL_INT32(60, autopot::pumped_ml(30000, 120));  // clamped 100 ml request
    TEST_ASSERT_EQUAL_INT32(0, autopot::pumped_ml(0, 120));
    TEST_ASSERT_EQUAL_INT32(0, autopot::pumped_ml(25000, 0));
    TEST_ASSERT_EQUAL_INT32(120, autopot::pumped_ml(60000, 120));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_watering_settings_come_from_config);
    RUN_TEST(test_watering_portion_runtime_from_flow);
    RUN_TEST(test_watering_ramp_rises_linearly_to_full_power);
    RUN_TEST(test_watering_dry_and_dark_pumps_exactly_one_portion_then_waits);
    RUN_TEST(test_watering_pump_power_ramps_up_at_start);
    RUN_TEST(test_watering_never_exceeds_hard_max_runtime_even_for_large_portion);
    RUN_TEST(test_watering_dry_and_bright_defers_and_pumps_in_next_dark_phase);
    RUN_TEST(test_watering_wet_soil_does_not_pump);
    RUN_TEST(test_watering_values_inside_hysteresis_do_not_toggle);
    RUN_TEST(test_watering_demand_stays_on_inside_hysteresis_until_below_band);
    RUN_TEST(test_watering_evaluate_reports_moisture_rose);
    RUN_TEST(test_watering_evaluate_reports_no_rise);
    RUN_TEST(test_watering_evaluate_waits_for_settle_time);
    RUN_TEST(test_watering_next_measurement_after_cycle_time);
    RUN_TEST(test_watering_blocked_pump_never_starts);
    RUN_TEST(test_watering_block_during_run_stops_pump_immediately);
    RUN_TEST(test_watering_sensor_fault_reports_and_does_not_pump);
    RUN_TEST(test_pumped_ml_from_runtime);
    return UNITY_END();
}
