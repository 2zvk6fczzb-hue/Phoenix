#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

struct ElfInfo {
    bool valid;
    bool is64;
    bool littleEndian;
    uint16_t type;
    uint16_t machine;
    uint64_t entry;
    uint16_t phnum;
};

inline ElfInfo read_elf_header(const char* path) {
    ElfInfo info;
    std::memset(&info, 0, sizeof(info));
    FILE* f = std::fopen(path, "rb");
    if (!f) return info;
    unsigned char h[64];
    size_t n = std::fread(h, 1, sizeof(h), f);
    std::fclose(f);
    if (n < 64) return info;
    if (h[0] != 0x7f || h[1] != 'E' || h[2] != 'L' || h[3] != 'F') return info;
    info.is64 = (h[4] == 2);
    info.littleEndian = (h[5] == 1);
    if (!info.is64 || !info.littleEndian) return info;
    info.type = (uint16_t)(h[16] | (h[17] << 8));
    info.machine = (uint16_t)(h[18] | (h[19] << 8));
    uint64_t e = 0;
    for (int i = 7; i >= 0; --i) e = (e << 8) | h[24 + i];
    info.entry = e;
    info.phnum = (uint16_t)(h[56] | (h[57] << 8));
    info.valid = true;
    return info;
}
