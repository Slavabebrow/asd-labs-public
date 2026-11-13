#pragma once

#include <cstdint>
#include <vector>

struct Pixel {
    uint8_t b;
    uint8_t g;
    uint8_t r;
};

struct Record {
    int64_t key;
    uint32_t orig_idx; 
    Pixel px;
};

struct BMPImage {
    std::vector<uint8_t> raw_headers; 
    int32_t width = 0;
    int32_t height = 0;
    uint32_t offBits = 0;
    std::vector<Pixel> pixels;
};
