// Naive DFT (any length) and iterative radix-2 FFT (power-of-two only).
// fft/ifft throw std::invalid_argument on lengths that aren't powers of two.

#include <algorithm>
#include <cassert>
#include <cmath>
#include <complex>
#include <iostream>
#include <stdexcept>
#include <vector>

using Complex = std::complex<double>;
constexpr double kPi = 3.14159265358979323846;

bool isPowerOfTwo(std::size_t n) {
    return n != 0 && (n & (n - 1)) == 0;
}

std::vector<Complex> dft(const std::vector<Complex>& x) {
    const std::size_t n = x.size();
    if (n == 0) return {};

    std::vector<Complex> out(n, Complex{0.0, 0.0});
    for (std::size_t k = 0; k < n; ++k) {
        Complex sum{0.0, 0.0};
        for (std::size_t j = 0; j < n; ++j) {
            const double angle = -2.0 * kPi * static_cast<double>(j) *
                                 static_cast<double>(k) / static_cast<double>(n);
            sum += x[j] * std::polar(1.0, angle);
        }
        out[k] = sum;
    }
    return out;
}

std::vector<Complex> fft(const std::vector<Complex>& x) {
    const std::size_t n = x.size();
    if (n == 0) return {};
    if (!isPowerOfTwo(n)) {
        throw std::invalid_argument("fft: length must be a power of two");
    }
    if (n == 1) return x;

    // bit-reversal permutation of the input
    std::vector<Complex> a(n);
    std::size_t bits = 0;
    while ((std::size_t{1} << bits) < n) ++bits;
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t rev = 0;
        for (std::size_t b = 0; b < bits; ++b) {
            if (i & (std::size_t{1} << b)) rev |= std::size_t{1} << (bits - 1 - b);
        }
        a[rev] = x[i];
    }

    // butterfly stages, len doubles each round: 2, 4, 8, ..., n
    for (std::size_t len = 2; len <= n; len <<= 1) {
        const double ang = -2.0 * kPi / static_cast<double>(len);
        const Complex wLen = std::polar(1.0, ang);
        for (std::size_t start = 0; start < n; start += len) {
            Complex w{1.0, 0.0};
            const std::size_t half = len >> 1;
            for (std::size_t j = 0; j < half; ++j) {
                const Complex u = a[start + j];
                const Complex v = a[start + j + half] * w;
                a[start + j] = u + v;
                a[start + j + half] = u - v;
                w *= wLen;
            }
        }
    }
    return a;
}

std::vector<Complex> ifft(const std::vector<Complex>& X) {
    const std::size_t n = X.size();
    if (n == 0) return {};
    if (!isPowerOfTwo(n)) {
        throw std::invalid_argument("ifft: length must be a power of two");
    }

    // conjugate, run fft, conjugate again, scale by 1/n
    std::vector<Complex> conj(n);
    for (std::size_t i = 0; i < n; ++i) conj[i] = std::conj(X[i]);
    std::vector<Complex> fwd = fft(conj);
    const double scale = 1.0 / static_cast<double>(n);
    for (std::size_t i = 0; i < n; ++i) fwd[i] = std::conj(fwd[i]) * scale;
    return fwd;
}

double maxAbsDiff(const std::vector<Complex>& a, const std::vector<Complex>& b) {
    assert(a.size() == b.size());
    double worst = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        worst = std::max(worst, std::abs(a[i] - b[i]));
    }
    return worst;
}

// index of the largest-magnitude entry, ties go to the smaller index
std::size_t argmaxMagnitude(const std::vector<Complex>& v) {
    assert(!v.empty());
    double maxMag = 0.0;
    for (const Complex& c : v) maxMag = std::max(maxMag, std::abs(c));
    const double tolerance = 1e-9 * std::max(maxMag, 1.0);
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (std::abs(v[i]) >= maxMag - tolerance) return i;
    }
    return 0;  // unreachable
}

