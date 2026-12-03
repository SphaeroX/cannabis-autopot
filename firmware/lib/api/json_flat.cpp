#include "json_flat.h"

#include <cstdio>
#include <cstring>

namespace autopot {

namespace {

struct Cursor {
    const char* p;
    const char* end;
    bool at_end() const { return p >= end; }
    char peek() const { return at_end() ? '\0' : *p; }
};

void skip_ws(Cursor& c) {
    while (!c.at_end() && (*c.p == ' ' || *c.p == '\t' || *c.p == '\n' || *c.p == '\r')) {
        ++c.p;
    }
}

// Reads a JSON string into out (truncated to max_len); supports the common escapes.
bool read_string(Cursor& c, char* out, size_t max_len, bool* truncated) {
    if (c.peek() != '"') {
        return false;
    }
    ++c.p;
    size_t n = 0;
    *truncated = false;
    while (!c.at_end()) {
        char ch = *c.p++;
        if (ch == '"') {
            out[n] = '\0';
            return true;
        }
        if (static_cast<unsigned char>(ch) < 0x20) {
            return false;
        }
        if (ch == '\\') {
            if (c.at_end()) {
                return false;
            }
            const char esc = *c.p++;
            switch (esc) {
                case '"':
                case '\\':
                case '/':
                    ch = esc;
                    break;
                case 'n':
                    ch = '\n';
                    break;
                case 't':
                    ch = '\t';
                    break;
                case 'r':
                    ch = '\r';
                    break;
                default:
                    return false;  // \uXXXX and others are not needed by the API
            }
        }
        if (n < max_len) {
            out[n++] = ch;
        } else {
            *truncated = true;
        }
    }
    return false;
}

bool match_word(Cursor& c, const char* word) {
    const size_t len = std::strlen(word);
    if (static_cast<size_t>(c.end - c.p) < len || std::strncmp(c.p, word, len) != 0) {
        return false;
    }
    c.p += len;
    return true;
}

bool read_number(Cursor& c, JsonValue* value) {
    const char* start = c.p;
    bool negative = false;
    if (c.peek() == '-') {
        negative = true;
        ++c.p;
    }
    if (c.peek() < '0' || c.peek() > '9') {
        return false;
    }
    int64_t magnitude = 0;
    bool overflow = false;
    while (c.peek() >= '0' && c.peek() <= '9') {
        const int digit = *c.p++ - '0';
        if (magnitude > (INT64_MAX - digit) / 10) {
            overflow = true;
        } else {
            magnitude = magnitude * 10 + digit;
        }
    }
    bool fraction = false;
    if (c.peek() == '.') {
        fraction = true;
        ++c.p;
        if (c.peek() < '0' || c.peek() > '9') {
            return false;
        }
        while (c.peek() >= '0' && c.peek() <= '9') {
            ++c.p;
        }
    }
    if (c.peek() == 'e' || c.peek() == 'E') {
        fraction = true;
        ++c.p;
        if (c.peek() == '+' || c.peek() == '-') {
            ++c.p;
        }
        if (c.peek() < '0' || c.peek() > '9') {
            return false;
        }
        while (c.peek() >= '0' && c.peek() <= '9') {
            ++c.p;
        }
    }
    (void)start;
    value->kind = fraction ? JsonValueKind::kNumber : JsonValueKind::kInteger;
    value->integer = negative ? -magnitude : magnitude;
    value->integer_overflow = overflow;
    return true;
}

bool read_value(Cursor& c, JsonValue* value) {
    const char ch = c.peek();
    if (ch == '"') {
        value->kind = JsonValueKind::kString;
        return read_string(c, value->str, kJsonMaxString, &value->str_truncated);
    }
    if (ch == 't') {
        value->kind = JsonValueKind::kBool;
        value->boolean = true;
        return match_word(c, "true");
    }
    if (ch == 'f') {
        value->kind = JsonValueKind::kBool;
        value->boolean = false;
        return match_word(c, "false");
    }
    if (ch == 'n') {
        value->kind = JsonValueKind::kNull;
        return match_word(c, "null");
    }
    return read_number(c, value);  // also rejects '{' and '[' (no nesting)
}

}  // namespace

bool parse_flat_json(const char* body, size_t len, JsonPairCallback on_pair, void* ctx) {
    if (body == nullptr) {
        return false;
    }
    Cursor c{body, body + len};
    skip_ws(c);
    if (c.peek() != '{') {
        return false;
    }
    ++c.p;
    skip_ws(c);
    if (c.peek() == '}') {
        ++c.p;
    } else {
        for (;;) {
            char key[kJsonMaxKey + 1];
            bool truncated = false;
            skip_ws(c);
            if (!read_string(c, key, kJsonMaxKey, &truncated)) {
                return false;
            }
            skip_ws(c);
            if (c.peek() != ':') {
                return false;
            }
            ++c.p;
            skip_ws(c);
            JsonValue value;
            if (!read_value(c, &value)) {
                return false;
            }
            on_pair(key, value, ctx);
            skip_ws(c);
            if (c.peek() == ',') {
                ++c.p;
                continue;
            }
            if (c.peek() == '}') {
                ++c.p;
                break;
            }
            return false;
        }
    }
    skip_ws(c);
    return c.at_end();
}

JsonWriter::JsonWriter(char* out, size_t capacity) : out_(out), cap_(capacity) {
    if (cap_ > 0) {
        out_[0] = '\0';
    } else {
        ok_ = false;
    }
}

void JsonWriter::raw(const char* text) {
    const size_t n = std::strlen(text);
    if (!ok_ || len_ + n + 1 > cap_) {
        ok_ = false;
        return;
    }
    std::memcpy(out_ + len_, text, n);
    len_ += n;
    out_[len_] = '\0';
}

void JsonWriter::separator() {
    if (need_comma_) {
        raw(",");
    }
    need_comma_ = true;
}

void JsonWriter::key(const char* name) {
    separator();
    raw("\"");
    raw(name);
    raw("\":");
}

JsonWriter& JsonWriter::begin_object() {
    if (need_comma_) {
        raw(",");
    }
    raw("{");
    need_comma_ = false;
    return *this;
}

JsonWriter& JsonWriter::end_object() {
    raw("}");
    need_comma_ = true;
    return *this;
}

JsonWriter& JsonWriter::begin_array(const char* name) {
    key(name);
    raw("[");
    need_comma_ = false;
    return *this;
}

JsonWriter& JsonWriter::end_array() {
    raw("]");
    need_comma_ = true;
    return *this;
}

JsonWriter& JsonWriter::int_field(const char* name, int64_t value) {
    key(name);
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(value));
    raw(buf);
    return *this;
}

JsonWriter& JsonWriter::bool_field(const char* name, bool value) {
    key(name);
    raw(value ? "true" : "false");
    return *this;
}

JsonWriter& JsonWriter::null_field(const char* name) {
    key(name);
    raw("null");
    return *this;
}

JsonWriter& JsonWriter::string_field(const char* name, const char* value) {
    if (value == nullptr) {
        return null_field(name);
    }
    key(name);
    raw("\"");
    for (const char* p = value; *p != '\0' && ok_; ++p) {
        char esc[3] = {'\\', *p, '\0'};
        if (*p == '"' || *p == '\\') {
            raw(esc);
        } else if (static_cast<unsigned char>(*p) >= 0x20) {
            const char one[2] = {*p, '\0'};
            raw(one);
        }
    }
    raw("\"");
    return *this;
}

}  // namespace autopot
