#include <unity.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "api.h"
#include "config.h"
#include "history.h"
#include "json_flat.h"

using autopot::JsonValue;
using autopot::JsonValueKind;
using autopot::PatchResult;
using autopot::SimPatch;
using autopot::SimSnapshot;
using autopot::StatusSnapshot;

namespace {

// Fixtures are shared with the app tests: <repo>/tests/api/. Works from any test cwd.
std::string read_fixture(const char* name) {
    const char* prefixes[] = {"../tests/api/", "../../tests/api/", "tests/api/",
                              "../../../tests/api/"};
    for (const char* prefix : prefixes) {
        std::ifstream file(std::string(prefix) + name);
        if (file) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            return buffer.str();
        }
    }
    TEST_FAIL_MESSAGE(name);
    return {};
}

// Removes whitespace outside of JSON strings so pretty fixtures compare with compact output.
std::string compact(const std::string& json) {
    std::string out;
    bool in_string = false;
    bool escaped = false;
    for (const char c : json) {
        if (in_string) {
            out += c;
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                in_string = false;
            }
        } else if (c == '"') {
            in_string = true;
            out += c;
        } else if (c != ' ' && c != '\n' && c != '\r' && c != '\t') {
            out += c;
        }
    }
    return out;
}

StatusSnapshot status_example() {
    StatusSnapshot s;
    s.firmware_version = "84b084e";
    s.mode = autopot::OperatingMode::kSim;
    s.uptime_s = 3600;
    s.clock_minutes = 1215;
    s.status = autopot::SystemStatus::kNormal;
    s.has_moisture = true;
    s.moisture.status = autopot::SensorStatus::kOk;
    s.moisture.median_mv = 2100;
    s.moisture.percent = 36;
    s.moisture.calibration_valid = true;
    s.light_mv = 2200;
    s.light.state = autopot::GateState::kBright;
    s.light.fault = autopot::LightFault::kNone;
    s.watering = autopot::WateringState::kIdle;
    s.pump_on = false;
    s.air_pump_on = true;
    s.pending_water_ml = 50;
    s.tank_empty = false;
    s.moisture_fault = false;
    s.light_sensor_fault = false;
    return s;
}

SimSnapshot sim_example() {
    SimSnapshot s;
    s.speed = 60;
    s.tank_ml = 1600;
    s.soil_mv = 2100;
    s.light_override = autopot::LightOverride::kAuto;
    s.fault = autopot::SimFault::kNone;
    return s;
}

char g_buf[2048];

std::string status_json(const StatusSnapshot& s) {
    const size_t len = autopot::write_status_json(s, g_buf, sizeof(g_buf));
    TEST_ASSERT_TRUE(len > 0);
    return std::string(g_buf, len);
}

}  // namespace

void setUp() {}
void tearDown() {}

// --- flat JSON parser ---------------------------------------------------------

struct Collected {
    int count = 0;
    std::string keys;
    int64_t last_int = 0;
    bool last_bool = false;
    std::string last_str;
    JsonValueKind last_kind = JsonValueKind::kNull;
};

void collect(const char* key, const JsonValue& value, void* ctx) {
    auto* c = static_cast<Collected*>(ctx);
    ++c->count;
    c->keys += key;
    c->keys += ',';
    c->last_kind = value.kind;
    c->last_int = value.integer;
    c->last_bool = value.boolean;
    c->last_str = value.str;
}

void test_api_flat_json_parses_all_value_kinds() {
    const char* body = R"( { "a": -42 , "b":true, "c" : "x\"y", "d": null, "e": 1.5 } )";
    Collected c;
    TEST_ASSERT_TRUE(autopot::parse_flat_json(body, std::strlen(body), &collect, &c));
    TEST_ASSERT_EQUAL(5, c.count);
    TEST_ASSERT_EQUAL_STRING("a,b,c,d,e,", c.keys.c_str());
    TEST_ASSERT_EQUAL(JsonValueKind::kNumber, c.last_kind);
}

