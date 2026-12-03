#include "safety.h"

namespace autopot {

bool led_on(SystemStatus status, uint64_t now_ms) {
    switch (status) {
        case SystemStatus::kTankEmpty:
            return now_ms % 1000 < 500;
        case SystemStatus::kFault: {
            const uint64_t t = now_ms % 2000;
            return t < 150 || (t >= 300 && t < 450);
        }
        case SystemStatus::kWatering:
            return now_ms % 250 < 125;
        case SystemStatus::kNormal:
            return now_ms % 5000 < 100;
    }
    return false;
}

bool ButtonDebouncer::update(bool raw_pressed, uint64_t now_ms) {
    if (!raw_pressed) {
        candidate_ = false;
        reported_ = false;
        return false;
    }
    if (!candidate_) {
        candidate_ = true;
        since_ms_ = now_ms;
    }
    if (!reported_ && now_ms - since_ms_ >= debounce_ms_) {
        reported_ = true;
        return true;
    }
    return false;
}

SafetySupervisor::SafetySupervisor(int32_t refill_drop_mv, Notifier& notifier)
    : refill_drop_mv_(refill_drop_mv), notifier_(notifier) {}

void SafetySupervisor::set(Alarm alarm, bool& flag, bool active) {
    if (flag != active) {
        flag = active;
        notifier_.set_alarm(alarm, active);
    }
}

void SafetySupervisor::on_watering(const TickResult& result) {
    if (!result.has_reading) {
        return;
    }
    const bool sensor_ok = result.reading.status == SensorStatus::kOk;
    set(Alarm::kMoistureSensor, moisture_fault_, !sensor_ok);
    if (!sensor_ok) {
        return;
    }
    const int32_t mv = result.reading.median_mv;
    if (result.event == WateringEvent::kNoRise) {
        if (!tank_empty_) {
            empty_reference_mv_ = mv;
        }
        set(Alarm::kTankEmpty, tank_empty_, true);
        return;
    }
    if (tank_empty_ && empty_reference_mv_ - mv >= refill_drop_mv_) {
        set(Alarm::kTankEmpty, tank_empty_, false);  // clearly wetter: counts as refilled
    }
}

void SafetySupervisor::on_light(LightFault fault) {
    set(Alarm::kLightSensor, light_fault_, fault != LightFault::kNone);
}

bool SafetySupervisor::on_button_press() {
    if (!tank_empty_) {
        return false;
    }
    set(Alarm::kTankEmpty, tank_empty_, false);
    return true;
}

SystemStatus SafetySupervisor::status(bool pumping) const {
    if (tank_empty_) {
        return SystemStatus::kTankEmpty;
    }
    if (moisture_fault_ || light_fault_) {
        return SystemStatus::kFault;
    }
    return pumping ? SystemStatus::kWatering : SystemStatus::kNormal;
}

}  // namespace autopot
