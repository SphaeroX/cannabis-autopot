#pragma once

#include <array>
#include <cstdint>

#include "config.h"

namespace autopot {

// Decides whether the grow light is in its dark phase (watering allowed only then).
// Hardware-free: light samples in mV (brighter = higher), time injected as a monotonic
// millisecond counter, local clock as minutes after midnight (-1 = no valid clock yet).

// Light sensor input, implemented by the ADC adapter (Task 23), the simulator and fakes.
class LightSensor {
   public:
    virtual ~LightSensor() = default;
    virtual bool read_mv(int32_t* mv) = 0;  // false: read error
};

struct LightGateSettings {
    int32_t dark_pct = 30;        // dark = below this share of the rolling 24 h maximum
    int32_t confirm_samples = 2;  // consecutive dark readings needed
    int32_t dark_abs_mv = 300;    // always dark below this (and the only rule before 24 h)
    int32_t saturated_mv = 3000;  // at/above: saturated
    LightFailsafe failsafe = LightFailsafe::kTimeWindow;
    int32_t window_start_min = 60;
    int32_t window_end_min = 300;  // exclusive; start > end wraps past midnight
};

LightGateSettings light_gate_settings(const Config& config);

enum class GateState { kBright, kDark, kFailsafe };
enum class LightFault { kNone, kNoDayNightChange, kSaturated };

struct LightGateOutput {
    GateState state = GateState::kBright;
    LightFault fault = LightFault::kNone;  // != kNone -> alarm (Task 11)
    bool watering_allowed = false;
};

class LightGate {
   public:
    static constexpr uint64_t kHourMs = 60ULL * 60ULL * 1000ULL;
    static constexpr uint64_t kDayMs = 24ULL * kHourMs;

    explicit LightGate(const LightGateSettings& settings);

    LightGateOutput update(int32_t light_mv, uint64_t now_ms, int32_t minutes_of_day);

    // Maximum over the hourly buckets of the last 24 h (hour of now_ms included).
    int32_t rolling_max_mv(uint64_t now_ms) const;

   private:
    enum class Confirmed { kUnknown, kBright, kDark };

    struct HourBucket {
        uint64_t hour = 0;
        int32_t max_mv = 0;
        bool used = false;
    };

    void record(int32_t light_mv, uint64_t now_ms);
    bool is_dark_candidate(int32_t light_mv, uint64_t now_ms) const;
    bool in_failsafe_window(int32_t minutes_of_day) const;

    LightGateSettings settings_;
    std::array<HourBucket, 24> buckets_{};
    bool has_samples_ = false;
    uint64_t first_sample_ms_ = 0;
    uint64_t last_transition_ms_ = 0;
    int32_t dark_streak_ = 0;
    Confirmed confirmed_ = Confirmed::kUnknown;
};

}  // namespace autopot
