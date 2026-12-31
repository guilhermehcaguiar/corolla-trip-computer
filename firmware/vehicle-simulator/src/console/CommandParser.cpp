#include "console/CommandParser.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace corolla {
namespace sim {
namespace {

struct ScenarioEntry {
    const char* name;
    SimScenario scenario;
};
constexpr ScenarioEntry kScenarios[] = {
    {"idle", SimScenario::kIdle},
    {"city", SimScenario::kCity},
    {"highway", SimScenario::kHighway},
    {"acceleration", SimScenario::kAcceleration},
    {"deceleration", SimScenario::kDeceleration},
    {"light", SimScenario::kTrafficLight},
    {"heavy", SimScenario::kTrafficHeavy},
    {"manual", SimScenario::kManual},
};

bool parseNumber(const char* text, float max, float& out) {
    char* end = nullptr;
    const float value = std::strtof(text, &end);
    if (end == text || *end != '\0' || !std::isfinite(value) || value < 0.0F || value > max) {
        return false;
    }
    out = value;
    return true;
}

bool parseOnOff(const char* text, bool& out) {
    if (std::strcmp(text, "on") == 0 || std::strcmp(text, "off") == 0) {
        out = text[1] == 'n';
        return true;
    }
    return false;
}

bool* silencedFlag(ScenarioPlayer& player, const char* signal) {
    if (std::strcmp(signal, "speed") == 0) {
        return &player.silenced().speed;
    }
    if (std::strcmp(signal, "rpm") == 0) {
        return &player.silenced().rpm;
    }
    if (std::strcmp(signal, "inj") == 0) {
        return &player.silenced().injector;
    }
    return nullptr;
}

}  // namespace

const char* scenarioName(SimScenario scenario) {
    for (const ScenarioEntry& entry : kScenarios) {
        if (entry.scenario == scenario) {
            return entry.name;
        }
    }
    return "?";
}

CommandResult runCommand(const char* line, ScenarioPlayer& player, uint32_t nowMs) {
    char name[16] = "";
    char argument[16] = "";
    char extra[2] = "";
    const int count = std::sscanf(line, "%15s %15s %1s", name, argument, extra);
    if (count <= 0) {
        return CommandResult::kIgnored;
    }
    if (count == 1) {
        if (std::strcmp(name, "help") == 0) {
            return CommandResult::kHelp;
        }
        if (std::strcmp(name, "status") == 0) {
            return CommandResult::kStatus;
        }
        if (std::strcmp(name, "ref") == 0) {
            player.edit(nowMs) = kReferenceState;
            player.silenced() = {};
            return CommandResult::kApplied;
        }
        return CommandResult::kError;
    }
    if (count > 2) {
        return CommandResult::kError;
    }

    float number = 0.0F;
    bool flag = false;
    if (std::strcmp(name, "rpm") == 0 && parseNumber(argument, kMaxRpm, number)) {
        player.edit(nowMs).rpm = number;
        return CommandResult::kApplied;
    }
    if (std::strcmp(name, "speed") == 0 && parseNumber(argument, kMaxSpeedKph, number)) {
        player.edit(nowMs).speedKph = number;
        return CommandResult::kApplied;
    }
    if (std::strcmp(name, "inj") == 0 && parseNumber(argument, kMaxInjectorPulseMs, number)) {
        player.edit(nowMs).injectorPulseMs = number;
        return CommandResult::kApplied;
    }
    if (std::strcmp(name, "ill") == 0 && parseOnOff(argument, flag)) {
        player.setIllumination(flag);
        return CommandResult::kApplied;
    }
    if (std::strcmp(name, "cut") == 0 || std::strcmp(name, "restore") == 0) {
        bool* const silenced = silencedFlag(player, argument);
        if (silenced != nullptr) {
            *silenced = name[0] == 'c';
            return CommandResult::kApplied;
        }
    }
    if (std::strcmp(name, "scenario") == 0) {
        for (const ScenarioEntry& entry : kScenarios) {
            if (std::strcmp(argument, entry.name) == 0) {
                player.start(entry.scenario, nowMs);
                return CommandResult::kApplied;
            }
        }
    }
    return CommandResult::kError;
}

}  // namespace sim
}  // namespace corolla
