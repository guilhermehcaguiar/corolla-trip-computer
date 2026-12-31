#pragma once

#include <array>
#include <cstdint>

#include "processing/EdgeRing.h"

namespace corolla {

enum class PulseChannel : uint8_t { kSpeed = 0, kRpm, kInjector, kCount };

// Timestamps both edges of the pulse inputs in a minimal ISR.
class PulseInputs {
public:
    void begin();
    bool pop(EdgeEvent& event) { return ring_.pop(event); }
    bool level(PulseChannel channel) const;
    uint32_t droppedEdges() const { return ring_.dropped(); }

private:
    struct IsrContext {
        PulseInputs* owner;
        uint32_t pin;
        uint8_t channel;
    };
    static void onEdge(void* argument);

    // 512 edges: over 0.5 s at 1000 edges/s, far above the expected rate.
    EdgeRing<512> ring_;
    IsrContext contexts_[static_cast<uint8_t>(PulseChannel::kCount)]{};
};

}  // namespace corolla
