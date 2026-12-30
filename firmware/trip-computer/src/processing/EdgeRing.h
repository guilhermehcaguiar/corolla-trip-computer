#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace corolla {

struct EdgeEvent {
    uint64_t timestampUs = 0U;
    uint8_t channel = 0U;
    bool level = false;
};

// Single-producer (ISR) / single-consumer (task) ring. No RTOS call, so that the
// ISR keeps working while the flash cache is off during NVS writes.
template <size_t Capacity>
class EdgeRing {
    static_assert((Capacity & (Capacity - 1U)) == 0U, "Capacity must be a power of two");

public:
    __attribute__((always_inline)) inline bool push(const EdgeEvent& event) {
        const uint32_t head = head_.load(std::memory_order_relaxed);
        if (head - tail_.load(std::memory_order_acquire) >= Capacity) {
            dropped_.store(dropped_.load(std::memory_order_relaxed) + 1U,
                           std::memory_order_relaxed);
            return false;
        }
        // Raw access: std::array::operator[] may live in flash in debug builds.
        EdgeEvent* const slot = buffer_ + (head & (Capacity - 1U));
        slot->timestampUs = event.timestampUs;
        slot->channel = event.channel;
        slot->level = event.level;
        head_.store(head + 1U, std::memory_order_release);
        return true;
    }

    bool pop(EdgeEvent& event) {
        const uint32_t tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire)) {
            return false;
        }
        event = buffer_[tail & (Capacity - 1U)];
        tail_.store(tail + 1U, std::memory_order_release);
        return true;
    }

    uint32_t dropped() const { return dropped_.load(std::memory_order_relaxed); }

private:
    EdgeEvent buffer_[Capacity]{};
    std::atomic<uint32_t> head_{0U};
    std::atomic<uint32_t> tail_{0U};
    std::atomic<uint32_t> dropped_{0U};
};

}  // namespace corolla
