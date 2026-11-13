#pragma once

#include "types.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

bool loadBMP(const std::string& filename, BMPImage& img, std::string& err);
bool saveBMP(const std::string& filename, const BMPImage& img, const std::vector<Record>& records, std::string& err);
bool loadKeys(const std::string& filename, std::vector<int64_t>& keys, size_t expectedCount, std::string& err);
