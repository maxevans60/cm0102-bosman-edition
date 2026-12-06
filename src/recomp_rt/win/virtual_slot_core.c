/* The pure part of virtual_slot.c (fault F323). */
#include "virtual_slot.h"

#include <string.h>

static uint32_t r32(const uint8_t *m, uint32_t a) { uint32_t v; memcpy(&v, m + a, 4); return v; }
static int16_t r16(const uint8_t *m, uint32_t a) { int16_t v; memcpy(&v, m + a, 2); return v; }

uint32_t virtual_slot_at(const uint8_t *m, uint32_t vs)
{
    uint32_t mgr = r32(m, VS_MANAGERS + (uint32_t)r16(m, VS_PLAYER_SLOT) * 0x300u);
    int idx = mgr ? (int16_t)((int16_t)r32(m, VS_STAFF_COUNT) - r16(m, mgr) - 1) : 16;
    if (!vs || idx < 0 || idx >= VS_SLOT_COUNT) return 0;
    return vs + VS_SLOTS + 4u * (uint32_t)idx;
}

int virtual_slot_keep(uint32_t viewed, uint32_t freed, uint32_t own)
{
    return viewed && viewed != freed && viewed != own;
}
