/* Pause on a minor injury (0.8.0 slice 30, issue 222; docs/research/2026-12-02-screen-extras-0.8.0.md).
 *
 * The input of the match screen 0x71a240 gets the next commentary line from 0x6b55c0 (call 0x71a4fd). For the
 * lines 0x1f56 (an injury that takes the player off) and 0x1ff5..0x1ff8 it puts the club of the line in screen
 * slot 0x15 (0x71a5e2..0x71a71a), when that club belongs to the manager of this player slot. At the next input
 * with no line on screen it pauses the match and opens the tactics (0x71a9e2), as the tactics button does. The
 * line of a minor injury is 0x1f58 (0x6d0b60). The runtime puts the club in slot 0x15 for that line too, with the
 * original's own tests, and the rest is the original's.
 *
 * A step of the match engine, a random number and an event do not change: a minor injury for which the engine posts
 * no line (0x6d0c13: one in four, when no foul caused it) does not pause. Option pause_minor_injury, off by
 * default. */
#include "win.h"
#include "options.h"

extern const uint32_t rt_site_match_line;

#define SCREENS 0xb74450u        /* the screen stack */
#define SET_SLOT 0x7ff270u       /* thiscall on SCREENS (slot, value, copy) */
#define MANAGER_SLOT 0x7fffa0u   /* thiscall on SCREENS (manager): the player slot in ax */
#define HUMAN_CLUB 0x600a50u     /* cdecl (club, 0, 1, 0, 0) */
#define CLUB_MANAGER 0x53ca90u   /* cdecl (club) */
#define PLAYER_SLOT 0xb77c7au
#define MINOR_INJURY 0x1f58
#define PAUSE_CLUB 0x15u         /* the screen slot: the club whose tactics open next */

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

/* The commentary step wrap (commentary.c), before: the human game record of the match screen's call, else 0. */
uint32_t injury_pause_before(void)
{
    return rd32(g_mem, cpu.esp) == rt_site_match_line ? rt_arg(0) : 0;
}

/* After the step, eax not 0 when it gave something: record +0x5b the shown step (+0 flags, 8 a line; +1 the event:
 * s16 id, +6 the side), +0x57 the match (+0x4792 the fixture: +0x1c, +0x20 the clubs). */
void injury_pause_after(uint32_t record)
{
    if (!record || rt_unwinding || !cpu.eax || !options_bool(OPT_PAUSE_MINOR_INJURY)) return;
    uint32_t step = rd32(g_mem, record + 0x5b), match = rd32(g_mem, record + 0x57);
    if (!step || !match || !(rd8(g_mem, step) & 8)) return;
    uint32_t event = rd32(g_mem, step + 1), fixture = rd32(g_mem, match + 0x4792);
    if (!event || !fixture || rd16(g_mem, event) != MINOR_INJURY) return;
    uint32_t side = rd8(g_mem, event + 6);
    if (side > 1) return;
    uint32_t club = rd32(g_mem, fixture + 0x1c + 4 * side);
    if (!club) return;
    uint32_t h[5] = {club, 0, 1, 0, 0};
    if (!call_cdecl(HUMAN_CLUB, 5, h)) return;
    uint32_t m[1] = {call_cdecl(CLUB_MANAGER, 1, h)};
    if ((int16_t)call_this(MANAGER_SLOT, SCREENS, 1, m) != (int16_t)rd16(g_mem, PLAYER_SLOT)) return;
    uint32_t s[3] = {PAUSE_CLUB, club, 0};
    call_this(SET_SLOT, SCREENS, 3, s);
}
