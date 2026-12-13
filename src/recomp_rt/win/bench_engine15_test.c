/* The match engine with a bench over 9 (src/recomp_rt/win/bench_engine.c, tools/recomp/bench_engine.py,
 * docs/research/2026-11-26-bench-15-over-9-design.md).
 *
 * RECOMP_BENCH_ENGINE15_TEST=1 (main.c, no world): the C forms of find_nearest_outfield_player 0x6c30e0 and
 *   update_offside_lines 0x6c3aa0 against the original translations o_ on random grids of 20 rows (layout off,
 *   and the engine layout with the cap at 9), then with rows 20..25 in play (cap 15, through the wraps): the
 *   answer must be the one of the original over rows 0..19 combined with the original over rows 20..25
 *   moved into rows 0..5. Then the record rows of fill_match_record (rt_bench_record_slot / _row) and the
 *   pick_team and make_substitutions buffers.
 * RECOMP_BENCH_ENGINE15_WORLD=1 (testrun.c, at the first human turn of a loaded save, with
 *   RECOMP_TEST_BENCH_LAYOUT=engine,selection,cap=15): the next fixture of a human club (from the tactics screen
 *   constructor 0x8a7440, screen +0xd92), copied and set to name 15 substitutes, goes through the engine
 *   constructor 0x6b7e50 and init_match 0x6b7f20 (as the match day calls it, 0x6b53ba). The fixture must keep
 *   15 (the cap patch at 0x6b7feb..0x6b8002) and both sides (the human club from its selection, the computer
 *   club from pick_team 0x6dbc50) must hold staff at +0x69 in rows 20..25. With the cap at 9 the same fixture
 *   is cut to 9 and rows 20..25 stay empty. */
#include "win.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void o_006c30e0(void);
void o_006c3aa0(void);

#define CLUBS 0x00ae23b4u
#define CLUB_COUNT 0x00ae235cu
#define STAFF_COUNT 0x00ae2364u
#define IS_HUMAN 0x00600a50u       /* cdecl (club, 0, 1, 0, 0) */
#define GET_PLAYER 0x008968f0u     /* thiscall (club, slot, team): Staff* or 0 */
#define SET_PLAYER 0x00896a90u     /* thiscall (club, slot, Staff*, team): 1 when stored */
#define FIND_PLAYER 0x008972c0u    /* thiscall (club, Staff*, team): slot or 255 */
#define RECORD_INDEX 0x008982b0u   /* thiscall (club, team): record index or -1 */
#define FITNESS 0x0062c400u        /* thiscall [0xb63d28] (Staff*): 2 = cannot play (0x6dbbcf, 0x6eb058) */

static uint32_t seed = 12345;
static uint32_t rnd(uint32_t n)
{
    seed = seed * 1103515245u + 12345u;
    return (seed >> 16) % n;
}

static uint32_t call_o(void (*fn)(void), uint32_t ecx, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    for (int i = n - 1; i >= 0; i--) {
        cpu.esp -= 4;
        wr32(g_mem, cpu.esp, args[i]);
    }
    cpu.esp -= 4;
    wr32(g_mem, cpu.esp, RT_RETURN_ADDR);
    cpu.ecx = ecx;
    fn();
    uint32_t eax = cpu.eax;
    cpu = saved;
    return eax;
}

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
    fprintf(stderr, "FAIL: bench engine 15: %s\n", text);
    return 1;
}

/* ---- random grids ---- */

static uint32_t tables;

static uint32_t new_engine(void)
{
    uint32_t size = rt_bench_engine_bytes(), engine = rt_alloc(size);
    memset(g_mem + engine, 0, size);
    if (!tables) tables = win_static_alloc(2 * 11 * 2);
    wr32(g_mem, engine + 0x8ebc, tables);
    wr32(g_mem, engine + 0x8ec0, tables + 22);
    return engine;
}

