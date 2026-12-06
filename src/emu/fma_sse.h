#pragma once
#include <cstdint>
#include <emmintrin.h>

// Float FMA (a*b+c with ONE rounding) for 4 floats at a time, using only SSE2.
// SSE2 is part of the x86-64 baseline, so this runs on the PS4 CPU (no FMA, no AVX2).
// Method: a*b is exact in double. The double sum is made "round-to-odd" using an
// exact error term, so the final double->float rounding is the same as real FMA.
// Limits: normal range only. NaN, infinity, overflow and subnormal results are not handled.
// Build with -ffp-contract=off.

// Simple version (double rounding, can be wrong in rare tie cases). Kept for comparison.
static inline __m128 emu_fmadd_ps128_simple(__m128 a, __m128 b, __m128 c) {
    __m128d alo = _mm_cvtps_pd(a), ahi = _mm_cvtps_pd(_mm_movehl_ps(a, a));
    __m128d blo = _mm_cvtps_pd(b), bhi = _mm_cvtps_pd(_mm_movehl_ps(b, b));
    __m128d clo = _mm_cvtps_pd(c), chi = _mm_cvtps_pd(_mm_movehl_ps(c, c));
    __m128d rlo = _mm_add_pd(_mm_mul_pd(alo, blo), clo);
    __m128d rhi = _mm_add_pd(_mm_mul_pd(ahi, bhi), chi);
    return _mm_movelh_ps(_mm_cvtpd_ps(rlo), _mm_cvtpd_ps(rhi));
}

// One pair of doubles: round-to-odd of (p + c), where p = a*b is exact.
static inline __m128d emu_round_to_odd_add(__m128d p, __m128d c) {
    __m128d s = _mm_add_pd(p, c);
    __m128d bb = _mm_sub_pd(s, p);
    __m128d err = _mm_add_pd(_mm_sub_pd(p, _mm_sub_pd(s, bb)), _mm_sub_pd(c, bb)); // p + c == s + err
    __m128i bits = _mm_castpd_si128(s);
    __m128i zero = _mm_setzero_si128();
    __m128i one = _mm_set_epi32(0, 1, 0, 1);
    __m128i nz = _mm_castpd_si128(_mm_cmpneq_pd(err, _mm_setzero_pd()));        // err != 0
    __m128i oddMask = _mm_sub_epi64(zero, _mm_and_si128(bits, one));              // lowest bit set
    __m128i need = _mm_andnot_si128(oddMask, nz);                                // inexact and even
    __m128i signDiff = _mm_srli_epi64(_mm_castpd_si128(_mm_xor_pd(s, err)), 63); // 1 if signs differ
    __m128i delta = _mm_sub_epi64(one, _mm_slli_epi64(signDiff, 1));             // +1 or -1
    bits = _mm_add_epi64(bits, _mm_and_si128(need, delta));
    return _mm_castsi128_pd(bits);
}

static inline __m128 emu_fmadd_ps128(__m128 a, __m128 b, __m128 c) {
    __m128d plo = _mm_mul_pd(_mm_cvtps_pd(a), _mm_cvtps_pd(b));
    __m128d phi = _mm_mul_pd(_mm_cvtps_pd(_mm_movehl_ps(a, a)), _mm_cvtps_pd(_mm_movehl_ps(b, b)));
    __m128d rlo = emu_round_to_odd_add(plo, _mm_cvtps_pd(c));
    __m128d rhi = emu_round_to_odd_add(phi, _mm_cvtps_pd(_mm_movehl_ps(c, c)));
    return _mm_movelh_ps(_mm_cvtpd_ps(rlo), _mm_cvtpd_ps(rhi));
}
