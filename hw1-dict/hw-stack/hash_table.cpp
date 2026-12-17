#include "hash_table.hpp"
#include <algorithm>
#include <utility>

uint64_t hash_djb2(const std::string& s) {
    uint64_t h = 5381;
    for (unsigned char c : s) {
        h = ((h << 5) + h) + c; // то же самое, что h * 33 + c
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

InsertResult HashTable::insert(const std::string& key, int64_t value) {
    size_t mask = buckets_.size() - 1;
    size_t idx = hasher_(key) & mask;

    for (Node* cur = buckets_[idx]; cur; cur = cur->next) {
        if (cur->key == key) {
            cur->value = value;
            return InsertResult::UPDATED;
        }
    }

    if (static_cast<double>(size_ + 1) / buckets_.size() > max_load_factor_) {
        rehash();
        mask = buckets_.size() - 1;
        idx = hasher_(key) & mask;
    }

    buckets_[idx] = new Node(key, value, buckets_[idx]);
    ++size_;
    return InsertResult::INSERTED;
}

bool HashTable::find(const std::string& key, int64_t& out_value) const {
    size_t mask = buckets_.size() - 1;
    size_t idx = hasher_(key) & mask;
    for (Node* cur = buckets_[idx]; cur; cur = cur->next) {
        if (cur->key == key) {
            out_value = cur->value;
            return true;
        }
    }
    return false;
}

bool HashTable::erase(const std::string& key) {
    size_t mask = buckets_.size() - 1;
    size_t idx = hasher_(key) & mask;
    Node* prev = nullptr;
    Node* cur = buckets_[idx];

    while (cur) {
        if (cur->key == key) {
            if (prev) prev->next = cur->next;
            else buckets_[idx] = cur->next;
            delete cur;
            --size_;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

void HashTable::in_order(const std::function<void(const std::string&, int64_t)>& callback) const {
    std::vector<const Node*> nodes;
    nodes.reserve(size_);
    for (Node* head : buckets_) {
        for (Node* cur = head; cur; cur = cur->next) {
            nodes.push_back(cur);
        }
    }
    std::sort(nodes.begin(), nodes.end(), [](const Node* a, const Node* b) {
        return a->key < b->key;
    });
    for (const Node* n : nodes) {
        callback(n->key, n->value);
    }
}
