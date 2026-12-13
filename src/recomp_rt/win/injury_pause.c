/* Pause on a minor injury (0.8.0 slice 30, issue 222; docs/research/2026-12-02-screen-extras-0.8.0.md).
 *
 * The input of the match screen 0x71a240 gets the next commentary line from 0x6b55c0 (call 0x71a4fd). For the
 * lines 0x1f56 (an injury that takes the player off) and 0x1ff5..0x1ff8 it puts the club of the line in screen
 * slot 0x15 (0x71a5e2..0x71a71a), when that club belongs to the manager of this player slot. At an input with no
 * line on screen (slot 7 is 0) and the match +0x8eb2 not 0 (0x71a9fa, a stop in play) it pauses the match and opens the
 * tactics (0x71a9e2), as the tactics button does. The runtime puts the club in slot 0x15 for a minor injury too,
 * with the original's own tests, and the rest is the original's.
 *
 * A minor injury: the engine's 0x6d0b60 finds a player of the 20 of a side with +0x1d set (injured), +0x1c 0 (he can
 * go on) and +0x19 at 0 or more (on the pitch), and clears +0x1d. It posts the line 0x1f58 for him, or no line, in three
 * of four cases when no foul caused it. The wrap reads the flags before the original clears them and draws
 * nothing. The club goes in slot 0x15 when the line 0x1f58 shows. Without a line, it goes there when the lines of that
 * step are done: no line in the step, or the next call of the engine (0x6b98c0), which runs only when no line waits.
 *
 * A step of the match engine, a random number and an event do not change. Option pause_minor_injury, off by
 * default. */
#include "win.h"
#include "options.h"

#include <string.h>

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

#define FIXTURE 0x4792u          /* match: the fixture */
#define CLOCK 0x8ed0u            /* match: s16, rises through the match */
#define WATCHED 16

/* The matches that a match screen shows: the injuries that wait for a pause, per side; due: their lines are done. */
static struct { uint32_t match, fixture; int clock, wait[2], due[2]; } watched[WATCHED];
static int newest;

void o_006d0b60(void);
void o_006b98c0(void);

static int watched_at(uint32_t match)
{
    for (int i = 0; i < WATCHED; i++)
        if (match && watched[i].match == match) return i;
    return -1;
}

/* The entry of a match, a new one when the match, its fixture or its clock is of another match. */
static int watch(uint32_t match)
{
    uint32_t fixture = rd32(g_mem, match + FIXTURE);
    int clock = (int16_t)rd16(g_mem, match + CLOCK), i = watched_at(match);
    if (i < 0) i = newest = (newest + 1) % WATCHED;
    if (watched[i].match != match || watched[i].fixture != fixture || clock < watched[i].clock) {
        memset(&watched[i], 0, sizeof watched[i]);
        watched[i].match = match, watched[i].fixture = fixture;
    }
    watched[i].clock = clock;
    return i;
}

/* The injured players of a step of the engine, thiscall (match). */
RT_WRAP(006d0b60, engine_injured)
{
    uint32_t match = cpu.ecx;
    int i = options_bool(OPT_PAUSE_MINOR_INJURY) ? watched_at(match) : -1;
    for (uint32_t side = 0; i >= 0 && side < 2; side++)
        for (uint32_t k = 0; k < rt_bench_engine_rows(); k++) {
            /* The bank moves to the end of an expanded engine, 28 rows a side (bench of 15, bench_layout.h). */
            uint32_t p = match + rt_bench_engine_bank() + side * rt_bench_side_stride() + k * BENCH_PLAYER_BYTES;
            if ((int8_t)rd8(g_mem, p + 0x19) < 0 || !rd8(g_mem, p + 0x1d) || rd8(g_mem, p + 0x1c)) continue;
            watched[i].wait[side] = 1;
            watched[i].due[side] = 0;
        }
    o_006d0b60();
}

/* The steps of the engine, thiscall (match, count): for a watched match, no line waits. bench_engine.c's wrap of
 * 0x6b98c0 calls this before the steps. */
void injury_pause_steps(uint32_t match)
{
    int i = watched_at(match);
    if (i >= 0)
        for (int side = 0; side < 2; side++) watched[i].due[side] = watched[i].wait[side];
}

/* The commentary step wrap (commentary.c), before: the human game record of the match screen's call, else 0. */
uint32_t injury_pause_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_match_line || !options_bool(OPT_PAUSE_MINOR_INJURY)) return 0;
    uint32_t record = rt_arg(0), match = record ? rd32(g_mem, record + 0x57) : 0;
    if (!match) return 0;
    watch(match);
    return record;
}

/* 1 when the club belongs to the manager of this player slot (0x71a622..0x71a655). */
static int own(uint32_t club)
{
    if (!club) return 0;
    uint32_t h[5] = {club, 0, 1, 0, 0};
    if (!call_cdecl(HUMAN_CLUB, 5, h)) return 0;
    uint32_t m[1] = {call_cdecl(CLUB_MANAGER, 1, h)};
    return (int16_t)call_this(MANAGER_SLOT, SCREENS, 1, m) == (int16_t)rd16(g_mem, PLAYER_SLOT);
}

/* After the step, eax not 0 when it gave something: record +0x5b the shown step (+0 flags: 8 a line, 0x40 the end;
 * +1 the event: s16 id, +6 the side), +0x57 the match (+0x4792 the fixture: +0x1c, +0x20 the clubs). */
void injury_pause_after(uint32_t record)
{
    if (!record || rt_unwinding) return;
    uint32_t step = rd32(g_mem, record + 0x5b), match = rd32(g_mem, record + 0x57);
    if (!step || !match) return;
    int i = watched_at(match);
    uint32_t fixture = rd32(g_mem, match + FIXTURE), flags = rd8(g_mem, step);
    if (i < 0 || !fixture || (flags & 0x40)) return;
    uint32_t event = (flags & 8) ? rd32(g_mem, step + 1) : 0;
    for (uint32_t side = 0; side < 2; side++) {
        int line = cpu.eax && event && rd16(g_mem, event) == MINOR_INJURY && rd8(g_mem, event + 6) == side;
        int silent = watched[i].wait[side] && (watched[i].due[side] || !event);
        if (!line && !silent) continue;
        uint32_t club = rd32(g_mem, fixture + 0x1c + 4 * side);
        if (!own(club)) continue;
        watched[i].wait[side] = watched[i].due[side] = 0;
        uint32_t s[3] = {PAUSE_CLUB, club, 0};
        call_this(SET_SLOT, SCREENS, 3, s);
        return;
    }
}
