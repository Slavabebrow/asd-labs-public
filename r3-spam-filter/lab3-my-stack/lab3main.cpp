#include <iostream>
#include <fstream>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <iterator>
#include "hash_table.hpp"
#include "parser.hpp"
#include "kpp.hpp"

namespace {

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

    if (argc < 5) {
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
                bench_repeats = 7; 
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

    using Clock = std::chrono::steady_clock;

    // 1. Сначала целиком загружаем файл в оперативную память (без замера I/O диска)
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

    // 2. Прогрев (warm-up) перед бенчмарком, чтобы страницы памяти легли в кеш CPU
    if (bench_repeats > 0) {
        HashTable warmup_dict(hash_djb2, 4096, 0.85);
        uint32_t warmup_id = 0;
        volatile size_t sink = parse_input_string(file_content, warmup_dict, warmup_id).train.size();
        (void)sink;
    }

    // 3. Чистый замер разбора текста и заполнения хеш-таблицы уже из RAM
    auto t_parse_start = Clock::now();
    HashTable dict(hash_djb2, 4096, 0.85);
    uint32_t next_train_id = 0;
    Dataset ds = parse_input_string(file_content, dict, next_train_id);
    auto t_parse_end = Clock::now();
    double parse_ms = std::chrono::duration<double, std::milli>(t_parse_end - t_parse_start).count();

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

    std::vector<Candidate> candidates;
    double first_dist_ms = 0.0;
    double first_select_ms = 0.0;

    for (size_t q_idx = 0; q_idx < ds.queries.size(); ++q_idx) {
        if (ds.train.empty()) {
            out << "Q " << (q_idx + 1) << " -\n";
            continue;
        }

        auto td0 = Clock::now();
        compute_candidates(encoded_queries[q_idx], ds.train, metric, candidates);
        auto td1 = Clock::now();
        first_dist_ms += std::chrono::duration<double, std::milli>(td1 - td0).count();

        auto ts0 = Clock::now();
        std::vector<Candidate> neighbors = select_top_k(candidates, ds.k, method);
        auto ts1 = Clock::now();
        first_select_ms += std::chrono::duration<double, std::milli>(ts1 - ts0).count();

        std::string predicted = vote_label(neighbors, ds.train);
        out << "Q " << (q_idx + 1) << " " << predicted;
        for (const auto& nb : neighbors) {
            out << " " << nb.line_num << ":" << nb.dist;
        }
        out << "\n";
    }

    if (bench_repeats > 0 && !ds.train.empty() && !ds.queries.empty()) {
        std::vector<double> run_select_times;
        run_select_times.reserve(bench_repeats);
        run_select_times.push_back(first_select_ms);

        for (int rep = 1; rep < bench_repeats; ++rep) {
            double rep_select_ms = 0.0;
            for (size_t q_idx = 0; q_idx < ds.queries.size(); ++q_idx) {
                compute_candidates(encoded_queries[q_idx], ds.train, metric, candidates);

                auto ts0 = Clock::now();
                volatile size_t sink = select_top_k(candidates, ds.k, method).size();
                (void)sink;
                auto ts1 = Clock::now();

                rep_select_ms += std::chrono::duration<double, std::milli>(ts1 - ts0).count();
            }
            run_select_times.push_back(rep_select_ms);
        }

        std::sort(run_select_times.begin(), run_select_times.end());
        double min_t = run_select_times.front();
        double max_t = run_select_times.back();
        double med_t = (bench_repeats % 2 == 1)
            ? run_select_times[bench_repeats / 2]
            : 0.5 * (run_select_times[bench_repeats / 2 - 1] + run_select_times[bench_repeats / 2]);

        double total_pipeline = parse_ms + first_dist_ms + med_t;
        auto st = dict.get_stats();

        std::cerr << std::fixed << std::setprecision(4);
        std::cerr << "\n================ BENCHMARK REPORT (" << method_name << ") ================\n";
        std::cerr << "Train emails (n): " << ds.train.size()
                  << " | Queries (q): " << ds.queries.size()
                  << " | k: " << ds.k
                  << " | Repeats: " << bench_repeats << "\n";
        std::cerr << "Select time (all queries): median = " << med_t << " ms"
                  << " | min = " << min_t << " ms"
                  << " | max = " << max_t << " ms"
                  << " | spread = " << (max_t - min_t) << " ms\n";
        std::cerr << "Select time (1 query avg): " << (med_t / ds.queries.size()) << " ms\n";
        std::cerr << "\n--- progon ---\n";
        std::cerr << "1. slovar + parse: " << parse_ms << " ms (" << (100.0 * parse_ms / total_pipeline) << "%)\n";
        std::cerr << "2. length:         " << first_dist_ms << " ms (" << (100.0 * first_dist_ms / total_pipeline) << "%)\n";
        std::cerr << "3. k blish:        " << med_t << " ms (" << (100.0 * med_t / total_pipeline) << "%)\n";
        std::cerr << "\n--- my hash (djb2 + chains) ---\n";
        std::cerr << "size: " << st.vocab_size << "\n";
        std::cerr << "korzin:        " << st.buckets << "\n";
        std::cerr << "zapoln:   " << st.load_factor << "\n";
        std::cerr << "sr leight chains (zapoln): " << st.avg_chain_nonempty << "\n";
        std::cerr << "max leight chains (zapoln):       " << st.max_chain_len << "\n";
        std::cerr << "rehash:              " << st.rehash_count << "\n";
        std::cerr << "===============================================================\n\n";
    }

    if (eval && !ds.train.empty()) {
        evaluate_three_classes(ds.train, ds.k, method, metric);
    }

    return 0;
}
