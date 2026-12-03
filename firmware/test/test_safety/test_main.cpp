#include <unity.h>

#include "../support/fake_notifier.h"
#include "../support/fake_pump_driver.h"
#include "../support/fake_sensor_reader.h"
#include "config.h"
#include "safety.h"
#include "watering.h"

using autopot::Alarm;
using autopot::ButtonDebouncer;
using autopot::LightFault;
using autopot::SafetySupervisor;
using autopot::SystemStatus;
using autopot::TickResult;
using autopot::WateringEvent;
using autopot::test::FakeNotifier;

namespace {

constexpr int32_t kRefillDropMv = 240;

TickResult reading_event(WateringEvent event, int32_t mv,
                         autopot::SensorStatus status = autopot::SensorStatus::kOk) {
    TickResult r;
    r.event = event;
    r.has_reading = true;
    r.reading.status = status;
    r.reading.median_mv = mv;
    return r;
}

}  // namespace

void setUp() {}
void tearDown() {}

// --- tank empty -----------------------------------------------------------

void test_safety_no_rise_enters_tank_empty_and_blocks_pump() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    TEST_ASSERT_TRUE(safety.pump_allowed());
    safety.on_watering(reading_event(WateringEvent::kNoRise, 2080));
    TEST_ASSERT_TRUE(safety.tank_empty());
    TEST_ASSERT_FALSE(safety.pump_allowed());
    TEST_ASSERT_EQUAL(1, notifier.raised_count(Alarm::kTankEmpty));
}

void test_safety_no_rise_leads_to_no_further_pump_run() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    autopot::test::FakeSensorReader sensor;
    autopot::test::FakePumpDriver pump;
    autopot::WateringSettings s = autopot::watering_settings(autopot::default_config());
    s.moisture.samples = 1;
    autopot::WateringController controller(s, sensor, pump);
    sensor.samples = {2100};  // dry, and stays dry: water never arrives

    int starts = 0;
    for (uint64_t t = 0; t < 24ULL * 3600 * 1000; t += 1000) {
        const TickResult r = controller.tick(t, {true, safety.pump_allowed()});
        safety.on_watering(r);
        if (r.event == WateringEvent::kPumpStarted) {
            ++starts;
        }
    }
    TEST_ASSERT_EQUAL(1, starts);
    TEST_ASSERT_TRUE(safety.tank_empty());
}

void test_safety_button_acknowledges_tank_empty() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    safety.on_watering(reading_event(WateringEvent::kNoRise, 2080));
    TEST_ASSERT_TRUE(safety.on_button_press());
    TEST_ASSERT_FALSE(safety.tank_empty());
    TEST_ASSERT_TRUE(safety.pump_allowed());
    TEST_ASSERT_EQUAL(1, notifier.resolved_count(Alarm::kTankEmpty));
}

void test_safety_button_without_tank_empty_does_nothing() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    TEST_ASSERT_FALSE(safety.on_button_press());
    TEST_ASSERT_EQUAL(0, notifier.resolved_count(Alarm::kTankEmpty));
}

void test_safety_clear_moisture_rise_counts_as_refilled() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    safety.on_watering(reading_event(WateringEvent::kNoRise, 2080));
    safety.on_watering(reading_event(WateringEvent::kBlocked, 2080 - kRefillDropMv + 1));
    TEST_ASSERT_TRUE(safety.tank_empty());  // not clear enough
    safety.on_watering(reading_event(WateringEvent::kMeasured, 2080 - kRefillDropMv));
    TEST_ASSERT_FALSE(safety.tank_empty());
    TEST_ASSERT_EQUAL(1, notifier.resolved_count(Alarm::kTankEmpty));
}

void test_safety_tank_empty_alarm_fires_once_per_entry() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    for (int i = 0; i < 5; ++i) {
        safety.on_watering(reading_event(WateringEvent::kNoRise, 2080));
        safety.on_watering(reading_event(WateringEvent::kBlocked, 2085));
    }
    TEST_ASSERT_EQUAL(1, notifier.raised_count(Alarm::kTankEmpty));
    safety.on_button_press();
    safety.on_watering(reading_event(WateringEvent::kNoRise, 2080));
    TEST_ASSERT_EQUAL(2, notifier.raised_count(Alarm::kTankEmpty));
}

