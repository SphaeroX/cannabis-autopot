#pragma once

#include "config.h"

namespace autopot {

// Starts the control task: the hardware-free Runtime driven by an esp_timer clock with
// time-lapse. Mode sim (default): simulated plant, pump GPIOs are never driven. Mode real:
// sensors still simulated, pump output disabled (NullPumpDriver) until Tasks 23/24.
// Also starts the serial sim console. Call once from app_main after the config is loaded.
void start_control_loop(const Config& config);

}  // namespace autopot
