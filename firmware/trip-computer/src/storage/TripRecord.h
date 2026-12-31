#pragma once

#include <cmath>
#include <cstdint>

namespace corolla {

// Persisted trip. Bump kVersion whenever the layout changes.
struct TripRecord {
    static constexpr uint32_t kVersion = 2U;

    uint32_t version = kVersion;
    uint32_t reserved = 0U;
    uint64_t elapsedMs = 0U;
    double distanceKm = 0.0;
    double fuelUsedLiters = 0.0;
    // Only what was driven with speed and injector both healthy.
    double averageKm = 0.0;
    double averageLiters = 0.0;
    double recentKm = 0.0;
    double recentLiters = 0.0;

    bool isValid() const {
        const auto ok = [](double value) { return std::isfinite(value) && value >= 0.0; };
        return version == kVersion && ok(distanceKm) && ok(fuelUsedLiters) && ok(averageKm) &&
               ok(averageLiters) && ok(recentKm) && ok(recentLiters);
    }
};

}  // namespace corolla