static void random_player(uint32_t engine, uint32_t p, uint32_t side, int on_pitch_bias)
{
    static const uint8_t status[] = {0xfb, 0xff, 0xfe};
    uint8_t s = rnd(2) ? status[rnd(3)] : (uint8_t)rnd(11);
    if (on_pitch_bias && rnd(3)) s = (uint8_t)rnd(11);     /* rows 20..25: mostly on the pitch */
    wr8(g_mem, p + 0x19, s);
    wr32(g_mem, p + 0x19e, rnd(10) ? engine : 0);
    wr8(g_mem, p + 0x27, side);
    wr8(g_mem, p + 0x102, rnd(9));
    wr8(g_mem, p + 0x103, rnd(13));
    wr8(g_mem, p + 0x2b, rnd(4));
}

static void random_grid(uint32_t engine, uint32_t rows)
{
    for (uint32_t k = 0; k < 22; k++) wr16(g_mem, tables + k * 2, rnd(5) ? 2 + rnd(4) : 1);
    for (uint32_t side = 0; side < 2; side++)
        for (uint32_t r = 0; r < rt_bench_engine_rows(); r++) {
            uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)r);
            if (r < rows) random_player(engine, p, side, r >= BENCH_ORIGINAL_PLAYERS);
            else wr8(g_mem, p + 0x19, 0xfb);
        }
}

static float table_distance(uint32_t p, uint32_t col, uint32_t row)
{
    int dr = abs((int8_t)rd8(g_mem, p + 0x103) - (int8_t)row), dc = abs((int8_t)rd8(g_mem, p + 0x102) - (int8_t)col);
    uint32_t v = rd32(g_mem, 0xa15e44u + (uint32_t)(dr * 9 + dc) * 4u);
    float f;
    memcpy(&f, &v, 4);
    return f;
}

/* Rows of 20 or fewer: the C form over 20 rows is the original. */
static int check_twenty(const char *layout)
{
    uint32_t engine = new_engine();
    for (int n = 0; n < 4000; n++) {
        random_grid(engine, BENCH_ORIGINAL_PLAYERS);
        uint32_t args[4] = {rnd(2), rnd(9), rnd(13), rnd(2)};
        uint32_t want = call_o(o_006c30e0, engine, 4, args);
        uint32_t got = rt_bench_nearest_outfield(engine, args[0], args[1], args[2], args[3], BENCH_ORIGINAL_PLAYERS);
        if (want != got) {
            fprintf(stderr, "FAIL: bench engine 15: %s grid %d: nearest %08x, original %08x\n", layout, n, got, want);
            return 1;
        }
        call_o(o_006c3aa0, engine, 0, NULL);
        uint8_t w1 = rd8(g_mem, engine + 0x8eaf), w0 = rd8(g_mem, engine + 0x8eb0);
        wr16(g_mem, engine + 0x8eaf, 0);
        rt_bench_offside_lines(engine, BENCH_ORIGINAL_PLAYERS);
        if (rd8(g_mem, engine + 0x8eaf) != w1 || rd8(g_mem, engine + 0x8eb0) != w0) {
            fprintf(stderr, "FAIL: bench engine 15: %s grid %d: offside lines %d/%d, original %d/%d\n", layout, n,
                    (int8_t)rd8(g_mem, engine + 0x8eaf), (int8_t)rd8(g_mem, engine + 0x8eb0), (int8_t)w1, (int8_t)w0);
            return 1;
        }
    }
    rt_free(engine);
    printf("ok: %s: 0x6c30e0 and 0x6c3aa0 in C give the original's answers on 4000 grids of 20 rows\n", layout);
    return 0;
}

/* Rows 20..25 in play (cap 15): the wraps against the original run twice, on rows 0..19 and on rows 20..25
 * moved into rows 0..5 (rows 6..19 off the pitch). */
