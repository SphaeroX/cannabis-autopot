#include "api.h"

#include <cstdlib>
#include <cstring>

#include "json_flat.h"

namespace autopot {

namespace {

const char* mode_name(OperatingMode mode) {
    return mode == OperatingMode::kReal ? "real" : "sim";
}

const char* status_name(SystemStatus status) {
    switch (status) {
        case SystemStatus::kNormal:
            return "normal";
        case SystemStatus::kWatering:
            return "watering";
        case SystemStatus::kTankEmpty:
            return "tank_empty";
        case SystemStatus::kFault:
            return "fault";
    }
    return "normal";
}

const char* sensor_name(SensorStatus status) {
    switch (status) {
        case SensorStatus::kOk:
            return "ok";
        case SensorStatus::kTooLow:
            return "too_low";
        case SensorStatus::kTooHigh:
            return "too_high";
        case SensorStatus::kReadError:
            return "read_error";
    }
    return "read_error";
}

const char* gate_name(GateState state) {
    switch (state) {
        case GateState::kBright:
            return "bright";
        case GateState::kDark:
            return "dark";
        case GateState::kFailsafe:
            return "failsafe";
    }
    return "bright";
}

const char* light_fault_name(LightFault fault) {
    switch (fault) {
        case LightFault::kNone:
            return "none";
        case LightFault::kNoDayNightChange:
            return "no_day_night_change";
        case LightFault::kSaturated:
            return "saturated";
    }
    return "none";
}

const char* watering_name(WateringState state) {
    switch (state) {
        case WateringState::kIdle:
            return "idle";
        case WateringState::kPumping:
            return "pumping";
        case WateringState::kWaiting:
            return "waiting";
        case WateringState::kCooldown:
            return "cooldown";
    }
    return "idle";
}

const char* override_name(LightOverride value) {
    switch (value) {
        case LightOverride::kAuto:
            return "auto";
        case LightOverride::kBright:
            return "bright";
        case LightOverride::kDark:
            return "dark";
    }
    return "auto";
}

const char* fault_name(SimFault fault) {
    switch (fault) {
        case SimFault::kNone:
            return "none";
        case SimFault::kMoisture:
            return "moisture";
        case SimFault::kLightSaturated:
            return "light_sat";
        case SimFault::kLightOpen:
            return "light_open";
    }
    return "none";
}

const char* reason_name(FieldErrorReason reason) {
    switch (reason) {
        case FieldErrorReason::kUnknownKey:
            return "unknown_key";
        case FieldErrorReason::kNotAnInteger:
            return "not_an_integer";
        case FieldErrorReason::kOutOfRange:
            return "out_of_range";
        case FieldErrorReason::kInvalidValue:
            return "invalid_value";
    }
    return "invalid_value";
}

void add_error(PatchResult& r, const char* key, FieldErrorReason reason, int32_t min_value = 0,
               int32_t max_value = 0) {
    r.http_status = 400;
    if (r.error_count >= kMaxFieldErrors) {
        return;
    }
    FieldError& e = r.errors[r.error_count++];
    std::strncpy(e.key, key, sizeof(e.key) - 1);
    e.key[sizeof(e.key) - 1] = '\0';
    e.reason = reason;
    e.min_value = min_value;
    e.max_value = max_value;
}

// Checks an integer field against [min, max]; returns true and sets *out if valid.
bool take_int(PatchResult& r, const char* key, const JsonValue& v, int32_t min_value,
              int32_t max_value, int32_t* out) {
    if (v.kind != JsonValueKind::kInteger) {
        add_error(r, key, FieldErrorReason::kNotAnInteger);
        return false;
    }
    if (v.integer_overflow || v.integer < min_value || v.integer > max_value) {
        add_error(r, key, FieldErrorReason::kOutOfRange, min_value, max_value);
        return false;
    }
    *out = static_cast<int32_t>(v.integer);
    return true;
}

size_t write_errors(const PatchResult& r, const char* error_name, char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object().string_field("error", error_name).begin_array("fields");
    for (size_t i = 0; i < r.error_count; ++i) {
        const FieldError& e = r.errors[i];
        w.begin_object().string_field("key", e.key).string_field("reason", reason_name(e.reason));
        if (e.reason == FieldErrorReason::kOutOfRange) {
            w.int_field("min", e.min_value).int_field("max", e.max_value);
        }
        w.end_object();
    }
    w.end_array().end_object();
    return w.length();
}

size_t write_simple_error(const char* error_name, char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object().string_field("error", error_name).end_object();
    return w.length();
}

struct ConfigPatchCtx {
    Config candidate;
    PatchResult result;
};

void on_config_pair(const char* key, const JsonValue& value, void* raw) {
    auto* ctx = static_cast<ConfigPatchCtx*>(raw);
    for (const ConfigField& field : config_fields()) {
        if (std::strcmp(field.key, key) == 0) {
            int32_t parsed = 0;
            if (take_int(ctx->result, key, value, field.min_value, field.max_value, &parsed)) {
                ctx->candidate.*field.member = parsed;
            }
            return;
        }
    }
    add_error(ctx->result, key, FieldErrorReason::kUnknownKey);
}

struct SimPatchCtx {
    SimPatch patch;
};

void push(SimPatchCtx* ctx, SimCommandKind kind, int32_t value) {
    if (ctx->patch.command_count < kMaxSimCommands) {
        ctx->patch.commands[ctx->patch.command_count++] = SimCommand{kind, value};
    }
}

bool string_choice(const JsonValue& v, const char* const* names, size_t n, size_t* index) {
    if (v.kind != JsonValueKind::kString || v.str_truncated) {
        return false;
    }
    for (size_t i = 0; i < n; ++i) {
        if (std::strcmp(v.str, names[i]) == 0) {
            *index = i;
            return true;
        }
    }
    return false;
}

void on_sim_pair(const char* key, const JsonValue& value, void* raw) {
    auto* ctx = static_cast<SimPatchCtx*>(raw);
    PatchResult& r = ctx->patch.result;
    int32_t parsed = 0;
    if (std::strcmp(key, "speed") == 0) {
        if (take_int(r, key, value, 1, kSimMaxSpeed, &parsed)) {
            push(ctx, SimCommandKind::kSpeed, parsed);
        }
    } else if (std::strcmp(key, "tank_ml") == 0) {
        if (take_int(r, key, value, 0, 5000, &parsed)) {
            push(ctx, SimCommandKind::kTankMl, parsed);
        }
    } else if (std::strcmp(key, "soil_mv") == 0) {
        if (take_int(r, key, value, 0, 3300, &parsed)) {
            push(ctx, SimCommandKind::kSoilMv, parsed);
        }
    } else if (std::strcmp(key, "tank_empty") == 0) {
        if (value.kind != JsonValueKind::kBool) {
            add_error(r, key, FieldErrorReason::kInvalidValue);
        } else {
            push(ctx, SimCommandKind::kTankMl, value.boolean ? 0 : kSimTankFullMl);
        }
    } else if (std::strcmp(key, "button") == 0) {
        if (value.kind != JsonValueKind::kBool) {
            add_error(r, key, FieldErrorReason::kInvalidValue);
        } else if (value.boolean) {
            push(ctx, SimCommandKind::kButton, 0);
        }
    } else if (std::strcmp(key, "light_override") == 0) {
        static const char* const kNames[] = {"auto", "bright", "dark"};
        static const LightOverride kValues[] = {LightOverride::kAuto, LightOverride::kBright,
                                                LightOverride::kDark};
        size_t i = 0;
        if (string_choice(value, kNames, 3, &i)) {
            push(ctx, SimCommandKind::kLight, static_cast<int32_t>(kValues[i]));
        } else {
            add_error(r, key, FieldErrorReason::kInvalidValue);
        }
    } else if (std::strcmp(key, "fault") == 0) {
        static const char* const kNames[] = {"none", "moisture", "light_sat", "light_open"};
        static const SimFault kValues[] = {SimFault::kNone, SimFault::kMoisture,
                                           SimFault::kLightSaturated, SimFault::kLightOpen};
        size_t i = 0;
        if (string_choice(value, kNames, 4, &i)) {
            push(ctx, SimCommandKind::kFault, static_cast<int32_t>(kValues[i]));
        } else {
            add_error(r, key, FieldErrorReason::kInvalidValue);
        }
    } else {
        add_error(r, key, FieldErrorReason::kUnknownKey);
    }
}

}  // namespace

size_t write_status_json(const StatusSnapshot& s, char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object()
        .int_field("api_version", kApiVersion)
        .string_field("firmware_version", s.firmware_version)
        .string_field("mode", mode_name(s.mode))
        .int_field("uptime_s", s.uptime_s)
        .int_field("clock_minutes", s.clock_minutes)
        .string_field("status", status_name(s.status));
    if (s.has_moisture) {
        w.int_field("moisture_mv", s.moisture.median_mv);
        if (s.moisture.calibration_valid && s.moisture.status == SensorStatus::kOk) {
            w.int_field("moisture_pct", s.moisture.percent);
        } else {
            w.null_field("moisture_pct");
        }
        w.string_field("moisture_status", sensor_name(s.moisture.status));
    } else {
        w.null_field("moisture_mv").null_field("moisture_pct").null_field("moisture_status");
    }
    w.int_field("light_mv", s.light_mv)
        .string_field("light_gate", gate_name(s.light.state))
        .string_field("light_fault", light_fault_name(s.light.fault))
        .string_field("watering_state", watering_name(s.watering))
        .bool_field("pump_on", s.pump_on)
        .bool_field("air_pump_on", s.air_pump_on)
        .int_field("pending_water_ml", s.pending_water_ml)
        .bool_field("tank_empty", s.tank_empty)
        .bool_field("moisture_fault", s.moisture_fault)
        .bool_field("light_sensor_fault", s.light_sensor_fault)
        .end_object();
    return w.length();
}

size_t write_config_json(const Config& config, char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object();
    for (const ConfigField& field : config_fields()) {
        w.int_field(field.key, config.*field.member);
    }
    w.end_object();
    return w.length();
}

size_t write_sim_json(const SimSnapshot& sim, char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object()
        .int_field("speed", sim.speed)
        .int_field("tank_ml", sim.tank_ml)
        .int_field("soil_mv", sim.soil_mv)
        .string_field("light_override", override_name(sim.light_override))
        .string_field("fault", fault_name(sim.fault))
        .end_object();
    return w.length();
}

PatchResult patch_config_json(const char* body, size_t len, Config* config) {
    ConfigPatchCtx ctx;
    ctx.candidate = *config;
    if (!parse_flat_json(body, len, &on_config_pair, &ctx)) {
        PatchResult invalid;
        invalid.http_status = 400;
        invalid.invalid_json = true;
        return invalid;
    }
    if (ctx.result.http_status == 200) {
        *config = ctx.candidate;
    }
    return ctx.result;
}

size_t write_config_patch_response(const PatchResult& result, char* out, size_t cap) {
    if (result.invalid_json) {
        return write_simple_error("invalid_json", out, cap);
    }
    if (result.http_status != 200) {
        return write_errors(result, "invalid_config", out, cap);
    }
    JsonWriter w(out, cap);
    w.begin_object().bool_field("saved", true).bool_field("restart_required", true).end_object();
    return w.length();
}

SimPatch patch_sim_json(const char* body, size_t len, OperatingMode mode) {
    if (mode != OperatingMode::kSim) {
        SimPatch rejected;
        rejected.result.http_status = 409;
        return rejected;
    }
    SimPatchCtx ctx;
    if (!parse_flat_json(body, len, &on_sim_pair, &ctx)) {
        SimPatch invalid;
        invalid.result.http_status = 400;
        invalid.result.invalid_json = true;
        return invalid;
    }
    if (ctx.patch.result.http_status != 200) {
        ctx.patch.command_count = 0;
    }
    return ctx.patch;
}

size_t write_sim_patch_response(const SimPatch& patch, char* out, size_t cap) {
    if (patch.result.http_status == 409) {
        return write_simple_error("not_in_sim_mode", out, cap);
    }
    if (patch.result.invalid_json) {
        return write_simple_error("invalid_json", out, cap);
    }
    if (patch.result.http_status != 200) {
        return write_errors(patch.result, "invalid_sim", out, cap);
    }
    JsonWriter w(out, cap);
    w.begin_object().int_field("accepted", static_cast<int64_t>(patch.command_count)).end_object();
    return w.length();
}

size_t write_config_schema_json(char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object().begin_array("fields");
    for (const ConfigField& field : config_fields()) {
        w.begin_object()
            .string_field("key", field.key)
            .int_field("min", field.min_value)
            .int_field("max", field.max_value)
            .int_field("default", field.default_value)
            .string_field("unit", field.unit)
            .end_object();
    }
    w.end_array().end_object();
    return w.length();
}

namespace {

struct CalibrationCtx {
    PatchResult result;
    bool has_point = false;
    CalibrationPoint point = CalibrationPoint::kDry;
};

void on_calibration_pair(const char* key, const JsonValue& value, void* raw) {
    auto* ctx = static_cast<CalibrationCtx*>(raw);
    if (std::strcmp(key, "point") != 0) {
        add_error(ctx->result, key, FieldErrorReason::kUnknownKey);
        return;
    }
    static const char* const kNames[] = {"dry", "wet"};
    size_t i = 0;
    if (!string_choice(value, kNames, 2, &i)) {
        add_error(ctx->result, key, FieldErrorReason::kInvalidValue);
        return;
    }
    ctx->has_point = true;
    ctx->point = i == 0 ? CalibrationPoint::kDry : CalibrationPoint::kWet;
}

const ConfigField* find_field(const char* key) {
    for (const ConfigField& field : config_fields()) {
        if (std::strcmp(field.key, key) == 0) {
            return &field;
        }
    }
    return nullptr;
}

}  // namespace

PatchResult parse_calibration_json(const char* body, size_t len, CalibrationPoint* point) {
    CalibrationCtx ctx;
    if (!parse_flat_json(body, len, &on_calibration_pair, &ctx)) {
        PatchResult invalid;
        invalid.http_status = 400;
        invalid.invalid_json = true;
        return invalid;
    }
    if (!ctx.has_point && ctx.result.http_status == 200) {
        add_error(ctx.result, "point", FieldErrorReason::kInvalidValue);
    }
    if (ctx.result.http_status == 200) {
        *point = ctx.point;
    }
    return ctx.result;
}

CalibrationOutcome apply_calibration(Config* config, CalibrationPoint point,
                                     const MoistureReading& reading) {
    CalibrationOutcome o;
    o.point = point;
    o.measured_mv = reading.median_mv;
    if (reading.status != SensorStatus::kOk) {
        o.http_status = 409;
        return o;
    }
    const bool dry = point == CalibrationPoint::kDry;
    const ConfigField* field = find_field(dry ? "moist_dry_mv" : "moist_wet_mv");
    if (field == nullptr || reading.median_mv < field->min_value ||
        reading.median_mv > field->max_value) {
        o.http_status = 400;
        o.reason = "out_of_range";
        return o;
    }
    const int32_t new_dry = dry ? reading.median_mv : config->moist_dry_mv;
    const int32_t new_wet = dry ? config->moist_wet_mv : reading.median_mv;
    switch (check_calibration(new_dry, new_wet)) {
        case CalibrationStatus::kOk:
            break;
        case CalibrationStatus::kDryNotAboveWet:
            o.http_status = 400;
            o.reason = "dry_not_above_wet";
            return o;
        case CalibrationStatus::kSpanTooSmall:
            o.http_status = 400;
            o.reason = "span_too_small";
            return o;
    }
    config->moist_dry_mv = new_dry;
    config->moist_wet_mv = new_wet;
    return o;
}

size_t write_calibration_request_error(const PatchResult& result, char* out, size_t cap) {
    if (result.invalid_json) {
        return write_simple_error("invalid_json", out, cap);
    }
    return write_errors(result, "invalid_calibration", out, cap);
}

size_t write_calibration_response(const CalibrationOutcome& o, char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object();
    if (o.http_status == 409) {
        w.string_field("error", "sensor_fault").int_field("measured_mv", o.measured_mv);
    } else if (o.http_status != 200) {
        w.string_field("error", "calibration_invalid")
            .string_field("reason", o.reason)
            .int_field("measured_mv", o.measured_mv);
    } else {
        w.string_field("point", o.point == CalibrationPoint::kDry ? "dry" : "wet")
            .int_field("measured_mv", o.measured_mv)
            .bool_field("saved", true)
            .bool_field("restart_required", true);
    }
    w.end_object();
    return w.length();
}

namespace {

// Value of `key` in a URL query ("a=1&b=2"), copied into buf; false if absent.
bool query_value(const char* query, const char* key, char* buf, size_t cap) {
    const size_t key_len = std::strlen(key);
    const char* p = query;
    while (p != nullptr && *p != '\0') {
        if (std::strncmp(p, key, key_len) == 0 && p[key_len] == '=') {
            const char* v = p + key_len + 1;
            size_t n = 0;
            while (v[n] != '\0' && v[n] != '&' && n + 1 < cap) {
                buf[n] = v[n];
                ++n;
            }
            buf[n] = '\0';
            return true;
        }
        p = std::strchr(p, '&');
        if (p != nullptr) {
            ++p;
        }
    }
    return false;
}

bool parse_uint(const char* text, unsigned long long* out) {
    if (*text == '\0') {
        return false;
    }
    char* end = nullptr;
    const unsigned long long v = std::strtoull(text, &end, 10);
    if (*end != '\0' || text[0] == '-') {
        return false;
    }
    *out = v;
    return true;
}

}  // namespace

void parse_history_query(const char* query, uint32_t* since, size_t* limit) {
    *since = 0;
    *limit = kHistoryPageMax;
    if (query == nullptr) {
        return;
    }
    char buf[24];
    unsigned long long v = 0;
    if (query_value(query, "since", buf, sizeof(buf)) && parse_uint(buf, &v) &&
        v <= 0xFFFFFFFFull) {
        *since = static_cast<uint32_t>(v);
    }
    if (query_value(query, "limit", buf, sizeof(buf)) && parse_uint(buf, &v)) {
        *limit = v < 1 ? 1 : (v > kHistoryPageMax ? kHistoryPageMax : static_cast<size_t>(v));
    }
}

size_t write_history_json(const HistoryRecord* records, size_t count, bool more, uint32_t newest,
                          char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object().begin_array("records");
    for (size_t i = 0; i < count; ++i) {
        const HistoryRecord& r = records[i];
        w.begin_object()
            .int_field("seq", r.seq)
            .int_field("ts", r.ts)
            .int_field("moisture_mv", r.moisture_mv)
            .int_field("light_mv", r.light_mv)
            .int_field("pumped_ml", r.pumped_ml)
            .bool_field("dark", flag_dark(r))
            .bool_field("pump", flag_pump(r))
            .bool_field("tank_empty", flag_tank_empty(r))
            .bool_field("moisture_fault", flag_moisture_fault(r))
            .bool_field("light_fault", flag_light_fault(r))
            .end_object();
    }
    w.end_array()
        .int_field("next", count > 0 ? records[count - 1].seq : 0)
        .bool_field("more", more)
        .int_field("newest", newest)
        .end_object();
    return w.length();
}

namespace {

struct PumpTestCtx {
    PatchResult result;
    ManualRequest request{0, 0, false};
    bool has_water = false;
    bool has_ms = false;
};

void on_pump_test_pair(const char* key, const JsonValue& value, void* raw) {
    auto* ctx = static_cast<PumpTestCtx*>(raw);
    int32_t parsed = 0;
    if (std::strcmp(key, "water_ml") == 0) {
        if (take_int(ctx->result, key, value, 1, kManualMaxWaterMl, &parsed)) {
            ctx->request.water_ml = parsed;
            ctx->has_water = true;
        }
    } else if (std::strcmp(key, "pump_ms") == 0) {
        if (take_int(ctx->result, key, value, 1, static_cast<int32_t>(kManualMaxPumpMs), &parsed)) {
            ctx->request.pump_ms = static_cast<uint32_t>(parsed);
            ctx->has_ms = true;
        }
    } else if (std::strcmp(key, "override") == 0) {
        if (value.kind != JsonValueKind::kBool) {
            add_error(ctx->result, key, FieldErrorReason::kInvalidValue);
        } else {
            ctx->request.override_safety = value.boolean;
        }
    } else {
        add_error(ctx->result, key, FieldErrorReason::kUnknownKey);
    }
}

}  // namespace

PatchResult parse_pump_test_json(const char* body, size_t len, ManualRequest* request) {
    PumpTestCtx ctx;
    if (!parse_flat_json(body, len, &on_pump_test_pair, &ctx)) {
        PatchResult invalid;
        invalid.http_status = 400;
        invalid.invalid_json = true;
        return invalid;
    }
    if (ctx.result.http_status == 200 && ctx.has_water == ctx.has_ms) {
        add_error(ctx.result, ctx.has_water ? "pump_ms" : "water_ml",
                  FieldErrorReason::kInvalidValue);  // exactly one amount is required
    }
    if (ctx.result.http_status == 200) {
        *request = ctx.request;
    }
    return ctx.result;
}

int pump_test_http_status(const ManualOutcome& outcome) {
    return outcome.result == ManualResult::kStarted ? 200 : 409;
}

size_t write_pump_test_response(const ManualOutcome& outcome, int32_t water_ml,
                                bool override_safety, char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object();
    switch (outcome.result) {
        case ManualResult::kStarted:
            w.bool_field("started", true)
                .int_field("run_ms", outcome.run_ms)
                .int_field("water_ml", water_ml)
                .bool_field("clamped", outcome.clamped)
                .bool_field("override", override_safety);
            break;
        case ManualResult::kBlockedTankEmpty:
            w.string_field("error", "blocked").string_field("reason", "tank_empty");
            break;
        case ManualResult::kBlockedSensorFault:
            w.string_field("error", "blocked").string_field("reason", "moisture_fault");
            break;
        case ManualResult::kBusy:
            w.string_field("error", "busy");
            break;
    }
    w.end_object();
    return w.length();
}

size_t write_restart_response(char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object().bool_field("restarting", true).end_object();
    return w.length();
}

bool ota_force_requested(const char* query) {
    char buf[8];
    if (query == nullptr || !query_value(query, "force", buf, sizeof(buf))) {
        return false;
    }
    return std::strcmp(buf, "1") == 0 || std::strcmp(buf, "true") == 0;
}

int ota_http_status(OtaVerdict refused) {
    switch (refused) {
        case OtaVerdict::kTooLarge:
            return 413;
        case OtaVerdict::kEmpty:
            return 400;
        default:
            return 409;
    }
}

size_t write_ota_done_response(const char* version, const char* previous, char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object()
        .bool_field("updated", true)
        .string_field("version", version)
        .string_field("previous", previous)
        .bool_field("restarting", true)
        .end_object();
    return w.length();
}

size_t write_ota_refused_response(OtaVerdict refused, const char* current, const char* next,
                                  char* out, size_t cap) {
    JsonWriter w(out, cap);
    w.begin_object();
    switch (refused) {
        case OtaVerdict::kTooLarge:
            w.string_field("error", "image_too_large");
            break;
        case OtaVerdict::kEmpty:
            w.string_field("error", "empty_image");
            break;
        default:
            w.string_field("error", "needs_confirm")
                .string_field("current", current)
                .string_field("new", next);
            break;
    }
    w.end_object();
    return w.length();
}

}  // namespace autopot
