#pragma once

#include <cstdint>
#include <vector>

#include "watering.h"

namespace autopot::test {

// Records every power command; never touches hardware.
class FakePumpDriver : public PumpDriver {
   public:
    void set_power_pct(int32_t pct) override {
        power_pct = pct;
        history.push_back(pct);
        if (pct > 0) {
            ++nonzero_commands;
        }
    }

    int32_t power_pct = 0;
    int nonzero_commands = 0;
    std::vector<int32_t> history;
};

}  // namespace autopot::test
