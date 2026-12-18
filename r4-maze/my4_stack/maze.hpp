#pragma once

#include <string>
#include <vector>

struct Point {
    int r = -1;
    int c = -1;

    bool operator==(const Point& other) const {
        return r == other.r && c == other.c;
    }
};

struct MazeData {
    std::string order;
    std::vector<std::vector<int>> grid; // 4 - стена, 2 - проход, 10 - старт, 9 - выход
    Point start;
    Point finish;
};

struct SearchResult {
    bool found = false;
    int visited_count = 0;
    std::string path;
    std::vector<Point> cells;
};
