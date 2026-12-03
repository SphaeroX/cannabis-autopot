#pragma once

#include <cstdint>

#include "config.h"
#include "moisture.h"
#include "pump_safety.h"

namespace autopot {

// Pump output, implemented by the LEDC adapter (Task 24), the simulator and test fakes.
class PumpDriver {
   public:
    virtual ~PumpDriver() = default;
    virtual void set_power_pct(int32_t pct) = 0;  // 0 = off, 100 = full power
};

struct WateringSettings {
    MoistureSettings moisture;
    int32_t threshold_mv = 1900;  // dry = above (inverted sensor)
    int32_t hysteresis_mv = 120;  // demand on above thr+hyst, off below thr-hyst
    int32_t rise_min_mv = 50;     // drop after watering that counts as "rose"
    uint64_t settle_ms = 0;       // wait for the wet front
    uint64_t cycle_ms = 0;        // interval between measurements
    int32_t portion_ml = 50;
    int32_t flow_ml_min = 120;
    uint32_t max_run_ms = 30000;  // hard cap per run
    uint32_t ramp_ms = 500;       // soft start
};

WateringSettings watering_settings(const Config& config);

// Runtime for `ml` at `flow_ml_min`; 0 for non-positive inputs.
uint32_t portion_runtime_ms(int32_t ml, int32_t flow_ml_min);
// Inverse: water moved in run_ms at the given flow (0 for flow <= 0).
int32_t pumped_ml(uint32_t run_ms, int32_t flow_ml_min);

// Linear soft start: 0 % at elapsed 0, 100 % from ramp_ms on (ramp_ms 0 = full power).
int32_t ramp_power_pct(uint64_t elapsed_ms, uint32_t ramp_ms);

enum class WateringState { kIdle, kPumping, kWaiting, kCooldown };

enum class WateringEvent {
    kNone,
    kMeasured,  // regular measurement, no watering
    kDeferred,  // dry but not dark: pending_water_ml set
    kBlocked,   // dry but the pump is blocked (tank empty, fault)
    kPumpStarted,
    kPumpStopped,
    kMoistureRose,  // evaluate after settle: reading fell by >= rise_min_mv
    kNoRise,        // evaluate: no clear rise (empty tank / blocked hose / sensor out)
    kSensorFault,   // a measurement returned a sensor fault
};

struct WateringInputs {
    bool light_allows = false;  // LightGateOutput::watering_allowed
    bool pump_allowed = false;  // false while TankEmpty or a sensor fault blocks the pump
};

struct TickResult {
    WateringEvent event = WateringEvent::kNone;
    bool has_reading = false;
    MoistureReading reading;
    uint32_t run_ms = 0;     // granted runtime (kPumpStarted)
    int32_t portion_ml = 0;  // requested water (kPumpStarted)
};

// Watering state machine: Idle -> (Measure) -> Pumping -> Waiting -> (Evaluate) -> Cooldown.
// Measure and Evaluate happen inside one tick. Time is injected; the controller drives the
// pump directly and every run goes through PumpSafety.
class WateringController {
   public:
    WateringController(const WateringSettings& settings, SensorReader& sensor, PumpDriver& pump);

    TickResult tick(uint64_t now_ms, const WateringInputs& inputs);

    WateringState state() const { return state_; }
    int32_t pending_water_ml() const { return pending_ml_; }
    bool demand() const { return demand_; }
    // Schedules the next regular measurement for now (e.g. after a refill acknowledgement).
    void measure_now() { measure_due_ = true; }

    // Manual run (Task 21): starts the pump for run_ms (capped by PumpSafety). Returns the
    // granted runtime, 0 if busy (pumping or waiting for an evaluation). A manual run is
    // not evaluated afterwards (no TankEmpty detection); with override_safety it keeps
    // running even while pump_allowed is false.
    uint32_t start_manual(uint64_t now_ms, uint32_t run_ms, bool override_safety);
    bool busy() const {
        return state_ == WateringState::kPumping || state_ == WateringState::kWaiting;
    }

   private:
    void update_demand(int32_t mv);
    TickResult start_pump(uint64_t now_ms, int32_t ml, int32_t before_mv);
    void stop_pump();

    WateringSettings settings_;
    SensorReader& sensor_;
    PumpDriver& pump_;
    PumpSafety safety_;
    WateringState state_ = WateringState::kIdle;
    bool started_ = false;
    bool manual_ = false;
    bool manual_override_ = false;
    bool measure_due_ = false;
    bool demand_ = false;
    int32_t pending_ml_ = 0;
    int32_t before_mv_ = 0;
    uint64_t pump_start_ms_ = 0;
    uint64_t wait_until_ms_ = 0;
    uint64_t next_measure_ms_ = 0;
};

}  // namespace autopot
