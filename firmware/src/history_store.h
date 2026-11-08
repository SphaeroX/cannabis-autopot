#pragma once

#include "esp_partition.h"
#include "history.h"

namespace autopot {

// FlashBackend on the "history" data partition (subtype 0x40, partitions.csv).
class PartitionFlash : public FlashBackend {
   public:
    // Finds the partition; ok() is false if it is missing.
    PartitionFlash();
    bool ok() const { return part_ != nullptr; }

    bool read(uint32_t offset, void* out, size_t len) override;
    bool write(uint32_t offset, const void* in, size_t len) override;
    bool erase_sector(uint32_t sector) override;
    uint32_t sector_size() const override { return kSector; }
    uint32_t sector_count() const override;

   private:
    static constexpr uint32_t kSector = 4096;
    const esp_partition_t* part_ = nullptr;
};

}  // namespace autopot
