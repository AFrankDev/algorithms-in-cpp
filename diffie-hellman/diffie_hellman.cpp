// diffie-hellman key exchange using square-and-multiply modpow.
// p = 104729, g = 2.

#include <cassert>
#include <cstdint>
#include <iostream>

namespace {

using u64 = std::uint64_t;

// (a*b) % m, product fits in 64 bits since m < 2^32
u64 mulMod(u64 a, u64 b, u64 m) {
    return (a * b) % m;
}

// square-and-multiply, a^e mod m in O(log e) steps
u64 modPow(u64 a, u64 e, u64 m) {
    if (m == 1) return 0;
    u64 result = 1 % m;
    a %= m;
    while (e > 0) {
        if (e & 1ULL) result = mulMod(result, a, m);
        a = mulMod(a, a, m);
        e >>= 1;
    }
    return result;
}

// slow repeated-multiply pow, tests only
u64 modPowNaive(u64 a, u64 e, u64 m) {
    if (m == 1) return 0;
    u64 result = 1 % m;
    a %= m;
    for (u64 i = 0; i < e; ++i) result = mulMod(result, a, m);
    return result;
}

constexpr u64 kP = 104729;  // agreed-upon prime
constexpr u64 kG = 2;       // agreed-upon generator

// A party's public value: g^private mod p.
u64 publicKey(u64 priv) {
    return modPow(kG, priv, kP);
}

// Shared secret from own private and the other party's public value.
u64 sharedSecret(u64 priv, u64 otherPublic) {
    return modPow(otherPublic, priv, kP);
}

}  // namespace

int main() {
    // tests

    // modpow matches the naive loop, edges included
    {
        struct Case { u64 a, e, m; };
        const Case cases[] = {
            {2, 10, 1000},   {3, 5, 100},     {0, 7, 13},
            {5, 0, 97},      {0, 0, 97},      {7, 1, 13},
            {123456, 65537, 104729}, {kG, kP - 1, kP},  // g^(p-1) == 1
            {kG, 4321, kP},  {kG, 99999, kP},
        };
        for (const auto& c : cases) {
            assert(modPow(c.a, c.e, c.m) == modPowNaive(c.a, c.e, c.m));
        }
        // 2^(p-1) mod p == 1
        assert(modPow(kG, kP - 1, kP) == 1);
    }

    // both sides end up with the same secret
    const u64 alicePriv = 4321;
    const u64 bobPriv = 8675;
    const u64 alicePub = publicKey(alicePriv);
    const u64 bobPub = publicKey(bobPriv);
    const u64 aliceSecret = sharedSecret(alicePriv, bobPub);
    const u64 bobSecret = sharedSecret(bobPriv, alicePub);
    assert(aliceSecret == bobSecret);
    assert(aliceSecret < kP);

    // different privates give different secrets
    {
        const u64 otherPriv = 999;
        const u64 otherSecret = sharedSecret(otherPriv, alicePub);
        assert(otherSecret != aliceSecret);
        // the real peer still lands on the common secret
        assert(sharedSecret(alicePriv, publicKey(otherPriv)) == otherSecret);
    }

    // exchanging with own public key gives g^(a*b) mod p
    assert(sharedSecret(alicePriv, alicePub) == modPow(kG, alicePriv * alicePriv, kP));

    // demo
    std::cout << "Diffie-Hellman demo (p=" << kP << ", g=" << kG << ")\n";
    std::cout << "alice private=" << alicePriv << " public=" << alicePub << "\n";
    std::cout << "bob   private=" << bobPriv << " public=" << bobPub << "\n";
    std::cout << "alice computes shared secret: " << aliceSecret << "\n";
    std::cout << "bob   computes shared secret: " << bobSecret << "\n";
    std::cout << "secrets match: " << std::boolalpha
              << (aliceSecret == bobSecret) << "\n";

    return 0;
}
