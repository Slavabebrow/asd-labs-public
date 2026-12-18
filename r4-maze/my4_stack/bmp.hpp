#pragma once

#include "maze.hpp"
#include <string>

void save_bmp(const std::string& filename, const MazeData& maze,
              const SearchResult& dfs_res, const SearchResult& bfs_res);
