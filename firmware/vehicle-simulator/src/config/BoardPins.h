#pragma once

namespace corolla {
namespace pins {

// Simulator outputs, from hardware/kicad/Corolla_Trip_Computer_PROTO_V1 (sheet 03).
// Each one goes through a 1 k resistor (R2..R5). GPIO2, 8 and 9 are strapping pins
// and stay unused on purpose.
constexpr int kSpeed = 0;
constexpr int kRpm = 1;
constexpr int kInjector = 3;
constexpr int kIllumination = 10;

}  // namespace pins
}  // namespace corolla
