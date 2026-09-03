#pragma once

#include <cstdint>

namespace corolla {

// VehicleState is the raw measured snapshot of the vehicle.
// Units are encoded in the field names per CODING_STANDARDS.
struct VehicleState {
    uint32_t rpm = 0U;
    float speedKph = 0.0F;
    float injectorPulseMs = 0.0F;
    // TODO(open_question): confirm whether injector duty is a ratio 0..1 or percent.
    float injectorDuty = 0.0F;
    float fuelLiters = 0.0F;
    float fuelPercent = 0.0F;
    bool illuminationOn = false;
    uint64_t timestampUs = 0ULL;
};

}  // namespace corolla