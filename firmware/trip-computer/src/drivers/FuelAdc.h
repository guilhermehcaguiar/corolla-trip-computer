#pragma once

#include <cstdint>

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_oneshot.h"

namespace corolla {

class FuelAdc {
public:
    void begin();
    // Averages a short burst. Returns false when the ADC or its calibration fails.
    // During a wire test it returns the value from just before it.
    bool readVolts(float& volts) const;
    // Call often. A few times per second it weakly pulls the line towards the far rail
    // for 20 ms: a connected sender (low impedance) barely moves, a loose wire follows.
    void testWire(uint32_t nowMs);
    bool wireOpen() const { return openCount_ >= kOpenConfirmations; }

private:
    static constexpr uint8_t kOpenConfirmations = 2U;
    bool measure(float& volts) const;

    adc_oneshot_unit_handle_t unit_ = nullptr;
    adc_cali_handle_t calibration_ = nullptr;
    adc_channel_t channel_ = ADC_CHANNEL_0;
    bool testing_ = false;
    uint8_t openCount_ = 0U;
    uint32_t testStartMs_ = 0U;
    float restVolts_ = 0.0F;
};

}  // namespace corolla
