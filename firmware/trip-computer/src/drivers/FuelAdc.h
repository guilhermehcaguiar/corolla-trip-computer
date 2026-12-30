#pragma once

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_oneshot.h"

namespace corolla {

class FuelAdc {
public:
    void begin();
    // Averages a short burst. Returns false when the ADC or its calibration fails.
    bool readVolts(float& volts) const;

private:
    adc_oneshot_unit_handle_t unit_ = nullptr;
    adc_cali_handle_t calibration_ = nullptr;
    adc_channel_t channel_ = ADC_CHANNEL_0;
};

}  // namespace corolla
