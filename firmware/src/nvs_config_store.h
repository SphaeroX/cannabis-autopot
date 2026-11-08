#pragma once

#include "config.h"
#include "nvs.h"

namespace autopot {

// ConfigStore on top of ESP-IDF NVS. All keys live in the namespace "autopot".
// nvs_flash_init() must have succeeded before open() is called.
class NvsConfigStore : public ConfigStore {
   public:
    static constexpr const char* kNamespace = "autopot";

    NvsConfigStore() = default;
    NvsConfigStore(const NvsConfigStore&) = delete;
    NvsConfigStore& operator=(const NvsConfigStore&) = delete;
    ~NvsConfigStore() override;

    esp_err_t open();

    bool read_i32(const char* key, int32_t* value) override;
    bool write_i32(const char* key, int32_t value) override;
    bool erase(const char* key) override;
    bool commit() override;

   private:
    nvs_handle_t handle_ = 0;
    bool is_open_ = false;
};

}  // namespace autopot
