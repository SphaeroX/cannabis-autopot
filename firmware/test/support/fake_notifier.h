#pragma once

#include <array>
#include <cstddef>

#include "safety.h"

namespace autopot::test {

// Counts raise/resolve calls per alarm.
class FakeNotifier : public Notifier {
   public:
    void set_alarm(Alarm alarm, bool active) override {
        const size_t i = static_cast<size_t>(alarm);
        if (active) {
            ++raised[i];
        } else {
            ++resolved[i];
        }
        state[i] = active;
    }

    int raised_count(Alarm alarm) const { return raised[static_cast<size_t>(alarm)]; }
    int resolved_count(Alarm alarm) const { return resolved[static_cast<size_t>(alarm)]; }
    bool active(Alarm alarm) const { return state[static_cast<size_t>(alarm)]; }

   private:
    std::array<int, kAlarmCount> raised{};
    std::array<int, kAlarmCount> resolved{};
    std::array<bool, kAlarmCount> state{};
};

}  // namespace autopot::test
