#include "drivers/OledDisplay.h"

#include "config/BoardPins.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace corolla {
namespace {
constexpr int kSpiClockHz = 4000000;  // Conservative for breadboard jumpers.

void setPin(int pin, uint8_t level) { gpio_set_level(static_cast<gpio_num_t>(pin), level); }
}  // namespace

uint8_t OledDisplay::onByte(u8x8_t* u8x8, uint8_t message, uint8_t argument, void* pointer) {
    OledDisplay* const self = static_cast<OledDisplay*>(u8x8_GetUserPtr(u8x8));
    switch (message) {
        case U8X8_MSG_BYTE_INIT:
            break;
        case U8X8_MSG_BYTE_SET_DC:
            setPin(pins::kOledDc, argument);
            break;
        case U8X8_MSG_BYTE_START_TRANSFER:
            setPin(pins::kOledCs, 0U);
            break;
        case U8X8_MSG_BYTE_SEND: {
            if (argument == 0U) {
                break;
            }
            spi_transaction_t transaction{};
            transaction.length = static_cast<size_t>(argument) * 8U;
            transaction.tx_buffer = pointer;
            ESP_ERROR_CHECK(spi_device_polling_transmit(self->spi_, &transaction));
            break;
        }
        case U8X8_MSG_BYTE_END_TRANSFER:
            setPin(pins::kOledCs, 1U);
            break;
        default:
            return 0U;
    }
    return 1U;
}

uint8_t OledDisplay::onGpio(u8x8_t*, uint8_t message, uint8_t argument, void*) {
    switch (message) {
        case U8X8_MSG_GPIO_AND_DELAY_INIT:
            break;
        case U8X8_MSG_GPIO_RESET:
            setPin(pins::kOledRst, argument);
            break;
        case U8X8_MSG_DELAY_MILLI:
            vTaskDelay(pdMS_TO_TICKS(argument) + 1U);
            break;
        case U8X8_MSG_DELAY_10MICRO:
            esp_rom_delay_us(10U);
            break;
        case U8X8_MSG_DELAY_100NANO:
        case U8X8_MSG_DELAY_NANO:
            break;
        default:
            return 0U;
    }
    return 1U;
}

void OledDisplay::begin() {
    // CS idles high before anything else, so the panel ignores the setup glitches.
    setPin(pins::kOledCs, 1U);
    gpio_config_t outputs{};
    outputs.pin_bit_mask =
        (1ULL << pins::kOledCs) | (1ULL << pins::kOledDc) | (1ULL << pins::kOledRst);
    outputs.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&outputs));
    setPin(pins::kOledCs, 1U);

    spi_bus_config_t bus{};
    bus.sclk_io_num = pins::kOledSck;
    bus.mosi_io_num = pins::kOledMosi;
    bus.miso_io_num = -1;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 1024;
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

    spi_device_interface_config_t device{};
    device.clock_speed_hz = kSpiClockHz;
    device.mode = 0;
    device.spics_io_num = -1;  // U8g2 frames the transfers itself.
    device.queue_size = 1;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &device, &spi_));

    u8g2_Setup_ssd1309_128x64_noname0_f(&u8g2_, U8G2_R0, &OledDisplay::onByte,
                                        &OledDisplay::onGpio);
    u8x8_SetUserPtr(u8g2_GetU8x8(&u8g2_), this);
    u8g2_InitDisplay(&u8g2_);
    u8g2_ClearDisplay(&u8g2_);
    setOn(true);
}

}  // namespace corolla
