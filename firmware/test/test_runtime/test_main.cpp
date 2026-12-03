#include <unity.h>

#include "../support/fake_config_store.h"
#include "../support/fake_notifier.h"
#include "../support/fake_pump_driver.h"
#include "config.h"
#include "plant_sim.h"
#include "runtime.h"
#include "sim_command.h"
#include "sim_step.h"

using autopot::AcceleratedClock;
using autopot::OperatingMode;
using autopot::PlantModel;
using autopot::PlantSimParams;
using autopot::SimCommand;
using autopot::SimCommandKind;
using autopot::test::FakeConfigStore;
using autopot::test::FakeNotifier;
using autopot::test::FakePumpDriver;

namespace {
constexpr uint64_t kMinuteMs = 60ULL * 1000ULL;
constexpr uint64_t kHourMs = 60ULL * kMinuteMs;
}  // namespace

void setUp() {}
void tearDown() {}

// --- mode selection -------------------------------------------------------

void test_runtime_missing_mode_in_nvs_selects_sim() {
    FakeConfigStore store;
    TEST_ASSERT_EQUAL(OperatingMode::kSim, autopot::load_config(store).config.operating_mode());
}

void test_runtime_invalid_mode_in_nvs_selects_sim() {
    FakeConfigStore store;
    store.values["op_mode"] = 7;
    TEST_ASSERT_EQUAL(OperatingMode::kSim, autopot::load_config(store).config.operating_mode());
}

void test_runtime_stored_real_mode_is_kept() {
    FakeConfigStore store;
    store.values["op_mode"] = 1;
    TEST_ASSERT_EQUAL(OperatingMode::kReal, autopot::load_config(store).config.operating_mode());
}

void test_runtime_select_pump_driver_by_mode() {
    FakePumpDriver sim;
    FakePumpDriver hardware;
    TEST_ASSERT_EQUAL_PTR(&sim, &autopot::select_pump_driver(OperatingMode::kSim, sim, hardware));
    TEST_ASSERT_EQUAL_PTR(&hardware,
                          &autopot::select_pump_driver(OperatingMode::kReal, sim, hardware));
}

void test_runtime_sim_mode_never_commands_the_hardware_pump() {
    PlantModel model{PlantSimParams{}};
    autopot::SimSensorReader sensor(model);
    autopot::SimLightSensor light(model);
    autopot::SimPumpDriver sim_pump(model);
    FakePumpDriver hardware;
    FakeNotifier notifier;
    autopot::PumpDriver& pump =
        autopot::select_pump_driver(OperatingMode::kSim, sim_pump, hardware);
    autopot::Runtime runtime(autopot::default_config(), sensor, light, pump, notifier);

    int starts = 0;
    for (uint64_t t = 0; t < 2 * 24 * kHourMs; t += 1000) {
        model.advance(t);
        if (runtime.tick(t, model.minutes_of_day(t), false).watering.event ==
            autopot::WateringEvent::kPumpStarted) {
            ++starts;
        }
    }
    TEST_ASSERT_TRUE(starts > 0);                                     // the logic did water ...
    TEST_ASSERT_TRUE(model.pumped_total_ml() > 0);                    // ... into the model ...
    TEST_ASSERT_EQUAL(0, static_cast<int>(hardware.history.size()));  // ... never the GPIOs
}

void test_runtime_null_pump_driver_accepts_commands() {
    autopot::NullPumpDriver null_driver;
    null_driver.set_power_pct(100);
    null_driver.set_power_pct(0);
    TEST_PASS();
}

// --- accelerated clock ------------------------------------------------------

void test_runtime_accelerated_clock_gives_n_times_the_time() {
    const uint32_t factors[] = {1, 10, 60, 600, 3600};
    for (const uint32_t n : factors) {
        const AcceleratedClock clock(n);
        TEST_ASSERT_EQUAL_UINT64(static_cast<uint64_t>(n) * 12345ULL, clock.now(12345));
    }
}

// --- serial sim commands ----------------------------------------------------

void test_runtime_parse_speed() {
    const SimCommand c = autopot::parse_sim_command("speed 600");
    TEST_ASSERT_EQUAL(SimCommandKind::kSpeed, c.kind);
    TEST_ASSERT_EQUAL_INT32(600, c.value);
    TEST_ASSERT_EQUAL(SimCommandKind::kInvalid, autopot::parse_sim_command("speed 0").kind);
    TEST_ASSERT_EQUAL(SimCommandKind::kInvalid, autopot::parse_sim_command("speed 99999").kind);
    TEST_ASSERT_EQUAL(SimCommandKind::kInvalid, autopot::parse_sim_command("speed abc").kind);
}