static int check_twenty_six(void)
{
    uint32_t engine = new_engine(), rows = rt_bench_engine_loop_rows(), size = rt_bench_engine_bytes();
    uint32_t copy = rt_alloc(size);
    int extra_wins = 0;
    for (int n = 0; n < 4000; n++) {
        random_grid(engine, rows);
        uint32_t args[4] = {rnd(2), rnd(9), rnd(13), rnd(2)};
        Cpu saved = cpu;
        cpu.ecx = engine;
        uint32_t got = rt_callback(0x6c30e0u, 4, args);       /* the wrap */
        cpu = saved;
        uint32_t a = call_o(o_006c30e0, engine, 4, args);
        call_o(o_006c3aa0, engine, 0, NULL);
        int8_t a1 = (int8_t)rd8(g_mem, engine + 0x8eaf), a0 = (int8_t)rd8(g_mem, engine + 0x8eb0);
        memcpy(g_mem + copy, g_mem + engine, size);
        for (uint32_t side = 0; side < 2; side++)
            for (uint32_t r = 0; r < BENCH_ORIGINAL_PLAYERS; r++) {
                uint32_t to = rt_bench_match_player(engine, (int32_t)side, (int32_t)r);
                if (r < rows - BENCH_ORIGINAL_PLAYERS)
                    memcpy(g_mem + to, g_mem + copy + (rt_bench_match_player(engine, (int32_t)side, (int32_t)(r + 20)) - engine),
                           BENCH_PLAYER_BYTES);
                else wr8(g_mem, to + 0x19, 0xff);
            }
        uint32_t b = call_o(o_006c30e0, engine, 4, args);
        call_o(o_006c3aa0, engine, 0, NULL);
        int8_t b1 = (int8_t)rd8(g_mem, engine + 0x8eaf), b0 = (int8_t)rd8(g_mem, engine + 0x8eb0);
        memcpy(g_mem + engine, g_mem + copy, size);
        if (b) b += 20 * BENCH_PLAYER_BYTES;               /* back to rows 20..25 */
        uint32_t want;
        float da = a ? table_distance(a, args[1], args[2]) : 0, db = b ? table_distance(b, args[1], args[2]) : 0;
        if (a && da == 0.0f) want = a;
        else if (b && db == 0.0f) want = b;
        else if (!a || !b) want = a ? a : b;
        else want = db < da ? b : a;
        extra_wins += want == b && b;
        if (got != want) {
            fprintf(stderr, "FAIL: bench engine 15: 26-row grid %d: nearest %08x, expected %08x (rows 0..19 %08x, "
                    "20..25 %08x)\n", n, got, want, a, b);
            return 1;
        }
        saved = cpu;
        cpu.ecx = engine;
        rt_callback(0x6c3aa0u, 0, NULL);
        cpu = saved;
        int8_t g1 = (int8_t)rd8(g_mem, engine + 0x8eaf), g0 = (int8_t)rd8(g_mem, engine + 0x8eb0);
        if (g1 != (a1 > b1 ? a1 : b1) || g0 != (a0 < b0 ? a0 : b0)) {
            fprintf(stderr, "FAIL: bench engine 15: 26-row grid %d: offside lines %d/%d, expected %d/%d\n", n, g1, g0,
                    a1 > b1 ? a1 : b1, a0 < b0 ? a0 : b0);
            return 1;
        }
    }
    rt_free(copy);
    rt_free(engine);
    if (!extra_wins) return fail("no grid had its nearest player in rows 20..25");
    printf("ok: with rows 0..%u in play the wraps of 0x6c30e0 and 0x6c3aa0 see rows 20..25 (%d of 4000 nearest there)\n",
           rows - 1, extra_wins);
    return 0;
}

/* ---- fill_match_record rows ---- */

static int expect_order(uint32_t engine, uint32_t side, const uint8_t *want, const char *name, int identity)
{
    for (uint32_t row = 0; row < 20; row++)
        if (rt_bench_record_slot(engine, side, row) != want[row]) {
            fprintf(stderr, "FAIL: bench engine 15: %s: row %u shows slot %u, expected %u\n", name, row,
                    rt_bench_record_slot(engine, side, row), want[row]);
            return 1;
        }
    for (uint32_t slot = 0; slot < 28; slot++) {
        uint32_t row = identity ? slot : 0xff;          /* the identity keeps every slot */
        for (uint32_t r = 0; r < 20; r++)
            if (want[r] == slot && slot != 27) row = r;
        if (rt_bench_record_row(engine, side, slot) != row) {
            fprintf(stderr, "FAIL: bench engine 15: %s: slot %u in row %u, expected %u\n", name, slot,
                    rt_bench_record_row(engine, side, slot), row);
            return 1;
        }
    }
    if (rt_bench_record_row(engine, side, 0xff) != 0xff || rt_bench_record_row(engine, side, 40) != 40)
        return fail("a slot of 28 and above must stay");
    return 0;
}

