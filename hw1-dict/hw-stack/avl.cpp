#include "avl.hpp"
#include <algorithm>
#include <vector>

void AVLTree::fix_height(Node* p) {
    int hl = get_height(p->left);
    int hr = get_height(p->right);
    p->height = std::max(hl, hr) + 1;
}

AVLTree::Node* AVLTree::rotate_right(Node* p) {
    Node* q = p->left;
    p->left = q->right;
    q->right = p;
    fix_height(p);
    fix_height(q);
    return q;
}

AVLTree::Node* AVLTree::rotate_left(Node* q) {
    Node* p = q->right;
    q->right = p->left;
    p->left = q;
    fix_height(q);
    fix_height(p);
    return p;
}

AVLTree::Node* AVLTree::balance(Node* p) {
    fix_height(p);
    if (bfactor(p) == -2) {
        if (bfactor(p->right) > 0) p->right = rotate_right(p->right);
        return rotate_left(p);
    }
    if (bfactor(p) == 2) {
        if (bfactor(p->left) < 0) p->left = rotate_left(p->left);
        return rotate_right(p);
    }
    return p;
}

AVLTree::Node* AVLTree::insert_rec(Node* p, const std::string& key, int64_t value, InsertResult& res) {
    if (!p) {
        ++size_;
        res = InsertResult::INSERTED;
        return new Node(key, value);
    }
    if (key < p->key) {
        p->left = insert_rec(p->left, key, value, res);
    } else if (key > p->key) {
        p->right = insert_rec(p->right, key, value, res);
    } else {
        p->value = value;
        res = InsertResult::UPDATED;
        return p;
    }
    return balance(p);
}

AVLTree::Node* AVLTree::find_min(Node* p) {
    return p->left ? find_min(p->left) : p;
}

AVLTree::Node* AVLTree::remove_min(Node* p) {
    if (!p->left) return p->right;
    p->left = remove_min(p->left);
    return balance(p);
}

AVLTree::Node* AVLTree::erase_rec(Node* p, const std::string& key, bool& removed) {
    if (!p) return nullptr;
    if (key < p->key) {
        p->left = erase_rec(p->left, key, removed);
    } else if (key > p->key) {
        p->right = erase_rec(p->right, key, removed);
    } else {
        removed = true;
        --size_;
        Node* l = p->left;
        Node* r = p->right;
        delete p;
        if (!r) return l;
        Node* min_node = find_min(r);
        min_node->right = remove_min(r);
        min_node->left = l;
        return balance(min_node);
    }
    return balance(p);
}

void AVLTree::clear_rec(Node* p) {
    if (!p) return;
    clear_rec(p->left);
    clear_rec(p->right);
    delete p;
}

InsertResult AVLTree::insert(const std::string& key, int64_t value) {
    InsertResult res = InsertResult::INSERTED;
    root_ = insert_rec(root_, key, value, res);
    return res;
}

bool AVLTree::find(const std::string& key, int64_t& out_value) const {
    Node* cur = root_;
    while (cur) {
        if (key == cur->key) {
            out_value = cur->value;
            return true;
        }
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    return false;
}

bool AVLTree::erase(const std::string& key) {
    bool removed = false;
    root_ = erase_rec(root_, key, removed);
    return removed;
}

void AVLTree::in_order(const std::function<void(const std::string&, int64_t)>& callback) const {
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
