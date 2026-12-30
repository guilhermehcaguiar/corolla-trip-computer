#pragma once

#include <array>
#include <cstddef>

namespace corolla {
namespace sim {

// Line input over the native USB port of the SuperMini, with echo.
class UsbConsole {
public:
    void begin();
    // Waits up to timeoutMs. Returns a complete line, or nullptr.
    const char* poll(unsigned timeoutMs);

private:
    std::array<char, 64> line_{};
    size_t length_ = 0U;
    bool overflow_ = false;
};

}  // namespace sim
}  // namespace corolla
