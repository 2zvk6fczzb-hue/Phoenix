#include "../analysis/elf_reader.h"

#ifndef PHOENIX_REPORT_PATH
#define PHOENIX_REPORT_PATH "phoenix_report.txt"
#endif
#ifndef PHOENIX_TARGET_PATH
#define PHOENIX_TARGET_PATH "/proc/self/exe"
#endif

int main(int argc, char** argv) {
    const char* target = (argc > 1) ? argv[1] : PHOENIX_TARGET_PATH;
    ElfInfo e = read_elf_header(target);

    FILE* out = std::fopen(PHOENIX_REPORT_PATH, "w");
    if (!out) out = stdout;

    std::fprintf(out, "PHOENIX PCE - M1 ELF header reader\n");
    std::fprintf(out, "target: %s\n", target);
    std::fprintf(out, "valid: %d\n", e.valid ? 1 : 0);
    if (e.valid) {
        std::fprintf(out, "type: %u\n", e.type);
        std::fprintf(out, "machine: 0x%x\n", e.machine);
        std::fprintf(out, "entry: 0x%llx\n", (unsigned long long)e.entry);
        std::fprintf(out, "program headers: %u\n", e.phnum);
    }
    if (out != stdout) std::fclose(out);
    return e.valid ? 0 : 1;
}
