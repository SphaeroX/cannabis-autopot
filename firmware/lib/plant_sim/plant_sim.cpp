#include "plant_sim.h"

#include <cmath>

namespace autopot {

namespace {
constexpr uint64_t kStepMs = 60ULL * 1000ULL;
constexpr double kHourMs = 3600.0 * 1000.0;
constexpr int32_t kMinutesPerDay = 24 * 60;
}  // namespace

PlantModel::PlantModel(const PlantSimParams& params)
    : p_(params), soil_mv_(params.start_soil_mv), tank_ml_(params.tank_ml) {}

void PlantModel::schedule(uint64_t at_ms, double ml) {
    for (Arrival& a : arrivals_) {
        if (!a.used) {
            a = {at_ms, ml, true};
            return;
        }
    }
    arrivals_.back().ml += ml;  // queue full: merge into the last slot
}

void PlantModel::apply_arrivals() {
    for (Arrival& a : arrivals_) {
        if (a.used && a.at_ms <= t_ms_) {
            // The runoff share drains back to the tank; only the rest wets the soil.
            const double runoff_ml = a.ml * p_.runoff_pct / 100.0;
            soil_mv_ -= (a.ml - runoff_ml) * p_.mv_per_ml;
            tank_ml_ += runoff_ml;
            if (tank_ml_ > p_.tank_capacity_ml) {
                tank_ml_ = p_.tank_capacity_ml;
            }
            a.used = false;
        }
    }
    clamp_soil();
}

void PlantModel::clamp_soil() {
    if (soil_mv_ < p_.soil_wet_limit_mv) {
        soil_mv_ = p_.soil_wet_limit_mv;
    }
    if (soil_mv_ > p_.soil_dry_limit_mv) {
        soil_mv_ = p_.soil_dry_limit_mv;
    }
}

void PlantModel::advance(uint64_t now_ms) {
    while (t_ms_ < now_ms) {
        const uint64_t dt = now_ms - t_ms_ < kStepMs ? now_ms - t_ms_ : kStepMs;
        if (pump_pct_ > 0 && tank_ml_ > 0.0) {
            double ml = p_.flow_ml_min * (static_cast<double>(dt) / 60000.0) * pump_pct_ / 100.0;
            if (ml > tank_ml_) {
                ml = tank_ml_;
            }
            tank_ml_ -= ml;
            pumped_ml_ += ml;
            schedule(t_ms_ + p_.wet_front_delay_ms, ml);
        }
        const int32_t rate = lights_on(t_ms_) ? p_.dry_rate_light_mv_h : p_.dry_rate_dark_mv_h;
        soil_mv_ += rate * (static_cast<double>(dt) / kHourMs);
        t_ms_ += dt;
        apply_arrivals();
    }
}

int32_t PlantModel::soil_mv() const {
    return static_cast<int32_t>(std::lround(soil_mv_));
}

int32_t PlantModel::sensor_mv() const {
    return moisture_unplugged_ ? kUnpluggedMv : soil_mv();
}

int32_t PlantModel::minutes_of_day(uint64_t now_ms) const {
    const uint64_t minutes = static_cast<uint64_t>(p_.start_minute_of_day) + now_ms / 60000ULL;
    return static_cast<int32_t>(minutes % kMinutesPerDay);
}

bool PlantModel::lights_on(uint64_t now_ms) const {
    if (override_ == LightOverride::kBright) {
        return true;
    }
    if (override_ == LightOverride::kDark) {
        return false;
    }
    const int32_t since_on =
        (minutes_of_day(now_ms) - p_.lights_on_minute + kMinutesPerDay) % kMinutesPerDay;
    return since_on < p_.photoperiod_h * 60;
}

int32_t PlantModel::light_mv() const {
    if (light_fault_ == SimLightFault::kSaturated) {
        return kSaturatedMv;
    }
    if (light_fault_ == SimLightFault::kOpen) {
        return 0;
    }
    return lights_on(t_ms_) ? p_.light_on_mv : p_.light_off_mv;
}

int32_t PlantModel::tank_ml() const {
    return static_cast<int32_t>(std::lround(tank_ml_));
}

int32_t PlantModel::pumped_total_ml() const {
    return static_cast<int32_t>(std::lround(pumped_ml_));
}

void PlantModel::set_tank_ml(int32_t ml) {
    tank_ml_ = ml < 0 ? 0 : (ml > p_.tank_capacity_ml ? p_.tank_capacity_ml : ml);
}

void PlantModel::set_soil_mv(int32_t mv) {
    soil_mv_ = mv;
    clamp_soil();
}

}  // namespace autopot
