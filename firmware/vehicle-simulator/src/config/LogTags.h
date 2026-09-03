#pragma once

namespace corolla {

// Log tags mandated by CODING_STANDARDS.md. Simulator-only tags are allowed.
namespace LogTag {

constexpr const char* kSystem = "SYS";
constexpr const char* kSpeed = "SPD";
constexpr const char* kRpm = "RPM";
constexpr const char* kInjector = "INJ";
constexpr const char* kFuel = "FUEL";
constexpr const char* kTrip = "TRIP";
constexpr const char* kConsumption = "CONS";
constexpr const char* kRange = "RANGE";
constexpr const char* kUi = "UI";
constexpr const char* kNvs = "NVS";
constexpr const char* kConsole = "CONSOLE";

}  // namespace LogTag
}  // namespace corolla