void test_runtime_parse_tank() {
    TEST_ASSERT_EQUAL_INT32(0, autopot::parse_sim_command("tank empty").value);
    TEST_ASSERT_EQUAL(SimCommandKind::kTankMl, autopot::parse_sim_command("tank empty").kind);
    TEST_ASSERT_EQUAL_INT32(autopot::kSimTankFullMl, autopot::parse_sim_command("tank full").value);
    TEST_ASSERT_EQUAL_INT32(800, autopot::parse_sim_command("tank 800").value);
    TEST_ASSERT_EQUAL(SimCommandKind::kInvalid, autopot::parse_sim_command("tank -5").kind);
}

void test_runtime_parse_soil_light_fault_button_status() {
    TEST_ASSERT_EQUAL(SimCommandKind::kSoilMv, autopot::parse_sim_command("soil 2200").kind);
    TEST_ASSERT_EQUAL_INT32(2200, autopot::parse_sim_command("soil 2200").value);
    TEST_ASSERT_EQUAL_INT32(static_cast<int32_t>(autopot::LightOverride::kDark),
                            autopot::parse_sim_command("light dark").value);
    TEST_ASSERT_EQUAL_INT32(static_cast<int32_t>(autopot::LightOverride::kAuto),
                            autopot::parse_sim_command("light auto").value);
    TEST_ASSERT_EQUAL(SimCommandKind::kInvalid, autopot::parse_sim_command("light blue").kind);
    TEST_ASSERT_EQUAL_INT32(static_cast<int32_t>(autopot::SimFault::kLightSaturated),
                            autopot::parse_sim_command("fault light_sat").value);
    TEST_ASSERT_EQUAL(SimCommandKind::kButton, autopot::parse_sim_command("button").kind);
    TEST_ASSERT_EQUAL(SimCommandKind::kStatus, autopot::parse_sim_command("status").kind);
    TEST_ASSERT_EQUAL(SimCommandKind::kHelp, autopot::parse_sim_command("help").kind);
}

void test_runtime_parse_tolerates_whitespace_and_rejects_unknown() {
    TEST_ASSERT_EQUAL(SimCommandKind::kSpeed, autopot::parse_sim_command("  speed   60 \r\n").kind);
    TEST_ASSERT_EQUAL(SimCommandKind::kInvalid, autopot::parse_sim_command("").kind);
    TEST_ASSERT_EQUAL(SimCommandKind::kInvalid, autopot::parse_sim_command("pump on").kind);
    TEST_ASSERT_EQUAL(SimCommandKind::kInvalid, autopot::parse_sim_command("speed 60 extra").kind);
}

void test_runtime_apply_commands_change_model_and_clock() {
    PlantModel model{PlantSimParams{}};
    AcceleratedClock clock(60);
    bool button = false;

    autopot::apply_sim_command(autopot::parse_sim_command("tank empty"), model, clock, 0, &button);
    TEST_ASSERT_EQUAL_INT32(0, model.tank_ml());
    autopot::apply_sim_command(autopot::parse_sim_command("soil 2500"), model, clock, 0, &button);
    TEST_ASSERT_EQUAL_INT32(2500, model.soil_mv());
    autopot::apply_sim_command(autopot::parse_sim_command("light dark"), model, clock, 0, &button);
    TEST_ASSERT_TRUE(model.light_mv() < 300);
    autopot::apply_sim_command(autopot::parse_sim_command("fault moisture"), model, clock, 0,
                               &button);
    TEST_ASSERT_EQUAL_INT32(PlantModel::kUnpluggedMv, model.sensor_mv());
    autopot::apply_sim_command(autopot::parse_sim_command("fault none"), model, clock, 0, &button);
    TEST_ASSERT_EQUAL_INT32(2500, model.sensor_mv());
    autopot::apply_sim_command(autopot::parse_sim_command("speed 600"), model, clock, 1000,
                               &button);
    TEST_ASSERT_EQUAL_UINT32(600, clock.factor());
    TEST_ASSERT_EQUAL_UINT64(60000 + 600000, clock.now(2000));
    autopot::apply_sim_command(autopot::parse_sim_command("button"), model, clock, 0, &button);
    TEST_ASSERT_TRUE(button);
}

// --- manual watering / pump test (Task 21) ---------------------------------------

