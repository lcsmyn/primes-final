#include <iostream>
#include <absl/container/inlined_vector.h>
#include "roaring.c"
#include "roaring.hh"

using namespace roaring;

inline std::vector<uint64_t> binom_arr(uint64_t n) {
    std::vector<uint64_t> binoms(n+1);
    binoms[0] = 1;
    for (uint64_t i = 0; i < n; i++) {
        binoms[i+1] = binoms[i] * (n-i) / (i+1);
    }
    return binoms;
}

inline void print_vectors(uint32_t n, Roaring64Map& bm) {
    std::vector<std::vector<uint64_t>> vecs;
    // use 1 element vector to occupy 0th place
    vecs.push_back(std::vector<uint64_t> {0ULL});
    for (uint32_t i = 1; i <= n; i++) {
        // binom_arr() exclude element 0
        std::vector<uint64_t> vec = binom_arr(i);
        vecs.push_back(vec);
        vecs[i][0] = 0;
    }
    for (Roaring64Map::const_iterator item = bm.begin(); item != bm.end(); item++) {
        auto pop = __builtin_popcountll(*item);
        for (uint32_t i = n; i > 0; i--) {
            if (*item >= (1ULL<<i)) break;
            vecs[i][pop]--; // off-by-one cancelled by right shift
        }
    }
    for (uint32_t i = 1; i <= n; i++) {
        for (auto it = vecs[i].begin(); it != std::prev(vecs[i].end()); ++it) {
            std::cout << std::format("{:>11},", *it);
        }
        std::cout << std::endl;
    }
}

inline void find_sumsets(uint32_t n, Roaring64Map& bm) {
    constexpr int cache_size = 4 * 1024;
    absl::InlinedVector<uint64_t, cache_size> pending;
    Roaring64Map sums, temp;
    for (uint64_t i = 1; i < (1ULL << (n >> 1)); i++) {
        if (!bm.contains(i)) {
            uint64_t i0 = 2*i+1ULL;
            uint32_t size = std::__bit_width(i);
            sums.clear();
            sums.add(i);
            for (uint64_t shift = 1; shift < n - size + 1; shift++) {
                temp.clear();
                for (auto iter = sums.begin(); iter != sums.end(); iter++) {
                    uint64_t sumset = *iter | (i0 << (shift - 1));
                    pending.push_back(sumset);
                    if (pending.size() == cache_size) {
                        temp.addMany(pending.size(), pending.data());
                        pending.clear();
                    }
                }
                temp.addMany(pending.size(), pending.data());
                pending.clear();
                sums |= temp;
            }
            sums.remove(i);
            bm |= sums;
        }
    }
}

int main() {
    Roaring64Map bm;
    find_sumsets(2, bm);
    find_sumsets(4, bm);
    find_sumsets(8, bm);
    find_sumsets(9, bm);
    find_sumsets(18, bm);
    find_sumsets(35, bm);
    print_vectors(35, bm);
    return 0;
}
