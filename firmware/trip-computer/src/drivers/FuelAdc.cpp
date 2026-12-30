#include "drivers/FuelAdc.h"

#include "config/BoardPins.h"
#include "config/LogTags.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_check.h"
#include "esp_log.h"

namespace corolla {

void FuelAdc::begin() {
    adc_unit_t unit = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_io_to_channel(pins::kFuelAdc, &unit, &channel_));

    adc_oneshot_unit_init_cfg_t unitConfig{};
    unitConfig.unit_id = unit;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unitConfig, &unit_));

    adc_oneshot_chan_cfg_t channelConfig{};
    channelConfig.atten = ADC_ATTEN_DB_12;
    channelConfig.bitwidth = ADC_BITWIDTH_DEFAULT;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(unit_, channel_, &channelConfig));

    adc_cali_curve_fitting_config_t calibrationConfig{};
    calibrationConfig.unit_id = unit;
    calibrationConfig.chan = channel_;
    calibrationConfig.atten = ADC_ATTEN_DB_12;
    calibrationConfig.bitwidth = ADC_BITWIDTH_DEFAULT;
    const esp_err_t err =
        adc_cali_create_scheme_curve_fitting(&calibrationConfig, &calibration_);
    if (err != ESP_OK) {
        calibration_ = nullptr;
        ESP_LOGE(LogTag::kFuel, "ADC calibration unavailable: %s", esp_err_to_name(err));
    }
}

bool FuelAdc::readVolts(float& volts) const {
    constexpr int kSamples = 16;
    if (calibration_ == nullptr) {
        return false;
    }
    int sumMv = 0;
    for (int i = 0; i < kSamples; ++i) {
        int millivolts = 0;
        if (adc_oneshot_get_calibrated_result(unit_, calibration_, channel_, &millivolts) !=
            ESP_OK) {
            return false;
        }
        sumMv += millivolts;
    }
    volts = static_cast<float>(sumMv) / (1000.0F * kSamples);
    return true;
}

}  // namespace corolla
