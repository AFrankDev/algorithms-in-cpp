// inverted index: map each term to the doc ids that contain it
// posting lists stay sorted and unique, supports AND/OR queries

#include <algorithm>
#include <cassert>
#include <cctype>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

// lowercase, split on anything that isn't alphanumeric
std::vector<std::string> tokenize(const std::string& text) {
    std::vector<std::string> terms;
    std::string current;
    for (unsigned char c : text) {
        if (std::isalnum(c)) {
            current.push_back(static_cast<char>(std::tolower(c)));
        } else if (!current.empty()) {
            terms.push_back(current);
            current.clear();
        }
    }
    if (!current.empty()) terms.push_back(current);
    return terms;
}

// strip punctuation and lowercase, same as tokenize does
std::string normalizeTerm(const std::string& term) {
    std::string out;
    for (unsigned char c : term) {
        if (std::isalnum(c)) {
            out.push_back(static_cast<char>(std::tolower(c)));
        }
    }
    return out;
}

class InvertedIndex {
public:
    // adding the same docId twice just merges into the existing entry
    void addDocument(int docId, const std::string& text) {
        for (const std::string& term : tokenize(text)) {
            std::vector<int>& posting = index_[term];
            // insert in sorted position, skip if already there
            auto it = std::lower_bound(posting.begin(), posting.end(), docId);
            if (it == posting.end() || *it != docId) {
                posting.insert(it, docId);
            }
        }
        knownDocs_.insert(docId);
    }

    // empty vector if the term never showed up
    const std::vector<int>& postingList(const std::string& term) const {
        static const std::vector<int> empty;
        auto it = index_.find(normalizeTerm(term));
        return (it == index_.end()) ? empty : it->second;
    }

    // docs containing every term
    std::vector<int> queryAnd(const std::vector<std::string>& terms) const {
        if (terms.empty()) return {};
        std::vector<int> result = postingList(terms.front());
        for (std::size_t t = 1; t < terms.size() && !result.empty(); ++t) {
            const std::vector<int>& next = postingList(terms[t]);
            std::vector<int> merged;
            std::set_intersection(result.begin(), result.end(), next.begin(),
                                  next.end(), std::back_inserter(merged));
            result.swap(merged);
        }
        return result;
    }

    // docs containing any of the terms
    std::vector<int> queryOr(const std::vector<std::string>& terms) const {
        if (terms.empty()) return {};
        std::vector<int> result;
        for (const std::string& term : terms) {
            const std::vector<int>& next = postingList(term);
            std::vector<int> merged;
            std::set_union(result.begin(), result.end(), next.begin(), next.end(),
                           std::back_inserter(merged));
            result.swap(merged);
        }
        return result;
    }

    std::size_t termCount() const { return index_.size(); }

private:
    std::map<std::string, std::vector<int>> index_;
    std::set<int> knownDocs_;  // ids of indexed docs
};

