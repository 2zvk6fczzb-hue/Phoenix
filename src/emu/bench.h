#pragma once
#include <cstdint>
#include "bmi2.h"
#include "fma.h"

// Micro-benchmarks for the software emulation. Timing uses the CPU time stamp
// counter (RDTSC), so no OS timing functions are needed. Ticks are TSC ticks,
// not necessarily core clock cycles. Measure the TSC rate with bench_tsc_hz().

static inline uint64_t bench_rdtsc() {
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

static inline uint64_t bench_xs(uint64_t& s) {
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return s;
}

// Baseline: random input generation and accumulation only.
inline uint64_t bench_base_int(unsigned n, uint64_t* sink) {
    uint64_t s = 88172645463325252ull, acc = 0;
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        uint64_t a = bench_xs(s), m = bench_xs(s);
        acc ^= a + m;
    }
    uint64_t t1 = bench_rdtsc();
    *sink ^= acc;
    return t1 - t0;
}

inline uint64_t bench_emu_pext(unsigned n, uint64_t* sink) {
    uint64_t s = 88172645463325252ull, acc = 0;
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        uint64_t a = bench_xs(s), m = bench_xs(s);
        acc ^= emu_pext64(a, m);
    }
    uint64_t t1 = bench_rdtsc();
    *sink ^= acc;
    return t1 - t0;
}

inline uint64_t bench_emu_pdep(unsigned n, uint64_t* sink) {
    uint64_t s = 88172645463325252ull, acc = 0;
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        uint64_t a = bench_xs(s), m = bench_xs(s);
        acc ^= emu_pdep64(a, m);
    }
    uint64_t t1 = bench_rdtsc();
    *sink ^= acc;
    return t1 - t0;
}

inline uint64_t bench_base_fma(unsigned n, uint64_t* sink) {
    double a = 1.5, b = 2.5, c = -3.5, acc = 0.0;
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        a += 0.37; b += 0.11; c -= 0.23;
        acc += a + b + c;
    }
    uint64_t t1 = bench_rdtsc();
    union { double d; uint64_t u; } cv; cv.d = acc;
    *sink ^= cv.u;
    return t1 - t0;
}

inline uint64_t bench_emu_fma_dekker(unsigned n, uint64_t* sink) {
    double a = 1.5, b = 2.5, c = -3.5, acc = 0.0;
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        a += 0.37; b += 0.11; c -= 0.23;
        acc += emu_fma_dekker(a, b, c);
    }
    uint64_t t1 = bench_rdtsc();
    union { double d; uint64_t u; } cv; cv.d = acc;
    *sink ^= cv.u;
    return t1 - t0;
}

inline uint64_t bench_emu_fma_naive(unsigned n, uint64_t* sink) {
    double a = 1.5, b = 2.5, c = -3.5, acc = 0.0;
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        a += 0.37; b += 0.11; c -= 0.23;
        acc += emu_fma_naive(a, b, c);
    }
    uint64_t t1 = bench_rdtsc();
    union { double d; uint64_t u; } cv; cv.d = acc;
    *sink ^= cv.u;
    return t1 - t0;
}

// Best (smallest) of 3 runs to reduce noise.
typedef uint64_t (*BenchFn)(unsigned, uint64_t*);
inline uint64_t bench_min3(BenchFn fn, unsigned n, uint64_t* sink) {
    uint64_t best = fn(n, sink);
    for (int r = 0; r < 2; ++r) {
        uint64_t t = fn(n, sink);
        if (t < best) best = t;
    }
    return best;
}

// Net ticks per operation after subtracting the baseline, in 1/100 ticks.
inline uint64_t bench_net_x100(uint64_t total, uint64_t base, unsigned n) {
    uint64_t net = total > base ? total - base : 0;
    return (net * 100) / n;
}
