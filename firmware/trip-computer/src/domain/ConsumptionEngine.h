#pragma once

#include <cstdint>

#include "domain/CalibrationConfig.h"

namespace corolla {
namespace domain {

constexpr float kMaxConsumptionKmL = 99.9F;

// Estimates fuel from injector opening time.
class ConsumptionEngine {
public:
    explicit ConsumptionEngine(const InjectorCalibration& calibration)
        : calibration_(calibration) {}

    // Returns the fuel added, in liters.
    double update(uint32_t deltaPulses, uint64_t deltaHighUs, uint32_t deltaMs) {
        if (!calibration_.isValid() || deltaMs == 0U) {
            return 0.0;
        }
        double openMs = static_cast<double>(deltaHighUs) / 1000.0 -
                        static_cast<double>(calibration_.deadTimeMs) * deltaPulses;
        if (openMs < 0.0) {
            openMs = 0.0;
        }
        const double liters = openMs / 60000.0 * calibration_.flowRateCcMin / 1000.0 *
                              calibration_.injectorCount;
        fuelUsedLiters_ += liters;

        const float flowLph = static_cast<float>(liters * 3600000.0 / deltaMs);
        const float alpha = static_cast<float>(deltaMs) / (kFlowFilterMs + deltaMs);
        flowLph_ += alpha * (flowLph - flowLph_);
        return liters;
    }

    void restore(double fuelUsedLiters) {
        fuelUsedLiters_ = fuelUsedLiters;
        flowLph_ = 0.0F;
    }
    void reset() { restore(0.0); }

    double fuelUsedLiters() const { return fuelUsedLiters_; }
    float flowLph() const { return flowLph_; }

    // Undefined when nearly stopped: the caller shows "--".
    bool instantKmL(float speedKph, float& out) const {
        if (!calibration_.isValid() || !(speedKph >= kMinSpeedKph)) {
            return false;
        }
        const float value =
            flowLph_ > speedKph / kMaxConsumptionKmL ? speedKph / flowLph_ : kMaxConsumptionKmL;
        out = value;
        return true;
    }

    bool averageKmL(double distanceKm, float& out) const {
        if (distanceKm < kMinAverageKm || fuelUsedLiters_ <= 0.0) {
            return false;
        }
        const double value = distanceKm / fuelUsedLiters_;
        out = value > kMaxConsumptionKmL ? kMaxConsumptionKmL : static_cast<float>(value);
        return true;
    }

    static constexpr double kMinAverageKm = 0.1;

private:
    static constexpr float kFlowFilterMs = 1000.0F;
    static constexpr float kMinSpeedKph = 5.0F;

    InjectorCalibration calibration_;
    double fuelUsedLiters_ = 0.0;
    float flowLph_ = 0.0F;
};

}  // namespace domain
}  // namespace corolla
