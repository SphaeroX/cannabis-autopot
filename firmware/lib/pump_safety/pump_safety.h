#pragma once

#include <cstdint>

namespace autopot {

// Hard safety cap for every pump run. Hardware-free: time is injected as a
// monotonic millisecond counter. The pump is OFF after construction, after
// stop(), after a request <= 0 and as soon as the granted runtime has elapsed,
// even if nobody calls stop().
class PumpSafety {
   public:
    explicit PumpSafety(uint32_t max_runtime_ms);

    // Starts (or restarts) a run at now_ms. Returns the granted runtime in ms:
    // the request clamped to [0, max_runtime_ms]. A result of 0 means OFF.
    uint32_t start(int64_t requested_ms, uint64_t now_ms);

    void stop();

    bool is_on(uint64_t now_ms) const;

    uint32_t max_runtime_ms() const { return max_runtime_ms_; }

   private:
    uint32_t max_runtime_ms_;
    bool running_ = false;
    uint64_t start_ms_ = 0;
    uint32_t granted_ms_ = 0;
};

}  // namespace autopot
