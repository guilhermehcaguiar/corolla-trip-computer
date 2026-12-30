#include "console/UsbConsole.h"

#include <cstdio>

#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"

namespace corolla {
namespace sim {

void UsbConsole::begin() {
    usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&config));
    usb_serial_jtag_vfs_use_driver();
}

const char* UsbConsole::poll(unsigned timeoutMs) {
    char byte = 0;
    TickType_t wait = pdMS_TO_TICKS(timeoutMs);
    while (usb_serial_jtag_read_bytes(&byte, 1U, wait) == 1) {
        wait = 0U;
        if (byte == '\r' || byte == '\n') {
            const bool complete = length_ > 0U && !overflow_;
            line_[length_] = '\0';
            if (length_ > 0U || overflow_) {
                std::printf("\n");
            }
            length_ = 0U;
            overflow_ = false;
            if (complete) {
                return line_.data();
            }
        } else if (byte == '\b' || byte == 0x7F) {
            if (length_ > 0U) {
                --length_;
                std::printf("\b \b");
            }
        } else if (byte >= ' ' && byte <= '~') {
            if (length_ + 1U < line_.size()) {
                line_[length_++] = byte;
                std::printf("%c", byte);
            } else {
                overflow_ = true;  // Never run a truncated command.
            }
        }
        std::fflush(stdout);
    }
    return nullptr;
}

}  // namespace sim
}  // namespace corolla
