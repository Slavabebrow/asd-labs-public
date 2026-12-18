#include "bmp.hpp"
#include "maze.hpp"
#include "parser.hpp"
#include "solver.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

struct BenchStats {
    std::vector<double> raw_samples;
    double min_val = 0.0;
    double max_val = 0.0;
    double median = 0.0;
    double mean = 0.0;
};

BenchStats compute_stats(const std::vector<double>& samples) {
    BenchStats st;
    st.raw_samples = samples;

    std::vector<double> sorted = samples;
    std::sort(sorted.begin(), sorted.end());

    st.min_val = sorted.front();
    st.max_val = sorted.back();
    st.median = sorted[sorted.size() / 2]; // для 5 элементов это индекс 2 (3-й по счёту)

    double sum = std::accumulate(samples.begin(), samples.end(), 0.0);
    st.mean = sum / samples.size();

    return st;
}

void print_stats(const std::string& name, const BenchStats& st) {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << name << " (5 runs, ns per call):\n";
    std::cout << "  runs:   ";
    for (size_t i = 0; i < st.raw_samples.size(); ++i) {
        std::cout << st.raw_samples[i] << (i + 1 < st.raw_samples.size() ? ", " : "\n");
    }
    std::cout << "  min:    " << st.min_val << " ns\n";
    std::cout << "  max:    " << st.max_val << " ns\n";
    std::cout << "  median: " << st.median << " ns (" << (st.median / 1000.0) << " us)\n";
    std::cout << "  mean:   " << st.mean << " ns (" << (st.mean / 1000.0) << " us)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <input.txt> <output.txt> [--bmp <out.bmp>] [--bench]\n";
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_file = argv[2];
    std::string bmp_file;
    bool bench_mode = false;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--bmp" && i + 1 < argc) {
            bmp_file = argv[++i];
        } else if (arg == "--bench") {
            bench_mode = true;
        }
    }

    MazeData maze;
    std::string error_msg;

    if (!parse_maze(input_file, maze, error_msg)) {
        std::ofstream out(output_file);
        out << error_msg << "\n";
        return 0;
    }

    SearchResult dfs_res;
    SearchResult bfs_res;

    if (bench_mode) {
        const int RUNS = 5;
        // Адаптируем число повторов внутри замера: для маленьких полей больше, для огромных меньше
        size_t cells = maze.grid.size() * maze.grid[0].size();
        const int ITERS = (cells <= 10000) ? 1000 : ((cells <= 100000) ? 100 : 10);

        std::vector<double> dfs_times;
        std::vector<double> bfs_times;
        dfs_times.reserve(RUNS);
        bfs_times.reserve(RUNS);

        volatile int sink = 0; // защита от вырезания цикла оптимизатором -O2

        // 5 замеров DFS
        for (int i = 0; i < RUNS; ++i) {
            auto t1 = std::chrono::high_resolution_clock::now();
            for (int k = 0; k < ITERS; ++k) {
                dfs_res = run_dfs(maze);
                sink += dfs_res.visited_count;
            }
            auto t2 = std::chrono::high_resolution_clock::now();
            double ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count() / static_cast<double>(ITERS);
            dfs_times.push_back(ns);
        }

        // 5 замеров BFS
        for (int i = 0; i < RUNS; ++i) {
            auto t1 = std::chrono::high_resolution_clock::now();
            for (int k = 0; k < ITERS; ++k) {
                bfs_res = run_bfs(maze);
                sink += bfs_res.visited_count;
            }
            auto t2 = std::chrono::high_resolution_clock::now();
            double ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count() / static_cast<double>(ITERS);
            bfs_times.push_back(ns);
        }
        (void)sink;

        int rows = static_cast<int>(maze.grid.size());
        int cols = static_cast<int>(maze.grid[0].size());
        std::cout << "=== Grid: " << rows << "x" << cols << " (" << (rows * cols) << " cells, " << ITERS << " iters/run) ===\n";
        print_stats("DFS", compute_stats(dfs_times));
        print_stats("BFS", compute_stats(bfs_times));

        std::cout << "=== 5th run result ===\n";
        if (dfs_res.found) {
            std::cout << "DFS: length = " << dfs_res.path.size() << ", visited = " << dfs_res.visited_count << "\n";
        } else {
            std::cout << "DFS: NO, visited = " << dfs_res.visited_count << "\n";
        }
        if (bfs_res.found) {
            std::cout << "BFS: length = " << bfs_res.path.size() << ", visited = " << bfs_res.visited_count << "\n";
        } else {
            std::cout << "BFS: NO, visited = " << bfs_res.visited_count << "\n";
        }
    } else {
        dfs_res = run_dfs(maze);
        bfs_res = run_bfs(maze);
    }

    std::ofstream out(output_file);
    if (dfs_res.found) {
        out << "DFS " << dfs_res.path.size() << " " << dfs_res.visited_count << " " << dfs_res.path << "\n";
    } else {
        out << "DFS NO " << dfs_res.visited_count << "\n";
    }

    if (bfs_res.found) {
        out << "BFS " << bfs_res.path.size() << " " << bfs_res.visited_count << " " << bfs_res.path << "\n";
    } else {
        out << "BFS NO " << bfs_res.visited_count << "\n";
    }

    if (!bmp_file.empty()) {
        save_bmp(bmp_file, maze, dfs_res, bfs_res);
    }

    return 0;
}
