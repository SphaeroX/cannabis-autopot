#include <unity.h>

#include "../support/fake_notifier.h"
#include "config.h"
#include "plant_sim.h"
#include "runtime.h"

using autopot::AcceleratedClock;
using autopot::LightOverride;
using autopot::PlantModel;
using autopot::PlantSimParams;
using autopot::test::FakeNotifier;

namespace {

constexpr uint64_t kMinuteMs = 60ULL * 1000ULL;
constexpr uint64_t kHourMs = 60ULL * kMinuteMs;

PlantSimParams params() {
    PlantSimParams p;
    p.start_soil_mv = 1800;
    p.start_minute_of_day = 12 * 60;  // noon, lights on
    return p;
}

}  // namespace

void setUp() {}
void tearDown() {}

// --- soil model -----------------------------------------------------------

void test_plant_sim_soil_dries_monotonically_without_water() {
    PlantModel model(params());
    int32_t last = model.soil_mv();
    for (uint64_t h = 1; h <= 24; ++h) {
        model.advance(h * kHourMs);
        TEST_ASSERT_TRUE(model.soil_mv() >= last);
        last = model.soil_mv();
    }
    TEST_ASSERT_TRUE(last > params().start_soil_mv);
}

void test_plant_sim_soil_dries_faster_in_light() {
    PlantSimParams p = params();
    PlantModel bright(p);
    bright.set_light_override(LightOverride::kBright);
    PlantModel dark(p);
    dark.set_light_override(LightOverride::kDark);
    bright.advance(6 * kHourMs);
    dark.advance(6 * kHourMs);
    TEST_ASSERT_TRUE(bright.soil_mv() - p.start_soil_mv > dark.soil_mv() - p.start_soil_mv);
}

void test_plant_sim_pumped_water_lowers_mv_only_after_delay() {
    PlantSimParams p = params();
    p.dry_rate_light_mv_h = 0;
    p.dry_rate_dark_mv_h = 0;
    PlantModel model(p);
    model.set_pump_power(100);
    model.advance(25 * 1000);  // 25 s at 120 ml/min = 50 ml
    model.set_pump_power(0);
    TEST_ASSERT_INT32_WITHIN(1, 50, model.pumped_total_ml());
    model.advance(25 * 1000 + p.wet_front_delay_ms - kMinuteMs);
    TEST_ASSERT_EQUAL_INT32(p.start_soil_mv, model.soil_mv());
    model.advance(25 * 1000 + p.wet_front_delay_ms + kMinuteMs);
    // 40 of the 50 ml are absorbed (20 % runoff); derived from the model parameters.
    const int32_t drop = 50 * (100 - p.runoff_pct) / 100 * p.mv_per_ml;
    TEST_ASSERT_TRUE(drop >= 50);  // still a clear rise for the evaluation (rise_min_mv)
    TEST_ASSERT_TRUE(model.soil_mv() <= p.start_soil_mv - drop + 2);
}

void test_plant_sim_pumping_lowers_tank_and_runoff_returns() {
    PlantSimParams p = params();
    p.tank_ml = 1000;
    PlantModel model(p);
    model.set_pump_power(100);
    model.advance(25 * 1000);
    model.set_pump_power(0);
    TEST_ASSERT_INT32_WITHIN(1, 950, model.tank_ml());
    model.advance(25 * 1000 + p.wet_front_delay_ms + kMinuteMs);
    TEST_ASSERT_INT32_WITHIN(1, 960, model.tank_ml());  // 20 % of 50 ml back
}

void test_plant_sim_only_the_absorbed_share_wets_the_soil() {
    PlantSimParams p = params();
    p.dry_rate_light_mv_h = 0;
    p.dry_rate_dark_mv_h = 0;
    PlantModel model(p);
    model.set_pump_power(100);
    model.advance(25 * 1000);  // 50 ml
    model.set_pump_power(0);
    model.advance(25 * 1000 + p.wet_front_delay_ms + kMinuteMs);
    // 20 % runs back to the tank, so only 40 ml reach the soil (not the full 50 ml).
    const int32_t expected = p.start_soil_mv - 50 * (100 - p.runoff_pct) / 100 * p.mv_per_ml;
    TEST_ASSERT_INT32_WITHIN(2, expected, model.soil_mv());
}

