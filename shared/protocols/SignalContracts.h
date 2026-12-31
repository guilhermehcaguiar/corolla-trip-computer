#pragma once

#include <cstdint>

namespace corolla {
namespace sim {

// Scenario identifiers shared by the C3 generator and the S3 consumer.
// The serial protocol between C3 and S3 is still an open question
// (see docs/OPEN_QUESTIONS.md) and is not defined here yet.
enum class SimScenario : uint8_t {
    kIdle = 0,
    kCity,
    kHighway,
    kAcceleration,
    kDeceleration,
    kManual,
    kTrafficLight,
    kTrafficHeavy,
};

}  // namespace sim
}  // namespace corolla