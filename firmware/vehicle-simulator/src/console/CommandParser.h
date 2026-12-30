#pragma once

#include <cstdint>

#include "scenarios/ScenarioPlayer.h"

namespace corolla {
namespace sim {

enum class CommandResult : uint8_t { kIgnored, kApplied, kStatus, kHelp, kError };

// Parses one console line and applies it to the player. Hardware free.
CommandResult runCommand(const char* line, ScenarioPlayer& player, uint32_t nowMs);

const char* scenarioName(SimScenario scenario);

}  // namespace sim
}  // namespace corolla
