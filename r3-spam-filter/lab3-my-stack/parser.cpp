#include "parser.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iterator>

namespace {

std::string trim_ws(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
        --end;
    }
    return s.substr(start, end - start);
}

bool parse_k_line(const std::string& line, uint32_t& out_k) {
    if (line.size() < 3 || line[0] != 'K') return false;
    if (line[1] != ' ' && line[1] != '\t') return false;
    size_t i = 1;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    if (i == line.size()) return false;

    uint64_t val = 0;
    for (; i < line.size(); ++i) {
        if (line[i] < '0' || line[i] > '9') return false;
        val = val * 10 + (line[i] - '0');
        if (val > 1000000000ULL) return false;
    }
    if (val < 1) return false;
    out_k = static_cast<uint32_t>(val);
    return true;
}

bool is_valid_label(const std::string& lbl) {
    if (lbl.empty()) return false;
    for (char c : lbl) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') return false;
    }
    return true;
}

} // namespace

std::vector<uint32_t> tokenize_and_encode(
    const std::string& text,
    HashTable& dict,
    uint32_t& next_train_id,
    bool is_train
) {
    std::vector<uint32_t> ids;
    ids.reserve(text.size() / 5 + 1);

    std::string word;
    word.reserve(32);

    uint32_t local_unknown_id = next_train_id;
    HashTable local_query_dict(hash_djb2, 64, 0.85);

    auto flush_word = [&]() {
        if (word.empty()) return;
        uint32_t id = 0;
        if (is_train) {
            id = dict.get_or_insert(word, next_train_id);
        } else {
            if (!dict.find(word, id)) {
                id = local_query_dict.get_or_insert(word, local_unknown_id);
            }
        }
        ids.push_back(id);
        word.clear();
    };

    const size_t n = text.size();
    size_t i = 0;
    while (i < n) {
        uint8_t b = static_cast<uint8_t>(text[i]);
        if (b >= 0x30 && b <= 0x39) {
            word.push_back(static_cast<char>(b));
            ++i;
        } else if (b >= 0x61 && b <= 0x7A) {
            word.push_back(static_cast<char>(b));
            ++i;
        } else if (b >= 0x41 && b <= 0x5A) {
            word.push_back(static_cast<char>(b + 0x20));
            ++i;
        } else if (b == 0xD0 && i + 1 < n) {
            uint8_t b2 = static_cast<uint8_t>(text[i + 1]);
            if (b2 >= 0xB0 && b2 <= 0xBF) {
                word.push_back(static_cast<char>(0xD0));
                word.push_back(static_cast<char>(b2));
                i += 2;
            } else if (b2 >= 0x90 && b2 <= 0x9F) {
                word.push_back(static_cast<char>(0xD0));
                word.push_back(static_cast<char>(b2 + 0x20));
                i += 2;
            } else if (b2 >= 0xA0 && b2 <= 0xAF) {
                word.push_back(static_cast<char>(0xD1));
                word.push_back(static_cast<char>(b2 - 0x20));
                i += 2;
            } else if (b2 == 0x81) {
                word.push_back(static_cast<char>(0xD1));
                word.push_back(static_cast<char>(0x91));
                i += 2;
            } else {
                flush_word();
                ++i;
            }
        } else if (b == 0xD1 && i + 1 < n) {
            uint8_t b2 = static_cast<uint8_t>(text[i + 1]);
            if ((b2 >= 0x80 && b2 <= 0x8F) || b2 == 0x91) {
                word.push_back(static_cast<char>(0xD1));
                word.push_back(static_cast<char>(b2));
                i += 2;
            } else {
                flush_word();
                ++i;
            }
        } else {
            flush_word();
            ++i;
        }
    }
    flush_word();

    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return ids;
}

Dataset parse_input_string(const std::string& content, HashTable& dict, uint32_t& next_train_id) {
    Dataset ds;
    std::istringstream in(content);

    enum class State { EXPECT_K, EXPECT_TRAIN, IN_TRAIN, IN_QUERY };
    State state = State::EXPECT_K;

    std::string raw_line;
    size_t line_num = 0;

    while (std::getline(in, raw_line)) {
        ++line_num;
        std::string trimmed = trim_ws(raw_line);
        if (trimmed.empty()) continue;

        if (state == State::EXPECT_K) {
            if (!parse_k_line(trimmed, ds.k)) {
                ds.fatal_header_error = true;
                ds.header_error = {line_num, "bad_header"};
                return ds;
            }
            state = State::EXPECT_TRAIN;
        } else if (state == State::EXPECT_TRAIN) {
            if (trimmed != "TRAIN") {
                ds.fatal_header_error = true;
                ds.header_error = {line_num, "bad_header"};
                return ds;
            }
            state = State::IN_TRAIN;
        } else if (state == State::IN_TRAIN) {
            if (trimmed == "QUERY") {
                state = State::IN_QUERY;
                continue;
            }
            size_t sep = raw_line.find("||");
            if (sep == std::string::npos) {
                ds.errors.push_back({line_num, "bad_train_line"});
                continue;
            }
            std::string label = trim_ws(raw_line.substr(0, sep));
            if (!is_valid_label(label)) {
                ds.errors.push_back({line_num, "bad_train_line"});
                continue;
            }
            std::string text = raw_line.substr(sep + 2);
            if (!text.empty() && text.back() == '\r') text.pop_back();

            TrainEmail email;
            email.line_num = line_num;
            email.label = std::move(label);
            email.word_ids = tokenize_and_encode(text, dict, next_train_id, true);
            ds.train.push_back(std::move(email));
        } else {
            if (!raw_line.empty() && raw_line.back() == '\r') raw_line.pop_back();
            ds.queries.push_back(std::move(raw_line));
        }
    }

    if (state == State::EXPECT_K || state == State::EXPECT_TRAIN) {
        ds.fatal_header_error = true;
        ds.header_error = {line_num + 1, "bad_header"};
    }
    return ds;
}

Dataset parse_input_file(const std::string& filepath, HashTable& dict, uint32_t& next_train_id) {
    std::ifstream in(filepath, std::ios::binary);
    if (!in.is_open()) {
        Dataset ds;
        ds.fatal_header_error = true;
        ds.header_error = {1, "bad_header"};
        return ds;
    }
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return parse_input_string(content, dict, next_train_id);
}
