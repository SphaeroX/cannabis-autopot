#pragma once

#include <cstddef>
#include <cstdint>

namespace autopot {

// Hardware-free parts of Wi-Fi/BLE provisioning (Task 14). The ESP-IDF side lives in
// firmware/src/network.*.

enum class ProvisioningAction { kConnectStored, kConnectBench, kStartProvisioning };

// Stored credentials (from an earlier provisioning) win over bench defaults from .env.
ProvisioningAction decide_provisioning(bool has_stored_credentials, bool has_bench_credentials);

// Exponential reconnect delay: initial, doubling, capped at max; reset() after success.
class ReconnectBackoff {
   public:
    ReconnectBackoff(uint32_t initial_ms, uint32_t max_ms)
        : initial_ms_(initial_ms), max_ms_(max_ms), next_ms_(initial_ms) {}
    uint32_t next_delay_ms();
    void reset() { next_ms_ = initial_ms_; }

   private:
    uint32_t initial_ms_;
    uint32_t max_ms_;
    uint32_t next_ms_;
};

// "*** (N chars)" or "(empty)": never reveals any character of a secret.
void mask_secret(char* out, size_t out_size, const char* secret);
// "wifi ssid='<ssid>' password=*** (N chars)"
void format_wifi_log(char* out, size_t out_size, const char* ssid, const char* password);

// Proof of possession for BLE provisioning: the bench value (PROV_POP in .env) if set,
// otherwise "pot-" + the last four MAC bytes in hex.
void make_pop(char* out, size_t out_size, const char* bench_pop, const uint8_t mac[6]);
// BLE device name "AUTOPOT_XXXX" from the last two MAC bytes.
void make_service_name(char* out, size_t out_size, const uint8_t mac[6]);

// Holding the refill button for hold_ms resets the provisioning; fires once per hold.
class LongPressDetector {
   public:
    explicit LongPressDetector(uint32_t hold_ms) : hold_ms_(hold_ms) {}
    bool update(bool pressed, uint64_t now_ms);

   private:
    uint32_t hold_ms_;
    bool holding_ = false;
    bool fired_ = false;
    uint64_t since_ms_ = 0;
};

constexpr uint32_t kProvisioningResetHoldMs = 10000;

constexpr size_t kMaxBotTokenLen = 100;
constexpr size_t kMaxChatIdLen = 20;

struct TelegramCredentials {
    char bot_token[kMaxBotTokenLen + 1] = {};
    char chat_id[kMaxChatIdLen + 1] = {};
};

// Payload of the custom provisioning endpoint "telegram": "<bot_token>\n<chat_id>" (CR/LF
// tolerated). Token: [0-9A-Za-z_:-] with a ':'; chat id: optional '-' then digits.
bool parse_telegram_payload(const uint8_t* data, size_t len, TelegramCredentials* out);

// The RTC counts from 1970 until SNTP has synced; any year before this counts as invalid.
constexpr int kMinValidYear = 2026;
bool clock_is_valid(int year);
// Local minutes after midnight, or -1 without a valid clock (light-gate failsafe input).
int32_t minutes_of_day_if_valid(bool valid, int hour, int minute);

}  // namespace autopot
