// 0/1 knapsack dp with one rolling row
// records take decisions per capacity, then replays them backwards

#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>

namespace {

struct KnapsackResult {
    long long max_value;
    std::vector<int> chosen;  // taken indices, ascending
};

KnapsackResult knapsack_01(const std::vector<long long>& value,
                           const std::vector<long long>& weight,
                           long long capacity) {
    const int n = static_cast<int>(value.size());
    if (static_cast<int>(weight.size()) != n || capacity < 0) {
        return {0, {}};
    }

    const int C = static_cast<int>(capacity);
    std::vector<long long> dp(C + 1, 0);

    // taken[i][c] = 1 if item i was taken with remaining capacity c
    std::vector<std::vector<char>> taken(n, std::vector<char>(C + 1, 0));

    for (int i = 0; i < n; ++i) {
        for (int c = C; c >= 0; --c) {
            const long long w = weight[i];
            if (w > c) {
                continue;  // too heavy for c
            }
            const long long candidate = dp[c - w] + value[i];
            if (candidate > dp[c]) {
                dp[c] = candidate;
                taken[i][c] = 1;
            }
        }
    }

    KnapsackResult res;
    res.max_value = dp[C];

    // replay decisions backwards
    int c = C;
    for (int i = n - 1; i >= 0; --i) {
        if (c >= 0 && taken[i][c]) {
            res.chosen.push_back(i);
            c = static_cast<int>(c - weight[i]);
        }
    }
    // pushed high indices first, so flip to ascending
    std::reverse(res.chosen.begin(), res.chosen.end());
    return res;
}

long long brute_force(const std::vector<long long>& value,
                      const std::vector<long long>& weight,
                      long long capacity) {
    const int n = static_cast<int>(value.size());
    long long best = 0;
    for (long long mask = 0; mask < (1LL << n); ++mask) {
        long long w = 0, v = 0;
        for (int i = 0; i < n; ++i) {
            if (mask & (1LL << i)) {
                w += weight[i];
                v += value[i];
            }
        }
        if (w <= capacity && v > best) {
            best = v;
        }
    }
    return best;
}

}  // namespace

int main() {
    // capacity 0
    {
        std::vector<long long> v = {5, 6}, w = {1, 2};
        KnapsackResult r = knapsack_01(v, w, 0);
        assert(r.max_value == 0);
        assert(r.chosen.empty());
    }

    // nothing fits
    {
        std::vector<long long> v = {10, 20}, w = {5, 6};
        KnapsackResult r = knapsack_01(v, w, 3);
        assert(r.max_value == 0);
        assert(r.chosen.empty());
    }

    // everything fits
    {
        std::vector<long long> v = {1, 2, 3}, w = {4, 5, 6};
        KnapsackResult r = knapsack_01(v, w, 100);
        assert(r.max_value == 6);
        assert((r.chosen == std::vector<int>({0, 1, 2})));
    }

    // single item
    {
        std::vector<long long> v = {42}, w = {7};
        KnapsackResult r = knapsack_01(v, w, 6);
        assert(r.max_value == 0);
        assert(r.chosen.empty());
        r = knapsack_01(v, w, 7);
        assert(r.max_value == 42);
        assert((r.chosen == std::vector<int>({0})));
    }

    // capacity 8: best is items 0 and 1, value 50, weight 7
    {
        std::vector<long long> v = {10, 40, 30, 50}, w = {3, 4, 5, 6};
        KnapsackResult r = knapsack_01(v, w, 8);
        assert(r.max_value == 50);
        assert(brute_force(v, w, 8) == 50);
        // sanity check the chosen subset
        long long cv = 0, cw = 0;
        for (int i : r.chosen) {
            cv += v[i];
            cw += w[i];
        }
        assert(cv == r.max_value && cw <= 8);
    }

    // 15 random instances vs brute force
    {
        std::mt19937 rng(20240617u);  // fixed seed
        std::uniform_int_distribution<int> n_dist(1, 15);
        std::uniform_int_distribution<long long> w_dist(1, 20);
        std::uniform_int_distribution<long long> v_dist(1, 100);

        for (int trial = 0; trial < 15; ++trial) {
            const int n = n_dist(rng);
            std::vector<long long> v(n), w(n);
            for (int i = 0; i < n; ++i) {
                v[i] = v_dist(rng);
                w[i] = w_dist(rng);
            }
            const long long cap = std::uniform_int_distribution<long long>(0, 40)(rng);

            KnapsackResult r = knapsack_01(v, w, cap);
            const long long bf = brute_force(v, w, cap);
            assert(r.max_value == bf);

            // subset must be feasible and hit max_value
            long long sw = 0, sv = 0;
            int prev = -1;
            for (int i : r.chosen) {
                assert(i > prev);  // ascending, no dupes
                prev = i;
                assert(i >= 0 && i < n);
                sw += w[i];
                sv += v[i];
            }
            assert(sw <= cap);
            assert(sv == r.max_value);
        }
    }

    std::cout << "dp_knapsack: all tests passed\n";

    // demo
    std::vector<long long> v = {10, 40, 30, 50}, w = {3, 4, 5, 6};
    KnapsackResult r = knapsack_01(v, w, 8);
    std::cout << "demo: items (v,w) = (10,3) (40,4) (30,5) (50,6), "
                 "capacity 8\n";
    std::cout << "max value = " << r.max_value << ", chosen indices:";
    for (int i : r.chosen) {
        std::cout << ' ' << i;
    }
    std::cout << '\n';
    return 0;
}
