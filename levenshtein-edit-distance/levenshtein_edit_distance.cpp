// levenshtein edit distance, two-row dp, plus a backtrace for the edit script
// O(n*m) time; the script ops record the source position they act on

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

int levenshteinDistance(const std::string& a, const std::string& b) {
    const int n = static_cast<int>(a.size());
    const int m = static_cast<int>(b.size());
    if (n == 0) return m;
    if (m == 0) return n;

    // outer loop runs over the longer string so the row stays min(n, m) + 1
    const std::string& longS = (n >= m) ? a : b;
    const std::string& shortS = (n >= m) ? b : a;
    const int ln = static_cast<int>(longS.size());
    const int sn = static_cast<int>(shortS.size());

    std::vector<int> prev(sn + 1), cur(sn + 1);
    for (int j = 0; j <= sn; ++j) prev[j] = j;

    for (int i = 1; i <= ln; ++i) {
        cur[0] = i;
        for (int j = 1; j <= sn; ++j) {
            const int cost = (longS[i - 1] == shortS[j - 1]) ? 0 : 1;
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + cost});
        }
        prev.swap(cur);
    }
    return prev[sn];
}

enum class EditKind { Insert, Delete, Substitute };

struct EditOp {
    EditKind kind;
    std::size_t pos;  // source position the operation acts on
    char inserted;    // character inserted/substituted (unused for Delete)
};

// minimal script turning `a` into `b`. O(n*m)
std::vector<EditOp> editScript(const std::string& a, const std::string& b) {
    const int n = static_cast<int>(a.size());
    const int m = static_cast<int>(b.size());

    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(m + 1, 0));
    for (int i = 0; i <= n; ++i) dp[i][0] = i;
    for (int j = 0; j <= m; ++j) dp[0][j] = j;

    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= m; ++j) {
            const int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            dp[i][j] = std::min({dp[i - 1][j] + 1,      // delete a[i-1]
                                 dp[i][j - 1] + 1,      // insert b[j-1]
                                 dp[i - 1][j - 1] + cost});
        }
    }

    std::vector<EditOp> script;
    int i = n, j = m;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && a[i - 1] == b[j - 1] && dp[i][j] == dp[i - 1][j - 1]) {
            // equal chars: keep, no op
            --i;
            --j;
        } else if (i > 0 && j > 0 && dp[i][j] == dp[i - 1][j - 1] + 1) {
            script.push_back({EditKind::Substitute,
                              static_cast<std::size_t>(i - 1), b[j - 1]});
            --i;
            --j;
        } else if (i > 0 && dp[i][j] == dp[i - 1][j] + 1) {
            script.push_back({EditKind::Delete, static_cast<std::size_t>(i - 1), '\0'});
            --i;
        } else {
            assert(j > 0 && dp[i][j] == dp[i][j - 1] + 1);
            script.push_back({EditKind::Insert, static_cast<std::size_t>(i), b[j - 1]});
            --j;
        }
    }
    std::reverse(script.begin(), script.end());
    return script;
}

// runs a script over `a` and returns the result
std::string applyScript(const std::string& a, const std::vector<EditOp>& script) {
    std::string out;
    std::size_t emitted = 0;  // source chars [0, emitted) already copied
    for (const EditOp& op : script) {
        assert(op.pos <= a.size());
        assert(op.pos >= emitted);  // positions are non-decreasing
        // copy source chars this op skips over
        for (std::size_t k = emitted; k < op.pos; ++k) out.push_back(a[k]);
        emitted = op.pos;
        switch (op.kind) {
            case EditKind::Insert:
                out.push_back(op.inserted);  // source cursor does not move
                break;
            case EditKind::Delete:
                assert(op.pos < a.size());
                emitted = op.pos + 1;
                break;
            case EditKind::Substitute:
                assert(op.pos < a.size());
                out.push_back(op.inserted);
                emitted = op.pos + 1;
                break;
        }
    }
    for (std::size_t k = emitted; k < a.size(); ++k) out.push_back(a[k]);
    return out;
}

const char* kindName(EditKind k) {
    switch (k) {
        case EditKind::Insert: return "insert";
        case EditKind::Delete: return "delete";
        case EditKind::Substitute: return "substitute";
    }
    return "?";
}

