#include <unity.h>

#include <cstring>
#include <vector>

#include "ota.h"

using autopot::OtaCheck;
using autopot::OtaVerdict;
using autopot::SelfTestInputs;
using autopot::SelfTestVerdict;
using autopot::Version;

namespace {

constexpr size_t kSlot = 0x300000;

// Builds the first bytes of an ESP32 app image: image header (magic 0xE9), one segment
// header, then esp_app_desc_t (magic 0xABCD5432, version, project name).
std::vector<uint8_t> image_head(const char* version, const char* project = "cannabis_autopot") {
    std::vector<uint8_t> b(256, 0);
    b[0] = 0xE9;
    const uint32_t magic = 0xABCD5432;
    std::memcpy(&b[32], &magic, sizeof(magic));  // little endian on the PC and the ESP32
    std::strncpy(reinterpret_cast<char*>(&b[48]), version, 31);
    std::strncpy(reinterpret_cast<char*>(&b[80]), project, 31);
    return b;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_ota_parses_semantic_versions() {
    Version v{};
    TEST_ASSERT_TRUE(autopot::parse_version("0.22.0", &v));
    TEST_ASSERT_EQUAL(0, v.major);
    TEST_ASSERT_EQUAL(22, v.minor);
    TEST_ASSERT_EQUAL(0, v.patch);
    TEST_ASSERT_TRUE(autopot::parse_version("1.2.30-dirty", &v));
    TEST_ASSERT_EQUAL(30, v.patch);
    TEST_ASSERT_TRUE(autopot::parse_version("v2.0.1+abc", &v));
    TEST_ASSERT_EQUAL(2, v.major);
    TEST_ASSERT_FALSE(autopot::parse_version("cc7bd84-dirty", &v));
    TEST_ASSERT_FALSE(autopot::parse_version("1.2", &v));
    TEST_ASSERT_FALSE(autopot::parse_version("", &v));
    TEST_ASSERT_FALSE(autopot::parse_version(nullptr, &v));
}

void test_ota_compares_versions() {
    const Version a{0, 22, 0};
    TEST_ASSERT_TRUE(autopot::compare_versions({0, 22, 1}, a) > 0);
    TEST_ASSERT_TRUE(autopot::compare_versions({0, 23, 0}, a) > 0);
    TEST_ASSERT_TRUE(autopot::compare_versions({1, 0, 0}, a) > 0);
    TEST_ASSERT_TRUE(autopot::compare_versions({0, 21, 9}, a) < 0);
    TEST_ASSERT_EQUAL(0, autopot::compare_versions({0, 22, 0}, a));
}

void test_ota_reads_the_version_from_the_image_header() {
    const std::vector<uint8_t> head = image_head("0.22.1");
    char version[32];
    TEST_ASSERT_TRUE(
        autopot::read_image_version(head.data(), head.size(), version, sizeof(version)));
    TEST_ASSERT_EQUAL_STRING("0.22.1", version);
}

void test_ota_rejects_foreign_or_broken_headers() {
    char version[32];
    std::vector<uint8_t> head = image_head("0.22.1");
    head[0] = 0x00;  // not an app image
    TEST_ASSERT_FALSE(
        autopot::read_image_version(head.data(), head.size(), version, sizeof(version)));
    head = image_head("0.22.1");
    head[32] = 0x00;  // no app descriptor
    TEST_ASSERT_FALSE(
        autopot::read_image_version(head.data(), head.size(), version, sizeof(version)));
    head = image_head("0.22.1", "other_project");
    TEST_ASSERT_FALSE(
        autopot::read_image_version(head.data(), head.size(), version, sizeof(version)));
    head = image_head("0.22.1");
    TEST_ASSERT_FALSE(autopot::read_image_version(head.data(), 100, version, sizeof(version)));
}

void test_ota_accepts_a_newer_version() {
    const OtaCheck c = autopot::check_ota("0.22.0", "0.22.1", 1200000, kSlot, false);
    TEST_ASSERT_EQUAL(OtaVerdict::kAccept, c);
}

void test_ota_older_or_same_version_needs_confirmation() {
    TEST_ASSERT_EQUAL(OtaVerdict::kNeedsConfirm,
                      autopot::check_ota("0.22.0", "0.21.0", 1200000, kSlot, false));
    TEST_ASSERT_EQUAL(OtaVerdict::kNeedsConfirm,
                      autopot::check_ota("0.22.0", "0.22.0", 1200000, kSlot, false));
    TEST_ASSERT_EQUAL(OtaVerdict::kAccept,
                      autopot::check_ota("0.22.0", "0.21.0", 1200000, kSlot, true));
}

void test_ota_unknown_versions_need_confirmation() {
    TEST_ASSERT_EQUAL(OtaVerdict::kNeedsConfirm,
                      autopot::check_ota("cc7bd84-dirty", "0.22.1", 1200000, kSlot, false));
    TEST_ASSERT_EQUAL(OtaVerdict::kNeedsConfirm,
                      autopot::check_ota("0.22.0", "abc", 1200000, kSlot, false));
    TEST_ASSERT_EQUAL(OtaVerdict::kAccept,
                      autopot::check_ota("0.22.0", "abc", 1200000, kSlot, true));
}

void test_ota_rejects_empty_and_too_large_images() {
    TEST_ASSERT_EQUAL(OtaVerdict::kEmpty, autopot::check_ota("0.22.0", "0.22.1", 0, kSlot, true));
    TEST_ASSERT_EQUAL(OtaVerdict::kTooLarge,
                      autopot::check_ota("0.22.0", "0.22.1", kSlot + 1, kSlot, true));
    TEST_ASSERT_EQUAL(OtaVerdict::kAccept,
                      autopot::check_ota("0.22.0", "0.22.1", kSlot, kSlot, false));
}

void test_ota_size_check_needs_no_header() {
    TEST_ASSERT_EQUAL(OtaVerdict::kEmpty, autopot::check_ota_size(0, kSlot));
    TEST_ASSERT_EQUAL(OtaVerdict::kTooLarge, autopot::check_ota_size(kSlot + 1, kSlot));
    TEST_ASSERT_EQUAL(OtaVerdict::kAccept, autopot::check_ota_size(1024, kSlot));
}

void test_ota_self_test_passes_when_everything_runs() {
    const SelfTestInputs ok{true, true, true, false};
    TEST_ASSERT_EQUAL(SelfTestVerdict::kValid, autopot::self_test(ok, 5000, 120000));
}

void test_ota_self_test_waits_then_rolls_back() {
    const SelfTestInputs no_wifi{false, true, true, false};
    TEST_ASSERT_EQUAL(SelfTestVerdict::kPending, autopot::self_test(no_wifi, 5000, 120000));
    TEST_ASSERT_EQUAL(SelfTestVerdict::kRollback, autopot::self_test(no_wifi, 120000, 120000));
    const SelfTestInputs no_loop{true, true, false, false};
    TEST_ASSERT_EQUAL(SelfTestVerdict::kRollback, autopot::self_test(no_loop, 130000, 120000));
    const SelfTestInputs no_http{true, false, true, false};
    TEST_ASSERT_EQUAL(SelfTestVerdict::kPending, autopot::self_test(no_http, 1000, 120000));
}

void test_ota_self_test_forced_failure_rolls_back_at_once() {
    const SelfTestInputs forced{true, true, true, true};
    TEST_ASSERT_EQUAL(SelfTestVerdict::kRollback, autopot::self_test(forced, 0, 120000));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_ota_parses_semantic_versions);
    RUN_TEST(test_ota_compares_versions);
    RUN_TEST(test_ota_reads_the_version_from_the_image_header);
    RUN_TEST(test_ota_rejects_foreign_or_broken_headers);
    RUN_TEST(test_ota_accepts_a_newer_version);
    RUN_TEST(test_ota_older_or_same_version_needs_confirmation);
    RUN_TEST(test_ota_unknown_versions_need_confirmation);
    RUN_TEST(test_ota_rejects_empty_and_too_large_images);
    RUN_TEST(test_ota_size_check_needs_no_header);
    RUN_TEST(test_ota_self_test_passes_when_everything_runs);
    RUN_TEST(test_ota_self_test_waits_then_rolls_back);
    RUN_TEST(test_ota_self_test_forced_failure_rolls_back_at_once);
    return UNITY_END();
}
