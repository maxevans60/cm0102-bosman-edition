/* The match engine with a bench over 9 (bench of 15, docs/specs/2026-12-13-bench-15-spec.md and
 * docs/research/2026-11-26-bench-15-over-9-design.md). The constants and replaced instructions are in
 * tools/recomp/bench_engine.py; this file holds the helpers they call and two wraps. Every one of them gives
 * the original address, value or call while rt_bench_engine_loop_rows() is 20 (a bench of 9 or fewer, and
 * every game with the engine layout off), so such a game plays as before.
 *
 * Read in the original (clean 3.9.68 cm0102.exe):
 * - pick_team 0x6dbc50: 20 row flags at [esp+0x90] (0x6dbd6f..0x6dbd9c, 0x6dcd10, 0x6dd08d, 0x6dd643).
 * - make_substitutions 0x6e1090: list A at [esp+0x40] (0x6e10bc..0x6e124e), list B at [esp+0x194]
 *   (0x6e1259, 0x6e140c, 0x6e1428). The function is not re-entered, so one buffer each is enough.
 * - fill_match_record 0x729ff0: 20 rows a side (0x72a7d6..0x72a9b3), event byte [1] (event +5, side +6),
 *   captain +0x34 (0x72a6e0, 0x72a6e8). The substitutes who came on: 0x6cdd00 (from 0x6e150c when a bench
 *   player with +0x19 = 0xff comes on, and 0x8ac45a) appends the match player to engine +0x453a + side*44,
 *   count byte engine +0x4592 + side. Events: list [engine+0x8f7a], count word +6, entries of 14 bytes at
 *   +0x720 (slot +5, side +6 != 0), as 0x72a22f..0x72a489 reads them.
 * - find_nearest_outfield_player 0x6c30e0 and update_offside_lines 0x6c3aa0: 20 unrolled rows; callees
 *   0x717410 -> 0x6c38c0 (role) and 0x6f09b0 (distance table 0xa15e44) only read memory. */
#include "win.h"
#include "native.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    ROW_FLAGS = BENCH_ENGINE_ROWS,          /* bytes */
    LIST_DWORDS = 32,                       /* k + unused named: at most 11 + 15 (k <= the 11 on the pitch) */
    EMPTY_SLOT = BENCH_ENGINE_ROWS - 1,     /* slot 27: never placed, cleared by the constructor */
    CAME_ON_COUNT = 0x4592,                 /* a byte a side */
    EVENTS = 0x8f7a,
    DISTANCES = 0xa15e44,
    NO_DELAY_LIMIT = 1
};

uint32_t rt_bench_active_rows;

static uint32_t fixture_rows(uint32_t fixture)
{
    if (!rt_bench_engine_on || rt_bench_cap <= 9) return BENCH_ORIGINAL_PLAYERS;
    uint32_t named = rd8(g_mem, fixture + 0x4d) & 15u;
    if (named <= 9) return BENCH_ORIGINAL_PLAYERS;
    uint32_t cap = (uint32_t)rt_bench_cap;
    return 11u + (named < cap ? named : cap);
}

uint32_t rt_bench_rows_for_engine(uint32_t engine)
{
    uint32_t fixture = rd32(g_mem, engine + 0x4792);
    return fixture ? fixture_rows(fixture) : rt_bench_engine_loop_rows();
}

void rt_bench_with_fixture_rows(uint32_t fixture, void (*fn)(void))
{
    uint32_t previous = rt_bench_active_rows;
    if (fixture) rt_bench_active_rows = fixture_rows(fixture);
    fn();
    rt_bench_active_rows = previous;
}

static void with_engine_rows(void (*fn)(void))
{
    rt_bench_with_fixture_rows(rd32(g_mem, cpu.ecx + 0x4792), fn);
}

/* Watched 0x6b5736 and background 0x6b5986 match steps can alternate while both engines are live. */
void o_006b98c0(void);
void injury_pause_steps(uint32_t match);   /* injury_pause.c (pause_minor_injury) */
RT_WRAP(006b98c0, bench_match_steps)
{
    injury_pause_steps(cpu.ecx);
    with_engine_rows(o_006b98c0);
}

/* Live tactics also enters engine methods outside match steps (0x8a8304, 0x8a8313,
 * 0x8abab6, 0x8abacc and 0x8ac4f9). */
