// minhash + banding lsh for set similarity (jaccard).
// 128 perms, 16 bands x 8 rows.

#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int kPermutations = 128;  // signature length
constexpr int kBands = 16;          // LSH bands
constexpr int kRows = 8;            // rows per band (kBands * kRows == 128)
constexpr std::uint64_t kPrime = 2147483647ULL;  // 2^31 - 1, hash range

using Signature = std::vector<std::uint32_t>;
using StringSet = std::vector<std::string>;

// fnv-1a then avalanche mix, turns strings into ints
std::uint64_t elementHash(const std::string& s) {
    std::uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    h += 0x9E3779B97F4A7C15ULL;
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ULL;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBULL;
    return h ^ (h >> 31);
}

// perm i's a, nonzero so the map really permutes mod P
std::uint64_t permA(int i) {
    std::uint64_t x = static_cast<std::uint64_t>(i) + 1;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    x = x ^ (x >> 31);
    return (x % (kPrime - 1)) + 1;
}

std::uint64_t permB(int i) {
    std::uint64_t x = static_cast<std::uint64_t>(i) + 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return (x ^ (x >> 31)) % kPrime;
}

// sig[i] = smallest hash of the set under perm i
Signature minhash(const StringSet& s) {
    Signature sig(kPermutations, 0);
    for (int i = 0; i < kPermutations; ++i) {
        std::uint64_t a = permA(i);
        std::uint64_t b = permB(i);
        std::uint32_t best = 0;
        bool first = true;
        for (const auto& elem : s) {
            std::uint64_t x = elementHash(elem) % kPrime;
            std::uint32_t v = static_cast<std::uint32_t>((a * x + b) % kPrime);
            if (first || v < best) {
                best = v;
                first = false;
            }
        }
        sig[i] = best;
    }
    return sig;
}

// fraction of matching positions
double jaccardEstimate(const Signature& a, const Signature& b) {
    assert(a.size() == b.size());
    int matches = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i] == b[i]) ++matches;
    }
    return static_cast<double>(matches) / static_cast<double>(a.size());
}

// exact jaccard on sorted deduped sets, both empty -> 1.0
double exactJaccard(const StringSet& a, const StringSet& b) {
    std::size_t i = 0, j = 0, inter = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) { ++inter; ++i; ++j; }
        else if (a[i] < b[j]) ++i;
        else ++j;
    }
    std::size_t uni = a.size() + b.size() - inter;
    if (uni == 0) return 1.0;
    return static_cast<double>(inter) / static_cast<double>(uni);
}

// sorted, deduped, so set order is canonical
StringSet makeSet(std::vector<std::string> v) {
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

// bucket each set by its bands; shared bucket -> candidate pair
std::map<std::string, std::vector<std::size_t>> buildBuckets(
    const std::vector<Signature>& sigs) {
    std::map<std::string, std::vector<std::size_t>> buckets;
    for (std::size_t s = 0; s < sigs.size(); ++s) {
        for (int band = 0; band < kBands; ++band) {
            std::string key = std::to_string(band);
            for (int row = 0; row < kRows; ++row) {
                key.push_back(':');
                key += std::to_string(
                    sigs[s][static_cast<std::size_t>(band * kRows + row)]);
            }
            buckets[key].push_back(s);
        }
    }
    return buckets;
}

// True if sets i and j land together in at least one band bucket.
bool isCandidate(const std::map<std::string, std::vector<std::size_t>>& buckets,
                 std::size_t i, std::size_t j) {
    for (const auto& kv : buckets) {
        const auto& v = kv.second;
        bool hasI = std::find(v.begin(), v.end(), i) != v.end();
        bool hasJ = std::find(v.begin(), v.end(), j) != v.end();
        if (hasI && hasJ) return true;
    }
    return false;
}

}  // namespace

int main() {
    // base: 100 tokens; near: 90 shared + 10 alt; far: disjoint 100
    StringSet base, near, far;
    for (int i = 0; i < 100; ++i) base.push_back("tok-" + std::to_string(i));
    for (int i = 10; i < 100; ++i) near.push_back("tok-" + std::to_string(i));
    for (int i = 0; i < 10; ++i) near.push_back("alt-" + std::to_string(i));
    for (int i = 500; i < 600; ++i) far.push_back("tok-" + std::to_string(i));
    base = makeSet(base);
    near = makeSet(near);
    far = makeSet(far);

    const Signature sigBase = minhash(base);
    const Signature sigNear = minhash(near);
    const Signature sigFar = minhash(far);

    // tests

    // same set gives estimate exactly 1.0
    {
        assert(jaccardEstimate(sigBase, minhash(base)) == 1.0);
        StringSet copy = base;
        assert(jaccardEstimate(sigBase, minhash(copy)) == 1.0);
        assert(exactJaccard(base, copy) == 1.0);
    }

    // disjoint sets: exact 0.0, estimate near 0
    {
        assert(exactJaccard(base, far) == 0.0);
        double est = jaccardEstimate(sigBase, sigFar);
        assert(est < 0.1);
    }

    // estimate close to exact (90/110 = 0.818...)
    {
        double exact = exactJaccard(base, near);
        double est = jaccardEstimate(sigBase, sigNear);
        assert(exact > 0.80 && exact < 0.83);
        assert(std::abs(est - exact) <= 0.15);
        std::cout << "exact jaccard(base,near)=" << exact
                  << " estimate=" << est << "\n";
    }

    // similar pair scores well above the far pair
    {
        double simEst = jaccardEstimate(sigBase, sigNear);
        double farEst = jaccardEstimate(sigBase, sigFar);
        assert(simEst > farEst + 0.5);
        assert(exactJaccard(base, near) > exactJaccard(base, far) + 0.5);
    }

    // banding: near is a candidate, far is not
    {
        std::vector<Signature> sigs = {sigBase, sigNear, sigFar};
        auto buckets = buildBuckets(sigs);
        assert(isCandidate(buckets, 0, 1));   // near
        assert(!isCandidate(buckets, 0, 2));  // far
    }

    // demo
    std::cout << "MinHash LSH demo (" << kPermutations << " perms, "
              << kBands << " bands x " << kRows << " rows)\n";
    std::cout << "jaccard(base, near) exact="
              << exactJaccard(base, near) << " est="
              << jaccardEstimate(sigBase, sigNear) << "\n";
    std::cout << "jaccard(base, far)  exact="
              << exactJaccard(base, far) << " est="
              << jaccardEstimate(sigBase, sigFar) << "\n";
    {
        std::vector<Signature> sigs = {sigBase, sigNear, sigFar};
        auto buckets = buildBuckets(sigs);
        std::cout << "candidate(base, near)=" << std::boolalpha
                  << isCandidate(buckets, 0, 1)
                  << "  candidate(base, far)=" << isCandidate(buckets, 0, 2)
                  << "\n";
    }

    return 0;
}
