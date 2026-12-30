#pragma once

#include "driver/spi_master.h"
extern "C" {
#include "clib/u8g2.h"
}

namespace corolla {

// SSD1309 128x64 over 4-wire SPI, bridging U8g2 to the ESP-IDF SPI master.
class OledDisplay {
public:
    void begin();
    u8g2_t* buffer() { return &u8g2_; }
    void flush() { u8g2_SendBuffer(&u8g2_); }
    void setOn(bool on) { u8g2_SetPowerSave(&u8g2_, on ? 0U : 1U); }
    void setContrast(uint8_t contrast) { u8g2_SetContrast(&u8g2_, contrast); }

private:
    static uint8_t onByte(u8x8_t* u8x8, uint8_t message, uint8_t argument, void* pointer);
    static uint8_t onGpio(u8x8_t* u8x8, uint8_t message, uint8_t argument, void* pointer);

    spi_device_handle_t spi_ = nullptr;
    u8g2_t u8g2_{};
};

}  // namespace corolla