void test_api_flat_json_values() {
    Collected c;
    const char* body = R"({"n": -42})";
    autopot::parse_flat_json(body, std::strlen(body), &collect, &c);
    TEST_ASSERT_EQUAL(JsonValueKind::kInteger, c.last_kind);
    TEST_ASSERT_EQUAL_INT64(-42, c.last_int);
    const char* s = R"({"s": "dark\\x"})";
    autopot::parse_flat_json(s, std::strlen(s), &collect, &c);
    TEST_ASSERT_EQUAL(JsonValueKind::kString, c.last_kind);
    TEST_ASSERT_EQUAL_STRING("dark\\x", c.last_str.c_str());
    const char* b = R"({"b": false})";
    autopot::parse_flat_json(b, std::strlen(b), &collect, &c);
    TEST_ASSERT_EQUAL(JsonValueKind::kBool, c.last_kind);
    TEST_ASSERT_FALSE(c.last_bool);
}

void test_api_flat_json_rejects_invalid_and_nested() {
    const char* bad[] = {"",
                         "[]",
                         "{",
                         "{\"a\":}",
                         "{\"a\":1,}",
                         "{\"a\" 1}",
                         "{\"a\":{\"b\":1}}",
                         "{\"a\":[1]}",
                         "{\"a\":1} x",
                         "{\"a\":tru}",
                         "{a:1}"};
    for (const char* body : bad) {
        Collected c;
        TEST_ASSERT_FALSE_MESSAGE(autopot::parse_flat_json(body, std::strlen(body), &collect, &c),
                                  body);
    }
    Collected empty;
    TEST_ASSERT_TRUE(autopot::parse_flat_json("{}", 2, &collect, &empty));
    TEST_ASSERT_EQUAL(0, empty.count);
}

// --- status -------------------------------------------------------------------

void test_api_status_matches_fixture() {
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("status.json")).c_str(),
                             status_json(status_example()).c_str());
}

void test_api_status_without_valid_calibration_has_null_percent() {
    StatusSnapshot s = status_example();
    s.moisture.calibration_valid = false;
    TEST_ASSERT_NOT_NULL(std::strstr(status_json(s).c_str(), "\"moisture_pct\":null"));
    s.has_moisture = false;
    const std::string json = status_json(s);
    TEST_ASSERT_NOT_NULL(std::strstr(json.c_str(), "\"moisture_mv\":null"));
    TEST_ASSERT_NOT_NULL(std::strstr(json.c_str(), "\"moisture_status\":null"));
}

void test_api_status_reports_tank_empty_and_faults() {
    StatusSnapshot s = status_example();
    s.status = autopot::SystemStatus::kTankEmpty;
    s.tank_empty = true;
    s.light.fault = autopot::LightFault::kSaturated;
    s.light.state = autopot::GateState::kFailsafe;
    const std::string json = status_json(s);
    TEST_ASSERT_NOT_NULL(std::strstr(json.c_str(), "\"status\":\"tank_empty\""));
    TEST_ASSERT_NOT_NULL(std::strstr(json.c_str(), "\"tank_empty\":true"));
    TEST_ASSERT_NOT_NULL(std::strstr(json.c_str(), "\"light_fault\":\"saturated\""));
    TEST_ASSERT_NOT_NULL(std::strstr(json.c_str(), "\"light_gate\":\"failsafe\""));
}

void test_api_status_overflow_returns_zero() {
    char small[16];
    TEST_ASSERT_EQUAL(0, autopot::write_status_json(status_example(), small, sizeof(small)));
}

// --- config -------------------------------------------------------------------

