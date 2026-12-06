#include "cpu_scan.h"
#include "../src/emu/selftest.h"
#include "../src/emu/bench.h"
#include "../src/emu/m4.h"
#include <unistd.h>

#ifdef PCE_LOCAL
static const char* kPaths[] = { "pce_stage.txt" };
#else
static const char* kPaths[] = { "/data/pce_stage.txt", "/mnt/usb0/pce_stage.txt" };
#endif
static const unsigned kNumPaths = sizeof(kPaths) / sizeof(kPaths[0]);

static void logline(const char* mode, const char* fmt, uint32_t x = 0, uint32_t y = 0) {
    for (unsigned i = 0; i < kNumPaths; ++i) {
        FILE* f = std::fopen(kPaths[i], mode);
        if (!f) continue;
        std::fprintf(f, fmt, x, y);
        std::fprintf(f, "\n");
        std::fclose(f);
    }
}

int main() {
    uint32_t a = 0, b = 0, c = 0, d = 0;
    logline("w", "stage 0: app started");

    pce_cpuid(0, 0, &a, &b, &c, &d);
    logline("a", "stage 1: cpuid leaf0 ok, max leaf=%u", a);

    pce_cpuid(1, 0, &a, &b, &c, &d);
    logline("a", "stage 2: cpuid leaf1 ecx=0x%x edx=0x%x", c, d);
    bool osxsave = (c >> 27) & 1;
    logline("a", "  AVX bit=%u FMA bit=%u", (c >> 28) & 1, (c >> 12) & 1);

    if (osxsave) {
        uint64_t x = pce_xgetbv0();
        logline("a", "stage 3: xgetbv ok, xcr0 low=0x%x", (uint32_t)x);
    } else {
        logline("a", "stage 3: xgetbv skipped (OSXSAVE=0)");
    }

    pce_cpuid(7, 0, &a, &b, &c, &d);
    logline("a", "stage 4: cpuid leaf7 ebx=0x%x", b);
    logline("a", "  BMI1=%u AVX2=%u", (b >> 3) & 1, (b >> 5) & 1);
    logline("a", "  BMI2=%u", (b >> 8) & 1);

    CpuInfo ci = scan_cpu();
    for (unsigned i = 0; i < kNumPaths; ++i) {
        FILE* f = std::fopen(kPaths[i], "a");
        if (!f) continue;
        std::fprintf(f, "stage 5: full scan ok\n");
        write_cpu_report(f, ci);
        std::fprintf(f, "stage 6: cpu report done\n");
        std::fclose(f);
    }

    // M3b: software emulation checksums (compare with the GitHub CI values)
    logline("a", "stage 7: computing emulation checksums (N=100000)");
    unsigned long long hb = (unsigned long long)emu_checksum_bmi2(100000);
    unsigned long long hf = (unsigned long long)emu_checksum_fma(100000);
    for (unsigned i = 0; i < kNumPaths; ++i) {
        FILE* f = std::fopen(kPaths[i], "a");
        if (!f) continue;
        std::fprintf(f, "checksum_bmi2: %016llx\n", hb);
        std::fprintf(f, "checksum_fma:  %016llx\n", hf);
        std::fprintf(f, "expected bmi2: a19f0fe836fc83fe\n");
        std::fprintf(f, "expected fma:  7de16c345ebb0d65\n");
        std::fprintf(f, "stage 8: done\n");
        std::fclose(f);
    }
    // M3c: speed of the software emulation (TSC ticks, best of 3)
    logline("a", "stage 9: benchmark start");
    const unsigned BN = 300000;
    uint64_t sink = 0;
    uint64_t c0 = bench_rdtsc();
    usleep(200000);
    uint64_t c1 = bench_rdtsc();
    uint64_t tsc_mhz = (c1 - c0) * 5 / 1000000;
    uint64_t bi = bench_min3(bench_base_int, BN, &sink);
    uint64_t bf = bench_min3(bench_base_fma, BN, &sink);
    uint64_t t_pext = bench_min3(bench_emu_pext, BN, &sink);
    uint64_t t_pdep = bench_min3(bench_emu_pdep, BN, &sink);
    uint64_t t_fma = bench_min3(bench_emu_fma_dekker, BN, &sink);
    uint64_t t_naive = bench_min3(bench_emu_fma_naive, BN, &sink);
    uint64_t e1 = bench_net_x100(t_pext, bi, BN);
    uint64_t e2 = bench_net_x100(t_pdep, bi, BN);
    uint64_t e3 = bench_net_x100(t_fma, bf, BN);
    uint64_t e4 = bench_net_x100(t_naive, bf, BN);
    for (unsigned i = 0; i < kNumPaths; ++i) {
        FILE* f = std::fopen(kPaths[i], "a");
        if (!f) continue;
#ifdef __OPTIMIZE__
        std::fprintf(f, "build: optimized\n");
#else
        std::fprintf(f, "build: NOT optimized (-O0)\n");
#endif
        std::fprintf(f, "TSC rate approx: %llu MHz\n", (unsigned long long)tsc_mhz);
        std::fprintf(f, "net ticks/op x100: emu PEXT=%llu emu PDEP=%llu\n", (unsigned long long)e1, (unsigned long long)e2);
        std::fprintf(f, "net ticks/op x100: emu FMA dekker=%llu naive=%llu\n", (unsigned long long)e3, (unsigned long long)e4);
        if (tsc_mhz) {
            std::fprintf(f, "est ns/op: PEXT=%llu FMA dekker=%llu\n",
                (unsigned long long)(e1 * 10 / tsc_mhz), (unsigned long long)(e3 * 10 / tsc_mhz));
        }
        std::fprintf(f, "sink=%llx\n", (unsigned long long)sink);
        std::fprintf(f, "stage 10: benchmark done\n");
        std::fclose(f);
    }
    // M4: 4-lane float FMA emulation (SSE2, round-to-odd)
    logline("a", "stage 11: M4 float FMA emulation start");
    unsigned long long hps = (unsigned long long)emu_checksum_fma_ps(100000);
    uint64_t base4 = bench_min3(bench_base_fma_ps, BN, &sink);
    uint64_t emu4 = bench_min3(bench_emu_fma_ps, BN, &sink);
    uint64_t e5 = bench_net_x100(emu4, base4, BN);
    for (unsigned i = 0; i < kNumPaths; ++i) {
        FILE* f = std::fopen(kPaths[i], "a");
        if (!f) continue;
        std::fprintf(f, "checksum_fma_ps: %016llx\n", hps);
        std::fprintf(f, "expected fma_ps: 03e48e03ce97c88f\n");
        std::fprintf(f, "net ticks per 4-float op x100: emu=%llu\n", (unsigned long long)e5);
        if (tsc_mhz) {
            std::fprintf(f, "est ns per 4-float op: %llu\n", (unsigned long long)(e5 * 10 / tsc_mhz));
        }
        std::fprintf(f, "stage 12: M4 done\n");
        std::fclose(f);
    }
#ifndef PCE_LOCAL
    // Experiment: stay alive instead of returning from main, to test whether
    // returning is what triggers the CE-34878-0 crash message. Exit with the PS button.
    for (;;) usleep(1000000);
#endif
    return 0;
}
