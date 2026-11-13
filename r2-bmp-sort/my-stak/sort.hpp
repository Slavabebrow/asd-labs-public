#pragma once

#include "types.hpp"
#include <cstdint>
#include <string>
#include <vector>

struct SortOptions {
    bool stable = false;
    const BMPImage* animImg = nullptr;
    std::string animDir;
    uint64_t animStep = 0;
};

void quickSortFirstPivot(std::vector<Record>& arr, const SortOptions& opts);
