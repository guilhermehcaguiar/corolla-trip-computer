#pragma once

#include "domain/CalibrationConfig.h"
#include "models/SignalStatus.h"

namespace corolla {
namespace domain {

struct FuelLevel {
    float liters = 0.0F;
    SignalStatus status = SignalStatus::kNoSignal;
};

// Past the empty end the tank reads 0: only a running engine can prove that wrong
// (SignalSupervisor). Past the full end by more than the margin it is a fault.
inline FuelLevel interpolateFuel(const FuelCalibration& curve, float volts) {
    if (!curve.isValid() || !std::isfinite(volts)) {
        return {};
    }
    const FuelCalibrationPoint& first = curve.points[0];
    const FuelCalibrationPoint& last = curve.points[curve.pointCount - 1U];
    const bool rising = last.liters > first.liters;
    const float pastFull = rising ? volts - last.adcValue : first.adcValue - volts;
    if (pastFull > curve.fullMarginVolts) {
        return {0.0F, SignalStatus::kOutOfRange};
    }
    if (volts <= first.adcValue) {
        return {first.liters, SignalStatus::kValid};
    }
    for (uint8_t i = 1U; i < curve.pointCount; ++i) {
        const FuelCalibrationPoint& low = curve.points[i - 1U];
        const FuelCalibrationPoint& high = curve.points[i];
        if (volts <= high.adcValue) {
            const float ratio = (volts - low.adcValue) / (high.adcValue - low.adcValue);
            return {low.liters + ratio * (high.liters - low.liters), SignalStatus::kValid};
        }
    }
    return {last.liters, SignalStatus::kValid};
}

}  // namespace domain
}  // namespace corolla
