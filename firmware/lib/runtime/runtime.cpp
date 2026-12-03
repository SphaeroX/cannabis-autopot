#include "runtime.h"

namespace autopot {

Runtime::Runtime(const Config& config, SensorReader& moisture, LightSensor& light, PumpDriver& pump,
                 Notifier& notifier)
    : light_sensor_(light),
      watering_settings_(watering_settings(config)),
      gate_(light_gate_settings(config)),
      watering_(watering_settings(config), moisture, pump),
      safety_(config.refill_drop_mv, notifier),
      air_(air_pump_schedule(config)) {}

ManualOutcome Runtime::request_manual(const ManualRequest& request, uint64_t now_ms) {
    if (!request.override_safety) {
        if (safety_.tank_empty()) {
            return {ManualResult::kBlockedTankEmpty, 0, false};
        }
        if (safety_.moisture_fault()) {
            return {ManualResult::kBlockedSensorFault, 0, false};
        }
    }
    if (watering_.busy()) {
        return {ManualResult::kBusy, 0, false};
    }
    const uint32_t wanted =
        request.water_ml > 0 ? portion_runtime_ms(request.water_ml, watering_settings_.flow_ml_min)
                             : request.pump_ms;
    const uint32_t granted = watering_.start_manual(now_ms, wanted, request.override_safety);
    if (granted == 0) {
        return {ManualResult::kBusy, 0, false};
    }
    return {ManualResult::kStarted, granted, wanted > granted};
}

RuntimeOutput Runtime::tick(uint64_t now_ms, int32_t minutes_of_day, bool button_pressed) {
    RuntimeOutput out;
    if (!started_) {
        started_ = true;
        next_light_ms_ = now_ms;
    }

    if (button_pressed && safety_.on_button_press()) {
        out.refill_acknowledged = true;
        watering_.measure_now();
    }

    if (now_ms >= next_light_ms_) {
        next_light_ms_ = now_ms + kLightSampleMs;
        int32_t light_mv = 0;
        if (light_sensor_.read_mv(&light_mv)) {
            light_out_ = gate_.update(light_mv, now_ms, minutes_of_day);
            safety_.on_light(light_out_.fault);
            out.light_sampled = true;
        }
    }
    out.light = light_out_;

    out.watering = watering_.tick(now_ms, {light_out_.watering_allowed, safety_.pump_allowed()});
    safety_.on_watering(out.watering);

    out.status = safety_.status(watering_.state() == WateringState::kPumping);
    out.air_pump_on = air_.is_on(now_ms);
    return out;
}

}  // namespace autopot
