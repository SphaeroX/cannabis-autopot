#include "config.h"

namespace autopot {

namespace {

// Single source of keys, ranges and defaults. Mirrored in docs/control-loop.md.
// Values marked "assumed" in the docs are estimates until Tasks 23/24 measure them.
const std::array<ConfigField, kConfigFieldCount> kFields = {{
    {"op_mode", &Config::op_mode, 0, 1, static_cast<int32_t>(OperatingMode::kSim), "enum"},
    {"moist_dry_mv", &Config::moist_dry_mv, 500, 3300, 2600, "mV"},
    {"moist_wet_mv", &Config::moist_wet_mv, 300, 3000, 1200, "mV"},
    {"moist_thr_mv", &Config::moist_thr_mv, 300, 3300, 1900, "mV"},
    {"moist_hyst_mv", &Config::moist_hyst_mv, 20, 500, 120, "mV"},
    {"moist_samples", &Config::moist_samples, 5, 31, 15, "count"},
    {"rise_min_mv", &Config::rise_min_mv, 10, 1000, 50, "mV"},
    {"refill_drop_mv", &Config::refill_drop_mv, 20, 2000, 240, "mV"},
    {"sens_min_mv", &Config::sens_min_mv, 0, 1000, 100, "mV"},
    {"sens_max_mv", &Config::sens_max_mv, 2000, 3300, 2900, "mV"},
    {"settle_s", &Config::settle_s, 60, 3600, 900, "s"},
    {"cycle_s", &Config::cycle_s, 300, 86400, 1800, "s"},
    {"light_dark_pct", &Config::light_dark_pct, 5, 90, 30, "%"},
    {"light_confirm", &Config::light_confirm, 1, 10, 2, "count"},
    {"light_failsafe", &Config::light_fs, 0, 1, static_cast<int32_t>(LightFailsafe::kTimeWindow),
     "enum"},
    {"light_dark_mv", &Config::light_dark_mv, 0, 3300, 300, "mV"},
    {"light_sat_mv", &Config::light_sat_mv, 1000, 3300, 3000, "mV"},
    {"fs_win_start", &Config::fs_win_start, 0, 1439, 60, "min"},
    {"fs_win_end", &Config::fs_win_end, 0, 1439, 300, "min"},
    {"pump_max_run_s", &Config::pump_max_run_s, 1, kPumpRuntimeCeilingS, kPumpRuntimeCeilingS, "s"},
    {"pump_flow_mlmin", &Config::pump_flow_mlmin, 10, 500, 120, "ml/min"},
    {"portion_ml", &Config::portion_ml, 5, 500, 50, "ml"},
    {"pump_ramp_ms", &Config::pump_ramp_ms, 0, 5000, 500, "ms"},
    {"air_on_min", &Config::air_on_min, 0, 120, 15, "min"},
    {"air_off_min", &Config::air_off_min, 1, 1440, 45, "min"},
}};

Config make_default_config() {
    Config config{};
    for (const ConfigField& field : kFields) {
        config.*field.member = field.default_value;
    }
    return config;
}

bool in_range(const ConfigField& field, int32_t value) {
    return value >= field.min_value && value <= field.max_value;
}

}  // namespace

const std::array<ConfigField, kConfigFieldCount>& config_fields() {
    return kFields;
}

const Config& default_config() {
    static const Config kDefault = make_default_config();
    return kDefault;
}

ConfigReport sanitize_config(Config& config) {
    ConfigReport report;
    for (const ConfigField& field : kFields) {
        const int32_t value = config.*field.member;
        if (!in_range(field, value)) {
            config.*field.member = field.default_value;
            report.fallbacks[report.fallback_count++] = {field.key, FallbackReason::kOutOfRange,
                                                         value, field.default_value};
        }
    }
    return report;
}

LoadResult load_config(ConfigStore& store) {
    LoadResult result;
    result.config = default_config();
    for (const ConfigField& field : kFields) {
        int32_t value = 0;
        if (store.read_i32(field.key, &value)) {
            result.config.*field.member = value;
        } else {
            ++result.missing_count;
        }
    }
    result.report = sanitize_config(result.config);
    if (result.report.fallback_count > 0) {
        for (size_t i = 0; i < result.report.fallback_count; ++i) {
            store.erase(result.report.fallbacks[i].key);
        }
        store.commit();
    }
    return result;
}

bool save_config(ConfigStore& store, const Config& config) {
    Config check = config;
    if (sanitize_config(check).fallback_count > 0) {
        return false;
    }
    for (const ConfigField& field : kFields) {
        if (!store.write_i32(field.key, config.*field.member)) {
            return false;
        }
    }
    return store.commit();
}

}  // namespace autopot
