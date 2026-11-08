#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "moisture.h"

namespace autopot::test {

// Scripted SensorReader: returns the queued samples in order, records power and timing.
class FakeSensorReader : public SensorReader {
   public:
    void set_power(bool on) override {
        powered = on;
        if (on) {
            ++power_on_count;
        } else {
            ++power_off_count;
        }
    }

    void delay_ms(uint32_t ms) override {
        total_delay_ms += ms;
        if (powered && reads_while_powered == 0) {
            settle_before_first_read_ms += ms;
        }
    }

    bool read_mv(int32_t* mv) override {
        ++read_count;
        if (!powered) {
            ++reads_while_unpowered;
        } else {
            ++reads_while_powered;
        }
        if (fail_at_read >= 0 && read_count - 1 == static_cast<size_t>(fail_at_read)) {
            return false;
        }
        if (samples.empty()) {
            return false;
        }
        *mv = samples[next % samples.size()];
        ++next;
        return true;
    }

    std::vector<int32_t> samples;
    int fail_at_read = -1;  // index of the read that fails, -1 = never

    bool powered = false;
    int power_on_count = 0;
    int power_off_count = 0;
    size_t read_count = 0;
    size_t reads_while_powered = 0;
    size_t reads_while_unpowered = 0;
    uint32_t total_delay_ms = 0;
    uint32_t settle_before_first_read_ms = 0;

   private:
    size_t next = 0;
};

}  // namespace autopot::test
