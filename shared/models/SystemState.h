#pragma once

#include <cstdint>

#include "models/FaultCode.h"

namespace corolla {

// SystemState captures device health and last detected fault.
// Only the firmware that produced the snapshot writes it.
struct SystemState {
    uint32_t uptimeSeconds = 0U;
    int32_t freeHeapBytes = 0;
    FaultCode lastFault = FaultCode::kNone;
};

}  // namespace corolla