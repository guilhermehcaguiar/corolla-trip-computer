#pragma once

#include <cstdint>

namespace corolla {

// Fault taxonomy shared by firmware and simulator.
// Values are categories only; detection thresholds are TBD and never invented.
enum class FaultCode : uint8_t {
    kNone = 0,
    kSpdSignalInvalid,
    kRpmSignalInvalid,
    kInjectorSignalInvalid,
    kFuelSensorOutOfRange,
    kCalibrationInvalid,
    kStorageReadFailure,
    kStorageWriteFailure,
    kBrownoutDetected,
    kInternalError,
};

enum class FaultSeverity : uint8_t {
    kInfo,
    kWarning,
    kCritical,
};

}  // namespace corolla