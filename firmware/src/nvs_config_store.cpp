#include "nvs_config_store.h"

#include "esp_log.h"

namespace autopot {

namespace {
const char* TAG = "nvs_config";
}

NvsConfigStore::~NvsConfigStore() {
    if (is_open_) {
        nvs_close(handle_);
    }
}

esp_err_t NvsConfigStore::open() {
    const esp_err_t err = nvs_open(kNamespace, NVS_READWRITE, &handle_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_open(%s) failed: %s", kNamespace, esp_err_to_name(err));
        return err;
    }
    is_open_ = true;
    return ESP_OK;
}

bool NvsConfigStore::read_i32(const char* key, int32_t* value) {
    if (!is_open_) {
        return false;
    }
    const esp_err_t err = nvs_get_i32(handle_, key, value);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        // Wrong type or read error: treat as missing, the default applies.
        ESP_LOGW(TAG, "read %s failed: %s", key, esp_err_to_name(err));
    }
    return err == ESP_OK;
}

bool NvsConfigStore::write_i32(const char* key, int32_t value) {
    if (!is_open_) {
        return false;
    }
    const esp_err_t err = nvs_set_i32(handle_, key, value);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "write %s failed: %s", key, esp_err_to_name(err));
    }
    return err == ESP_OK;
}

bool NvsConfigStore::erase(const char* key) {
    if (!is_open_) {
        return false;
    }
    const esp_err_t err = nvs_erase_key(handle_, key);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "erase %s failed: %s", key, esp_err_to_name(err));
        return false;
    }
    return true;
}

bool NvsConfigStore::commit() {
    if (!is_open_) {
        return false;
    }
    const esp_err_t err = nvs_commit(handle_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "commit failed: %s", esp_err_to_name(err));
    }
    return err == ESP_OK;
}

}  // namespace autopot
