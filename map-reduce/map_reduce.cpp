// Toy word-count MapReduce: map to (word, 1) pairs, sort by key, sum.
// The sort means output keys come out ascending.

#include <cassert>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

// split doc into lowercase words
std::vector<std::string> tokenize(const std::string& doc) {
    std::vector<std::string> words;
    std::string cur;
    for (char ch : doc) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            cur.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        } else if (!cur.empty()) {
            words.push_back(cur);
            cur.clear();
        }
    }
    if (!cur.empty()) words.push_back(cur);
    return words;
}

// emit one (word, 1) pair per token occurrence
std::vector<std::pair<std::string, int>> mapPhase(
    const std::vector<std::string>& corpus) {
    std::vector<std::pair<std::string, int>> pairs;
    for (const auto& doc : corpus) {
        for (const auto& w : tokenize(doc)) {
            pairs.emplace_back(w, 1);
        }
    }
    return pairs;
}

// sort so equal keys end up next to each other
std::vector<std::pair<std::string, int>> shuffle(
    std::vector<std::pair<std::string, int>> pairs) {
    std::sort(pairs.begin(), pairs.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    return pairs;
}

// sum each run of equal keys
std::vector<std::pair<std::string, int>> reduce(
    const std::vector<std::pair<std::string, int>>& sortedPairs) {
    std::vector<std::pair<std::string, int>> counts;
    for (const auto& p : sortedPairs) {
        if (!counts.empty() && counts.back().first == p.first) {
            counts.back().second += p.second;
        } else {
            counts.push_back(p);
        }
    }
    return counts;
}

// map + shuffle + reduce
std::vector<std::pair<std::string, int>> wordCount(
    const std::vector<std::string>& corpus) {
    return reduce(shuffle(mapPhase(corpus)));
}

// plain version to cross-check the pipeline against
std::vector<std::pair<std::string, int>> referenceWordCount(
    const std::vector<std::string>& corpus) {
    std::vector<std::pair<std::string, int>> ref;
    std::string cur;
    auto flush = [&]() {
        if (cur.empty()) return;
        bool found = false;
        for (auto& kv : ref) {
            if (kv.first == cur) { kv.second++; found = true; break; }
        }
        if (!found) ref.emplace_back(cur, 1);
        cur.clear();
    };
    for (const auto& doc : corpus) {
        for (char ch : doc) {
            if (std::isalnum(static_cast<unsigned char>(ch))) {
                cur.push_back(
                    static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
            } else {
                flush();
            }
        }
        flush();  // end of doc also flushes
    }
    std::sort(ref.begin(), ref.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    return ref;
}

int countOf(const std::vector<std::pair<std::string, int>>& counts,
            const std::string& key) {
    for (const auto& kv : counts) {
        if (kv.first == key) return kv.second;
    }
    return 0;
}

}  // namespace

int main() {
    // tests
    const std::vector<std::string> corpus = {
        "The quick brown fox jumps over the lazy dog",
        "The dog barks and the fox runs",
        "Quick fox, quick fox!",
    };

    // counts match the reference
    {
        auto got = wordCount(corpus);
        auto want = referenceWordCount(corpus);
        assert(got == want);
        assert(countOf(got, "the") == 4);
        assert(countOf(got, "fox") == 4);
        assert(countOf(got, "quick") == 3);
        assert(countOf(got, "dog") == 2);
        assert(countOf(got, "lazy") == 1);
        assert(countOf(got, "absent") == 0);
    }

    // empty corpus gives nothing
    {
        auto got = wordCount({});
        assert(got.empty());
    }

    // dupes across docs add up
    {
        auto got = wordCount({"aa bb aa", "bb bb", "aa"});
        assert(countOf(got, "aa") == 3);
        assert(countOf(got, "bb") == 3);
        assert(got.size() == 2);
    }

    // keys come out ascending
    {
        auto got = wordCount(corpus);
        for (size_t i = 1; i < got.size(); ++i) {
            assert(got[i - 1].first < got[i].first);
        }
        // same output on a second run
        assert(got == wordCount(corpus));
    }

    // demo
    std::cout << "MapReduce word count demo\n";
    std::cout << "corpus: " << corpus.size() << " documents\n";
    for (const auto& kv : wordCount(corpus)) {
        std::cout << "  " << kv.first << " -> " << kv.second << "\n";
    }

    return 0;
}
