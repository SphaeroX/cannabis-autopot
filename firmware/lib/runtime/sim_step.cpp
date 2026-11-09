#include "sim_step.h"

namespace autopot {

RuntimeOutput step_sim(PlantModel& model, Runtime& runtime, uint64_t from_ms, uint64_t to_ms,
                       bool button_pressed) {
    RuntimeOutput merged;
    TickResult last_watering;
    bool have_watering = false;
    bool light_sampled = false;
    LightGateOutput light;
    bool refill = false;
    uint64_t t = from_ms;
    bool press = button_pressed;
    while (true) {
        const bool pumping = runtime.watering().state() == WateringState::kPumping;
        const uint64_t next = pumping && to_ms > t + kSimPumpStepMs ? t + kSimPumpStepMs : to_ms;
        model.advance(next);
        merged = runtime.tick(next, model.minutes_of_day(next), press);
        press = false;
        if (merged.watering.event != WateringEvent::kNone || merged.watering.has_reading) {
            last_watering = merged.watering;
            have_watering = true;
        }
        if (merged.light_sampled) {
            light_sampled = true;
            light = merged.light;
        }
        refill = refill || merged.refill_acknowledged;
        t = next;
        if (t >= to_ms) {
            break;
        }
    }
    if (have_watering) {
        merged.watering = last_watering;
    }
    if (light_sampled) {
        merged.light_sampled = true;
        merged.light = light;
    }
    merged.refill_acknowledged = refill;
    return merged;
}

}  // namespace autopot
