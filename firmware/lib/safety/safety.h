#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "light_gate.h"
#include "watering.h"

namespace autopot {

enum class Alarm { kTankEmpty, kMoistureSensor, kLightSensor };
constexpr size_t kAlarmCount = 3;

// Alarm sink: Telegram (Task 16), app status (Task 15), logs and test fakes.
// Called once when an alarm becomes active and once when it is resolved.
class Notifier {
   public:
    virtual ~Notifier() = default;
    virtual void set_alarm(Alarm alarm, bool active) = 0;
};

enum class SystemStatus { kNormal, kWatering, kTankEmpty, kFault };

// Blink pattern of the single status LED (onboard L13, GPIO13; owner decision 2026-11-08):
// TankEmpty 1 Hz (500/500 ms), fault double flash every 2 s, pumping 4 Hz, normal a 100 ms
// heartbeat every 5 s (keeps the blue LED mostly dark during the plant's dark phase).
bool led_on(SystemStatus status, uint64_t now_ms);

// Reports a press once the raw input has been pressed continuously for debounce_ms.
class ButtonDebouncer {
   public:
    explicit ButtonDebouncer(uint32_t debounce_ms) : debounce_ms_(debounce_ms) {}
    bool update(bool raw_pressed, uint64_t now_ms);

   private:
    uint32_t debounce_ms_;
    bool candidate_ = false;
    bool reported_ = false;
    uint64_t since_ms_ = 0;
};

constexpr uint32_t kButtonDebounceMs = 50;

// Safety side of the control loop: TankEmpty after no_rise, pump block on a moisture
// sensor fault, light sensor alarm, leaving TankEmpty by button or clear moisture rise.
class SafetySupervisor {
   public:
    SafetySupervisor(int32_t refill_drop_mv, Notifier& notifier);

    void on_watering(const TickResult& result);
    void on_light(LightFault fault);
    // Refill button: acknowledges TankEmpty. Returns true if TankEmpty was cleared.
    bool on_button_press();

    bool pump_allowed() const { return !tank_empty_ && !moisture_fault_; }
    bool tank_empty() const { return tank_empty_; }
    bool moisture_fault() const { return moisture_fault_; }
    bool light_fault() const { return light_fault_; }
    SystemStatus status(bool pumping) const;

   private:
    void set(Alarm alarm, bool& flag, bool active);

    int32_t refill_drop_mv_;
    Notifier& notifier_;
    bool tank_empty_ = false;
    bool moisture_fault_ = false;
    bool light_fault_ = false;
    int32_t empty_reference_mv_ = 0;
};

}  // namespace autopot
