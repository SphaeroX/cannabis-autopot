#include <unity.h>

#include "../support/fake_sensor_reader.h"
#include "config.h"
#include "moisture.h"

using autopot::CalibrationStatus;
using autopot::MoistureReading;
using autopot::MoistureSettings;
using autopot::SensorStatus;
using autopot::test::FakeSensorReader;

namespace {

MoistureSettings settings() {
    MoistureSettings s;
    s.dry_mv = 2600;
    s.wet_mv = 1200;
    s.fault_min_mv = 100;
    s.fault_max_mv = 2900;
    s.samples = 5;
    return s;
}

}  // namespace

void setUp() {}
void tearDown() {}

// --- median ---------------------------------------------------------------

void test_moisture_median_of_odd_count() {
    const int32_t values[] = {1500, 1300, 1700, 1400, 1600};
    TEST_ASSERT_EQUAL_INT32(1500, autopot::median_mv(values, 5));
}

void test_moisture_median_of_even_count_is_mean_of_middle_pair() {
    const int32_t values[] = {1000, 1400, 1200, 1300};
    TEST_ASSERT_EQUAL_INT32(1250, autopot::median_mv(values, 4));
}

void test_moisture_median_ignores_single_outliers() {
    const int32_t values[] = {1500, 1510, 3300, 1490, 0, 1505, 1495};
    TEST_ASSERT_EQUAL_INT32(1500, autopot::median_mv(values, 7));
}

void test_moisture_median_of_one_value() {
    const int32_t values[] = {1234};
    TEST_ASSERT_EQUAL_INT32(1234, autopot::median_mv(values, 1));
}

void test_moisture_median_does_not_modify_input() {
    int32_t values[] = {3, 1, 2};
    autopot::median_mv(values, 3);
    TEST_ASSERT_EQUAL_INT32(3, values[0]);
    TEST_ASSERT_EQUAL_INT32(1, values[1]);
    TEST_ASSERT_EQUAL_INT32(2, values[2]);
}

// --- percent --------------------------------------------------------------

void test_moisture_dry_point_is_0_percent() {
    TEST_ASSERT_EQUAL_INT32(0, autopot::moisture_percent(2600, 2600, 1200));
}

void test_moisture_wet_point_is_100_percent() {
    TEST_ASSERT_EQUAL_INT32(100, autopot::moisture_percent(1200, 2600, 1200));
}

void test_moisture_midpoint_is_50_percent() {
    TEST_ASSERT_EQUAL_INT32(50, autopot::moisture_percent(1900, 2600, 1200));
}

void test_moisture_percent_is_clamped() {
    TEST_ASSERT_EQUAL_INT32(0, autopot::moisture_percent(2900, 2600, 1200));
    TEST_ASSERT_EQUAL_INT32(100, autopot::moisture_percent(800, 2600, 1200));
}

// --- calibration ----------------------------------------------------------

void test_moisture_calibration_valid_when_dry_clearly_above_wet() {
    TEST_ASSERT_EQUAL(CalibrationStatus::kOk, autopot::check_calibration(2600, 1200));
}

void test_moisture_calibration_rejects_dry_equal_wet() {
    TEST_ASSERT_EQUAL(CalibrationStatus::kDryNotAboveWet, autopot::check_calibration(1500, 1500));
}

void test_moisture_calibration_rejects_dry_below_wet() {
    TEST_ASSERT_EQUAL(CalibrationStatus::kDryNotAboveWet, autopot::check_calibration(1200, 2600));
}

void test_moisture_calibration_rejects_too_small_span() {
    const int32_t wet = 1500;
    const int32_t dry = wet + autopot::kMinCalibrationSpanMv - 1;
    TEST_ASSERT_EQUAL(CalibrationStatus::kSpanTooSmall, autopot::check_calibration(dry, wet));
    TEST_ASSERT_EQUAL(CalibrationStatus::kOk,
                      autopot::check_calibration(wet + autopot::kMinCalibrationSpanMv, wet));
}

// --- fault classification ---------------------------------------------------

void test_moisture_classifies_too_low_as_fault() {
    TEST_ASSERT_EQUAL(SensorStatus::kTooLow, autopot::classify_mv(99, 100, 2900));
}

void test_moisture_classifies_too_high_as_fault() {
    TEST_ASSERT_EQUAL(SensorStatus::kTooHigh, autopot::classify_mv(2901, 100, 2900));
}

void test_moisture_classifies_limits_and_between_as_ok() {
    TEST_ASSERT_EQUAL(SensorStatus::kOk, autopot::classify_mv(100, 100, 2900));
    TEST_ASSERT_EQUAL(SensorStatus::kOk, autopot::classify_mv(1800, 100, 2900));
    TEST_ASSERT_EQUAL(SensorStatus::kOk, autopot::classify_mv(2900, 100, 2900));
}

void test_moisture_fault_limits_come_from_config() {
    const autopot::Config& config = autopot::default_config();
    const MoistureSettings s = autopot::moisture_settings(config);
    TEST_ASSERT_EQUAL_INT32(config.sens_min_mv, s.fault_min_mv);
    TEST_ASSERT_EQUAL_INT32(config.sens_max_mv, s.fault_max_mv);
    TEST_ASSERT_EQUAL_INT32(config.moist_dry_mv, s.dry_mv);
    TEST_ASSERT_EQUAL_INT32(config.moist_wet_mv, s.wet_mv);
    TEST_ASSERT_EQUAL_INT32(config.moist_samples, s.samples);
}

// --- measurement ----------------------------------------------------------

