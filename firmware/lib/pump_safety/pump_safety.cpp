#include "pump_safety.h"

namespace autopot {

PumpSafety::PumpSafety(uint32_t max_runtime_ms) : max_runtime_ms_(max_runtime_ms) {}

uint32_t PumpSafety::start(int64_t requested_ms, uint64_t now_ms) {
    if (requested_ms <= 0 || max_runtime_ms_ == 0) {
        stop();
        return 0;
    }
    const uint64_t requested = static_cast<uint64_t>(requested_ms);
    granted_ms_ = requested > max_runtime_ms_ ? max_runtime_ms_ : static_cast<uint32_t>(requested);
    start_ms_ = now_ms;
    running_ = true;
    return granted_ms_;
}

void PumpSafety::stop() {
    running_ = false;
    granted_ms_ = 0;
}

bool PumpSafety::is_on(uint64_t now_ms) const {
    if (!running_ || now_ms < start_ms_) {
        return false;
    }
    return now_ms - start_ms_ < granted_ms_;
}

}  // namespace autopot
