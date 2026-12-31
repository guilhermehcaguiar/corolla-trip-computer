#pragma once

#include <cstdint>

namespace corolla {
namespace bench {

// BENCH-ONLY scaling shared by the C3 generator and the S3 consumer, so that both
// sides agree on what a frequency means. NOT vehicle calibration: real values stay
// TBD (docs/CALIBRATION.md). Chosen so that the stimuli registered for the bench
// (SPD 10 Hz, RPM 20 Hz, INJ 10 Hz / 2 ms) read 60 km/h, 600 rpm and 2 ms.
constexpr uint32_t kPulsesPerKm = 600U;
constexpr uint32_t kPulsesPerRevolution = 2U;
constexpr uint32_t kInjectionsPerRevolution = 1U;
constexpr uint32_t kInjectorCount = 4U;
constexpr float kInjectorFlowCcMin = 200.0F;
constexpr float kInjectorDeadTimeMs = 0.0F;
// The injector line rests high and goes low while the injector is open, so a loose wire
// (held low by the S3 pull-down) differs from a fuel cut (resting high).
// TODO(measurement): the vehicle interface must preserve this; confirm the INJ waveform.
constexpr bool kInjectorActiveLow = true;

}  // namespace bench
}  // namespace corolla
