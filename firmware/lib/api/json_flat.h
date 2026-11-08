#pragma once

#include <cstddef>
#include <cstdint>

namespace autopot {

// Minimal JSON for the REST API (Task 15): the API only uses flat objects, so this reads
// `{ "key": value, ... }` with integer, number, bool, string or null values and writes
// compact objects. No heap, no nesting; nested objects/arrays are rejected as invalid.

enum class JsonValueKind { kInteger, kNumber, kBool, kString, kNull };

constexpr size_t kJsonMaxKey = 31;
constexpr size_t kJsonMaxString = 31;

struct JsonValue {
    JsonValueKind kind = JsonValueKind::kNull;
    int64_t integer = 0;  // kInteger (saturates at the int64 limits)
    bool integer_overflow = false;
    bool boolean = false;               // kBool
    char str[kJsonMaxString + 1] = {};  // kString (truncated if longer)
    bool str_truncated = false;
};

using JsonPairCallback = void (*)(const char* key, const JsonValue& value, void* ctx);

// Calls `on_pair` for each key/value in order. Returns false for invalid JSON (callbacks may
// already have run for earlier pairs; callers must treat the whole body as rejected).
bool parse_flat_json(const char* body, size_t len, JsonPairCallback on_pair, void* ctx);

// Appends a compact JSON object into a fixed buffer. ok() is false after an overflow.
class JsonWriter {
   public:
    JsonWriter(char* out, size_t capacity);
    JsonWriter& begin_object();
    JsonWriter& end_object();
    JsonWriter& begin_array(const char* key);
    JsonWriter& end_array();
    JsonWriter& int_field(const char* key, int64_t value);
    JsonWriter& bool_field(const char* key, bool value);
    JsonWriter& string_field(const char* key, const char* value);  // nullptr -> null
    JsonWriter& null_field(const char* key);
    bool ok() const { return ok_; }
    size_t length() const { return ok_ ? len_ : 0; }

   private:
    void raw(const char* text);
    void key(const char* name);
    void separator();

    char* out_;
    size_t cap_;
    size_t len_ = 0;
    bool ok_ = true;
    bool need_comma_ = false;
};

}  // namespace autopot