void test_api_config_matches_fixture() {
    const size_t len = autopot::write_config_json(autopot::default_config(), g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("config.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_config_round_trip() {
    autopot::Config changed = autopot::default_config();
    changed.portion_ml = 80;
    changed.op_mode = 1;
    changed.fs_win_start = 1380;
    const size_t len = autopot::write_config_json(changed, g_buf, sizeof(g_buf));
    autopot::Config parsed = autopot::default_config();
    const PatchResult r = autopot::patch_config_json(g_buf, len, &parsed);
    TEST_ASSERT_EQUAL(200, r.http_status);
    TEST_ASSERT_EQUAL_MEMORY(&changed, &parsed, sizeof(autopot::Config));
}

void test_api_config_partial_put_changes_only_given_keys() {
    autopot::Config config = autopot::default_config();
    const char* body = R"({"portion_ml": 70, "cycle_s": 3600})";
    const PatchResult r = autopot::patch_config_json(body, std::strlen(body), &config);
    TEST_ASSERT_EQUAL(200, r.http_status);
    TEST_ASSERT_EQUAL_INT32(70, config.portion_ml);
    TEST_ASSERT_EQUAL_INT32(3600, config.cycle_s);
    TEST_ASSERT_EQUAL_INT32(autopot::default_config().settle_s, config.settle_s);
    const size_t len = autopot::write_config_patch_response(r, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("config_put_ok_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_config_invalid_put_lists_fields_and_changes_nothing() {
    autopot::Config config = autopot::default_config();
    const std::string body = read_fixture("config_put_invalid_request.json");
    const PatchResult r = autopot::patch_config_json(body.c_str(), body.size(), &config);
    TEST_ASSERT_EQUAL(400, r.http_status);
    TEST_ASSERT_EQUAL_MEMORY(&autopot::default_config(), &config, sizeof(autopot::Config));
    const size_t len = autopot::write_config_patch_response(r, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("config_put_invalid_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_config_value_outside_int32_is_out_of_range() {
    autopot::Config config = autopot::default_config();
    const char* body = R"({"cycle_s": 99999999999})";
    const PatchResult r = autopot::patch_config_json(body, std::strlen(body), &config);
    TEST_ASSERT_EQUAL(400, r.http_status);
    TEST_ASSERT_EQUAL(autopot::FieldErrorReason::kOutOfRange, r.errors[0].reason);
}

void test_api_config_invalid_json_is_400() {
    autopot::Config config = autopot::default_config();
    const PatchResult r = autopot::patch_config_json("{oops", 5, &config);
    TEST_ASSERT_EQUAL(400, r.http_status);
    TEST_ASSERT_TRUE(r.invalid_json);
    const size_t len = autopot::write_config_patch_response(r, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"invalid_json\"}", std::string(g_buf, len).c_str());
}

// --- secrets ------------------------------------------------------------------

void test_api_no_response_contains_secret_fields() {
    std::string all = status_json(status_example());
    size_t len = autopot::write_config_json(autopot::default_config(), g_buf, sizeof(g_buf));
    all += std::string(g_buf, len);
    len = autopot::write_sim_json(sim_example(), g_buf, sizeof(g_buf));
    all += std::string(g_buf, len);
    const char* forbidden[] = {"token", "password", "pass", "pop", "secret", "ssid", "chat"};
    for (const char* word : forbidden) {
        TEST_ASSERT_NULL_MESSAGE(std::strstr(all.c_str(), word), word);
    }
}

// --- sim ----------------------------------------------------------------------

void test_api_sim_matches_fixture() {
    const size_t len = autopot::write_sim_json(sim_example(), g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("sim.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_sim_put_is_rejected_in_real_mode() {
    const std::string body = read_fixture("sim_put_request.json");
    const SimPatch p =
        autopot::patch_sim_json(body.c_str(), body.size(), autopot::OperatingMode::kReal);
    TEST_ASSERT_EQUAL(409, p.result.http_status);
    TEST_ASSERT_EQUAL(0, p.command_count);
    const size_t len = autopot::write_sim_patch_response(p, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("sim_put_real_mode_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_sim_put_maps_to_commands() {
    const std::string body = read_fixture("sim_put_request.json");
    const SimPatch p =
        autopot::patch_sim_json(body.c_str(), body.size(), autopot::OperatingMode::kSim);
    TEST_ASSERT_EQUAL(200, p.result.http_status);
    TEST_ASSERT_EQUAL(6, p.command_count);
    TEST_ASSERT_EQUAL(autopot::SimCommandKind::kSpeed, p.commands[0].kind);
    TEST_ASSERT_EQUAL_INT32(600, p.commands[0].value);
    TEST_ASSERT_EQUAL(autopot::SimCommandKind::kTankMl, p.commands[1].kind);
    TEST_ASSERT_EQUAL_INT32(0, p.commands[1].value);
    TEST_ASSERT_EQUAL(autopot::SimCommandKind::kLight, p.commands[2].kind);
    TEST_ASSERT_EQUAL_INT32(static_cast<int32_t>(autopot::LightOverride::kDark),
                            p.commands[2].value);
    TEST_ASSERT_EQUAL(autopot::SimCommandKind::kFault, p.commands[3].kind);
    TEST_ASSERT_EQUAL_INT32(static_cast<int32_t>(autopot::SimFault::kMoisture),
                            p.commands[3].value);
    TEST_ASSERT_EQUAL(autopot::SimCommandKind::kSoilMv, p.commands[4].kind);
    TEST_ASSERT_EQUAL(autopot::SimCommandKind::kButton, p.commands[5].kind);
    const size_t len = autopot::write_sim_patch_response(p, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("sim_put_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_sim_put_tank_empty_false_fills_the_tank() {
    const char* body = R"({"tank_empty": false, "button": false})";
    const SimPatch p =
        autopot::patch_sim_json(body, std::strlen(body), autopot::OperatingMode::kSim);
    TEST_ASSERT_EQUAL(200, p.result.http_status);
    TEST_ASSERT_EQUAL(1, p.command_count);
    TEST_ASSERT_EQUAL_INT32(autopot::kSimTankFullMl, p.commands[0].value);
}

void test_api_sim_put_invalid_lists_fields() {
    const char* body = R"({"speed": 0, "light_override": "blue", "pump": true, "tank_ml": "x"})";
    const SimPatch p =
        autopot::patch_sim_json(body, std::strlen(body), autopot::OperatingMode::kSim);
    TEST_ASSERT_EQUAL(400, p.result.http_status);
    TEST_ASSERT_EQUAL(0, p.command_count);
    const size_t len = autopot::write_sim_patch_response(p, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(
        "{\"error\":\"invalid_sim\",\"fields\":["
        "{\"key\":\"speed\",\"reason\":\"out_of_range\",\"min\":1,\"max\":3600},"
        "{\"key\":\"light_override\",\"reason\":\"invalid_value\"},"
        "{\"key\":\"pump\",\"reason\":\"unknown_key\"},"
        "{\"key\":\"tank_ml\",\"reason\":\"not_an_integer\"}]}",
        std::string(g_buf, len).c_str());
}

// --- schema, calibration, restart (Task 19) -------------------------------------

void test_api_config_schema_matches_fixture() {
    const size_t len = autopot::write_config_schema_json(g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("config_schema.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_calibration_request_parses_point() {
    const std::string body = read_fixture("calibration_request.json");
    autopot::CalibrationPoint point = autopot::CalibrationPoint::kWet;
    const PatchResult r = autopot::parse_calibration_json(body.c_str(), body.size(), &point);
    TEST_ASSERT_EQUAL(200, r.http_status);
    TEST_ASSERT_EQUAL(autopot::CalibrationPoint::kDry, point);
    const char* wet = R"({"point": "wet"})";
    autopot::parse_calibration_json(wet, std::strlen(wet), &point);
    TEST_ASSERT_EQUAL(autopot::CalibrationPoint::kWet, point);
}

void test_api_calibration_request_rejects_bad_input() {
    autopot::CalibrationPoint point;
    const char* bad[] = {R"({"point": "moist"})", R"({})", R"({"point": 1})", R"({"x": "dry"})"};
    for (const char* body : bad) {
        TEST_ASSERT_EQUAL_MESSAGE(
            400, autopot::parse_calibration_json(body, std::strlen(body), &point).http_status,
            body);
    }
    TEST_ASSERT_TRUE(autopot::parse_calibration_json("{oops", 5, &point).invalid_json);
}

namespace {
autopot::MoistureReading reading(int32_t mv,
                                 autopot::SensorStatus status = autopot::SensorStatus::kOk) {
    autopot::MoistureReading r;
    r.status = status;
    r.median_mv = mv;
    return r;
}
}  // namespace

void test_api_calibration_dry_point_is_saved() {
    autopot::Config config = autopot::default_config();
    const autopot::CalibrationOutcome o =
        autopot::apply_calibration(&config, autopot::CalibrationPoint::kDry, reading(2650));
    TEST_ASSERT_EQUAL(200, o.http_status);
    TEST_ASSERT_EQUAL_INT32(2650, config.moist_dry_mv);
    const size_t len = autopot::write_calibration_response(o, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("calibration_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_calibration_wet_point_is_saved() {
    autopot::Config config = autopot::default_config();
    const autopot::CalibrationOutcome o =
        autopot::apply_calibration(&config, autopot::CalibrationPoint::kWet, reading(1350));
    TEST_ASSERT_EQUAL(200, o.http_status);
    TEST_ASSERT_EQUAL_INT32(1350, config.moist_wet_mv);
}

void test_api_calibration_dry_not_above_wet_is_rejected() {
    autopot::Config config = autopot::default_config();  // wet 1200
    const autopot::CalibrationOutcome o =
        autopot::apply_calibration(&config, autopot::CalibrationPoint::kDry, reading(1100));
    TEST_ASSERT_EQUAL(400, o.http_status);
    TEST_ASSERT_EQUAL_INT32(autopot::default_config().moist_dry_mv, config.moist_dry_mv);
    const size_t len = autopot::write_calibration_response(o, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("calibration_invalid_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_calibration_too_small_span_is_rejected() {
    autopot::Config config = autopot::default_config();  // dry 2600
    const autopot::CalibrationOutcome o =
        autopot::apply_calibration(&config, autopot::CalibrationPoint::kWet, reading(2500));
    TEST_ASSERT_EQUAL(400, o.http_status);
    const size_t len = autopot::write_calibration_response(o, g_buf, sizeof(g_buf));
    TEST_ASSERT_NOT_NULL(
        std::strstr(std::string(g_buf, len).c_str(), "\"reason\":\"span_too_small\""));
}

void test_api_calibration_value_outside_config_range_is_rejected() {
    autopot::Config config = autopot::default_config();
    const autopot::CalibrationOutcome o =
        autopot::apply_calibration(&config, autopot::CalibrationPoint::kWet, reading(250));
    TEST_ASSERT_EQUAL(400, o.http_status);
    const size_t len = autopot::write_calibration_response(o, g_buf, sizeof(g_buf));
    TEST_ASSERT_NOT_NULL(
        std::strstr(std::string(g_buf, len).c_str(), "\"reason\":\"out_of_range\""));
}

void test_api_calibration_sensor_fault_is_409() {
    autopot::Config config = autopot::default_config();
    const autopot::CalibrationOutcome o = autopot::apply_calibration(
        &config, autopot::CalibrationPoint::kDry, reading(20, autopot::SensorStatus::kTooLow));
    TEST_ASSERT_EQUAL(409, o.http_status);
    const size_t len = autopot::write_calibration_response(o, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"sensor_fault\",\"measured_mv\":20}",
                             std::string(g_buf, len).c_str());
}

void test_api_calibration_request_error_has_its_own_name() {
    autopot::CalibrationPoint point;
    const char* body = R"({"point": "moist"})";
    const PatchResult r = autopot::parse_calibration_json(body, std::strlen(body), &point);
    const size_t len = autopot::write_calibration_request_error(r, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(
        "{\"error\":\"invalid_calibration\",\"fields\":[{\"key\":\"point\",\"reason\":\"invalid_"
        "value\"}]}",
        std::string(g_buf, len).c_str());
}

void test_api_history_page_matches_fixture() {
    autopot::HistoryRecord r[2] = {};
    r[0].seq = 41;
    r[0].ts = 1794168000;
    r[0].moisture_mv = 2100;
    r[0].light_mv = 2200;
    r[1].seq = 42;
    r[1].ts = 1794168600;
    r[1].moisture_mv = 1935;
    r[1].light_mv = 50;
    r[1].pumped_ml = 50;
    autopot::set_flags(r[1], true, true, false, false, false);
    const size_t len = autopot::write_history_json(r, 2, true, 57, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("history.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

void test_api_empty_history_page() {
    const size_t len = autopot::write_history_json(nullptr, 0, false, 0, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING("{\"records\":[],\"next\":0,\"more\":false,\"newest\":0}",
                             std::string(g_buf, len).c_str());
}

void test_api_history_query_defaults_and_limits() {
    uint32_t since = 99;
    size_t limit = 0;
    autopot::parse_history_query("", &since, &limit);
    TEST_ASSERT_EQUAL_UINT32(0, since);
    TEST_ASSERT_EQUAL(autopot::kHistoryPageMax, limit);
    autopot::parse_history_query("since=41&limit=2", &since, &limit);
    TEST_ASSERT_EQUAL_UINT32(41, since);
    TEST_ASSERT_EQUAL(2, limit);
    autopot::parse_history_query("limit=5000&since=x", &since, &limit);
    TEST_ASSERT_EQUAL_UINT32(0, since);
    TEST_ASSERT_EQUAL(autopot::kHistoryPageMax, limit);
    autopot::parse_history_query("limit=0", &since, &limit);
    TEST_ASSERT_EQUAL(1, limit);
}

void test_api_pump_test_request_parses_volume_and_override() {
    const std::string body = read_fixture("pump_test_request.json");
    autopot::ManualRequest req{};
    const PatchResult r = autopot::parse_pump_test_json(body.c_str(), body.size(), &req);
    TEST_ASSERT_EQUAL(200, r.http_status);
    TEST_ASSERT_EQUAL_INT32(50, req.water_ml);
    TEST_ASSERT_EQUAL_UINT32(0, req.pump_ms);
    TEST_ASSERT_FALSE(req.override_safety);
    const char* ms = R"({"pump_ms": 5000, "override": true})";
    autopot::parse_pump_test_json(ms, std::strlen(ms), &req);
    TEST_ASSERT_EQUAL_UINT32(5000, req.pump_ms);
    TEST_ASSERT_TRUE(req.override_safety);
}

void test_api_pump_test_request_needs_exactly_one_amount() {
    autopot::ManualRequest req{};
    const char* bad[] = {R"({})",
                         R"({"water_ml": 10, "pump_ms": 100})",
                         R"({"water_ml": 0})",
                         R"({"water_ml": 9999})",
                         R"({"pump_ms": 0})",
                         R"({"pump_ms": 600001})",
                         R"({"override": true})",
                         R"({"water_ml": 10, "override": 1})",
                         R"({"water_ml": 10, "x": 1})"};
    for (const char* body : bad) {
        const PatchResult r = autopot::parse_pump_test_json(body, std::strlen(body), &req);
        TEST_ASSERT_EQUAL_MESSAGE(400, r.http_status, body);
    }
}

void test_api_pump_test_responses_match_fixtures() {
    const autopot::ManualOutcome started{autopot::ManualResult::kStarted, 25000, false};
    size_t len = autopot::write_pump_test_response(started, 50, false, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("pump_test_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
    const autopot::ManualOutcome blocked{autopot::ManualResult::kBlockedTankEmpty, 0, false};
    len = autopot::write_pump_test_response(blocked, 50, false, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("pump_test_blocked_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
    TEST_ASSERT_EQUAL(409, autopot::pump_test_http_status(blocked));
    TEST_ASSERT_EQUAL(200, autopot::pump_test_http_status(started));
    const autopot::ManualOutcome busy{autopot::ManualResult::kBusy, 0, false};
    len = autopot::write_pump_test_response(busy, 0, false, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(R"({"error":"busy"})", std::string(g_buf, len).c_str());
    const autopot::ManualOutcome fault{autopot::ManualResult::kBlockedSensorFault, 0, false};
    len = autopot::write_pump_test_response(fault, 0, false, g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(R"({"error":"blocked","reason":"moisture_fault"})",
                             std::string(g_buf, len).c_str());
}

void test_api_ota_responses_match_fixtures() {
    size_t len = autopot::write_ota_done_response("0.22.1", "0.22.0", g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("ota_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
    len = autopot::write_ota_refused_response(autopot::OtaVerdict::kNeedsConfirm, "0.22.0",
                                              "0.21.0", g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("ota_needs_confirm_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
    TEST_ASSERT_EQUAL(409, autopot::ota_http_status(autopot::OtaVerdict::kNeedsConfirm));
    TEST_ASSERT_EQUAL(413, autopot::ota_http_status(autopot::OtaVerdict::kTooLarge));
    TEST_ASSERT_EQUAL(400, autopot::ota_http_status(autopot::OtaVerdict::kEmpty));
    len = autopot::write_ota_refused_response(autopot::OtaVerdict::kTooLarge, "0.22.0", "", g_buf,
                                              sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(R"({"error":"image_too_large"})", std::string(g_buf, len).c_str());
    len = autopot::write_ota_refused_response(autopot::OtaVerdict::kEmpty, "0.22.0", "", g_buf,
                                              sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(R"({"error":"empty_image"})", std::string(g_buf, len).c_str());
}

void test_api_ota_force_flag_from_query() {
    TEST_ASSERT_TRUE(autopot::ota_force_requested("force=1"));
    TEST_ASSERT_TRUE(autopot::ota_force_requested("x=2&force=true"));
    TEST_ASSERT_FALSE(autopot::ota_force_requested("force=0"));
    TEST_ASSERT_FALSE(autopot::ota_force_requested(""));
    TEST_ASSERT_FALSE(autopot::ota_force_requested(nullptr));
    TEST_ASSERT_FALSE(autopot::ota_force_requested("noforce=1"));
}

void test_api_restart_response_matches_fixture() {
    const size_t len = autopot::write_restart_response(g_buf, sizeof(g_buf));
    TEST_ASSERT_EQUAL_STRING(compact(read_fixture("restart_response.json")).c_str(),
                             std::string(g_buf, len).c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_api_flat_json_parses_all_value_kinds);
    RUN_TEST(test_api_flat_json_values);
    RUN_TEST(test_api_flat_json_rejects_invalid_and_nested);
    RUN_TEST(test_api_status_matches_fixture);
    RUN_TEST(test_api_status_without_valid_calibration_has_null_percent);
    RUN_TEST(test_api_status_reports_tank_empty_and_faults);
    RUN_TEST(test_api_status_overflow_returns_zero);
    RUN_TEST(test_api_config_matches_fixture);
    RUN_TEST(test_api_config_round_trip);
    RUN_TEST(test_api_config_partial_put_changes_only_given_keys);
    RUN_TEST(test_api_config_invalid_put_lists_fields_and_changes_nothing);
    RUN_TEST(test_api_config_value_outside_int32_is_out_of_range);
    RUN_TEST(test_api_config_invalid_json_is_400);
    RUN_TEST(test_api_no_response_contains_secret_fields);
    RUN_TEST(test_api_sim_matches_fixture);
    RUN_TEST(test_api_sim_put_is_rejected_in_real_mode);
    RUN_TEST(test_api_sim_put_maps_to_commands);
    RUN_TEST(test_api_sim_put_tank_empty_false_fills_the_tank);
    RUN_TEST(test_api_sim_put_invalid_lists_fields);
    RUN_TEST(test_api_config_schema_matches_fixture);
    RUN_TEST(test_api_calibration_request_parses_point);
    RUN_TEST(test_api_calibration_request_rejects_bad_input);
    RUN_TEST(test_api_calibration_dry_point_is_saved);
    RUN_TEST(test_api_calibration_wet_point_is_saved);
    RUN_TEST(test_api_calibration_dry_not_above_wet_is_rejected);
    RUN_TEST(test_api_calibration_too_small_span_is_rejected);
    RUN_TEST(test_api_calibration_value_outside_config_range_is_rejected);
    RUN_TEST(test_api_calibration_sensor_fault_is_409);
    RUN_TEST(test_api_calibration_request_error_has_its_own_name);
    RUN_TEST(test_api_restart_response_matches_fixture);
    RUN_TEST(test_api_history_page_matches_fixture);
    RUN_TEST(test_api_pump_test_request_parses_volume_and_override);
    RUN_TEST(test_api_pump_test_request_needs_exactly_one_amount);
    RUN_TEST(test_api_pump_test_responses_match_fixtures);
    RUN_TEST(test_api_ota_responses_match_fixtures);
    RUN_TEST(test_api_ota_force_flag_from_query);
    RUN_TEST(test_api_empty_history_page);
    RUN_TEST(test_api_history_query_defaults_and_limits);
    return UNITY_END();
}
