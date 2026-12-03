// PC simulation: runs the real control logic (lib/runtime) against the simulated plant
// (lib/plant_sim) and prints a timeline. Build and run:
//   cd firmware && ../.venv/Scripts/pio.exe run -e sim -t exec
// Options (pass via: ../.venv/Scripts/pio.exe run -e sim, then run the program directly):
//   --days N          simulated days (default 3)
//   --empty-tank-h H  empty the tank after H simulated hours (default 24, -1 = never)
//   --csv             print a CSV row every 10 simulated minutes instead of the timeline

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "config.h"
#include "plant_sim.h"
#include "runtime.h"

namespace {

constexpr uint64_t kMinuteMs = 60ULL * 1000ULL;
constexpr uint64_t kHourMs = 60ULL * kMinuteMs;

const char* alarm_name(autopot::Alarm alarm) {
    switch (alarm) {
        case autopot::Alarm::kTankEmpty:
            return "TANK EMPTY";
        case autopot::Alarm::kMoistureSensor:
            return "MOISTURE SENSOR FAULT";
        case autopot::Alarm::kLightSensor:
            return "LIGHT SENSOR FAULT";
    }
    return "?";
}

const char* event_name(autopot::WateringEvent event) {
    switch (event) {
        case autopot::WateringEvent::kNone:
            return "";
        case autopot::WateringEvent::kMeasured:
            return "measured";
        case autopot::WateringEvent::kDeferred:
            return "dry but bright -> deferred";
        case autopot::WateringEvent::kBlocked:
            return "dry but pump blocked";
        case autopot::WateringEvent::kPumpStarted:
            return "PUMP START";
        case autopot::WateringEvent::kPumpStopped:
            return "pump stop";
        case autopot::WateringEvent::kMoistureRose:
            return "evaluate: moisture rose";
        case autopot::WateringEvent::kNoRise:
            return "evaluate: NO RISE";
        case autopot::WateringEvent::kSensorFault:
            return "sensor fault";
    }
    return "?";
}

const char* gate_name(autopot::GateState state) {
    switch (state) {
        case autopot::GateState::kBright:
            return "bright";
        case autopot::GateState::kDark:
            return "DARK";
        case autopot::GateState::kFailsafe:
            return "FAILSAFE";
    }
    return "?";
}

struct Clock {
    const autopot::PlantModel* model;
    uint64_t now_ms = 0;
};
Clock g_clock{nullptr};

// Calendar day (midnight to midnight) of the simulation, starting with day 0.
uint64_t sim_day(uint64_t now_ms) {
    const uint64_t start_min = static_cast<uint64_t>(autopot::PlantSimParams{}.start_minute_of_day);
    return (start_min + now_ms / kMinuteMs) / (24 * 60);
}

void print_stamp() {
    const int32_t m = g_clock.model->minutes_of_day(g_clock.now_ms);
    std::printf("day %llu %02d:%02d  ", static_cast<unsigned long long>(sim_day(g_clock.now_ms)),
                static_cast<int>(m / 60), static_cast<int>(m % 60));
}

// Routine events (measured / deferred / blocked) repeat every cycle; print them only when
// they change or every 3 simulated hours.
bool is_routine(autopot::WateringEvent event) {
    return event == autopot::WateringEvent::kMeasured ||
           event == autopot::WateringEvent::kDeferred || event == autopot::WateringEvent::kBlocked;
}

class PrintNotifier : public autopot::Notifier {
   public:
    void set_alarm(autopot::Alarm alarm, bool active) override {
        ++count;
        print_stamp();
        std::printf("ALARM %-22s %s\n", alarm_name(alarm), active ? "RAISED" : "resolved");
    }
    int count = 0;
};

}  // namespace