void o_006ce110(void);
RT_WRAP(006ce110, bench_tactics_update) { with_engine_rows(o_006ce110); }
void o_006bbb60(void);
RT_WRAP(006bbb60, bench_tactics_positions) { with_engine_rows(o_006bbb60); }
void o_006d4330(void);
RT_WRAP(006d4330, bench_tactics_marking) { with_engine_rows(o_006d4330); }
void o_006cdd50(void);
RT_WRAP(006cdd50, bench_tactics_player) { with_engine_rows(o_006cdd50); }

static inline int bench_over_9(void)
{
    return rt_bench_engine_loop_rows() > BENCH_ORIGINAL_PLAYERS;
}

static uint32_t buffer(uint32_t *at, uint32_t bytes)
{
    if (!*at) *at = win_static_alloc(bytes);
    return *at;
}

static uint32_t flags_at, list_a_at, list_b_at;

uint32_t rt_bench_pick_flags(uint32_t original)
{
    return bench_over_9() ? buffer(&flags_at, ROW_FLAGS) : original;
}

void rt_bench_pick_flags_clear(void)
{
    if (bench_over_9()) memset(g_mem + buffer(&flags_at, ROW_FLAGS), 0, ROW_FLAGS);
}

uint32_t rt_bench_subs_list_a(uint32_t original)
{
    return bench_over_9() ? buffer(&list_a_at, 4 * LIST_DWORDS) : original;
}

uint32_t rt_bench_subs_list_b(uint32_t original)
{
    return bench_over_9() ? buffer(&list_b_at, 4 * LIST_DWORDS) : original;
}

/* ---- fill_match_record 0x729ff0: which slot each of the 20 record rows shows ---- */

uint32_t rt_bench_came_on_at(uint32_t engine, uint32_t side11, uint32_t index)
{
    uint32_t count = index - side11, side = side11 / BENCH_CAME_ON_SIDE;
    if (count < BENCH_CAME_ON_SIDE || !rt_bench_engine_on || side > 1)
        return engine + BENCH_CAME_ON + index * 4u;
    if (count >= BENCH_CAME_ON_MAX) count = BENCH_CAME_ON_MAX - 1;     /* never: at most 15 come on */
    return engine + BENCH_CAME_ON_EXT + (side * BENCH_CAME_ON_MAX + count) * 4u;
}

/* A substitute who came on: on the pitch now, or with a minute he came on (+0x1f, 0xff from the match player setup
 * 0x6eaea0 at 0x6eb0aa until make_substitutions 0x6e152b or the tactics screen 0x8ac479 writes it; the record keeps
 * it at row +0x32), or in the came-on list (its count byte reads 0 again for players who came on and went off, seen
 * with tests/smoke/bench_subs_run.py, so the list alone misses them). */
static int came_on(uint32_t engine, uint32_t side, uint32_t player)
{
    if ((int8_t)rd8(g_mem, player + 0x19) >= 0) return 1;        /* on the pitch now */
    if ((int8_t)rd8(g_mem, player + 0x1f) >= 0) return 1;
    int count = (int8_t)rd8(g_mem, engine + CAME_ON_COUNT + side);
    if (count > BENCH_CAME_ON_MAX) count = BENCH_CAME_ON_MAX;
    for (int k = 0; k < count; k++)
        if (rd32(g_mem, rt_bench_came_on_at(engine, side * BENCH_CAME_ON_SIDE, side * BENCH_CAME_ON_SIDE + (uint32_t)k))
            == player) return 1;
    return 0;
}

/* The engine event codes fill_match_record 0x729ff0 writes to the record's log: the word at event +0 (0x72a292), the
 * ranges 0x1ff5..0x1ff8 (0x72a2a1) and 0x2013..0x201b (0x72a3a4), 0x2000 and 0x2008 (0x72a3b0), 0x2114 (0x72a431),
 * and from the jump tables 0x72a9f4 / 0x72a9dc 0x1f56, 0x1f57, 0x1fcc..0x1fcf; every other code goes to 0x72a473. */
static int logged_code(int code)
{
    return code == 0x1f56 || code == 0x1f57 || (code >= 0x1fcc && code <= 0x1fcf) || (code >= 0x1ff5 && code <= 0x1ff8)
        || code == 0x2000 || code == 0x2008 || (code >= 0x2013 && code <= 0x201b) || code == 0x2114;
}

