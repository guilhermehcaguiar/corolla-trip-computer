#pragma once

#include <cstdint>

#include "models/SignalStatus.h"

namespace corolla {

// VehicleState is the raw measured snapshot of the vehicle.
// Units are encoded in the field names per CODING_STANDARDS.
struct VehicleState {
    uint32_t rpm = 0U;
    float speedKph = 0.0F;
    float injectorPulseMs = 0.0F;
    // Ratio 0..1.
    float injectorDuty = 0.0F;
    float fuelLiters = 0.0F;
    float fuelPercent = 0.0F;
    bool illuminationOn = false;
    uint64_t timestampUs = 0ULL;
    SignalStatus speedStatus = SignalStatus::kNoSignal;
    SignalStatus rpmStatus = SignalStatus::kNoSignal;
    SignalStatus injectorStatus = SignalStatus::kNoSignal;
    SignalStatus fuelStatus = SignalStatus::kNoSignal;
};

}  // namespace corolla