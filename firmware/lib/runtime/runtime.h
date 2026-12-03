#pragma once

#include <cstdint>

#include "air_pump.h"
#include "config.h"
#include "light_gate.h"
#include "moisture.h"
#include "safety.h"
#include "watering.h"

namespace autopot {

// Pump driver that does nothing: used in `real` mode until the LEDC adapter exists (Task 24).
class NullPumpDriver : public PumpDriver {
   public:
    void set_power_pct(int32_t /*pct*/) override {}
};

// sim -> the simulator's pump (never touches GPIOs); real -> the hardware driver.
inline PumpDriver& select_pump_driver(OperatingMode mode, PumpDriver& sim, PumpDriver& hardware) {
    return mode == OperatingMode::kReal ? hardware : sim;
}

// Manual watering / pump test (Task 21). Exactly one of water_ml / pump_ms is > 0.
struct ManualRequest {
    int32_t water_ml;
    uint32_t pump_ms;
    bool override_safety;
};

enum class ManualResult { kStarted, kBlockedTankEmpty, kBlockedSensorFault, kBusy };

struct ManualOutcome {
    ManualResult result;
    uint32_t run_ms;  // granted runtime (kStarted)
    bool clamped;     // the request was longer than the hard maximum
};

struct RuntimeOutput {
    TickResult watering;
    LightGateOutput light;
    bool light_sampled = false;
    SystemStatus status = SystemStatus::kNormal;
    bool air_pump_on = false;
    bool refill_acknowledged = false;
};

// The complete control loop, hardware-free: light gate, watering controller, safety
// supervisor and air pump, wired to the sensor/pump interfaces. Used by the PC simulation
// and by the board firmware (sim and real mode). Time is the (possibly accelerated) control
// time; real-time concerns (LED blinking, button debounce) stay with the caller.
class Runtime {
   public:
    static constexpr uint64_t kLightSampleMs = 60ULL * 1000ULL;

    Runtime(const Config& config, SensorReader& moisture, LightSensor& light, PumpDriver& pump,
            Notifier& notifier);

    // minutes_of_day: local time for the failsafe window, -1 if unknown.
    // button_pressed: a debounced press of the refill button (or its serial substitute).
    RuntimeOutput tick(uint64_t now_ms, int32_t minutes_of_day, bool button_pressed);

    const SafetySupervisor& safety() const { return safety_; }
    const WateringController& watering() const { return watering_; }
    const LightGateOutput& light() const { return light_out_; }

    // Starts a manual run unless TankEmpty or a moisture fault blocks it (override_safety
    // runs anyway). Always capped by the hard maximum runtime.
    ManualOutcome request_manual(const ManualRequest& request, uint64_t now_ms);

   private:
    LightSensor& light_sensor_;
    WateringSettings watering_settings_;
    LightGate gate_;
    WateringController watering_;
    SafetySupervisor safety_;
    AirPumpSchedule air_;
    LightGateOutput light_out_;
    bool started_ = false;
    uint64_t next_light_ms_ = 0;
};

}  // namespace autopot
