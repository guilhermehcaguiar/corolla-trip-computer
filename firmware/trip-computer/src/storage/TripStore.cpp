#include "storage/TripStore.h"

#include "config/LogTags.h"
#include "esp_check.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace corolla {
namespace {
constexpr const char* kNamespace = "trip";
constexpr const char* kKey = "last";
}  // namespace

void TripStore::begin() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(LogTag::kNvs, "NVS unusable (%s): erasing it", esp_err_to_name(err));
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

bool TripStore::load(TripRecord& record) const {
    nvs_handle_t handle = 0;
    if (nvs_open(kNamespace, NVS_READONLY, &handle) != ESP_OK) {
        return false;  // Nothing saved yet.
    }
    TripRecord stored{};
    size_t size = sizeof(stored);
    const esp_err_t err = nvs_get_blob(handle, kKey, &stored, &size);
    nvs_close(handle);
    if (err != ESP_OK || size != sizeof(stored) || !stored.isValid()) {
        ESP_LOGW(LogTag::kNvs, "saved trip ignored: %s", esp_err_to_name(err));
        return false;
    }
    record = stored;
    return true;
}

bool TripStore::save(const TripRecord& record) const {
    nvs_handle_t handle = 0;
    esp_err_t err = nvs_open(kNamespace, NVS_READWRITE, &handle);
    if (err == ESP_OK) {
        err = nvs_set_blob(handle, kKey, &record, sizeof(record));
        if (err == ESP_OK) {
            err = nvs_commit(handle);
        }
        nvs_close(handle);
    }
    if (err != ESP_OK) {
        ESP_LOGE(LogTag::kNvs, "trip not saved: %s", esp_err_to_name(err));
    }
    return err == ESP_OK;
}

}  // namespace corolla
