#include "alarm_policy.h"

#include <cstdio>

namespace autopot {

namespace {

constexpr uint64_t kHourMs = 60ULL * 60ULL * 1000ULL;

const char* text_for(const AlarmMessage& m) {
    switch (m.alarm) {
        case Alarm::kTankEmpty:
            switch (m.kind) {
                case MessageKind::kRaised:
                    return "Autopot: tank empty. Watering is blocked - refill the tank and press "
                           "the refill button.";
                case MessageKind::kReminder:
                    return "Autopot reminder: the tank is still empty, watering stays blocked.";
                case MessageKind::kResolved:
                    return "Autopot: tank refilled, watering resumes.";
            }
            break;
        case Alarm::kMoistureSensor:
            switch (m.kind) {
                case MessageKind::kRaised:
                    return "Autopot: moisture sensor fault. Watering is blocked - check the "
                           "sensor and its cable.";
                case MessageKind::kReminder:
                    return "Autopot reminder: the moisture sensor still reports a fault.";
                case MessageKind::kResolved:
                    return "Autopot: moisture sensor OK again, watering resumes.";
            }
            break;
        case Alarm::kLightSensor:
            switch (m.kind) {
                case MessageKind::kRaised:
                    return "Autopot: light sensor implausible. Watering follows the failsafe - "
                           "check the light sensor.";
                case MessageKind::kReminder:
                    return "Autopot reminder: the light sensor is still implausible.";
                case MessageKind::kResolved:
                    return "Autopot: light sensor OK again.";
            }
            break;
    }
    return "Autopot: alarm";
}

}  // namespace

AlarmPolicy::AlarmPolicy(const AlarmPolicySettings& settings) : settings_(settings) {
    if (settings_.max_per_hour > kMaxPerHourCap) {
        settings_.max_per_hour = kMaxPerHourCap;
    }
}

void AlarmPolicy::set_alarm(Alarm alarm, bool active, uint64_t now_ms) {
    State& s = states_[static_cast<size_t>(alarm)];
    if (active == s.active) {
        return;
    }
    s.active = active;
    if (active) {
        s.since_ms = now_ms;
        s.resolve_due = false;  // still announced: a quick re-raise needs no new message
    } else if (s.announced) {
        s.resolve_due = true;
    }
}

bool AlarmPolicy::rate_allows(uint64_t now_ms) const {
    size_t recent = 0;
    for (size_t i = 0; i < sent_count_; ++i) {
        if (now_ms - sent_ms_[i] < kHourMs) {
            ++recent;
        }
    }
    return recent < settings_.max_per_hour;
}

void AlarmPolicy::record_send(uint64_t now_ms) {
    sent_ms_[sent_next_] = now_ms;
    sent_next_ = (sent_next_ + 1) % kMaxPerHourCap;
    if (sent_count_ < kMaxPerHourCap) {
        ++sent_count_;
    }
}

size_t AlarmPolicy::poll(uint64_t now_ms, AlarmMessage* out, size_t max) {
    size_t n = 0;
    for (size_t i = 0; i < kAlarmCount && n < max; ++i) {
        State& s = states_[i];
        MessageKind kind;
        if (s.active && !s.announced && now_ms - s.since_ms >= settings_.debounce_ms) {
            kind = MessageKind::kRaised;
        } else if (s.active && s.announced && now_ms - s.last_notice_ms >= settings_.repeat_ms) {
            kind = MessageKind::kReminder;
        } else if (!s.active && s.resolve_due) {
            kind = MessageKind::kResolved;
        } else {
            continue;
        }
        if (!rate_allows(now_ms)) {
            continue;  // held back until the rolling hour has room
        }
        record_send(now_ms);
        out[n++] = AlarmMessage{static_cast<Alarm>(i), kind};
        if (kind == MessageKind::kResolved) {
            s.announced = false;
            s.resolve_due = false;
        } else {
            s.announced = true;
            s.last_notice_ms = now_ms;
        }
    }
    return n;
}

size_t format_alarm_message(const AlarmMessage& message, bool sim_mode, char* out, size_t cap) {
    const int len = std::snprintf(out, cap, "%s%s", sim_mode ? "[SIM] " : "", text_for(message));
    if (len < 0 || static_cast<size_t>(len) >= cap) {
        return 0;
    }
    return static_cast<size_t>(len);
}

}  // namespace autopot
