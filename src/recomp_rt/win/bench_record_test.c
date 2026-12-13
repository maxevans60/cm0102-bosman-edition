/* The match record with more than 9 named substitutes (src/recomp_rt/win/bench_record.c,
 * tools/recomp/bench_record.py).
 *
 * RECOMP_BENCH_RECORD_TEST=1 (main.c, no world): an engine with 26 named players a side (15 substitutes, two of
 * side 0 came on, one unused substitute of side 0 has an event) and a 0xd7a-byte record whose rows 0..19 hold the
 * slots of rt_bench_record_slot (the rows of the C form of 0x72a7d6..0x72a9a3; in a world the switch
 * RECOMP_BENCH_RECORD_CHECK compares that form with each row the original writes). Then:
 * - the extension: every named player of both sides in a row 0..19 or an extension row, once, with the bytes of
 *   his slot; the walk of the patched readers (rt_bench_record_step from row 0, rt_bench_record_rows) and the
 *   lookup from row 0 (rt_bench_record_rows_at) see 26 rows; the event's slot has a row below 20;
 * - write and read: a slot keeps the rows, a copy of the record read from that slot gets them, a copy whose rows
 *   hold other staff does not;
 * - the save part: encode, a reset, decode, and the read gives the same rows; a damaged part is refused and
 *   leaves the slots as they were;
 * - the commentary: the slot of each named player gives the row
 *   that holds him after the fill, after a read of the slot and after a reload of the part (version 2); a version 1
 *   part gives the rows and no map (the slot itself); event rows 20.. give the extension rows;
 * - a bench of 9 and the layouts off: no extension rows, 20 rows. */
#include "win.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void rt_bench_record_fill_extension(uint32_t engine, uint32_t record);
uint32_t rt_bench_record_rows(uint32_t record, uint32_t side);
uint32_t rt_bench_record_rows_at(uint32_t row0);
uint32_t rt_bench_record_step(uint32_t record, uint32_t p);
uint32_t rt_bench_record_row_at(uint32_t record, uint32_t side, uint32_t row);
uint32_t rt_bench_ratings_rows(uint32_t record);
uint32_t rt_bench_ratings_passes(uint32_t record);
uint32_t rt_bench_record_part_size(void);
void rt_bench_record_part_encode(uint8_t *out);
int rt_bench_record_part_decode(const uint8_t *in, uint32_t n, uint32_t slots);
uint32_t rt_bench_record_live_count(void);
uint32_t rt_bench_record_stored_count(void);
void rt_bench_record_reset(void);
int rt_bench_record_test_row(uint8_t out[0x49], uint32_t engine, uint32_t side, uint32_t slot);
void rt_bench_record_test_write(uint32_t slot, uint32_t record);
void rt_bench_record_test_read(uint32_t slot, uint32_t out);

enum { ROW = 0x49, RECORD = 0xd7a, NAMED = 26 };

static int fail(const char *text)
{
    fprintf(stderr, "FAIL: bench record: %s\n", text);
    return 1;
}

static uint32_t staff_id(uint32_t side, uint32_t slot) { return 0x1000u + side * 100u + slot; }

static uint32_t row_addr(uint32_t record, uint32_t side, uint32_t row)
{
    return record + 0x190u + side * 0x625u + row * ROW;
}

