#pragma once

#include <cstdint>

#include "plant_sim.h"

namespace autopot {

// Serial sim controls (Task 13) until the app exists. One line = one command:
//   speed <1..3600>                       time-lapse factor
//   tank <ml> | tank empty | tank full    tank volume
//   soil <mv>                             set the soil reading
//   light auto | bright | dark            light override
//   fault none | moisture | light_sat | light_open
//   button                                refill button substitute
//   status | help

enum class SimCommandKind {
    kInvalid,
    kSpeed,
    kTankMl,
    kSoilMv,
    kLight,
    kFault,
    kButton,
    kStatus,
    kHelp
};
enum class SimFault { kNone, kMoisture, kLightSaturated, kLightOpen };

constexpr int32_t kSimTankFullMl = 1600;
constexpr int32_t kSimMaxSpeed = 3600;

struct SimCommand {
    SimCommandKind kind = SimCommandKind::kInvalid;
    int32_t value = 0;  // factor, ml, mV, LightOverride or SimFault
};

SimCommand parse_sim_command(const char* line);

// Applies a parsed command. `button` is set for the refill-button substitute; status/help
// are handled by the caller.
void apply_sim_command(const SimCommand& command, PlantModel& model, AcceleratedClock& clock,
                       uint64_t real_ms, bool* button);

extern const char* const kSimCommandHelp;

}  // namespace autopot