void test_plant_sim_empty_tank_delivers_no_water() {
    PlantSimParams p = params();
    p.dry_rate_light_mv_h = 0;
    PlantModel model(p);
    model.set_tank_ml(0);
    model.set_pump_power(100);
    model.advance(25 * 1000);
    model.set_pump_power(0);
    model.advance(30 * kMinuteMs);
    TEST_ASSERT_EQUAL_INT32(0, model.pumped_total_ml());
    TEST_ASSERT_EQUAL_INT32(p.start_soil_mv, model.soil_mv());
}

void test_plant_sim_half_power_delivers_half_flow() {
    PlantModel model(params());
    model.set_pump_power(50);
    model.advance(30 * 1000);
    TEST_ASSERT_INT32_WITHIN(1, 30, model.pumped_total_ml());
}

// --- light model ----------------------------------------------------------

void test_plant_sim_photoperiod_18_6() {
    PlantSimParams p = params();
    p.start_minute_of_day = 0;
    PlantModel model(p);
    int bright_hours = 0;
    for (uint64_t h = 0; h < 24; ++h) {
        model.advance(h * kHourMs + 30 * kMinuteMs);
        if (model.light_mv() > 1000) {
            ++bright_hours;
        }
    }
    TEST_ASSERT_EQUAL(18, bright_hours);
    model.advance(24 * kHourMs + 3 * kHourMs);  // 03:00 -> dark
    TEST_ASSERT_TRUE(model.light_mv() < 300);
}

void test_plant_sim_light_override() {
    PlantModel model(params());  // noon: bright
    model.set_light_override(LightOverride::kDark);
    TEST_ASSERT_TRUE(model.light_mv() < 300);
    model.set_light_override(LightOverride::kAuto);
    TEST_ASSERT_TRUE(model.light_mv() > 1000);
}

void test_plant_sim_minutes_of_day_follow_sim_time() {
    PlantModel model(params());
    TEST_ASSERT_EQUAL_INT32(12 * 60, model.minutes_of_day(0));
    TEST_ASSERT_EQUAL_INT32(13 * 60 + 30, model.minutes_of_day(90 * kMinuteMs));
    TEST_ASSERT_EQUAL_INT32(0, model.minutes_of_day(12 * kHourMs));
}

// --- clock and faults -----------------------------------------------------

void test_plant_sim_factor_60_turns_one_minute_into_one_hour() {
    AcceleratedClock clock(60);
    TEST_ASSERT_EQUAL_UINT64(0, clock.now(0));
    TEST_ASSERT_EQUAL_UINT64(kHourMs, clock.now(kMinuteMs));
}

void test_plant_sim_factor_change_keeps_time_continuous() {
    AcceleratedClock clock(60);
    clock.set_factor(1, kMinuteMs);  // at 1 real minute = 1 sim hour
    TEST_ASSERT_EQUAL_UINT64(kHourMs, clock.now(kMinuteMs));
    TEST_ASSERT_EQUAL_UINT64(kHourMs + kMinuteMs, clock.now(2 * kMinuteMs));
    TEST_ASSERT_EQUAL_UINT32(1, clock.factor());
}

void test_plant_sim_injected_faults_trigger_detection() {
    const autopot::Config& config = autopot::default_config();
    PlantModel model(params());
    model.set_moisture_unplugged(true);
    TEST_ASSERT_TRUE(model.sensor_mv() < config.sens_min_mv);
    model.set_light_fault(autopot::SimLightFault::kSaturated);
    TEST_ASSERT_TRUE(model.light_mv() >= config.light_sat_mv);
    model.set_light_fault(autopot::SimLightFault::kOpen);
    TEST_ASSERT_EQUAL_INT32(0, model.light_mv());
    model.set_moisture_unplugged(false);
    TEST_ASSERT_EQUAL_INT32(model.soil_mv(), model.sensor_mv());
}