/* An engine whose 26 slots a side hold staff, with distinct bytes in each match player. */
static uint32_t make_engine(void)
{
    uint32_t size = rt_bench_engine_bytes(), engine = rt_alloc(size), events = rt_alloc(0x720 + 14 * 4);
    memset(g_mem + engine, 0, size);
    memset(g_mem + events, 0, 0x720 + 14 * 4);
    for (uint32_t side = 0; side < 2; side++)
        for (uint32_t s = 0; s < BENCH_ENGINE_ROWS; s++) {
            uint32_t p = rt_bench_match_player(engine, (int32_t)side, (int32_t)s);
            for (uint32_t k = 1; k < 0x69; k++) wr8(g_mem, p + k, (uint8_t)(side * 61 + s * 7 + k));
            float cond = 8000.0f + (float)(s * 37), other = 1234.5f + (float)s;
            memcpy(g_mem + p + 0x4d, &cond, 4);
            memcpy(g_mem + p + 0x51, &other, 4);
            wr8(g_mem, p + 0x19, s < 11 ? (uint8_t)s : s < NAMED ? 0xff : 0xfb);
            if (s >= 11) wr8(g_mem, p + 0x1f, s == 13 || s == 22 ? (uint8_t)(40 + s) : 0xff);   /* minute came on */
            wr32(g_mem, p + 0x69, 0);
            wr32(g_mem, p + 0x6d, 0);
            if (s >= NAMED) continue;
            uint32_t staff = rt_alloc(0x20), player = rt_alloc(0x10);
            memset(g_mem + staff, 0, 0x20);
            wr32(g_mem, staff, staff_id(side, s));
            wr32(g_mem, staff + 0x10, 0x07d10000u + s);             /* a date */
            wr32(g_mem, staff + 0x14, 1);
            wr32(g_mem, player, 0x5000u + side * 100u + s);
            wr32(g_mem, p + 0x69, staff);
            wr32(g_mem, p + 0x6d, player);
        }
    wr8(g_mem, rt_bench_match_player(engine, 0, 22) + 0x19, 4);    /* came on, on the pitch */
    wr8(g_mem, rt_bench_match_player(engine, 0, 13) + 0x19, 0xfe); /* came on, then off */
    wr32(g_mem, engine + 0x453a, rt_bench_match_player(engine, 0, 13));
    wr8(g_mem, engine + 0x4592, 1);
    wr32(g_mem, engine + 0x8f7a, events);                          /* slot 24 of side 0 has an event */
    wr16(g_mem, events + 6, 1);
    wr8(g_mem, events + 0x720 + 5, 24), wr8(g_mem, events + 0x720 + 6, 0);
    return engine;
}

/* Rows 0..19 as fill_match_record writes them (the C form of its row). */
static uint32_t make_record(uint32_t engine)
{
    uint32_t record = rt_alloc(RECORD);
    memset(g_mem + record, 0, RECORD);
    wr32(g_mem, record, 1), wr32(g_mem, record + 4, 2);
    for (uint32_t side = 0; side < 2; side++)
        for (uint32_t row = 0; row < 20; row++) {
            uint32_t slot = rt_bench_record_slot(engine, side, row);
            uint8_t bytes[ROW];
            memset(bytes, 0, ROW);
            wr32(g_mem, row_addr(record, side, row), UINT32_MAX);
            if (slot < BENCH_ENGINE_ROWS && rt_bench_record_test_row(bytes, engine, side, slot))
                memcpy(g_mem + row_addr(record, side, row), bytes, ROW);
        }
    return record;
}

/* Every named player of each side once in the rows that the patched readers walk. */
static int check_rows(uint32_t engine, uint32_t record, const char *name)
{
    for (uint32_t side = 0; side < 2; side++) {
        uint32_t rows = rt_bench_record_rows(record, side), seen[NAMED] = {0}, walked = 0;
        if (rows != NAMED) {
            fprintf(stderr, "FAIL: bench record: %s: side %u has %u rows, expected 26\n", name, side, rows);
            return 1;
        }
        if (rt_bench_record_rows_at(row_addr(record, side, 0)) != NAMED) return fail("rows_at from row 0");
        uint32_t p = row_addr(record, side, 0) + 0x32;            /* a field pointer, as 0x4ca6d0 walks +0x32 */
        for (uint32_t row = 0; row < rows; row++, p = rt_bench_record_step(record, p)) {
            uint32_t at = rt_bench_record_row_at(record, side, row);
            if (p != at + 0x32) return fail("the step does not reach the next row");
            uint32_t id = rd32(g_mem, at);
            if (id - staff_id(side, 0) >= NAMED) return fail("a row without a named player");
            uint32_t slot = id - staff_id(side, 0);
            if (seen[slot]++) return fail("a named player in two rows");
            uint8_t want[ROW];
            rt_bench_record_test_row(want, engine, side, slot);
            if (memcmp(want, g_mem + at, ROW - 1)) return fail("a row does not hold the bytes of its slot");
            walked++;
        }
        if (walked != NAMED) return fail("not every named player has a row");
    }
    if (rt_bench_record_row(engine, 0, 24) >= 20) return fail("the substitute with an event has no row below 20");
    if (rd32(g_mem, row_addr(record, 0, rt_bench_record_row(engine, 0, 24))) != staff_id(0, 24))
        return fail("the event's row does not hold its player");
    for (uint32_t s = 11; s < NAMED; s++) {
        uint32_t row = rt_bench_record_row(engine, 0, s);
        if (row != 0xff && rd32(g_mem, row_addr(record, 0, row)) != staff_id(0, s))
            return fail("an event row byte maps to another player");
    }
    if (rt_bench_ratings_rows(record) != NAMED || rt_bench_ratings_passes(record) != 4)
        return fail("the Player Ratings view does not get 26 rows in 4 passes");
    return 0;
}

