#include "cpu_scan.h"
#include <sys/stat.h>

#ifdef PCE_LOCAL
static const char* kPaths[] = { "pce_report.txt" };
#else
static const char* kPaths[] = {
    "/data/phoenix/pce_report.txt",
    "/mnt/usb0/pce_report.txt",
    "/mnt/usb1/pce_report.txt",
};
#endif

int main() {
#ifndef PCE_LOCAL
    mkdir("/data/phoenix", 0777);
#endif
    CpuInfo ci = scan_cpu();
    int written = 0;
    for (unsigned i = 0; i < sizeof(kPaths) / sizeof(kPaths[0]); ++i) {
        FILE* f = std::fopen(kPaths[i], "w");
        if (!f) continue;
        write_cpu_report(f, ci);
        std::fprintf(f, "written to: %s\n", kPaths[i]);
        std::fclose(f);
        ++written;
    }
    return written > 0 ? 0 : 1;
}
