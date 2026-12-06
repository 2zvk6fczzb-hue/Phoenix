#include <cstdio>
#include <cstring>
#include <cmath>
#include <immintrin.h>
#include <unistd.h>
#include "../src/emu/m4.h"

static long bad_ex[4], bad_si[4];

static void cmp(int cat, float* a, float* b, float* c) {
    float hw[4], ex[4], si[4];
    _mm_storeu_ps(hw, _mm_fmadd_ps(_mm_loadu_ps(a), _mm_loadu_ps(b), _mm_loadu_ps(c)));
    _mm_storeu_ps(ex, emu_fmadd_ps128(_mm_loadu_ps(a), _mm_loadu_ps(b), _mm_loadu_ps(c)));
    _mm_storeu_ps(si, emu_fmadd_ps128_simple(_mm_loadu_ps(a), _mm_loadu_ps(b), _mm_loadu_ps(c)));
    for (int k = 0; k < 4; ++k) {
        if (std::memcmp(&hw[k], &ex[k], 4)) bad_ex[cat]++;
        if (std::memcmp(&hw[k], &si[k], 4)) bad_si[cat]++;
    }
}

static uint64_t native_fma_ps(unsigned n, uint64_t* sink) {
    __m128 a = _mm_set1_ps(1.5f), b = _mm_set1_ps(2.5f), c = _mm_set1_ps(-3.5f), acc = _mm_setzero_ps();
    const __m128 i1 = _mm_set1_ps(0.37f), i2 = _mm_set1_ps(0.11f), i3 = _mm_set1_ps(0.23f);
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        a = _mm_add_ps(a, i1); b = _mm_add_ps(b, i2); c = _mm_sub_ps(c, i3);
        acc = _mm_add_ps(acc, _mm_fmadd_ps(a, b, c));
    }
    uint64_t t1 = bench_rdtsc();
    float o[4]; _mm_storeu_ps(o, acc);
    uint32_t u; std::memcpy(&u, &o[0], 4);
    *sink ^= u;
    return t1 - t0;
}

int main() {
    const unsigned N = 100000;
    std::printf("PHOENIX M4 float FMA (SSE2 round-to-odd) test\n");
    std::printf("checksum_fma_ps: %016llx\n", (unsigned long long)emu_checksum_fma_ps(100000));
    if (!__builtin_cpu_supports("fma")) {
        std::printf("SKIP: no FMA hardware to compare against\n");
        return 0;
    }
    EmuRng rng(0x9e3779b97f4a7c15ull);
    for (unsigned it = 0; it < N; ++it) {
        float a[4], b[4], c[4];
        for (int k = 0; k < 4; ++k) { a[k] = m4_rf(rng); b[k] = m4_rf(rng); c[k] = m4_rf(rng); }
        cmp(0, a, b, c);
        for (int k = 0; k < 4; ++k) {
            float p = a[k] * b[k];
            uint32_t u; std::memcpy(&u, &p, 4); u += (uint32_t)(rng.next() & 7u); std::memcpy(&p, &u, 4);
            c[k] = -p;
        }
        cmp(1, a, b, c);
        for (int k = 0; k < 4; ++k) {
            a[k] = 1.0f + (float)(rng.next() & 0x1fff) / 8192.0f;
            b[k] = 1.0f + (float)(rng.next() & 0x0fff) / 4096.0f;
            float t = 1.0e-27f * (1.0f + (float)(rng.next() & 0xff) / 256.0f);
            c[k] = (rng.next() & 1u) ? t : -t;
        }
        cmp(2, a, b, c);
        for (int k = 0; k < 4; ++k) {
            a[k] = m4_rf(rng); b[k] = m4_rf(rng);
            c[k] = m4_rf(rng) / (float)(1u << (rng.next() % 30u));
        }
        cmp(3, a, b, c);
    }
    const char* nm[4] = { "random", "cancellation", "tie + tiny c", "wide exponent gap" };
    long total_bad = 0;
    for (int i = 0; i < 4; ++i) {
        std::printf("%-18s exact version: %ld / %u   simple version: %ld\n", nm[i], bad_ex[i], N * 4, bad_si[i]);
        total_bad += bad_ex[i];
    }

    const unsigned BN = 300000;
    uint64_t sink = 0;
    uint64_t c0 = bench_rdtsc(); usleep(200000); uint64_t c1 = bench_rdtsc();
    uint64_t mhz = (c1 - c0) * 5 / 1000000;
    uint64_t base = bench_min3(bench_base_fma_ps, BN, &sink);
    uint64_t emu = bench_min3(bench_emu_fma_ps, BN, &sink);
    uint64_t nat = bench_min3(native_fma_ps, BN, &sink);
    uint64_t e = bench_net_x100(emu, base, BN), n = bench_net_x100(nat, base, BN);
    std::printf("TSC approx %llu MHz. net ticks per 4-float op (x100): emu=%llu native=%llu\n",
        (unsigned long long)mhz, (unsigned long long)e, (unsigned long long)n);
    if (mhz) std::printf("estimated ns per 4-float op: emu=%llu\n", (unsigned long long)(e * 10 / mhz));
    std::printf("sink=%llx\n", (unsigned long long)sink);

    if (total_bad) { std::printf("RESULT: FAIL (exact version differs from hardware)\n"); return 1; }
    std::printf("RESULT: PASS (exact version matches hardware FMA on all categories)\n");
    return 0;
}
