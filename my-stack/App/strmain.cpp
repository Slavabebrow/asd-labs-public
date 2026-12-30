#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

#include "../handler/h_error.hpp"
#include "../handler/h_output.hpp"
#include "../structure/h_hach.hpp"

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
    struct timespec ts1, ts2, req = {0, 20000000L};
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

size_t count_tokens(const std::string& line) {
    std::stringstream ss(line);
    std::string tok;
    size_t cnt = 0;
    while (ss >> tok && cnt < 4) {
        ++cnt;
    }
    return cnt;
}

struct StackFrame {
    std::string name;
    size_t line;
};

struct RunStats {
    size_t completed_sessions = 0;
    size_t peak_users = 0;
    size_t peak_line = 0;
    unsigned long long total_duration = 0;
    bool has_timestamps = false;
};

// Базовый уровень: один общий вложенный стек
RunStats process_base(const std::vector<std::string>& lines, ErrorLog& logger) {
    OutPutFile parser;
    std::vector<StackFrame> session_stack;
    size_t completed = 0;

    for (const auto& line : lines) {
        size_t toks = count_tokens(line);
        if (toks == 0) {
            parser.increaseLineCount();
            continue;
        }
        if (toks != 2) {
            parser.increaseLineCount();
            logger.add_first_error(parser.getLineCount(), "bad_event");
            continue;
        }

        IO_Name mypair = parser.inputArg(line, logger);
        size_t current_line_num = parser.getLineCount();

        if (mypair.arg == 1) { // LOGIN
            session_stack.push_back({mypair.name, current_line_num});
        } else if (mypair.arg == 0) { // LOGOUT
            if (session_stack.empty()) {
                logger.add_first_error(current_line_num, "logout_without_login");
            } else if (session_stack.back().name != mypair.name) {
                logger.add_first_error(current_line_num, "order_violation");
            } else {
                session_stack.pop_back();
                completed++;
            }
        }
    }

    for (const auto& frame : session_stack) {
        logger.add_end_error(frame.line, "session_not_closed");
    }

    return {completed, 0, 0, 0, false};
}

