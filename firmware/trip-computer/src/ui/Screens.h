#pragma once

#include "domain/CalibrationConfig.h"
#include "models/DashboardState.h"
#include "ui/UiController.h"

struct u8g2_struct;

namespace corolla {

// Draws one frame into the U8g2 buffer. Same code on the device and in host tests.
// Returns false when some text did not fit in 128x64.
bool renderScreen(u8g2_struct* u8g2, const DashboardState& state, const UiView& view,
                  const domain::CalibrationConfig& calibration);

}  // namespace corolla
