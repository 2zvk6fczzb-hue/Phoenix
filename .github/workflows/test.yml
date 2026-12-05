#include <cstdio>
#include <cstring>
#include <cmath>
#include <immintrin.h>
#include "../src/emu/selftest.h"

static const unsigned N = 100000;

int main() {
    std::printf("PHOENIX M3a emulation test (N=%u)\n", N);
    std::printf("checksum_bmi2: %016llx\n", (unsigned long long)emu_checksum_bmi2(N));
    std::printf("checksum_fma:  %016llx\n", (unsigned long long)emu_checksum_fma(N));

    if (!__builtin_cpu_supports("bmi2") || !__builtin_cpu_supports("fma")) {
        std::printf("SKIP: this machine has no BMI2/FMA hardware to compare against\n");
        return 0;
    }

    EmuRng rng(0xabcdef0123456789ull);
    unsigned pext_bad = 0, pdep_bad = 0;
    // edge cases first
    const uint64_t edges[] = { 0ull, ~0ull, 1ull, 0x8000000000000000ull, 0xaaaaaaaaaaaaaaaaull, 0x5555555555555555ull };
    for (unsigned i = 0; i < 6; ++i)
        for (unsigned j = 0; j < 6; ++j) {
            if (emu_pext64(edges[i], edges[j]) != _pext_u64(edges[i], edges[j])) ++pext_bad;
            if (emu_pdep64(edges[i], edges[j]) != _pdep_u64(edges[i], edges[j])) ++pdep_bad;
        }
    for (unsigned i = 0; i < N; ++i) {
        uint64_t src = rng.next(), mask = rng.next();
        if (emu_pext64(src, mask) != _pext_u64(src, mask)) ++pext_bad;
        if (emu_pdep64(src, mask) != _pdep_u64(src, mask)) ++pdep_bad;
        uint32_t s32 = (uint32_t)src, m32 = (uint32_t)mask;
        if (emu_pext32(s32, m32) != _pext_u32(s32, m32)) ++pext_bad;
        if (emu_pdep32(s32, m32) != _pdep_u32(s32, m32)) ++pdep_bad;
    }
    std::printf("PEXT mismatches: %u / %u\n", pext_bad, N * 2 + 36);
    std::printf("PDEP mismatches: %u / %u\n", pdep_bad, N * 2 + 36);

    unsigned naive_bad = 0, dekker_bad = 0, f_bad = 0;
    for (unsigned i = 0; i < N; ++i) {
        double a = rng.next_double(), b = rng.next_double(), c = rng.next_double();
        double hw = _mm_cvtsd_f64(_mm_fmadd_sd(_mm_set_sd(a), _mm_set_sd(b), _mm_set_sd(c)));
        double n = emu_fma_naive(a, b, c);
        double d = emu_fma_dekker(a, b, c);
        if (std::memcmp(&hw, &n, 8) != 0) ++naive_bad;
        if (std::memcmp(&hw, &d, 8) != 0) ++dekker_bad;
        float fa = (float)a, fb = (float)b, fc = (float)c;
        float fhw = _mm_cvtss_f32(_mm_fmadd_ss(_mm_set_ss(fa), _mm_set_ss(fb), _mm_set_ss(fc)));
        float fe = emu_fmaf_via_double(fa, fb, fc);
        if (std::memcmp(&fhw, &fe, 4) != 0) ++f_bad;
    }
    std::printf("FMA double, naive  (a*b+c) differs from hardware: %u / %u\n", naive_bad, N);
    std::printf("FMA double, dekker approx  differs from hardware: %u / %u\n", dekker_bad, N);
    std::printf("FMA float via double       differs from hardware: %u / %u\n", f_bad, N);

    // Harder FMA cases: c is very close to -(a*b), so the fused result depends on
    // bits that a separate multiply loses. Random data above rarely hits these.
    unsigned cn_naive = 0, cn_dekker = 0;
    const unsigned M = 100000;
    for (unsigned i = 0; i < M; ++i) {
        double a = rng.next_double(), b = rng.next_double();
        double c = -(a * b);
        uint64_t bits;
        std::memcpy(&bits, &c, 8);
        bits += (rng.next() & 0xff); // perturb the low mantissa bits
        std::memcpy(&c, &bits, 8);
        double hw = _mm_cvtsd_f64(_mm_fmadd_sd(_mm_set_sd(a), _mm_set_sd(b), _mm_set_sd(c)));
        double n = emu_fma_naive(a, b, c);
        double d = emu_fma_dekker(a, b, c);
        if (std::memcmp(&hw, &n, 8) != 0) ++cn_naive;
        if (std::memcmp(&hw, &d, 8) != 0) ++cn_dekker;
    }
    std::printf("FMA cancellation cases, naive  differs: %u / %u\n", cn_naive, M);
    std::printf("FMA cancellation cases, dekker differs: %u / %u\n", cn_dekker, M);

    // BMI2 emulation must be exact. FMA numbers are informational research data.
    if (pext_bad || pdep_bad) {
        std::printf("RESULT: FAIL (BMI2 emulation is not exact)\n");
        return 1;
    }
    std::printf("RESULT: PASS (BMI2 exact; FMA figures above are research data)\n");
    return 0;
}