void test_moisture_measure_powers_sensor_only_during_measurement() {
    FakeSensorReader reader;
    reader.samples = {1900, 1910, 1890, 1905, 1895};
    autopot::measure_moisture(reader, settings());
    TEST_ASSERT_FALSE(reader.powered);
    TEST_ASSERT_EQUAL(1, reader.power_on_count);
    TEST_ASSERT_EQUAL(1, reader.power_off_count);
    TEST_ASSERT_EQUAL(0, reader.reads_while_unpowered);
    TEST_ASSERT_EQUAL(5, reader.reads_while_powered);
}

void test_moisture_measure_waits_for_settle_before_first_sample() {
    FakeSensorReader reader;
    reader.samples = {1900};
    autopot::measure_moisture(reader, settings());
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(autopot::kSensorSettleMs,
                                        reader.settle_before_first_read_ms);
}

void test_moisture_measure_returns_median_percent_and_ok() {
    FakeSensorReader reader;
    reader.samples = {1900, 3300, 1890, 1905, 0};
    const MoistureReading r = autopot::measure_moisture(reader, settings());
    TEST_ASSERT_EQUAL(SensorStatus::kOk, r.status);
    TEST_ASSERT_EQUAL_INT32(1900, r.median_mv);
    TEST_ASSERT_EQUAL_INT32(50, r.percent);
    TEST_ASSERT_TRUE(r.calibration_valid);
}

void test_moisture_measure_flags_unplugged_sensor() {
    FakeSensorReader reader;
    reader.samples = {20, 15, 30, 25, 10};
    const MoistureReading r = autopot::measure_moisture(reader, settings());
    TEST_ASSERT_EQUAL(SensorStatus::kTooLow, r.status);
    TEST_ASSERT_FALSE(reader.powered);
}

void test_moisture_measure_flags_saturated_sensor() {
    FakeSensorReader reader;
    reader.samples = {3100, 3150, 3120, 3090, 3110};
    const MoistureReading r = autopot::measure_moisture(reader, settings());
    TEST_ASSERT_EQUAL(SensorStatus::kTooHigh, r.status);
}

void test_moisture_measure_read_error_powers_off_and_reports() {
    FakeSensorReader reader;
    reader.samples = {1900, 1900, 1900, 1900, 1900};
    reader.fail_at_read = 2;
    const MoistureReading r = autopot::measure_moisture(reader, settings());
    TEST_ASSERT_EQUAL(SensorStatus::kReadError, r.status);
    TEST_ASSERT_FALSE(reader.powered);
}

void test_moisture_measure_with_invalid_calibration_keeps_mv_but_no_percent() {
    FakeSensorReader reader;
    reader.samples = {1900};
    MoistureSettings s = settings();
    s.dry_mv = 1200;
    s.wet_mv = 2600;
    const MoistureReading r = autopot::measure_moisture(reader, s);
    TEST_ASSERT_EQUAL(SensorStatus::kOk, r.status);
    TEST_ASSERT_EQUAL_INT32(1900, r.median_mv);
    TEST_ASSERT_FALSE(r.calibration_valid);
}

void test_moisture_measure_clamps_sample_count_to_buffer() {
    FakeSensorReader reader;
    reader.samples = {1900};
    MoistureSettings s = settings();
    s.samples = 1000;
    autopot::measure_moisture(reader, s);
    TEST_ASSERT_EQUAL(autopot::kMaxMoistureSamples, reader.read_count);

    FakeSensorReader reader_zero;
    reader_zero.samples = {1900};
    s.samples = 0;
    autopot::measure_moisture(reader_zero, s);
    TEST_ASSERT_EQUAL(1, reader_zero.read_count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_moisture_median_of_odd_count);
    RUN_TEST(test_moisture_median_of_even_count_is_mean_of_middle_pair);
    RUN_TEST(test_moisture_median_ignores_single_outliers);
    RUN_TEST(test_moisture_median_of_one_value);
    RUN_TEST(test_moisture_median_does_not_modify_input);
    RUN_TEST(test_moisture_dry_point_is_0_percent);
    RUN_TEST(test_moisture_wet_point_is_100_percent);
    RUN_TEST(test_moisture_midpoint_is_50_percent);
    RUN_TEST(test_moisture_percent_is_clamped);
    RUN_TEST(test_moisture_calibration_valid_when_dry_clearly_above_wet);
    RUN_TEST(test_moisture_calibration_rejects_dry_equal_wet);
    RUN_TEST(test_moisture_calibration_rejects_dry_below_wet);
    RUN_TEST(test_moisture_calibration_rejects_too_small_span);
    RUN_TEST(test_moisture_classifies_too_low_as_fault);
    RUN_TEST(test_moisture_classifies_too_high_as_fault);
    RUN_TEST(test_moisture_classifies_limits_and_between_as_ok);
    RUN_TEST(test_moisture_fault_limits_come_from_config);
    RUN_TEST(test_moisture_measure_powers_sensor_only_during_measurement);
    RUN_TEST(test_moisture_measure_waits_for_settle_before_first_sample);
    RUN_TEST(test_moisture_measure_returns_median_percent_and_ok);
    RUN_TEST(test_moisture_measure_flags_unplugged_sensor);
    RUN_TEST(test_moisture_measure_flags_saturated_sensor);
    RUN_TEST(test_moisture_measure_read_error_powers_off_and_reports);
    RUN_TEST(test_moisture_measure_with_invalid_calibration_keeps_mv_but_no_percent);
    RUN_TEST(test_moisture_measure_clamps_sample_count_to_buffer);
    return UNITY_END();
}