static int check_record_rows(void)
{
    uint32_t engine = new_engine(), events = win_static_alloc(0x720 + 14 * 4);
    for (uint32_t side = 0; side < 2; side++)
        for (uint32_t s = 0; s < 28; s++) {
            uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)s);
            wr8(g_mem, p + 0x19, s < 11 ? (uint8_t)s : 0xfb);
            wr8(g_mem, p + 0x1f, 0xff);                 /* no minute came on (0x6eb0aa) */
            wr32(g_mem, p + 0x69, 0);
        }
    for (uint32_t s = 0; s < 26; s++) {        /* side 0: a full bench of 15 */
        uint32_t p = rt_bench_match_player(engine, 0, (int32_t)s);
        wr32(g_mem, p + 0x69, 0x1000 + s);
        if (s >= 11) wr8(g_mem, p + 0x19, 0xff);
    }
    wr8(g_mem, rt_bench_match_player(engine, 0, 22) + 0x19, 4);                   /* came on, on the pitch */
    wr8(g_mem, rt_bench_match_player(engine, 0, 13) + 0x19, 0xfe);                /* came on, then off */
    wr32(g_mem, engine + 0x453a, rt_bench_match_player(engine, 0, 13));           /* (in the list, no minute) */
    wr8(g_mem, engine + 0x4592, 1);
    wr32(g_mem, engine + 0x8f7a, events);                                         /* slot 24 has an event */
    wr16(g_mem, events + 6, 2);
    wr8(g_mem, events + 0x720 + 5, 25), wr8(g_mem, events + 0x720 + 6, 1);        /* side 1, slot 25: not ours */
    wr8(g_mem, events + 0x720 + 14 + 5, 24), wr8(g_mem, events + 0x720 + 14 + 6, 0);
    static const uint8_t full[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13, 22, 24, 11, 12, 14, 15, 16, 17};
    static const uint8_t same[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    static const uint8_t short_bench[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 20, 27, 27, 27, 27, 27, 27, 27, 27};
    int failed = expect_order(engine, 0, full, "bench of 15", 0) || expect_order(engine, 1, same, "side without extra rows", 1);
    for (uint32_t s = 11; s < 26 && !failed; s++)
        if (s != 20) wr32(g_mem, rt_bench_match_player(engine, 0, (int32_t)s) + 0x69, 0);
    wr8(g_mem, engine + 0x4592, 0);
    if (!failed) failed = expect_order(engine, 0, short_bench, "one substitute in slot 20", 0);
    int cap = rt_bench_cap;
    rt_bench_cap = 9;                   /* a bench of 9: the identity, whatever the slots hold */
    if (!failed) failed = expect_order(engine, 0, same, "cap 9", 1);
    rt_bench_cap = cap;
    rt_free(engine);
    if (failed) return 1;
    printf("ok: record rows: starters, substitutes who came on, named with events, the rest; slot 27 past them; "
           "identity with a bench of 9\n");
    return 0;
}

static void put_event(uint32_t events, uint32_t k, uint16_t code, uint32_t side, uint32_t slot)
{
    wr16(g_mem, events + 0x720 + k * 14, code);
    wr8(g_mem, events + 0x720 + k * 14 + 5, (uint8_t)slot), wr8(g_mem, events + 0x720 + k * 14 + 6, (uint8_t)side);
    if (k + 1 > rd16(g_mem, events + 6)) wr16(g_mem, events + 6, (uint16_t)(k + 1));
}

static int expect_extension(uint32_t engine, const uint8_t (*want)[2], size_t n, const char *name)
{
    for (size_t k = 0; k < n; k++)
        if (rt_bench_record_event_row(engine, 0, want[k][0]) != want[k][1]) {
            fprintf(stderr, "FAIL: bench engine 15: %s: event row of slot %u is %u, expected %u\n", name, want[k][0],
                    rt_bench_record_event_row(engine, 0, want[k][0]), want[k][1]);
            return 1;
        }
    return 0;
}

