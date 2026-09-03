#pragma once

#include <cmath>

namespace corolla {
namespace test_support {

// True when the absolute difference is within absoluteTolerance,
// or when the difference is small relative to the larger operand.
inline bool approximatelyEqual(float a, float b, float absoluteTolerance,
                               float relativeTolerance) {
    const float diff = std::fabs(a - b);
    if (diff <= absoluteTolerance) {
        return true;
    }
    const float scale = std::fmax(std::fabs(a), std::fabs(b));
    return diff <= scale * relativeTolerance;
}

}  // namespace test_support
}  // namespace corolla