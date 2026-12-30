#pragma once

#include <cstdint>

namespace corolla {

// TripState aggregates computed trip and fuel results.
// Units are encoded in the field names per CODING_STANDARDS.
struct TripState {
    float distanceKm = 0.0F;
    uint32_t elapsedSeconds = 0U;
    float averageSpeedKph = 0.0F;
    float instantConsumptionKmL = 0.0F;
    float averageConsumptionKmL = 0.0F;
    float fuelUsedLiters = 0.0F;
    float estimatedRangeKm = 0.0F;
    // A result is only meaningful when its flag is set; the UI shows "--" otherwise.
    bool instantConsumptionValid = false;
    bool averageConsumptionValid = false;
    bool estimatedRangeValid = false;
};

}  // namespace corolla