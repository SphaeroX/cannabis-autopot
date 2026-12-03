#include "board_pins.h"
#include "config.h"
#include "control_loop.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_system.h"
#include "http_api.h"
#include "network.h"
#include "nvs_config_store.h"
#include "nvs_flash.h"
#include "ota_update.h"
#include "telegram.h"

namespace {

const char* TAG = "main";

const char* reset_reason_name(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_POWERON:
            return "power-on";
        case ESP_RST_EXT:
            return "external pin";
        case ESP_RST_SW:
            return "software";
        case ESP_RST_PANIC:
            return "panic";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:
            return "watchdog";
        case ESP_RST_DEEPSLEEP:
            return "deep sleep";
        case ESP_RST_BROWNOUT:
            return "brownout";
        default:
            return "other";
    }
}

// Pump safety at boot: both pump inputs (and the onboard LED) are set LOW, output latch
// first, then direction, so M1 and M2 stay without voltage from the first instruction on.
void init_outputs_off() {
    uint64_t mask = 0;
    for (const gpio_num_t pin : autopot::pins::kOffAtBootPins) {
        mask |= 1ULL << pin;
        ESP_ERROR_CHECK(gpio_set_level(pin, 0));
    }
    const gpio_config_t config = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
    for (const gpio_num_t pin : autopot::pins::kOffAtBootPins) {
        ESP_ERROR_CHECK(gpio_set_level(pin, 0));
    }
}

// Reports only whether bench defaults from .env were baked in, never their values.
void log_bench_defaults() {
#if defined(AUTOPOT_WIFI_SSID)
    const bool has_wifi = true;
#else
    const bool has_wifi = false;
#endif
#if defined(AUTOPOT_TELEGRAM_BOT_TOKEN) && defined(AUTOPOT_TELEGRAM_CHAT_ID)
    const bool has_telegram = true;
#else
    const bool has_telegram = false;
#endif
    ESP_LOGI(TAG, "bench defaults: wifi=%s telegram=%s", has_wifi ? "present" : "absent",
             has_telegram ? "present" : "absent");
}

// Initialises the default NVS partition. A full or format-changed partition is erased and
// re-initialised (config falls back to defaults, which is safe).
void init_nvs() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition unusable (%s), erasing", esp_err_to_name(err));
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

// Loads the control config from NVS and logs it (no secrets are part of Config).
autopot::Config load_config_from_nvs() {
    autopot::NvsConfigStore store;
    if (store.open() != ESP_OK) {
        ESP_LOGE(TAG, "config: NVS not available, using defaults");
        return autopot::default_config();
    }
#if defined(AUTOPOT_BENCH_INVALID_CONFIG)
    // Bench-only (Task 07 check): store an out-of-range value to exercise the fallback.
    store.write_i32("pump_max_run_s", 999);
    store.commit();
    ESP_LOGW(TAG, "bench: wrote invalid pump_max_run_s=999");
#endif
    const autopot::LoadResult result = autopot::load_config(store);
    for (size_t i = 0; i < result.report.fallback_count; ++i) {
        const autopot::Fallback& fallback = result.report.fallbacks[i];
        ESP_LOGW(TAG, "config: %s=%ld out of range, using default %ld (key erased)", fallback.key,
                 static_cast<long>(fallback.rejected_value),
                 static_cast<long>(fallback.used_value));
    }
    ESP_LOGI(TAG, "config: %u of %u keys stored, others default",
             static_cast<unsigned>(autopot::kConfigFieldCount - result.missing_count),
             static_cast<unsigned>(autopot::kConfigFieldCount));
    for (const autopot::ConfigField& field : autopot::config_fields()) {
        ESP_LOGI(TAG, "config: %-15s = %ld %s", field.key,
                 static_cast<long>(result.config.*field.member), field.unit);
    }
    return result.config;
}

}  // namespace

extern "C" void app_main() {
    init_outputs_off();

    const esp_app_desc_t* app = esp_app_get_description();
    ESP_LOGI(TAG, "cannabis-autopot %s (IDF %s) booting, reset reason: %s", app->version,
             app->idf_ver, reset_reason_name(esp_reset_reason()));
    ESP_LOGI(TAG, "pumps OFF: watering pump M2 (GPIO%d) and air pump M1 (GPIO%d) driven LOW",
             autopot::pins::kPumpIn1, autopot::pins::kAirPumpIn1);
    log_bench_defaults();

    init_nvs();
    const autopot::Config config = load_config_from_nvs();
    ESP_LOGI(TAG, "mode: %s",
             config.operating_mode() == autopot::OperatingMode::kSim ? "sim" : "real");

    ESP_LOGI(TAG, "pump safety: hard max runtime %lu ms per run",
             static_cast<unsigned long>(config.pump_max_run_ms()));

    autopot::start_telegram();
    static autopot::ApiState* api = autopot::start_control_loop(config);
    autopot::start_network([] { autopot::start_http_api(api); });
    autopot::start_ota_self_test(api);
}
