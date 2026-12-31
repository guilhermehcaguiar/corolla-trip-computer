#pragma once

#include <cstdint>

#include "models/FaultCode.h"

namespace corolla {

// Inputs whose wire looks disconnected right now.
struct SignalFaults {
    bool speed = false;
    bool rpm = false;
    bool injector = false;
    bool fuel = false;

    bool any() const { return speed || rpm || injector || fuel; }
    // True when something failed that was fine in `before`.
    bool worseThan(const SignalFaults& before) const {
        return (speed && !before.speed) || (rpm && !before.rpm) ||
               (injector && !before.injector) || (fuel && !before.fuel);
    }
};

// SystemState captures device health and last detected fault.
// Only the firmware that produced the snapshot writes it.
struct SystemState {
    uint32_t uptimeSeconds = 0U;
    int32_t freeHeapBytes = 0;
    FaultCode lastFault = FaultCode::kNone;
    SignalFaults faults;
};

}  // namespace corolla