/* More than 9 came on (docs/research/2026-11-27-more-than-9-substitutions.md): the last on the bench give up rows
 * 11..19, those without a logged event first; a substitution (0x1f5b) is in the commentary list but not in the log.
 * Rows 11..19 keep bench order. Past row 19 the extension rows hold the rest who came on, then the unused ones, and
 * an event of one of them gets row 20 + its index there. The came-on list has 11 entries a side; later ones go to
 * the old bank region. */
static int check_many_came_on(void)
{
    uint32_t engine = new_engine(), events = win_static_alloc(0x720 + 14 * 32);
    for (uint32_t side = 0; side < 2; side++)
        for (uint32_t s = 0; s < 28; s++) {
            uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)s);
            wr8(g_mem, p + 0x19, s < 11 ? (uint8_t)s : 0xfb);
            wr8(g_mem, p + 0x1f, 0xff);
            wr32(g_mem, p + 0x69, side == 0 && s < 26 ? 0x2000 + s : 0);
        }
    for (uint32_t s = 11; s < 26; s++) {                   /* side 0: 11..16 came on and went off, 17..22 on the pitch */
        uint32_t p = rt_bench_match_player(engine, 0, (int32_t)s);
        wr8(g_mem, p + 0x19, s <= 16 ? 0xfc : s <= 22 ? (uint8_t)(s - 16) : 0xff);
        wr8(g_mem, p + 0x1f, s <= 22 ? (uint8_t)(40 + s) : 0xff);
    }
    wr32(g_mem, engine + 0x8f7a, events);
    wr16(g_mem, events + 6, 0);
    uint32_t k = 0;
    for (uint32_t s = 11; s <= 22; s++) put_event(events, k++, 0x1f5b, 0, s);   /* each came on: a substitution */
    put_event(events, k++, 0x1fcc, 0, 21);                 /* a goal of slot 21, a red card of slot 22 */
    put_event(events, k++, 0x1ff6, 0, 22);
    put_event(events, k++, 0x1f5b, 0, 24);                 /* commentary of slot 24 (unused), not logged */
    put_event(events, k++, 0x1fcc, 1, 20);                 /* side 1: not ours */
    static const uint8_t order[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 21, 22};
    static const uint8_t extension[][2] = {{18, 20}, {19, 21}, {20, 22}, {23, 23}, {24, 24}, {25, 25}};
    int failed = expect_order(engine, 0, order, "12 came on", 0)
              || expect_extension(engine, extension, sizeof extension / sizeof *extension, "12 came on");
    if (!failed && (rt_bench_record_event_row(engine, 0, 21) != 18 || rt_bench_record_event_row(engine, 0, 22) != 19 ||
                    rt_bench_record_event_row(engine, 0, 3) != 3 || rt_bench_record_event_row(engine, 0, 27) != 0xff ||
                    rt_bench_record_event_row(engine, 1, 5) != 5))
        failed = fail("event rows of rows 0..19 must be those of rt_bench_record_row");
    /* Every one who came on scored: the last three on the bench go to the extension rows. */
    for (uint32_t s = 11; s <= 22; s++) put_event(events, k++, s & 1 ? 0x2013 : 0x1f56, 0, s);
    static const uint8_t all_order[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    static const uint8_t all_extension[][2] = {{20, 20}, {21, 21}, {22, 22}, {23, 23}, {24, 24}, {25, 25}};
    if (!failed) failed = expect_order(engine, 0, all_order, "12 came on, all with events", 0)
                       || expect_extension(engine, all_extension, 6, "12 came on, all with events");
    /* 8 came on (11, 13, 17..22): the bench of 15's order (came on, named with any event, the rest). */
    for (uint32_t s = 11; s <= 16; s++)
        if (s != 11 && s != 13) {
            uint32_t p = rt_bench_match_player(engine, 0, (int32_t)s);
            wr8(g_mem, p + 0x19, 0xff), wr8(g_mem, p + 0x1f, 0xff);
        }
    put_event(events, k++, 0x1fcc, 0, 25);                 /* never came on (no logged event in a real match) */
    static const uint8_t eight_order[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 17, 18, 19, 20, 21, 22, 12};
    if (!failed) failed = expect_order(engine, 0, eight_order, "8 came on", 0);
    uint8_t on[BENCH_ENGINE_ROWS];
    if (!failed && rt_bench_came_on_rows(engine, 0, on) != 8) failed = fail("8 came on in side 0");
    /* The came-on list: entries 0..10 of a side at +0x453a + (side*11 + k)*4, from the 12th in the old bank region. */
    if (!failed && (rt_bench_came_on_at(engine, 11, 11 + 10) != engine + 0x453a + 21 * 4 ||
                    rt_bench_came_on_at(engine, 0, 11) != engine + 0x4796 + 11 * 4 ||
                    rt_bench_came_on_at(engine, 11, 11 + 14) != engine + 0x4796 + (16 + 14) * 4))
        failed = fail("came-on list entries");
    rt_bench_engine_on = 0;
    if (!failed && rt_bench_came_on_at(engine, 11, 11 + 11) != engine + 0x453a + 22 * 4)
        failed = fail("came-on list with the layout off");
    rt_bench_engine_on = 1;
    rt_free(engine);
    if (failed) return 1;
    printf("ok: 12 came on: rows 11..19 for those with logged events first, in bench order, extension rows 20.. with "
           "event rows 20 + index; 8 came on: the bench of 15's order; came-on list past 11 a side\n");
    return 0;
}