static uint32_t zeroed(uint32_t bytes)
{
    uint32_t at = rt_alloc(bytes);
    memset(g_mem + at, 0, bytes);
    return at;
}

static uint32_t scout_match(uint32_t search, uint32_t fixture, uint32_t record, uint32_t reports)
{
    memset(g_mem + search + 0x1a5, 0, 8); /* 0x7b5f73 advances this search's next date. */
    Cpu saved = cpu;
    uint32_t args[] = {fixture, record, reports};
    cpu.ecx = search;
    uint32_t result = rt_callback(0x7b5be0, 3, args);
    cpu = saved;
    return result;
}

/* PLAYER_SEARCH::scout_match checks due requests at 0x7b5ecc. The following report pass is
 * isolated from world data by the staff-count check at 0x7b5fd5. */
static int check_scout(uint32_t record)
{
    uint32_t target_row = rt_bench_record_row_at(record, 1, 25);
    uint32_t target = rd32(g_mem, target_row);
    if (target != staff_id(1, 25)) return fail("the scout target is missing from away row 26");
    wr8(g_mem, target_row + 0x32, 0xff); /* an unused substitute */
    uint32_t staff = zeroed((target + 1) * 0x6e);
    uint32_t search = zeroed(0x1b4), fixture = zeroed(0x4f), reports = zeroed(0xe);
    uint32_t manager = zeroed(0x68), request = zeroed(0x11);
    uint32_t home = zeroed(0x57), away = zeroed(0x57), nation = zeroed(4);
    wr32(g_mem, 0xae23bc, staff);
    wr32(g_mem, 0xae2364, 0);
    wr32(g_mem, 0xb74448, manager);
    wr16(g_mem, 0xae2c90, 100);
    wr16(g_mem, 0xae2c92, 2001);
    wr32(g_mem, staff + 0x39, home);
    wr32(g_mem, staff + 0x69, 1);
    wr32(g_mem, staff + target * 0x6e, target);
    wr32(g_mem, staff + target * 0x6e + 0x39, away);
    wr32(g_mem, home, 1);
    wr32(g_mem, away, 2);
    wr32(g_mem, nation, 1);
    wr32(g_mem, home + 0x53, nation);
    wr32(g_mem, fixture, 42);
    wr32(g_mem, fixture + 0x1c, home);
    wr32(g_mem, fixture + 0x20, away);
    wr8(g_mem, search + 0xa, 4);
    wr32(g_mem, search + 0x18c, 1);
    wr32(g_mem, search + 0x190, UINT32_MAX);
    wr8(g_mem, search + 0x194, 0xff);
    wr32(g_mem, search + 0x195, UINT32_MAX);
    wr16(g_mem, search + 0x1af, 2000);
    wr32(g_mem, manager + 0x5c, request);
    wr32(g_mem, manager + 0x64, 1);
    wr32(g_mem, request, 1);
    wr32(g_mem, request + 4, target);
    wr16(g_mem, request + 0xa, 2000);

    if (scout_match(search, fixture, record, reports) != 1) return fail("due scout request missed away row 26");
    wr16(g_mem, request + 0xa, 2002);
    if (scout_match(search, fixture, record, reports)) return fail("future scout request selected a match");
    wr16(g_mem, request + 0xa, 2000);
    uint32_t copy = rt_alloc(RECORD);
    memcpy(g_mem + copy, g_mem + record, RECORD);
    if (scout_match(search, fixture, copy, reports)) return fail("scout found a target absent from the record");
    memcpy(g_mem + row_addr(copy, 1, 19), g_mem + target_row, ROW);
    if (scout_match(search, fixture, copy, reports) != 1) return fail("due scout request missed original row 20");
    printf("ok: scout fixture selection includes a due request for away row 26\n");
    return 0;
}