// --- sensor faults ----------------------------------------------------------

void test_safety_moisture_fault_blocks_pump_and_alarms_once() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    for (int i = 0; i < 3; ++i) {
        safety.on_watering(
            reading_event(WateringEvent::kSensorFault, 20, autopot::SensorStatus::kTooLow));
    }
    TEST_ASSERT_TRUE(safety.moisture_fault());
    TEST_ASSERT_FALSE(safety.pump_allowed());
    TEST_ASSERT_EQUAL(1, notifier.raised_count(Alarm::kMoistureSensor));
}

void test_safety_moisture_fault_resolves_on_valid_reading() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    safety.on_watering(
        reading_event(WateringEvent::kSensorFault, 3200, autopot::SensorStatus::kTooHigh));
    safety.on_watering(reading_event(WateringEvent::kMeasured, 1800));
    TEST_ASSERT_FALSE(safety.moisture_fault());
    TEST_ASSERT_TRUE(safety.pump_allowed());
    TEST_ASSERT_EQUAL(1, notifier.resolved_count(Alarm::kMoistureSensor));
}

void test_safety_light_fault_alarms_once_and_resolves() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    safety.on_light(LightFault::kNoDayNightChange);
    safety.on_light(LightFault::kSaturated);
    safety.on_light(LightFault::kNoDayNightChange);
    TEST_ASSERT_EQUAL(1, notifier.raised_count(Alarm::kLightSensor));
    TEST_ASSERT_TRUE(safety.pump_allowed());  // the light gate handles the failsafe itself
    safety.on_light(LightFault::kNone);
    TEST_ASSERT_EQUAL(1, notifier.resolved_count(Alarm::kLightSensor));
}

void test_safety_events_without_reading_change_nothing() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    TickResult r;
    r.event = WateringEvent::kPumpStopped;
    safety.on_watering(r);
    TEST_ASSERT_TRUE(safety.pump_allowed());
}

// --- button ---------------------------------------------------------------

void test_safety_bounce_shorter_than_debounce_is_no_press() {
    ButtonDebouncer button(50);
    TEST_ASSERT_FALSE(button.update(true, 0));
    TEST_ASSERT_FALSE(button.update(false, 10));
    TEST_ASSERT_FALSE(button.update(true, 20));
    TEST_ASSERT_FALSE(button.update(false, 40));
    TEST_ASSERT_FALSE(button.update(false, 200));
}

void test_safety_stable_press_reports_exactly_one_press() {
    ButtonDebouncer button(50);
    int presses = 0;
    for (uint64_t t = 0; t <= 500; t += 10) {
        if (button.update(true, t)) {
            ++presses;
        }
    }
    TEST_ASSERT_EQUAL(1, presses);
    button.update(false, 510);
    button.update(false, 600);
    TEST_ASSERT_FALSE(button.update(true, 610));
    TEST_ASSERT_TRUE(button.update(true, 660));
}

// --- status LED (onboard L13, single LED, blink patterns) -----------------------

void test_safety_led_blinks_1hz_in_tank_empty() {
    TEST_ASSERT_TRUE(autopot::led_on(SystemStatus::kTankEmpty, 0));
    TEST_ASSERT_TRUE(autopot::led_on(SystemStatus::kTankEmpty, 499));
    TEST_ASSERT_FALSE(autopot::led_on(SystemStatus::kTankEmpty, 500));
    TEST_ASSERT_FALSE(autopot::led_on(SystemStatus::kTankEmpty, 999));
    TEST_ASSERT_TRUE(autopot::led_on(SystemStatus::kTankEmpty, 1000));
}

