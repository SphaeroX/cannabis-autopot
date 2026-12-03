#include <unity.h>

#include <cstring>
#include <string>

#include "connectivity.h"

using autopot::LongPressDetector;
using autopot::ProvisioningAction;
using autopot::ReconnectBackoff;
using autopot::TelegramCredentials;

void setUp() {}
void tearDown() {}

// --- provisioning decision ----------------------------------------------------

void test_connectivity_no_credentials_starts_provisioning() {
    TEST_ASSERT_EQUAL(ProvisioningAction::kStartProvisioning,
                      autopot::decide_provisioning(false, false));
}

void test_connectivity_stored_credentials_connect_directly() {
    TEST_ASSERT_EQUAL(ProvisioningAction::kConnectStored,
                      autopot::decide_provisioning(true, false));
    TEST_ASSERT_EQUAL(ProvisioningAction::kConnectStored, autopot::decide_provisioning(true, true));
}

void test_connectivity_bench_credentials_skip_provisioning() {
    TEST_ASSERT_EQUAL(ProvisioningAction::kConnectBench, autopot::decide_provisioning(false, true));
}

// --- reconnect backoff --------------------------------------------------------

void test_connectivity_backoff_grows_to_maximum() {
    ReconnectBackoff backoff(1000, 60000);
    TEST_ASSERT_EQUAL_UINT32(1000, backoff.next_delay_ms());
    TEST_ASSERT_EQUAL_UINT32(2000, backoff.next_delay_ms());
    TEST_ASSERT_EQUAL_UINT32(4000, backoff.next_delay_ms());
    uint32_t last = 0;
    for (int i = 0; i < 20; ++i) {
        last = backoff.next_delay_ms();
    }
    TEST_ASSERT_EQUAL_UINT32(60000, last);
}

void test_connectivity_backoff_resets_after_success() {
    ReconnectBackoff backoff(1000, 60000);
    backoff.next_delay_ms();
    backoff.next_delay_ms();
    backoff.reset();
    TEST_ASSERT_EQUAL_UINT32(1000, backoff.next_delay_ms());
}

// --- secret masking -----------------------------------------------------------

void test_connectivity_log_line_masks_password() {
    char line[96];
    autopot::format_wifi_log(line, sizeof(line), "HomeNet", "SuperSecret123");
    TEST_ASSERT_NOT_NULL(std::strstr(line, "HomeNet"));
    TEST_ASSERT_NULL(std::strstr(line, "SuperSecret123"));
    TEST_ASSERT_NULL(std::strstr(line, "Super"));
    TEST_ASSERT_NOT_NULL(std::strstr(line, "***"));
}

void test_connectivity_mask_secret_never_reveals_characters() {
    char out[32];
    autopot::mask_secret(out, sizeof(out), "123456:ABC-token");
    TEST_ASSERT_EQUAL_STRING("*** (16 chars)", out);
    autopot::mask_secret(out, sizeof(out), "");
    TEST_ASSERT_EQUAL_STRING("(empty)", out);
    autopot::mask_secret(out, sizeof(out), nullptr);
    TEST_ASSERT_EQUAL_STRING("(empty)", out);
}

// --- proof of possession ------------------------------------------------------

void test_connectivity_pop_from_bench_value_wins() {
    char pop[24];
    const uint8_t mac[6] = {0x24, 0x6f, 0x28, 0xaa, 0xbb, 0xcc};
    autopot::make_pop(pop, sizeof(pop), "mypot-1234", mac);
    TEST_ASSERT_EQUAL_STRING("mypot-1234", pop);
}

void test_connectivity_pop_derived_from_mac_when_no_bench_value() {
    char pop[24];
    const uint8_t mac[6] = {0x24, 0x6f, 0x28, 0xaa, 0xbb, 0xcc};
    autopot::make_pop(pop, sizeof(pop), nullptr, mac);
    TEST_ASSERT_EQUAL_STRING("pot-28aabbcc", pop);
    autopot::make_pop(pop, sizeof(pop), "", mac);
    TEST_ASSERT_EQUAL_STRING("pot-28aabbcc", pop);
}

void test_connectivity_service_name_from_mac() {
    char name[24];
    const uint8_t mac[6] = {0x24, 0x6f, 0x28, 0xaa, 0xbb, 0xcc};
    autopot::make_service_name(name, sizeof(name), mac);
    TEST_ASSERT_EQUAL_STRING("AUTOPOT_BBCC", name);
}

// --- reset gesture ------------------------------------------------------------

