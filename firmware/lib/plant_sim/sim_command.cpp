#include "sim_command.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace autopot {

const char* const kSimCommandHelp =
    "speed <1..3600> | tank <ml>|empty|full | soil <mv> | light auto|bright|dark | "
    "fault none|moisture|light_sat|light_open | button | status | help";

namespace {

constexpr size_t kMaxLine = 64;
constexpr size_t kMaxTokens = 3;

bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// Splits a copy of `line` into at most kMaxTokens words; returns the count, or
// kMaxTokens + 1 if there are too many.
size_t tokenize(const char* line, char (&buffer)[kMaxLine], const char* (&tokens)[kMaxTokens]) {
    std::strncpy(buffer, line, kMaxLine - 1);
    buffer[kMaxLine - 1] = '\0';
    size_t count = 0;
    char* p = buffer;
    while (*p != '\0') {
        while (is_space(*p)) {
            *p++ = '\0';
        }
        if (*p == '\0') {
            break;
        }
        if (count == kMaxTokens) {
            return kMaxTokens + 1;
        }
        tokens[count++] = p;
        while (*p != '\0' && !is_space(*p)) {
            ++p;
        }
    }
    return count;
}

bool parse_int(const char* text, int32_t min_value, int32_t max_value, int32_t* out) {
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    if (end == text || *end != '\0' || value < min_value || value > max_value) {
        return false;
    }
    *out = static_cast<int32_t>(value);
    return true;
}

bool eq(const char* a, const char* b) {
    return std::strcmp(a, b) == 0;
}

SimCommand make(SimCommandKind kind, int32_t value = 0) {
    return SimCommand{kind, value};
}

}  // namespace

SimCommand parse_sim_command(const char* line) {
    char buffer[kMaxLine];
    const char* tokens[kMaxTokens] = {nullptr, nullptr, nullptr};
    const size_t count = tokenize(line, buffer, tokens);
    if (count == 0 || count > 2) {
        return {};
    }
    const char* cmd = tokens[0];
    const char* arg = count == 2 ? tokens[1] : nullptr;
    int32_t value = 0;

    if (arg == nullptr) {
        if (eq(cmd, "button")) {
            return make(SimCommandKind::kButton);
        }
        if (eq(cmd, "status")) {
            return make(SimCommandKind::kStatus);
        }
        if (eq(cmd, "help")) {
            return make(SimCommandKind::kHelp);
        }
        return {};
    }
    if (eq(cmd, "speed") && parse_int(arg, 1, kSimMaxSpeed, &value)) {
        return make(SimCommandKind::kSpeed, value);
    }
    if (eq(cmd, "tank")) {
        if (eq(arg, "empty")) {
            return make(SimCommandKind::kTankMl, 0);
        }
        if (eq(arg, "full")) {
            return make(SimCommandKind::kTankMl, kSimTankFullMl);
        }
        if (parse_int(arg, 0, 5000, &value)) {
            return make(SimCommandKind::kTankMl, value);
        }
    }
    if (eq(cmd, "soil") && parse_int(arg, 0, 3300, &value)) {
        return make(SimCommandKind::kSoilMv, value);
    }
    if (eq(cmd, "light")) {
        if (eq(arg, "auto")) {
            return make(SimCommandKind::kLight, static_cast<int32_t>(LightOverride::kAuto));
        }
        if (eq(arg, "bright")) {
            return make(SimCommandKind::kLight, static_cast<int32_t>(LightOverride::kBright));
        }
        if (eq(arg, "dark")) {
            return make(SimCommandKind::kLight, static_cast<int32_t>(LightOverride::kDark));
        }
    }
    if (eq(cmd, "fault")) {
        if (eq(arg, "none")) {
            return make(SimCommandKind::kFault, static_cast<int32_t>(SimFault::kNone));
        }
        if (eq(arg, "moisture")) {
            return make(SimCommandKind::kFault, static_cast<int32_t>(SimFault::kMoisture));
        }
        if (eq(arg, "light_sat")) {
            return make(SimCommandKind::kFault, static_cast<int32_t>(SimFault::kLightSaturated));
        }
        if (eq(arg, "light_open")) {
            return make(SimCommandKind::kFault, static_cast<int32_t>(SimFault::kLightOpen));
        }
    }
    return {};
}

void apply_sim_command(const SimCommand& command, PlantModel& model, AcceleratedClock& clock,
                       uint64_t real_ms, bool* button) {
    switch (command.kind) {
        case SimCommandKind::kSpeed:
            clock.set_factor(static_cast<uint32_t>(command.value), real_ms);
            break;
        case SimCommandKind::kTankMl:
            model.set_tank_ml(command.value);
            break;
        case SimCommandKind::kSoilMv:
            model.set_soil_mv(command.value);
            break;
        case SimCommandKind::kLight:
            model.set_light_override(static_cast<LightOverride>(command.value));
            break;
        case SimCommandKind::kFault: {
            const auto fault = static_cast<SimFault>(command.value);
            model.set_moisture_unplugged(fault == SimFault::kMoisture);
            model.set_light_fault(fault == SimFault::kLightSaturated ? SimLightFault::kSaturated
                                  : fault == SimFault::kLightOpen    ? SimLightFault::kOpen
                                                                     : SimLightFault::kNone);
            break;
        }
        case SimCommandKind::kButton:
            if (button != nullptr) {
                *button = true;
            }
            break;
        case SimCommandKind::kStatus:
        case SimCommandKind::kHelp:
        case SimCommandKind::kInvalid:
            break;
    }
}

}  // namespace autopot
