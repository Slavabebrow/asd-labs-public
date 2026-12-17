#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <memory>
#include <cstdint>
#include <limits>
#include <chrono>
#include <algorithm>
#include <iomanip>
#include "dict.hpp"
#include "hash_table.hpp"
#include "bst.hpp"
#include "avl.hpp"

namespace {

bool is_ws(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

bool is_digits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

std::vector<std::string> split_tokens(const std::string& line) {
    std::vector<std::string> tokens;
    size_t i = 0;
    size_t n = line.size();
    while (i < n) {
        while (i < n && is_ws(line[i])) ++i;
        if (i >= n) break;
        size_t start = i;
        while (i < n && !is_ws(line[i])) ++i;
        tokens.push_back(line.substr(start, i - start));
    }
    return tokens;
}

bool is_valid_key(const std::string& key) {
    if (key.empty() || key.size() > 256) return false;
    for (unsigned char c : key) {
        if (c <= 0x20 || c == 0x7F) return false;
    }
    return true;
}

bool parse_int64(const std::string& s, int64_t& out_val) {
    if (s.empty()) return false;
    size_t i = 0;
    bool neg = false;
    if (s[0] == '-') {
        neg = true;
        i = 1;
        if (i == s.size()) return false;
    } else if (s[0] == '+') {
        return false;
    }

    uint64_t limit = neg
        ? (static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) + 1ULL)
        : static_cast<uint64_t>(std::numeric_limits<int64_t>::max());

    uint64_t acc = 0;
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (c < '0' || c > '9') return false;
        uint64_t digit = static_cast<uint64_t>(c - '0');
        if (acc > (limit - digit) / 10ULL) return false;
        acc = acc * 10ULL + digit;
    }

    if (neg) {
        if (acc == limit) out_val = std::numeric_limits<int64_t>::min();
        else out_val = -static_cast<int64_t>(acc);
    } else {
        out_val = static_cast<int64_t>(acc);
    }
    return true;
}

std::unique_ptr<IDict> create_dict(const std::string& impl) {
    if (impl == "hash") return std::make_unique<HashTable>(hash_djb2);
    if (impl == "bst") return std::make_unique<BST>();
    if (impl == "tree") return std::make_unique<AVLTree>();
    return nullptr;
}