namespace {

void runTests() {
    // tokenizer
    {
        const std::vector<std::string> t = tokenize("Hello, World! 123");
        assert((t == std::vector<std::string>{"hello", "world", "123"}));
    }
    {
        const std::vector<std::string> t = tokenize("  multiple   spaces\tand\ndashes -- ok ");
        assert((t == std::vector<std::string>{"multiple", "spaces", "and",
                                              "dashes", "ok"}));
    }
    assert(tokenize("").empty());
    assert(tokenize("   !!! ??? ").empty());
    assert((tokenize("MiXeD123CaSe") == std::vector<std::string>{"mixed123case"}));

    // exact posting lists
    InvertedIndex index;
    index.addDocument(0, "The quick brown fox");
    index.addDocument(1, "The lazy dog sleeps");
    index.addDocument(2, "Quick brown dogs bark");
    index.addDocument(3, "The fox sleeps quickly");

    assert(index.termCount() == 10);
    assert((index.postingList("the") == std::vector<int>{0, 1, 3}));
    assert((index.postingList("quick") == std::vector<int>{0, 2}));
    assert((index.postingList("brown") == std::vector<int>{0, 2}));
    assert((index.postingList("fox") == std::vector<int>{0, 3}));
    assert((index.postingList("lazy") == std::vector<int>{1}));
    assert((index.postingList("dog") == std::vector<int>{1}));
    assert((index.postingList("sleeps") == std::vector<int>{1, 3}));
    assert((index.postingList("dogs") == std::vector<int>{2}));
    assert((index.postingList("bark") == std::vector<int>{2}));
    assert((index.postingList("quickly") == std::vector<int>{3}));

    // case / punctuation don't matter
    assert((index.postingList("THE") == std::vector<int>{0, 1, 3}));
    assert((index.postingList("Quick!") == std::vector<int>{0, 2}));

    // unknown term gives empty
    assert(index.postingList("zebra").empty());
    assert(index.queryAnd({"zebra", "the"}).empty());
    assert(index.queryAnd({"zebra"}).empty());
    assert(index.queryOr({"zebra"}).empty());
    assert(index.queryOr({"zebra", "lazy"}).empty() == false);  // known part only
    assert((index.queryOr({"zebra", "lazy"}) == std::vector<int>{1}));

    // AND queries
    assert((index.queryAnd({"the", "fox"}) == std::vector<int>{0, 3}));
    assert((index.queryAnd({"quick", "brown"}) == std::vector<int>{0, 2}));
    assert((index.queryAnd({"the", "sleeps"}) == std::vector<int>{1, 3}));
    assert(index.queryAnd({"fox", "bark"}).empty());  // no doc has both
    assert((index.queryAnd({"the"}) == std::vector<int>{0, 1, 3}));
    assert(index.queryAnd({}).empty());

    // OR queries
    assert((index.queryOr({"lazy", "bark"}) == std::vector<int>{1, 2}));
    assert((index.queryOr({"fox", "dog"}) == std::vector<int>{0, 1, 3}));
    assert((index.queryOr({"brown", "sleeps"}) == std::vector<int>{0, 1, 2, 3}));
    assert((index.queryOr({"quick", "quick"}) == std::vector<int>{0, 2}));
    assert(index.queryOr({}).empty());

    // same term twice in one doc is still one posting
    InvertedIndex dup;
    dup.addDocument(5, "spam spam spam eggs");
    assert((dup.postingList("spam") == std::vector<int>{5}));
    assert((dup.postingList("eggs") == std::vector<int>{5}));

    // out-of-order ids still give sorted postings
    InvertedIndex unsorted;
    unsorted.addDocument(9, "apple banana");
    unsorted.addDocument(2, "apple cherry");
    unsorted.addDocument(7, "banana date");
    assert((unsorted.postingList("apple") == std::vector<int>{2, 9}));
    assert((unsorted.postingList("banana") == std::vector<int>{7, 9}));
    assert((unsorted.queryAnd({"apple", "banana"}) == std::vector<int>{9}));
    assert((unsorted.queryOr({"cherry", "date"}) == std::vector<int>{2, 7}));
}

}  // namespace

void runDemo() {
    InvertedIndex index;
    index.addDocument(0, "The quick brown fox");
    index.addDocument(1, "The lazy dog sleeps");
    index.addDocument(2, "Quick brown dogs bark");
    index.addDocument(3, "The fox sleeps quickly");

    auto print = [](const std::string& label, const std::vector<int>& docs) {
        std::cout << label << " -> {";
        for (std::size_t i = 0; i < docs.size(); ++i) {
            if (i) std::cout << ", ";
            std::cout << docs[i];
        }
        std::cout << "}\n";
    };

    std::cout << "=== Inverted Index Demo ===\n";
    std::cout << "Corpus: 0:\"The quick brown fox\" 1:\"The lazy dog sleeps\"\n"
              << "        2:\"Quick brown dogs bark\" 3:\"The fox sleeps quickly\"\n";
    print("postings(\"the\")   ", index.postingList("the"));
    print("postings(\"quick\") ", index.postingList("quick"));
    print("postings(\"zebra\") ", index.postingList("zebra"));
    print("AND [the, fox]     ", index.queryAnd({"the", "fox"}));
    print("AND [fox, bark]    ", index.queryAnd({"fox", "bark"}));
    print("OR  [lazy, bark]   ", index.queryOr({"lazy", "bark"}));
    print("OR  [zebra, fox]   ", index.queryOr({"zebra", "fox"}));
    std::cout << "distinct terms indexed: " << index.termCount() << "\n";
}

int main() {
    runTests();
    runDemo();
    std::cout << "inverted_index: all tests passed\n";
    return 0;
}
