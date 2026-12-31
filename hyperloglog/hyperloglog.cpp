// HyperLogLog: estimate distinct count from registers.
// p = 10, so 1024 registers and about 3.25% standard error.

#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {

constexpr int kP = 10;                       // precision bits
constexpr std::size_t kRegisters = 1u << kP; // number of registers (m)

// splitmix64-style hash for an integer
std::uint64_t hash64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

// position of the first 1-bit counting from the high end; all-zero w gives bits + 1
int rho(std::uint64_t w, int bits) {
    if (w == 0) return bits + 1;
    int pos = 1;
    while (((w >> (64 - pos)) & 1ULL) == 0ULL) ++pos;
    return pos;
}

class HyperLogLog {
public:
    HyperLogLog() : registers_(kRegisters, 0) {}

    void add(std::uint64_t value) {
        std::uint64_t h = hash64(value);
        // top p bits pick the register, the rest goes to rho
        std::size_t idx = static_cast<std::size_t>(h >> (64 - kP));
        std::uint64_t suffix = (h << kP);  // remaining bits for rho
        int r = rho(suffix, 64 - kP);
        if (r > registers_[idx]) registers_[idx] = static_cast<std::uint8_t>(r);
    }

    void addAll(const std::vector<std::uint64_t>& values) {
        for (std::uint64_t v : values) add(v);
    }

    double estimate() const {
        double sum = 0.0;
        std::size_t zeros = 0;
        for (std::uint8_t r : registers_) {
            sum += std::ldexp(1.0, -static_cast<int>(r));  // 2^-r
            if (r == 0) ++zeros;
        }
        double m = static_cast<double>(kRegisters);
        // raw harmonic mean estimator
        double est = (sum > 0.0) ? alpha() * m * m / sum : 0.0;
        // small range: linear counting, also gives 0 for the empty set
        if (est <= 2.5 * m && zeros > 0) {
            est = m * std::log(m / static_cast<double>(zeros));
        }
        // no large-range correction, 64-bit hashes don't saturate here
        return est;
    }

private:
    // bias correction constant
    static double alpha() {
        double m = static_cast<double>(kRegisters);
        return 0.7213 / (1.0 + 1.079 / m);
    }

    std::vector<std::uint8_t> registers_;
};

}  // namespace

int main() {
    // tests

    // tiny sets: linear counting lands within 0.6 (rounds exact up to 31)
    for (std::uint64_t n = 1; n <= 32; ++n) {
        HyperLogLog hll;
        for (std::uint64_t i = 0; i < n; ++i) hll.add(7 + i);
        double est = hll.estimate();
        assert(std::fabs(est - static_cast<double>(n)) <= 0.6);
        if (n <= 31) {
            assert(std::llround(est) == static_cast<long long>(n));
        }
    }

    // 10000 keys, within 10%
    {
        HyperLogLog hll;
        std::vector<std::uint64_t> data;
        for (std::uint64_t i = 0; i < 10000; ++i) data.push_back(i * 2654435761ULL);
        hll.addAll(data);
        double est = hll.estimate();
        assert(std::fabs(est - 10000.0) <= 0.10 * 10000.0);
        std::cout << "n=10000 estimate=" << est << "\n";
    }

    // 50000 keys, within 10%
    {
        HyperLogLog hll;
        std::vector<std::uint64_t> data;
        for (std::uint64_t i = 0; i < 50000; ++i) {
            data.push_back(i * 40503ULL + 12345ULL);
        }
        hll.addAll(data);
        double est = hll.estimate();
        assert(std::fabs(est - 50000.0) <= 0.10 * 50000.0);
        std::cout << "n=50000 estimate=" << est << "\n";
    }

    // same input twice gives same estimate, empty set gives 0
    {
        HyperLogLog a, b;
        for (std::uint64_t i = 0; i < 5000; ++i) {
            a.add(i * 77 + 3);
            b.add(i * 77 + 3);
        }
        assert(a.estimate() == b.estimate());

        HyperLogLog empty;
        assert(empty.estimate() == 0.0);
    }

    // feeding duplicates doesn't inflate the count
    {
        HyperLogLog once;
        for (std::uint64_t i = 0; i < 1000; ++i) once.add(i);
        HyperLogLog many;
        for (int rep = 0; rep < 5; ++rep) {
            for (std::uint64_t i = 0; i < 1000; ++i) many.add(i);
        }
        assert(once.estimate() == many.estimate());
    }

    // demo
    std::cout << "HyperLogLog demo (p=" << kP << ", registers=" << kRegisters
              << ")\n";
    HyperLogLog demo;
    std::cout << "empty set            -> " << demo.estimate() << "\n";
    for (std::uint64_t i = 0; i < 100000; ++i) demo.add(i * 2654435761ULL);
    std::cout << "100000 distinct keys -> " << demo.estimate()
              << " (relative error "
              << (demo.estimate() - 100000.0) / 100000.0 << ")\n";

    return 0;
}
