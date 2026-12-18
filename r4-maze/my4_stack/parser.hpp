#pragma once

#include "maze.hpp"
#include <string>

bool parse_maze(const std::string& filename, MazeData& maze, std::string& error_msg);
