#pragma once

#include <map>
#include <string>

#include "config.h"

namespace autopot::test {

// In-memory ConfigStore for native tests. Counts commits and can simulate failures.
class FakeConfigStore : public ConfigStore {
   public:
    bool read_i32(const char* key, int32_t* value) override {
        const auto it = values.find(key);
        if (it == values.end()) {
            return false;
        }
        *value = it->second;
        return true;
    }

    bool write_i32(const char* key, int32_t value) override {
        if (fail_writes) {
            return false;
        }
        values[key] = value;
        return true;
    }

    bool erase(const char* key) override {
        values.erase(key);
        return true;
    }

    bool commit() override {
        ++commit_count;
        return !fail_writes;
    }

    std::map<std::string, int32_t> values;
    int commit_count = 0;
    bool fail_writes = false;
};

}  // namespace autopot::test
