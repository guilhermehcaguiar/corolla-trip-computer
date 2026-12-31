#include "drivers/FuelAdc.h"

#include <cmath>

#include "config/BoardPins.h"
#include "config/LogTags.h"
#include "driver/gpio.h"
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
    if (testing_) {
        volts = restVolts_;
        return true;
    }
    return measure(volts);
}

void FuelAdc::testWire(uint32_t nowMs) {
    constexpr uint32_t kTestPeriodMs = 300U;
    constexpr uint32_t kTestMs = 20U;  // Over 4x the 45 k x 100 nF time constant.
    constexpr float kSupplyVolts = 3.3F;
    constexpr float kOpenRatio = 0.6F;  // A 10 k potentiometer moves less than 0.1.
    const gpio_num_t pin = static_cast<gpio_num_t>(pins::kFuelAdc);

    if (!testing_) {
        if (nowMs - testStartMs_ >= kTestPeriodMs && measure(restVolts_)) {
            const bool up = restVolts_ < kSupplyVolts / 2.0F;
            gpio_set_pull_mode(pin, up ? GPIO_PULLUP_ONLY : GPIO_PULLDOWN_ONLY);
            testing_ = true;
            testStartMs_ = nowMs;
        }
        return;
    }
    if (nowMs - testStartMs_ < kTestMs) {
        return;
    }
    float volts = restVolts_;
    const bool measured = measure(volts);
    gpio_set_pull_mode(pin, GPIO_FLOATING);
    testing_ = false;
    const float span = restVolts_ < kSupplyVolts / 2.0F ? kSupplyVolts - restVolts_ : restVolts_;
    if (!measured || std::fabs(volts - restVolts_) < kOpenRatio * span) {
        openCount_ = 0U;
    } else if (openCount_ < kOpenConfirmations) {
        ++openCount_;
    }
}

bool FuelAdc::measure(float& volts) const {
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
