#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "parser.hpp"

enum class SelectMethod {
    SORT,
    HEAP,
    SELECT
};

enum class MetricType {
    SYM_DIFF,
    JACCARD
};

struct Candidate {
    size_t train_idx;
    size_t line_num;
    double dist;

    bool operator<(const Candidate& other) const {
        if (dist != other.dist) return dist < other.dist;
        return line_num < other.line_num;
    }
};

void compute_candidates(
    const std::vector<uint32_t>& query_ids,
    const std::vector<TrainEmail>& train,
    MetricType metric,
    std::vector<Candidate>& out_candidates
);

std::vector<Candidate> select_top_k(
    std::vector<Candidate>& candidates,
    uint32_t k,
    SelectMethod method
);

std::string vote_label(
    const std::vector<Candidate>& neighbors,
    const std::vector<TrainEmail>& train
);

void evaluate_three_classes(
    const std::vector<TrainEmail>& train,
    uint32_t k,
    SelectMethod method,
    MetricType metric
);
