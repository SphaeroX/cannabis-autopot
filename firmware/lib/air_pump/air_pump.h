#pragma once

#include <cstdint>

#include "config.h"

namespace autopot {

// Tank aeration duty cycle: on for on_min, then off for off_min, repeating from time 0.
// Never continuously on: off_min must be > 0, otherwise the pump stays off.
class AirPumpSchedule {
   public:
    AirPumpSchedule(int32_t on_min, int32_t off_min) : on_min_(on_min), off_min_(off_min) {}

    bool is_on(uint64_t now_ms) const {
        if (on_min_ <= 0 || off_min_ <= 0) {
            return false;
        }
        constexpr uint64_t kMinuteMs = 60ULL * 1000ULL;
        const uint64_t period_ms = static_cast<uint64_t>(on_min_ + off_min_) * kMinuteMs;
        return now_ms % period_ms < static_cast<uint64_t>(on_min_) * kMinuteMs;
    }

   private:
    int32_t on_min_;
    int32_t off_min_;
};

inline AirPumpSchedule air_pump_schedule(const Config& config) {
    return AirPumpSchedule(config.air_on_min, config.air_off_min);
}

}  // namespace autopot
