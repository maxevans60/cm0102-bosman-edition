/* The Tactics selection store of a loaded game with the selection layout on (bench of 15,
 * src/recomp_rt/win/bench_selection.c). Driven by tests/smoke/bench_selection_play_run.py with
 * RECOMP_TEST_BENCH_LAYOUT=selection; at the first human turn of the loaded save:
 *
 * RECOMP_BENCH_SELECTION_PLAY=save: the store is expanded and holds the records of tactics.dat with IDs
 *   20..25 = -1 (the test save has no bench part); MATCH_MAN's copy and write-back (0x6dbaf0..0x6dbafc and
 *   0x6dbb10) keep slot 25 and leave MATCH_MAN at 0xd0 bytes; then a save without extra substitutes
 *   (bench-plain.sav), a player in slot 25 through the original setter 0x896a90 and getter 0x8968f0, and
 *   a save with him (bench-extra.sav). The runner reads both saves.
 * RECOMP_BENCH_SELECTION_PLAY=load:<club row>:<staff id>: the reloaded save gives him back in slot 25.
 * RECOMP_BENCH_SELECTION_PLAY=old: a save without the bench part loads with IDs 20..25 = -1. */
#include "win.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUBS 0x00ae23b4u          /* the club table, 0x245 bytes a club; [0xae235c] clubs */
#define CLUB_COUNT 0x00ae235cu
#define STAFF_COUNT 0x00ae2364u
#define GAME_OPTIONS 0x00ae3138u   /* +0xf: the save folder (testrun.c) */
#define SAVE_GAME 0x0082e430u      /* cdecl (path, flags), as the Auto Save 0x7617d8 */
#define GET_PLAYER 0x008968f0u     /* thiscall (club, slot, team): Staff* or 0 */
#define SET_PLAYER 0x00896a90u     /* thiscall (club, slot, Staff*, team): 1 when stored */
#define FIND_PLAYER 0x008972c0u    /* thiscall (club, Staff*, team): slot or 255 */
#define RECORD_INDEX 0x008982b0u   /* thiscall (club, team): record index or -1 */
#define COPY_RECORD 0x008983f0u    /* thiscall (club, dest, team) */
#define SAVE_TEAM_SELECTION 0x006dbb10u   /* MATCH_MAN, thiscall (): writes +0x3f back (0x6dbb6c) */
#define IS_HUMAN 0x00600a50u       /* cdecl (club, 0, 1, 0, 0), as test_bench_capacity.c */

enum { WIDE = 0xa9, EXTRA = 6, LAST = BENCH_EXPANDED_PLAYERS - 1 };

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t result = rt_callback(fn, n, args);
    cpu = saved;
    return result;
}

static int fail(const char *text)
{
    fprintf(stderr, "FAIL: bench selection play: %s\n", text);
    return 2;
}

/* The store at [0xde1d08] is expanded; *table, *count of it. With original, every record must be the record
 * that the original loaded (the original table the runtime keeps) with IDs 20..25 = -1. */
static int expanded_store(uint32_t *store, uint32_t *table, uint32_t *count, int original_same)
{
    *store = rd32(g_mem, BENCH_SELECTION_GLOBAL);
    if (!rt_bench_selection_on || !*store) return fail("the selection layout is off or there is no store");
    uint32_t original = rt_bench_selection_original_table(*store);
    *table = rd32(g_mem, *store + BENCH_SELECTION_TABLE);
    *count = rd32(g_mem, *store + BENCH_SELECTION_COUNT);
    if (!original || !*table || *table == original || !*count || *count > 1000000)
        return fail("the loaded store was not expanded");
    if (rt_bench_selection_bytes() != WIDE || rt_bench_selection_state_bytes() != 0xd49u)
        return fail("expanded sizes");
    uint32_t differ = 0, players = 0;
    for (uint32_t r = 0; r < *count; r++) {
        uint32_t w = *table + r * WIDE, l = original + r * BENCH_SELECTION_BYTES;
        for (uint32_t s = BENCH_ORIGINAL_PLAYERS; s < BENCH_EXPANDED_PLAYERS; s++)
            players += rd32(g_mem, w + 2 + s * 4) != UINT32_MAX;
        if (original_same && (memcmp(g_mem + w, g_mem + l, BENCH_SELECTION_METADATA) ||
                            memcmp(g_mem + w + BENCH_SELECTION_METADATA + 4 * EXTRA,
                                   g_mem + l + BENCH_SELECTION_METADATA, BENCH_SELECTION_TAIL_BYTES)))
            differ++;
    }
    if (players) {
        fprintf(stderr, "FAIL: bench selection play: %u extra slots hold an ID after the load of a save "
                "without the bench part\n", players);
        return 2;
    }
    if (differ) {
        fprintf(stderr, "FAIL: bench selection play: %u of %u expanded records differ from the loaded records\n",
                differ, *count);
        return 2;
    }
    fprintf(stderr, "ok: the loaded store is expanded: %u records of 0x%x bytes, IDs 20..25 empty%s\n", *count,
            WIDE, original_same ? ", the rest as loaded" : "");
    return 0;
}

