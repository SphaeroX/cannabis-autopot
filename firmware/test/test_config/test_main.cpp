#include <unity.h>

#include <cstring>

#include "../support/fake_config_store.h"
#include "config.h"

using autopot::Config;
using autopot::ConfigReport;
using autopot::FallbackReason;
using autopot::LightFailsafe;
using autopot::OperatingMode;
using autopot::test::FakeConfigStore;

void setUp() {}
void tearDown() {}

void test_config_defaults_pass_their_own_validation() {
    Config config = autopot::default_config();
    const ConfigReport report = autopot::sanitize_config(config);
    TEST_ASSERT_EQUAL(0, report.fallback_count);
}

void test_config_default_operating_mode_is_sim() {
    TEST_ASSERT_EQUAL(OperatingMode::kSim, autopot::default_config().operating_mode());
}

void test_config_default_light_failsafe_is_time_window() {
    TEST_ASSERT_EQUAL(LightFailsafe::kTimeWindow, autopot::default_config().light_failsafe());
}

void test_config_default_pump_max_runtime_is_30_s() {
    TEST_ASSERT_EQUAL_INT32(30, autopot::default_config().pump_max_run_s);
    TEST_ASSERT_EQUAL_UINT32(30000, autopot::default_config().pump_max_run_ms());
}

void test_config_pump_max_runtime_above_ceiling_falls_back() {
    Config config = autopot::default_config();
    config.pump_max_run_s = autopot::kPumpRuntimeCeilingS + 1;
    const ConfigReport report = autopot::sanitize_config(config);
    TEST_ASSERT_EQUAL(1, report.fallback_count);
    TEST_ASSERT_EQUAL_STRING("pump_max_run_s", report.fallbacks[0].key);
    TEST_ASSERT_EQUAL_INT32(autopot::kPumpRuntimeCeilingS, config.pump_max_run_s);
}

void test_config_default_air_pump_is_never_continuously_on() {
    const Config config = autopot::default_config();
    TEST_ASSERT_GREATER_THAN_INT32(0, config.air_off_min);
}

void test_config_air_pump_off_time_zero_is_rejected() {
    Config config = autopot::default_config();
    config.air_off_min = 0;
    const ConfigReport report = autopot::sanitize_config(config);
    TEST_ASSERT_EQUAL(1, report.fallback_count);
    TEST_ASSERT_GREATER_THAN_INT32(0, config.air_off_min);
}

void test_config_out_of_range_field_falls_back_with_reason_and_keeps_others() {
    Config config = autopot::default_config();
    config.portion_ml = 9999;    // invalid
    config.moist_thr_mv = 2100;  // valid, non-default
    config.light_dark_pct = -5;  // invalid
    const ConfigReport report = autopot::sanitize_config(config);

    TEST_ASSERT_EQUAL(2, report.fallback_count);
    TEST_ASSERT_EQUAL_INT32(autopot::default_config().portion_ml, config.portion_ml);
    TEST_ASSERT_EQUAL_INT32(autopot::default_config().light_dark_pct, config.light_dark_pct);
    TEST_ASSERT_EQUAL_INT32(2100, config.moist_thr_mv);

    bool saw_portion = false;
    for (size_t i = 0; i < report.fallback_count; ++i) {
        TEST_ASSERT_EQUAL(FallbackReason::kOutOfRange, report.fallbacks[i].reason);
        if (std::strcmp(report.fallbacks[i].key, "portion_ml") == 0) {
            saw_portion = true;
            TEST_ASSERT_EQUAL_INT32(9999, report.fallbacks[i].rejected_value);
        }
    }
    TEST_ASSERT_TRUE(saw_portion);
}

void test_config_invalid_enum_value_falls_back() {
    Config config = autopot::default_config();
    config.op_mode = 7;
    const ConfigReport report = autopot::sanitize_config(config);
    TEST_ASSERT_EQUAL(1, report.fallback_count);
    TEST_ASSERT_EQUAL(OperatingMode::kSim, config.operating_mode());
}

void test_config_no_key_is_longer_than_15_characters() {
    for (const autopot::ConfigField& field : autopot::config_fields()) {
        TEST_ASSERT_TRUE_MESSAGE(std::strlen(field.key) <= 15, field.key);
        TEST_ASSERT_TRUE_MESSAGE(std::strlen(field.key) > 0, "empty key");
    }
}

