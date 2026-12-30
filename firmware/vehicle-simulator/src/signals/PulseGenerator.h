#pragma once

#include <atomic>
#include <cstdint>

#include "esp_timer.h"
#include "signals/SimState.h"

namespace corolla {
namespace sim {

// Free-running pulse train on one GPIO. New settings apply from the next pulse, so
// no pulse is ever cut short. Works well below the LEDC minimum frequency.
// The callback runs from flash: this firmware must not write flash while running.
class PulseGenerator {
public:
    explicit PulseGenerator(int pin) : pin_(pin) {}
    void begin();
    void set(const PulseTrain& train);

private:
    static void onTimer(void* self);
    void advance();

    const int pin_;
    esp_timer_handle_t timer_ = nullptr;
    std::atomic<uint32_t> periodUs_{0U};
    std::atomic<uint32_t> highUs_{0U};
    // Touched only by the timer callback.
    int64_t riseUs_ = 0;
    uint32_t activePeriodUs_ = 0U;
    bool high_ = false;
};

}  // namespace sim
}  // namespace corolla
