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
};

}  // namespace corolla