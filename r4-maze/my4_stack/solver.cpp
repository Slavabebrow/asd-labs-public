#include "solver.hpp"
#include <algorithm>
#include <cstdint>
#include <queue>

namespace {

void get_delta(char dir, int& dr, int& dc) {
    dr = 0;
    dc = 0;
    if (dir == 'U') dr = -1;
    else if (dir == 'D') dr = 1;
    else if (dir == 'L') dc = -1;
    else if (dir == 'R') dc = 1;
}

} // namespace

SearchResult run_dfs(const MazeData& maze) {
    int rows = static_cast<int>(maze.grid.size());
    int cols = static_cast<int>(maze.grid[0].size());

    std::vector<std::vector<uint8_t>> visited(rows, std::vector<uint8_t>(cols, 0));

    struct Frame {
        int r;
        int c;
        int dir_idx;
        char move_from_parent;
    };

    std::vector<Frame> st;
    st.reserve(rows * cols);

    SearchResult res;
    visited[maze.start.r][maze.start.c] = 1;
    res.visited_count = 1;
    st.push_back({maze.start.r, maze.start.c, 0, '\0'});

    if (maze.start == maze.finish) {
        res.found = true;
        res.cells.push_back(maze.start);
        return res;
    }

    while (!st.empty()) {
        Frame& top = st.back();

        if (top.dir_idx < 4) {
            char dir = maze.order[top.dir_idx];
            top.dir_idx++;

            int dr = 0, dc = 0;
            get_delta(dir, dr, dc);
            int nr = top.r + dr;
            int nc = top.c + dc;

            if (nr >= 0 && nr < rows && nc >= 0 && nc < cols &&
                maze.grid[nr][nc] != 4 && !visited[nr][nc]) {

                visited[nr][nc] = 1;
                res.visited_count++;
                st.push_back({nr, nc, 0, dir});

                if (nr == maze.finish.r && nc == maze.finish.c) {
                    res.found = true;
                    res.path.reserve(st.size() - 1);
                    res.cells.reserve(st.size());
                    for (size_t i = 0; i < st.size(); ++i) {
                        res.cells.push_back({st[i].r, st[i].c});
                        if (i > 0) {
                            res.path.push_back(st[i].move_from_parent);
                        }
                    }
                    return res;
                }
            }
        } else {
            st.pop_back();
        }
    }

    return res;
}

SearchResult run_bfs(const MazeData& maze) {
    int rows = static_cast<int>(maze.grid.size());
    int cols = static_cast<int>(maze.grid[0].size());

    std::vector<std::vector<uint8_t>> visited(rows, std::vector<uint8_t>(cols, 0));
    std::vector<std::vector<Point>> parent(rows, std::vector<Point>(cols, {-1, -1}));
    std::vector<std::vector<char>> move_dir(rows, std::vector<char>(cols, '\0'));

    std::queue<Point> q;
    visited[maze.start.r][maze.start.c] = 1;
    q.push(maze.start);

    SearchResult res;

    while (!q.empty()) {
        Point v = q.front();
        q.pop();
        res.visited_count++;

        if (v == maze.finish) {
            res.found = true;
            Point cur = v;
            while (!(cur == maze.start)) {
                res.cells.push_back(cur);
                res.path.push_back(move_dir[cur.r][cur.c]);
                cur = parent[cur.r][cur.c];
            }
            res.cells.push_back(maze.start);
            std::reverse(res.path.begin(), res.path.end());
            std::reverse(res.cells.begin(), res.cells.end());
            return res;
        }

        for (char dir : maze.order) {
            int dr = 0, dc = 0;
            get_delta(dir, dr, dc);
            int nr = v.r + dr;
            int nc = v.c + dc;

            if (nr >= 0 && nr < rows && nc >= 0 && nc < cols &&
                maze.grid[nr][nc] != 4 && !visited[nr][nc]) {

                visited[nr][nc] = 1;
                parent[nr][nc] = v;
                move_dir[nr][nc] = dir;
                q.push({nr, nc});
            }
        }
    }

    return res;
}
