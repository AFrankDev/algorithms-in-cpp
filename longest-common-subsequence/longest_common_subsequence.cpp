// longest common subsequence, dp over prefixes then backtrack
// O(n*m) time and space

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

// fills `lcs` with one common subsequence and returns its length
int longestCommonSubsequence(const std::string& a, const std::string& b,
                             std::string& lcs) {
    const int n = static_cast<int>(a.size());
    const int m = static_cast<int>(b.size());

    // dp[i][j] = LCS length of a[0..i) and b[0..j)
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(m + 1, 0));

    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= m; ++j) {
            if (a[i - 1] == b[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1] + 1;
            } else {
                dp[i][j] = std::max(dp[i - 1][j], dp[i][j - 1]);
            }
        }
    }

    // walk back through the table, emit matching chars
    lcs.clear();
    int i = n, j = m;
    while (i > 0 && j > 0) {
        if (a[i - 1] == b[j - 1]) {
            lcs.push_back(a[i - 1]);
            --i;
            --j;
        } else if (dp[i - 1][j] >= dp[i][j - 1]) {
            --i;
        } else {
            --j;
        }
    }
    std::reverse(lcs.begin(), lcs.end());
    return dp[n][m];
}

bool isSubsequence(const std::string& sub, const std::string& s) {
    std::size_t pos = 0;
    for (char c : sub) {
        pos = s.find(c, pos);
        if (pos == std::string::npos) {
            return false;
        }
        ++pos;
    }
    return true;
}

void runTests() {
    std::string lcs;

    // empty inputs
    assert(longestCommonSubsequence("", "", lcs) == 0);
    assert(lcs.empty());
    assert(longestCommonSubsequence("abc", "", lcs) == 0);
    assert(lcs.empty());
    assert(longestCommonSubsequence("", "abc", lcs) == 0);
    assert(lcs.empty());

    // identical strings: whole string
    assert(longestCommonSubsequence("program", "program", lcs) == 7);
    assert(lcs == "program");

    // no common characters
    assert(longestCommonSubsequence("abc", "xyz", lcs) == 0);
    assert(lcs.empty());

    // hand-computed
    assert(longestCommonSubsequence("ABCBDAB", "BDCABA", lcs) == 4);
    assert(isSubsequence(lcs, "ABCBDAB"));
    assert(isSubsequence(lcs, "BDCABA"));
    assert(static_cast<int>(lcs.size()) == 4);

    assert(longestCommonSubsequence("AGGTAB", "GXTXAYB", lcs) == 4);
    assert(lcs == "GTAB");

    assert(longestCommonSubsequence("abcd", "acd", lcs) == 3);
    assert(lcs == "acd");

    assert(longestCommonSubsequence("waiting", "string", lcs) == 4);
    assert(lcs == "ting");

    // check the answer is a subsequence of both and matches the dp length
    const std::vector<std::pair<std::string, std::string>> pairs = {
        {"ABCBDAB", "BDCABA"},
        {"AGGTAB", "GXTXAYB"},
        {"longest", "stone"},
        {"12345", "54321"},
        {"aab", "ab"},
        {"zzz", "zzz"},
        {"abcdef", "hij"},
        {"xyzzy", "zyx"},
    };
    for (const auto& p : pairs) {
        const int len = longestCommonSubsequence(p.first, p.second, lcs);
        assert(static_cast<int>(lcs.size()) == len);
        assert(isSubsequence(lcs, p.first));
        assert(isSubsequence(lcs, p.second));
    }

    // repeated chars don't duplicate
    assert(longestCommonSubsequence("aaaa", "aa", lcs) == 2);
    assert(lcs == "aa");
}

void runDemo() {
    std::string lcs;
    const std::string a = "ABCBDAB";
    const std::string b = "BDCABA";
    const int len = longestCommonSubsequence(a, b, lcs);

    std::cout << "=== Longest Common Subsequence Demo ===\n";
    std::cout << "A = \"" << a << "\"\n";
    std::cout << "B = \"" << b << "\"\n";
    std::cout << "LCS length = " << len << "\n";
    std::cout << "One LCS    = \"" << lcs << "\"\n";
    std::cout << "Is subsequence of A? " << (isSubsequence(lcs, a) ? "yes" : "no")
              << "\n";
    std::cout << "Is subsequence of B? " << (isSubsequence(lcs, b) ? "yes" : "no")
              << "\n";
}

int main() {
    runTests();
    runDemo();
    std::cout << "All LCS tests passed.\n";
    return 0;
}
