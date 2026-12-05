#pragma once
#include <cstdint>

// Software emulation of the BMI2 instructions PEXT and PDEP.
// Pure integer code: runs on CPUs without BMI2 (such as the PS4 Jaguar CPU).

inline uint64_t emu_pext64(uint64_t src, uint64_t mask) {
    uint64_t result = 0;
    unsigned k = 0;
    for (unsigned i = 0; i < 64; ++i) {
        if ((mask >> i) & 1u) {
            result |= ((src >> i) & 1u) << k;
            ++k;
        }
    }
    return result;
}

inline uint64_t emu_pdep64(uint64_t src, uint64_t mask) {
    uint64_t result = 0;
    unsigned k = 0;
    for (unsigned i = 0; i < 64; ++i) {
        if ((mask >> i) & 1u) {
            result |= ((src >> k) & 1u) << i;
            ++k;
        }
    }
    return result;
}

inline uint32_t emu_pext32(uint32_t src, uint32_t mask) {
    return (uint32_t)emu_pext64(src, mask);
}

inline uint32_t emu_pdep32(uint32_t src, uint32_t mask) {
    return (uint32_t)emu_pdep64(src, mask);
}
