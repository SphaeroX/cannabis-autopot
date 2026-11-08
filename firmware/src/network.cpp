#include "network.h"

#include <cstdlib>
#include <cstring>
#include <ctime>

#include "connectivity.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "network_provisioning/manager.h"
#include "network_provisioning/scheme_ble.h"
#include "nvs.h"

namespace autopot {

namespace {

const char* TAG = "network";

constexpr const char* kSecretsNamespace = "secrets";  // separate from the config namespace
constexpr const char* kTelegramEndpoint = "telegram";
constexpr const char* kTimeZone = "CET-1CEST,M3.5.0,M10.5.0/3";  // Europe/Berlin
constexpr uint32_t kBackoffInitialMs = 1000;
constexpr uint32_t kBackoffMaxMs = 60000;

#if defined(AUTOPOT_PROV_POP)
const char* const kBenchPop = AUTOPOT_PROV_POP;
#else
const char* const kBenchPop = nullptr;
#endif

ReconnectBackoff g_backoff(kBackoffInitialMs, kBackoffMaxMs);
esp_timer_handle_t g_reconnect_timer = nullptr;
bool g_provisioning_active = false;
bool g_sntp_started = false;
void (*g_on_connected)() = nullptr;
volatile bool g_connected = false;

void log_free_heap(const char* when) {
    ESP_LOGI(TAG, "free heap %s: %u bytes (min %u)", when,
             static_cast<unsigned>(esp_get_free_heap_size()),
             static_cast<unsigned>(esp_get_minimum_free_heap_size()));
}

void on_reconnect_timer(void* /*arg*/) {
    esp_wifi_connect();
}

void schedule_reconnect() {
    const uint32_t delay_ms = g_backoff.next_delay_ms();
    ESP_LOGW(TAG, "wifi disconnected, reconnect in %lu ms", static_cast<unsigned long>(delay_ms));
    esp_timer_stop(g_reconnect_timer);
    esp_timer_start_once(g_reconnect_timer, static_cast<uint64_t>(delay_ms) * 1000ULL);
}

void on_time_sync(struct timeval* /*tv*/) {
    const time_t now = time(nullptr);
    struct tm local = {};
    localtime_r(&now, &local);
    ESP_LOGI(TAG, "time synced: %04d-%02d-%02d %02d:%02d local", local.tm_year + 1900,
             local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min);
}

void start_sntp() {
    if (g_sntp_started) {
        return;
    }
    g_sntp_started = true;
    setenv("TZ", kTimeZone, 1);
    tzset();
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    config.sync_cb = &on_time_sync;
    const esp_err_t err = esp_netif_sntp_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "sntp init failed: %s", esp_err_to_name(err));
    }
}

bool store_telegram(const TelegramCredentials& creds) {
    nvs_handle_t handle = 0;
    esp_err_t err = nvs_open(kSecretsNamespace, NVS_READWRITE, &handle);
    if (err == ESP_OK) {
        err = nvs_set_str(handle, "tg_token", creds.bot_token);
    }
    if (err == ESP_OK) {
        err = nvs_set_str(handle, "tg_chat", creds.chat_id);
    }
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    if (handle != 0) {
        nvs_close(handle);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "storing telegram credentials failed: %s", esp_err_to_name(err));
    }
    return err == ESP_OK;
}

// protocomm handler for the "telegram" endpoint: "<bot_token>\n<chat_id>" -> "ok"/"error".
esp_err_t on_telegram_endpoint(uint32_t /*session_id*/, const uint8_t* inbuf, ssize_t inlen,
                               uint8_t** outbuf, ssize_t* outlen, void* /*priv*/) {
    TelegramCredentials creds;
    const bool ok = inbuf != nullptr && inlen > 0 &&
                    parse_telegram_payload(inbuf, static_cast<size_t>(inlen), &creds) &&
                    store_telegram(creds);
    char masked[24];
    mask_secret(masked, sizeof(masked), creds.bot_token);
    if (ok) {
        ESP_LOGI(TAG, "telegram credentials stored: token %s, chat id set", masked);
    } else {
        ESP_LOGW(TAG, "telegram endpoint: invalid payload");
    }
    const char* reply = ok ? "ok" : "error";
    const size_t len = std::strlen(reply);
    *outbuf = static_cast<uint8_t*>(std::malloc(len));  // freed by protocomm
    if (*outbuf == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    std::memcpy(*outbuf, reply, len);
    *outlen = static_cast<ssize_t>(len);
    return ESP_OK;
}

void on_event(void* /*arg*/, esp_event_base_t base, int32_t id, void* data) {
    if (base == NETWORK_PROV_EVENT) {
        switch (id) {
            case NETWORK_PROV_START:
                ESP_LOGI(TAG, "BLE provisioning started");
                break;
            case NETWORK_PROV_WIFI_CRED_RECV: {
                const auto* cfg = static_cast<const wifi_sta_config_t*>(data);
                char line[96];
                format_wifi_log(line, sizeof(line), reinterpret_cast<const char*>(cfg->ssid),
                                reinterpret_cast<const char*>(cfg->password));
                ESP_LOGI(TAG, "received %s", line);
                break;
            }
            case NETWORK_PROV_WIFI_CRED_FAIL:
                ESP_LOGW(TAG,
                         "provisioning failed (wrong password or network not found); "
                         "retry from the app");
                network_prov_mgr_reset_wifi_sm_state_on_failure();
                break;
            case NETWORK_PROV_WIFI_CRED_SUCCESS:
                ESP_LOGI(TAG, "provisioning successful");
                break;
            case NETWORK_PROV_END:
                g_provisioning_active = false;
                network_prov_mgr_deinit();  // releases the BT memory (FREE_BTDM)
                log_free_heap("after BT release");
                break;
            default:
                break;
        }
        return;
    }
    if (base == WIFI_EVENT) {
        if (id == WIFI_EVENT_STA_START) {
            esp_wifi_connect();
        } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
            g_connected = false;
            if (!g_provisioning_active) {
                schedule_reconnect();
            }
        }
        return;
    }
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const auto* event = static_cast<const ip_event_got_ip_t*>(data);
        ESP_LOGI(TAG, "connected, ip " IPSTR, IP2STR(&event->ip_info.ip));
        g_backoff.reset();
        g_connected = true;
        start_sntp();
        if (g_on_connected != nullptr) {
            g_on_connected();
        }
        log_free_heap("connected");
    }
}

