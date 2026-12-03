#include "ota.h"

#include <cstring>

namespace autopot {

namespace {

constexpr uint8_t kImageMagic = 0xE9;
constexpr uint32_t kAppDescMagic = 0xABCD5432;
constexpr size_t kAppDescOffset = 32;  // esp_image_header_t (24) + segment header (8)
constexpr size_t kVersionOffset = kAppDescOffset + 16;
constexpr size_t kProjectOffset = kVersionOffset + 32;
constexpr size_t kFieldBytes = 32;
constexpr const char* kProjectName = "cannabis_autopot";

// Parses a non-negative decimal number; advances *p. False without digits.
bool take_number(const char** p, int* out) {
    const char* s = *p;
    if (*s < '0' || *s > '9') {
        return false;
    }
    int value = 0;
    while (*s >= '0' && *s <= '9') {
        if (value > 100000) {
            return false;
        }
        value = value * 10 + (*s - '0');
        ++s;
    }
    *p = s;
    *out = value;
    return true;
}

}  // namespace

bool parse_version(const char* text, Version* out) {
    if (text == nullptr) {
        return false;
    }
    const char* p = text;
    if (*p == 'v') {
        ++p;
    }
    Version v{};
    if (!take_number(&p, &v.major) || *p++ != '.' || !take_number(&p, &v.minor) || *p++ != '.' ||
        !take_number(&p, &v.patch)) {
        return false;
    }
    if (*p != '\0' && *p != '-' && *p != '+') {
        return false;
    }
    *out = v;
    return true;
}

int compare_versions(const Version& a, const Version& b) {
    if (a.major != b.major) {
        return a.major < b.major ? -1 : 1;
    }
    if (a.minor != b.minor) {
        return a.minor < b.minor ? -1 : 1;
    }
    if (a.patch != b.patch) {
        return a.patch < b.patch ? -1 : 1;
    }
    return 0;
}

bool read_image_version(const uint8_t* head, size_t len, char* out, size_t cap) {
    if (head == nullptr || len < kImageHeadBytes || cap == 0 || head[0] != kImageMagic) {
        return false;
    }
    uint32_t magic = 0;
    std::memcpy(&magic, head + kAppDescOffset, sizeof(magic));
    if (magic != kAppDescMagic) {
        return false;
    }
    char project[kFieldBytes + 1] = {};
    std::memcpy(project, head + kProjectOffset, kFieldBytes);
    if (std::strcmp(project, kProjectName) != 0) {
        return false;
    }
    char version[kFieldBytes + 1] = {};
    std::memcpy(version, head + kVersionOffset, kFieldBytes);
    const size_t n = std::strlen(version);
    if (n + 1 > cap) {
        return false;
    }
    std::memcpy(out, version, n + 1);
    return true;
}

OtaVerdict check_ota_size(size_t image_size, size_t slot_size) {
    if (image_size == 0) {
        return OtaVerdict::kEmpty;
    }
    if (image_size > slot_size) {
        return OtaVerdict::kTooLarge;
    }
    return OtaVerdict::kAccept;
}

OtaVerdict check_ota(const char* current_version, const char* new_version, size_t image_size,
                     size_t slot_size, bool confirmed) {
    const OtaVerdict size = check_ota_size(image_size, slot_size);
    if (size != OtaVerdict::kAccept || confirmed) {
        return size;
    }
    Version current{};
    Version next{};
    if (!parse_version(current_version, &current) || !parse_version(new_version, &next)) {
        return OtaVerdict::kNeedsConfirm;
    }
    return compare_versions(next, current) > 0 ? OtaVerdict::kAccept : OtaVerdict::kNeedsConfirm;
}

SelfTestVerdict self_test(const SelfTestInputs& in, uint64_t elapsed_ms, uint64_t timeout_ms) {
    if (in.force_fail) {
        return SelfTestVerdict::kRollback;
    }
    if (in.wifi_connected && in.http_running && in.control_loop_ticking) {
        return SelfTestVerdict::kValid;
    }
    return elapsed_ms >= timeout_ms ? SelfTestVerdict::kRollback : SelfTestVerdict::kPending;
}

}  // namespace autopot
