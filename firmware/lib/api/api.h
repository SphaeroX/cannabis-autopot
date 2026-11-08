#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "config.h"
#include "history.h"
#include "light_gate.h"
#include "moisture.h"
#include "ota.h"
#include "plant_sim.h"
#include "runtime.h"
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

// --- Task 19: config schema, calibration, restart ---------------------------------

// GET /api/v1/config/schema: key, min, max, default, unit for every config field.
size_t write_config_schema_json(char* out, size_t cap);

enum class CalibrationPoint { kDry, kWet };

// POST /api/v1/calibration body {"point": "dry" | "wet"}.
PatchResult parse_calibration_json(const char* body, size_t len, CalibrationPoint* point);

struct CalibrationOutcome {
    int http_status = 200;  // 200 saved, 400 invalid, 409 sensor fault
    CalibrationPoint point = CalibrationPoint::kDry;
    int32_t measured_mv = 0;
    const char* reason = nullptr;  // dry_not_above_wet | span_too_small | out_of_range
};

// Takes a fresh measurement as the dry or wet point. On success the config is updated
// (caller saves it); otherwise the config is unchanged.
CalibrationOutcome apply_calibration(Config* config, CalibrationPoint point,
                                     const MoistureReading& reading);
// 400 body for a malformed calibration request (invalid_json / invalid_calibration).
size_t write_calibration_request_error(const PatchResult& result, char* out, size_t cap);
size_t write_calibration_response(const CalibrationOutcome& outcome, char* out, size_t cap);

size_t write_restart_response(char* out, size_t cap);

// --- Task 21: manual watering / pump test ------------------------------------------

constexpr int32_t kManualMaxWaterMl = 500;
constexpr uint32_t kManualMaxPumpMs = 600000;  // longer requests are invalid; ≤ this is capped

// POST /api/v1/pump-test: exactly one of water_ml (1..500) or pump_ms (1..600000), optional
// override (bool).
PatchResult parse_pump_test_json(const char* body, size_t len, ManualRequest* request);
int pump_test_http_status(const ManualOutcome& outcome);  // 200 started, 409 otherwise
size_t write_pump_test_response(const ManualOutcome& outcome, int32_t water_ml,
                                bool override_safety, char* out, size_t cap);

// --- Task 22: OTA ----------------------------------------------------------------------

// POST /api/v1/ota?force=1: force is "1" or "true".
bool ota_force_requested(const char* query);
int ota_http_status(OtaVerdict refused);  // 409 needs_confirm, 413 too large, 400 empty
// {"updated":true,"version":..,"previous":..,"restarting":true}
size_t write_ota_done_response(const char* version, const char* previous, char* out, size_t cap);
// {"error":"needs_confirm","current":..,"new":..} | {"error":"image_too_large"} |
// {"error":"empty_image"}
size_t write_ota_refused_response(OtaVerdict refused, const char* current, const char* next,
                                  char* out, size_t cap);

// --- Task 20: history ----------------------------------------------------------------

constexpr size_t kHistoryPageMax = 100;

// GET /api/v1/history?since=<seq>&limit=<n>: since defaults to 0, limit to and at most
// kHistoryPageMax (at least 1). Invalid numbers fall back to the defaults.
void parse_history_query(const char* query, uint32_t* since, size_t* limit);

// {"records":[...],"next":<last seq or since>,"more":bool,"newest":<newest seq on the pot>}
size_t write_history_json(const HistoryRecord* records, size_t count, bool more, uint32_t newest,
                          char* out, size_t cap);

}  // namespace autopot
