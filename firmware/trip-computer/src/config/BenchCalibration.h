#pragma once

#include "domain/CalibrationConfig.h"
#include "protocols/BenchProfile.h"

namespace corolla {

// BENCH-ONLY calibration for the C3 simulator and the RV1 potentiometer.
// It must never reach the vehicle: the default CalibrationConfig stays invalid
// until real measurements exist, and the UI shows "BANCADA" while this is active.
inline domain::CalibrationConfig makeBenchCalibration() {
    domain::CalibrationConfig config{};
    config.speed.pulsesPerKm = bench::kPulsesPerKm;
    config.rpm.pulsesPerRevolution = bench::kPulsesPerRevolution;
    config.injector.flowRateCcMin = bench::kInjectorFlowCcMin;
    config.injector.deadTimeMs = bench::kInjectorDeadTimeMs;
    config.injector.injectorCount = bench::kInjectorCount;
    // The potentiometer is linear; the middle points only exercise interpolation.
    config.fuel.points[0] = {0.20F, 0.0F};
    config.fuel.points[1] = {0.90F, 12.5F};
    config.fuel.points[2] = {1.60F, 25.0F};
    config.fuel.points[3] = {2.30F, 37.5F};
    config.fuel.points[4] = {3.00F, 50.0F};
    config.fuel.pointCount = 5U;
    config.fuel.fullMarginVolts = 0.35F;  // The potentiometer reaches the 3.3 V rail.
    return config;
}

}  // namespace corolla
