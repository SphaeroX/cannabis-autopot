#include <unity.h>

#include "../support/fake_config_store.h"
#include "../support/fake_notifier.h"
#include "../support/fake_pump_driver.h"
#include "config.h"
#include "plant_sim.h"
#include "runtime.h"
#include "sim_command.h"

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
    return UNITY_END();
}
