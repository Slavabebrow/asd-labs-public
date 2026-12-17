#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <algorithm>
#include <string>
#include <functional>

enum class InsertResult {
    INSERTED,
    UPDATED
};

inline bool bytes_less(const std::string& a, const std::string& b) {
    size_t min_len = std::min(a.size(), b.size());
    int cmp = std::memcmp(a.data(), b.data(), min_len);
    if (cmp != 0) return cmp < 0;
    return a.size() < b.size();
}

class IDict {
public:
    virtual ~IDict() = default;

    virtual InsertResult insert(const std::string& key, int64_t value) = 0;
    virtual bool find(const std::string& key, int64_t& out_value) const = 0;
    virtual bool erase(const std::string& key) = 0;
    virtual void in_order(const std::function<void(const std::string&, int64_t)>& callback) const = 0;
    virtual size_t size() const = 0;
};
