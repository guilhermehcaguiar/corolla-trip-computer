#include "signals/PulseGenerator.h"

#include "driver/gpio.h"
#include "esp_check.h"

namespace corolla {
namespace sim {
namespace {
constexpr int64_t kIdlePollUs = 10000;
constexpr int64_t kMinDelayUs = 20;
}  // namespace

void PulseGenerator::begin() {
    const gpio_num_t pin = static_cast<gpio_num_t>(pin_);
    gpio_set_level(pin, restHigh_ ? 1U : 0U);
    gpio_config_t config{};
    config.pin_bit_mask = 1ULL << pin_;
    config.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&config));

    esp_timer_create_args_t arguments{};
    arguments.callback = &PulseGenerator::onTimer;
    arguments.arg = this;
    arguments.dispatch_method = ESP_TIMER_ISR;  // Microsecond-level jitter.
    arguments.name = "pulse";
    ESP_ERROR_CHECK(esp_timer_create(&arguments, &timer_));
    ESP_ERROR_CHECK(esp_timer_start_once(timer_, kIdlePollUs));
}

void PulseGenerator::set(const PulseTrain& train) {
    highUs_.store(train.highUs, std::memory_order_relaxed);
    periodUs_.store(train.periodUs, std::memory_order_release);
}

void PulseGenerator::onTimer(void* self) { static_cast<PulseGenerator*>(self)->advance(); }

void PulseGenerator::advance() {
    const gpio_num_t pin = static_cast<gpio_num_t>(pin_);
    const int64_t nowUs = esp_timer_get_time();
    int64_t nextUs = nowUs + kIdlePollUs;
    const uint32_t restLevel =
        restHigh_ && !unplugged_.load(std::memory_order_relaxed) ? 1U : 0U;

    if (high_) {
        gpio_set_level(pin, restLevel);
        high_ = false;
    }
    if (!high_) {
        const uint32_t periodUs = periodUs_.load(std::memory_order_acquire);
        const uint32_t highUs = highUs_.load(std::memory_order_relaxed);
        if (periodUs == 0U || highUs == 0U || highUs >= periodUs) {
            running_ = false;
            gpio_set_level(pin, restLevel);
        } else {
            // The period is read again while resting: otherwise a car leaving at 3 km/h
            // would hold the new speed back for up to 2 s.
            const int64_t idealUs = running_ ? riseUs_ + periodUs : nowUs;
            if (nowUs + kMinDelayUs < idealUs) {
                nextUs = idealUs < nextUs ? idealUs : nextUs;
            } else {
                gpio_set_level(pin, restHigh_ ? 0U : 1U);
                high_ = true;
                // Schedule from the ideal instant, so that latency does not accumulate.
                riseUs_ = nowUs - idealUs < kIdlePollUs ? idealUs : nowUs;
                running_ = true;
                nextUs = riseUs_ + highUs;
            }
        }
    }
    const int64_t delayUs = nextUs - esp_timer_get_time();
    esp_timer_start_once(timer_,
                         static_cast<uint64_t>(delayUs > kMinDelayUs ? delayUs : kMinDelayUs));
}

}  // namespace sim
}  // namespace corolla
