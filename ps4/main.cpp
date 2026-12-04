#include "cpu_scan.h"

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
        std::fprintf(f, "stage 6: done\n");
        std::fclose(f);
    }
    return 0;
}
