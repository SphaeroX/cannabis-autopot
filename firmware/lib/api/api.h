#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "config.h"
#include "light_gate.h"
#include "moisture.h"
#include "plant_sim.h"
#include "safety.h"
#include "sim_command.h"
#include "watering.h"

namespace autopot {

// REST API v1 payloads (contract: docs/api.md, fixtures: tests/api/). Hardware-free.

constexpr int kApiVersion = 1;

struct StatusSnapshot {
    const char* firmware_version = "";
    OperatingMode mode = OperatingMode::kSim;
    uint32_t uptime_s = 0;
    int32_t clock_minutes = -1;  // local minutes after midnight, -1 unknown
    SystemStatus status = SystemStatus::kNormal;
    bool has_moisture = false;
    MoistureReading moisture;
    int32_t light_mv = 0;
    LightGateOutput light;
    WateringState watering = WateringState::kIdle;
    bool pump_on = false;
    bool air_pump_on = false;
    int32_t pending_water_ml = 0;
    bool tank_empty = false;
    bool moisture_fault = false;
    bool light_sensor_fault = false;
};

struct SimSnapshot {
    uint32_t speed = 1;
    int32_t tank_ml = 0;
    int32_t soil_mv = 0;
    LightOverride light_override = LightOverride::kAuto;
    SimFault fault = SimFault::kNone;
};

// Returns the JSON length, or 0 if the buffer is too small.
size_t write_status_json(const StatusSnapshot& status, char* out, size_t cap);
size_t write_config_json(const Config& config, char* out, size_t cap);
size_t write_sim_json(const SimSnapshot& sim, char* out, size_t cap);

enum class FieldErrorReason { kUnknownKey, kNotAnInteger, kOutOfRange, kInvalidValue };

struct FieldError {
    char key[32] = {};
    FieldErrorReason reason = FieldErrorReason::kUnknownKey;
    int32_t min_value = 0;  // kOutOfRange
    int32_t max_value = 0;
};

constexpr size_t kMaxFieldErrors = 8;

struct PatchResult {
    int http_status = 200;  // 200, 400 (invalid), 409 (wrong mode)
    bool invalid_json = false;
    std::array<FieldError, kMaxFieldErrors> errors{};
    size_t error_count = 0;
};

// PUT /api/v1/config: partial object of config keys. All-or-nothing: on any error the
// config stays unchanged and http_status is 400.
PatchResult patch_config_json(const char* body, size_t len, Config* config);
size_t write_config_patch_response(const PatchResult& result, char* out, size_t cap);

constexpr size_t kMaxSimCommands = 8;

struct SimPatch {
    PatchResult result;
    std::array<SimCommand, kMaxSimCommands> commands{};
    size_t command_count = 0;
};

// PUT /api/v1/sim: optional speed, tank_ml, tank_empty, soil_mv, light_override, fault,
// button. Only in sim mode (else 409). All-or-nothing like the config.
SimPatch patch_sim_json(const char* body, size_t len, OperatingMode mode);
size_t write_sim_patch_response(const SimPatch& patch, char* out, size_t cap);

}  // namespace autopot
