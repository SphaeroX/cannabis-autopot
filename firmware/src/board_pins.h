#pragma once

// The single place for pin numbers and hardware constants of the ESP-DO board.
// Mirrored in docs/hardware.md ("Pin assignment"); change both together.

#include "driver/gpio.h"

namespace autopot::pins {

// Motor driver AT8833 (DRV8833 type), two inputs per channel. Both pumps only run
// forward, so each pump uses only its IN1 input. Silkscreen DIP mapping (Task 06):
// DIP1 = GPIO27 (M2 IN1), DIP2 = GPIO13 (M2 IN2), DIP3 = GPIO4 (M1 IN1), DIP4 = GPIO2 (M1 IN2).
// Required DIP setting: 1 and 3 ON, 2 and 4 OFF. The open IN2 inputs are then held LOW by
// the driver's internal pull-downs (DRV8833 datasheet; assumed for the AT8833), so no pump
// can run backwards, also not while GPIO13 is pulled up during boot.
// IN1/IN2 roles come from the related NULLLAB ESP32-UNO schematic (unverified).

// Board connector M2 -> watering pump (peristaltic), forward input.
constexpr gpio_num_t kPumpIn1 = GPIO_NUM_27;

// Board connector M1 -> air pump, forward input.
constexpr gpio_num_t kAirPumpIn1 = GPIO_NUM_4;

// Onboard blue LED. Pulled up during boot (it flashes), driven LOW (off) by the firmware.
constexpr gpio_num_t kOnboardLed = GPIO_NUM_13;

// Status LED: the onboard L13 above (kOnboardLed) is the only status LED (owner decision
// 2026-11-08), blink patterns per state. Refill button (Task 11): PROVISIONAL pin, part not
// bought yet; free, no strapping pin, no ADC1. Switches to GND, internal pull-up enabled.
constexpr gpio_num_t kRefillButton = GPIO_NUM_16;

// Outputs driven LOW first thing in app_main: both pump inputs and the onboard LED.
constexpr gpio_num_t kOffAtBootPins[] = {kPumpIn1, kAirPumpIn1, kOnboardLed};

// Not used: GPIO2 (strapping pin, DIP4 OFF) and GPIO12 (flash voltage strap; never drive
// it high at boot).

}  // namespace autopot::pins
