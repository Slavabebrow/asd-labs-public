#pragma once
#include "dict.hpp"
#include <vector>
#include <functional>

using HashFunc = std::function<uint64_t(const std::string&)>;

uint64_t hash_djb2(const std::string& s);

class HashTable : public IDict {
private:
    struct Node {
        std::string key;
        int64_t value;
        Node* next;
        Node(std::string k, int64_t v, Node* n)
            : key(std::move(k)), value(v), next(n) {}
    };

    std::vector<Node*> buckets_;
    size_t size_ = 0;
    double max_load_factor_;
    HashFunc hasher_;

    void rehash();
    void clear_buckets();

public:
    explicit HashTable(HashFunc hasher = hash_djb2, size_t initial_buckets = 16, double max_lf = 0.85);
    ~HashTable() override;

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    InsertResult insert(const std::string& key, int64_t value) override;
    bool find(const std::string& key, int64_t& out_value) const override;
    bool erase(const std::string& key) override;
    void in_order(const std::function<void(const std::string&, int64_t)>& callback) const override;
    size_t size() const override { return size_; }
};
