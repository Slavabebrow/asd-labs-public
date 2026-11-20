#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <functional>

using HashFunc = std::function<uint64_t(const std::string&)>;

uint64_t hash_djb2(const std::string& s);

class HashTable {
private:
    struct Node {
        std::string key;
        uint32_t value;
        Node* next;
        Node(std::string k, uint32_t v, Node* n)
            : key(std::move(k)), value(v), next(n) {}
    };

    std::vector<Node*> buckets_;
    size_t size_ = 0;
    size_t rehash_count_ = 0;
    double max_load_factor_;
    HashFunc hasher_;

    void rehash();
    void clear_buckets();

public:
    struct TableStats {
        size_t vocab_size;
        size_t buckets;
        double load_factor;
        double avg_chain_all;      // Средняя по всем корзинам (= load_factor)
        double avg_chain_nonempty; // Средняя по непустым корзинам
        size_t max_chain_len;
        size_t rehash_count;
    };

    explicit HashTable(HashFunc hasher = hash_djb2, size_t initial_buckets = 1024, double max_lf = 0.85);
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    uint32_t get_or_insert(const std::string& key, uint32_t& next_id);
    bool find(const std::string& key, uint32_t& out_val) const;
    TableStats get_stats() const;
};
