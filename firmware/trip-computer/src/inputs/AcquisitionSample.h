#pragma once

#include <cstdint>

#include "processing/PulseTracker.h"

namespace corolla {

// Raw snapshot handed from acquisition to the application. Totals are cumulative,
// so a skipped snapshot never loses distance or fuel.
struct AcquisitionSample {
    PulseReading speed;
    PulseReading rpm;
    PulseReading injector;
    float fuelVolts = 0.0F;
    bool fuelVoltsValid = false;
    bool fuelWireOpen = false;
    bool illuminationOn = false;
    uint32_t droppedEdges = 0U;
    uint64_t timestampUs = 0U;
};

}  // namespace corolla
