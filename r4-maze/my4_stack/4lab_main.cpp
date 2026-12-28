#include "bmp.hpp"
#include "maze.hpp"
#include "parser.hpp"
#include "solver.hpp"
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#else
#include <ctime>
#endif

#if defined(_MSC_VER)
#include <intrin.h>
uint64_t read_cpu_ticks() {
    unsigned int aux;
    return __rdtscp(&aux);
}
#elif defined(__x86_64__) || defined(_M_X64) || defined(__i386) || defined(_M_IX86)
#include <x86intrin.h>
uint64_t read_cpu_ticks() {
    unsigned int aux;
    return __rdtscp(&aux);
}
#elif defined(__aarch64__)
uint64_t read_cpu_ticks() {
    uint64_t val;
    asm volatile("mrs %0, cntvct_el0" : "=r"(val));
    return val;
}
#else
#error "Unsupported CPU architecture for hardware tick counter"
#endif

namespace {

double get_ticks_per_ns() {
#if defined(_WIN32)
    LARGE_INTEGER freq, q1, q2;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&q1);
    uint64_t t1 = read_cpu_ticks();
    Sleep(20);
    QueryPerformanceCounter(&q2);
    uint64_t t2 = read_cpu_ticks();

    double elapsed_ns = static_cast<double>(q2.QuadPart - q1.QuadPart) * 1e9 /
                        static_cast<double>(freq.QuadPart);
    return static_cast<double>(t2 - t1) / elapsed_ns;
#else
    struct timespec ts1, ts2, req = {0, 20000000L}; // 20 мс
    clock_gettime(CLOCK_MONOTONIC, &ts1);
    uint64_t t1 = read_cpu_ticks();
    nanosleep(&req, nullptr);
    clock_gettime(CLOCK_MONOTONIC, &ts2);
    uint64_t t2 = read_cpu_ticks();

    double elapsed_ns = (ts2.tv_sec - ts1.tv_sec) * 1e9 +
                        (ts2.tv_nsec - ts1.tv_nsec);
    return static_cast<double>(t2 - t1) / elapsed_ns;
#endif
}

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
    st.median = sorted[sorted.size() / 2];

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

} // namespace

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
        constexpr int WARMUP = 5;
        constexpr int RUNS = 5;
        size_t cells = maze.grid.size() * maze.grid[0].size();
        const int ITERS = (cells <= 10000) ? 1000 : ((cells <= 100000) ? 100 : 10);

        const double ticks_per_ns = get_ticks_per_ns();
        volatile int sink = 0;

        // 5 холостых прогревочных прогонов
        for (int w = 0; w < WARMUP; ++w) {
            dfs_res = run_dfs(maze);
            sink += dfs_res.visited_count;
            bfs_res = run_bfs(maze);
            sink += bfs_res.visited_count;
        }

        std::vector<double> dfs_times;
        std::vector<double> bfs_times;
        dfs_times.reserve(RUNS);
        bfs_times.reserve(RUNS);

        // 5 зачётных серий DFS
        for (int i = 0; i < RUNS; ++i) {
            uint64_t t1 = read_cpu_ticks();
            for (int k = 0; k < ITERS; ++k) {
                dfs_res = run_dfs(maze);
                sink += dfs_res.visited_count;
            }
            uint64_t t2 = read_cpu_ticks();
            double ns = (static_cast<double>(t2 - t1) / static_cast<double>(ITERS)) / ticks_per_ns;
            dfs_times.push_back(ns);
        }

        // 5 зачётных серий BFS
        for (int i = 0; i < RUNS; ++i) {
            uint64_t t1 = read_cpu_ticks();
            for (int k = 0; k < ITERS; ++k) {
                bfs_res = run_bfs(maze);
                sink += bfs_res.visited_count;
            }
            uint64_t t2 = read_cpu_ticks();
            double ns = (static_cast<double>(t2 - t1) / static_cast<double>(ITERS)) / ticks_per_ns;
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
