#pragma once

namespace autopot {

// Refill button and the status LED L13 (GPIO13) from board_pins.h. Active in every operating
// mode (also in sim); never touches the pump pins.
class IoPanel {
   public:
    void init();
    bool button_pressed() const;  // raw level, debounced by ButtonDebouncer in the core
    void set_status_led(bool on);
};

}  // namespace autopot
