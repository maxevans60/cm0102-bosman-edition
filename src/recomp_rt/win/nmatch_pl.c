/* Native match_pl.cpp, N2 slice A1 (the framework of native.h). */
#include "native.h"

NATIVE_IMPL(00717410);

uint32_t n_00717410(uint32_t sp, uint32_t ra, uint32_t ecx)
{
    (void)ra;
    uint32_t pl = ecx, eng = NR32(pl + 0x19eu);
    if (!eng) {                                         /* 0x71741a */
        cpu.ecx = 0;
        return 0;
    }
    NW32(sp - 4u, pl);                                /* 0x71741c push eax */
    NW32(sp - 8u, 0x717422u);                         /* 0x71741d call 0x6c38c0 */
    uint32_t slot = NR8(pl + 0x19u);
    if ((int8_t)slot < 0 || (int8_t)slot > 10) {        /* 0x6c38c9, 0x6c38cd */
        cpu.ecx = eng;
        cpu.edx = pl;
        return pl & 0xffff0000u;                        /* 0x6c38e4 xor ax, ax */
    }
    int32_t side = (int32_t)(int8_t)NR8(pl + 0x27u);                   /* 0x6c38cf */
    uint32_t row = NR32(eng + (uint32_t)side * 4u + 0x8ebcu);   /* 0x6c38d6 */
    cpu.ecx = row;
    cpu.edx = (uint32_t)side;
    return NR16(row + slot * 2u);                     /* 0x6c38dd */
}
