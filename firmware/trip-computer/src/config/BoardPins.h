#pragma once

namespace corolla {
namespace pins {

// Bench wiring, from hardware/kicad/Corolla_Trip_Computer_PROTO_V1 (sheets 02 and 04).
// 3.3 V bench signals only: none of these pins may see a vehicle line directly.
constexpr int kOledSck = 10;
constexpr int kOledMosi = 11;
constexpr int kOledCs = 12;
constexpr int kOledDc = 13;
constexpr int kOledRst = 14;
constexpr int kButtonLeft = 4;
constexpr int kButtonRight = 5;
constexpr int kSpeed = 6;
constexpr int kRpm = 7;
constexpr int kInjector = 15;
constexpr int kIllumination = 16;
constexpr int kFuelAdc = 1;  // ADC1_CH0, behind R1 (1 k) and C1 (100 nF).

}  // namespace pins
}  // namespace corolla