/* The commentary's slot of each named player gives the row that
 * holds him (a filled record), and an event row of 20 or more gives his extension row. */
static int check_events(uint32_t record)
{
    for (uint32_t side = 0; side < 2; side++) {
        for (uint32_t s = 0; s < NAMED; s++) {
            uint32_t row = rt_bench_record_slot_row(record, side, s, "test");
            if (rd32(g_mem, rt_bench_record_row_at(record, side, row)) != staff_id(side, s))
                return fail("a commentary slot gives the row of another player");
        }
        for (uint32_t row = 20; row < NAMED; row++)
            if (rt_bench_record_event_base(record, side, row, "test") + 0x190u != rt_bench_record_row_at(record, side, row))
                return fail("an event row of 20 or more does not give its extension row");
    }
    if (rt_bench_record_slot_row(record, 0, 24, "test") >= 20) return fail("the slot with an event is not below row 20");
    return 0;
}

static int run(void)
{
    rt_bench_record_reset();
    uint32_t engine = make_engine(), record = make_record(engine);
    rt_bench_record_fill_extension(engine, record);
    if (check_rows(engine, record, "fill")) return 1;
    printf("ok: 26 named a side: rows 0..19 and 6 extension rows hold each once, the walk and the lookup see 26, "
           "the event's slot has a row\n");
    if (check_events(record)) return 1;
    printf("ok: the commentary's slots give the rows of their players, event rows 20.. the extension rows\n");

    /* write to slot 7, a copy read from it */
    rt_bench_record_test_write(7, record);
    uint32_t copy = rt_alloc(RECORD);
    memcpy(g_mem + copy, g_mem + record, RECORD);
    rt_bench_record_test_read(7, copy);
    if (check_rows(engine, copy, "read")) return 1;
    if (check_events(copy)) return 1;                    /* the slot keeps the map of the fill */
    rt_bench_record_test_read(8, copy);
    if (rt_bench_record_rows(copy, 0) != 20) return fail("a read of a slot without rows keeps the rows");
    rt_bench_record_test_read(7, copy);
    wr32(g_mem, row_addr(copy, 1, 3), 0x777);                          /* other staff: another match */
    if (rt_bench_record_rows(copy, 0) != 20) return fail("a record that changed keeps its rows");
    wr32(g_mem, row_addr(copy, 1, 3), rd32(g_mem, row_addr(record, 1, 3)));
    rt_bench_record_test_read(7, copy);
    if (rt_bench_record_rows(copy, 1) != NAMED) return fail("the read again");
    wr32(g_mem, row_addr(copy, 0, 5), 0x778);
    rt_bench_record_test_read(7, copy);                                  /* the check of the slot fails */
    if (rt_bench_record_rows(copy, 0) != 20) return fail("a read whose rows hold other staff gets the rows");
    wr32(g_mem, row_addr(copy, 0, 5), rd32(g_mem, row_addr(record, 0, 5)));
    printf("ok: write and read: the slot keeps the rows, a copy read from it gets them, other staff does not\n");

    /* the save part */
    uint32_t size = rt_bench_record_part_size();
    uint8_t *part = malloc(size);
    rt_bench_record_part_encode(part);
    if (size != 12 + 12 + 12 * ROW + 56 || rt_bench_record_stored_count() != 1) return fail("the part size");
    if (rt_bench_record_part_decode(part, size - 1, 100) != -1) return fail("a short part is taken");
    part[4] ^= 0x40;
    if (rt_bench_record_part_decode(part, size, 100) != -1) return fail("a damaged length is taken");
    part[4] ^= 0x40;
    if (rt_bench_record_stored_count() != 1) return fail("a damaged part changed the slots");
    rt_bench_record_reset();
    if (rt_bench_record_stored_count() || rt_bench_record_live_count()) return fail("reset");
    if (rt_bench_record_part_decode(part, size, 7) != 0) return fail("a slot past the count is taken");
    if (rt_bench_record_part_decode(part, size, 100) != 1) return fail("the part is not taken");
    rt_bench_record_test_read(7, copy);
    if (check_rows(engine, copy, "reload")) return 1;
    if (check_events(copy)) return 1;                    /* version 2: the map comes back with the rows */
    {   /* a version 1 part (no maps, as the bench-of-15 builds write it) gives the rows and no map */
        uint8_t *v1 = malloc(size - 56);
        memcpy(v1, part, size - 56);
        v1[0] = 1, v1[4] = (uint8_t)(size - 56), v1[5] = (uint8_t)((size - 56) >> 8);
        if (rt_bench_record_part_decode(v1, size - 56, 100) != 1) return fail("a version 1 part is not taken");
        rt_bench_record_test_read(7, copy);
        if (check_rows(engine, copy, "version 1")) return 1;
        for (uint32_t s = 0; s < NAMED; s++)
            if (rt_bench_record_slot_row(copy, 0, s, "test") != s) return fail("a version 1 part maps a slot");
        v1[0] = 2;                                       /* version 2 that ends after the entries */
        if (rt_bench_record_part_decode(v1, size - 56, 100) != -1) return fail("a version 2 part without its maps");
        free(v1);
        if (rt_bench_record_part_decode(part, size, 100) != 1) return fail("the part again");
        rt_bench_record_test_read(7, copy);
    }
    uint8_t *again = malloc(size);
    rt_bench_record_part_encode(again);
    int same = !memcmp(part, again, size);
    free(again);
    free(part);
    if (!same) return fail("the part written after the reload differs");
    printf("ok: the save part: %u bytes, a reload gives the same rows, slot maps and part; a version 1 part the rows; "
           "damaged parts are refused\n",
           size);

    /* bench of 9, layouts off */
    int cap = rt_bench_cap;
    rt_bench_cap = 9;
    rt_bench_record_fill_extension(engine, record);
    if (rt_bench_record_rows(record, 0) != 20 || rt_bench_record_rows(record, 1) != 20 ||
        rt_bench_ratings_passes(record) != 2)
        return fail("a bench of 9 has extension rows");
    if (rt_bench_record_slot_row(record, 0, 15, "test") != 15) return fail("a bench of 9 maps a commentary slot");
    if (rt_bench_record_step(record, row_addr(record, 0, 19)) != row_addr(record, 0, 20))
        return fail("the step past row 19 with a bench of 9");
    rt_bench_cap = cap;
    rt_bench_engine_on = 0;
    rt_bench_record_fill_extension(engine, record);
    rt_bench_engine_on = 1;
    if (rt_bench_record_rows(record, 0) != 20) return fail("the layouts off have extension rows");
    printf("ok: a bench of 9 and the layouts off: 20 rows\n");
    rt_bench_cap = 15;
    rt_bench_record_fill_extension(engine, record);
    if (check_scout(record)) return 1;
    rt_bench_record_reset();
    return 0;
}

int bench_record_self_test(void)
{
    int e = rt_bench_engine_on, cap = rt_bench_cap;
    rt_bench_engine_on = 1, rt_bench_cap = 15;
    int failed = run();
    rt_bench_engine_on = e, rt_bench_cap = cap;
    if (failed) return 1;
    printf("bench record: PASS\n");
    return 0;
}
