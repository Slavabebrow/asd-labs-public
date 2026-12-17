#include "bst.hpp"
#include <vector>

BST::~BST() {
    clear_iterative();
}

void BST::clear_iterative() {
    if (!root_) return;
    std::vector<Node*> st;
    st.push_back(root_);
    while (!st.empty()) {
        Node* cur = st.back();
        st.pop_back();
        if (cur->left) st.push_back(cur->left);
        if (cur->right) st.push_back(cur->right);
        delete cur;
    }
    root_ = nullptr;
    size_ = 0;
}

InsertResult BST::insert(const std::string& key, int64_t value) {
    if (!root_) {
        root_ = new Node(key, value);
        ++size_;
        return InsertResult::INSERTED;
    }
    Node* cur = root_;
    while (true) {
        if (key == cur->key) {
            cur->value = value;
            return InsertResult::UPDATED;
        } else if (bytes_less(key, cur->key)) { 
            if (!cur->left) {
                cur->left = new Node(key, value);
                ++size_;
                return InsertResult::INSERTED;
            }
            cur = cur->left;
        } else {
            if (!cur->right) {
                cur->right = new Node(key, value);
                ++size_;
                return InsertResult::INSERTED;
            }
            cur = cur->right;
        }
    }
}

bool BST::find(const std::string& key, int64_t& out_value) const {
    Node* cur = root_;
    while (cur) {
        if (key == cur->key) {
            out_value = cur->value;
            return true;
        }
        cur = bytes_less(key, cur->key) ? cur->left : cur->right; // 
    }
    return false;
}

bool BST::erase(const std::string& key) {
    Node* parent = nullptr;
    Node* cur = root_;

    while (cur && cur->key != key) {
        parent = cur;
        cur = bytes_less(key, cur->key) ? cur->left : cur->right; // 
    }
    if (!cur) return false;

    if (cur->left && cur->right) {
        Node* succ_parent = cur;
        Node* succ = cur->right;
        while (succ->left) {
            succ_parent = succ;
            succ = succ->left;
        }
        cur->key = std::move(succ->key);
        cur->value = succ->value;
        parent = succ_parent;
        cur = succ;
    }

    Node* child = cur->left ? cur->left : cur->right;
    if (!parent) root_ = child;
    else if (parent->left == cur) parent->left = child;
    else parent->right = child;

    delete cur;
    --size_;
    return true;
}

void BST::in_order(const std::function<void(const std::string&, int64_t)>& callback) const {
    std::vector<Node*> st;
    Node* cur = root_;
    while (cur || !st.empty()) {
        while (cur) {
            st.push_back(cur);
            cur = cur->left;
        }
        cur = st.back();
        st.pop_back();
        callback(cur->key, cur->value);
        cur = cur->right;
    }
}