uint32_t rt_bench_engine_event(uint32_t engine, uint32_t k)
{
    uint32_t list = rd32(g_mem, engine + EVENTS);
    if (!list || k >= (uint32_t)(int32_t)(int16_t)rd16(g_mem, list + 6)) return 0;
    return list + 0x720 + k * 14;
}

/* An event of the slot in the engine's commentary list (14-byte entries at +0x720; slot +5, side +6 != 0); with
 * logged_only only one the record's log keeps. Substitutions are in the list (code 0x1f5b) but not in the log. */
static int has_event(uint32_t engine, uint32_t side, uint32_t slot, int logged_only)
{
    for (uint32_t k = 0, e; (e = rt_bench_engine_event(engine, k)) != 0; k++)
        if ((rd8(g_mem, e + 6) != 0) == (side != 0) && rd8(g_mem, e + 5) == slot
            && (!logged_only || logged_code((int16_t)rd16(g_mem, e)))) return 1;
    return 0;
}

/* Test switch RECOMP_TEST_EVENTS_OUT=1 (tests/smoke/bench_events_run.py): with more
 * than 9 who came on, those with a logged event give up rows 11..19 first, the reverse of the order below, so their
 * events name extension rows (20 + index) and the slots of the rows after them move. Off, the game's order. */
static int events_out(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_TEST_EVENTS_OUT");
        on = v && !strcmp(v, "1");
    }
    return on;
}

/* order[row] = slot for the 20 rows; 0 when the side shows its slots as they are. */
static int record_order(uint32_t engine, uint32_t side, uint8_t order[BENCH_ORIGINAL_PLAYERS])
{
    uint32_t rows = rt_bench_rows_for_engine(engine), extra = 0;
    if (rows <= BENCH_ORIGINAL_PLAYERS || side > 1) return 0;
    for (uint32_t s = BENCH_ORIGINAL_PLAYERS; s < rows; s++)
        extra |= rd32(g_mem, rt_bench_match_player(engine, (int32_t)side, (int32_t)s) + 0x69);
    if (!extra) return 0;
    uint8_t used[BENCH_ENGINE_ROWS] = {0}, keep[BENCH_ENGINE_ROWS] = {0};
    uint32_t n = 0, came = 0;
    for (uint32_t s = 0; s < 11; s++) order[n++] = (uint8_t)s, used[s] = 1;
    for (uint32_t s = 11; s < rows; s++) {
        uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)s);
        if (rd32(g_mem, p + 0x69) && came_on(engine, side, p)) {
            keep[s] = 1;
            came++;
        }
    }
    /* More than 9 came on: the last on the bench give up their rows, those without a logged event first, so those
     * with one keep a row of 20 rows and older builds and unpatched readers of the log name them
     * (docs/research/2026-11-27-more-than-9-substitutions.md). 9 or fewer: all keep their rows. */
    for (int pass = 0; pass < 2; pass++)
        for (uint32_t s = rows; s-- > 11 && came > BENCH_ORIGINAL_PLAYERS - 11;)
            if (keep[s] && (pass || has_event(engine, side, s, 1) == events_out())) {
                keep[s] = 0;
                came--;
            }
    /* Passes, each in bench order: came on and kept, named with an event, the rest (the bench of 15's order). */
    for (int pass = 0; pass < 3; pass++)
        for (uint32_t s = 11; s < rows && n < BENCH_ORIGINAL_PLAYERS; s++) {
            uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)s);
            if (used[s] || !rd32(g_mem, p + 0x69)) continue;
            int take = pass == 0 ? keep[s] : pass == 1 ? has_event(engine, side, s, 0) : 1;
            if (take) order[n++] = (uint8_t)s, used[s] = 1;
        }
    while (n < BENCH_ORIGINAL_PLAYERS) order[n++] = EMPTY_SLOT;
    return 1;
}

uint32_t rt_bench_record_slot(uint32_t engine, uint32_t side, uint32_t row)
{
    uint8_t order[BENCH_ORIGINAL_PLAYERS];
    if (row >= BENCH_ORIGINAL_PLAYERS || !record_order(engine, side, order)) return row;
    return order[row];
}

