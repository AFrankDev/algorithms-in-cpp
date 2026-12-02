// longest common substring (contiguous), dp with two rolling rows
// dp[j] = length of the common suffix ending at a[i), b[j). O(n*m)

#include <cassert>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

// longest contiguous string in both inputs, "" if none
std::string longest_common_substring(const std::string& a,
                                     const std::string& b) {
    const int n = static_cast<int>(a.size());
    const int m = static_cast<int>(b.size());
    if (n == 0 || m == 0) {
        return "";
    }

    std::vector<int> prev(m + 1, 0);
    std::vector<int> curr(m + 1, 0);

    int best_len = 0;
    int best_end_a = 0;  // exclusive end of the match in a

    for (int i = 1; i <= n; ++i) {
        curr[0] = 0;
        for (int j = 1; j <= m; ++j) {
            if (a[i - 1] == b[j - 1]) {
                curr[j] = prev[j - 1] + 1;
                if (curr[j] > best_len) {
                    best_len = curr[j];
                    best_end_a = i;  // strict > keeps the first match on ties
                }
            } else {
                curr[j] = 0;
            }
        }
        std::swap(prev, curr);
    }

    if (best_len == 0) {
        return "";
    }
    return a.substr(best_end_a - best_len, best_len);
}

// brute-force reference, used by the tests as a cross-check
std::string brute_force_lcs(const std::string& a, const std::string& b) {
    std::string best;
    for (int i = 0; i < static_cast<int>(a.size()); ++i) {
        for (int j = i; j <= static_cast<int>(a.size()); ++j) {
            const std::string sub = a.substr(i, j - i);
            if (sub.size() > best.size() && b.find(sub) != std::string::npos) {
                best = sub;
            }
        }
    }
    return best;
}

bool is_substring(const std::string& needle, const std::string& hay) {
    return hay.find(needle) != std::string::npos;
}

}  // namespace

int main() {
    // identical strings
    {
        const std::string s = "algorithm";
        const std::string r = longest_common_substring(s, s);
        assert(r == s);
    }

    // no common characters
    {
        const std::string r = longest_common_substring("abc", "xyz");
        assert(r.empty());
    }

    // empty input
    assert(longest_common_substring("", "abc").empty());
    assert(longest_common_substring("abc", "").empty());
    assert(longest_common_substring("", "").empty());

    // partial overlap: "ABABC" vs "BABCB" gives "BABC", no length-5 match
    {
        const std::string r = longest_common_substring("ABABC", "BABCB");
        assert(r == "BABC");
        assert(is_substring(r, "ABABC"));
        assert(is_substring(r, "BABCB"));
    }

    // cross-check vs brute force: common to both, and maximal
    {
        const std::vector<std::pair<std::string, std::string>> cases = {
            {"GreenTea", "MatchaTea"},
            {"aaaaab", "aaaabaaa"},
            {"1234567890", "9876543210"},
            {"abracadabra", "cadaver"},
            {"hello world", "world peace"},
            {"xyzzy", "plugh"},
            {"CommonSuffixTail", "DifferentPrefixTail"},
        };
        for (const auto& [x, y] : cases) {
            const std::string got = longest_common_substring(x, y);
            const std::string want = brute_force_lcs(x, y);

            // appears in both inputs
            assert(is_substring(got, x));
            assert(is_substring(got, y));
            // same length as the brute-force answer
            assert(got.size() == want.size());
        }
    }

    // ties: "AB" and "CD" both have length 2
    {
        const std::string r = longest_common_substring("XABXCDX", "YABYCDY");
        assert(r == "AB" || r == "CD");
        assert(r.size() == 2);
    }

    // single chars: no match, then exact match
    assert(longest_common_substring("a", "b").empty());
    assert(longest_common_substring("a", "a") == "a");

    std::cout << "longest_common_substring: all tests passed\n";

    // demo
    const std::string da = "GreenTea";
    const std::string db = "MatchaTea";
    const std::string r = longest_common_substring(da, db);
    std::cout << "demo: a = \"" << da << "\", b = \"" << db << "\"\n";
    std::cout << "longest common substring = \"" << r << "\" (length "
              << r.size() << ")\n";
    return 0;
}
