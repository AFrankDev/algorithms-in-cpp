// Bloom filter: no false negatives, some false positives.
// m bits, k probes derived from one FNV-1a hash of the key.

#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr std::size_t kM = 10240;  // bits in the filter
constexpr std::size_t kK = 7;      // hash functions per key

// 64-bit FNV-1a, one base hash per key
std::uint64_t fnv1a(const std::string& s) {
    std::uint64_t h = 1469598103934665603ULL;  // FNV offset basis
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;  // FNV prime
    }
    return h;
}

// FNV-1a alone is weak on similar keys, so mix it before deriving probes
std::uint64_t mix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

class BloomFilter {
public:
    BloomFilter(std::size_t m, std::size_t k) : m_(m), k_(k), bits_(m, false) {}

    void add(const std::string& key) {
        for (std::size_t i = 0; i < k_; ++i) {
            bits_[index(key, i)] = true;
        }
    }

    // true only if all k bits are set
    bool contains(const std::string& key) const {
        for (std::size_t i = 0; i < k_; ++i) {
            if (!bits_[index(key, i)]) return false;
        }
        return true;
    }

    std::size_t size() const { return m_; }
    std::size_t hashCount() const { return k_; }

    // expected fp rate after inserting n keys
    double theoreticalFpRate(std::size_t n) const {
        if (n == 0) return 0.0;
        double ex = std::exp(-static_cast<double>(k_) * static_cast<double>(n) /
                             static_cast<double>(m_));
        double p = 1.0 - ex;
        return std::pow(p, static_cast<double>(k_));
    }

private:
    // double hashing: base + i * delta mod m, delta forced odd so probes spread
    std::size_t index(const std::string& key, std::size_t i) const {
        std::uint64_t base = mix64(fnv1a(key));
        std::uint64_t delta = mix64(base ^ 0xA0761D6478BD642FULL) | 1ULL;
        std::uint64_t pos = (base + i * delta) % m_;
        return static_cast<std::size_t>(pos);
    }

    std::size_t m_;
    std::size_t k_;
    std::vector<bool> bits_;
};

}  // namespace

int main() {
    // tests
    BloomFilter bf(kM, kK);

    // no false negatives
    for (int i = 0; i < 1000; ++i) {
        bf.add("key-" + std::to_string(i));
    }
    for (int i = 0; i < 1000; ++i) {
        assert(bf.contains("key-" + std::to_string(i)));
    }

    // observed fp rate below the theoretical one
    {
        const double theory = bf.theoreticalFpRate(1000);
        int falsePositives = 0;
        const int probes = 10000;
        for (int i = 0; i < probes; ++i) {
            if (bf.contains("probe-" + std::to_string(i))) ++falsePositives;
        }
        double observed = static_cast<double>(falsePositives) / probes;
        assert(observed < theory);
        std::cout << "FP theory=" << theory << " observed=" << observed
                  << " (" << falsePositives << "/" << probes << ")\n";
    }

    // fresh filter contains nothing
    {
        BloomFilter empty(kM, kK);
        assert(!empty.contains("anything"));
        assert(!empty.contains(""));
        assert(empty.size() == kM);
        assert(empty.hashCount() == kK);
        assert(empty.theoreticalFpRate(0) == 0.0);
    }

    // estimate gets worse as it fills up
    {
        assert(bf.theoreticalFpRate(500) < bf.theoreticalFpRate(1000));
        assert(bf.theoreticalFpRate(1000) < bf.theoreticalFpRate(5000));
    }

    // demo
    std::cout << "Bloom filter demo (m=" << kM << " bits, k=" << kK << ")\n";
    BloomFilter demo(kM, kK);
    for (int i = 0; i < 1000; ++i) demo.add("key-" + std::to_string(i));
    std::cout << "contains key-42   : " << std::boolalpha
              << demo.contains("key-42") << "\n";
    std::cout << "contains key-999  : " << demo.contains("key-999") << "\n";
    std::cout << "contains key-1000 : " << demo.contains("key-1000")
              << " (never inserted)\n";
    std::cout << "theoretical FP rate at n=1000: "
              << demo.theoreticalFpRate(1000) << "\n";

    return 0;
}
