#include "drivers/DigitalInputs.h"

#include "config/BoardPins.h"
#include "driver/gpio.h"
#include "esp_check.h"

namespace corolla {
namespace {
bool level(int pin) { return gpio_get_level(static_cast<gpio_num_t>(pin)) != 0; }
}  // namespace

void DigitalInputs::begin() {
    gpio_config_t buttons{};
    buttons.pin_bit_mask = (1ULL << pins::kButtonLeft) | (1ULL << pins::kButtonRight);
    buttons.mode = GPIO_MODE_INPUT;
    buttons.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&buttons));

    gpio_config_t illumination{};
    illumination.pin_bit_mask = 1ULL << pins::kIllumination;
    illumination.mode = GPIO_MODE_INPUT;
    illumination.pull_down_en = GPIO_PULLDOWN_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&illumination));
}

bool DigitalInputs::illuminationOn() const { return level(pins::kIllumination); }
bool DigitalInputs::leftPressed() const { return !level(pins::kButtonLeft); }
bool DigitalInputs::rightPressed() const { return !level(pins::kButtonRight); }

}  // namespace corolla
