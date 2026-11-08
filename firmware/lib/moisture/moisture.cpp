#include "moisture.h"

#include <array>

namespace autopot {

MoistureSettings moisture_settings(const Config& config) {
    MoistureSettings settings;
    settings.dry_mv = config.moist_dry_mv;
    settings.wet_mv = config.moist_wet_mv;
    settings.fault_min_mv = config.sens_min_mv;
    settings.fault_max_mv = config.sens_max_mv;
    settings.samples = config.moist_samples;
    return settings;
}

int32_t median_mv(const int32_t* values, size_t count) {
    if (count == 0) {
        return 0;
    }
    if (count > kMaxMoistureSamples) {
        count = kMaxMoistureSamples;
    }
    std::array<int32_t, kMaxMoistureSamples> sorted{};
    for (size_t i = 0; i < count; ++i) {
        // Insertion sort into the fixed buffer: no heap, n <= 31.
        size_t j = i;
        while (j > 0 && sorted[j - 1] > values[i]) {
            sorted[j] = sorted[j - 1];
            --j;
        }
        sorted[j] = values[i];
    }
    const size_t mid = count / 2;
    if (count % 2 == 1) {
        return sorted[mid];
    }
    return (sorted[mid - 1] + sorted[mid]) / 2;
}

int32_t moisture_percent(int32_t mv, int32_t dry_mv, int32_t wet_mv) {
    const int32_t span = dry_mv - wet_mv;
    if (span <= 0) {
        return 0;
    }
    if (mv >= dry_mv) {
        return 0;
    }
    if (mv <= wet_mv) {
        return 100;
    }
    return ((dry_mv - mv) * 100 + span / 2) / span;
}

CalibrationStatus check_calibration(int32_t dry_mv, int32_t wet_mv) {
    if (dry_mv <= wet_mv) {
        return CalibrationStatus::kDryNotAboveWet;
    }
    if (dry_mv - wet_mv < kMinCalibrationSpanMv) {
        return CalibrationStatus::kSpanTooSmall;
    }
    return CalibrationStatus::kOk;
}

SensorStatus classify_mv(int32_t mv, int32_t min_mv, int32_t max_mv) {
    if (mv < min_mv) {
        return SensorStatus::kTooLow;
    }
    if (mv > max_mv) {
        return SensorStatus::kTooHigh;
    }
    return SensorStatus::kOk;
}

MoistureReading measure_moisture(SensorReader& reader, const MoistureSettings& settings) {
    size_t count = settings.samples < 1 ? 1 : static_cast<size_t>(settings.samples);
    if (count > kMaxMoistureSamples) {
        count = kMaxMoistureSamples;
    }

    std::array<int32_t, kMaxMoistureSamples> samples{};
    MoistureReading reading;

    reader.set_power(true);
    reader.delay_ms(kSensorSettleMs);
    bool read_ok = true;
    for (size_t i = 0; i < count; ++i) {
        if (!reader.read_mv(&samples[i])) {
            read_ok = false;
            break;
        }
    }
    reader.set_power(false);

    if (!read_ok) {
        reading.status = SensorStatus::kReadError;
        return reading;
    }

    reading.median_mv = median_mv(samples.data(), count);
    reading.status = classify_mv(reading.median_mv, settings.fault_min_mv, settings.fault_max_mv);
    reading.calibration_valid =
        check_calibration(settings.dry_mv, settings.wet_mv) == CalibrationStatus::kOk;
    if (reading.calibration_valid) {
        reading.percent = moisture_percent(reading.median_mv, settings.dry_mv, settings.wet_mv);
    }
    return reading;
}

}  // namespace autopot