static int save_as(const char *name)
{
    char path[512];
    uint32_t options = rd32(g_mem, GAME_OPTIONS);
    snprintf(path, sizeof path, "%s%s", (const char *)(g_mem + options + 0xf), name);
    uint32_t args[2] = {rt_alloc_str(path), 0x16};
    uint32_t r = rt_callback(SAVE_GAME, 2, args);
    fprintf(stderr, "recomp: bench selection play: saved %s (result %u)\n", path, r);
    return r == 1 ? 0 : fail("the save failed");
}

/* A human club with a record for its first team and a player of its squad who is not selected. */
static uint32_t human_club(uint32_t store, uint32_t *row_out, uint32_t *player_out)
{
    uint32_t clubs = rd32(g_mem, CLUBS), n = rd32(g_mem, CLUB_COUNT);
    for (uint32_t row = 0; row < n; row++) {
        uint32_t club = clubs + row * 0x245;
        uint32_t human[5] = {club, 0, 1, 0, 0}, key[2] = {club, 0};
        if (!call_this(IS_HUMAN, 0, 5, human) || (int32_t)call_this(RECORD_INDEX, store, 2, key) < 0) continue;
        for (uint32_t slot = 0; slot < 50; slot++) {
            uint32_t player = rd32(g_mem, club + 0xd7 + slot * 4);
            if (!player || rd32(g_mem, player) >= rd32(g_mem, STAFF_COUNT) || rd32(g_mem, player + 0x39) != club)
                continue;
            uint32_t find[3] = {club, player, 0};
            if ((uint8_t)call_this(FIND_PLAYER, store, 3, find) != 255) continue;
            *row_out = row, *player_out = player;
            return club;
        }
    }
    return 0;
}

/* MATCH_MAN in runtime memory: the copy of MATCH_MAN::init (0x6dbaf0 lea, 0x6dbafc call 0x8983f0, the
 * split) and the original write-back 0x6dbb10. MATCH_MAN stays 0xd0 bytes, holds the original view, and the
 * write-back keeps slot 25. */
static int match_man_check(uint32_t store, uint32_t club, uint32_t record, uint32_t player)
{
    static uint32_t at;
    if (!at) at = win_static_alloc(0xd0 + 64);
    memset(g_mem + at, 0xcd, 0xd0 + 64);
    uint32_t mm = at;
    wr32(g_mem, mm + 0x2f, club);
    g_mem[mm + 0x19] = 0;                      /* team 0, the first team: no human reserve test (0x6dbb27) */
    uint32_t dest = rt_bench_match_record_in(mm);
    if (dest >= mm && dest < mm + 0xd0) return fail("the MATCH_MAN copy still goes into MATCH_MAN");
    uint32_t copy[3] = {club, dest, 0};
    uint32_t copied = call_this(COPY_RECORD, store, 3, copy);
    rt_bench_match_record_split(mm, copied);
    if (copied != 1 || memcmp(g_mem + mm + 0x3f, g_mem + record, BENCH_SELECTION_METADATA) ||
        memcmp(g_mem + mm + 0x3f + BENCH_SELECTION_METADATA, g_mem + record + BENCH_SELECTION_METADATA + 4 * EXTRA,
               BENCH_SELECTION_TAIL_BYTES))
        return fail("MATCH_MAN+0x3f does not hold the original view of the record");
    for (uint32_t k = 0; k < 64; k++)
        if (g_mem[mm + 0xd0 + k] != 0xcd || (k < 0x3f && g_mem[mm + k] != 0xcd && k != 0x19 &&
                                             (k < 0x2f || k >= 0x33)))
            return fail("the MATCH_MAN copy wrote outside +0x3f..+0xcf");
    /* The match changes slot 0 in MATCH_MAN's view; the write-back must keep it and slot 25. */
    uint32_t slot0 = rd32(g_mem, record + 2);
    wr32(g_mem, mm + 0x3f + 2, rd32(g_mem, player));
    uint32_t saved_ecx = cpu.ecx;
    call_this(SAVE_TEAM_SELECTION, mm, 0, NULL);
    cpu.ecx = saved_ecx;
    int bad = rd32(g_mem, record + 2) != rd32(g_mem, player) ||
              rd32(g_mem, record + 2 + LAST * 4) != rd32(g_mem, player);
    wr32(g_mem, record + 2, slot0);
    if (bad) return fail("the MATCH_MAN write-back lost slot 0 or slot 25");
    for (uint32_t k = 0; k < 64; k++)
        if (g_mem[mm + 0xd0 + k] != 0xcd) return fail("the MATCH_MAN write-back wrote past 0xd0 bytes");
    fprintf(stderr, "ok: MATCH_MAN keeps 0xd0 bytes and the original view; its write-back keeps slot 25\n");
    return 0;
}