uint32_t rt_bench_record_row(uint32_t engine, uint32_t side, uint32_t slot)
{
    uint8_t order[BENCH_ORIGINAL_PLAYERS];
    if (slot >= BENCH_ENGINE_ROWS || !record_order(engine, side, order)) return slot;
    for (uint32_t row = 0; row < BENCH_ORIGINAL_PLAYERS; row++)
        if (order[row] == slot && slot != EMPTY_SLOT) return row;
    return 0xff;
}

/* The named slots of a side that have no row in the 20-row record (win/bench_record.c stores them in the
 * record's extension rows): the substitutes who came on (more than 9 came on), then the unused ones, each in slot
 * order; at most 6. order is the side's record_order. */
static uint32_t extension_slots(uint32_t engine, uint32_t side, const uint8_t order[BENCH_ORIGINAL_PLAYERS],
                                uint8_t slots[BENCH_EXTENSION_ROWS])
{
    uint8_t shown[BENCH_ENGINE_ROWS] = {0};
    for (uint32_t row = 0; row < BENCH_ORIGINAL_PLAYERS; row++)
        if (order[row] < BENCH_ENGINE_ROWS) shown[order[row]] = 1;
    uint32_t n = 0, rows = rt_bench_rows_for_engine(engine);
    for (int pass = 0; pass < 2; pass++)
        for (uint32_t s = 11; s < rows && n < BENCH_EXTENSION_ROWS; s++) {
            uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)s);
            if (!shown[s] && rd32(g_mem, p + 0x69) && came_on(engine, side, p) == (pass == 0)) slots[n++] = (uint8_t)s;
        }
    return n;
}

/* 0 when the side shows its slots as they are. */
uint32_t rt_bench_record_extension_slots(uint32_t engine, uint32_t side, uint8_t slots[BENCH_EXTENSION_ROWS])
{
    uint8_t order[BENCH_ORIGINAL_PLAYERS];
    return record_order(engine, side, order) ? extension_slots(engine, side, order, slots) : 0;
}

/* rows[slot] = rt_bench_record_event_row of each slot of the side, from one record_order. */
void rt_bench_record_event_rows(uint32_t engine, uint32_t side, uint8_t rows[BENCH_ENGINE_ROWS])
{
    uint8_t order[BENCH_ORIGINAL_PLAYERS], slots[BENCH_EXTENSION_ROWS];
    if (!record_order(engine, side, order)) {
        for (uint32_t s = 0; s < BENCH_ENGINE_ROWS; s++) rows[s] = (uint8_t)s;
        return;
    }
    memset(rows, 0xff, BENCH_ENGINE_ROWS);
    for (uint32_t row = BENCH_ORIGINAL_PLAYERS; row-- > 0;)          /* the first row of a slot, as rt_bench_record_row */
        if (order[row] < BENCH_ENGINE_ROWS && order[row] != EMPTY_SLOT) rows[order[row]] = (uint8_t)row;
    uint32_t n = extension_slots(engine, side, order, slots);
    for (uint32_t k = 0; k < n; k++) rows[slots[k]] = (uint8_t)(BENCH_ORIGINAL_PLAYERS + k);
}

uint32_t rt_bench_record_event_row(uint32_t engine, uint32_t side, uint32_t slot)
{
    uint8_t rows[BENCH_ENGINE_ROWS];
    if (slot >= BENCH_ENGINE_ROWS) return slot;
    rt_bench_record_event_rows(engine, side, rows);
    return rows[slot];
}

/* ---- the unrolled walks ---- */

/* 0x717410 -> 0x6c38c0: the position code of a player on the pitch (+0x19 = 0..10) from the side's
 * formation table [engine + side*4 + 0x8ebc], else 0; 0 without an engine (+0x19e). */
static uint32_t role(uint32_t p)
{
    uint32_t engine = rd32(g_mem, p + 0x19e);
    int8_t at = (int8_t)rd8(g_mem, p + 0x19);
    if (!engine || at < 0 || at > 10) return 0;
    uint32_t table = rd32(g_mem, engine + (uint32_t)(int32_t)(int8_t)rd8(g_mem, p + 0x27) * 4u + 0x8ebc);
    return rd16(g_mem, table + (uint32_t)at * 2u);
}