// brute force reference, short strings only
int bruteForceDistance(const std::string& a, int i, const std::string& b, int j) {
    if (i == static_cast<int>(a.size())) return static_cast<int>(b.size()) - j;
    if (j == static_cast<int>(b.size())) return static_cast<int>(a.size()) - i;
    if (a[i] == b[j]) return bruteForceDistance(a, i + 1, b, j + 1);
    return 1 + std::min({bruteForceDistance(a, i + 1, b, j),        // delete
                         bruteForceDistance(a, i, b, j + 1),        // insert
                         bruteForceDistance(a, i + 1, b, j + 1)});  // substitute
}

void checkScript(const std::string& a, const std::string& b, int expected) {
    const int d = levenshteinDistance(a, b);
    assert(d == expected);

    const std::vector<EditOp> script = editScript(a, b);
    assert(static_cast<int>(script.size()) == d);
    assert(applyScript(a, script) == b);

    // distance is symmetric
    assert(levenshteinDistance(b, a) == d);
}

void runTests() {
    // identical strings
    assert(levenshteinDistance("", "") == 0);
    assert(levenshteinDistance("kitten", "kitten") == 0);
    checkScript("kitten", "kitten", 0);

    // empty vs non-empty gives the other length
    assert(levenshteinDistance("", "abc") == 3);
    assert(levenshteinDistance("abc", "") == 3);
    assert(levenshteinDistance("hello", "") == 5);
    checkScript("", "xyz", 3);
    checkScript("xyz", "", 3);

    // hand-computed classics
    assert(levenshteinDistance("kitten", "sitting") == 3);
    assert(levenshteinDistance("flaw", "lawn") == 2);
    assert(levenshteinDistance("Saturday", "Sunday") == 3);
    assert(levenshteinDistance("book", "back") == 2);
    checkScript("kitten", "sitting", 3);
    checkScript("Saturday", "Sunday", 3);
    checkScript("book", "back", 2);

    // symmetry on fixed pairs
    const std::vector<std::pair<std::string, std::string>> pairs = {
        {"kitten", "sitting"}, {"flaw", "lawn"},   {"abc", "acb"},
        {"", "xy"},            {"same", "same"},   {"abcdef", "ab"},
        {"a", "b"},            {"12345", "54321"},
    };
    for (const auto& p : pairs) {
        assert(levenshteinDistance(p.first, p.second) ==
               levenshteinDistance(p.second, p.first));
    }

    // brute-force cross-check over a small alphabet
    const std::vector<std::string> alphabet = {
        "", "a", "b", "ab", "ba", "abc", "acb", "aab", "xyz", "axc"};
    for (const std::string& x : alphabet) {
        for (const std::string& y : alphabet) {
            const int brute = bruteForceDistance(x, 0, y, 0);
            assert(levenshteinDistance(x, y) == brute);
            // script must transform x into y
            const std::vector<EditOp> script = editScript(x, y);
            assert(static_cast<int>(script.size()) == brute);
            assert(applyScript(x, script) == y);
        }
    }

    checkScript("flaw", "lawn", 2);
}

void runDemo() {
    const std::string src = "kitten";
    const std::string dst = "sitting";
    const std::vector<EditOp> script = editScript(src, dst);

    std::cout << "=== Levenshtein Edit Distance Demo ===\n";
    std::cout << "source = \"" << src << "\", target = \"" << dst << "\"\n";
    std::cout << "distance = " << levenshteinDistance(src, dst) << "\n";
    std::cout << "edit script (" << script.size() << " operations):\n";
    for (std::size_t k = 0; k < script.size(); ++k) {
        const EditOp& op = script[k];
        std::cout << "  " << (k + 1) << ". " << kindName(op.kind);
        if (op.kind == EditKind::Insert) {
            std::cout << " '" << op.inserted << "' before position " << op.pos;
        } else {
            std::cout << " a[" << op.pos << "]";
            if (op.kind == EditKind::Substitute) std::cout << " -> '" << op.inserted << "'";
        }
        std::cout << "\n";
    }
    std::cout << "applying script -> \"" << applyScript(src, script) << "\"\n";
}

int main() {
    runTests();
    runDemo();
    std::cout << "levenshtein_edit_distance: all tests passed\n";
    return 0;
}
