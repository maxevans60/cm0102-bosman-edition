/* Native match_pl.cpp, N2 slice A1 (the framework of native.h): MATCH_PLAYER::get_position 0x717410.
 *
 * 0x717410 (thiscall, the player in ecx, no arguments): eax = this (0x717410); ecx = the engine at [this + 0x19e]
 * (0x717412). No engine: eax = 0, ret (0x717423). Else push eax and call 0x6c38c0 (0x71741c, 0x71741d), whose
 * result it gives (0x717422 ret).
 * 0x6c38c0 (CM3_MATCH_ENGINE, thiscall, ecx the engine, one argument: the player, ret 4): edx = the player
 * (0x6c38c0); al = the byte at +0x19 (0x6c38c4), the player's slot. Below 0 or above 10 (signed, 0x6c38c9,
 * 0x6c38cd): xor ax, ax (0x6c38e4), so eax keeps the high half of the player's address. Else edx = the signed byte
 * at +0x27 (the side, 0x6c38cf), ecx = [engine + side * 4 + 0x8ebc] (0x6c38d6) and eax = the word at
 * [ecx + slot * 2] (0x6c38dd, the high half 0 from the movsx at 0x6c38d3).
 * Stack: [sp - 4] the player (push eax), [sp - 8] 0x717422 (the call). cpu.ecx and cpu.edx as the original leaves
 * them. */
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