void test_safety_led_normal_is_short_heartbeat_mostly_off() {
    int on_ms = 0;
    for (uint64_t t = 0; t < 5000; t += 10) {
        if (autopot::led_on(SystemStatus::kNormal, t)) {
            on_ms += 10;
        }
    }
    TEST_ASSERT_EQUAL(100, on_ms);  // 100 ms flash every 5 s
}

void test_safety_led_fault_is_double_flash() {
    TEST_ASSERT_TRUE(autopot::led_on(SystemStatus::kFault, 0));
    TEST_ASSERT_FALSE(autopot::led_on(SystemStatus::kFault, 200));
    TEST_ASSERT_TRUE(autopot::led_on(SystemStatus::kFault, 350));
    TEST_ASSERT_FALSE(autopot::led_on(SystemStatus::kFault, 500));
    TEST_ASSERT_FALSE(autopot::led_on(SystemStatus::kFault, 1500));
    TEST_ASSERT_TRUE(autopot::led_on(SystemStatus::kFault, 2000));
}

void test_safety_led_watering_blinks_fast() {
    TEST_ASSERT_TRUE(autopot::led_on(SystemStatus::kWatering, 0));
    TEST_ASSERT_FALSE(autopot::led_on(SystemStatus::kWatering, 125));
    TEST_ASSERT_TRUE(autopot::led_on(SystemStatus::kWatering, 250));
}

void test_safety_led_patterns_are_distinct() {
    const SystemStatus all[] = {SystemStatus::kNormal, SystemStatus::kWatering,
                                SystemStatus::kTankEmpty, SystemStatus::kFault};
    for (const SystemStatus a : all) {
        for (const SystemStatus b : all) {
            if (a == b) {
                continue;
            }
            bool differs = false;
            for (uint64_t t = 0; t < 5000 && !differs; t += 25) {
                differs = autopot::led_on(a, t) != autopot::led_on(b, t);
            }
            TEST_ASSERT_TRUE(differs);
        }
    }
}

void test_safety_status_priorities() {
    FakeNotifier notifier;
    SafetySupervisor safety(kRefillDropMv, notifier);
    TEST_ASSERT_EQUAL(SystemStatus::kNormal, safety.status(false));
    TEST_ASSERT_EQUAL(SystemStatus::kWatering, safety.status(true));
    safety.on_light(LightFault::kSaturated);
    TEST_ASSERT_EQUAL(SystemStatus::kFault, safety.status(false));
    safety.on_watering(reading_event(WateringEvent::kNoRise, 2080));
    TEST_ASSERT_EQUAL(SystemStatus::kTankEmpty, safety.status(false));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_safety_no_rise_enters_tank_empty_and_blocks_pump);
    RUN_TEST(test_safety_no_rise_leads_to_no_further_pump_run);
    RUN_TEST(test_safety_button_acknowledges_tank_empty);
    RUN_TEST(test_safety_button_without_tank_empty_does_nothing);
    RUN_TEST(test_safety_clear_moisture_rise_counts_as_refilled);
    RUN_TEST(test_safety_tank_empty_alarm_fires_once_per_entry);
    RUN_TEST(test_safety_moisture_fault_blocks_pump_and_alarms_once);
    RUN_TEST(test_safety_moisture_fault_resolves_on_valid_reading);
    RUN_TEST(test_safety_light_fault_alarms_once_and_resolves);
    RUN_TEST(test_safety_events_without_reading_change_nothing);
    RUN_TEST(test_safety_bounce_shorter_than_debounce_is_no_press);
    RUN_TEST(test_safety_stable_press_reports_exactly_one_press);
    RUN_TEST(test_safety_led_blinks_1hz_in_tank_empty);
    RUN_TEST(test_safety_led_normal_is_short_heartbeat_mostly_off);
    RUN_TEST(test_safety_led_fault_is_double_flash);
    RUN_TEST(test_safety_led_watering_blinks_fast);
    RUN_TEST(test_safety_led_patterns_are_distinct);
    RUN_TEST(test_safety_status_priorities);
    return UNITY_END();
}
