#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace corolla {
namespace domain {

// CalibrationConfig is pure domain logic: no ESP-IDF, hardware or storage.
// Every automotive value below is TBD until measured on the real vehicle.
// A freshly built config is intentionally INVALID so that unmeasured values
// can never be used as if they were definitive (AGENTS.md rule 4/5).

struct FuelCalibrationPoint {
    float adcValue = 0.0F;  // Volts at the ADC pin.
    float liters = 0.0F;
};

struct SpeedCalibration {
    // TODO(measurement): confirm pulses/km on the real vehicle.
    uint32_t pulsesPerKm = 0U;

    bool isValid() const { return pulsesPerKm > 0U; }
};

struct RpmCalibration {
    // TODO(measurement): confirm pulses/revolution on the real vehicle.
    uint32_t pulsesPerRevolution = 0U;

    bool isValid() const { return pulsesPerRevolution > 0U; }
};

struct InjectorCalibration {
    // TODO(measurement): measure flow rate and dead time on the bench.
    float flowRateCcMin = 0.0F;
    float deadTimeMs = 0.0F;
    // Injectors represented by the single monitored one.
    uint32_t injectorCount = 4U;

    bool isValid() const {
        return std::isfinite(flowRateCcMin) && flowRateCcMin > 0.0F &&
               std::isfinite(deadTimeMs) && deadTimeMs >= 0.0F && injectorCount > 0U;
    }
};

struct FuelCalibration {
    // Fuel level is a non-linear multi-point curve (CALIBRATION.md).
    // TODO(measurement): fill points from physical measurements.
    std::array<FuelCalibrationPoint, 8> points{};
    uint8_t pointCount = 0U;
    // Total tank is confirmed at 50 L; usable liters near reserve is TBD.
    float totalTankLiters = 50.0F;
    // How far past the full end still reads as full, instead of a fault.
    float fullMarginVolts = 0.10F;

    // Interpolation needs at least two points, strictly increasing in voltage and
    // monotonic in volume (a real float may rise or fall with the level).
    bool isValid() const {
        if (pointCount < 2U || pointCount > points.size() || !(totalTankLiters > 0.0F)) {
            return false;
        }
        const bool rising = points[pointCount - 1U].liters > points[0].liters;
        for (uint8_t i = 0U; i < pointCount; ++i) {
            const FuelCalibrationPoint& point = points[i];
            if (!std::isfinite(point.adcValue) || !std::isfinite(point.liters) ||
                point.liters < 0.0F || point.liters > totalTankLiters) {
                return false;
            }
            if (i > 0U && (point.adcValue <= points[i - 1U].adcValue ||
                           (rising ? point.liters <= points[i - 1U].liters
                                   : point.liters >= points[i - 1U].liters))) {
                return false;
            }
        }
        return true;
    }
};

struct CalibrationConfig {
    uint32_t version = 1U;
    SpeedCalibration speed;
    RpmCalibration rpm;
    InjectorCalibration injector;
    FuelCalibration fuel;

    bool isValid() const {
        return version > 0U && speed.isValid() && rpm.isValid() &&
               injector.isValid() && fuel.isValid();
    }
};

}  // namespace domain
}  // namespace corolla