static int check_buffers(void)
{
    int cap = rt_bench_cap;
    rt_bench_cap = 9;
    int original = rt_bench_pick_flags(0x1230) == 0x1230 && rt_bench_subs_list_a(0x1240) == 0x1240 &&
                 rt_bench_subs_list_b(0x1250) == 0x1250;
    rt_bench_cap = cap;
    uint32_t f = rt_bench_pick_flags(0x1230), a = rt_bench_subs_list_a(0x1240), b = rt_bench_subs_list_b(0x1250);
    memset(g_mem + f, 0x55, 28);
    rt_bench_pick_flags_clear();
    int cleared = 1;
    for (int k = 0; k < 28; k++) cleared &= rd8(g_mem, f + k) == 0;
    if (!original || f == 0x1230 || a == 0x1240 || b == 0x1250 || a == b || !cleared ||
        (a < b ? b - a : a - b) < 28 * 4)
        return fail("pick_team / make_substitutions buffers");
    printf("ok: pick_team and make_substitutions use their stack arrays with a bench of 9 and 32-entry buffers above\n");
    return 0;
}

int bench_engine15_self_test(void)
{
    int e = rt_bench_engine_on, cap = rt_bench_cap;
    rt_bench_engine_on = 0, rt_bench_cap = 9;
    int failed = check_twenty("layout off");
    rt_bench_engine_on = 1;
    if (!failed) failed = check_twenty("engine layout, cap 9");
    rt_bench_cap = 15;
    if (!failed) failed = check_twenty_six() || check_record_rows() || check_many_came_on() || check_buffers();
    rt_bench_engine_on = e, rt_bench_cap = cap;
    if (failed) return 1;
    printf("bench engine 15: PASS\n");
    return 0;
}

/* ---- loaded world: init_match with a fixture naming 15 ---- */

static int real_player(uint32_t club, uint32_t player)
{
    return player && rd32(g_mem, player + 0x61) && rd32(g_mem, player) < rd32(g_mem, STAFF_COUNT) &&
           rd32(g_mem, player + 0x39) == club;
}

static uint32_t squad_players(uint32_t club)
{
    uint32_t n = 0;
    for (uint32_t slot = 0; slot < 50; slot++) {
        uint32_t p = rd32(g_mem, club + 0xd7 + slot * 4);
        uint32_t fit[1] = {p};
        if (real_player(club, p) && (call_this(FITNESS, rd32(g_mem, 0xb63d28), 1, fit) & 0xff) != 2) n++;
    }
    return n;
}

