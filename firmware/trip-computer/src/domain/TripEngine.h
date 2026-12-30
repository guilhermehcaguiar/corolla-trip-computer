#pragma once

#include <cstdint>

#include "domain/CalibrationConfig.h"

namespace corolla {
namespace domain {

// Integrates distance and running time. Doubles keep small increments from being
// lost on long trips.
class TripEngine {
public:
    explicit TripEngine(const SpeedCalibration& calibration) : calibration_(calibration) {}

    // Returns the distance added, in km.
    double update(uint32_t deltaPulses, uint32_t deltaMs, bool running) {
        if (running) {
            elapsedMs_ += deltaMs;
        }
        if (!calibration_.isValid()) {
            return 0.0;
        }
        const double deltaKm = static_cast<double>(deltaPulses) / calibration_.pulsesPerKm;
        distanceKm_ += deltaKm;
        return deltaKm;
    }

    void restore(double distanceKm, uint64_t elapsedMs) {
        distanceKm_ = distanceKm;
        elapsedMs_ = elapsedMs;
    }
    void reset() { restore(0.0, 0U); }

    double distanceKm() const { return distanceKm_; }
    uint64_t elapsedMs() const { return elapsedMs_; }
    float averageSpeedKph() const {
        return elapsedMs_ == 0U ? 0.0F
                                : static_cast<float>(distanceKm_ * 3600000.0 /
                                                     static_cast<double>(elapsedMs_));
    }

private:
    SpeedCalibration calibration_;
    double distanceKm_ = 0.0;
    uint64_t elapsedMs_ = 0U;
};

}  // namespace domain
}  // namespace corolla