namespace {

struct ManualRig {
    PlantModel model{PlantSimParams{}};
    autopot::SimSensorReader sensor{model};
    autopot::SimLightSensor light{model};
    FakePumpDriver pump;
    FakeNotifier notifier;
    autopot::Runtime runtime{autopot::default_config(), sensor, light, pump, notifier};

    // Drives the loop until the given control time.
    void run_until(uint64_t from, uint64_t to, uint64_t step = 1000) {
        for (uint64_t t = from; t < to; t += step) {
            model.advance(t);
            runtime.tick(t, model.minutes_of_day(t), false);
        }
    }
};

}  // namespace

void test_runtime_manual_run_by_volume_uses_the_flow() {
    ManualRig rig;
    rig.run_until(0, 1000);
    const autopot::ManualOutcome o = rig.runtime.request_manual({50, 0, false}, 1000);
    TEST_ASSERT_EQUAL(autopot::ManualResult::kStarted, o.result);
    TEST_ASSERT_EQUAL_UINT32(25000, o.run_ms);  // 50 ml at 120 ml/min
    TEST_ASSERT_FALSE(o.clamped);
    rig.run_until(1000, 40000);
    TEST_ASSERT_EQUAL_INT32(0, rig.pump.power_pct);
}

void test_runtime_manual_run_is_clamped_to_the_hard_maximum() {
    ManualRig rig;
    rig.run_until(0, 1000);
    const autopot::ManualOutcome o = rig.runtime.request_manual({0, 120000, false}, 1000);
    TEST_ASSERT_EQUAL(autopot::ManualResult::kStarted, o.result);
    TEST_ASSERT_EQUAL_UINT32(30000, o.run_ms);
    TEST_ASSERT_TRUE(o.clamped);
    rig.run_until(1000, 30000 + 1000 + 100, 100);    // started at 1000 ms, may run until 31000 ms
    TEST_ASSERT_EQUAL_INT32(0, rig.pump.power_pct);  // off at the cap
}

void test_runtime_manual_run_blocked_by_tank_empty_without_override() {
    ManualRig rig;
    rig.model.set_tank_ml(0);
    rig.model.set_soil_mv(2400);
    rig.model.set_light_override(autopot::LightOverride::kDark);
    rig.run_until(0, 40 * 60 * 1000);  // watering without rise -> TankEmpty
    TEST_ASSERT_TRUE(rig.runtime.safety().tank_empty());
    const autopot::ManualOutcome blocked =
        rig.runtime.request_manual({50, 0, false}, 40 * 60 * 1000);
    TEST_ASSERT_EQUAL(autopot::ManualResult::kBlockedTankEmpty, blocked.result);
    const autopot::ManualOutcome forced = rig.runtime.request_manual({50, 0, true}, 40 * 60 * 1000);
    TEST_ASSERT_EQUAL(autopot::ManualResult::kStarted, forced.result);
    rig.run_until(40 * 60 * 1000, 40 * 60 * 1000 + 5000, 100);
    TEST_ASSERT_TRUE(rig.pump.power_pct > 0);  // the override keeps it running
}

void test_runtime_manual_run_blocked_by_moisture_fault_without_override() {
    ManualRig rig;
    rig.model.set_moisture_unplugged(true);
    rig.run_until(0, 2000);
    TEST_ASSERT_TRUE(rig.runtime.safety().moisture_fault());
    TEST_ASSERT_EQUAL(autopot::ManualResult::kBlockedSensorFault,
                      rig.runtime.request_manual({50, 0, false}, 2000).result);
}

void test_runtime_manual_run_rejected_while_pumping() {
    ManualRig rig;
    rig.run_until(0, 1000);
    rig.runtime.request_manual({50, 0, false}, 1000);
    rig.run_until(1000, 2000);
    TEST_ASSERT_EQUAL(autopot::ManualResult::kBusy,
                      rig.runtime.request_manual({50, 0, false}, 2000).result);
}

void test_runtime_manual_run_does_not_trigger_tank_empty() {
    ManualRig rig;
    rig.model.set_tank_ml(0);  // the manual run pumps nothing
    rig.run_until(0, 1000);
    rig.runtime.request_manual({50, 0, false}, 1000);
    rig.run_until(1000, 30 * 60 * 1000);
    TEST_ASSERT_FALSE(rig.runtime.safety().tank_empty());
}

// --- sim stepping at any time-lapse factor ----------------------------------------

namespace {

struct StepRig {
    PlantModel model{PlantSimParams{}};
    autopot::SimSensorReader sensor{model};
    autopot::SimLightSensor light{model};
    autopot::SimPumpDriver pump{model};
    FakeNotifier notifier;
    autopot::Runtime runtime{autopot::default_config(), sensor, light, pump, notifier};
    int starts = 0;
    int stops = 0;

