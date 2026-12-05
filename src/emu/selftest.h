#pragma once
#include <cstdint>
#include <cstring>
#include "bmi2.h"
#include "fma.h"

// Deterministic software-only self test. No special CPU instructions are used,
// so the same checksums can be computed on any x86-64 CPU (CI machine and PS4).

struct EmuRng {
    uint64_t s;
    explicit EmuRng(uint64_t seed) : s(seed) {}
    uint64_t next() {
        s ^= s << 13;
        s ^= s >> 7;
        s ^= s << 17;
        return s;
    }
    // double in a moderate range [-1024, 1024) with random mantissa
    double next_double() {
        uint64_t r = next();
        double m = (double)(r >> 11) / 9007199254740992.0; // [0,1)
        double sign = (r & 1u) ? -1.0 : 1.0;
        return sign * (m * 2048.0);
    }
};

inline uint64_t emu_fnv_mix(uint64_t h, uint64_t v) {
    h ^= v;
    h *= 1099511628211ull;
    return h;
}

inline uint64_t emu_checksum_bmi2(unsigned n) {
    EmuRng rng(0x1234567890abcdefull);
    uint64_t h = 1469598103934665603ull;
    for (unsigned i = 0; i < n; ++i) {
        uint64_t src = rng.next();
        uint64_t mask = rng.next();
        h = emu_fnv_mix(h, emu_pext64(src, mask));
        h = emu_fnv_mix(h, emu_pdep64(src, mask));
    }
    return h;
}

inline uint64_t emu_checksum_fma(unsigned n) {
    EmuRng rng(0xfedcba0987654321ull);
    uint64_t h = 1469598103934665603ull;
    for (unsigned i = 0; i < n; ++i) {
        double a = rng.next_double(), b = rng.next_double(), c = rng.next_double();
        double r = emu_fma_dekker(a, b, c);
        uint64_t bits;
        std::memcpy(&bits, &r, 8);
        h = emu_fnv_mix(h, bits);
    }
    return h;
}