// --- end to end: control logic + model --------------------------------------

struct SimRun {
    int pump_starts = 0;
    int pump_starts_in_light = 0;
    bool tank_empty_seen = false;
};

SimRun run_days(PlantModel& model, FakeNotifier& notifier, uint64_t days, uint64_t empty_at_ms) {
    autopot::SimSensorReader sensor(model);
    autopot::SimLightSensor light(model);
    autopot::SimPumpDriver pump(model);
    autopot::Runtime runtime(autopot::default_config(), sensor, light, pump, notifier);
    SimRun run;
    for (uint64_t t = 0; t < days * 24 * kHourMs; t += 1000) {
        if (t == empty_at_ms) {
            model.set_tank_ml(0);
        }
        model.advance(t);
        const autopot::RuntimeOutput out = runtime.tick(t, model.minutes_of_day(t), false);
        if (out.watering.event == autopot::WateringEvent::kPumpStarted) {
            ++run.pump_starts;
            if (model.lights_on(t)) {
                ++run.pump_starts_in_light;
            }
        }
        if (out.status == autopot::SystemStatus::kTankEmpty) {
            run.tank_empty_seen = true;
        }
    }
    return run;
}

void test_plant_sim_three_days_water_only_in_dark_phases() {
    PlantSimParams p;  // defaults: start 20:00, dry soil
    PlantModel model(p);
    FakeNotifier notifier;
    const SimRun run = run_days(model, notifier, 3, UINT64_MAX);
    TEST_ASSERT_TRUE(run.pump_starts >= 1);
    TEST_ASSERT_EQUAL(0, run.pump_starts_in_light);
    TEST_ASSERT_FALSE(run.tank_empty_seen);
    TEST_ASSERT_EQUAL(0, notifier.raised_count(autopot::Alarm::kTankEmpty));
}

void test_plant_sim_three_days_empty_tank_gives_exactly_one_alarm() {
    PlantSimParams p;
    PlantModel model(p);
    FakeNotifier notifier;
    const SimRun run = run_days(model, notifier, 3, 24 * kHourMs);
    TEST_ASSERT_TRUE(run.tank_empty_seen);
    TEST_ASSERT_EQUAL(1, notifier.raised_count(autopot::Alarm::kTankEmpty));
    TEST_ASSERT_EQUAL(0, run.pump_starts_in_light);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_plant_sim_soil_dries_monotonically_without_water);
    RUN_TEST(test_plant_sim_soil_dries_faster_in_light);
    RUN_TEST(test_plant_sim_pumped_water_lowers_mv_only_after_delay);
    RUN_TEST(test_plant_sim_pumping_lowers_tank_and_runoff_returns);
    RUN_TEST(test_plant_sim_only_the_absorbed_share_wets_the_soil);
    RUN_TEST(test_plant_sim_empty_tank_delivers_no_water);
    RUN_TEST(test_plant_sim_half_power_delivers_half_flow);
    RUN_TEST(test_plant_sim_photoperiod_18_6);
    RUN_TEST(test_plant_sim_light_override);
    RUN_TEST(test_plant_sim_minutes_of_day_follow_sim_time);
    RUN_TEST(test_plant_sim_factor_60_turns_one_minute_into_one_hour);
    RUN_TEST(test_plant_sim_factor_change_keeps_time_continuous);
    RUN_TEST(test_plant_sim_injected_faults_trigger_detection);
    RUN_TEST(test_plant_sim_three_days_water_only_in_dark_phases);
    RUN_TEST(test_plant_sim_three_days_empty_tank_gives_exactly_one_alarm);
    return UNITY_END();
}
