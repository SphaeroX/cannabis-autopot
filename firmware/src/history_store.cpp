#include "history_store.h"

#include "esp_log.h"

namespace autopot {

namespace {
const char* TAG = "history";
constexpr esp_partition_subtype_t kHistorySubtype = static_cast<esp_partition_subtype_t>(0x40);
}  // namespace

PartitionFlash::PartitionFlash() {
    part_ = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, kHistorySubtype, "history");
    if (part_ == nullptr) {
        ESP_LOGE(TAG, "partition 'history' not found");
    }
}

uint32_t PartitionFlash::sector_count() const {
    return part_ == nullptr ? 0 : static_cast<uint32_t>(part_->size / kSector);
}

bool PartitionFlash::read(uint32_t offset, void* out, size_t len) {
    return part_ != nullptr && esp_partition_read(part_, offset, out, len) == ESP_OK;
}

bool PartitionFlash::write(uint32_t offset, const void* in, size_t len) {
    const esp_err_t err =
        part_ == nullptr ? ESP_ERR_NOT_FOUND : esp_partition_write(part_, offset, in, len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "write failed: %s", esp_err_to_name(err));
    }
    return err == ESP_OK;
}

bool PartitionFlash::erase_sector(uint32_t sector) {
    const esp_err_t err = part_ == nullptr
                              ? ESP_ERR_NOT_FOUND
                              : esp_partition_erase_range(part_, sector * kSector, kSector);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "erase failed: %s", esp_err_to_name(err));
    }
    return err == ESP_OK;
}

}  // namespace autopot
