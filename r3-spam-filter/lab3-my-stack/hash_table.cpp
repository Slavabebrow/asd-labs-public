#include "hash_table.hpp"

uint64_t hash_djb2(const std::string& s) {
    uint64_t h = 5381;
    for (unsigned char c : s) {
        h = ((h << 5) + h) + c;
    }
    return h;
}

HashTable::HashTable(HashFunc hasher, size_t initial_buckets, double max_lf)
    : max_load_factor_(max_lf), hasher_(std::move(hasher)) {
    size_t cap = 16;
    while (cap < initial_buckets) cap <<= 1;
    buckets_.assign(cap, nullptr);
}

HashTable::~HashTable() {
    clear_buckets();
}

void HashTable::clear_buckets() {
    for (Node* head : buckets_) {
        while (head) {
            Node* tmp = head;
            head = head->next;
            delete tmp;
        }
    }
}

void HashTable::rehash() {
    ++rehash_count_;
    size_t new_cap = buckets_.size() * 2;
    std::vector<Node*> new_buckets(new_cap, nullptr);
    size_t mask = new_cap - 1;

    for (Node* head : buckets_) {
        while (head) {
            Node* next = head->next;
            size_t idx = hasher_(head->key) & mask;
            head->next = new_buckets[idx];
            new_buckets[idx] = head;
            head = next;
        }
    }
    buckets_ = std::move(new_buckets);
}

uint32_t HashTable::get_or_insert(const std::string& key, uint32_t& next_id) {
    size_t mask = buckets_.size() - 1;
    size_t idx = hasher_(key) & mask;

    for (Node* cur = buckets_[idx]; cur; cur = cur->next) {
        if (cur->key == key) return cur->value;
    }

    if (static_cast<double>(size_ + 1) / buckets_.size() > max_load_factor_) {
        rehash();
        mask = buckets_.size() - 1;
        idx = hasher_(key) & mask;
    }

    uint32_t assigned = next_id++;
    buckets_[idx] = new Node(key, assigned, buckets_[idx]);
    ++size_;
    return assigned;
}

bool HashTable::find(const std::string& key, uint32_t& out_val) const {
    size_t mask = buckets_.size() - 1;
    size_t idx = hasher_(key) & mask;
    for (Node* cur = buckets_[idx]; cur; cur = cur->next) {
        if (cur->key == key) {
            out_val = cur->value;
            return true;
        }
    }
    return false;
}

HashTable::TableStats HashTable::get_stats() const {
    size_t max_len = 0;
    size_t non_empty = 0;
    for (Node* head : buckets_) {
        size_t len = 0;
        for (Node* cur = head; cur; cur = cur->next) ++len;
        if (len > 0) ++non_empty;
        if (len > max_len) max_len = len;
    }
    double lf = buckets_.empty() ? 0.0 : static_cast<double>(size_) / buckets_.size();
    double avg_nonempty = non_empty == 0 ? 0.0 : static_cast<double>(size_) / non_empty;
    return {size_, buckets_.size(), lf, lf, avg_nonempty, max_len, rehash_count_};
}
