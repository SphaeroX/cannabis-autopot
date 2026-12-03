#pragma once

#include <cstddef>
#include <cstdint>

#include "config.h"

namespace autopot {

// Capacitive soil moisture sensor, inverted signal: dry = high mV, wet = low mV.
// Thresholds are applied in mV; percent is for display only.

constexpr size_t kMaxMoistureSamples = 31;      // matches the moist_samples config range
constexpr uint32_t kSensorSettleMs = 20;        // after power-on (research: 10–20 ms)
constexpr int32_t kMinCalibrationSpanMv = 300;  // dry must exceed wet by at least this (assumed)

// Hardware access, implemented by the ADC adapter (Task 23), the simulator and test fakes.
class SensorReader {
   public:
    virtual ~SensorReader() = default;
    virtual void set_power(bool on) = 0;
    virtual void delay_ms(uint32_t ms) = 0;
    virtual bool read_mv(int32_t* mv) = 0;  // false: read error
};

struct MoistureSettings {
    int32_t dry_mv = 0;
    int32_t wet_mv = 0;
    int32_t fault_min_mv = 0;
    int32_t fault_max_mv = 0;
    int32_t samples = 1;
};

MoistureSettings moisture_settings(const Config& config);

enum class SensorStatus { kOk, kTooLow, kTooHigh, kReadError };
enum class CalibrationStatus { kOk, kDryNotAboveWet, kSpanTooSmall };

struct MoistureReading {
    SensorStatus status = SensorStatus::kReadError;
    int32_t median_mv = 0;
    int32_t percent = 0;  // only meaningful if calibration_valid
    bool calibration_valid = false;
};

// Median without modifying the input; count must be 1..kMaxMoistureSamples.
// An even count gives the mean of the middle pair.
int32_t median_mv(const int32_t* values, size_t count);

// 0 % at dry_mv, 100 % at wet_mv, clamped. Requires a valid calibration.
int32_t moisture_percent(int32_t mv, int32_t dry_mv, int32_t wet_mv);

CalibrationStatus check_calibration(int32_t dry_mv, int32_t wet_mv);

// Below min or above max (exclusive) = sensor fault.
SensorStatus classify_mv(int32_t mv, int32_t min_mv, int32_t max_mv);

// Powers the sensor, waits kSensorSettleMs, takes `samples` readings (clamped to
// 1..kMaxMoistureSamples), powers it off again (also on errors) and evaluates the median.
MoistureReading measure_moisture(SensorReader& reader, const MoistureSettings& settings);

}  // namespace autopot
