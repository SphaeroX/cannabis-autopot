#include "io_panel.h"

#include "board_pins.h"
#include "esp_err.h"

namespace autopot {

// GPIO13 is already configured as output LOW at boot (kOffAtBootPins).
void IoPanel::init() {
    const gpio_config_t button = {
        .pin_bit_mask = 1ULL << pins::kRefillButton,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button));
}

bool IoPanel::button_pressed() const {
    return gpio_get_level(pins::kRefillButton) == 0;
}

void IoPanel::set_status_led(bool on) {
    gpio_set_level(pins::kOnboardLed, on ? 1 : 0);
}

}  // namespace autopot