    // Calls step_sim like the board loop: every 100 ms real time at the given factor.
    void run(uint64_t until_ms, uint64_t factor) {
        const uint64_t step = 100 * factor;
        for (uint64_t t = 0; t < until_ms; t += step) {
            const autopot::RuntimeOutput out =
                autopot::step_sim(model, runtime, t, t + step, false);
            if (out.watering.event == autopot::WateringEvent::kPumpStarted) {
                ++starts;
            }
            if (out.watering.event == autopot::WateringEvent::kPumpStopped) {
                ++stops;
            }
        }
    }
};

void check_waters_correctly_at(uint64_t factor) {
    StepRig rig;
    rig.model.set_light_override(autopot::LightOverride::kDark);
    rig.model.set_soil_mv(2130);
    rig.run(50 * kMinuteMs, factor);  // one watering, settle and evaluation
    TEST_ASSERT_TRUE_MESSAGE(rig.starts >= 1, "no watering");
    TEST_ASSERT_EQUAL_MESSAGE(rig.starts, rig.stops, "start/stop events lost");
    TEST_ASSERT_INT32_WITHIN_MESSAGE(3, 50 * rig.starts, rig.model.pumped_total_ml(),
                                     "pumped volume differs from the portions");
    TEST_ASSERT_FALSE_MESSAGE(rig.runtime.safety().tank_empty(), "false TankEmpty");
    TEST_ASSERT_TRUE(rig.model.soil_mv() < 2130);
}

}  // namespace

void test_runtime_step_sim_waters_correctly_at_x60() {
    check_waters_correctly_at(60);
}

void test_runtime_step_sim_waters_correctly_at_x600() {
    check_waters_correctly_at(600);
}

void test_runtime_step_sim_waters_correctly_at_x3600() {
    check_waters_correctly_at(3600);
}

void test_runtime_step_sim_passes_the_button_once() {
    StepRig rig;
    rig.model.set_tank_ml(0);
    rig.model.set_light_override(autopot::LightOverride::kDark);
    rig.model.set_soil_mv(2400);
    rig.run(60 * kMinuteMs, 600);
    TEST_ASSERT_TRUE(rig.runtime.safety().tank_empty());
    rig.model.set_tank_ml(1600);
    const uint64_t t = 60 * kMinuteMs;
    const autopot::RuntimeOutput out =
        autopot::step_sim(rig.model, rig.runtime, t, t + 60000, true);
    TEST_ASSERT_TRUE(out.refill_acknowledged);
    TEST_ASSERT_FALSE(rig.runtime.safety().tank_empty());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_runtime_missing_mode_in_nvs_selects_sim);
    RUN_TEST(test_runtime_invalid_mode_in_nvs_selects_sim);
    RUN_TEST(test_runtime_stored_real_mode_is_kept);
    RUN_TEST(test_runtime_select_pump_driver_by_mode);
    RUN_TEST(test_runtime_sim_mode_never_commands_the_hardware_pump);
    RUN_TEST(test_runtime_null_pump_driver_accepts_commands);
    RUN_TEST(test_runtime_accelerated_clock_gives_n_times_the_time);
    RUN_TEST(test_runtime_parse_speed);
    RUN_TEST(test_runtime_parse_tank);
    RUN_TEST(test_runtime_parse_soil_light_fault_button_status);
    RUN_TEST(test_runtime_parse_tolerates_whitespace_and_rejects_unknown);
    RUN_TEST(test_runtime_apply_commands_change_model_and_clock);
    RUN_TEST(test_runtime_manual_run_by_volume_uses_the_flow);
    RUN_TEST(test_runtime_manual_run_is_clamped_to_the_hard_maximum);
    RUN_TEST(test_runtime_manual_run_blocked_by_tank_empty_without_override);
    RUN_TEST(test_runtime_manual_run_blocked_by_moisture_fault_without_override);
    RUN_TEST(test_runtime_manual_run_rejected_while_pumping);
    RUN_TEST(test_runtime_manual_run_does_not_trigger_tank_empty);
    RUN_TEST(test_runtime_step_sim_waters_correctly_at_x60);
    RUN_TEST(test_runtime_step_sim_waters_correctly_at_x600);
    RUN_TEST(test_runtime_step_sim_waters_correctly_at_x3600);
    RUN_TEST(test_runtime_step_sim_passes_the_button_once);
    return UNITY_END();
}
