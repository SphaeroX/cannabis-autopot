#include "board_pins.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_system.h"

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

}  // namespace

extern "C" void app_main() {
    init_outputs_off();

    const esp_app_desc_t* app = esp_app_get_description();
    ESP_LOGI(TAG, "cannabis-autopot %s (IDF %s) booting, reset reason: %s", app->version,
             app->idf_ver, reset_reason_name(esp_reset_reason()));
    ESP_LOGI(TAG, "pumps OFF: watering pump M2 (GPIO%d) and air pump M1 (GPIO%d) driven LOW",
             autopot::pins::kPumpIn1, autopot::pins::kAirPumpIn1);
    log_bench_defaults();
}
