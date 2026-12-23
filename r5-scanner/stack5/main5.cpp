#include "corasick.hpp"
#include "benchmark.hpp"
#include "naive.hpp"
#include "parser.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    std::string method;
    std::string input_path;
    std::string output_path;
    bool bench = false;

    std::vector<std::string> positional;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--method" && i + 1 < argc) {
            method = argv[++i];
        } else if (arg == "--bench") {
            bench = true;
        } else {
            positional.push_back(arg);
        }
    }

    if ((method != "naive" && method != "ac") || positional.size() != 2) {
        std::cerr << "Usage: " << argv[0] << " --method naive|ac [--bench] <input> <output>\n";
        return 1;
    }

    input_path = positional[0];
    output_path = positional[1];

    ParsedInput parsed = parse_input_file(input_path);

    std::ofstream out(output_path, std::ios::binary);
    if (!out) {
        std::cerr << "Cannot open output file: " << output_path << "\n";
        return 1;
    }

    if (!parsed.is_valid) {
        out << "ERROR " << parsed.error_line << " bad_header\n";
        return 0;
    }

    if (bench) {
        run_benchmark(method, parsed.signatures, parsed.data);
    }

    // Основной рабочий прогон для записи ответа в выходной файл
    std::vector<SearchResult> results;
    if (method == "naive") {
        results = search_naive(parsed.signatures, parsed.data);
    } else {
        AhoCorasick ac;
        ac.build(parsed.signatures);
        results = ac.search(parsed.data);
    }

    for (const auto& r : results) {
        out << r.count << ' ' << r.first_pos << '\n';
    }

    return 0;
}
