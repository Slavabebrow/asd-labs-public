#include "parser.hpp"
#include <fstream>

namespace {

inline bool is_whitespace_only(const std::string& s) {
    for (unsigned char c : s) {
        if (c != ' ' && c != '\t') {
            return false;
        }
    }
    return true;
}

inline std::string trim_spaces_tabs(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t')) {
        --end;
    }
    return s.substr(start, end - start);
}

} // namespace

ParsedInput parse_input_file(const std::string& filepath) {
    ParsedInput res;

    std::ifstream in(filepath, std::ios::binary | std::ios::ate);
    if (!in) {
        res.is_valid = false;
        res.error_line = 1;
        return res; 
    }

    std::streamsize size = in.tellg();
    in.seekg(0, std::ios::beg);

    std::string content;
    if (size > 0) {
        content.resize(static_cast<size_t>(size));
        if (!in.read(&content[0], size)) {
            res.is_valid = false;
            res.error_line = 1;
            return res;
        }
    }

    size_t pos = 0;
    size_t line_num = 0;
    bool found_header = false;
    bool found_data = false;

    while (pos < content.size()) {
        ++line_num;
        size_t nl = content.find('\n', pos);
        bool has_nl = (nl != std::string::npos);

        size_t line_end = has_nl ? nl : content.size();
        size_t next_pos = has_nl ? nl + 1 : content.size();

        std::string line = content.substr(pos, line_end - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (!found_header) {
            if (is_whitespace_only(line)) {
                pos = next_pos;
                continue;
            }
            if (trim_spaces_tabs(line) == "SIGNATURES") {
                found_header = true;
            } else {
                res.is_valid = false;
                res.error_line = line_num;
                return res;
            }
        } else {
            if (line == "DATA") {
                found_data = true;
                if (has_nl) {
                    res.data = content.substr(next_pos);
                } else {
                    res.data.clear();
                }
                break;
            }
            if (!line.empty()) {
                res.signatures.push_back(std::move(line));
            }
        }

        pos = next_pos;
    }

    if (!found_header || !found_data) {
        res.is_valid = false;
        res.error_line = line_num + 1;
        return res;
    }

    res.is_valid = true;
    return res;
}
