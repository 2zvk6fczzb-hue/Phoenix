#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

struct CpuInfo {
    char vendor[13];
    char brand[49];
    uint32_t maxLeaf;
    uint32_t family;
    uint32_t model;
    uint32_t stepping;
    bool sse42, avx, fma, avx2, bmi1, bmi2, osxsave, osAvx;
};

static inline void pce_cpuid(uint32_t leaf, uint32_t sub, uint32_t* a, uint32_t* b, uint32_t* c, uint32_t* d) {
    __asm__ volatile("cpuid"
                     : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d)
                     : "a"(leaf), "c"(sub));
}

static inline uint64_t pce_xgetbv0() {
    uint32_t lo, hi;
    __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
    return ((uint64_t)hi << 32) | lo;
}

inline CpuInfo scan_cpu() {
    CpuInfo ci;
    std::memset(&ci, 0, sizeof(ci));
    uint32_t a, b, c, d;

    pce_cpuid(0, 0, &a, &b, &c, &d);
    ci.maxLeaf = a;
    std::memcpy(ci.vendor + 0, &b, 4);
    std::memcpy(ci.vendor + 4, &d, 4);
    std::memcpy(ci.vendor + 8, &c, 4);
    ci.vendor[12] = 0;

    if (ci.maxLeaf >= 1) {
        pce_cpuid(1, 0, &a, &b, &c, &d);
        uint32_t baseFam = (a >> 8) & 0xf;
        uint32_t baseModel = (a >> 4) & 0xf;
        ci.stepping = a & 0xf;
        ci.family = baseFam;
        ci.model = baseModel;
        if (baseFam == 0xf) ci.family += (a >> 20) & 0xff;
        if (baseFam == 0xf || baseFam == 0x6) ci.model += ((a >> 16) & 0xf) << 4;
        ci.sse42 = (c >> 20) & 1;
        ci.fma = (c >> 12) & 1;
        ci.osxsave = (c >> 27) & 1;
        ci.avx = (c >> 28) & 1;
        if (ci.osxsave) {
            uint64_t xcr0 = pce_xgetbv0();
            ci.osAvx = ((xcr0 & 0x6) == 0x6);
        }
    }
    if (ci.maxLeaf >= 7) {
        pce_cpuid(7, 0, &a, &b, &c, &d);
        ci.bmi1 = (b >> 3) & 1;
        ci.avx2 = (b >> 5) & 1;
        ci.bmi2 = (b >> 8) & 1;
    }
    pce_cpuid(0x80000000u, 0, &a, &b, &c, &d);
    if (a >= 0x80000004u) {
        for (uint32_t i = 0; i < 3; ++i) {
            pce_cpuid(0x80000002u + i, 0, &a, &b, &c, &d);
            std::memcpy(ci.brand + 16 * i + 0, &a, 4);
            std::memcpy(ci.brand + 16 * i + 4, &b, 4);
            std::memcpy(ci.brand + 16 * i + 8, &c, 4);
            std::memcpy(ci.brand + 16 * i + 12, &d, 4);
        }
        ci.brand[48] = 0;
    }
    return ci;
}

inline void write_cpu_report(FILE* out, const CpuInfo& ci) {
    std::fprintf(out, "PHOENIX PCE v0.1 - CPU report\n");
    std::fprintf(out, "vendor: %s\n", ci.vendor);
    std::fprintf(out, "brand: %s\n", ci.brand);
    std::fprintf(out, "family: 0x%x model: 0x%x stepping: %u\n", ci.family, ci.model, ci.stepping);
    std::fprintf(out, "max cpuid leaf: %u\n", ci.maxLeaf);
    std::fprintf(out, "SSE4.2: %d\n", ci.sse42 ? 1 : 0);
    std::fprintf(out, "AVX (cpu bit): %d\n", ci.avx ? 1 : 0);
    std::fprintf(out, "OSXSAVE: %d\n", ci.osxsave ? 1 : 0);
    std::fprintf(out, "AVX enabled by OS: %d\n", ci.osAvx ? 1 : 0);
    std::fprintf(out, "FMA: %d\n", ci.fma ? 1 : 0);
    std::fprintf(out, "AVX2: %d\n", ci.avx2 ? 1 : 0);
    std::fprintf(out, "BMI1: %d\n", ci.bmi1 ? 1 : 0);
    std::fprintf(out, "BMI2: %d\n", ci.bmi2 ? 1 : 0);
}
