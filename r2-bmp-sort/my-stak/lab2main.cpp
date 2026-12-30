#include "io.hpp"
#include "sort.hpp"
#include "types.hpp"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#include <direct.h>
#define MAKE_DIR(path) _mkdir((path).c_str())
#else
#include <ctime>
#include <sys/stat.h>
#define MAKE_DIR(path) mkdir((path).c_str(), 0755)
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

double get_ticks_per_ms() {
#if defined(_WIN32)
    LARGE_INTEGER freq, q1, q2;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&q1);
    uint64_t t1 = read_cpu_ticks();
    Sleep(20);
    QueryPerformanceCounter(&q2);
    uint64_t t2 = read_cpu_ticks();

    double elapsed_ms = static_cast<double>(q2.QuadPart - q1.QuadPart) * 1000.0 /
                        static_cast<double>(freq.QuadPart);
    return static_cast<double>(t2 - t1) / elapsed_ms;
#else
    struct timespec ts1, ts2, req = {0, 20000000L}; // 20 мс
    clock_gettime(CLOCK_MONOTONIC, &ts1);
    uint64_t t1 = read_cpu_ticks();
    nanosleep(&req, nullptr);
    clock_gettime(CLOCK_MONOTONIC, &ts2);
    uint64_t t2 = read_cpu_ticks();

    double elapsed_ms = (ts2.tv_sec - ts1.tv_sec) * 1000.0 +
                        (ts2.tv_nsec - ts1.tv_nsec) / 1e6;
    return static_cast<double>(t2 - t1) / elapsed_ms;
#endif
}

bool is_digits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

} // namespace

struct CLIArgs {
    std::string bmpPath;
    std::string keysPath;
    std::string outPath;
    std::string animDir;
    int bench_repeats = 0;
    bool stableMode = true;
    uint64_t animStep = 3000;
};

