#include "bmp.hpp"
#include <algorithm>
#include <cstdint>
#include <fstream>

void save_bmp(const std::string& filename, const MazeData& maze,
              const SearchResult& dfs_res, const SearchResult& bfs_res) {
    int rows = static_cast<int>(maze.grid.size());
    int cols = static_cast<int>(maze.grid[0].size());

    int scale = std::max(1, std::min(20, 800 / std::max(rows, cols)));
    int width = cols * scale;
    int height = rows * scale;

    std::vector<std::vector<uint8_t>> overlay(rows, std::vector<uint8_t>(cols, 0));
    if (dfs_res.found) {
        for (const auto& p : dfs_res.cells) overlay[p.r][p.c] |= 1;
    }
    if (bfs_res.found) {
        for (const auto& p : bfs_res.cells) overlay[p.r][p.c] |= 2;
    }

    int row_padded = (width * 3 + 3) & (~3);
    uint32_t data_size = static_cast<uint32_t>(row_padded * height);
    uint32_t file_size = 54 + data_size;

    uint8_t header[54] = {0};
    header[0] = 'B';
    header[1] = 'M';
    header[2] = file_size & 0xFF;
    header[3] = (file_size >> 8) & 0xFF;
    header[4] = (file_size >> 16) & 0xFF;
    header[5] = (file_size >> 24) & 0xFF;
    header[10] = 54;
    header[14] = 40;
    header[18] = width & 0xFF;
    header[19] = (width >> 8) & 0xFF;
    header[20] = (width >> 16) & 0xFF;
    header[21] = (width >> 24) & 0xFF;
    header[22] = height & 0xFF;
    header[23] = (height >> 8) & 0xFF;
    header[24] = (height >> 16) & 0xFF;
    header[25] = (height >> 24) & 0xFF;
    header[26] = 1;
    header[28] = 24;

    std::ofstream out(filename, std::ios::binary);
    if (!out.is_open()) return;
    out.write(reinterpret_cast<char*>(header), 54);

    std::vector<uint8_t> row_buf(row_padded, 0);

    for (int y = height - 1; y >= 0; --y) {
        int r = y / scale;
        for (int x = 0; x < width; ++x) {
            int c = x / scale;
            uint8_t B = 255, G = 255, R = 255;

            if (maze.grid[r][c] == 4) {
                R = 30; G = 30; B = 30;
            } else if (maze.grid[r][c] == 10) {
                R = 0; G = 200; B = 0;
            } else if (maze.grid[r][c] == 9) {
                R = 255; G = 200; B = 0;
            } else if (overlay[r][c] == 3) {
                R = 160; G = 32; B = 240;
            } else if (overlay[r][c] == 1) {
                R = 220; G = 40; B = 40;
            } else if (overlay[r][c] == 2) {
                R = 40; G = 100; B = 230;
            }

            row_buf[x * 3 + 0] = B;
            row_buf[x * 3 + 1] = G;
            row_buf[x * 3 + 2] = R;
        }
        out.write(reinterpret_cast<char*>(row_buf.data()), row_padded);
    }
}