void test_connectivity_long_press_triggers_once_after_hold_time() {
    LongPressDetector detector(10000);
    TEST_ASSERT_FALSE(detector.update(true, 0));
    TEST_ASSERT_FALSE(detector.update(true, 9999));
    TEST_ASSERT_TRUE(detector.update(true, 10000));
    TEST_ASSERT_FALSE(detector.update(true, 20000));
    TEST_ASSERT_FALSE(detector.update(false, 20100));
    TEST_ASSERT_FALSE(detector.update(true, 20200));
    TEST_ASSERT_TRUE(detector.update(true, 30200));
}

void test_connectivity_short_press_is_no_reset() {
    LongPressDetector detector(10000);
    detector.update(true, 0);
    detector.update(false, 3000);
    TEST_ASSERT_FALSE(detector.update(true, 12000));
}

// --- telegram endpoint payload ------------------------------------------------

void test_connectivity_parse_telegram_payload() {
    const char payload[] = "123456789:ABCdef_ghi-JKL\n-1001234567";
    TelegramCredentials creds;
    TEST_ASSERT_TRUE(autopot::parse_telegram_payload(reinterpret_cast<const uint8_t*>(payload),
                                                     std::strlen(payload), &creds));
    TEST_ASSERT_EQUAL_STRING("123456789:ABCdef_ghi-JKL", creds.bot_token);
    TEST_ASSERT_EQUAL_STRING("-1001234567", creds.chat_id);
}

void test_connectivity_parse_telegram_payload_rejects_bad_input() {
    TelegramCredentials creds;
    const char* bad[] = {
        "", "token-only", "\n12345", "tok en:x\n123", "123:abc\nnot-a-number", "123:abc\n12 34"};
    for (const char* p : bad) {
        TEST_ASSERT_FALSE_MESSAGE(autopot::parse_telegram_payload(
                                      reinterpret_cast<const uint8_t*>(p), std::strlen(p), &creds),
                                  p);
    }
    const std::string too_long = std::string(200, 'a') + ":b\n1";
    TEST_ASSERT_FALSE(autopot::parse_telegram_payload(
        reinterpret_cast<const uint8_t*>(too_long.data()), too_long.size(), &creds));
}

void test_connectivity_parse_telegram_payload_tolerates_crlf() {
    const char payload[] = "123:abc\r\n42\r\n";
    TelegramCredentials creds;
    TEST_ASSERT_TRUE(autopot::parse_telegram_payload(reinterpret_cast<const uint8_t*>(payload),
                                                     std::strlen(payload), &creds));
    TEST_ASSERT_EQUAL_STRING("123:abc", creds.bot_token);
    TEST_ASSERT_EQUAL_STRING("42", creds.chat_id);
}

// --- local time ---------------------------------------------------------------

void test_connectivity_minutes_of_day_needs_valid_clock() {
    TEST_ASSERT_EQUAL_INT32(-1, autopot::minutes_of_day_if_valid(false, 13, 37));
    TEST_ASSERT_EQUAL_INT32(13 * 60 + 37, autopot::minutes_of_day_if_valid(true, 13, 37));
}

void test_connectivity_clock_valid_only_after_build_year() {
    TEST_ASSERT_FALSE(autopot::clock_is_valid(1970));
    TEST_ASSERT_FALSE(autopot::clock_is_valid(2025));
    TEST_ASSERT_TRUE(autopot::clock_is_valid(2026));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_connectivity_no_credentials_starts_provisioning);
    RUN_TEST(test_connectivity_stored_credentials_connect_directly);
    RUN_TEST(test_connectivity_bench_credentials_skip_provisioning);
    RUN_TEST(test_connectivity_backoff_grows_to_maximum);
    RUN_TEST(test_connectivity_backoff_resets_after_success);
    RUN_TEST(test_connectivity_log_line_masks_password);
    RUN_TEST(test_connectivity_mask_secret_never_reveals_characters);
    RUN_TEST(test_connectivity_pop_from_bench_value_wins);
    RUN_TEST(test_connectivity_pop_derived_from_mac_when_no_bench_value);
    RUN_TEST(test_connectivity_service_name_from_mac);
    RUN_TEST(test_connectivity_long_press_triggers_once_after_hold_time);
    RUN_TEST(test_connectivity_short_press_is_no_reset);
    RUN_TEST(test_connectivity_parse_telegram_payload);
    RUN_TEST(test_connectivity_parse_telegram_payload_rejects_bad_input);
    RUN_TEST(test_connectivity_parse_telegram_payload_tolerates_crlf);
    RUN_TEST(test_connectivity_minutes_of_day_needs_valid_clock);
    RUN_TEST(test_connectivity_clock_valid_only_after_build_year);
    return UNITY_END();
}
