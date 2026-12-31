#include "drivers/PulseInputs.h"

#include "config/BoardPins.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "soc/gpio_reg.h"
#include "soc/soc.h"

namespace corolla {

static_assert(pins::kSpeed < 32 && pins::kRpm < 32 && pins::kInjector < 32,
              "onEdge reads GPIO_IN_REG, which covers GPIO0..31 only");

// Runs from IRAM so that edges are still timestamped during flash writes (NVS).
void IRAM_ATTR PulseInputs::onEdge(void* argument) {
    const IsrContext* const context = static_cast<const IsrContext*>(argument);
    EdgeEvent event;
    event.timestampUs = static_cast<uint64_t>(esp_timer_get_time());
    event.channel = context->channel;
    event.level = ((REG_READ(GPIO_IN_REG) >> context->pin) & 1U) != 0U;
    context->owner->ring_.push(event);
}

void PulseInputs::begin() {
    constexpr int kPins[] = {pins::kSpeed, pins::kRpm, pins::kInjector};
    ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));
    for (uint8_t i = 0U; i < static_cast<uint8_t>(PulseChannel::kCount); ++i) {
        const gpio_num_t pin = static_cast<gpio_num_t>(kPins[i]);
        contexts_[i] = {this, static_cast<uint32_t>(kPins[i]), i};
        gpio_config_t config{};
        config.pin_bit_mask = 1ULL << kPins[i];
        config.mode = GPIO_MODE_INPUT;
        // A loose wire must read as "no pulses", not as noise.
        config.pull_down_en = GPIO_PULLDOWN_ENABLE;
        config.intr_type = GPIO_INTR_ANYEDGE;
        ESP_ERROR_CHECK(gpio_config(&config));
        ESP_ERROR_CHECK(gpio_isr_handler_add(pin, &PulseInputs::onEdge, &contexts_[i]));
    }
}

bool PulseInputs::level(PulseChannel channel) const {
    const uint32_t pin = contexts_[static_cast<uint8_t>(channel)].pin;
    return gpio_get_level(static_cast<gpio_num_t>(pin)) != 0;
}

}  // namespace corolla
