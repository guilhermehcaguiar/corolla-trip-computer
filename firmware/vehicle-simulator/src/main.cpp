#include "config/BuildInfo.h"
#include "config/LogTags.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Bootstrap S0 entry point for the bench simulator.
// Only scaffolding: logging and a supervision loop.
// Signal generation and the serial console land in S1.

static const char* const kBootTag = corolla::LogTag::kSystem;

extern "C" void app_main(void) {
    ESP_LOGI(kBootTag, "%s v%u.%u.%u boot OK",
             corolla::BuildInfo::kFirmwareName, corolla::BuildInfo::kMajor,
             corolla::BuildInfo::kMinor, corolla::BuildInfo::kPatch);

    // Supervision loop scaffolding. Functional tasks arrive in S1+.
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000U));
    }
}