struct ParsedCmd {
    enum Type { INVALID, INSERT, FIND, ERASE, SIZE, DUMP } type = INVALID;
    std::string key;
    int64_t val = 0;
};

} // namespace
int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string impl;
    std::string input_path;
    std::string output_path;
    int bench_repeats = 0;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--impl" && i + 1 < argc) {
            impl = argv[++i];
        } else if (arg == "--bench") {
            if (i + 1 < argc && is_digits(argv[i + 1])) {
                bench_repeats = std::max(1, std::stoi(argv[++i]));
            } else {
                bench_repeats = 7;
            }
        } else if (input_path.empty()) {
            input_path = arg;
        } else if (output_path.empty()) {
            output_path = arg;
        }
    }

    if (impl.empty() || input_path.empty() || output_path.empty()) {
        std::cerr << "Usage: " << argv[0] << " --impl <hash|bst|tree> <input> <output> [--bench [repeats]]\n";
        return 1;
    }

    auto dict = create_dict(impl);
    if (!dict) {
        std::cerr << "Unknown impl: " << impl << "\n";
        return 1;
    }

    std::ifstream in(input_path, std::ios::binary);
    if (!in.is_open()) return 1;


    std::vector<ParsedCmd> commands;
    std::string line;
    while (std::getline(in, line)) {
        auto tokens = split_tokens(line);
        if (tokens.empty()) continue;

        ParsedCmd pc;
        const std::string& cmd = tokens[0];
        if (cmd == "INSERT" && tokens.size() == 3 && is_valid_key(tokens[1]) && parse_int64(tokens[2], pc.val)) {
            pc.type = ParsedCmd::INSERT;
            pc.key = std::move(tokens[1]);
        } else if (cmd == "FIND" && tokens.size() == 2 && is_valid_key(tokens[1])) {
            pc.type = ParsedCmd::FIND;
            pc.key = std::move(tokens[1]);
        } else if (cmd == "ERASE" && tokens.size() == 2 && is_valid_key(tokens[1])) {
            pc.type = ParsedCmd::ERASE;
            pc.key = std::move(tokens[1]);
        } else if (cmd == "SIZE" && tokens.size() == 1) {
            pc.type = ParsedCmd::SIZE;
        } else if (cmd == "DUMP" && tokens.size() == 1) {
            pc.type = ParsedCmd::DUMP;
        } else {
            pc.type = ParsedCmd::INVALID;
        }
        commands.push_back(std::move(pc));
    }
    in.close();


    using Clock = std::chrono::steady_clock;
    auto run_once = [&]() -> double {
        auto d = create_dict(impl);
        volatile size_t sink = 0; 

        auto t0 = Clock::now();
        for (const auto& c : commands) {
            switch (c.type) {
                case ParsedCmd::INSERT:
                    sink += static_cast<size_t>(d->insert(c.key, c.val));
                    break;
                case ParsedCmd::FIND: {
                    int64_t v = 0;
                    if (d->find(c.key, v)) sink += static_cast<size_t>(v);
                    break;
                }
                case ParsedCmd::ERASE:
                    if (d->erase(c.key)) ++sink;
                    break;
                case ParsedCmd::SIZE:
                    sink += d->size();
                    break;
                case ParsedCmd::DUMP:
                    d->in_order([&sink](const std::string&, int64_t v) {
                        sink += static_cast<size_t>(v);
                    });
                    break;
                case ParsedCmd::INVALID:
                    break;
            }
        }
        auto t1 = Clock::now();
        (void)sink;
        return std::chrono::duration<double, std::milli>(t1 - t0).count();
    };

   
    if (bench_repeats > 0 && !commands.empty()) {
        run_once();
    }

    






    std::ofstream out(output_path, std::ios::binary);
    if (!out.is_open()) return 1;

    for (const auto& c : commands) {
        switch (c.type) {
            case ParsedCmd::INSERT: {
                InsertResult res = dict->insert(c.key, c.val);
                out << (res == InsertResult::INSERTED ? "NEW\n" : "UPDATED\n");
                break;
            }
            case ParsedCmd::FIND: {
                int64_t v = 0;
                if (dict->find(c.key, v)) out << v << "\n";
                else out << "NOT_FOUND\n";
                break;
            }
            case ParsedCmd::ERASE:
                out << (dict->erase(c.key) ? "ERASED\n" : "ABSENT\n");
                break;
            case ParsedCmd::SIZE:
                out << dict->size() << "\n";
                break;
            case ParsedCmd::DUMP:
                out << "DUMP " << dict->size() << "\n";
                dict->in_order([&out](const std::string& k, int64_t v) {
                    out << k << " " << v << "\n";
                });
                break;
            case ParsedCmd::INVALID:
                out << "BAD\n";
                break;
        }
    }
    out.close();


    if (bench_repeats > 0 && !commands.empty()) {
        std::vector<double> times;
        times.reserve(bench_repeats);
        for (int r = 0; r < bench_repeats; ++r) {
            times.push_back(run_once());
        }

        std::sort(times.begin(), times.end());
        double min_t = times.front();
        double max_t = times.back();
        double med_t = (bench_repeats % 2 == 1)
            ? times[bench_repeats / 2]
            : 0.5 * (times[bench_repeats / 2 - 1] + times[bench_repeats / 2]);

        std::cerr << std::fixed << std::setprecision(4);
        std::cerr << "\n== BENCHMARKS (" << impl << ", repeats =" << bench_repeats << ")   ==\n";
        std::cerr << "Commands: " << commands.size() << "\n";
        std::cerr << "Median:   " << med_t << " ms\n";
        std::cerr << "Min:      " << min_t << " ms\n";
        std::cerr << "Max:      " << max_t << " ms\n";
        std::cerr << "Spread:   " << (max_t - min_t) << " ms\n";
        std::cerr << "======================================\n\n";
    }

    return 0;
}
