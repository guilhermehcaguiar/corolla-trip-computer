#pragma once

#include <cmath>

#include "domain/ConsumptionEngine.h"

namespace corolla {
namespace domain {

// Range = usable liters x recent average consumption. The recent average fades
// exponentially with distance, so it follows the current driving style.
class RangeEngine {
public:
    // TODO(open_question): recent window and unusable reserve are bench choices.
    explicit RangeEngine(float windowKm = 10.0F, float unusableLiters = 0.0F)
        : windowKm_(windowKm), unusableLiters_(unusableLiters) {}

    void update(double deltaKm, double deltaLiters) {
        const double keep = std::exp(-deltaKm / windowKm_);
        recentKm_ = recentKm_ * keep + deltaKm;
        recentLiters_ = recentLiters_ * keep + deltaLiters;
    }

    void restore(double recentKm, double recentLiters) {
        recentKm_ = recentKm;
        recentLiters_ = recentLiters;
    }
    double recentKm() const { return recentKm_; }
    double recentLiters() const { return recentLiters_; }

    bool estimateKm(float fuelLiters, float& out) const {
        if (recentKm_ < ConsumptionEngine::kMinAverageKm || recentLiters_ <= 0.0 ||
            !std::isfinite(fuelLiters)) {
            return false;
        }
        const float usable = std::fmax(0.0F, fuelLiters - unusableLiters_);
        const float recentKmL =
            std::fmin(kMaxConsumptionKmL, static_cast<float>(recentKm_ / recentLiters_));
        out = usable * recentKmL;
        return true;
    }

private:
    float windowKm_;
    float unusableLiters_;
    double recentKm_ = 0.0;
    double recentLiters_ = 0.0;
};

}  // namespace domain
}  // namespace corolla
