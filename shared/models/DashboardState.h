#pragma once

#include "models/SystemState.h"
#include "models/TripState.h"
#include "models/VehicleState.h"

namespace corolla {

// DashboardState is one consistent snapshot consumed by the UI/storage layers.
struct DashboardState {
    VehicleState vehicle;
    TripState trip;
    SystemState system;
};

}  // namespace corolla