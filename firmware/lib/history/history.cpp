#include "history.h"

#include <cstring>

namespace autopot {

namespace {

constexpr uint32_t kRecordSize = sizeof(HistoryRecord);
constexpr uint32_t kMaxHoleSearch = 8;  // torn records shift the slot map by one each

uint8_t crc8(const uint8_t* data, size_t len) {
    uint8_t crc = 0;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x80) != 0 ? static_cast<uint8_t>((crc << 1) ^ 0x07)
                                    : static_cast<uint8_t>(crc << 1);
        }
    }
    return crc;
}

uint8_t record_crc(const HistoryRecord& r) {
    uint8_t bytes[kRecordSize];
    std::memcpy(bytes, &r, kRecordSize);
    return crc8(bytes, kRecordSize - 1);
}

}  // namespace

void set_flags(HistoryRecord& r, bool dark, bool pump, bool tank_empty, bool moisture_fault,
               bool light_fault) {
    r.flags = static_cast<uint8_t>((dark ? 0x01 : 0) | (pump ? 0x02 : 0) | (tank_empty ? 0x04 : 0) |
                                   (moisture_fault ? 0x08 : 0) | (light_fault ? 0x10 : 0));
}

void seal(HistoryRecord& r) {
    r.crc = record_crc(r);
}

bool is_valid(const HistoryRecord& r) {
    return r.seq != 0 && r.seq != 0xFFFFFFFFu && r.crc == record_crc(r);
}

HistoryLog::HistoryLog(FlashBackend& flash) : flash_(flash) {
    per_sector_ = flash_.sector_size() / kRecordSize;
    slots_ = per_sector_ * flash_.sector_count();
}

bool HistoryLog::read_slot(uint32_t slot, HistoryRecord* r) {
    return flash_.read(slot * kRecordSize, r, kRecordSize);
}

bool HistoryLog::slot_erased(uint32_t slot) {
    uint8_t bytes[kRecordSize];
    if (!flash_.read(slot * kRecordSize, bytes, kRecordSize)) {
        return false;
    }
    for (const uint8_t b : bytes) {
        if (b != 0xFF) {
            return false;
        }
    }
    return true;
}

void HistoryLog::mount() {
    newest_seq_ = 0;
    oldest_seq_ = 0;
    newest_slot_ = 0;
    for (uint32_t base = 0; base < slots_; base += kChunkRecords) {
        const uint32_t n = slots_ - base < kChunkRecords ? slots_ - base : kChunkRecords;
        if (!flash_.read(base * kRecordSize, chunk_, n * kRecordSize)) {
            continue;
        }
        for (uint32_t i = 0; i < n; ++i) {
            const HistoryRecord& r = chunk_[i];
            if (!is_valid(r)) {
                continue;
            }
            if (r.seq > newest_seq_) {
                newest_seq_ = r.seq;
                newest_slot_ = base + i;
            }
            if (oldest_seq_ == 0 || r.seq < oldest_seq_) {
                oldest_seq_ = r.seq;
            }
        }
    }
    write_slot_ = newest_seq_ == 0 ? 0 : (newest_slot_ + 1) % slots_;
    // Skip torn slots inside the current sector; a new sector gets erased on entry.
    while (write_slot_ % per_sector_ != 0 && !slot_erased(write_slot_)) {
        write_slot_ = (write_slot_ + 1) % slots_;
    }
}

void HistoryLog::recompute_oldest_after_erase(uint32_t erased_sector) {
    HistoryRecord r;
    const uint32_t start = ((erased_sector + 1) % flash_.sector_count()) * per_sector_;
    for (uint32_t i = 0; i < slots_; ++i) {
        const uint32_t slot = (start + i) % slots_;
        if (read_slot(slot, &r) && is_valid(r)) {
            oldest_seq_ = r.seq;
            return;
        }
    }
    oldest_seq_ = 0;
}

bool HistoryLog::append(HistoryRecord record) {
    if (slots_ == 0) {
        return false;
    }
    if (write_slot_ % per_sector_ == 0) {
        const uint32_t sector = write_slot_ / per_sector_;
        if (!flash_.erase_sector(sector)) {
            return false;
        }
        if (newest_seq_ != 0) {
            recompute_oldest_after_erase(sector);
        }
    }
    record.seq = newest_seq_ + 1;
    seal(record);
    if (!flash_.write(write_slot_ * kRecordSize, &record, kRecordSize)) {
        return false;
    }
    newest_seq_ = record.seq;
    newest_slot_ = write_slot_;
    if (oldest_seq_ == 0) {
        oldest_seq_ = record.seq;
    }
    write_slot_ = (write_slot_ + 1) % slots_;
    return true;
}

bool HistoryLog::find_seq(uint32_t seq, HistoryRecord* r) {
    const uint32_t back = newest_seq_ - seq;
    const uint32_t guess = (newest_slot_ + slots_ - (back % slots_)) % slots_;
    for (uint32_t k = 0; k <= kMaxHoleSearch; ++k) {
        const uint32_t slot = (guess + slots_ - k) % slots_;
        if (read_slot(slot, r) && is_valid(*r) && r->seq == seq) {
            return true;
        }
    }
    return false;
}

size_t HistoryLog::read_since(uint32_t since, HistoryRecord* out, size_t max, bool* more) {
    *more = false;
    if (newest_seq_ == 0 || since >= newest_seq_ || max == 0) {
        return 0;
    }
    uint32_t seq = since + 1 < oldest_seq_ ? oldest_seq_ : since + 1;
    size_t n = 0;
    for (; seq <= newest_seq_; ++seq) {
        if (n == max) {
            *more = true;
            break;
        }
        HistoryRecord r;
        if (find_seq(seq, &r)) {
            out[n++] = r;
        }
    }
    return n;
}

int64_t history_time_base(int64_t wall_base, uint64_t control_ms, uint32_t newest_ts,
                          bool continue_timeline) {
    if (wall_base < 0 || !continue_timeline || newest_ts == 0) {
        return wall_base;
    }
    const int64_t control_s = static_cast<int64_t>(control_ms / 1000);
    const int64_t after_newest = static_cast<int64_t>(newest_ts) + 1 - control_s;
    return wall_base > after_newest ? wall_base : after_newest;
}

}  // namespace autopot
