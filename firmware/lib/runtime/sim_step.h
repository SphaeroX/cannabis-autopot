#pragma once

#include <cstdint>

#include "plant_sim.h"
#include "runtime.h"

namespace autopot {

// Step size while the pump runs (control time). Keeps the pumped volume, the soft start and
// the hard maximum runtime exact at any time-lapse factor.
constexpr uint64_t kSimPumpStepMs = 100;

// Sim mode: brings the model and the runtime from from_ms to to_ms. Normally one tick at
// to_ms; while the pump runs, ticks every kSimPumpStepMs. The result is the last tick's
// output, with the most recent watering event or reading, a light sample and a refill
// acknowledgement of earlier ticks kept. The button press goes to the first tick only.
RuntimeOutput step_sim(PlantModel& model, Runtime& runtime, uint64_t from_ms, uint64_t to_ms,
                       bool button_pressed);

}  // namespace autopot
