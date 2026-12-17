#include "kpp.hpp"
#include "heap.hpp"
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <unordered_map>

namespace {

size_t count_intersection(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) {
    size_t i = 0;
    size_t j = 0;
    size_t inter = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) {
            ++inter;
            ++i;
            ++j;
        } else if (a[i] < b[j]) {
            ++i;
        } else {
            ++j;
        }
    }
    return inter;
}

double calc_distance(
    const std::vector<uint32_t>& a,
    const std::vector<uint32_t>& b,
    MetricType metric
) {
    size_t inter = count_intersection(a, b);
    if (metric == MetricType::SYM_DIFF) {
        size_t sym_diff = (a.size() - inter) + (b.size() - inter);
        return static_cast<double>(sym_diff);
    } else {
        size_t union_sz = a.size() + b.size() - inter;
        if (union_sz == 0) return 0.0;
        double jaccard_sim = static_cast<double>(inter) / static_cast<double>(union_sz);
        return 1.0 - jaccard_sim;
    }
}

} // namespace

void compute_candidates(
    const std::vector<uint32_t>& query_ids,
    const std::vector<TrainEmail>& train,
    MetricType metric,
    std::vector<Candidate>& out_candidates
) {
    out_candidates.resize(train.size());
    for (size_t i = 0; i < train.size(); ++i) {
        out_candidates[i].train_idx = i;
        out_candidates[i].line_num = train[i].line_num;
        out_candidates[i].dist = calc_distance(query_ids, train[i].word_ids, metric);
    }
}

std::vector<Candidate> select_top_k(
    std::vector<Candidate>& candidates,
    uint32_t k,
    SelectMethod method
) {
    if (candidates.empty() || k == 0) return {};
    size_t take = std::min<size_t>(k, candidates.size());

    if (method == SelectMethod::SORT) {
        std::sort(candidates.begin(), candidates.end());
        return std::vector<Candidate>(candidates.begin(), candidates.begin() + take);
    }

    if (method == SelectMethod::HEAP) {
        BinaryHeap<Candidate> heap;
        heap.reserve(take);
        for (const auto& cand : candidates) {
            if (heap.size() < take) {
                heap.push(cand);
            } else if (cand < heap.top()) {
                heap.replace_top(cand);
            }
        }
        std::vector<Candidate> res(heap.size());
        for (size_t i = heap.size(); i > 0; --i) {
            res[i - 1] = heap.pop();
        }
        return res;
    }

    // SelectMethod::SELECT (Quickselect через std::nth_element)
    std::nth_element(candidates.begin(), candidates.begin() + (take - 1), candidates.end());
    std::vector<Candidate> res(candidates.begin(), candidates.begin() + take);
    std::sort(res.begin(), res.end());
    return res;
}

std::string vote_label(
    const std::vector<Candidate>& neighbors,
    const std::vector<TrainEmail>& train
) {
    if (neighbors.empty()) return "-";

    struct VoteStats {
        size_t count = 0;
        double dist_sum = 0.0;
        size_t first_line = SIZE_MAX;
    };

    std::unordered_map<std::string, VoteStats> tally;
    for (const auto& nb : neighbors) {
        const std::string& lbl = train[nb.train_idx].label;
        tally[lbl].count += 1;
        tally[lbl].dist_sum += nb.dist;
        if (nb.line_num < tally[lbl].first_line) {
            tally[lbl].first_line = nb.line_num;
        }
    }

    std::string best_label;
    VoteStats best_stats;
    bool first = true;

    for (const auto& kv : tally) {
        const std::string& lbl = kv.first;
        const VoteStats& st = kv.second;
        if (first ||
            st.count > best_stats.count ||
            (st.count == best_stats.count && st.dist_sum < best_stats.dist_sum) ||
            (st.count == best_stats.count && st.dist_sum == best_stats.dist_sum && st.first_line < best_stats.first_line)) {
            best_label = lbl;
            best_stats = st;
            first = false;
        }
    }
    return best_label;
}


void evaluate_three_classes(
    const std::vector<TrainEmail>& train,
    uint32_t k,
    SelectMethod method,
    MetricType metric
) {
    if (train.size() < 2) return;

    size_t correct = 0;
    std::vector<Candidate> candidates;
    candidates.reserve(train.size() - 1);

    for (size_t i = 0; i < train.size(); ++i) {
        candidates.clear();
        for (size_t j = 0; j < train.size(); ++j) {
            if (i == j) continue;
            Candidate c;
            c.train_idx = j;
            c.line_num = train[j].line_num;
            c.dist = calc_distance(train[i].word_ids, train[j].word_ids, metric);
            candidates.push_back(c);
        }
        auto neighbors = select_top_k(candidates, k, method);
        std::string pred = vote_label(neighbors, train);
        if (pred == train[i].label) ++correct;
    }

    double acc = 100.0 * static_cast<double>(correct) / static_cast<double>(train.size());
    std::cerr << std::fixed << std::setprecision(2);
    std::cerr << "[EVAL Leave-One-Out] Accuracy: " << acc << "% (" << correct << "/" << train.size() << ")\n";
}
