#pragma once
#include "dict.hpp"

class BST : public IDict {
private:
    struct Node {
        std::string key;
        int64_t value;
        Node* left = nullptr;
        Node* right = nullptr;
        Node(std::string k, int64_t v) : key(std::move(k)), value(v) {}
    };

    Node* root_ = nullptr;
    size_t size_ = 0;

    void clear_iterative();

public:
    BST() = default;
    ~BST() override;

    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    InsertResult insert(const std::string& key, int64_t value) override;
    bool find(const std::string& key, int64_t& out_value) const override;
    bool erase(const std::string& key) override;
    void in_order(const std::function<void(const std::string&, int64_t)>& callback) const override;
    size_t size() const override { return size_; }
};
