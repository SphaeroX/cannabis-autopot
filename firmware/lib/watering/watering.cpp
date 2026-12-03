#include "watering.h"

namespace autopot {

WateringSettings watering_settings(const Config& config) {
    WateringSettings s;
    s.moisture = moisture_settings(config);
    s.threshold_mv = config.moist_thr_mv;
    s.hysteresis_mv = config.moist_hyst_mv;
    s.rise_min_mv = config.rise_min_mv;
    s.settle_ms = static_cast<uint64_t>(config.settle_s) * 1000ULL;
    s.cycle_ms = static_cast<uint64_t>(config.cycle_s) * 1000ULL;
    s.portion_ml = config.portion_ml;
    s.flow_ml_min = config.pump_flow_mlmin;
    s.max_run_ms = config.pump_max_run_ms();
    s.ramp_ms = static_cast<uint32_t>(config.pump_ramp_ms);
    return s;
}

uint32_t portion_runtime_ms(int32_t ml, int32_t flow_ml_min) {
    if (ml <= 0 || flow_ml_min <= 0) {
        return 0;
    }
    return static_cast<uint32_t>(static_cast<int64_t>(ml) * 60000 / flow_ml_min);
}

int32_t pumped_ml(uint32_t run_ms, int32_t flow_ml_min) {
    if (flow_ml_min <= 0) {
        return 0;
    }
    return static_cast<int32_t>(static_cast<int64_t>(run_ms) * flow_ml_min / 60000);
}

int32_t ramp_power_pct(uint64_t elapsed_ms, uint32_t ramp_ms) {
    if (ramp_ms == 0 || elapsed_ms >= ramp_ms) {
        return 100;
    }
    return static_cast<int32_t>(elapsed_ms * 100 / ramp_ms);
}

WateringController::WateringController(const WateringSettings& settings, SensorReader& sensor,
                                       PumpDriver& pump)
    : settings_(settings), sensor_(sensor), pump_(pump), safety_(settings.max_run_ms) {}

void WateringController::update_demand(int32_t mv) {
    if (mv > settings_.threshold_mv + settings_.hysteresis_mv) {
        demand_ = true;
    } else if (mv < settings_.threshold_mv - settings_.hysteresis_mv) {
        demand_ = false;
    }
}

void WateringController::stop_pump() {
    safety_.stop();
    pump_.set_power_pct(0);
}

TickResult WateringController::start_pump(uint64_t now_ms, int32_t ml, int32_t before_mv) {
    TickResult result;
    const uint32_t wanted_ms = portion_runtime_ms(ml, settings_.flow_ml_min);
    result.run_ms = safety_.start(wanted_ms, now_ms);
    if (result.run_ms == 0) {
        pump_.set_power_pct(0);
        return result;
    }
    result.event = WateringEvent::kPumpStarted;
    result.portion_ml = ml;
    pending_ml_ = 0;
    before_mv_ = before_mv;
    pump_start_ms_ = now_ms;
    state_ = WateringState::kPumping;
    pump_.set_power_pct(ramp_power_pct(0, settings_.ramp_ms));
    return result;
}

uint32_t WateringController::start_manual(uint64_t now_ms, uint32_t run_ms, bool override_safety) {
    if (busy()) {
        return 0;
    }
    if (!started_) {
        started_ = true;
        next_measure_ms_ = now_ms;
    }
    const uint32_t granted = safety_.start(run_ms, now_ms);
    if (granted == 0) {
        return 0;
    }
    manual_ = true;
    manual_override_ = override_safety;
    pump_start_ms_ = now_ms;
    state_ = WateringState::kPumping;
    pump_.set_power_pct(ramp_power_pct(0, settings_.ramp_ms));
    return granted;
}

TickResult WateringController::tick(uint64_t now_ms, const WateringInputs& inputs) {
    if (!started_) {
        started_ = true;
        next_measure_ms_ = now_ms;
    }

    TickResult result;

    if (state_ == WateringState::kPumping) {
        const bool blocked = !inputs.pump_allowed && !(manual_ && manual_override_);
        if (blocked || !safety_.is_on(now_ms)) {
            stop_pump();
            if (manual_) {
                manual_ = false;  // manual runs are not evaluated
                manual_override_ = false;
                state_ = WateringState::kCooldown;
            } else {
                state_ = WateringState::kWaiting;
                wait_until_ms_ = now_ms + settings_.settle_ms;
            }
            result.event = WateringEvent::kPumpStopped;
            return result;
        }
        pump_.set_power_pct(ramp_power_pct(now_ms - pump_start_ms_, settings_.ramp_ms));
        return result;
    }

    if (state_ == WateringState::kWaiting) {
        if (now_ms < wait_until_ms_) {
            return result;
        }
        result.reading = measure_moisture(sensor_, settings_.moisture);
        result.has_reading = true;
        state_ = WateringState::kCooldown;
        next_measure_ms_ = now_ms + settings_.cycle_ms;
        if (result.reading.status != SensorStatus::kOk) {
            result.event = WateringEvent::kSensorFault;
            return result;
        }
        const int32_t drop_mv = before_mv_ - result.reading.median_mv;
        result.event = drop_mv >= settings_.rise_min_mv ? WateringEvent::kMoistureRose
                                                        : WateringEvent::kNoRise;
        update_demand(result.reading.median_mv);
        return result;
    }

    // Idle or Cooldown.
    const bool pending_ready = pending_ml_ > 0 && inputs.light_allows && inputs.pump_allowed;
    if (!pending_ready && !measure_due_ && now_ms < next_measure_ms_) {
        return result;
    }

    result.reading = measure_moisture(sensor_, settings_.moisture);
    result.has_reading = true;
    if (!pending_ready) {
        next_measure_ms_ = now_ms + settings_.cycle_ms;
    }
    measure_due_ = false;

    if (result.reading.status != SensorStatus::kOk) {
        result.event = WateringEvent::kSensorFault;
        return result;
    }

    update_demand(result.reading.median_mv);
    if (!demand_) {
        pending_ml_ = 0;
        state_ = WateringState::kIdle;
        result.event = WateringEvent::kMeasured;
        return result;
    }
    if (!inputs.pump_allowed) {
        pending_ml_ = 0;
        result.event = WateringEvent::kBlocked;
        return result;
    }
    if (!inputs.light_allows) {
        pending_ml_ = settings_.portion_ml;
        result.event = WateringEvent::kDeferred;
        return result;
    }

    const int32_t ml = pending_ml_ > 0 ? pending_ml_ : settings_.portion_ml;
    const TickResult started = start_pump(now_ms, ml, result.reading.median_mv);
    result.event = started.event;
    result.run_ms = started.run_ms;
    result.portion_ml = started.portion_ml;
    return result;
}

}  // namespace autopot