// Повышенный уровень (--advance): пересекающиеся сессии (словарь стеков) + статистика
RunStats process_advance(const std::vector<std::string>& lines, ErrorLog& logger) {
    OutPutFile parser;
    MyFindList sessionManager;

    size_t current_active = 0;
    size_t peak_users = 0;
    size_t peak_line = 0;
    int expected_tokens = 0;
    unsigned long long prev_time = 0;
    bool has_prev_time = false;

    for (const auto& line : lines) {
        size_t toks = count_tokens(line);
        if (toks == 0) {
            parser.increaseLineCount();
            continue;
        }

        if (toks == 2 || toks == 3) {
            if (expected_tokens == 0) {
                expected_tokens = static_cast<int>(toks);
            } else if (static_cast<int>(toks) != expected_tokens) {
                parser.increaseLineCount();
                logger.add_first_error(parser.getLineCount(), "bad_event");
                continue;
            }
        }

        IO_Name mypair = parser.inputArg(line, logger);
        size_t current_line_num = parser.getLineCount();

        if (mypair.arg != -1) {
            if (expected_tokens == 3) {
                if (has_prev_time && mypair.time < prev_time) {
                    logger.add_first_error(current_line_num, "bad_event");
                    continue;
                }
                prev_time = mypair.time;
                has_prev_time = true;
            }

            if (mypair.arg == 1) { // LOGIN
                sessionManager.addUser(mypair.name, current_line_num, mypair.time);
                current_active++;
                if (current_active > peak_users) {
                    peak_users = current_active;
                    peak_line = current_line_num;
                }
            } else if (mypair.arg == 0) { // LOGOUT
                if (sessionManager.deleteUser(mypair.name, current_line_num, mypair.time, logger)) {
                    if (current_active > 0) current_active--;
                }
            }
        }
    }
    sessionManager.remainingSession(logger);

    return {
        sessionManager.getSessions(),
        peak_users,
        peak_line,
        sessionManager.getTotalDuration(),
        expected_tokens == 3
    };
}

} // namespace

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <input_file> <output_file> [--advance] [--bench [repeats]]\n";
        return 1;
    }

    std::string input_path;
    std::string output_path;
    bool advance_mode = false;
    int bench_repeats = 0;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--advance") {
            advance_mode = true;
        } else if (arg == "--bench") {
            if (i + 1 < argc && is_digits(argv[i + 1])) {
                bench_repeats = std::max(1, std::stoi(argv[++i]));
            } else {
                bench_repeats = 5;
            }
        } else if (input_path.empty()) {
            input_path = arg;
        } else if (output_path.empty()) {
            output_path = arg;
        }
    }

    if (input_path.empty() || output_path.empty()) {
        std::cerr << "Usage: " << argv[0] << " <input_file> <output_file> [--advance] [--bench [repeats]]\n";
        return 1;
    }

    std::ifstream file(input_path);
    if (!file.is_open()) {
        std::cerr << "File is not open: " << input_path << "\n";
        return 1;
    }

    std::vector<std::string> lines;
    std::string current_line;
    while (std::getline(file, current_line)) {
        if (!current_line.empty() && current_line.back() == '\r') {
            current_line.pop_back();
        }
        lines.push_back(current_line);
    }
    file.close();

    auto run_once = [&](ErrorLog& lg) -> RunStats {
        return advance_mode ? process_advance(lines, lg) : process_base(lines, lg);
    };

    // 1. Основной рабочий прогон для записи результата в выходной файл
    ErrorLog main_logger;
    RunStats stats = run_once(main_logger);

    std::ofstream outfile(output_path);
    if (!outfile.is_open()) {
        std::cerr << "Cannot open output file: " << output_path << "\n";
        return 1;
    }

    main_logger.print_all_error(outfile);
    outfile << "SESSIONS " << stats.completed_sessions << "\n";
    outfile.close();

    if (advance_mode) {
        std::cerr << "# stats: peak_concurrent=" << stats.peak_users << " at line=" << stats.peak_line << "\n";
        if (stats.has_timestamps) {
            double avg_duration = (stats.completed_sessions > 0)
                ? (static_cast<double>(stats.total_duration) / stats.completed_sessions)
                : 0.0;
            std::cerr << "# stats: avg_duration=" << std::fixed << std::setprecision(3) << avg_duration << "\n";
        }
    }

    // 2. Режим точных замеров через __rdtscp с прогревом
    if (bench_repeats > 0) {
        double ticks_per_ms = get_ticks_per_ms();
        volatile uint64_t sink = 0;

        for (int w = 0; w < 5; ++w) {
            ErrorLog warmup_logger;
            RunStats ws = run_once(warmup_logger);
            sink += ws.completed_sessions + ws.peak_users;
        }

        std::vector<double> run_times;
        run_times.reserve(bench_repeats);

        for (int rep = 0; rep < bench_repeats; ++rep) {
            ErrorLog bench_logger;
            uint64_t t0 = read_cpu_ticks();
            RunStats bs = run_once(bench_logger);
            uint64_t t1 = read_cpu_ticks();

            sink += bs.completed_sessions + bs.peak_users;
            run_times.push_back(static_cast<double>(t1 - t0) / ticks_per_ms);
        }
        (void)sink;

               double sum_t = std::accumulate(run_times.begin(), run_times.end(), 0.0);
        double mean_t = sum_t / run_times.size();

        std::sort(run_times.begin(), run_times.end());
        double min_t = run_times.front();
        double max_t = run_times.back();
        double med_t = (bench_repeats % 2 == 1)
            ? run_times[bench_repeats / 2]
            : 0.5 * (run_times[bench_repeats / 2 - 1] + run_times[bench_repeats / 2]);

        std::cerr << std::fixed << std::setprecision(4);
        std::cerr << "\n================ BENCHMARK REPORT (" << (advance_mode ? "Advance" : "Base") << ") ================\n";
        std::cerr << "Events (n): " << lines.size()
                  << " | Completed sessions: " << stats.completed_sessions
                  << " | Repeats: " << bench_repeats << "\n";
        std::cerr << "Processing time: median = " << med_t << " ms"
                  << " | mean = " << mean_t << " ms"
                  << " | min = " << min_t << " ms"
                  << " | max = " << max_t << " ms\n";
        std::cerr << "Time per event:  " << ((med_t * 1000.0) / std::max<size_t>(1, lines.size())) << " us\n";
        std::cerr << "===================================================================\n\n";
    }

    return 0;
}
