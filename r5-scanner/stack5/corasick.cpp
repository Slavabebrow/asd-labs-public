#include "corasick.hpp"
#include <cstring>
#include <vector>

void AhoCorasick::build(const std::vector<std::string>& signatures) {
    size_t total_len = 1;
    for (const auto& s : signatures) {
        total_len += s.size();
    }

    trie_.clear();
    trie_.reserve(total_len);
    trie_.emplace_back();
    std::memset(trie_[0].next, 0, sizeof(trie_[0].next));

    const size_t num_sigs = signatures.size();
    sig_lengths_.resize(num_sigs);
    out_next_.assign(num_sigs, -1);

    for (size_t id = 0; id < num_sigs; ++id) {
        const std::string& sig = signatures[id];
        sig_lengths_[id] = static_cast<uint32_t>(sig.size());
        if (sig.empty()) {
            continue;
        }

        int32_t v = 0;
        for (unsigned char ch : sig) {
            int32_t nxt = trie_[v].next[ch];
            if (nxt == 0) {
                nxt = static_cast<int32_t>(trie_.size());
                trie_[v].next[ch] = nxt;
                trie_.emplace_back();
                std::memset(trie_[nxt].next, 0, sizeof(trie_[nxt].next));
            }
            v = nxt;
        }
        out_next_[id] = trie_[v].out_head;
        trie_[v].out_head = static_cast<int32_t>(id);
    }

    const size_t num_nodes = trie_.size();
    std::vector<int32_t> fail_link(num_nodes, 0);
    std::vector<int32_t> q;
    q.reserve(num_nodes);

    for (int c = 0; c < 256; ++c) {
        int32_t u = trie_[0].next[c];
        if (u != 0) {
            fail_link[u] = 0;
            trie_[u].exit_link = 0;
            q.push_back(u);
        }
    }

    for (size_t head = 0; head < q.size(); ++head) {
        int32_t v = q[head];
        int32_t fail = fail_link[v];
        int32_t* __restrict v_next = trie_[v].next;
        const int32_t* __restrict fail_next = trie_[fail].next;

        for (int c = 0; c < 256; ++c) {
            int32_t u = v_next[c];
            if (u != 0) {
                int32_t f = fail_next[c];
                fail_link[u] = f;
                trie_[u].exit_link = (trie_[f].out_head != -1) ? f : trie_[f].exit_link;
                q.push_back(u);
            } else {
                v_next[c] = fail_next[c];
            }
        }
    }

    // Кодируем признак наличия совпадений прямо в старший бит (знак) переходов next[]
    std::vector<uint8_t> has_match(num_nodes, 0);
    for (size_t i = 1; i < num_nodes; ++i) {
        if (trie_[i].out_head != -1 || trie_[i].exit_link != 0) {
            has_match[i] = 1;
        }
    }

    for (size_t i = 0; i < num_nodes; ++i) {
        int32_t* __restrict nxt = trie_[i].next;
        for (int c = 0; c < 256; ++c) {
            int32_t target = nxt[c];
            if (has_match[target]) {
                nxt[c] = ~target; // делаем отрицательным (~target < 0)
            }
        }
    }
}

std::vector<SearchResult> AhoCorasick::search(const std::string& data) const {
    const size_t num_sigs = sig_lengths_.size();
    std::vector<SearchResult> results(num_sigs);
    if (trie_.empty() || num_sigs == 0) {
        return results;
    }

    const Node* __restrict trie_ptr = trie_.data();
    const int32_t* __restrict out_next_ptr = out_next_.data();
    const uint32_t* __restrict len_ptr = sig_lengths_.data();
    SearchResult* __restrict res_ptr = results.data();

    const uint8_t* __restrict text = reinterpret_cast<const uint8_t*>(data.data());
    const size_t n = data.size();

    int32_t v = 0;
    for (size_t i = 0; i < n; ++i) {
        v = trie_ptr[v].next[text[i]];

        // Горячий путь (99% итераций): v >= 0 -> ни одного совпадения, идём дальше за 1 такт!
        if (__builtin_expect(v < 0, 0)) {
            v = ~v; // восстанавливаем реальный индекс узла
            int32_t curr = (trie_ptr[v].out_head != -1) ? v : trie_ptr[v].exit_link;
            while (curr != 0) {
                for (int32_t id = trie_ptr[curr].out_head; id != -1; id = out_next_ptr[id]) {
                    if (res_ptr[id].count == 0) {
                        res_ptr[id].first_pos = static_cast<int64_t>(i + 1 - len_ptr[id]);
                    }
                    ++res_ptr[id].count;
                }
                curr = trie_ptr[curr].exit_link;
            }
        }
    }

    return results;
}
