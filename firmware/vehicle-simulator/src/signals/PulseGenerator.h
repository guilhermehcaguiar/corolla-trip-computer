#pragma once

#include <atomic>
#include <cstdint>

#include "esp_timer.h"
#include "signals/SimState.h"

namespace corolla {
namespace sim {

// Free-running pulse train on one GPIO. New settings apply from the next pulse, so
// no pulse is ever cut short; the rest between pulses is. Works well below the LEDC minimum frequency.
// The callback runs from flash: this firmware must not write flash while running.
class PulseGenerator {
public:
    // restHigh: the line rests high and each pulse pulls it low.
    explicit PulseGenerator(int pin, bool restHigh = false) : pin_(pin), restHigh_(restHigh) {}
    void begin();
    void set(const PulseTrain& train);
    // Like an unplugged wire: held low, whatever the resting level.
    void setUnplugged(bool unplugged) { unplugged_.store(unplugged, std::memory_order_relaxed); }

private:
    static void onTimer(void* self);
    void advance();

    const int pin_;
    const bool restHigh_;
    std::atomic<bool> unplugged_{false};
    esp_timer_handle_t timer_ = nullptr;
    std::atomic<uint32_t> periodUs_{0U};
    std::atomic<uint32_t> highUs_{0U};
    // Touched only by the timer callback.
    int64_t riseUs_ = 0;
    bool running_ = false;
    bool high_ = false;
};

}  // namespace sim
}  // namespace corolla
