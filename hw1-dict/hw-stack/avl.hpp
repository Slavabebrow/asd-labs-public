#pragma once
#include "dict.hpp"
#include <cstdint>

class AVLTree : public IDict {
private:
    struct Node {
        std::string key;
        int64_t value;
        int height = 1;
        Node* left = nullptr;
        Node* right = nullptr;
        Node(std::string k, int64_t v) : key(std::move(k)), value(v) {}
    };

    Node* root_ = nullptr;
    size_t size_ = 0;

    static int get_height(Node* p) { return p ? p->height : 0; }
    static int bfactor(Node* p) { return get_height(p->left) - get_height(p->right); }
    static void fix_height(Node* p);
    static Node* rotate_right(Node* p);
    static Node* rotate_left(Node* q);
    static Node* balance(Node* p);

    Node* insert_rec(Node* p, const std::string& key, int64_t value, InsertResult& res);
    static Node* find_min(Node* p);
    static Node* remove_min(Node* p);
    Node* erase_rec(Node* p, const std::string& key, bool& removed);
    static void clear_rec(Node* p);

public:
    AVLTree() = default;
    ~AVLTree() override { clear_rec(root_); }

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    InsertResult insert(const std::string& key, int64_t value) override;
    bool find(const std::string& key, int64_t& out_value) const override;
    bool erase(const std::string& key) override;
    void in_order(const std::function<void(const std::string&, int64_t)>& callback) const override;
    size_t size() const override { return size_; }
};
