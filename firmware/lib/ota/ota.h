#pragma once

#include <cstddef>
#include <cstdint>

// OTA update decisions (Task 22), hardware-free: version comparison, image header and size
// checks, and the post-update self-test that marks an image valid or rolls it back.
namespace autopot {

struct Version {
    int major;
    int minor;
    int patch;
};

// "1.2.3", optionally with a leading 'v' and a "-..." or "+..." suffix (ignored).
bool parse_version(const char* text, Version* out);
int compare_versions(const Version& a, const Version& b);  // <0, 0, >0

// Reads esp_app_desc_t.version from the first bytes of an app image. Needs at least 112
// bytes; false for a non-app image, a missing app descriptor or another project's image.
constexpr size_t kImageHeadBytes = 112;
bool read_image_version(const uint8_t* head, size_t len, char* out, size_t cap);

enum class OtaVerdict {
    kAccept,
    kNeedsConfirm,  // same, older or unparsable version: only with confirmation (force)
    kEmpty,
    kTooLarge,
};
using OtaCheck = OtaVerdict;

OtaVerdict check_ota_size(size_t image_size, size_t slot_size);
OtaVerdict check_ota(const char* current_version, const char* new_version, size_t image_size,
                     size_t slot_size, bool confirmed);

struct SelfTestInputs {
    bool wifi_connected;
    bool http_running;
    bool control_loop_ticking;
    bool force_fail;  // test builds only: proves the rollback path
};

enum class SelfTestVerdict { kPending, kValid, kRollback };

// First boot after an update: valid as soon as everything runs, rollback once timeout_ms
// passed without that (or at once when force_fail is set).
SelfTestVerdict self_test(const SelfTestInputs& in, uint64_t elapsed_ms, uint64_t timeout_ms);

}  // namespace autopot