bool parseArgs(int argc, char* argv[], CLIArgs& args) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--bmp" && i + 1 < argc) args.bmpPath = argv[++i];
        else if (arg == "--keys" && i + 1 < argc) args.keysPath = argv[++i];
        else if (arg == "--out" && i + 1 < argc) args.outPath = argv[++i];
        else if (arg == "--bench") {
            if (i + 1 < argc && is_digits(argv[i + 1])) {
                args.bench_repeats = std::max(1, std::stoi(argv[++i]));
            } else {
                args.bench_repeats = 5;
            }
        }
        else if (arg == "--stable") args.stableMode = true;
        else if (arg == "--anim" && i + 1 < argc) args.animDir = argv[++i];
        else if (arg == "--anim-step" && i + 1 < argc) args.animStep = std::stoull(argv[++i]);
    }
    return !args.bmpPath.empty() && !args.keysPath.empty() && !args.outPath.empty();
}

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    CLIArgs args;
    if (!parseArgs(argc, argv, args)) {
        std::cerr << "Usage: restore --bmp <in.bmp> --keys <keys.txt> --out <out.bmp> "
                  << "[--bench [repeats]] [--stable] [--anim dir --anim-step K]\n";
        return 1;
    }

    double ticks_per_ms = 1.0;
    if (args.bench_repeats > 0) {
        ticks_per_ms = get_ticks_per_ms();
    }

    BMPImage img;
    std::string err;
    uint64_t tb0 = (args.bench_repeats > 0) ? read_cpu_ticks() : 0;
    if (!loadBMP(args.bmpPath, img, err)) {
        std::cerr << "Ошибка BMP: " << err << "\n";
        return 1;
    }
    uint64_t tb1 = (args.bench_repeats > 0) ? read_cpu_ticks() : 0;
    double load_bmp_ms = (args.bench_repeats > 0) ? (static_cast<double>(tb1 - tb0) / ticks_per_ms) : 0.0;

    std::vector<int64_t> keys;
    uint64_t tk0 = (args.bench_repeats > 0) ? read_cpu_ticks() : 0;
    if (!loadKeys(args.keysPath, keys, img.pixels.size(), err)) {
        std::cerr << "Ошибка ключей: " << err << "\n";
        return 1;
    }
    uint64_t tk1 = (args.bench_repeats > 0) ? read_cpu_ticks() : 0;
    double load_keys_ms = (args.bench_repeats > 0) ? (static_cast<double>(tk1 - tk0) / ticks_per_ms) : 0.0;

    std::vector<Record> baseRecords(img.pixels.size());
    for (size_t i = 0; i < img.pixels.size(); ++i) {
        baseRecords[i] = {keys[i], static_cast<uint32_t>(i), img.pixels[i]};
    }

    if (args.bench_repeats > 0) {
        volatile uint64_t sink = 0;
        std::vector<Record> workCopy;
        SortOptions opts{args.stableMode, nullptr, "", 0};

        // Прогрев (5 холостых прогонов)
        for (int w = 0; w < 5; ++w) {
            workCopy = baseRecords;
            quickSortFirstPivot(workCopy, opts);
            if (!workCopy.empty()) sink += static_cast<uint64_t>(workCopy[0].key);
        }

        std::vector<double> run_times;
        run_times.reserve(args.bench_repeats);

        for (int rep = 0; rep < args.bench_repeats; ++rep) {
            workCopy = baseRecords; // копирование вне таймера

            uint64_t ts0 = read_cpu_ticks();
            quickSortFirstPivot(workCopy, opts);
            uint64_t ts1 = read_cpu_ticks();

            if (!workCopy.empty()) sink += static_cast<uint64_t>(workCopy[0].key);
            run_times.push_back(static_cast<double>(ts1 - ts0) / ticks_per_ms);
        }
        (void)sink;

        double sum_t = std::accumulate(run_times.begin(), run_times.end(), 0.0);
        double mean_t = sum_t / run_times.size();

        std::sort(run_times.begin(), run_times.end());
        double min_t = run_times.front();
        double max_t = run_times.back();
        double med_t = (args.bench_repeats % 2 == 1)
            ? run_times[args.bench_repeats / 2]
            : 0.5 * (run_times[args.bench_repeats / 2 - 1] + run_times[args.bench_repeats / 2]);

        uint64_t tw0 = read_cpu_ticks();
        if (!saveBMP(args.outPath, img, workCopy, err)) {
            std::cerr << "Ошибка сохранения: " << err << "\n";
            return 1;
        }
        uint64_t tw1 = read_cpu_ticks();
        double save_bmp_ms = static_cast<double>(tw1 - tw0) / ticks_per_ms;

        double total_pipeline = load_bmp_ms + load_keys_ms + med_t + save_bmp_ms;

        std::cout << std::fixed << std::setprecision(4) << med_t << "\n";

        std::cerr << std::fixed << std::setprecision(4);
        std::cerr << "\n================ BENCHMARK REPORT (QuickSort First Pivot) ================\n";
        std::cerr << "Pixels (n): " << baseRecords.size()
                  << " | Width x Height: " << img.width << "x" << std::abs(img.height)
                  << " | Repeats: " << args.bench_repeats << "\n";
        std::cerr << "Sort time: median = " << med_t << " ms"
                  << " | mean = " << mean_t << " ms"
                  << " | min = " << min_t << " ms"
                  << " | max = " << max_t << " ms\n";
        std::cerr << "\n--- Pipeline breakdown ---\n";
        std::cerr << "1. Load BMP:   " << load_bmp_ms << " ms (" << (100.0 * load_bmp_ms / total_pipeline) << "%)\n";
        std::cerr << "2. Load keys:  " << load_keys_ms << " ms (" << (100.0 * load_keys_ms / total_pipeline) << "%)\n";
        std::cerr << "3. Sort:       " << med_t << " ms (" << (100.0 * med_t / total_pipeline) << "%)\n";
        std::cerr << "4. Save BMP:   " << save_bmp_ms << " ms (" << (100.0 * save_bmp_ms / total_pipeline) << "%)\n";
        std::cerr << "==========================================================================\n\n";
    } else {
        SortOptions opts{args.stableMode, nullptr, "", 0};
        if (!args.animDir.empty()) {
            MAKE_DIR(args.animDir);
            opts.animImg = &img;
            opts.animDir = args.animDir;
            opts.animStep = args.animStep;
        }

        quickSortFirstPivot(baseRecords, opts);

        if (!saveBMP(args.outPath, img, baseRecords, err)) {
            std::cerr << "Ошибка сохранения: " << err << "\n";
            return 1;
        }
    }

    return 0;
}