/* 0x6f09b0 (thiscall col, row): float[0xa15e44 + 4 * (|+0x103 - row| * 9 + |+0x102 - col|)], each
 * difference cut to a signed byte as movsx al does. */
static float distance(uint32_t p, uint32_t col, uint32_t row)
{
    int32_t dr = (int8_t)rd8(g_mem, p + 0x103) - (int8_t)row, dc = (int8_t)rd8(g_mem, p + 0x102) - (int8_t)col;
    int32_t ar = (int8_t)(uint8_t)(dr < 0 ? -dr : dr), ac = (int8_t)(uint8_t)(dc < 0 ? -dc : dc);
    uint32_t v = rd32(g_mem, DISTANCES + (uint32_t)(ar * 9 + ac) * 4u);
    float f;
    memcpy(&f, &v, 4);
    return f;
}

uint32_t rt_bench_nearest_outfield(uint32_t engine, uint32_t side, uint32_t col, uint32_t row, uint32_t ignore,
                                   uint32_t rows)
{
    uint32_t best = 0;
    float best_distance = 5000.0f;             /* [0x968db0], and [esp+0x10] = 0x459c4000 */
    for (uint32_t r = 0; r < rows; r++) {
        uint32_t p = rt_bench_match_player(engine, (int8_t)side, (int32_t)r);
        if ((int8_t)rd8(g_mem, p + 0x19) < 0 || (role(p) & 0xffffu) == 1) continue;
        if (!(uint8_t)ignore && (int8_t)rd8(g_mem, p + 0x2b) > NO_DELAY_LIMIT) continue;
        float d = distance(p, col, row);
        if (!(d < 0.0 || d > 0.0)) return p;    /* fcom 0.0: ZF, also when unordered */
        if (!(d >= best_distance)) {            /* C0: below, or unordered */
            best_distance = d;
            best = p;
        }
    }
    return best;
}

void rt_bench_offside_lines(uint32_t engine, uint32_t rows)
{
    for (int s = 1; s >= 0; s--) {               /* side 1 from 0x6c3aa5, side 0 from 0x6c3de9 */
        uint32_t side = (uint32_t)s;
        int8_t line = side ? 6 : 5;
        for (uint32_t r = 0; r < rows; r++) {
            uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)r);
            if ((int8_t)rd8(g_mem, p + 0x19) < 0 || (role(p) & 0xffffu) == 1) continue;
            int8_t v = (int8_t)rd8(g_mem, p + 0x103);
            if (side ? v > line : v < line) line = v;
        }
        wr8(g_mem, engine + (side ? 0x8eaf : 0x8eb0), (uint8_t)(side ? line + 1 : line - 1));
    }
}

/* find_nearest_outfield_player 0x6c30e0, thiscall (side, col, row, ignore_delay), ret 0x10: the outfield
 * player of the side nearest to (col, row) or 0. */
void o_006c30e0(void);
RT_WRAP(006c30e0, find_nearest_outfield_player)
{
    uint32_t rows = rt_bench_rows_for_engine(cpu.ecx);
    static int log = -1;
    static uint32_t logged;
    if (log < 0) log = getenv("RECOMP_BENCH_ENGINE_LOG") != NULL;     /* test switch: a line per match engine */
    if (log && rt_bench_engine_on && logged != cpu.ecx) {
        logged = cpu.ecx;
        uint32_t named[2] = {0, 0};
        for (uint32_t side = 0; side < 2; side++)
            for (uint32_t s = 11; s < rows; s++)
                named[side] += rd32(g_mem, rt_bench_match_player(cpu.ecx, (int32_t)side, (int32_t)s) + 0x69) != 0;
        fprintf(stderr, "recomp: bench engine: match with %u and %u named substitutes\n", named[0], named[1]);
    }
    if (rows <= BENCH_ORIGINAL_PLAYERS) {
        NATIVE_OR(006c30e0);            /* the recompiled function or the native one (nmatch_eng.c) */
        return;
    }
    uint32_t p = rt_bench_nearest_outfield(cpu.ecx, rt_arg(0), rt_arg(1), rt_arg(2), rt_arg(3), rows);
    rt_ret_stdcall(p, 4);
}

