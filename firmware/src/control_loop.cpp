#include "control_loop.h"

#include <ctime>

#include "alarm_policy.h"
#include "connectivity.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "history_store.h"
#include "io_panel.h"
#include "network.h"
#include "nvs_config_store.h"
#include "plant_sim.h"
#include "runtime.h"
#include "sim_command.h"
#include "sim_console.h"
#include "sim_step.h"
#include "telegram.h"

namespace autopot {

namespace {

const char* TAG = "control";

constexpr uint32_t kTickMs = 100;       // real-time loop period
constexpr uint32_t kDefaultSpeed = 60;  // 1 real minute = 1 simulated hour
constexpr uint32_t kTaskStackBytes = 6144;
constexpr UBaseType_t kTaskPriority = 5;
constexpr UBaseType_t kQueueLength = 8;
constexpr uint64_t kRoutineRepeatMs = 3ULL * 60ULL * 60ULL * 1000ULL;
constexpr uint64_t kHistoryIntervalMs = 10ULL * 60ULL * 1000ULL;  // control time (Task 20)

uint64_t real_ms() {
    return static_cast<uint64_t>(esp_timer_get_time() / 1000);
}

const char* event_name(WateringEvent event) {
    switch (event) {
        case WateringEvent::kNone:
            return "";
        case WateringEvent::kMeasured:
            return "measured, not dry";
        case WateringEvent::kDeferred:
            return "dry but bright -> deferred";
        case WateringEvent::kBlocked:
            return "dry but pump blocked";
        case WateringEvent::kPumpStarted:
            return "PUMP START";
        case WateringEvent::kPumpStopped:
            return "pump stop";
        case WateringEvent::kMoistureRose:
            return "evaluate: moisture rose";
        case WateringEvent::kNoRise:
            return "evaluate: NO RISE";
        case WateringEvent::kSensorFault:
            return "moisture sensor fault";
    }
    return "?";
}

const char* gate_name(GateState state) {
    switch (state) {
        case GateState::kBright:
            return "bright";
        case GateState::kDark:
            return "DARK";
        case GateState::kFailsafe:
            return "FAILSAFE";
    }
    return "?";
}

const char* status_name(SystemStatus status) {
    switch (status) {
        case SystemStatus::kNormal:
            return "normal";
        case SystemStatus::kWatering:
            return "watering";
        case SystemStatus::kTankEmpty:
            return "TANK EMPTY";
        case SystemStatus::kFault:
            return "FAULT";
    }
    return "?";
}

const char* alarm_name(Alarm alarm) {
    switch (alarm) {
        case Alarm::kTankEmpty:
            return "tank empty";
        case Alarm::kMoistureSensor:
            return "moisture sensor";
        case Alarm::kLightSensor:
            return "light sensor";
    }
    return "?";
}

bool is_routine(WateringEvent event) {
    return event == WateringEvent::kMeasured || event == WateringEvent::kDeferred ||
           event == WateringEvent::kBlocked;
}

// Logs alarms and hands them to the push policy (debounce, rate limit, reminders) on real
// time; poll_push() turns due messages into Telegram messages.
class PushNotifier : public Notifier {
   public:
    explicit PushNotifier(bool sim_mode) : sim_mode_(sim_mode), policy_(AlarmPolicySettings{}) {}

    void set_alarm(Alarm alarm, bool active) override {
        if (active) {
            ESP_LOGW(TAG, "ALARM %s RAISED", alarm_name(alarm));
        } else {
            ESP_LOGI(TAG, "alarm %s resolved", alarm_name(alarm));
        }
        policy_.set_alarm(alarm, active, real_ms());
    }

    void poll_push(uint64_t now_ms) {
        AlarmMessage messages[kAlarmCount];
        const size_t n = policy_.poll(now_ms, messages, kAlarmCount);
        for (size_t i = 0; i < n; ++i) {
            char text[200];
            if (format_alarm_message(messages[i], sim_mode_, text, sizeof(text)) > 0) {
                ESP_LOGI(TAG, "push%s: %s", telegram_configured() ? "" : " (not configured)", text);
                telegram_enqueue(text);
            }
        }
    }

