#include "parser.hpp"
#include <algorithm>
#include <fstream>

namespace {

bool is_ws(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\v' || ch == '\f';
}

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::string cur;
    for (char ch : line) {
        if (is_ws(ch)) {
            if (!cur.empty()) {
                tokens.push_back(cur);
                cur.clear();
            }
        } else {
            cur.push_back(ch);
        }
    }
    if (!cur.empty()) {
        tokens.push_back(cur);
    }
    return tokens;
}

bool is_valid_order(const std::string& s) {
    if (s.size() != 4) return false;
    std::string sorted = s;
    std::sort(sorted.begin(), sorted.end());
    return sorted == "DLRU";
}

} // namespace

bool parse_maze(const std::string& filename, MazeData& maze, std::string& error_msg) {
    std::ifstream in(filename, std::ios::binary);
    if (!in.is_open()) {
        error_msg = "ERROR 1 bad_header";
        return false;
    }

    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::vector<std::string> lines;

    if (!content.empty()) {
        std::string current_line;
        for (char ch : content) {
            if (ch == '\n') {
                lines.push_back(current_line);
                current_line.clear();
            } else {
                current_line.push_back(ch);
            }
        }
        if (!current_line.empty()) {
            lines.push_back(current_line);
        }
    }

    int total_lines = static_cast<int>(lines.size());
    bool header_found = false;
    size_t expected_cols = 0;
    int start_count = 0;
    int finish_count = 0;

    for (int i = 0; i < total_lines; ++i) {
        int line_num = i + 1;

        if (lines[i].find('\0') != std::string::npos) {
            error_msg = "ERROR " + std::to_string(line_num) + (header_found ? " bad_row" : " bad_header");
            return false;
        }

        std::vector<std::string> tokens = tokenize(lines[i]);
        if (tokens.empty()) {
            continue;
        }

        if (!header_found) {
            if (tokens.size() != 2 || tokens[0] != "ORDER" || !is_valid_order(tokens[1])) {
                error_msg = "ERROR " + std::to_string(line_num) + " bad_header";
                return false;
            }
            maze.order = tokens[1];
            header_found = true;
            continue;
        }

        if (expected_cols == 0) {
            expected_cols = tokens.size();
        } else if (tokens.size() != expected_cols) {
            error_msg = "ERROR " + std::to_string(line_num) + " bad_row";
            return false;
        }

        std::vector<int> row;
        row.reserve(tokens.size());
        int r_idx = static_cast<int>(maze.grid.size());

        for (size_t c_idx = 0; c_idx < tokens.size(); ++c_idx) {
            const std::string& tok = tokens[c_idx];
            int val = 0;
            if (tok == "4") val = 4;
            else if (tok == "2") val = 2;
            else if (tok == "10") val = 10;
            else if (tok == "9") val = 9;
            else {
                error_msg = "ERROR " + std::to_string(line_num) + " bad_row";
                return false;
            }

            if (val == 10) {
                start_count++;
                if (start_count > 1) {
                    error_msg = "ERROR " + std::to_string(line_num) + " bad_markers";
                    return false;
                }
                maze.start = {r_idx, static_cast<int>(c_idx)};
            } else if (val == 9) {
                finish_count++;
                if (finish_count > 1) {
                    error_msg = "ERROR " + std::to_string(line_num) + " bad_markers";
                    return false;
                }
                maze.finish = {r_idx, static_cast<int>(c_idx)};
            }

            row.push_back(val);
        }
        maze.grid.push_back(std::move(row));
    }

    if (!header_found) {
        error_msg = "ERROR " + std::to_string(total_lines + 1) + " bad_header";
        return false;
    }

    if (start_count != 1 || finish_count != 1) {
        error_msg = "ERROR " + std::to_string(total_lines + 1) + " bad_markers";
        return false;
    }

    return true;
}