/* update_offside_lines 0x6c3aa0, thiscall (), plain ret: engine +0x8eaf (side 1) and +0x8eb0 (side 0). */
void o_006c3aa0(void);
RT_WRAP(006c3aa0, update_offside_lines)
{
    uint32_t rows = rt_bench_rows_for_engine(cpu.ecx);
    if (rows <= BENCH_ORIGINAL_PLAYERS) {
        NATIVE_OR(006c3aa0);            /* the recompiled function or the native one (nmatch_eng.c) */
        return;
    }
    rt_bench_offside_lines(cpu.ecx, rows);
    rt_ret_cdecl(cpu.eax);
}

/* ---- test switches RECOMP_TEST_SUBS_FORCE=n and RECOMP_BENCH_ROWS_LOG (tests/smoke/bench_subs_run.py) ---- */

int rt_bench_rows_log_on(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_BENCH_ROWS_LOG") != NULL;
    return on;
}

int rt_bench_test_force(void)
{
    static int n = -1;
    if (n < 0) {
        const char *v = getenv("RECOMP_TEST_SUBS_FORCE");
        n = v ? atoi(v) : 0;
        if (n < 0) n = 0;
    }
    return n;
}

extern const uint32_t rt_site_make_subs_picks;   /* tools/recomp/callsites.py: the call of 0x6e2000 at 0x6e1415 */

/* make_substitutions 0x6e1090 calls match_man_assign_players_to_positions 0x6e2000 at 0x6e1415 with 15 arguments
 * (0x6e13e2..0x6e1414, `add esp, 0x3c` at 0x6e141a): list B (arg 0, the staff of list A: the k candidates on the pitch
 * first, then the unused named substitutes) and the picks (arg 5, [esp+0x1e4] of the caller, 20 dwords). Its frame
 * (esp at entry + 0x40): k at [+0x14] (0x6e1129), the entries of list B at [+0x1c] (0x6e1241). Then 0x6e1428..
 * 0x6e168b: a player of list B whose staff is pick i takes the place of candidate i ([+0x2c + i], 0x6e15b6); a
 * bench player there comes on (0x6e14f6..0x6e150c); a player on the pitch who is no pick goes off (0x6e15c5).
 * The switch puts unused substitutes into up to n picks (not the goalkeeper's place, +0x2c = 0) and every other
 * candidate's own staff into his pick, so he stays. */
void rt_bench_test_force_picks(uint32_t at)
{
    int n = rt_bench_test_force();
    if (!n || rd32(g_mem, at) != rt_site_make_subs_picks) return;
    uint32_t frame = at + 0x40u, list_b = rd32(g_mem, at + 4u), picks = rd32(g_mem, at + 4u + 5u * 4u);
    uint32_t k = rd8(g_mem, frame + 0x14u), count = rd8(g_mem, frame + 0x1cu);
    if (k > 20 || count > LIST_DWORDS || count < k) return;
    uint32_t next = k, made = 0;
    for (uint32_t i = 0; i < k; i++) {
        uint32_t own = rd32(g_mem, list_b + i * 4u);
        if (made < (uint32_t)n && next < count && rd8(g_mem, frame + 0x2cu + i) != 0) {
            wr32(g_mem, picks + i * 4u, rd32(g_mem, list_b + next * 4u));
            next++, made++;
        } else {
            wr32(g_mem, picks + i * 4u, own);
        }
    }
    if (rt_bench_rows_log_on())
        fprintf(stderr, "recomp: bench rows: force: k %u, list %u, brought on %u\n", k, count, made);
}

/* The record rows of the substitutes of a side who came on (slots 11.. of the bench), in slot order: a row of the 20,
 * or 20 + the index of the extension row (rt_bench_record_event_row). For the log of tests/smoke/bench_subs_run.py. */
uint32_t rt_bench_came_on_rows(uint32_t engine, uint32_t side, uint8_t rows[BENCH_ENGINE_ROWS])
{
    uint32_t n = 0, all = rt_bench_rows_for_engine(engine);
    uint8_t event_rows[BENCH_ENGINE_ROWS];
    if (side < 2) rt_bench_record_event_rows(engine, side, event_rows);
    for (uint32_t s = 11; s < all && side < 2; s++) {
        uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)s);
        if (rd32(g_mem, p + 0x69) && came_on(engine, side, p)) rows[n++] = event_rows[s];
    }
    return n;
}
