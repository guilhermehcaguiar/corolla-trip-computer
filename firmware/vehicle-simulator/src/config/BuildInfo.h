#pragma once

#include <cstdint>

namespace corolla {

// Build metadata for logs and diagnostics. Bumped by hand per release.
struct BuildInfo {
    static constexpr uint8_t kMajor = 0U;
    static constexpr uint8_t kMinor = 3U;
    static constexpr uint8_t kPatch = 0U;
    static constexpr const char* kFirmwareName = "corolla-vehicle-simulator";
};

}  // namespace corolla