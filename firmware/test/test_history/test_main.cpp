#include <unity.h>

#include <cstring>
#include <vector>

#include "history.h"

using autopot::FlashBackend;
using autopot::HistoryLog;
using autopot::HistoryRecord;
using autopot::HistorySampler;

namespace {

// NOR-flash fake: erase sets 0xFF, writes can only clear bits; can cut a write short.
class FakeFlash : public FlashBackend {
   public:
    FakeFlash(uint32_t sector_size, uint32_t sectors)
        : sector_size_(sector_size), sectors_(sectors), data_(sector_size * sectors, 0xFF) {}

    bool read(uint32_t offset, void* out, size_t len) override {
        ++reads;
        if (offset + len > data_.size()) return false;
        std::memcpy(out, data_.data() + offset, len);
        return true;
    }
    bool write(uint32_t offset, const void* in, size_t len) override {
        if (offset + len > data_.size()) return false;
        size_t n = len;
        if (cut_next_write_after > 0) {
            n = cut_next_write_after;  // simulated power loss mid-write
            cut_next_write_after = 0;
        }
        const auto* bytes = static_cast<const uint8_t*>(in);
        for (size_t i = 0; i < n; ++i) data_[offset + i] &= bytes[i];
        return true;
    }
    bool erase_sector(uint32_t sector) override {
        if (sector >= sectors_) return false;
        std::memset(data_.data() + sector * sector_size_, 0xFF, sector_size_);
        ++erases;
        return true;
    }
    uint32_t sector_size() const override { return sector_size_; }
    uint32_t sector_count() const override { return sectors_; }

    size_t cut_next_write_after = 0;
    int reads = 0;
    int erases = 0;

