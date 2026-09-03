#pragma once

#include <array>
#include <cstdint>

namespace corolla {
namespace domain {

// CalibrationConfig is pure domain logic: no ESP-IDF, hardware or storage.
// Every automotive value below is TBD until measured on the real vehicle.
// A freshly built config is intentionally INVALID so that unmeasured values
// can never be used as if they were definitive (AGENTS.md rule 4/5).

struct FuelCalibrationPoint {
    float adcValue = 0.0F;  // TODO(measurement): define ADC units (raw/volts).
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

    bool isValid() const { return flowRateCcMin > 0.0F; }
};

struct FuelCalibration {
    // Fuel level is a non-linear multi-point curve (CALIBRATION.md).
    // TODO(measurement): fill points from physical measurements.
    std::array<FuelCalibrationPoint, 8> points{};
    uint8_t pointCount = 0U;
    // Total tank is confirmed at 50 L; usable liters near reserve is TBD.
    float totalTankLiters = 50.0F;

    bool isValid() const { return pointCount > 0U && totalTankLiters > 0.0F; }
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