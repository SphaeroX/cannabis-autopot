#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace autopot {

// Firmware ceiling for a single pump run. The config can only lower it (owner, Task 07).
constexpr int32_t kPumpRuntimeCeilingS = 30;

enum class OperatingMode : int32_t { kSim = 0, kReal = 1 };
enum class LightFailsafe : int32_t { kTimeWindow = 0, kBlock = 1 };

// All tunable parameters of the control logic. Every field is an int32_t so it maps 1:1 to
// an NVS i32 entry; ranges, defaults and keys live in config_fields() (config.cpp) and in
// docs/control-loop.md. Secrets (Wi-Fi, Telegram) are deliberately NOT part of this struct.
struct Config {
    int32_t op_mode;          // OperatingMode
    int32_t moist_dry_mv;     // calibration: sensor in air
    int32_t moist_wet_mv;     // calibration: watered substrate
    int32_t moist_thr_mv;     // water when the median is above this (dry = high mV)
    int32_t moist_hyst_mv;    // hysteresis against flapping
    int32_t moist_samples;    // samples per measurement (median)
    int32_t rise_min_mv;      // min drop after watering that counts as "moisture rose"
    int32_t refill_drop_mv;   // in TankEmpty: a drop this large counts as refilled
    int32_t sens_min_mv;      // below: sensor fault
    int32_t sens_max_mv;      // above: sensor fault
    int32_t settle_s;         // wait for the wet front before re-measuring
    int32_t cycle_s;          // interval between regular measurements
    int32_t light_dark_pct;   // "dark" = below this percentage of the rolling 24 h max
    int32_t light_confirm;    // consecutive dark readings needed
    int32_t light_fs;         // LightFailsafe (NVS key "light_failsafe")
    int32_t light_dark_mv;    // absolute: below this is always dark (also open circuit)
    int32_t light_sat_mv;     // at/above this the light sensor counts as saturated
    int32_t fs_win_start;     // failsafe watering window start, minutes after midnight
    int32_t fs_win_end;       // failsafe watering window end (exclusive), may wrap midnight
    int32_t pump_max_run_s;   // hard cap per pump run, <= kPumpRuntimeCeilingS
    int32_t pump_flow_mlmin;  // pump delivery rate (ml/min), measured in Task 24
    int32_t portion_ml;       // water per portion
    int32_t pump_ramp_ms;     // soft start: linear ramp from 0 to 100 % power
    int32_t air_on_min;       // air pump duty cycle: on time
    int32_t air_off_min;      // air pump duty cycle: off time (> 0, never continuous)

    OperatingMode operating_mode() const { return static_cast<OperatingMode>(op_mode); }
    LightFailsafe light_failsafe() const { return static_cast<LightFailsafe>(light_fs); }
    uint32_t pump_max_run_ms() const { return static_cast<uint32_t>(pump_max_run_s) * 1000U; }
};

struct ConfigField {
    const char* key;  // NVS key, <= 15 characters
    int32_t Config::* member;
    int32_t min_value;
    int32_t max_value;
    int32_t default_value;
    const char* unit;
};

constexpr size_t kConfigFieldCount = 25;

const std::array<ConfigField, kConfigFieldCount>& config_fields();

const Config& default_config();

enum class FallbackReason { kOutOfRange };

struct Fallback {
    const char* key;
    FallbackReason reason;
    int32_t rejected_value;
    int32_t used_value;
};

struct ConfigReport {
    std::array<Fallback, kConfigFieldCount> fallbacks{};
    size_t fallback_count = 0;
};

// Replaces every out-of-range field with its default and reports each replacement.
ConfigReport sanitize_config(Config& config);

// Key/value persistence, implemented by the NVS adapter (firmware/src) and by test fakes.
class ConfigStore {
   public:
    virtual ~ConfigStore() = default;
    virtual bool read_i32(const char* key, int32_t* value) = 0;  // false: key missing
    virtual bool write_i32(const char* key, int32_t value) = 0;
    virtual bool erase(const char* key) = 0;
    virtual bool commit() = 0;
};

struct LoadResult {
    Config config;
    ConfigReport report;
    size_t missing_count = 0;  // keys not stored: default used, not an error
};

// Loads all fields; missing keys use the default. Invalid stored values fall back to the
// default, are reported and erased from the store (so "unset = default" again).
LoadResult load_config(ConfigStore& store);

// Saves a valid config (all fields). Invalid configs are rejected without writing.
bool save_config(ConfigStore& store, const Config& config);

}  // namespace autopot
