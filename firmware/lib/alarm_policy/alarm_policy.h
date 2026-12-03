#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "safety.h"

namespace autopot {

// Decides when an alarm becomes a push message (Telegram, Task 16). Real time, not sim time.
// - Debounce: an alarm must stay active for debounce_ms before it is announced; if it clears
//   earlier, nothing is sent at all.
// - One message per raise, however often the alarm is reported.
// - Reminder every repeat_ms while it stays active.
// - All-clear when it clears, only if the raise was announced.
// - Rate limit: at most max_per_hour messages in any rolling hour; due messages wait.

struct AlarmPolicySettings {
    uint64_t debounce_ms = 30ULL * 1000ULL;
    uint32_t max_per_hour = 6;
    uint64_t repeat_ms = 12ULL * 60ULL * 60ULL * 1000ULL;
};

enum class MessageKind { kRaised, kReminder, kResolved };

struct AlarmMessage {
    Alarm alarm;
    MessageKind kind;
};

class AlarmPolicy {
   public:
    static constexpr size_t kMaxPerHourCap = 16;

    explicit AlarmPolicy(const AlarmPolicySettings& settings);

    void set_alarm(Alarm alarm, bool active, uint64_t now_ms);
    // Returns the messages to send now (at most `max`), in alarm order.
    size_t poll(uint64_t now_ms, AlarmMessage* out, size_t max);

   private:
    struct State {
        bool active = false;
        uint64_t since_ms = 0;
        bool announced = false;
        uint64_t last_notice_ms = 0;
        bool resolve_due = false;
    };

    bool rate_allows(uint64_t now_ms) const;
    void record_send(uint64_t now_ms);

    AlarmPolicySettings settings_;
    std::array<State, kAlarmCount> states_{};
    std::array<uint64_t, kMaxPerHourCap> sent_ms_{};
    size_t sent_count_ = 0;  // number of valid entries in sent_ms_ (ring)
    size_t sent_next_ = 0;
};

// English message text without secrets; "[SIM] " prefix in sim mode. Returns the length.
size_t format_alarm_message(const AlarmMessage& message, bool sim_mode, char* out, size_t cap);

}  // namespace autopot
