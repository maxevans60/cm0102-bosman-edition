/* Full play test runs (speed track H2, issue 76). Test only, never a game option. Read once, off by default.
 *
 * RECOMP_FULL_PLAY=1: the season jump (RECOMP_SEASON_JUMP, season_report.c) keeps the match engine. Without it
 * the jump writes 0 to the byte 0xa5a390, and every match is played by quick_simulate_match 0x6beeb0. With it the
 * byte stays 1, so match_day_can_quick_simulate 0x6b66a0 decides as in normal play which match the full engine
 * plays. Off, the jump is as before.
 *
 * RECOMP_FULL_PLAY=2 (a turbo step: not the same game): the full engine plays only the matches that count, and the
 * quick engine the rest. A match that 0x6b66a0 sends to the full engine keeps it when a side is a human's club
 * (human_manager_is_human_club 0x600a50 with (club, 1, 1, 0, 0), as 0x6b66a0 asks at 0x6b66fc), or its competition
 * is not a club league (a cup, a continental or a national team competition), or the league is a top division
 * (object +0x1c, the id of the division above, is -1: EngPrm stores -1 at 0x574bd0). A lower division of a nation
 * goes to the quick engine. The object of a club competition is g_comp_object_table [0xadadfc] at its record id
 * (fixture +0; [0xadadf8] slots), the record table [0xae23d0] with records of 0x6b bytes and [0xae2378] of them.
 *
 * RECOMP_FULL_PLAY=3 (a turbo step: not the same game): every competition keeps the full engine, but for one match in
 * SAMPLE_EVERY of those that 0x6b66a0 sends to it, counted per competition record; the others get the quick engine.
 * A match of a human's club always keeps it. So each competition's rules (extra time, penalties, substitutes) still
 * meet the engine every match day or so, at a quarter of the cost. The counts live in this program only: a load
 * starts them again.
 *
 * At the end the program writes, for each competition record (fixture +0x14: 0x48dd70 reads its id +0 at 0x48ddb6
 * and compares fixture +0 with the same key ids at 0x6b679f; the long name at record +4), how many of its matches
 * the full engine and the quick engine played: lines "recomp: full play: <full> <quick> <name>", and a total line.
 * Research: docs/research/2026-12-05-full-play.md. */
#include "win.h"
#include "fullplay.h"
#include "season_rules.h"
#include "season_comps.h"

#include <stdio.h>
#include <stdlib.h>

#define MAX_RECORDS 2048

static struct { uint32_t record, full, quick, seen; } counts[MAX_RECORDS];
static int ncounts;
static uint32_t total_full, total_quick;

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static void write_counts(void)
{
    for (int i = 0; i < ncounts; i++) {
        uint32_t r = counts[i].record;
        fprintf(stderr, "recomp: full play: %u %u %.51s\n", counts[i].full, counts[i].quick,
                readable(r) ? win_str(r + 4) : "?");
    }
    fprintf(stderr, "recomp: full play total: full engine %u, quick %u\n", total_full, total_quick);
}

#define COMP_TABLE 0xadadfcu
#define COMP_SLOTS 0xadadf8u
#define COMP_RECORDS 0xae23d0u
#define COMP_COUNT 0xae2378u
#define COMP_SIZE 0x6bu
#define HUMAN_CLUB 0x600a50u
#define SAMPLE_EVERY 4

static int level = -1;

int fullplay_on(void)
{
    if (level < 0) {
        const char *v = getenv("RECOMP_FULL_PLAY");
        level = v && *v >= '0' && *v <= '9' ? atoi(v) : 0;
        if (level) atexit(write_counts);
    }
    return level;
}

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static int human_side(uint32_t club)
{
    uint32_t a[5] = {club, 1, 1, 0, 0};
    return readable(club) && call_cdecl(HUMAN_CLUB, 5, a) != 0;
}

/* The class kind of an object by its vtable, as class_of in season_report.c. */
static SeasonCompKind kind_of(uint32_t vtable)
{
    int lo = 0, hi = season_comp_class_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (season_comp_classes[mid].vtable == vtable) return season_comp_classes[mid].kind;
        if (season_comp_classes[mid].vtable < vtable) lo = mid + 1;
        else hi = mid - 1;
    }
    const SeasonCompClass *c = season_comps_class(vtable);
    return c ? c->kind : SEASON_KIND_COMP;
}

/* 1 for a league of a club competition record below the top division. */
static int lower_league(uint32_t record)
{
    uint32_t base = rd32(g_mem, COMP_RECORDS), n = rd32(g_mem, COMP_COUNT);
    if (!readable(base) || record < base || record >= base + n * COMP_SIZE || (record - base) % COMP_SIZE) return 0;
    int32_t id = (int32_t)rd32(g_mem, record);
    uint32_t table = rd32(g_mem, COMP_TABLE);
    if (id < 0 || id >= (int32_t)rd32(g_mem, COMP_SLOTS) || !readable(table)) return 0;
    uint32_t obj = rd32(g_mem, table + 4u * (uint32_t)id);
    if (!readable(obj) || kind_of(rd32(g_mem, obj)) != SEASON_KIND_LEAGUE) return 0;
    return (int32_t)rd32(g_mem, obj + 0x1c) != -1;
}

uint32_t fullplay_quick(uint32_t fixture, uint32_t quick)
{
    if (!fullplay_on() || !readable(fixture)) return quick;
    uint32_t record = rd32(g_mem, fixture + 0x14);
    int i = 0;
    while (i < ncounts && counts[i].record != record) i++;
    if (i == ncounts && ncounts < MAX_RECORDS) counts[ncounts++].record = record;
    if (!quick && level >= 2) {
        int human = human_side(rd32(g_mem, fixture + 0x1c)) || human_side(rd32(g_mem, fixture + 0x20));
        if (level == 2 && !human && lower_league(record)) quick = 1;
        if (level == 3 && !human && i < ncounts && counts[i].seen++ % SAMPLE_EVERY) quick = 1;
    }
    if (i < ncounts) {
        if (quick) counts[i].quick++;
        else counts[i].full++;
    }
    if (quick) total_quick++;
    else total_full++;
    return quick;
}
