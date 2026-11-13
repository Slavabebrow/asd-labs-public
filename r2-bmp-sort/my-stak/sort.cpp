#include "sort.hpp"
#include "io.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace {

inline bool lessEqualRecord(const Record& a, const Record& b, bool stable) {
    if (a.key != b.key) return a.key < b.key;
    return stable ? (a.orig_idx <= b.orig_idx) : true;
}

} 

void quickSortFirstPivot(std::vector<Record>& arr, const SortOptions& opts) {
    if (arr.size() < 2) return;

    struct Range {
        int64_t low;
        int64_t high;
    };

    std::vector<Range> stack;
    stack.reserve(64);
    stack.push_back({0, static_cast<int64_t>(arr.size()) - 1});

    uint64_t opCounter = 0;
    uint64_t frameCounter = 0;

    auto maybeSaveFrame = [&]() {
        if (opts.animImg && opts.animStep > 0) {
            if (++opCounter % opts.animStep == 0) {
                std::ostringstream oss;
                oss << opts.animDir << "/frame_" << std::setw(5) << std::setfill('0') << frameCounter++ << ".bmp";
                std::string dummyErr;
                saveBMP(oss.str(), *opts.animImg, arr, dummyErr);
            }
        }
    };

    while (!stack.empty()) {
        Range r = stack.back();
        stack.pop_back();

        int64_t low = r.low;
        int64_t high = r.high;
        if (low >= high) continue;

        Record pivot = arr[low];
        int64_t i = low + 1;
        int64_t j = high;

        while (true) {
            while (i <= high && lessEqualRecord(arr[i], pivot, opts.stable)) {
                ++i;
            }
            while (j > low && !lessEqualRecord(arr[j], pivot, opts.stable)) {
                --j;
            }
            if (i >= j) break;
            std::swap(arr[i], arr[j]);
            maybeSaveFrame();
        }
        std::swap(arr[low], arr[j]);
        maybeSaveFrame();

        if (j - 1 - low > high - (j + 1)) {
            if (low < j - 1) stack.push_back({low, j - 1});
            if (j + 1 < high) stack.push_back({j + 1, high});
        } else {
            if (j + 1 < high) stack.push_back({j + 1, high});
            if (low < j - 1) stack.push_back({low, j - 1});
        }
    }

    if (opts.animImg && opts.animStep > 0) {
        std::ostringstream oss;
        oss << opts.animDir << "/frame_" << std::setw(5) << std::setfill('0') << frameCounter++ << ".bmp";
        std::string dummyErr;
        saveBMP(oss.str(), *opts.animImg, arr, dummyErr);
    }
}