void test_config_keys_are_unique() {
    const auto fields = autopot::config_fields();
    for (size_t i = 0; i < fields.size(); ++i) {
        for (size_t j = i + 1; j < fields.size(); ++j) {
            TEST_ASSERT_TRUE_MESSAGE(std::strcmp(fields[i].key, fields[j].key) != 0, fields[i].key);
        }
    }
}

void test_config_missing_keys_load_defaults() {
    FakeConfigStore store;
    const autopot::LoadResult result = autopot::load_config(store);
    TEST_ASSERT_EQUAL_MEMORY(&result.config, &autopot::default_config(), sizeof(Config));
    TEST_ASSERT_EQUAL(0, result.report.fallback_count);
    TEST_ASSERT_EQUAL(autopot::config_fields().size(), result.missing_count);
}

void test_config_save_then_load_round_trips() {
    FakeConfigStore store;
    Config config = autopot::default_config();
    config.op_mode = static_cast<int32_t>(OperatingMode::kReal);
    config.moist_dry_mv = 2700;
    config.pump_max_run_s = 12;
    TEST_ASSERT_TRUE(autopot::save_config(store, config));
    TEST_ASSERT_EQUAL(1, store.commit_count);

    const autopot::LoadResult result = autopot::load_config(store);
    TEST_ASSERT_EQUAL_MEMORY(&config, &result.config, sizeof(Config));
    TEST_ASSERT_EQUAL(0, result.missing_count);
    TEST_ASSERT_EQUAL(0, result.report.fallback_count);
}

void test_config_save_rejects_invalid_config_and_writes_nothing() {
    FakeConfigStore store;
    Config config = autopot::default_config();
    config.pump_max_run_s = 0;
    TEST_ASSERT_FALSE(autopot::save_config(store, config));
    TEST_ASSERT_TRUE(store.values.empty());
    TEST_ASSERT_EQUAL(0, store.commit_count);
}

void test_config_save_reports_store_failure() {
    FakeConfigStore store;
    store.fail_writes = true;
    TEST_ASSERT_FALSE(autopot::save_config(store, autopot::default_config()));
}

void test_config_invalid_stored_value_falls_back_and_is_erased() {
    FakeConfigStore store;
    store.values["pump_max_run_s"] = 999;
    store.values["portion_ml"] = 80;

    const autopot::LoadResult result = autopot::load_config(store);

    TEST_ASSERT_EQUAL(1, result.report.fallback_count);
    TEST_ASSERT_EQUAL_STRING("pump_max_run_s", result.report.fallbacks[0].key);
    TEST_ASSERT_EQUAL_INT32(999, result.report.fallbacks[0].rejected_value);
    TEST_ASSERT_EQUAL_INT32(30, result.config.pump_max_run_s);
    TEST_ASSERT_EQUAL_INT32(80, result.config.portion_ml);
    TEST_ASSERT_EQUAL(0, store.values.count("pump_max_run_s"));
    TEST_ASSERT_EQUAL(1, store.values.count("portion_ml"));
    TEST_ASSERT_EQUAL(1, store.commit_count);
}

void test_config_load_without_problems_does_not_commit() {
    FakeConfigStore store;
    autopot::save_config(store, autopot::default_config());
    store.commit_count = 0;
    autopot::load_config(store);
    TEST_ASSERT_EQUAL(0, store.commit_count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_config_defaults_pass_their_own_validation);
    RUN_TEST(test_config_default_operating_mode_is_sim);
    RUN_TEST(test_config_default_light_failsafe_is_time_window);
    RUN_TEST(test_config_default_pump_max_runtime_is_30_s);
    RUN_TEST(test_config_pump_max_runtime_above_ceiling_falls_back);
    RUN_TEST(test_config_default_air_pump_is_never_continuously_on);
    RUN_TEST(test_config_air_pump_off_time_zero_is_rejected);
    RUN_TEST(test_config_out_of_range_field_falls_back_with_reason_and_keeps_others);
    RUN_TEST(test_config_invalid_enum_value_falls_back);
    RUN_TEST(test_config_no_key_is_longer_than_15_characters);
    RUN_TEST(test_config_keys_are_unique);
    RUN_TEST(test_config_missing_keys_load_defaults);
    RUN_TEST(test_config_save_then_load_round_trips);
    RUN_TEST(test_config_save_rejects_invalid_config_and_writes_nothing);
    RUN_TEST(test_config_save_reports_store_failure);
    RUN_TEST(test_config_invalid_stored_value_falls_back_and_is_erased);
    RUN_TEST(test_config_load_without_problems_does_not_commit);
    return UNITY_END();
}
