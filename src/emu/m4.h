#pragma once
#include <cstdint>
#include <cstring>
#include "selftest.h"
#include "bench.h"
#include "fma_sse.h"

// M4 helpers: deterministic checksum and speed test for the 4-lane float FMA emulation.

static inline float m4_rf(EmuRng& rng) { return (float)rng.next_double(); }

// Deterministic mixed inputs (random, tie-breaking, cancellation, wide exponent gap).
inline uint64_t emu_checksum_fma_ps(unsigned n) {
    EmuRng rng(0x0123456789abcdefull);
    uint64_t h = 1469598103934665603ull;
    for (unsigned i = 0; i < n; ++i) {
        float a[4], b[4], c[4], r[4];
        unsigned cat = i & 3u;
        for (int k = 0; k < 4; ++k) {
            if (cat == 0) {
                a[k] = m4_rf(rng); b[k] = m4_rf(rng); c[k] = m4_rf(rng);
            } else if (cat == 1) {
                a[k] = 1.0f + (float)(rng.next() & 0x1fff) / 8192.0f;
                b[k] = 1.0f + (float)(rng.next() & 0x0fff) / 4096.0f;
                float t = 1.0e-27f * (1.0f + (float)(rng.next() & 0xff) / 256.0f);
                c[k] = (rng.next() & 1u) ? t : -t;
            } else if (cat == 2) {
                a[k] = m4_rf(rng); b[k] = m4_rf(rng);
                float p = a[k] * b[k];
                uint32_t u; std::memcpy(&u, &p, 4);
                u += (uint32_t)(rng.next() & 7u);
                std::memcpy(&p, &u, 4);
                c[k] = -p;
            } else {
                a[k] = m4_rf(rng); b[k] = m4_rf(rng);
                c[k] = m4_rf(rng) / (float)(1u << (rng.next() % 30u));
            }
        }
        __m128 v = emu_fmadd_ps128(_mm_loadu_ps(a), _mm_loadu_ps(b), _mm_loadu_ps(c));
        _mm_storeu_ps(r, v);
        for (int k = 0; k < 4; ++k) {
            uint32_t bits; std::memcpy(&bits, &r[k], 4);
            h = emu_fnv_mix(h, bits);
        }
    }
    return h;
}

// Speed: ticks for n calls of the 4-lane emulation (loop-carried inputs, baseline subtracted by caller).
inline uint64_t bench_base_fma_ps(unsigned n, uint64_t* sink) {
    __m128 a = _mm_set1_ps(1.5f), b = _mm_set1_ps(2.5f), c = _mm_set1_ps(-3.5f), acc = _mm_setzero_ps();
    const __m128 i1 = _mm_set1_ps(0.37f), i2 = _mm_set1_ps(0.11f), i3 = _mm_set1_ps(0.23f);
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        a = _mm_add_ps(a, i1); b = _mm_add_ps(b, i2); c = _mm_sub_ps(c, i3);
        acc = _mm_add_ps(acc, _mm_add_ps(a, _mm_add_ps(b, c)));
    }
    uint64_t t1 = bench_rdtsc();
    float o[4]; _mm_storeu_ps(o, acc);
    uint32_t u; std::memcpy(&u, &o[0], 4);
    *sink ^= u;
    return t1 - t0;
}

inline uint64_t bench_emu_fma_ps(unsigned n, uint64_t* sink) {
    __m128 a = _mm_set1_ps(1.5f), b = _mm_set1_ps(2.5f), c = _mm_set1_ps(-3.5f), acc = _mm_setzero_ps();
    const __m128 i1 = _mm_set1_ps(0.37f), i2 = _mm_set1_ps(0.11f), i3 = _mm_set1_ps(0.23f);
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        a = _mm_add_ps(a, i1); b = _mm_add_ps(b, i2); c = _mm_sub_ps(c, i3);
        acc = _mm_add_ps(acc, emu_fmadd_ps128(a, b, c));
    }
    uint64_t t1 = bench_rdtsc();
    float o[4]; _mm_storeu_ps(o, acc);
    uint32_t u; std::memcpy(&u, &o[0], 4);
    *sink ^= u;
    return t1 - t0;
}
