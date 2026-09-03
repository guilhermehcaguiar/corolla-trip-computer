#pragma once

namespace corolla {

// Fundamental unit conversion constants shared by all layers.
// Automotive calibration values (pulses/km, flow rates, etc.) live in
// domain::CalibrationConfig and remain TBD until measured.

constexpr float kMillisecondsPerSecond = 1000.0F;
constexpr float kSecondsPerMinute = 60.0F;
constexpr float kMinutesPerHour = 60.0F;
constexpr float kLitersPerKiloliter = 1000.0F;

}  // namespace corolla