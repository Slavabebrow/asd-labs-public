#include "benchmark.hpp"
#include "corasick.hpp"
#include "naive.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <numeric>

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

void print_samples_and_stats(const std::string& label, const std::vector<double>& raw_samples) {
    Stats s = compute_stats(raw_samples);

    std::cerr << std::fixed << std::setprecision(4);
    std::cerr << "  " << label << " (";
    for (size_t i = 0; i < raw_samples.size(); ++i) {
        std::cerr << raw_samples[i];
        if (i + 1 < raw_samples.size()) {
            std::cerr << ", ";
        }
    }
    std::cerr << ") ms\n";

    std::cerr << "         min=" << s.min
              << "  max=" << s.max
              << "  median=" << s.median
              << "  mean=" << s.mean
              << " ms\n\n";
}

} // namespace

Stats compute_stats(std::vector<double> samples) {
    Stats s;
    if (samples.empty()) {
        return s;
    }
    std::sort(samples.begin(), samples.end());
    s.min = samples.front();
    s.max = samples.back();

    size_t n = samples.size();
    if (n % 2 == 1) {
        s.median = samples[n / 2];
    } else {
        s.median = (samples[n / 2 - 1] + samples[n / 2]) / 2.0;
    }

    double sum = std::accumulate(samples.begin(), samples.end(), 0.0);
    s.mean = sum / static_cast<double>(n);
    return s;
}

void run_benchmark(const std::string& method,
                   const std::vector<std::string>& signatures,
                   const std::string& data) {
    constexpr int WARMUP = 5;
    constexpr int RUNS = 5;
    const int ITERS = (method == "ac") ? 10 : 1;

    const double ticks_per_ms = get_ticks_per_ms();
    volatile uint64_t sink = 0;

    // 5 холостых (прогревочных) прогонов
    for (int w = 0; w < WARMUP; ++w) {
        if (method == "naive") {
            auto res = search_naive(signatures, data);
            if (!res.empty()) {
                sink += res[0].count;
            }
        } else {
            AhoCorasick ac;
            ac.build(signatures);
            auto res = ac.search(data);
            if (!res.empty()) {
                sink += res[0].count;
            }
        }
    }

    std::vector<double> build_ms;
    std::vector<double> search_ms;
    build_ms.reserve(RUNS);
    search_ms.reserve(RUNS);

    for (int i = 0; i < RUNS; ++i) {
        if (method == "naive") {
            uint64_t t1 = read_cpu_ticks();
            for (int k = 0; k < ITERS; ++k) {
                auto res = search_naive(signatures, data);
                if (!res.empty()) {
                    sink += res[0].count;
                }
            }
            uint64_t t2 = read_cpu_ticks();

            double ms_per_iter = (static_cast<double>(t2 - t1) / static_cast<double>(ITERS)) / ticks_per_ms;
            search_ms.push_back(ms_per_iter);
        } else {
            // Замер построения автомата
            uint64_t t1 = read_cpu_ticks();
            for (int k = 0; k < ITERS; ++k) {
                AhoCorasick ac;
                ac.build(signatures);
                sink += static_cast<uint64_t>(signatures.size());
            }
            uint64_t t2 = read_cpu_ticks();
            double build_per_iter = (static_cast<double>(t2 - t1) / static_cast<double>(ITERS)) / ticks_per_ms;
            build_ms.push_back(build_per_iter);

            // Замер чистого поиска
            AhoCorasick ac;
            ac.build(signatures);
            uint64_t t3 = read_cpu_ticks();
            for (int k = 0; k < ITERS; ++k) {
                auto res = ac.search(data);
                if (!res.empty()) {
                    sink += res[0].count;
                }
            }
            uint64_t t4 = read_cpu_ticks();
            double search_per_iter = (static_cast<double>(t4 - t3) / static_cast<double>(ITERS)) / ticks_per_ms;
            search_ms.push_back(search_per_iter);
        }
    }

    (void)sink;

    std::cerr << "[BENCH] method=" << method
              << "  signatures=" << signatures.size()
              << "  data_bytes=" << data.size()
              << "  iters=" << ITERS << "\n\n";

    if (method == "ac") {
        print_samples_and_stats("build ", build_ms);
    }
    print_samples_and_stats("search", search_ms);
}