void runTests() {
    // length 0 and 1
    assert(fft({}).empty());
    assert(ifft({}).empty());
    assert(dft({}).empty());
    {
        const std::vector<Complex> one = {{3.5, -1.25}};
        assert(fft(one) == one);
        assert(ifft(one) == one);
        assert(dft(one) == one);
    }

    // non-power-of-two throws for fft/ifft, dft takes any length
    {
        bool threw = false;
        try {
            fft(std::vector<Complex>(3));
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    {
        bool threw = false;
        try {
            fft(std::vector<Complex>(6));
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    {
        bool threw = false;
        try {
            ifft(std::vector<Complex>(5));
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    // dft handles n = 3 just fine
    assert(dft(std::vector<Complex>(3)).size() == 3);

    // fft matches dft within 1e-9
    const std::vector<std::vector<Complex>> signals = {
        {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0},
        {1.0, 0.0},
        {0.0, 1.0, 0.0, -1.0},
        {Complex{1.0, 1.0}, Complex{2.0, -0.5}, Complex{0.0, 0.0},
         Complex{-1.0, 3.0}, Complex{0.25, 0.25}, Complex{7.0, -2.0},
         Complex{-4.0, 0.0}, Complex{0.5, 0.5}},
        {2.0, -1.0, 0.5, 0.0, 0.0, 0.0, 0.0, 0.0},
    };
    for (const auto& sig : signals) {
        assert(maxAbsDiff(fft(sig), dft(sig)) < 1e-9);
    }

    // sine peaks at the expected bin
    {
        const std::size_t n = 64;
        const std::size_t k = 5;
        std::vector<Complex> x(n);
        for (std::size_t j = 0; j < n; ++j) {
            x[j] = std::sin(2.0 * kPi * static_cast<double>(k) *
                            static_cast<double>(j) / static_cast<double>(n));
        }
        const std::vector<Complex> X = fft(x);
        // peak at bins k and n-k, magnitude n/2
        assert(argmaxMagnitude(X) == k);
        assert(std::abs(X[k] - Complex{0.0, -32.0}) < 1e-9);
        assert(std::abs(X[n - k] - Complex{0.0, 32.0}) < 1e-9);
        assert(std::abs(std::abs(X[k]) - 32.0) < 1e-9);
        // other bins are ~0
        for (std::size_t b = 0; b < n; ++b) {
            if (b == k || b == n - k) continue;
            assert(std::abs(X[b]) < 1e-8);
        }
        // matches the naive dft too
        assert(maxAbsDiff(X, dft(x)) < 1e-9);
    }

    // ifft(fft(x)) round-trips
    {
        std::vector<Complex> x = {{1.0, 0.0},  {2.0, -1.0}, {-0.5, 0.25},
                                  {0.0, 3.0},  {4.0, 4.0},  {-2.0, 0.5},
                                  {0.75, -0.75}, {1.5, 0.0}};
        assert(maxAbsDiff(ifft(fft(x)), x) < 1e-9);
        // same through the naive dft
        assert(maxAbsDiff(ifft(dft(x)), x) < 1e-9);
    }
    {
        // deterministic signal of length 16
        std::vector<Complex> x(16);
        for (std::size_t i = 0; i < x.size(); ++i) {
            x[i] = Complex{std::sin(1.7 * i), std::cos(0.9 * i + 0.3)};
        }
        assert(maxAbsDiff(ifft(fft(x)), x) < 1e-9);
        // parseval: energy is preserved between time and freq
        double timeEnergy = 0.0, freqEnergy = 0.0;
        for (std::size_t i = 0; i < x.size(); ++i) {
            timeEnergy += std::norm(x[i]);
            freqEnergy += std::norm(fft(x)[i]);
        }
        assert(std::abs(freqEnergy - static_cast<double>(x.size()) * timeEnergy) <
               1e-6);
    }
}

void runDemo() {
    const std::size_t n = 64;
    const std::size_t k = 7;
    std::vector<Complex> signal(n);
    for (std::size_t j = 0; j < n; ++j) {
        signal[j] = std::sin(2.0 * kPi * static_cast<double>(k) *
                             static_cast<double>(j) / static_cast<double>(n));
    }
    const std::vector<Complex> spectrum = fft(signal);

    std::cout << "=== Fourier Transform Demo ===\n";
    std::cout << "signal: " << n << "-point sine wave at frequency bin " << k
              << "\n";
    std::cout << "strongest bin (FFT)     : " << argmaxMagnitude(spectrum) << "\n";
    std::cout << "|X[" << k << "]| = " << std::abs(spectrum[k])
              << " (expected n/2 = " << n / 2 << ")\n";

    // fft and dft agree on a small signal
    const std::vector<Complex> x = {{1.0, 1.0}, {2.0, -1.0}, {0.0, 0.0},
                                    {-1.0, 3.0}};
    std::cout << "4-point signal: [1+i, 2-i, 0, -1+3i]\n";
    const std::vector<Complex> Xfft = fft(x);
    const std::vector<Complex> Xdft = dft(x);
    for (std::size_t i = 0; i < x.size(); ++i) {
        std::cout << "  X[" << i << "] fft = (" << Xfft[i].real() << ", "
                  << Xfft[i].imag() << ")   dft = (" << Xdft[i].real() << ", "
                  << Xdft[i].imag() << ")\n";
    }
    std::cout << "max |fft - dft| = " << maxAbsDiff(Xfft, Xdft) << "\n";

    const std::vector<Complex> roundTrip = ifft(Xfft);
    std::cout << "max |ifft(fft(x)) - x| = " << maxAbsDiff(roundTrip, x) << "\n";
}

int main() {
    runTests();
    runDemo();
    std::cout << "All Fourier transform tests passed.\n";
    return 0;
}