   private:
    bool sim_mode_;
    AlarmPolicy policy_;
};

struct ControlContext {
    OperatingMode mode;
    Config config;
    QueueHandle_t queue;  // console lines
    ApiState* api;        // REST snapshot and sim commands
};

SimFault current_fault(const PlantModel& model) {
    if (model.moisture_unplugged()) {
        return SimFault::kMoisture;
    }
    switch (model.light_fault()) {
        case SimLightFault::kSaturated:
            return SimFault::kLightSaturated;
        case SimLightFault::kOpen:
            return SimFault::kLightOpen;
        case SimLightFault::kNone:
            break;
    }
    return SimFault::kNone;
}

void log_status(const PlantModel& model, const Runtime& runtime, const AcceleratedClock& clock,
                uint64_t sim_ms, SystemStatus status) {
    const int32_t m = model.minutes_of_day(sim_ms);
    ESP_LOGI(TAG,
             "status: sim %02d:%02d x%lu | soil %ld mV | light %ld mV, gate %s | tank %ld ml, "
             "pumped %ld ml | %s | pending %ld ml",
             static_cast<int>(m / 60), static_cast<int>(m % 60),
             static_cast<unsigned long>(clock.factor()), static_cast<long>(model.soil_mv()),
             static_cast<long>(model.light_mv()), gate_name(runtime.light().state),
             static_cast<long>(model.tank_ml()), static_cast<long>(model.pumped_total_ml()),
             status_name(status), static_cast<long>(runtime.watering().pending_water_ml()));
}

void control_task(void* arg) {
    auto* ctx = static_cast<ControlContext*>(arg);

    static PlantModel model{PlantSimParams{}};
    static SimSensorReader sensor(model);
    static SimLightSensor light(model);
    static SimPumpDriver sim_pump(model);
    static NullPumpDriver null_pump;  // real mode until the LEDC adapter exists (Task 24)
    static PushNotifier notifier(ctx->mode == OperatingMode::kSim);
    static IoPanel io;
    static ButtonDebouncer debouncer(kButtonDebounceMs);
    static LongPressDetector reset_gesture(kProvisioningResetHoldMs);
    static AcceleratedClock clock(kDefaultSpeed);

    PumpDriver& pump = select_pump_driver(ctx->mode, sim_pump, null_pump);
    static Runtime runtime(ctx->config, sensor, light, pump, notifier);
    io.init();

    if (ctx->mode == OperatingMode::kReal) {
        ESP_LOGW(TAG,
                 "mode real: hardware sensor/pump adapters are missing (Tasks 23/24); "
                 "sensors are simulated and the pump output is disabled");
    } else {
        ESP_LOGI(TAG, "mode sim: simulated plant, pump GPIOs are never driven");
    }
    ESP_LOGI(TAG, "time-lapse x%lu, tick %lu ms; type 'help' for sim commands",
             static_cast<unsigned long>(clock.factor()), static_cast<unsigned long>(kTickMs));

    const uint64_t real_start = real_ms();
    GateState last_gate = GateState::kBright;
    SystemStatus last_status = SystemStatus::kNormal;
    bool last_air = false;
    bool first = true;
    uint64_t last_sim_ms = 0;
    WateringEvent last_routine = WateringEvent::kNone;
    uint64_t last_routine_ms = 0;
    bool has_reading = false;
    MoistureReading last_reading;
    int32_t last_light_mv = 0;
    const char* firmware_version = esp_app_get_description()->version;
    static HistorySampler sampler(kHistoryIntervalMs);
    int64_t epoch_at_control_zero = -1;  // wall clock (s) minus control time, once synced

    for (;;) {
        const uint64_t now_real = real_ms() - real_start;

        bool serial_button = false;
        char line[kConsoleLineMax];
        while (xQueueReceive(ctx->queue, line, 0) == pdTRUE) {
            const SimCommand cmd = parse_sim_command(line);
            if (cmd.kind == SimCommandKind::kInvalid || cmd.kind == SimCommandKind::kHelp) {
                if (cmd.kind == SimCommandKind::kInvalid) {
                    ESP_LOGW(TAG, "unknown command '%s'", line);
                }
                ESP_LOGI(TAG, "commands: %s", kSimCommandHelp);
                continue;
            }
            apply_sim_command(cmd, model, clock, now_real, &serial_button);
            if (cmd.kind != SimCommandKind::kStatus && cmd.kind != SimCommandKind::kButton) {
                ESP_LOGI(TAG, "sim: %s", line);
            }
            if (cmd.kind == SimCommandKind::kStatus) {
                log_status(model, runtime, clock, clock.now(now_real), last_status);
            }
        }

        SimCommand rest_cmd;
        while (xQueueReceive(ctx->api->sim_commands, &rest_cmd, 0) == pdTRUE) {
            apply_sim_command(rest_cmd, model, clock, now_real, &serial_button);
            ESP_LOGI(TAG, "sim (REST): command %d value %ld", static_cast<int>(rest_cmd.kind),
                     static_cast<long>(rest_cmd.value));
        }

        CalibrationRequest calibration;
        if (xQueueReceive(ctx->api->calibration_requests, &calibration, 0) == pdTRUE) {
            const MoistureReading reading =
                measure_moisture(sensor, moisture_settings(ctx->config));
            xSemaphoreTake(ctx->api->mutex, portMAX_DELAY);
            Config candidate = ctx->api->saved_config;
            xSemaphoreGive(ctx->api->mutex);
            CalibrationOutcome outcome = apply_calibration(&candidate, calibration.point, reading);
            if (outcome.http_status == 200) {
                NvsConfigStore store;
                if (store.open() == ESP_OK && save_config(store, candidate)) {
                    xSemaphoreTake(ctx->api->mutex, portMAX_DELAY);
                    ctx->api->saved_config = candidate;
                    xSemaphoreGive(ctx->api->mutex);
                } else {
                    outcome.http_status = 500;
                }
            }
            ESP_LOGI(TAG, "calibration %s: %ld mV -> HTTP %d",
                     calibration.point == CalibrationPoint::kDry ? "dry" : "wet",
                     static_cast<long>(outcome.measured_mv), outcome.http_status);
            xQueueOverwrite(ctx->api->calibration_replies, &outcome);
        }

        const uint64_t sim_ms = clock.now(now_real);

        const bool raw_button = io.button_pressed();
        if (reset_gesture.update(raw_button, now_real)) {
            network_reset_and_restart();  // held 10 s: forget Wi-Fi/Telegram, re-provision
        }
        const bool hw_press = debouncer.update(raw_button, now_real);
        if (hw_press || serial_button) {
            ESP_LOGI(TAG, "refill button pressed (%s)", hw_press ? "GPIO" : "serial");
        }
        // sim: the simulated day drives the clock; real: local time from SNTP (-1 until synced)
        const int32_t clock_minutes = ctx->mode == OperatingMode::kSim
                                          ? model.minutes_of_day(sim_ms)
                                          : network_minutes_of_day();
        const bool pressed = hw_press || serial_button;
        RuntimeOutput out;
        if (ctx->mode == OperatingMode::kSim) {
            out = step_sim(model, runtime, last_sim_ms, sim_ms, pressed);
        } else {
            out = runtime.tick(sim_ms, clock_minutes, pressed);
        }
        last_sim_ms = sim_ms;

        ManualRequest manual;
        if (xQueueReceive(ctx->api->manual_requests, &manual, 0) == pdTRUE) {
            const ManualOutcome outcome = runtime.request_manual(manual, sim_ms);
            if (outcome.result == ManualResult::kStarted) {
                // From the granted runtime, so a clamped run books what was really pumped.
                sampler.add_pumped(pumped_ml(outcome.run_ms, ctx->config.pump_flow_mlmin));
            }
            ESP_LOGI(TAG, "manual run (%s): result %d, %lu ms%s",
                     manual.override_safety ? "override" : "normal",
                     static_cast<int>(outcome.result), static_cast<unsigned long>(outcome.run_ms),
                     outcome.clamped ? " (clamped)" : "");
            xQueueOverwrite(ctx->api->manual_replies, &outcome);
        }

        const int32_t m = model.minutes_of_day(sim_ms);
        if (out.refill_acknowledged) {
            ESP_LOGI(TAG, "[%02d:%02d] tank empty acknowledged, watering resumes",
                     static_cast<int>(m / 60), static_cast<int>(m % 60));
        }
        if (out.light_sampled && (first || out.light.state != last_gate)) {
            ESP_LOGI(TAG, "[%02d:%02d] light gate -> %s (%ld mV)", static_cast<int>(m / 60),
                     static_cast<int>(m % 60), gate_name(out.light.state),
                     static_cast<long>(model.light_mv()));
            last_gate = out.light.state;
        }
        const WateringEvent event = out.watering.event;
        bool print_event = event != WateringEvent::kNone;
        if (is_routine(event)) {
            print_event = event != last_routine || sim_ms - last_routine_ms >= kRoutineRepeatMs;
            if (print_event) {
                last_routine = event;
                last_routine_ms = sim_ms;
            }
        } else if (event != WateringEvent::kNone) {
            last_routine = WateringEvent::kNone;
        }
        if (print_event) {
            const int32_t mv =
                out.watering.has_reading ? out.watering.reading.median_mv : model.soil_mv();
            if (event == WateringEvent::kPumpStarted) {
                ESP_LOGI(TAG, "[%02d:%02d] %s: %ld ml / %lu ms, soil %ld mV, tank %ld ml",
                         static_cast<int>(m / 60), static_cast<int>(m % 60), event_name(event),
                         static_cast<long>(out.watering.portion_ml),
                         static_cast<unsigned long>(out.watering.run_ms), static_cast<long>(mv),
                         static_cast<long>(model.tank_ml()));
            } else {
                ESP_LOGI(TAG, "[%02d:%02d] %s, soil %ld mV, tank %ld ml", static_cast<int>(m / 60),
                         static_cast<int>(m % 60), event_name(event), static_cast<long>(mv),
                         static_cast<long>(model.tank_ml()));
            }
        }
        if (first || out.status != last_status) {
            ESP_LOGI(TAG, "[%02d:%02d] status -> %s", static_cast<int>(m / 60),
                     static_cast<int>(m % 60), status_name(out.status));
            last_status = out.status;
        }
        if (first || out.air_pump_on != last_air) {
            ESP_LOGI(TAG, "[%02d:%02d] air pump %s (sim, output not driven)",
                     static_cast<int>(m / 60), static_cast<int>(m % 60),
                     out.air_pump_on ? "on" : "off");
            last_air = out.air_pump_on;
        }
        first = false;

        if (out.watering.has_reading) {
            has_reading = true;
            last_reading = out.watering.reading;
        }
        if (out.light_sampled) {
            last_light_mv = model.light_mv();
        }
        if (out.watering.event == WateringEvent::kPumpStarted) {
            sampler.add_pumped(out.watering.portion_ml);
        }
        if (epoch_at_control_zero < 0) {
            const time_t wall = time(nullptr);
            struct tm local = {};
            localtime_r(&wall, &local);
            if (clock_is_valid(local.tm_year + 1900)) {
                const int64_t wall_base =
                    static_cast<int64_t>(wall) - static_cast<int64_t>(sim_ms / 1000);
                // sim: continue a time-lapsed timeline after a restart (no jump back)
                uint32_t newest_ts = 0;
                if (ctx->api->history != nullptr) {
                    xSemaphoreTake(ctx->api->history_mutex, portMAX_DELAY);
                    const uint32_t newest = ctx->api->history->newest_seq();
                    HistoryRecord last{};
                    bool more = false;
                    if (newest > 0 &&
                        ctx->api->history->read_since(newest - 1, &last, 1, &more) == 1) {
                        newest_ts = last.ts;
                    }
                    xSemaphoreGive(ctx->api->history_mutex);
                }
                epoch_at_control_zero = history_time_base(wall_base, sim_ms, newest_ts,
                                                          ctx->mode == OperatingMode::kSim);
                if (epoch_at_control_zero != wall_base) {
                    ESP_LOGI(TAG, "history timeline continues after ts %lu (time-lapse ahead)",
                             static_cast<unsigned long>(newest_ts));
                }
            }
        }
        if (ctx->api->history != nullptr && sampler.due(sim_ms)) {
            sampler.taken(sim_ms);
            HistoryRecord rec{};
            const int64_t base = epoch_at_control_zero < 0 ? 0 : epoch_at_control_zero;
            rec.ts = static_cast<uint32_t>(base + static_cast<int64_t>(sim_ms / 1000));
            rec.moisture_mv = has_reading ? static_cast<int16_t>(last_reading.median_mv) : -1;
            rec.light_mv = static_cast<int16_t>(last_light_mv);
            rec.pumped_ml = sampler.take_pumped();
            set_flags(rec, out.light.state == GateState::kDark, rec.pumped_ml > 0,
                      runtime.safety().tank_empty(), runtime.safety().moisture_fault(),
                      runtime.safety().light_fault());
            xSemaphoreTake(ctx->api->history_mutex, portMAX_DELAY);
            ctx->api->history->append(rec);
            xSemaphoreGive(ctx->api->history_mutex);
        }
        xSemaphoreTake(ctx->api->mutex, portMAX_DELAY);
        StatusSnapshot& snap = ctx->api->status;
        snap.firmware_version = firmware_version;
        snap.mode = ctx->mode;
        snap.uptime_s = static_cast<uint32_t>(now_real / 1000);
        ctx->api->loop_ticks.fetch_add(1, std::memory_order_relaxed);
        snap.clock_minutes = clock_minutes;
        snap.status = out.status;
        snap.has_moisture = has_reading;
        snap.moisture = last_reading;
        snap.light_mv = last_light_mv;
        snap.light = out.light;
        snap.watering = runtime.watering().state();
        snap.pump_on = runtime.watering().state() == WateringState::kPumping;
        snap.air_pump_on = out.air_pump_on;
        snap.pending_water_ml = runtime.watering().pending_water_ml();
        snap.tank_empty = runtime.safety().tank_empty();
        snap.moisture_fault = runtime.safety().moisture_fault();
        snap.light_sensor_fault = runtime.safety().light_fault();
        SimSnapshot& sim = ctx->api->sim;
        sim.speed = clock.factor();
        sim.tank_ml = model.tank_ml();
        sim.soil_mv = model.soil_mv();
        sim.light_override = model.light_override();
        sim.fault = current_fault(model);
        xSemaphoreGive(ctx->api->mutex);

        notifier.poll_push(real_ms());
        io.set_status_led(led_on(out.status, now_real));
        vTaskDelay(pdMS_TO_TICKS(kTickMs));
    }
}

}  // namespace

ApiState* start_control_loop(const Config& config) {
    static ApiState api;
    api.mutex = xSemaphoreCreateMutex();
    api.sim_commands = xQueueCreate(kQueueLength, sizeof(SimCommand));
    api.calibration_requests = xQueueCreate(1, sizeof(CalibrationRequest));
    api.calibration_replies = xQueueCreate(1, sizeof(CalibrationOutcome));
    api.history_mutex = xSemaphoreCreateMutex();
    api.manual_requests = xQueueCreate(1, sizeof(ManualRequest));
    api.manual_replies = xQueueCreate(1, sizeof(ManualOutcome));
    static PartitionFlash history_flash;
    if (history_flash.ok()) {
        static HistoryLog history(history_flash);
        history.mount();
        api.history = &history;
        ESP_LOGI(TAG, "history: %lu sectors, records %lu..%lu",
                 static_cast<unsigned long>(history_flash.sector_count()),
                 static_cast<unsigned long>(history.oldest_seq()),
                 static_cast<unsigned long>(history.newest_seq()));
    }
    api.saved_config = config;
    api.mode = config.operating_mode();
    configASSERT(api.mutex != nullptr && api.sim_commands != nullptr);
    static ControlContext ctx{config.operating_mode(), config, nullptr, &api};
    ctx.queue = xQueueCreate(kQueueLength, kConsoleLineMax);
    configASSERT(ctx.queue != nullptr);
    start_sim_console(ctx.queue);
    xTaskCreate(&control_task, "control", kTaskStackBytes, &ctx, kTaskPriority, nullptr);
    return &api;
}

}  // namespace autopot