static int save_mode(void)
{
    uint32_t store, table, count;
    if (expanded_store(&store, &table, &count, 1)) return 2;
    if (save_as("bench-plain.sav")) return 2;
    uint32_t row = 0, player = 0, club = human_club(store, &row, &player);
    if (!club) return fail("no human club with an unselected player");
    uint32_t key[2] = {club, 0}, index = call_this(RECORD_INDEX, store, 2, key);
    uint32_t set[4] = {club, LAST, player, 0}, get[3] = {club, LAST, 0};
    if (call_this(SET_PLAYER, store, 4, set) != 1 || call_this(GET_PLAYER, store, 3, get) != player ||
        rd32(g_mem, table + index * WIDE + 2 + LAST * 4) != rd32(g_mem, player))
        return fail("the original setter/getter did not store slot 25");
    for (uint32_t s = BENCH_ORIGINAL_PLAYERS; s < LAST; s++) {
        get[1] = s;
        if (call_this(GET_PLAYER, store, 3, get)) return fail("an extra slot other than 25 holds a player");
    }
    if (match_man_check(store, club, table + index * WIDE, player)) return 2;
    if (save_as("bench-extra.sav")) return 2;
    get[1] = LAST;
    if (rd32(g_mem, store + BENCH_SELECTION_TABLE) != table || call_this(GET_PLAYER, store, 3, get) != player)
        return fail("the save changed the expanded table");
    fprintf(stderr, "bench selection play: save PASS index %u club %u staff %u\n", index, row, rd32(g_mem, player));
    return 1;
}

static int load_mode(uint32_t row, uint32_t staff)
{
    uint32_t store = rd32(g_mem, BENCH_SELECTION_GLOBAL);
    if (!rt_bench_selection_on || !store || !rt_bench_selection_original_table(store))
        return fail("the reloaded store was not expanded");
    uint32_t club = rd32(g_mem, CLUBS) + row * 0x245;
    for (uint32_t s = BENCH_ORIGINAL_PLAYERS; s < BENCH_EXPANDED_PLAYERS; s++) {
        uint32_t get[3] = {club, s, 0}, got = call_this(GET_PLAYER, store, 3, get);
        if (s == LAST ? !got || rd32(g_mem, got) != staff : got != 0) {
            fprintf(stderr, "FAIL: bench selection play: slot %u after the reload: %08x\n", s, got);
            return 2;
        }
    }
    fprintf(stderr, "bench selection play: load PASS (staff %u in slot 25 of club %u)\n", staff, row);
    return 1;
}

int bench_selection_play_test_turn(void)
{
    static int state = -1;
    static const char *mode;
    if (state < 0) {
        mode = getenv("RECOMP_BENCH_SELECTION_PLAY");
        state = mode != NULL;
    }
    if (!state) return 0;
    state = 0;
    unsigned row = 0, staff = 0;
    if (!strcmp(mode, "save")) return save_mode();
    if (sscanf(mode, "load:%u:%u", &row, &staff) == 2) return load_mode(row, staff);
    if (!strcmp(mode, "old")) {
        uint32_t store, table, count;
        if (expanded_store(&store, &table, &count, 1)) return 2;
        fprintf(stderr, "bench selection play: old PASS\n");
        return 1;
    }
    return fail("RECOMP_BENCH_SELECTION_PLAY is save, load:<club row>:<staff id> or old");
}
