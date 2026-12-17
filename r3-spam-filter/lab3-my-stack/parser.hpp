#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "hash_table.hpp"

struct TrainEmail {
    size_t line_num;
    std::string label;
    std::vector<uint32_t> word_ids;
};

struct ParseError {
    size_t line_num;
    std::string code;
};

struct Dataset {
    uint32_t k = 0;
    std::vector<TrainEmail> train;
    std::vector<std::string> queries;
    std::vector<ParseError> errors;
    bool fatal_header_error = false;
    ParseError header_error;
};

std::vector<uint32_t> tokenize_and_encode(
    const std::string& text,
    HashTable& dict,
    uint32_t& next_train_id,
    bool is_train
);

Dataset parse_input_file(const std::string& filepath, HashTable& dict, uint32_t& next_train_id);

Dataset parse_input_string(const std::string& content, HashTable& dict, uint32_t& next_train_id);
Dataset parse_input_file(const std::string& filepath, HashTable& dict, uint32_t& next_train_id);
