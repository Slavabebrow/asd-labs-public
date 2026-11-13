#include "io.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>

#pragma pack(push, 1)
struct BMPFileHeader {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
};

struct BMPInfoHeader {
    uint32_t biSize;
    int32_t  biWidth;
    int32_t  biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t  biXPelsPerMeter;
    int32_t  biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
};
#pragma pack(pop)

bool loadBMP(const std::string& filename, BMPImage& img, std::string& err) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        err = "Не удалось открыть BMP файл: " + filename;
        return false;
    }

    file.seekg(0, std::ios::end);
    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    if (fileSize < 54) {
        err = "Файл слишком мал для BMP (меньше 54 байт, пустой или усечённый)";
        return false;
    }

    BMPFileHeader fh{};
    BMPInfoHeader ih{};
    file.read(reinterpret_cast<char*>(&fh), sizeof(fh));
    file.read(reinterpret_cast<char*>(&ih), sizeof(ih));

    if (fh.bfType != 0x4D42) {
        err = "Неверная сигнатура файла (ожидалось 'BM')";
        return false;
    }
    if (ih.biBitCount != 24) {
        err = "Неподдерживаемая глубина цвета biBitCount = " + std::to_string(ih.biBitCount) + " (ожидалось 24)";
        return false;
    }
    if (ih.biCompression != 0) {
        err = "Сжатые BMP не поддерживаются (biCompression != 0)";
        return false;
    }
    if (ih.biWidth <= 0 || ih.biHeight == 0) {
        err = "Некорректные размеры изображения в заголовке";
        return false;
    }

    uint64_t absHeight = std::abs(static_cast<int64_t>(ih.biHeight));
    uint64_t width = static_cast<uint64_t>(ih.biWidth);
    uint64_t rowStride = ((width * 3 + 3) / 4) * 4;
    uint64_t expectedPixelBytes = rowStride * absHeight;

    if (fh.bfOffBits < 54 || static_cast<uint64_t>(fileSize) < fh.bfOffBits + expectedPixelBytes) {
        err = "BMP файл усечён: фактический размер меньше ожидаемого по заголовку";
        return false;
    }

    img.width = ih.biWidth;
    img.height = ih.biHeight;
    img.offBits = fh.bfOffBits;

    img.raw_headers.resize(fh.bfOffBits);
    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char*>(img.raw_headers.data()), fh.bfOffBits);

    uint64_t totalPixels = width * absHeight;
    img.pixels.resize(totalPixels);

    std::vector<uint8_t> rowBuf(rowStride);
    uint64_t idx = 0;
    for (uint64_t y = 0; y < absHeight; ++y) {
        file.read(reinterpret_cast<char*>(rowBuf.data()), rowStride);
        if (!file) {
            err = "Ошибка чтения пиксельных данных на строке " + std::to_string(y);
            return false;
        }
        for (uint64_t x = 0; x < width; ++x) {
            img.pixels[idx++] = {
                rowBuf[x * 3 + 0],
                rowBuf[x * 3 + 1],
                rowBuf[x * 3 + 2]
            };
        }
    }
    return true;
}

bool saveBMP(const std::string& filename, const BMPImage& img, const std::vector<Record>& records, std::string& err) {
    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        err = "Не удалось создать выходной файл: " + filename;
        return false;
    }

    file.write(reinterpret_cast<const char*>(img.raw_headers.data()), img.raw_headers.size());

    uint64_t absHeight = std::abs(static_cast<int64_t>(img.height));
    uint64_t width = static_cast<uint64_t>(img.width);
    uint64_t rowStride = ((width * 3 + 3) / 4) * 4;
    std::vector<uint8_t> rowBuf(rowStride, 0);

    uint64_t idx = 0;
    for (uint64_t y = 0; y < absHeight; ++y) {
        std::fill(rowBuf.begin(), rowBuf.end(), 0);
        for (uint64_t x = 0; x < width; ++x) {
            const Pixel& p = records[idx++].px;
            rowBuf[x * 3 + 0] = p.b;
            rowBuf[x * 3 + 1] = p.g;
            rowBuf[x * 3 + 2] = p.r;
        }
        file.write(reinterpret_cast<const char*>(rowBuf.data()), rowStride);
    }
    return true;
}

bool loadKeys(const std::string& filename, std::vector<int64_t>& keys, size_t expectedCount, std::string& err) {
    std::ifstream file(filename);
    if (!file) {
        err = "Не удалось открыть файл ключей: " + filename;
        return false;
    }

    size_t n = 0;
    if (!(file >> n)) {
        err = "Файл ключей пуст или имеет неверный формат";
        return false;
    }
    if (n != expectedCount) {
        err = "Несовпадение размеров: в keys.txt указано " + std::to_string(n) +
              " ключей, а в BMP " + std::to_string(expectedCount) + " пикселей";
        return false;
    }

    keys.resize(n);
    for (size_t i = 0; i < n; ++i) {
        if (!(file >> keys[i])) {
            err = "Файл ключей усечён на элементе " + std::to_string(i);
            return false;
        }
    }
    return true;
}
