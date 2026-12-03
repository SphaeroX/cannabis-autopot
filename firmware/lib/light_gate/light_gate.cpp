#include "light_gate.h"

namespace autopot {

LightGateSettings light_gate_settings(const Config& config) {
    LightGateSettings settings;
    settings.dark_pct = config.light_dark_pct;
    settings.confirm_samples = config.light_confirm;
    settings.dark_abs_mv = config.light_dark_mv;
    settings.saturated_mv = config.light_sat_mv;
    settings.failsafe = config.light_failsafe();
    settings.window_start_min = config.fs_win_start;
    settings.window_end_min = config.fs_win_end;
    return settings;
}

LightGate::LightGate(const LightGateSettings& settings) : settings_(settings) {}

void LightGate::record(int32_t light_mv, uint64_t now_ms) {
    const uint64_t hour = now_ms / kHourMs;
    HourBucket& bucket = buckets_[hour % buckets_.size()];
    if (!bucket.used || bucket.hour != hour) {
        bucket.hour = hour;
        bucket.max_mv = light_mv;
        bucket.used = true;
    } else if (light_mv > bucket.max_mv) {
        bucket.max_mv = light_mv;
    }
}

int32_t LightGate::rolling_max_mv(uint64_t now_ms) const {
    const uint64_t now_hour = now_ms / kHourMs;
    int32_t max_mv = 0;
    for (const HourBucket& bucket : buckets_) {
        if (bucket.used && bucket.hour <= now_hour && now_hour - bucket.hour < buckets_.size() &&
            bucket.max_mv > max_mv) {
            max_mv = bucket.max_mv;
        }
    }
    return max_mv;
}

bool LightGate::is_dark_candidate(int32_t light_mv, uint64_t now_ms) const {
    if (light_mv < settings_.dark_abs_mv) {
        return true;  // includes the open circuit (0 V): fail-safe for the plant
    }
    const bool history_complete = now_ms - first_sample_ms_ >= kDayMs;
    if (!history_complete) {
        return false;
    }
    const int64_t threshold_x100 =
        static_cast<int64_t>(settings_.dark_pct) * rolling_max_mv(now_ms);
    return static_cast<int64_t>(light_mv) * 100 < threshold_x100;
}

bool LightGate::in_failsafe_window(int32_t minutes_of_day) const {
    if (minutes_of_day < 0) {
        return false;  // no valid clock: behave like "block"
    }
    const int32_t start = settings_.window_start_min;
    const int32_t end = settings_.window_end_min;
    if (start < end) {
        return minutes_of_day >= start && minutes_of_day < end;
    }
    if (start > end) {
        return minutes_of_day >= start || minutes_of_day < end;
    }
    return false;
}

LightGateOutput LightGate::update(int32_t light_mv, uint64_t now_ms, int32_t minutes_of_day) {
    if (!has_samples_) {
        has_samples_ = true;
        first_sample_ms_ = now_ms;
        last_transition_ms_ = now_ms;
    }
    record(light_mv, now_ms);

    Confirmed next = confirmed_;
    if (is_dark_candidate(light_mv, now_ms)) {
        ++dark_streak_;
        if (dark_streak_ >= settings_.confirm_samples) {
            next = Confirmed::kDark;
        }
    } else {
        dark_streak_ = 0;
        next = Confirmed::kBright;  // brightness ends the dark phase immediately
    }
    if (next != confirmed_) {
        if (confirmed_ != Confirmed::kUnknown) {
            last_transition_ms_ = now_ms;  // a real day/night change
        }
        confirmed_ = next;
    }

    LightGateOutput out;
    if (now_ms - last_transition_ms_ >= kDayMs) {
        out.fault = light_mv >= settings_.saturated_mv ? LightFault::kSaturated
                                                       : LightFault::kNoDayNightChange;
    }

    const bool dark = confirmed_ == Confirmed::kDark;
    if (out.fault != LightFault::kNone && !dark) {
        // Implausible and not reading dark: the sensor cannot be trusted.
        out.state = GateState::kFailsafe;
        out.watering_allowed =
            settings_.failsafe == LightFailsafe::kTimeWindow && in_failsafe_window(minutes_of_day);
        return out;
    }
    // Stuck dark (e.g. open circuit) keeps watering allowed; the fault still raises an alarm.
    out.state = dark ? GateState::kDark : GateState::kBright;
    out.watering_allowed = dark;
    return out;
}

}  // namespace autopot
