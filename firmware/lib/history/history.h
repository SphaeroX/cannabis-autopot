#pragma once

#include <cstddef>
#include <cstdint>

namespace autopot {

// One history sample, 16 bytes, stored as-is in flash (Task 20).
struct HistoryRecord {
    uint32_t seq;         // 1, 2, 3, ... (0 / 0xFFFFFFFF = invalid)
    uint32_t ts;          // seconds: wall clock at boot (if synced) + control time
    int16_t moisture_mv;  // last median, -1 = none
    int16_t light_mv;     // last light sample
    uint16_t pumped_ml;   // water pumped since the previous record
    uint8_t flags;        // see set_flags()
    uint8_t crc;          // CRC-8 over the first 15 bytes
};
static_assert(sizeof(HistoryRecord) == 16, "history record must stay 16 bytes");

void set_flags(HistoryRecord& r, bool dark, bool pump, bool tank_empty, bool moisture_fault,
               bool light_fault);
inline bool flag_dark(const HistoryRecord& r) {
    return (r.flags & 0x01) != 0;
}
inline bool flag_pump(const HistoryRecord& r) {
    return (r.flags & 0x02) != 0;
}
inline bool flag_tank_empty(const HistoryRecord& r) {
    return (r.flags & 0x04) != 0;
}
inline bool flag_moisture_fault(const HistoryRecord& r) {
    return (r.flags & 0x08) != 0;
}
inline bool flag_light_fault(const HistoryRecord& r) {
    return (r.flags & 0x10) != 0;
}

void seal(HistoryRecord& r);  // computes the CRC
bool is_valid(const HistoryRecord& r);

// NOR-flash style storage: erase sets bytes to 0xFF, writes only clear bits.
class FlashBackend {
   public:
    virtual ~FlashBackend() = default;
    virtual bool read(uint32_t offset, void* out, size_t len) = 0;
    virtual bool write(uint32_t offset, const void* in, size_t len) = 0;
    virtual bool erase_sector(uint32_t sector) = 0;
    virtual uint32_t sector_size() const = 0;
    virtual uint32_t sector_count() const = 0;
};

// Ring buffer of HistoryRecords over the whole backend. Entering a sector erases it (drops
// the oldest records). A record torn by a power loss fails its CRC, is skipped on mount and
// its slot is never written again. seq of record k sits at a computable slot, so reads do
// not scan the flash.
class HistoryLog {
   public:
    explicit HistoryLog(FlashBackend& flash);

    void mount();
    bool append(HistoryRecord record);  // assigns seq; false on a flash error

    // Records with seq > since, oldest first, at most max; *more = newer ones remain.
    size_t read_since(uint32_t since, HistoryRecord* out, size_t max, bool* more);

    uint32_t newest_seq() const { return newest_seq_; }
    uint32_t oldest_seq() const { return oldest_seq_; }

   private:
    bool read_slot(uint32_t slot, HistoryRecord* r);
    bool slot_erased(uint32_t slot);
    bool find_seq(uint32_t seq, HistoryRecord* r);
    void recompute_oldest_after_erase(uint32_t erased_sector);

    static constexpr uint32_t kChunkRecords = 64;  // 1 KB per flash read during mount

    FlashBackend& flash_;
    HistoryRecord chunk_[kChunkRecords] = {};
    uint32_t per_sector_ = 0;
    uint32_t slots_ = 0;
    uint32_t write_slot_ = 0;
    uint32_t newest_slot_ = 0;
    uint32_t newest_seq_ = 0;
    uint32_t oldest_seq_ = 0;
};

// Wall-clock base for record timestamps (ts = base + control time in s). wall_base is the
// wall clock minus control time (-1 = not synced yet). With continue_timeline (sim mode) a
// timeline that ran ahead of the wall clock (time-lapse) continues after the newest stored
// record (newest_ts, 0 = none) instead of jumping back after a restart.
int64_t history_time_base(int64_t wall_base, uint64_t control_ms, uint32_t newest_ts,
                          bool continue_timeline);

// When to take a sample (every interval of control time) and the water pumped meanwhile.
class HistorySampler {
   public:
    explicit HistorySampler(uint64_t interval_ms) : interval_ms_(interval_ms) {}
    bool due(uint64_t now_ms) const { return !started_ || now_ms - last_ms_ >= interval_ms_; }
    void taken(uint64_t now_ms) {
        started_ = true;
        last_ms_ = now_ms;
    }
    void add_pumped(int32_t ml) {
        const uint32_t sum = static_cast<uint32_t>(pumped_ml_) + (ml > 0 ? ml : 0);
        pumped_ml_ = static_cast<uint16_t>(sum > 0xFFFF ? 0xFFFF : sum);
    }
    uint16_t take_pumped() {
        const uint16_t v = pumped_ml_;
        pumped_ml_ = 0;
        return v;
    }

   private:
    uint64_t interval_ms_;
    bool started_ = false;
    uint64_t last_ms_ = 0;
    uint16_t pumped_ml_ = 0;
};

}  // namespace autopot