int main(int argc, char** argv) {
    uint64_t days = 3;
    int64_t empty_tank_h = 24;
    bool csv = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--days") == 0 && i + 1 < argc) {
            days = std::strtoull(argv[++i], nullptr, 10);
        } else if (std::strcmp(argv[i], "--empty-tank-h") == 0 && i + 1 < argc) {
            empty_tank_h = std::strtoll(argv[++i], nullptr, 10);
        } else if (std::strcmp(argv[i], "--csv") == 0) {
            csv = true;
        }
    }

    const autopot::PlantSimParams params;
    autopot::PlantModel model(params);
    autopot::SimSensorReader sensor(model);
    autopot::SimLightSensor light(model);
    autopot::SimPumpDriver pump(model);
    PrintNotifier notifier;
    autopot::Runtime runtime(autopot::default_config(), sensor, light, pump, notifier);
    g_clock.model = &model;

    const uint64_t empty_at_ms =
        empty_tank_h < 0 ? UINT64_MAX : static_cast<uint64_t>(empty_tank_h) * kHourMs;
    int pump_starts = 0;
    autopot::GateState last_gate = autopot::GateState::kBright;
    bool first = true;
    autopot::WateringEvent last_routine = autopot::WateringEvent::kNone;
    uint64_t last_routine_ms = 0;

    if (csv) {
        std::printf("sim_min,time,soil_mv,light_mv,gate,tank_ml,pumped_ml,status\n");
    } else {
        std::printf("cannabis-autopot PC simulation: %llu days, start 20:00, tank %d ml%s\n",
                    static_cast<unsigned long long>(days), params.tank_ml,
                    empty_tank_h < 0 ? "" : ", tank emptied later (see below)");
    }

    for (uint64_t t = 0; t < days * 24 * kHourMs; t += 1000) {
        g_clock.now_ms = t;
        if (t == empty_at_ms) {
            model.set_tank_ml(0);
            if (!csv) {
                print_stamp();
                std::printf("SIM: tank emptied\n");
            }
        }
        model.advance(t);
        const autopot::RuntimeOutput out = runtime.tick(t, model.minutes_of_day(t), false);

        if (out.watering.event == autopot::WateringEvent::kPumpStarted) {
            ++pump_starts;
        }
        if (csv) {
            if (t % (10 * kMinuteMs) == 0) {
                const int32_t m = model.minutes_of_day(t);
                std::printf("%llu,%02d:%02d,%d,%d,%s,%d,%d,%d\n",
                            static_cast<unsigned long long>(t / kMinuteMs),
                            static_cast<int>(m / 60), static_cast<int>(m % 60), model.soil_mv(),
                            model.light_mv(), gate_name(out.light.state), model.tank_ml(),
                            model.pumped_total_ml(), static_cast<int>(out.status));
            }
            continue;
        }
        if (out.light_sampled && (first || out.light.state != last_gate)) {
            print_stamp();
            std::printf("light gate -> %s\n", gate_name(out.light.state));
            last_gate = out.light.state;
            first = false;
        }
        if (is_routine(out.watering.event)) {
            if (out.watering.event == last_routine && t - last_routine_ms < 3 * kHourMs) {
                continue;
            }
            last_routine = out.watering.event;
            last_routine_ms = t;
        } else if (out.watering.event != autopot::WateringEvent::kNone) {
            last_routine = autopot::WateringEvent::kNone;
        }
        if (out.watering.event != autopot::WateringEvent::kNone) {
            print_stamp();
            std::printf(
                "%-28s soil %4d mV", event_name(out.watering.event),
                out.watering.has_reading ? out.watering.reading.median_mv : model.soil_mv());
            if (out.watering.event == autopot::WateringEvent::kPumpStarted) {
                std::printf("  %d ml / %u ms", out.watering.portion_ml, out.watering.run_ms);
            }
            std::printf("  tank %d ml\n", model.tank_ml());
        }
    }

    if (!csv) {
        std::printf(
            "summary: %d pump runs, %d ml pumped, %d alarm changes, tank %d ml, status %s\n",
            pump_starts, model.pumped_total_ml(), notifier.count, model.tank_ml(),
            runtime.safety().tank_empty() ? "TANK EMPTY" : "ok");
    }
    return 0;
}
