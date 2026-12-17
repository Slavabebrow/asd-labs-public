#pragma once
#include <vector>
#include <functional>
#include <utility>

template <typename T, typename Compare = std::less<T>>
class BinaryHeap {
private:
    std::vector<T> data_;
    Compare comp_;

    void sift_up(size_t idx) {
        while (idx > 0) {
            size_t parent = (idx - 1) >> 1;
            if (comp_(data_[parent], data_[idx])) {
                std::swap(data_[parent], data_[idx]);
                idx = parent;
            } else {
                break;
            }
        }
    }

    void sift_down(size_t idx) {
        size_t n = data_.size();
        while (true) {
            size_t largest = idx;
            size_t left = (idx << 1) + 1;
            size_t right = left + 1;

            if (left < n && comp_(data_[largest], data_[left])) largest = left;
            if (right < n && comp_(data_[largest], data_[right])) largest = right;

            if (largest != idx) {
                std::swap(data_[idx], data_[largest]);
                idx = largest;
            } else {
                break;
            }
        }
    }

public:
    explicit BinaryHeap(Compare comp = Compare()) : comp_(std::move(comp)) {}

    void reserve(size_t cap) { data_.reserve(cap); }
    size_t size() const { return data_.size(); }
    bool empty() const { return data_.empty(); }
    const T& top() const { return data_[0]; }

    void push(const T& val) {
        data_.push_back(val);
        sift_up(data_.size() - 1);
    }

    void replace_top(const T& val) {
        data_[0] = val;
        sift_down(0);
    }

    T pop() {
        T res = std::move(data_[0]);
        if (data_.size() > 1) {
            data_[0] = std::move(data_.back());
            data_.pop_back();
            sift_down(0);
        } else {
            data_.pop_back();
        }
        return res;
    }
};
