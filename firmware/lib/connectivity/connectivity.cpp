#include "connectivity.h"

#include <cstdio>
#include <cstring>

namespace autopot {

ProvisioningAction decide_provisioning(bool has_stored_credentials, bool has_bench_credentials) {
    if (has_stored_credentials) {
        return ProvisioningAction::kConnectStored;
    }
    if (has_bench_credentials) {
        return ProvisioningAction::kConnectBench;
    }
    return ProvisioningAction::kStartProvisioning;
}

uint32_t ReconnectBackoff::next_delay_ms() {
    const uint32_t delay = next_ms_;
    next_ms_ = next_ms_ > max_ms_ / 2 ? max_ms_ : next_ms_ * 2;
    return delay > max_ms_ ? max_ms_ : delay;
}

void mask_secret(char* out, size_t out_size, const char* secret) {
    const size_t len = secret == nullptr ? 0 : std::strlen(secret);
    if (len == 0) {
        std::snprintf(out, out_size, "(empty)");
        return;
    }
    std::snprintf(out, out_size, "*** (%u chars)", static_cast<unsigned>(len));
}

void format_wifi_log(char* out, size_t out_size, const char* ssid, const char* password) {
    char masked[24];
    mask_secret(masked, sizeof(masked), password);
    std::snprintf(out, out_size, "wifi ssid='%s' password=%s", ssid == nullptr ? "" : ssid, masked);
}

void make_pop(char* out, size_t out_size, const char* bench_pop, const uint8_t mac[6]) {
    if (bench_pop != nullptr && bench_pop[0] != '\0') {
        std::snprintf(out, out_size, "%s", bench_pop);
        return;
    }
    std::snprintf(out, out_size, "pot-%02x%02x%02x%02x", mac[2], mac[3], mac[4], mac[5]);
}

void make_service_name(char* out, size_t out_size, const uint8_t mac[6]) {
    std::snprintf(out, out_size, "AUTOPOT_%02X%02X", mac[4], mac[5]);
}

bool LongPressDetector::update(bool pressed, uint64_t now_ms) {
    if (!pressed) {
        holding_ = false;
        fired_ = false;
        return false;
    }
    if (!holding_) {
        holding_ = true;
        since_ms_ = now_ms;
    }
    if (!fired_ && now_ms - since_ms_ >= hold_ms_) {
        fired_ = true;
        return true;
    }
    return false;
}

namespace {

bool token_char(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' ||
           c == '-' || c == ':';
}

// Copies [begin, end) without trailing CR into out; false if empty or too long.
bool copy_field(const uint8_t* begin, const uint8_t* end, char* out, size_t max_len) {
    while (end > begin && (end[-1] == '\r' || end[-1] == '\n')) {
        --end;
    }
    const size_t len = static_cast<size_t>(end - begin);
    if (len == 0 || len > max_len) {
        return false;
    }
    std::memcpy(out, begin, len);
    out[len] = '\0';
    return true;
}

}  // namespace

bool parse_telegram_payload(const uint8_t* data, size_t len, TelegramCredentials* out) {
    if (data == nullptr || out == nullptr || len == 0) {
        return false;
    }
    const uint8_t* end = data + len;
    const uint8_t* newline = data;
    while (newline < end && *newline != '\n') {
        ++newline;
    }
    if (newline == end) {
        return false;
    }
    TelegramCredentials parsed;
    if (!copy_field(data, newline, parsed.bot_token, kMaxBotTokenLen) ||
        !copy_field(newline + 1, end, parsed.chat_id, kMaxChatIdLen)) {
        return false;
    }
    bool has_colon = false;
    for (const char* p = parsed.bot_token; *p != '\0'; ++p) {
        if (!token_char(*p)) {
            return false;
        }
        has_colon = has_colon || *p == ':';
    }
    if (!has_colon) {
        return false;
    }
    const char* id = parsed.chat_id[0] == '-' ? parsed.chat_id + 1 : parsed.chat_id;
    if (*id == '\0') {
        return false;
    }
    for (const char* p = id; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }
    }
    *out = parsed;
    return true;
}

bool clock_is_valid(int year) {
    return year >= kMinValidYear;
}

int32_t minutes_of_day_if_valid(bool valid, int hour, int minute) {
    return valid ? hour * 60 + minute : -1;
}

}  // namespace autopot
