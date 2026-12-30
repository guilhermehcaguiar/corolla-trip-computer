#include "application/App.h"
#include "config/BenchCalibration.h"
#include "config/BuildInfo.h"
#include "config/LogTags.h"
#include "esp_log.h"

extern "C" void app_main(void) {
    ESP_LOGI(corolla::LogTag::kSystem, "%s v%u.%u.%u boot OK", corolla::BuildInfo::kFirmwareName,
             corolla::BuildInfo::kMajor, corolla::BuildInfo::kMinor, corolla::BuildInfo::kPatch);
    ESP_LOGW(corolla::LogTag::kSystem, "BENCH calibration active: not valid for the vehicle");

    // Static storage: the tasks keep using it after app_main returns.
    static corolla::App app(corolla::makeBenchCalibration());
    app.start();
}
