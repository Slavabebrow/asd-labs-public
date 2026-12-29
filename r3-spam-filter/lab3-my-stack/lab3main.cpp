#include <iostream>
#include <fstream>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <numeric>
#include <iomanip>
#include <iterator>
#include "hash_table.hpp"
#include "parser.hpp"
#include "kpp.hpp"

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

bool is_digits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

} // namespace

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " --method <sort|heap|select> <input> <output> [--bench [repeats]] [--metric jaccard] [--eval]\n";
        return 1;
    }

    SelectMethod method = SelectMethod::SORT;
    std::string method_name = "sort";
    MetricType metric = MetricType::SYM_DIFF;
    int bench_repeats = 0;
    bool eval = false;
    std::string input_path;
    std::string output_path;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--method" && i + 1 < argc) {
            method_name = argv[++i];
            if (method_name == "sort") method = SelectMethod::SORT;
            else if (method_name == "heap") method = SelectMethod::HEAP;
            else if (method_name == "select") method = SelectMethod::SELECT;
            else return 1;
        } else if (arg == "--bench") {
            if (i + 1 < argc && is_digits(argv[i + 1])) {
                bench_repeats = std::max(1, std::stoi(argv[++i]));
            } else {
                bench_repeats = 5;
            }
        } else if (arg == "--eval") {
            eval = true;
        } else if (arg == "--metric" && i + 1 < argc) {
            std::string mt = argv[++i];
            if (mt == "jaccard") metric = MetricType::JACCARD;
        } else if (input_path.empty()) {
            input_path = arg;
        } else if (output_path.empty()) {
            output_path = arg;
        }
    }

    // 1. Загружаем файл в RAM (I/O диска не входит в замер)
    std::ifstream in(input_path, std::ios::binary);
    if (!in.is_open()) {
        std::ofstream out(output_path, std::ios::binary);
        if (out.is_open()) {
            out << "ERROR 1 bad_header\n";
        }
        return 0;
    }
    std::string file_content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    double ticks_per_ms = 1.0;
    volatile uint64_t sink = 0;

    // 2. Калибровка таймера и прогрев (5 холостых прогонов) перед замерами
    if (bench_repeats > 0) {
        ticks_per_ms = get_ticks_per_ms();
        for (int w = 0; w < 5; ++w) {
            HashTable warmup_dict(hash_djb2, 4096, 0.85);
            uint32_t warmup_id = 0;
            sink += parse_input_string(file_content, warmup_dict, warmup_id).train.size();
        }
    }

    // 3. Разбор текста и заполнение хеш-таблицы
    uint64_t tp0 = (bench_repeats > 0) ? read_cpu_ticks() : 0;
    HashTable dict(hash_djb2, 4096, 0.85);
    uint32_t next_train_id = 0;
    Dataset ds = parse_input_string(file_content, dict, next_train_id);
    uint64_t tp1 = (bench_repeats > 0) ? read_cpu_ticks() : 0;
    double parse_ms = (bench_repeats > 0) ? (static_cast<double>(tp1 - tp0) / ticks_per_ms) : 0.0;

    std::ofstream out(output_path, std::ios::binary);
    if (!out.is_open()) return 1;

    if (ds.fatal_header_error) {
        out << "ERROR " << ds.header_error.line_num << " " << ds.header_error.code << "\n";
        return 0;
    }

    for (const auto& err : ds.errors) {
        out << "ERROR " << err.line_num << " " << err.code << "\n";
    }

    std::vector<std::vector<uint32_t>> encoded_queries(ds.queries.size());
    for (size_t q_idx = 0; q_idx < ds.queries.size(); ++q_idx) {
        if (!ds.train.empty()) {
            encoded_queries[q_idx] = tokenize_and_encode(ds.queries[q_idx], dict, next_train_id, false);
        }
    }

    // 4. Основной рабочий прогон для записи ответа в выходной файл
    std::vector<Candidate> candidates;
    double dist_ms = 0.0;

    for (size_t q_idx = 0; q_idx < ds.queries.size(); ++q_idx) {
        if (ds.train.empty()) {
            out << "Q " << (q_idx + 1) << " -\n";
            continue;
        }

        uint64_t td0 = (bench_repeats > 0) ? read_cpu_ticks() : 0;
        compute_candidates(encoded_queries[q_idx], ds.train, metric, candidates);
        uint64_t td1 = (bench_repeats > 0) ? read_cpu_ticks() : 0;
        if (bench_repeats > 0) {
            dist_ms += static_cast<double>(td1 - td0) / ticks_per_ms;
        }

        std::vector<Candidate> neighbors = select_top_k(candidates, ds.k, method);

        std::string predicted = vote_label(neighbors, ds.train);
        out << "Q " << (q_idx + 1) << " " << predicted;
        for (const auto& nb : neighbors) {
            out << " " << nb.line_num << ":" << nb.dist;
        }
        out << "\n";
    }

    // 5. Чистый замер select_top_k (с прогревом и 5+ сериями)
    if (bench_repeats > 0 && !ds.train.empty() && !ds.queries.empty()) {
        // Предварительно считаем кандидатов для всех запросов, чтобы не включать это в таймер отбора
        std::vector<std::vector<Candidate>> base_candidates(ds.queries.size());
        for (size_t q_idx = 0; q_idx < ds.queries.size(); ++q_idx) {
            compute_candidates(encoded_queries[q_idx], ds.train, metric, base_candidates[q_idx]);
        }

        std::vector<Candidate> work_buf;

        // Прогрев select_top_k (5 холостых прогонов)
        for (int w = 0; w < 5; ++w) {
            for (size_t q_idx = 0; q_idx < ds.queries.size(); ++q_idx) {
                work_buf = base_candidates[q_idx];
                auto res = select_top_k(work_buf, ds.k, method);
                sink += res.size();
            }
        }

        std::vector<double> run_select_times;
        run_select_times.reserve(bench_repeats);

        for (int rep = 0; rep < bench_repeats; ++rep) {
            uint64_t total_ticks = 0;
            for (size_t q_idx = 0; q_idx < ds.queries.size(); ++q_idx) {
                work_buf = base_candidates[q_idx]; // копирование вне таймера

                uint64_t ts0 = read_cpu_ticks();
                auto res = select_top_k(work_buf, ds.k, method);
                uint64_t ts1 = read_cpu_ticks();

                sink += res.size();
                total_ticks += (ts1 - ts0);
            }
            run_select_times.push_back(static_cast<double>(total_ticks) / ticks_per_ms);
        }
        (void)sink;

        double sum_t = std::accumulate(run_select_times.begin(), run_select_times.end(), 0.0);
        double mean_t = sum_t / run_select_times.size();

        std::sort(run_select_times.begin(), run_select_times.end());
        double min_t = run_select_times.front();
        double max_t = run_select_times.back();
        double med_t = (bench_repeats % 2 == 1)
            ? run_select_times[bench_repeats / 2]
            : 0.5 * (run_select_times[bench_repeats / 2 - 1] + run_select_times[bench_repeats / 2]);

        double total_pipeline = parse_ms + dist_ms + med_t;
        auto st = dict.get_stats();

        std::cerr << std::fixed << std::setprecision(4);
        std::cerr << "\n================ BENCHMARK REPORT (" << method_name << ") ================\n";
        std::cerr << "Train emails (n): " << ds.train.size()
                  << " | Queries (q): " << ds.queries.size()
                  << " | k: " << ds.k
                  << " | Repeats: " << bench_repeats << "\n";
        std::cerr << "Select time (all queries): median = " << med_t << " ms"
                  << " | mean = " << mean_t << " ms"
                  << " | min = " << min_t << " ms"
                  << " | max = " << max_t << " ms\n";
        std::cerr << "Select time (1 query avg): " << (med_t / ds.queries.size()) << " ms ("
                  << ((med_t * 1000.0) / ds.queries.size()) << " us)\n";
        std::cerr << "\n--- Pipeline breakdown ---\n";
        std::cerr << "1. Parse + hash dict: " << parse_ms << " ms (" << (100.0 * parse_ms / total_pipeline) << "%)\n";
        std::cerr << "2. Compute distances: " << dist_ms << " ms (" << (100.0 * dist_ms / total_pipeline) << "%)\n";
        std::cerr << "3. Select top-k:      " << med_t << " ms (" << (100.0 * med_t / total_pipeline) << "%)\n";
        std::cerr << "\n--- Hash table stats (djb2 + chains) ---\n";
        std::cerr << "Vocab size:          " << st.vocab_size << "\n";
        std::cerr << "Buckets:             " << st.buckets << "\n";
        std::cerr << "Load factor:         " << st.load_factor << "\n";
        std::cerr << "Avg chain (nonempty):" << st.avg_chain_nonempty << "\n";
        std::cerr << "Max chain len:       " << st.max_chain_len << "\n";
        std::cerr << "Rehash count:        " << st.rehash_count << "\n";
        std::cerr << "===============================================================\n\n";
    }

    if (eval && !ds.train.empty()) {
        evaluate_three_classes(ds.train, ds.k, method, metric);
    }

    return 0;
}
