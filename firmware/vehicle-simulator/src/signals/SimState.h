#pragma once

#include <cstdint>

#include "protocols/BenchProfile.h"

namespace corolla {
namespace sim {

// What the simulated vehicle is doing, in physical units.
struct SimState {
    float rpm = 0.0F;
    float speedKph = 0.0F;
    float injectorPulseMs = 0.0F;
    bool illuminationOn = false;
};

// Stimuli registered for the bench: SPD 10 Hz, RPM 20 Hz, INJ 10 Hz / 2 ms.
constexpr SimState kReferenceState{600.0F, 60.0F, 2.0F, false};

constexpr float kMaxRpm = 8000.0F;
constexpr float kMaxSpeedKph = 220.0F;
constexpr float kMaxInjectorPulseMs = 20.0F;

// periodUs == 0 means "hold low".
struct PulseTrain {
    uint32_t periodUs = 0U;
    uint32_t highUs = 0U;
};

// Below this the S3 already reports "no pulses".
constexpr float kMinFrequencyHz = 0.5F;

inline PulseTrain squareWave(float frequencyHz) {
    if (!(frequencyHz >= kMinFrequencyHz)) {
        return {};
    }
    const uint32_t periodUs = static_cast<uint32_t>(1000000.0F / frequencyHz + 0.5F);
    return {periodUs, periodUs / 2U};
}

// A car cannot stop at once: speed drops at most this much, so that only a wire that
// really comes loose looks like one to the S3.
constexpr float kMaxBrakingKphPerS = 30.0F;

inline float limitBraking(float currentKph, float targetKph, uint32_t deltaMs) {
    const float floorKph = currentKph - kMaxBrakingKphPerS * static_cast<float>(deltaMs) / 1000.0F;
    return targetKph > floorKph ? targetKph : floorKph;
}

inline PulseTrain speedTrain(const SimState& state) {
    return squareWave(state.speedKph * static_cast<float>(bench::kPulsesPerKm) / 3600.0F);
}

inline PulseTrain rpmTrain(const SimState& state) {
    return squareWave(state.rpm * static_cast<float>(bench::kPulsesPerRevolution) / 60.0F);
}

inline PulseTrain injectorTrain(const SimState& state) {
    PulseTrain train =
        squareWave(state.rpm * static_cast<float>(bench::kInjectionsPerRevolution) / 60.0F);
    const uint32_t highUs = state.injectorPulseMs > 0.0F
                                ? static_cast<uint32_t>(state.injectorPulseMs * 1000.0F + 0.5F)
                                : 0U;
    if (train.periodUs == 0U || highUs == 0U) {
        return {};
    }
    // Keep a low phase, otherwise the pulses would merge into a constant level.
    const uint32_t maxHighUs = train.periodUs * 9U / 10U;
    train.highUs = highUs < maxHighUs ? highUs : maxHighUs;
    return train;
}

}  // namespace sim
}  // namespace corolla