static int is_human(uint32_t club)
{
    uint32_t args[5] = {club, 0, 1, 0, 0};
    return call_this(IS_HUMAN, 0, 5, args) != 0;
}

/* The human club's next fixture, from a tactics screen of the club (0x8a7988 copies it to +0xd92 and sets
 * +0xde1). */
static int next_fixture(uint32_t club, uint8_t fixture[0x4f])
{
    uint32_t size = rt_bench_tactics_bytes(), screen = rt_alloc(size);
    memset(g_mem + screen, 0, size);
    uint32_t args[6] = {club, 0, 0, 0, 0xffffffffu, 0};
    if (call_this(0x8a7440u, screen, 6, args) != screen || rt_unwinding) return 0;
    int found = rd32(g_mem, screen + 0xde1) == 1;
    memcpy(fixture, g_mem + screen + 0xd92, 0x4f);
    Cpu saved = cpu;
    cpu.ecx = screen;
    rt_callback(0x8a2ca0u, 0, NULL);
    cpu = saved;
    rt_free(screen);
    return found;
}

/* Fills the empty slots 0..25 of the club's records (teams 0 and 1) with fit players not yet selected. */
static uint32_t fill_selection(uint32_t club)
{
    uint32_t store = rd32(g_mem, BENCH_SELECTION_GLOBAL), filled = 0;
    for (uint32_t team = 0; team < 2; team++) {
        uint32_t key[2] = {club, team};
        if ((int32_t)call_this(RECORD_INDEX, store, 2, key) < 0) continue;
        uint32_t next = 0;
        for (uint32_t slot = 0; slot < BENCH_EXPANDED_PLAYERS; slot++) {
            uint32_t get[3] = {club, slot, team};
            if (call_this(GET_PLAYER, store, 3, get)) continue;
            for (; next < 50; next++) {
                uint32_t p = rd32(g_mem, club + 0xd7 + next * 4), fit[1] = {p}, find[3] = {club, p, team};
                if (!real_player(club, p) || (call_this(FITNESS, rd32(g_mem, 0xb63d28), 1, fit) & 0xff) == 2 ||
                    (call_this(FIND_PLAYER, store, 3, find) & 0xff) != 255) continue;
                uint32_t set[4] = {club, slot, p, team};
                if (call_this(SET_PLAYER, store, 4, set) == 1) filled++;
                next++;
                break;
            }
        }
    }
    return filled;
}

static uint32_t rows_with_staff(uint32_t engine, uint32_t side, uint32_t from, uint32_t to)
{
    uint32_t n = 0;
    for (uint32_t r = from; r < to; r++) n += rd32(g_mem, rt_bench_match_player(engine, (int32_t)side, (int32_t)r) + 0x69) != 0;
    return n;
}

/* One init_match of the fixture copy with the bench cap given; the named substitutes the engine keeps, and
 * rows 11..19 and 20..25 with staff of each side. */
static int one_match(const uint8_t fixture[0x4f], int cap, uint32_t *named, uint32_t low[2], uint32_t high[2])
{
    rt_bench_cap = cap;
    uint32_t copy = rt_alloc(0x4f + 64), size = rt_bench_engine_bytes(), engine = rt_alloc(size + 64);
    memcpy(g_mem + copy, fixture, 0x4f);
    wr8(g_mem, copy + 0x4d, (rd8(g_mem, copy + 0x4d) & 0xf0u) | 15u);
    memset(g_mem + engine, 0, size);
    Cpu saved = cpu;
    cpu.ecx = engine;
    rt_callback(0x6b7e50u, 0, NULL);
    cpu = saved;
    uint32_t args[4] = {copy, 0, 0, 1};
    uint32_t ok = call_this(0x6b7f20u, engine, 4, args) & 0xff;
    if (rt_unwinding) return fail("init_match unwound");
    *named = rd8(g_mem, rd32(g_mem, engine + 0x4792) + 0x4d) & 0xfu;
    for (uint32_t side = 0; side < 2; side++) {
        low[side] = rows_with_staff(engine, side, 11, 20);
        high[side] = rows_with_staff(engine, side, 20, BENCH_EXPANDED_PLAYERS);
    }
    saved = cpu;
    cpu.ecx = engine;
    rt_callback(0x6b97a0u, 0, NULL);
    cpu = saved;
    fprintf(stderr, "recomp: bench engine 15: cap %d: init_match %u, named %u, rows 11..19 %u/%u, rows 20..25 %u/%u\n",
            cap, ok, *named, low[0], low[1], high[0], high[1]);
    return 0;
}