bool connect_with_bench_credentials() {
#if defined(AUTOPOT_WIFI_SSID)
    wifi_config_t config = {};
    std::strncpy(reinterpret_cast<char*>(config.sta.ssid), AUTOPOT_WIFI_SSID,
                 sizeof(config.sta.ssid) - 1);
#if defined(AUTOPOT_WIFI_PASSWORD)
    std::strncpy(reinterpret_cast<char*>(config.sta.password), AUTOPOT_WIFI_PASSWORD,
                 sizeof(config.sta.password) - 1);
    const char* password = AUTOPOT_WIFI_PASSWORD;
#else
    const char* password = "";
#endif
    char line[96];
    format_wifi_log(line, sizeof(line), AUTOPOT_WIFI_SSID, password);
    ESP_LOGI(TAG, "bench %s", line);
    // RAM only: bench credentials must never become "stored" credentials in NVS.
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    return true;
#else
    return false;
#endif
}

constexpr bool has_bench_credentials() {
#if defined(AUTOPOT_WIFI_SSID)
    return true;
#else
    return false;
#endif
}

}  // namespace

void start_network(void (*on_connected)()) {
    g_on_connected = on_connected;
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    const wifi_init_config_t wifi_init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&wifi_init));

    ESP_ERROR_CHECK(
        esp_event_handler_register(NETWORK_PROV_EVENT, ESP_EVENT_ANY_ID, &on_event, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &on_event, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &on_event, nullptr));

    const esp_timer_create_args_t timer_args = {.callback = &on_reconnect_timer,
                                                .arg = nullptr,
                                                .dispatch_method = ESP_TIMER_TASK,
                                                .name = "wifi_reconnect",
                                                .skip_unhandled_events = true};
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &g_reconnect_timer));

    network_prov_mgr_config_t prov_config = {};
    prov_config.scheme = network_prov_scheme_ble;
    prov_config.scheme_event_handler = NETWORK_PROV_SCHEME_BLE_EVENT_HANDLER_FREE_BTDM;
    ESP_ERROR_CHECK(network_prov_mgr_init(prov_config));

    bool provisioned = false;
    ESP_ERROR_CHECK(network_prov_mgr_is_wifi_provisioned(&provisioned));
    log_free_heap("before network start");

    switch (decide_provisioning(provisioned, has_bench_credentials())) {
        case ProvisioningAction::kConnectStored:
            ESP_LOGI(TAG, "stored wifi credentials found, connecting");
            network_prov_mgr_deinit();  // releases the BT memory
            ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
            break;
        case ProvisioningAction::kConnectBench:
            ESP_LOGI(TAG, "no stored credentials, using bench defaults from .env");
            network_prov_mgr_deinit();
            connect_with_bench_credentials();
            break;
        case ProvisioningAction::kStartProvisioning: {
            uint8_t mac[6] = {};
            ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_STA));
            char service_name[24];
            char pop[48];
            make_service_name(service_name, sizeof(service_name), mac);
            make_pop(pop, sizeof(pop), kBenchPop, mac);
            g_provisioning_active = true;
            ESP_ERROR_CHECK(network_prov_mgr_endpoint_create(kTelegramEndpoint));
            ESP_ERROR_CHECK(network_prov_mgr_start_provisioning(NETWORK_PROV_SECURITY_1, pop,
                                                                service_name, nullptr));
            ESP_ERROR_CHECK(network_prov_mgr_endpoint_register(kTelegramEndpoint,
                                                               &on_telegram_endpoint, nullptr));
            if (kBenchPop != nullptr && kBenchPop[0] != '\0') {
                ESP_LOGI(TAG, "provisioning: BLE name %s, PoP from .env (not logged)",
                         service_name);
            } else {
                ESP_LOGI(TAG, "provisioning: BLE name %s, PoP %s (derived from MAC)", service_name,
                         pop);
            }
            log_free_heap("provisioning");
            return;  // the manager starts Wi-Fi itself
        }
    }
    ESP_ERROR_CHECK(esp_wifi_start());
}

bool network_is_connected() {
    return g_connected;
}

int32_t network_minutes_of_day() {
    const time_t now = time(nullptr);
    struct tm local = {};
    localtime_r(&now, &local);
    return minutes_of_day_if_valid(clock_is_valid(local.tm_year + 1900), local.tm_hour,
                                   local.tm_min);
}

void network_reset_and_restart() {
    ESP_LOGW(TAG, "resetting provisioning: erasing wifi and telegram credentials, restarting");
    esp_wifi_restore();
    nvs_handle_t handle = 0;
    if (nvs_open(kSecretsNamespace, NVS_READWRITE, &handle) == ESP_OK) {
        nvs_erase_all(handle);
        nvs_commit(handle);
        nvs_close(handle);
    }
    esp_restart();
}

}  // namespace autopot
