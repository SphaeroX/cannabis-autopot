#include <unity.h>

#include "air_pump.h"
#include "config.h"

using autopot::AirPumpSchedule;

namespace {
constexpr uint64_t kMinuteMs = 60ULL * 1000ULL;
}

void setUp() {}
void tearDown() {}

void test_air_pump_follows_on_off_minutes() {
    const AirPumpSchedule air(15, 45);
    TEST_ASSERT_TRUE(air.is_on(0));
    TEST_ASSERT_TRUE(air.is_on(15 * kMinuteMs - 1));
    TEST_ASSERT_FALSE(air.is_on(15 * kMinuteMs));
    TEST_ASSERT_FALSE(air.is_on(60 * kMinuteMs - 1));
    TEST_ASSERT_TRUE(air.is_on(60 * kMinuteMs));
}

void test_air_pump_zero_on_time_is_always_off() {
    const AirPumpSchedule air(0, 45);
    for (uint64_t m = 0; m < 24 * 60; m += 7) {
        TEST_ASSERT_FALSE(air.is_on(m * kMinuteMs));
    }
}

void test_air_pump_default_config_is_never_continuously_on() {
    const autopot::Config& c = autopot::default_config();
    const AirPumpSchedule air = autopot::air_pump_schedule(c);
    bool saw_off = false;
    for (uint64_t m = 0; m < 24 * 60; ++m) {
        if (!air.is_on(m * kMinuteMs)) {
            saw_off = true;
        }
    }
    TEST_ASSERT_TRUE(saw_off);
    TEST_ASSERT_FALSE(air.is_on(static_cast<uint64_t>(c.air_on_min) * kMinuteMs));
}

void test_air_pump_invalid_off_time_never_runs_continuously() {
    const AirPumpSchedule air(15, 0);  // config forbids this; be safe anyway
    TEST_ASSERT_FALSE(air.is_on(0));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_air_pump_follows_on_off_minutes);
    RUN_TEST(test_air_pump_zero_on_time_is_always_off);
    RUN_TEST(test_air_pump_default_config_is_never_continuously_on);
    RUN_TEST(test_air_pump_invalid_off_time_never_runs_continuously);
    return UNITY_END();
}
