#pragma once

#include "types.hpp"
#include <cstdint>
#include <string>
#include <vector>

class AhoCorasick {
public:
    void build(const std::vector<std::string>& signatures);
    std::vector<SearchResult> search(const std::string& data) const;

private:
    // Выравнивание по границе кэш-линии процессора (64 байта)
    struct alignas(64) Node {
        int32_t next[256];     // >= 0: обычный узел; < 0: узел (~next) содержит совпадения!
        int32_t exit_link = 0; // индекс следующего терминального узла
        int32_t out_head = -1; // голова списка ID сигнатур
    };

    std::vector<Node> trie_;
    std::vector<int32_t> out_next_;
    std::vector<uint32_t> sig_lengths_;
};
