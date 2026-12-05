#include <cstdio>
#include <immintrin.h>
#include <unistd.h>
#include "../src/emu/bench.h"

static const unsigned N = 300000;

static uint64_t native_pext(unsigned n, uint64_t* sink) {
    uint64_t s = 88172645463325252ull, acc = 0;
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        uint64_t a = bench_xs(s), m = bench_xs(s);
        acc ^= _pext_u64(a, m);
    }
    uint64_t t1 = bench_rdtsc();
    *sink ^= acc;
    return t1 - t0;
}

static uint64_t native_fma(unsigned n, uint64_t* sink) {
    double a = 1.5, b = 2.5, c = -3.5, acc = 0.0;
    uint64_t t0 = bench_rdtsc();
    for (unsigned i = 0; i < n; ++i) {
        a += 0.37; b += 0.11; c -= 0.23;
        acc += _mm_cvtsd_f64(_mm_fmadd_sd(_mm_set_sd(a), _mm_set_sd(b), _mm_set_sd(c)));
    }
    uint64_t t1 = bench_rdtsc();
    union { double d; uint64_t u; } cv; cv.d = acc;
    *sink ^= cv.u;
    return t1 - t0;
}

int main() {
    uint64_t sink = 0;
    // TSC rate estimate (about 0.2 s)
    uint64_t c0 = bench_rdtsc();
    usleep(200000);
    uint64_t c1 = bench_rdtsc();
    uint64_t tsc_mhz = (c1 - c0) * 5 / 1000000;
    std::printf("PHOENIX M3c benchmark (N=%u per test, best of 3)\n", N);
    std::printf("TSC rate approx: %llu MHz\n", (unsigned long long)tsc_mhz);
#ifdef __OPTIMIZE__
    std::printf("build: optimized\n");
#else
    std::printf("build: NOT optimized (-O0)\n");
#endif
    if (!__builtin_cpu_supports("bmi2") || !__builtin_cpu_supports("fma")) {
        std::printf("SKIP native comparison: no BMI2/FMA here\n");
        return 0;
    }
    uint64_t bi = bench_min3(bench_base_int, N, &sink);
    uint64_t bf = bench_min3(bench_base_fma, N, &sink);
    uint64_t emu_pext = bench_min3(bench_emu_pext, N, &sink);
    uint64_t emu_pdep = bench_min3(bench_emu_pdep, N, &sink);
    uint64_t emu_fma = bench_min3(bench_emu_fma_dekker, N, &sink);
    uint64_t emu_naive = bench_min3(bench_emu_fma_naive, N, &sink);
    uint64_t nat_pext = bench_min3(native_pext, N, &sink);
    uint64_t nat_fma = bench_min3(native_fma, N, &sink);

    uint64_t e1 = bench_net_x100(emu_pext, bi, N), n1 = bench_net_x100(nat_pext, bi, N);
    uint64_t e2 = bench_net_x100(emu_pdep, bi, N);
    uint64_t e3 = bench_net_x100(emu_fma, bf, N), n3 = bench_net_x100(nat_fma, bf, N);
    uint64_t e4 = bench_net_x100(emu_naive, bf, N);
    std::printf("net ticks/op (x100): emu PEXT=%llu  native PEXT=%llu  emu PDEP=%llu\n",
        (unsigned long long)e1, (unsigned long long)n1, (unsigned long long)e2);
    std::printf("net ticks/op (x100): emu FMA dekker=%llu  native FMA=%llu  naive a*b+c=%llu\n",
        (unsigned long long)e3, (unsigned long long)n3, (unsigned long long)e4);
    if (tsc_mhz) {
        std::printf("estimated ns/op: emu PEXT=%llu  emu FMA dekker=%llu (native ~1 tick, below measurement resolution)\n",
            (unsigned long long)(e1 * 10 / tsc_mhz / 1), (unsigned long long)(e3 * 10 / tsc_mhz / 1));
    }
    std::printf("sink=%llx\n", (unsigned long long)sink);
    return 0;
}