int bench_engine15_test_turn(void)
{
    static int state = -1;
    if (state < 0) {
        state = getenv("RECOMP_BENCH_ENGINE15_WORLD") != NULL;
    }
    if (!state) return 0;
    state = 0;
    if (!rt_bench_engine_on || !rt_bench_selection_on || rt_bench_cap != 15)
        return fail("run with RECOMP_TEST_BENCH_LAYOUT=engine,selection,cap=15") + 1;
    uint32_t clubs = rd32(g_mem, CLUBS), count = rd32(g_mem, CLUB_COUNT), human = 0, other = 0;
    uint8_t fixture[0x4f];
    for (uint32_t n = 0; n < count && !other; n++) {
        uint32_t club = clubs + n * 0x245;
        if (!is_human(club)) continue;
        int found = next_fixture(club, fixture);
        uint32_t home, away;
        memcpy(&home, fixture + 0x1c, 4), memcpy(&away, fixture + 0x20, 4);
        uint32_t opponent = home == club ? away : home;
        fprintf(stderr, "recomp: bench engine 15: human club %u: %u fit players, next fixture %d, opponent %u "
                "(%u fit players)\n", rd32(g_mem, club), squad_players(club), found,
                found && opponent ? rd32(g_mem, opponent) : 0, found && opponent ? squad_players(opponent) : 0);
        if (squad_players(club) < 26 || !found) continue;
        if (home != club && away != club) continue;
        if (!opponent || is_human(opponent) || squad_players(opponent) < 26) {
            /* A next opponent without a squad of its own (a club of a league that is not loaded; its squad is
             * made at the match, 0x90d2f0): the fixture copy plays a computer club with a squad instead. */
            opponent = 0;
            for (uint32_t m = 0; m < count && !opponent; m++) {
                uint32_t c = clubs + m * 0x245;
                if (c != club && !is_human(c) && squad_players(c) >= 30) opponent = c;
            }
            if (!opponent) continue;
            memcpy(fixture + (home == club ? 0x20 : 0x1c), &opponent, 4);
        }
        human = club, other = opponent;
    }
    if (!other) return fail("no human club with 26 fit players whose next opponent is a computer club with 26") + 1;
    uint32_t filled = fill_selection(human);       /* the computer club picks with pick_team 0x6dbc50 (0x6db8fe) */
    uint32_t home;
    memcpy(&home, fixture + 0x1c, 4);
    uint32_t hs = home == human ? 0 : 1;
    uint32_t named9, named15, low9[2], high9[2], low15[2], high15[2];
    if (one_match(fixture, 9, &named9, low9, high9) || one_match(fixture, 15, &named15, low15, high15)) return 2;
    rt_bench_cap = 15;
    fprintf(stderr, "recomp: bench engine 15: human club %u side %u, computer club %u, %u selection slots filled\n",
            rd32(g_mem, human), hs, rd32(g_mem, other), filled);
    if (named9 != 9 || high9[0] || high9[1]) return fail("with the cap at 9 the fixture must be cut to 9, rows 20..25 empty") + 1;
    if (named15 != 15) return fail("with the cap at 15 the fixture must keep 15 named substitutes") + 1;
    if (high15[hs] != 6) return fail("the human club does not fill rows 20..25") + 1;
    if (high15[1 - hs] != 6) return fail("the computer club does not fill rows 20..25") + 1;
    fprintf(stderr, "bench engine15: PASS (init_match, fixture naming 15: human and computer clubs fill rows 20..25; "
            "cap 9 cuts to 9)\n");
    return 1;
}
