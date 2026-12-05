#pragma once
#include <cstdint>

// Software approximations of the FMA3 instruction (fused multiply-add),
// which the PS4 CPU does not have.
// IMPORTANT: build with -ffp-contract=off so the compiler does not fuse these.
// These are research approximations. Results may differ from real FMA hardware
// in rare cases. Limits: values must not overflow or underflow in the product.

// Naive: separate multiply and add (two roundings). Expected to differ often.
inline double emu_fma_naive(double a, double b, double c) {
    double p = a * b;
    return p + c;
}

// Dekker-style: exact product as p+e, then compensated sum.
inline double emu_fma_dekker(double a, double b, double c) {
    const double split = 134217729.0; // 2^27 + 1
    double p = a * b;
    double t = split * a;
    double ah = t - (t - a);
    double al = a - ah;
    t = split * b;
    double bh = t - (t - b);
    double bl = b - bh;
    double e = ((ah * bh - p) + ah * bl + al * bh) + al * bl; // a*b == p + e

    double s = p + c;
    double bb = s - p;
    double err = (p - (s - bb)) + (c - bb); // p + c == s + err
    return s + (err + e);
}

// Float FMA through double: a*b is exact in double (24+24 bits fit in 53).
inline float emu_fmaf_via_double(float a, float b, float c) {
    double r = (double)a * (double)b + (double)c;
    return (float)r;
}
