#pragma once

#include <cstdint>

namespace corolla {

// Tells apart "measured zero" from "no information", so that the UI never shows
// a made-up or frozen value.
enum class SignalStatus : uint8_t {
    kNoSignal = 0,  // Nothing received, or it stopped.
    kNoPulses,      // No pulses while the engine runs: stopped car, fuel cut or loose wire.
    kValid,
    kOutOfRange,
};

}  // namespace corolla
