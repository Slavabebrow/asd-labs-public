#include "naive.hpp"
#include <cstdint>

std::vector<SearchResult> search_naive(const std::vector<std::string>& signatures,
                                       const std::string& data) {
    std::vector<SearchResult> results(signatures.size());
    const size_t n = data.size();
    const uint8_t* __restrict text = reinterpret_cast<const uint8_t*>(data.data());

    for (size_t idx = 0; idx < signatures.size(); ++idx) {
        const std::string& pat_str = signatures[idx];
        const size_t m = pat_str.size();

        if (m == 0 || m > n) {
            continue;
        }

        const uint8_t* __restrict pat = reinterpret_cast<const uint8_t*>(pat_str.data());
        const uint8_t first_byte = pat[0];
        const size_t limit = n - m;

        uint64_t count = 0;
        int64_t first_pos = -1;

        for (size_t i = 0; i <= limit; ++i) {
            if (text[i] != first_byte) {
                continue;
            }

            bool match = true;
            for (size_t j = 1; j < m; ++j) {
                if (text[i + j] != pat[j]) {
                    match = false;
                    break;
                }
            }

            if (match) {
                if (count == 0) {
                    first_pos = static_cast<int64_t>(i);
                }
                ++count;
            }
        }

        results[idx].count = count;
        results[idx].first_pos = first_pos;
    }

    return results;
}
