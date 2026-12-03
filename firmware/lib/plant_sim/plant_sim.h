#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "light_gate.h"
#include "moisture.h"
#include "watering.h"

namespace autopot {

// Simulated plant for dry runs (PC and board sim mode). All parameters are plausible
// estimates, not measurements (see docs/architecture.md, "Simulation").
struct PlantSimParams {
    int32_t start_soil_mv = 2100;      // start dry, so the first dark phase waters
    int32_t soil_wet_limit_mv = 1100;  // wettest possible reading
    int32_t soil_dry_limit_mv = 2800;  // driest possible reading
    int32_t dry_rate_light_mv_h = 30;  // drying while the grow light is on
    int32_t dry_rate_dark_mv_h = 10;   // drying in the dark phase
    // soil reading falls per ml absorbed: the sensor range (~1700 mV) spans ~850 ml, about the
    // plant-available water of a 3-5 L pot; with the drying rates ~300 ml/day (pot-size.md)
    int32_t mv_per_ml = 2;
    uint64_t wet_front_delay_ms = 10ULL * 60ULL * 1000ULL;
    int32_t tank_ml = 1600;  // tank modelled in CAD: ~1.65 L
    int32_t tank_capacity_ml = 1650;
    int32_t runoff_pct = 20;    // share of arriving water that drains back
    int32_t flow_ml_min = 120;  // pump at 100 % power
    int32_t light_on_mv = 2200;
    int32_t light_off_mv = 50;
    int32_t lights_on_minute = 6 * 60;      // grow light switches on at 06:00 ...
    int32_t photoperiod_h = 18;             // ... and stays on for 18 h
    int32_t start_minute_of_day = 20 * 60;  // simulation starts at 20:00
};

enum class LightOverride { kAuto, kBright, kDark };
enum class SimLightFault { kNone, kSaturated, kOpen };

class PlantModel {
   public:
    static constexpr int32_t kUnpluggedMv = 20;
    static constexpr int32_t kSaturatedMv = 3300;

    explicit PlantModel(const PlantSimParams& params);

    // Integrates drying, pump flow and arriving water up to now_ms (monotonic, sim time).
    void advance(uint64_t now_ms);
    // Takes effect from the current model time on (call advance() first).
    void set_pump_power(int32_t pct) { pump_pct_ = pct < 0 ? 0 : (pct > 100 ? 100 : pct); }

    int32_t soil_mv() const;
    int32_t sensor_mv() const;
    int32_t light_mv() const;
    bool lights_on(uint64_t now_ms) const;
    int32_t minutes_of_day(uint64_t now_ms) const;
    int32_t tank_ml() const;
    int32_t pumped_total_ml() const;
    int32_t pump_power() const { return pump_pct_; }

    void set_tank_ml(int32_t ml);
    void set_soil_mv(int32_t mv);
    void set_light_override(LightOverride override_mode) { override_ = override_mode; }
    void set_moisture_unplugged(bool unplugged) { moisture_unplugged_ = unplugged; }
    void set_light_fault(SimLightFault fault) { light_fault_ = fault; }
    LightOverride light_override() const { return override_; }
    bool moisture_unplugged() const { return moisture_unplugged_; }
    SimLightFault light_fault() const { return light_fault_; }

   private:
    struct Arrival {
        uint64_t at_ms = 0;
        double ml = 0.0;
        bool used = false;
    };

    void schedule(uint64_t at_ms, double ml);
    void apply_arrivals();
    void clamp_soil();

    PlantSimParams p_;
    uint64_t t_ms_ = 0;
    double soil_mv_;
    double tank_ml_;
    double pumped_ml_ = 0.0;
    int32_t pump_pct_ = 0;
    std::array<Arrival, 16> arrivals_{};
    LightOverride override_ = LightOverride::kAuto;
    bool moisture_unplugged_ = false;
    SimLightFault light_fault_ = SimLightFault::kNone;
};

// Time-lapse clock: sim time = factor x real time, continuous across factor changes.
class AcceleratedClock {
   public:
    explicit AcceleratedClock(uint32_t factor) : factor_(factor) {}
    uint64_t now(uint64_t real_ms) const {
        return sim_base_ms_ + (real_ms - real_base_ms_) * factor_;
    }
    void set_factor(uint32_t factor, uint64_t real_ms) {
        sim_base_ms_ = now(real_ms);
        real_base_ms_ = real_ms;
        factor_ = factor;
    }
    uint32_t factor() const { return factor_; }

   private:
    uint32_t factor_;
    uint64_t sim_base_ms_ = 0;
    uint64_t real_base_ms_ = 0;
};

// Interface adapters onto the model. They never touch hardware.
class SimSensorReader : public SensorReader {
   public:
    explicit SimSensorReader(const PlantModel& model) : model_(model) {}
    void set_power(bool /*on*/) override {}
    void delay_ms(uint32_t /*ms*/) override {}
    bool read_mv(int32_t* mv) override {
        *mv = model_.sensor_mv();
        return true;
    }

   private:
    const PlantModel& model_;
};

class SimLightSensor : public LightSensor {
   public:
    explicit SimLightSensor(const PlantModel& model) : model_(model) {}
    bool read_mv(int32_t* mv) override {
        *mv = model_.light_mv();
        return true;
    }

   private:
    const PlantModel& model_;
};

class SimPumpDriver : public PumpDriver {
   public:
    explicit SimPumpDriver(PlantModel& model) : model_(model) {}
    void set_power_pct(int32_t pct) override { model_.set_pump_power(pct); }

   private:
    PlantModel& model_;
};

}  // namespace autopot
