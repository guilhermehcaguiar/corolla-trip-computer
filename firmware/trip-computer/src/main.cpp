#include "config/BuildInfo.h"
#include "config/LogTags.h"
#include "domain/CalibrationConfig.h"
#include "models/DashboardState.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

// Bootstrap S0 entry point.
// Only scaffolding: logging, NVS init and a supervision loop.
// Signal acquisition, UI, storage and diagnostics land in S1..S7.

static const char* const kBootTag = corolla::LogTag::kSystem;

static void initializeNvsScaffold() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

extern "C" void app_main(void) {
    initializeNvsScaffold();

    corolla::DashboardState snapshot{};
    snapshot.vehicle.timestampUs = esp_timer_get_time();

    // Intentionally invalid until real calibration is measured.
    const corolla::domain::CalibrationConfig defaults{};
    ESP_LOGI(kBootTag, "%s v%u.%u.%u boot OK",
             corolla::BuildInfo::kFirmwareName, corolla::BuildInfo::kMajor,
             corolla::BuildInfo::kMinor, corolla::BuildInfo::kPatch);
    ESP_LOGI(kBootTag, "calibration defaults valid=%d (expected 0 until measured)",
             defaults.isValid());

    // Supervision loop scaffolding. Functional tasks arrive in S2+.
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000U));
    }
}