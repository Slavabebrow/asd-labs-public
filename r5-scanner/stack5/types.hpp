#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct SearchResult {
    uint64_t count = 0;
    int64_t first_pos = -1;
};

struct ParsedInput {
    bool is_valid = false;
    size_t error_line = 0;
    std::vector<std::string> signatures;
    std::string data;
};