   private:
    uint32_t sector_size_;
    uint32_t sectors_;
    std::vector<uint8_t> data_;
};

// 4 sectors x 4 records = 16 slots.
constexpr uint32_t kSector = 4 * sizeof(HistoryRecord);

HistoryRecord sample(uint32_t ts, int16_t mv = 2000) {
    HistoryRecord r{};
    r.ts = ts;
    r.moisture_mv = mv;
    r.light_mv = 100;
    return r;
}

std::vector<HistoryRecord> read_all(HistoryLog& log, uint32_t since = 0) {
    std::vector<HistoryRecord> out(64);
    bool more = false;
    const size_t n = log.read_since(since, out.data(), out.size(), &more);
    out.resize(n);
    return out;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_history_record_is_16_bytes() {
    TEST_ASSERT_EQUAL(16, sizeof(HistoryRecord));
}

void test_history_empty_flash_has_no_records() {
    FakeFlash flash(kSector, 4);
    HistoryLog log(flash);
    log.mount();
    TEST_ASSERT_EQUAL_UINT32(0, log.newest_seq());
    TEST_ASSERT_EQUAL(0, read_all(log).size());
}

void test_history_append_assigns_increasing_seq_and_reads_back() {
    FakeFlash flash(kSector, 4);
    HistoryLog log(flash);
    log.mount();
    for (uint32_t i = 0; i < 3; ++i) {
        TEST_ASSERT_TRUE(log.append(sample(1000 + i, 2000 + i)));
    }
    const auto all = read_all(log);
    TEST_ASSERT_EQUAL(3, all.size());
    TEST_ASSERT_EQUAL_UINT32(1, all[0].seq);
    TEST_ASSERT_EQUAL_UINT32(3, all[2].seq);
    TEST_ASSERT_EQUAL_INT16(2002, all[2].moisture_mv);
    TEST_ASSERT_EQUAL_UINT32(3, log.newest_seq());
}

void test_history_read_since_returns_only_newer() {
    FakeFlash flash(kSector, 4);
    HistoryLog log(flash);
    log.mount();
    for (uint32_t i = 0; i < 5; ++i) log.append(sample(i));
    const auto newer = read_all(log, 3);
    TEST_ASSERT_EQUAL(2, newer.size());
    TEST_ASSERT_EQUAL_UINT32(4, newer[0].seq);
}

void test_history_read_since_pages_with_more_flag() {
    FakeFlash flash(kSector, 4);
    HistoryLog log(flash);
    log.mount();
    for (uint32_t i = 0; i < 6; ++i) log.append(sample(i));
    HistoryRecord page[4];
    bool more = false;
    TEST_ASSERT_EQUAL(4, log.read_since(0, page, 4, &more));
    TEST_ASSERT_TRUE(more);
    TEST_ASSERT_EQUAL_UINT32(4, page[3].seq);
    TEST_ASSERT_EQUAL(2, log.read_since(4, page, 4, &more));
    TEST_ASSERT_FALSE(more);
}

void test_history_wraps_and_drops_the_oldest_sector() {
    FakeFlash flash(kSector, 4);  // 16 slots
    HistoryLog log(flash);
    log.mount();
    for (uint32_t i = 0; i < 20; ++i) log.append(sample(i));
    const auto all = read_all(log);
    TEST_ASSERT_EQUAL_UINT32(20, log.newest_seq());
    TEST_ASSERT_EQUAL_UINT32(20, all.back().seq);
    TEST_ASSERT_TRUE(all.size() >= 12 && all.size() <= 16);
    for (size_t i = 1; i < all.size(); ++i) {
        TEST_ASSERT_EQUAL_UINT32(all[i - 1].seq + 1, all[i].seq);  // contiguous, no duplicates
    }
    TEST_ASSERT_EQUAL_UINT32(all.front().seq, log.oldest_seq());
}

void test_history_remount_continues_the_sequence() {
    FakeFlash flash(kSector, 4);
    {
        HistoryLog log(flash);
        log.mount();
        for (uint32_t i = 0; i < 7; ++i) log.append(sample(i));
    }
    HistoryLog again(flash);
    again.mount();
    TEST_ASSERT_EQUAL_UINT32(7, again.newest_seq());
    again.append(sample(99));
    const auto all = read_all(again);
    TEST_ASSERT_EQUAL(8, all.size());
    TEST_ASSERT_EQUAL_UINT32(8, all.back().seq);
}

void test_history_remount_after_wrap_continues() {
    FakeFlash flash(kSector, 4);
    {
        HistoryLog log(flash);
        log.mount();
        for (uint32_t i = 0; i < 23; ++i) log.append(sample(i));
    }
    HistoryLog again(flash);
    again.mount();
    TEST_ASSERT_EQUAL_UINT32(23, again.newest_seq());
    again.append(sample(1));
    TEST_ASSERT_EQUAL_UINT32(24, read_all(again).back().seq);
}

void test_history_torn_write_is_ignored_and_not_overwritten() {
    FakeFlash flash(kSector, 4);
    {
        HistoryLog log(flash);
        log.mount();
        for (uint32_t i = 0; i < 2; ++i) log.append(sample(i));
        flash.cut_next_write_after = 7;  // power lost in the middle of record 3
        log.append(sample(3));
    }
    HistoryLog again(flash);
    again.mount();
    TEST_ASSERT_EQUAL_UINT32(2, again.newest_seq());
    TEST_ASSERT_TRUE(again.append(sample(4, 1234)));
    const auto all = read_all(again);
    TEST_ASSERT_EQUAL(3, all.size());
    TEST_ASSERT_EQUAL_UINT32(3, all.back().seq);
    TEST_ASSERT_EQUAL_INT16(1234, all.back().moisture_mv);  // landed in a clean slot
}

void test_history_crc_detects_corruption() {
    HistoryRecord r = sample(5);
    r.seq = 9;
    autopot::seal(r);
    TEST_ASSERT_TRUE(autopot::is_valid(r));
    r.moisture_mv ^= 1;
    TEST_ASSERT_FALSE(autopot::is_valid(r));
    HistoryRecord erased;
    std::memset(&erased, 0xFF, sizeof(erased));
    TEST_ASSERT_FALSE(autopot::is_valid(erased));
}

void test_history_flags_round_trip() {
    HistoryRecord r{};
    autopot::set_flags(r, true, true, false, true, false);
    TEST_ASSERT_TRUE(autopot::flag_dark(r));
    TEST_ASSERT_TRUE(autopot::flag_pump(r));
    TEST_ASSERT_FALSE(autopot::flag_tank_empty(r));
    TEST_ASSERT_TRUE(autopot::flag_moisture_fault(r));
    TEST_ASSERT_FALSE(autopot::flag_light_fault(r));
}

void test_history_sampler_is_due_every_interval_and_sums_pumped_water() {
    HistorySampler sampler(10 * 60 * 1000);
    TEST_ASSERT_TRUE(sampler.due(0));
    sampler.taken(0);
    TEST_ASSERT_FALSE(sampler.due(9 * 60 * 1000));
    sampler.add_pumped(50);
    sampler.add_pumped(30);
    TEST_ASSERT_TRUE(sampler.due(10 * 60 * 1000));
    TEST_ASSERT_EQUAL_UINT16(80, sampler.take_pumped());
    TEST_ASSERT_EQUAL_UINT16(0, sampler.take_pumped());
}

void test_history_mount_reads_in_blocks_not_per_record() {
    FakeFlash flash(4096, 32);  // 32 real-size sectors = 8192 slots
    HistoryLog log(flash);
    log.mount();
    for (uint32_t i = 0; i < 300; ++i) log.append(sample(i));
    HistoryLog again(flash);
    flash.reads = 0;
    again.mount();
    TEST_ASSERT_EQUAL_UINT32(300, again.newest_seq());
    TEST_ASSERT_TRUE_MESSAGE(flash.reads <= 8192 / 32, "mount must read whole blocks");
}

void test_history_time_base_follows_the_wall_clock() {
    // Real mode, or no stored record: wall clock minus control time, unchanged.
    TEST_ASSERT_EQUAL_INT64(1000000, autopot::history_time_base(1000000, 60000, 2000000, false));
    TEST_ASSERT_EQUAL_INT64(1000000, autopot::history_time_base(1000000, 60000, 0, true));
    // Unknown wall clock stays unknown.
    TEST_ASSERT_EQUAL_INT64(-1, autopot::history_time_base(-1, 60000, 2000000, true));
}

void test_history_time_base_continues_a_sim_timeline_after_a_restart() {
    // The time-lapse ran ahead: the newest stored record is at 2 000 000 s, the wall clock
    // says 1 000 000 s. The next record (control time 60 s) must come after it.
    const int64_t base = autopot::history_time_base(1000000, 60000, 2000000, true);
    TEST_ASSERT_TRUE(base + 60 > 2000000);
    TEST_ASSERT_TRUE(base + 60 <= 2000000 + 600);
    // A timeline behind the wall clock is not moved.
    TEST_ASSERT_EQUAL_INT64(3000000, autopot::history_time_base(3000000, 60000, 2000000, true));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_history_record_is_16_bytes);
    RUN_TEST(test_history_empty_flash_has_no_records);
    RUN_TEST(test_history_append_assigns_increasing_seq_and_reads_back);
    RUN_TEST(test_history_read_since_returns_only_newer);
    RUN_TEST(test_history_read_since_pages_with_more_flag);
    RUN_TEST(test_history_wraps_and_drops_the_oldest_sector);
    RUN_TEST(test_history_remount_continues_the_sequence);
    RUN_TEST(test_history_remount_after_wrap_continues);
    RUN_TEST(test_history_torn_write_is_ignored_and_not_overwritten);
    RUN_TEST(test_history_crc_detects_corruption);
    RUN_TEST(test_history_flags_round_trip);
    RUN_TEST(test_history_sampler_is_due_every_interval_and_sums_pumped_water);
    RUN_TEST(test_history_mount_reads_in_blocks_not_per_record);
    RUN_TEST(test_history_time_base_follows_the_wall_clock);
    RUN_TEST(test_history_time_base_continues_a_sim_timeline_after_a_restart);
    return UNITY_END();
}
