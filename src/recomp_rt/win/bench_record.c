/* The match record with more than 9 named substitutes (bench of 15, docs/specs/2026-12-13-bench-15-spec.md,
 * "Match record"). The record of Match_Stats keeps its 0xd7a bytes and the file match_stats_matches.tmp keeps
 * its format: two team blocks of 0x625 bytes at +0x11f and +0x744, each a 0x71-byte header and 20 rows of
 * 0x49 bytes (0x453be0, 0x453c30 `push 0x14` at 0x453c3d). fill_match_record 0x729ff0 shows 20 of the 26 engine
 * slots (bench_engine.c, rt_bench_record_slot): the starters, the substitutes who came on, then unused named
 * substitutes. The named substitutes past row 19 (at most 6 a side: with more than 9 substitutions the
 * substitutes who came on beyond the 9th first, then the unused ones) get extension rows here, in the
 * same 0x49-byte form, in a block of the zone that the patched readers (tools/recomp/bench_record.py) walk
 * into after row 19. Nothing here runs while no record has extension rows: a game with the layouts off or
 * with 9 or fewer named substitutes plays, shows and saves as before.
 *
 * Read in the original (clean 3.9.68 cm0102.exe):
 * - fill_match_record 0x729ff0, thiscall (engine, record, skip_gate), ret 0xc, 1 when filled. Per side
 *   (0x72a4dd..0x72a9c1): club = [0xae23b4] + record[side*4] * 0x245 (0x72a516, 0x72a53d); squad numbers when
 *   fixture +0x40/+0x41 is set and SQUAD_MANAGER::club_uses_squad_numbers 0x85add0 ([0xdd7ef0], club, 0) says
 *   so (0x72a56c..0x72a587). The row of a match player (+0x69 the staff, row = esi - 0x1c, 0x72a7d6..0x72a9a3):
 *   fill_row below, field by field. +0x48 is never written.
 * - record_match 0x7293f0: fill (0x7294b6), then write_match_record 0x729820 (fixture, record, events) unless
 *   the match is excluded (0x7294cb). The write takes slot fixture+8, or the bucket cursor (0x729a5e..0x729afa)
 *   and stores it in fixture+8 (0x729ac4); the record goes to slot * 0xd7a (0x729b0a). Slots are reused.
 * - read_match_record 0x729600 (slot, out), ret 8: the 0xd7a bytes of a slot. Callers: the squad tab 0x456900
 *   (into the global record 0xad9db8, 0x459c8c), the match details screen 0x71b4a0 (a heap record, 0x71b824),
 *   the tactics screen 0x8a7440, 0x5a69b0, 0x6ab670, 0x769c70, 0x7d60c0.
 * - The consumers of a match just played get the record that fill_match_record wrote, not a file copy:
 *   match_day_apply_match_result 0x6b5f00 passes MATCH_DAY_ENTRY+0x5f (0x6b5fa0, the 0xd7a block of 0x6b5df3)
 *   to 0x6b6cc0, 0x4ca6d0, 0x55ca00, 0x76b600, 0x62c080, the competition (vtable +4, 0x6b60ad, the cup final
 *   squads 0x86a800/0x86b0b0/0x86b710), 0x7c0d70, 0x8c39f0, ...; SimulatedStats::play_daily_matches 0x84be20
 *   fills the global record 0xdd7168 (0x84c40a) for 0x7c0d70, 0x4ca6d0, 0x4134c0 and 0x8c39f0.
 * - Match_Stats::Match_Stats 0x729000 (archive or 0, count) loads through Match_Stats::load 0x72aa80 (0x729145)
 *   or makes a new file; Match_Stats::save 0x72adf0 (archive) writes match_stats.dat with zopen 0x9326e0
 *   (archive, name, 1, 0x16, 4) (0x72ae6f..0x72ae7b); ~Match_Stats 0x7293c0 (free_game 0x83026a).
 *
 * So extension rows exist in two places. Live: keyed by the address of a record in memory, set by each fill and
 * each read, and checked against the 40 staff IDs of the record's rows (a block at that address that holds
 * another record has other IDs and drops the rows). Stored: keyed by the slot of match_stats_matches.tmp, set
 * (or cleared) by each write, with a check of the same IDs, given to the record of each read of that slot.
 *
 * The save part bosman_match_rows.dat, version 2, little endian, written after match_stats.dat only when some
 * slot has extension rows (a save without them is byte for byte the same):
 *   +0  u32 format version (2)
 *   +4  u32 length of the part in bytes
 *   +8  u32 entries
 *   +12 each entry: u32 slot, u32 check (FNV-1a of the 40 row staff IDs), u8 rows of side 0, u8 rows of side 1,
 *       u16 0, then the rows (0x49 bytes each), side 0 first
 *   then (version 2) for each entry in the same order its slot map: 28 bytes a side, side 0 first, the record row
 *       of each engine slot (20.. an extension row, 0xff none or not known), for the events stored with the match
 *       (the commentary names slots)
 * A later version only adds fields after these: a version 1 reader (the bench-of-15 builds) walks the entries and
 * does not look past them, so it takes the rows of a version 2 part and leaves the maps. The original never opens
 * the part (the load extracts only parts that end in .tmp, 0x82acbc); a build without it loads the save and shows
 * 20 rows. */
#include "win.h"
#include "../host.h"
#include "bench_part.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    EXTRA = BENCH_EXTENSION_ROWS,                      /* 6 rows a side */
    ROWS = BENCH_ORIGINAL_PLAYERS,
    ROW = 0x49,
    BLOCK = 0x625,
    ROW0 = 0x190,                                           /* 0x11f + 0x71: row 0 of side 0 */
    RECORD_BYTES = 0xd7a,
    SIDE_EXT = EXTRA * ROW,
    EXT_BYTES = 2 * SIDE_EXT,
    IDS = 2 * ROWS,
    LIVE_MAX = 4096,
    MAP_SLOTS = 28,                                         /* engine slots a side in the slot map (the part's form) */
    MAP_BYTES = 2 * MAP_SLOTS
};
_Static_assert(BENCH_ENGINE_ROWS <= MAP_SLOTS, "the slot map holds every engine slot");
_Static_assert(ROW0 + ROWS * ROW == 0x11f + BLOCK && 0x744 + BLOCK + 13 + 4 == RECORD_BYTES,
               "match record geometry: two blocks, the event log place +0xd69 (0x729921), the weather +0xd76 (0x72a200)");

#define CLUBS 0x00ae23b4u
#define SQUADS 0x00dd7ef0u            /* SQUAD_MANAGER */
#define USES_NUMBERS 0x0085add0u      /* thiscall (club, 0) */
#define GET_NUMBER 0x0085a760u        /* thiscall (staff, club): the number in al */
#define ALLOCATE_NUMBER 0x0085a470u   /* thiscall (club, staff) */
#define NO_DATE 0x00b6b7b8u           /* the date of a row without staff (0x72a89e) */
#define ZOPEN 0x009326e0u
#define ZWRITE 0x00932e10u
#define ZCLOSE 0x00932b00u
#define PART_NAME "bosman_match_rows.dat"
#define PART_VERSION 2u
#define ENTRY_HEAD 12u

extern int rt_heap_zone_once;      /* heap.c: the next allocation goes to the zone */

static int log_on(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_BENCH_RECORD_LOG") != NULL;
    return on;
}

static int check_on(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_BENCH_RECORD_CHECK") != NULL;
    return on;
}

static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

/* ---- the 40 row staff IDs of a record ---- */

static void ids_of(uint32_t record, uint32_t ids[IDS])
{
    for (uint32_t s = 0; s < 2; s++)
        for (uint32_t r = 0; r < ROWS; r++) ids[s * ROWS + r] = rd32(g_mem, record + ROW0 + s * BLOCK + r * ROW);
}

static uint32_t ids_check(const uint32_t ids[IDS])
{
    uint32_t h = 2166136261u;
    for (int k = 0; k < IDS; k++)
        for (int b = 0; b < 4; b++) h = (h ^ ((ids[k] >> (8 * b)) & 0xffu)) * 16777619u;
    return h;
}

/* ---- live records ---- */

/* The slot map of a record: the commentary names an engine slot (0x6d7b00 and 0x6d8d10, the live match and the events
 * stored with a match; bench_record.py), and the record shows the slots in record_order (bench_engine.c). */
typedef struct {
    uint8_t row[2][MAP_SLOTS];      /* the record row of each engine slot (20.. extension rows), 0xff none */
    uint32_t staff[2][MAP_SLOTS];   /* the staff ID in the slot at the fill, for the log; -1 unknown (a load) */
} SlotMap;

typedef struct {
    uint32_t record, ext;      /* the record and its extension block (g_mem, EXT_BYTES) */
    uint32_t seq;              /* the order of the entries' last fill or read */
    uint8_t n[2];
    uint8_t mapped;            /* map holds the engine's slots (a fill, or a read of a slot that kept them) */
    SlotMap map;
    uint32_t ids[IDS];
} Live;

/* Sorted by record address (a lookup is a binary search: the readers ask for every record, most have no rows). */
static Live *live;
static uint32_t live_n, live_cap, live_seq, mru = UINT32_MAX;
static uint32_t *spare, spare_n, spare_cap;
static uint32_t empty_row;

static uint32_t new_block(void)
{
    if (spare_n) return spare[--spare_n];
    rt_heap_zone_once = 1;
    uint32_t at = rt_alloc(EXT_BYTES);
    rt_heap_zone_once = 0;
    if (!at) rt_fatal("bench record: no memory for extension rows");
    return at;
}

static void give_back(uint32_t block)
{
    if (spare_n == spare_cap) {
        spare_cap = spare_cap ? 2 * spare_cap : 64;
        spare = realloc(spare, spare_cap * sizeof *spare);
        if (!spare) rt_fatal("bench record: no memory");
    }
    spare[spare_n++] = block;
}

static void live_remove(uint32_t i)
{
    give_back(live[i].ext);
    memmove(live + i, live + i + 1, (live_n - i - 1) * sizeof *live);
    live_n--;
    mru = UINT32_MAX;
}

static int live_valid(const Live *l)
{
    for (uint32_t s = 0; s < 2; s++)
        for (uint32_t r = 0; r < ROWS; r++)
            if (rd32(g_mem, l->record + ROW0 + s * BLOCK + r * ROW) != l->ids[s * ROWS + r]) return 0;
    return 1;
}

/* The first index whose record is not below record. */
static uint32_t live_at(uint32_t record)
{
    uint32_t lo = 0, hi = live_n;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (live[mid].record < record) lo = mid + 1; else hi = mid;
    }
    return lo;
}

/* The live entry of the record, or NULL; an entry whose record changed under it goes. */
static Live *live_find(uint32_t record)
{
    if (!live_n || !record) return NULL;
    uint32_t i = mru < live_n && live[mru].record == record ? mru : live_at(record);
    if (i >= live_n || live[i].record != record) return NULL;
    if (!live_valid(&live[i])) {
        live_remove(i);
        return NULL;
    }
    mru = i;
    return &live[i];
}

static void live_drop(uint32_t record)
{
    uint32_t i = live_at(record);
    if (i < live_n && live[i].record == record) live_remove(i);
}

/* A full table: the entries of records that changed go, then the oldest half (records of matches long done:
 * a match day fills and reads far fewer records than LIVE_MAX before its consumers run). */
static void live_prune(void)
{
    for (uint32_t k = live_n; k-- > 0;)
        if (!live_valid(&live[k])) live_remove(k);
    if (live_n < LIVE_MAX / 2) return;
    uint32_t *seqs = malloc(live_n * sizeof *seqs);
    if (!seqs) rt_fatal("bench record: no memory");
    for (uint32_t k = 0; k < live_n; k++) seqs[k] = live[k].seq;
    uint32_t cut = 0;              /* the median seq: entries below it go */
    for (uint32_t bit = 1u << 31; bit; bit >>= 1) {
        uint32_t below = 0;
        for (uint32_t k = 0; k < live_n; k++) below += seqs[k] < (cut | bit);
        if (below <= live_n / 2) cut |= bit;
    }
    free(seqs);
    for (uint32_t k = live_n; k-- > 0;)
        if (live[k].seq < cut) live_remove(k);
}

static void live_put(uint32_t record, const uint8_t n[2], const uint8_t rows[2][EXTRA][ROW], const SlotMap *map)
{
    uint32_t i = live_at(record);
    if (i >= live_n || live[i].record != record) {
        if (live_n >= LIVE_MAX) {
            live_prune();
            i = live_at(record);
        }
        if (live_n == live_cap) {
            live_cap = live_cap ? 2 * live_cap : 64;
            live = realloc(live, live_cap * sizeof *live);
            if (!live) rt_fatal("bench record: no memory");
        }
        memmove(live + i + 1, live + i, (live_n - i) * sizeof *live);
        live_n++;
        live[i].record = record;
        live[i].ext = new_block();
    }
    Live *l = &live[i];
    l->seq = ++live_seq;
    memset(g_mem + l->ext, 0, EXT_BYTES);
    for (uint32_t s = 0; s < 2; s++) {
        l->n[s] = n[s];
        memcpy(g_mem + l->ext + s * SIDE_EXT, rows[s], (uint32_t)n[s] * ROW);
    }
    l->mapped = map != NULL;
    if (map) l->map = *map;
    ids_of(record, l->ids);
    mru = i;
}

static void live_clear(void)
{
    while (live_n) live_remove(live_n - 1);
}

/* ---- stored records (the slots of match_stats_matches.tmp) ---- */

typedef struct {
    uint32_t check;
    uint8_t n[2];
    uint8_t mapped;
    uint8_t rows[2][EXTRA][ROW];
    SlotMap map;
} Stored;

static Stored **stored;
static uint32_t stored_cap, stored_count;

static void store_drop(uint32_t slot)
{
    if (slot < stored_cap && stored[slot]) {
        free(stored[slot]);
        stored[slot] = NULL;
        stored_count--;
    }
}

static Stored *store_slot(uint32_t slot)
{
    if (slot >= (1u << 24)) return NULL;
    if (slot >= stored_cap) {
        uint32_t cap = stored_cap ? stored_cap : 256;
        while (cap <= slot) cap *= 2;
        stored = realloc(stored, cap * sizeof *stored);
        if (!stored) rt_fatal("bench record: no memory");
        memset(stored + stored_cap, 0, (cap - stored_cap) * sizeof *stored);
        stored_cap = cap;
    }
    if (!stored[slot]) {
        stored[slot] = calloc(1, sizeof **stored);
        if (!stored[slot]) rt_fatal("bench record: no memory");
        stored_count++;
    }
    return stored[slot];
}

static void store_clear(void)
{
    for (uint32_t k = 0; k < stored_cap; k++) free(stored[k]);
    free(stored);
    stored = NULL;
    stored_cap = stored_count = 0;
}

/* ---- fill_match_record: the rows past row 19 ---- */

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t result = rt_callback(fn, n, args);
    cpu = saved;
    return result;
}

/* __ftol 0x945640 of an x87 value (the game runs the x87 at 53 bits, so a double holds it): truncation, and the
 * integer indefinite for a value it cannot hold. */
static int64_t ftol(double v)
{
    if (!(v > -9223372036854775808.0 && v < 9223372036854775808.0)) return INT64_MIN;
    return (int64_t)v;
}

static float f32(uint32_t at)
{
    uint32_t bits = rd32(g_mem, at);
    float f;
    memcpy(&f, &bits, 4);
    return f;
}

static uint8_t abs8(uint32_t al)
{
    int32_t v = (int8_t)(al & 0xffu);     /* movsx eax, al; cdq; xor eax, edx; sub eax, edx */
    return (uint8_t)(v < 0 ? -v : v);
}

/* The row of engine slot `slot` of `side`, as 0x72a7d6..0x72a9a3 writes it (esi = row + 0x1c, edi = match player
 * + 0x69); the shirt without squad numbers is slot + 1 (0x72a83d, bench_engine.py). Returns 0 when the slot holds
 * no staff (the original then writes the shirt, +0 = -1, +0x1d and +0x1e only, 0x72a867). */
static int fill_row(uint8_t out[ROW], uint32_t engine, uint32_t side, uint32_t slot, uint32_t club, int numbers)
{
    uint32_t mp = rt_bench_match_player(engine, (int32_t)side, (int32_t)slot);
    uint32_t staff = rd32(g_mem, mp + 0x69), other = rd32(g_mem, mp + 0x6d);
    uint8_t shirt = 0;
    if (numbers) {                                                  /* 0x72a7de..0x72a836 */
        if (other) {
            uint32_t get[2] = {staff, club};
            shirt = abs8(call_this(GET_NUMBER, rd32(g_mem, SQUADS), 2, get));
            if (!shirt && !rt_unwinding) {
                uint32_t give[2] = {club, staff};
                call_this(ALLOCATE_NUMBER, rd32(g_mem, SQUADS), 2, give);
                if (!rt_unwinding) shirt = abs8(call_this(GET_NUMBER, rd32(g_mem, SQUADS), 2, get));
            }
        }
    } else if (staff) {
        shirt = (uint8_t)(slot + 1);
    }
    out[0x1c] = shirt;
    put32(out, staff ? rd32(g_mem, staff) : UINT32_MAX);           /* 0x72a848..0x72a855 */
    out[0x1d] = rd8(g_mem, mp + 0x19);
    out[0x1e] = rd8(g_mem, mp + 0x1a);
    if ((int32_t)bench_get32(out) <= -1) return 0;
    put32(out + 0x04, other ? rd32(g_mem, other) : UINT32_MAX);    /* 0x72a870..0x72a87e */
    put32(out + 0x08, rd32(g_mem, mp + 0x5d));
    put32(out + 0x0c, rd32(g_mem, mp + 0x61));
    put32(out + 0x10, rd32(g_mem, mp + 0x65));
    memcpy(out + 0x14, g_mem + (staff ? staff + 0x10 : NO_DATE), 8);   /* Date::operator= 0x417c10 */
    out[0x1f] = rd8(g_mem, mp + 0x1c);
    out[0x20] = (uint8_t)ftol((double)f32(mp + 0x4d) * 0.01);     /* [0x967898] = 0.01 */
    static const uint8_t bytes[][2] = {
        {0x21, 0x0c}, {0x22, 0x0f}, {0x23, 0x0d}, {0x24, 0x0e}, {0x25, 0x0a}, {0x26, 0x0b}, {0x27, 0x10},
        {0x28, 0x11}, {0x29, 0x14}, {0x2a, 0x15}, {0x2b, 0x13}, {0x2c, 0x24}, {0x2d, 0x23}, {0x2e, 0x25},
        {0x2f, 0x26}, {0x32, 0x1f}, {0x33, 0x22}, {0x30, 0x20}, {0x31, 0x17}, {0x34, 0x21}, {0x35, 0x1b},
        {0x3e, 0x01}, {0x3f, 0x02}, {0x40, 0x03}, {0x41, 0x04}, {0x42, 0x05}, {0x43, 0x06}, {0x44, 0x07},
        {0x45, 0x08}, {0x46, 0x09}, {0x47, 0x12}};                 /* 0x72a8c8..0x72a9a3 */
    for (size_t k = 0; k < sizeof bytes / sizeof *bytes; k++) out[bytes[k][0]] = rd8(g_mem, mp + bytes[k][1]);
    uint16_t w = (uint16_t)ftol((double)f32(mp + 0x51));           /* 0x72a934..0x72a93c */
    memcpy(out + 0x36, &w, 2);
    memcpy(out + 0x38, g_mem + mp + 0x47, 6);                       /* words +0x47, +0x49, +0x4b */
    return 1;
}

static uint32_t side_club(uint32_t record, uint32_t side)
{
    return rd32(g_mem, CLUBS) + rd32(g_mem, record + side * 4) * 0x245u;
}

static int side_numbers(uint32_t engine, uint32_t side, uint32_t club)
{
    uint32_t fixture = rd32(g_mem, engine + 0x4792);
    if (!fixture || !rd8(g_mem, fixture + 0x40 + side)) return 0;
    uint32_t args[2] = {club, 0};
    return call_this(USES_NUMBERS, rd32(g_mem, SQUADS), 2, args) != 0;
}

static uint32_t checked_rows, checked_bad;

/* RECOMP_BENCH_RECORD_CHECK: the C row against each row that the original wrote (bytes 0..0x47). */
static void check_rows(uint32_t engine, uint32_t record)
{
    for (uint32_t side = 0; side < 2 && !rt_unwinding; side++) {
        uint32_t club = side_club(record, side);
        int numbers = side_numbers(engine, side, club);
        for (uint32_t row = 0; row < ROWS && !rt_unwinding; row++) {
            uint32_t slot = rt_bench_record_slot(engine, side, row);
            if (slot >= BENCH_ENGINE_ROWS) continue;
            uint8_t mine[ROW];
            memset(mine, 0, sizeof mine);
            if (!fill_row(mine, engine, side, slot, club, numbers)) continue;
            uint32_t at = record + ROW0 + side * BLOCK + row * ROW;
            checked_rows++;
            if (memcmp(mine, g_mem + at, ROW - 1)) {
                checked_bad++;
                uint32_t k = 0;
                while (k < ROW - 1 && mine[k] == g_mem[at + k]) k++;
                fprintf(stderr, "recomp: bench record: check: side %u row %u slot %u differs at +%#x (%02x, "
                        "original %02x)\n", side, row, slot, k, mine[k], g_mem[at + k]);
            }
        }
    }
    static uint32_t logged;
    if (checked_rows / 2000 != logged) {
        logged = checked_rows / 2000;
        fprintf(stderr, "recomp: bench record: check: %u rows, %u differ\n", checked_rows, checked_bad);
    }
}

/* RECOMP_BENCH_ROWS_LOG: the events of the engine's list (14-byte entries at +0x720, count +6; slot +5, side +6, as
 * fill_match_record 0x729ff0 reads them from 0x72a269) whose player is in an extension row, with the row the log
 * gives them (tests/smoke/bench_subs_run.py checks the names the event log readers take against these). */
static void log_events(uint32_t engine, const SlotMap *map)
{
    for (uint32_t k = 0, e; (e = rt_bench_engine_event(engine, k)) != 0; k++) {
        uint32_t side = rd8(g_mem, e + 6) != 0, slot = rd8(g_mem, e + 5);
        if (slot < MAP_SLOTS && map->row[side][slot] != 0xff && map->row[side][slot] >= ROWS)
            fprintf(stderr, "recomp: bench rows: event code %04x side %u slot %u row %u staff %d\n", rd16(g_mem, e),
                    side, slot, map->row[side][slot], (int32_t)map->staff[side][slot]);
    }
}

/* After fill_match_record wrote the record: the extension rows of each side, or none. */
void rt_bench_record_fill_extension(uint32_t engine, uint32_t record)
{
    if (rt_bench_rows_for_engine(engine) <= BENCH_ORIGINAL_PLAYERS) {
        if (live_n) live_drop(record);
        return;
    }
    if (check_on()) check_rows(engine, record);
    if (rt_bench_rows_log_on()) {
        /* tests/smoke/bench_subs_run.py: the rows of the players who came on (20.. are extension rows). */
        for (uint32_t side = 0; side < 2; side++) {
            uint8_t on[BENCH_ENGINE_ROWS];
            uint32_t count = rt_bench_came_on_rows(engine, side, on);
            char text[3 * BENCH_ENGINE_ROWS + 1] = "", *at = text;
            for (uint32_t k = 0; k < count; k++) at += sprintf(at, " %u", on[k]);
            uint32_t fixture = rd32(g_mem, engine + 0x4792);
            fprintf(stderr, "recomp: bench rows: record %08x fixture word %04x side %u: %u came on, rows%s\n", record,
                    fixture ? rd16(g_mem, fixture + 0x4d) : 0u, side, count, text);
        }
    }
    uint8_t n[2] = {0, 0}, rows[2][EXTRA][ROW];
    memset(rows, 0, sizeof rows);
    for (uint32_t side = 0; side < 2 && !rt_unwinding; side++) {
        uint8_t slots[EXTRA];
        uint32_t count = rt_bench_record_extension_slots(engine, side, slots);
        if (!count) continue;
        uint32_t club = side_club(record, side);
        int numbers = side_numbers(engine, side, club);
        for (uint32_t k = 0; k < count && !rt_unwinding; k++)
            if (fill_row(rows[side][n[side]], engine, side, slots[k], club, numbers)) n[side]++;
    }
    if (rt_unwinding) return;
    if (n[0] || n[1]) {
        /* Which row shows each engine slot: the commentary lines of this record name slots. */
        SlotMap map;
        memset(&map, 0xff, sizeof map);
        uint32_t all = rt_bench_rows_for_engine(engine);
        for (uint32_t side = 0; side < 2; side++) {
            uint8_t event_rows[BENCH_ENGINE_ROWS];
            rt_bench_record_event_rows(engine, side, event_rows);
            for (uint32_t slot = 0; slot < all && slot < MAP_SLOTS; slot++) {
                uint32_t staff = rd32(g_mem, rt_bench_match_player(engine, (int32_t)side, (int32_t)slot) + 0x69);
                if (!staff) continue;
                map.row[side][slot] = event_rows[slot];
                map.staff[side][slot] = rd32(g_mem, staff);
            }
        }
        if (rt_bench_rows_log_on()) log_events(engine, &map);
        live_put(record, n, (const uint8_t (*)[EXTRA][ROW])rows, &map);
        if (log_on())
            fprintf(stderr, "recomp: bench record: record %08x has %u and %u extension rows\n", record, n[0], n[1]);
    } else if (live_n) {
        live_drop(record);
    }
}

/* ---- the readers (tools/recomp/bench_record.py) ---- */

/* Rows of a side of the record: 20, or 20 + its extension rows. */
uint32_t rt_bench_record_rows(uint32_t record, uint32_t side)
{
    Live *l = side < 2 ? live_find(record) : NULL;
    return ROWS + (l ? l->n[side] : 0u);
}

/* The same from the address of row 0 of a side (record + 0x190 or record + 0x7b5). */
uint32_t rt_bench_record_rows_at(uint32_t row0)
{
    if (!live_n) return ROWS;
    Live *l = live_find(row0 - ROW0);
    if (l) return ROWS + l->n[0];
    l = live_find(row0 - ROW0 - BLOCK);
    if (l) return ROWS + l->n[1];
    mru = UINT32_MAX;
    return ROWS;
}

/* A pointer into a row moved on by one row: from row 19 of a side with extension rows to its first extension
 * row, else + 0x49. record 0: the record of the last lookup. */
uint32_t rt_bench_record_step(uint32_t record, uint32_t p)
{
    if (!live_n) return p + ROW;
    Live *l = record ? live_find(record) : mru < live_n ? &live[mru] : NULL;
    if (!l) return p + ROW;
    for (uint32_t s = 0; s < 2; s++) {
        uint32_t last = l->record + ROW0 + s * BLOCK + (ROWS - 1) * ROW;
        if (l->n[s] && p - last < ROW) return l->ext + s * SIDE_EXT + (p - last);
    }
    return p + ROW;
}

/* The address of a row of a side (rows 20.. are extension rows; a row past them reads as empty). */
uint32_t rt_bench_record_row_at(uint32_t record, uint32_t side, uint32_t row)
{
    side &= 1;
    if (row < ROWS) return record + ROW0 + side * BLOCK + row * ROW;
    Live *l = live_find(record);
    if (l && row - ROWS < l->n[side]) return l->ext + side * SIDE_EXT + (row - ROWS) * ROW;
    if (!empty_row) {
        empty_row = win_static_alloc(ROW);
        memset(g_mem + empty_row, 0, ROW);
        wr32(g_mem, empty_row, UINT32_MAX);
        wr32(g_mem, empty_row + 4, UINT32_MAX);
        wr8(g_mem, empty_row + 0x1d, 0xfb);       /* an empty row of the Player Ratings view (0x72311a) */
    }
    return empty_row;
}

/* The Player Ratings view 0x722ed0: rows of its area, and passes of its side loop (2, or 4 when rows 20.. are
 * drawn after rows 0..19 of both sides, so the update 0x723350 keeps its widget numbers). */
uint32_t rt_bench_ratings_rows(uint32_t record)
{
    uint32_t a = rt_bench_record_rows(record, 0), b = rt_bench_record_rows(record, 1);
    if (log_on()) fprintf(stderr, "recomp: bench record: Player Ratings of %08x: %u and %u rows\n", record, a, b);
    return a > b ? a : b;
}

uint32_t rt_bench_ratings_passes(uint32_t record)
{
    return rt_bench_ratings_rows(record) > ROWS ? 4u : 2u;
}

/* A live substitution can move a player from an extension row into the original record.
 * The original ratings refresh (0x723350) updates the values, but only the draw (0x722ed0)
 * sets the shirt and player name. Compare the original rows against the screen snapshot. */
void rt_bench_ratings_check_order(uint32_t record, uint32_t snapshot)
{
    Live *entry = snapshot ? live_find(record) : NULL;
    if (!entry) return;
    uint32_t previous[IDS];
    ids_of(snapshot, previous);
    if (!memcmp(entry->ids, previous, sizeof previous)) return;
    wr32(g_mem, 0xb6b7b0u, 1); /* Request the existing screen rebuild at 0x71b0b8/0x71c111. */
    if (log_on()) fprintf(stderr, "recomp: bench record: rebuilding Player Ratings after a roster change\n");
}

/* The address of row `row` of the side whose row 0 is at row0 (record + 0x190 or record + 0x7b5): rows 20.. are
 * extension rows, a row past them reads as empty. For readers that hold row 0 of a side but not the record
 * (the tactics screen's saved match at screen + 0x18, 0x8aa200, 0x8aa550, 0x8ab480). */
uint32_t rt_bench_record_row_from(uint32_t row0, uint32_t row)
{
    if (row < ROWS) return row0 + row * ROW;
    if (live_find(row0 - ROW0)) return rt_bench_record_row_at(row0 - ROW0, 0, row);
    if (live_find(row0 - ROW0 - BLOCK)) return rt_bench_record_row_at(row0 - ROW0 - BLOCK, 1, row);
    return rt_bench_record_row_at(0, 0, row);
}

/* For a reader that addresses [off + record + 0x190 + field] with off = side*0x625 + row*0x49: the off of row
 * `row` (20.. an extension row, or the empty row) so that the same instructions read it. */
uint32_t rt_bench_record_row_off(uint32_t record, uint32_t side, uint32_t row)
{
    return rt_bench_record_row_at(record, side, row) - record - ROW0;
}

/* CONTRACT_MANAGER::update_after_match 0x4ca6d0 reads the header word at block +0x35 + row*2 (0x4ca9b7): the
 * formation's slot positions (rows 0..10) and attacking positions (rows 11..19 read those of slots 0..8, as in the
 * original). p is that word for `row`; rows 20.. have no slot and read a zero word (+8 of the empty row). */
uint32_t rt_bench_record_position_word(uint32_t p, uint32_t row)
{
    return row < ROWS ? p : rt_bench_record_row_at(0, 0, 0xff) + 8u;
}

/* Rows of a side up to the last extension row of a player who came on (+0x32 not 0xff; they come before the
 * unused ones, rt_bench_record_extension_slots). For a reader that does not skip unused substitutes itself
 * (Fine::is_fine_justified 0x5a69b0, match_day_post_player_reaction_news 0x6b79a0), so with 9 or fewer substitutions
 * it walks the 20 rows as before. */
uint32_t rt_bench_record_rows_played(uint32_t record, uint32_t side)
{
    uint32_t n = rt_bench_record_rows(record, side);
    while (n > ROWS && rd8(g_mem, rt_bench_record_row_at(record, side, n - 1) + 0x32) == 0xff) n--;
    return n;
}

/* NationalTeams::record_international_result 0x76b600 lists the players of a side who played in a stack array of
 * 20 dwords at [esp+0x20] (0x76ba50; [esp+0x70] is the return address) for 0x7706c0. With extension rows up to
 * 11 + 15 played, so the list goes to a buffer of the rows a side can have; else the stack array as before. */
uint32_t rt_bench_record_player_list(uint32_t record, uint32_t side, uint32_t stack)
{
    static uint32_t list;
    if (rt_bench_record_rows(record, side) <= ROWS) return stack;
    if (!list) list = win_static_alloc((ROWS + EXTRA) * 4u);
    return list;
}

/* RECOMP_BENCH_ROWS_LOG: what a reader after a match takes from an extension row (tools/recomp/bench_record.py; the
 * calls run only for rows 20..). */

/* PlayerStats::record_match 0x7c0d70 at 0x7c11b0: the stats entry it adds the row to. */
void rt_bench_rows_stats(uint32_t row, uint32_t staff, uint32_t entry, uint32_t at)
{
    if (rt_bench_rows_log_on())
        fprintf(stderr, "recomp: bench rows: stats row %u staff %d: appearances %u as substitute %u, rating %u total %u, "
                "+0x2c %u total %u, +0x2d %u total %u\n", row, (int32_t)staff, rd8(g_mem, entry),
                rd8(g_mem, entry + 1), rd8(g_mem, at + 0x35), rd16(g_mem, entry + 0xe), rd8(g_mem, at + 0x2c),
                rd8(g_mem, entry + 0xb), rd8(g_mem, at + 0x2d), rd8(g_mem, entry + 0xc));
}

/* update_appearance_clauses_after_match 0x8c39f0 counts the player as played (0x8c3b5e). */
void rt_bench_rows_clauses(uint32_t row, uint32_t staff)
{
    if (rt_bench_rows_log_on())
        fprintf(stderr, "recomp: bench rows: appearance clauses row %u staff %d: played\n", row, (int32_t)staff);
}

/* RulingBody::process_match 0x7e7ff0 passes the row to the body's booking slot (0x7e82a1). */
void rt_bench_rows_discipline(uint32_t row, uint32_t staff, uint32_t at)
{
    if (rt_bench_rows_log_on())
        fprintf(stderr, "recomp: bench rows: discipline row %u staff %d: booking slot, +0x2c %u +0x2d %u\n", row,
                (int32_t)staff, rd8(g_mem, at + 0x2c), rd8(g_mem, at + 0x2d));
}

/* Another reader (its name from bench_record.py, such as "club records") takes the player of the row at `at`. */
void rt_bench_rows_reader(const char *reader, uint32_t row, uint32_t staff, uint32_t at)
{
    if (rt_bench_rows_log_on())
        fprintf(stderr, "recomp: bench rows: %s row %u staff %d: came on %u, rating %u\n", reader, row, (int32_t)staff,
                rd8(g_mem, at + 0x32), rd8(g_mem, at + 0x35));
}

/* Rows the second pass (side 0) or third pass (side 1) of the Player Ratings view draws: rows 20.. of the side,
 * at least one (the draw loop 0x722fef..0x723322 runs its body once before it tests the count). */
uint32_t rt_bench_ratings_extra(uint32_t record, uint32_t side)
{
    uint32_t n = rt_bench_record_rows(record, side & 1u) - ROWS;
    return n ? n : 1u;
}

/* The rows of the Team Stats areas of draw_team_stats_panel 0x7217a0: the heading row and 20 rows (0x15 at
 * 0x72195b and 0x721c17), or more with extension rows. v is eax at 0x721912: screen param 0 (a match day entry,
 * its record at +0x5f, 0x721d34) or, when that is 0, param 0x20 (the record, 0x72188e). */
static uint32_t team_stats_record, team_stats_ids[IDS];

void rt_bench_team_stats_note(uint32_t v, uint32_t side)
{
    team_stats_record = 0;
    if (!live_n || !v) return;
    Live *entry = live_find(v);
    if (!entry) entry = live_find(rd32(g_mem, v + 0x5f));
    if (!entry) return;
    team_stats_record = entry->record;
    memcpy(team_stats_ids, entry->ids, sizeof team_stats_ids);
    if (log_on()) fprintf(stderr, "recomp: bench record: Team Stats side %u: %u rows\n",
                          side & 1u, ROWS + entry->n[side & 1u]);
}

uint32_t rt_bench_team_stats_rows(void)
{
    return team_stats_record ? rt_bench_ratings_rows(team_stats_record) + 1 : ROWS + 1;
}

/* Team Stats updates the label text at 0x722d03, but only the draw at 0x722c9a installs the
 * player link. Rebuild the panel when a live match changes the identities of its rows. */
void rt_bench_team_stats_check_order(uint32_t record)
{
    if (!team_stats_record || record != team_stats_record) return;
    Live *entry = live_find(record);
    if (!entry || !memcmp(team_stats_ids, entry->ids, sizeof team_stats_ids)) return;
    wr32(g_mem, 0xb6b7b0u, 1);
}

/* ---- Match_Stats ---- */

/* The extension rows of a stored slot to the record that a read gave (out), or none. */
static void attach(uint32_t slot, uint32_t out)
{
    Stored *s = slot < stored_cap ? stored[slot] : NULL;
    if (log_on()) fprintf(stderr, "recomp: bench record: read slot %u into %08x: %s\n", slot, out, s ? "rows" : "none");
    if (!s) {
        if (live_n) live_drop(out);
        return;
    }
    uint32_t ids[IDS];
    ids_of(out, ids);
    if (ids_check(ids) != s->check) {
        if (log_on()) fprintf(stderr, "recomp: bench record: slot %u: the check fails\n", slot);
        if (live_n) live_drop(out);
        return;
    }
    live_put(out, s->n, (const uint8_t (*)[EXTRA][ROW])s->rows, s->mapped ? &s->map : NULL);
}

/* The extension rows of the record that a write put in slot, or none. */
static void keep(uint32_t slot, uint32_t record)
{
    Live *l = live_find(record);
    if (!l) {
        if (log_on() && rt_bench_engine_on) fprintf(stderr, "recomp: bench record: slot %u written without extension rows\n", slot);
        store_drop(slot);
        return;
    }
    Stored *s = store_slot(slot);
    if (!s) return;
    s->check = ids_check(l->ids);
    memcpy(s->n, l->n, 2);
    memset(s->rows, 0, sizeof s->rows);
    for (uint32_t side = 0; side < 2; side++)
        memcpy(s->rows[side], g_mem + l->ext + side * SIDE_EXT, (uint32_t)l->n[side] * ROW);
    s->mapped = l->mapped;
    if (l->mapped) s->map = l->map; else memset(&s->map, 0xff, sizeof s->map);
    if (log_on()) fprintf(stderr, "recomp: bench record: slot %u keeps %u and %u extension rows\n", slot, s->n[0], s->n[1]);
}

void o_00729ff0(void);

/* fill_match_record, thiscall (engine, record, skip_gate), ret 0xc: 1 when filled. */
RT_WRAP(00729ff0, record_fill)
{
    uint32_t engine = rt_arg(0), record = rt_arg(1);
    rt_bench_with_fixture_rows(engine ? rd32(g_mem, engine + 0x4792) : 0, o_00729ff0);
    if (rt_unwinding || cpu.eax != 1 || !engine || !record) return;
    Cpu saved = cpu;
    rt_bench_record_fill_extension(engine, record);
    if (!rt_unwinding) cpu = saved;
}

void o_00729600(void);

/* read_match_record, thiscall (slot, out), ret 8: 1 when read. */
RT_WRAP(00729600, record_read)
{
    uint32_t slot = rt_arg(0), out = rt_arg(1);
    o_00729600();
    if (rt_unwinding || cpu.eax != 1 || !out || (!stored_count && !live_n)) return;
    attach(slot, out);
}

void o_00729820(void);

/* write_match_record, thiscall (fixture, record, events), ret 0xc: 1 when written to slot fixture+8. */
RT_WRAP(00729820, record_write)
{
    uint32_t fixture = rt_arg(0), record = rt_arg(1);
    o_00729820();
    if (rt_unwinding || cpu.eax != 1 || !fixture || !record) return;
    keep(rd32(g_mem, fixture + 8), record);
}

/* ---- the save part ---- */

uint32_t rt_bench_record_part_size(void)
{
    uint32_t n = BENCH_PART_HEAD;
    for (uint32_t k = 0; k < stored_cap; k++)
        if (stored[k]) n += ENTRY_HEAD + (uint32_t)(stored[k]->n[0] + stored[k]->n[1]) * ROW + MAP_BYTES;
    return n;
}

/* The part in out (rt_bench_record_part_size bytes). */
void rt_bench_record_part_encode(uint8_t *out)
{
    uint32_t size = rt_bench_record_part_size(), entries = 0, at = BENCH_PART_HEAD;
    for (uint32_t k = 0; k < stored_cap; k++) {
        Stored *s = stored[k];
        if (!s) continue;
        entries++;
        put32(out + at, k);
        put32(out + at + 4, s->check);
        out[at + 8] = s->n[0], out[at + 9] = s->n[1], out[at + 10] = out[at + 11] = 0;
        at += ENTRY_HEAD;
        for (uint32_t side = 0; side < 2; side++) {
            memcpy(out + at, s->rows[side], (uint32_t)s->n[side] * ROW);
            at += (uint32_t)s->n[side] * ROW;
        }
    }
    for (uint32_t k = 0; k < stored_cap; k++)                     /* version 2: the slot maps, in the same order */
        if (stored[k]) {
            if (stored[k]->mapped) memcpy(out + at, stored[k]->map.row, MAP_BYTES); else memset(out + at, 0xff, MAP_BYTES);
            at += MAP_BYTES;
        }
    put32(out, PART_VERSION);
    put32(out + 4, size);
    put32(out + 8, entries);
}

/* The stored slots from a part (slots at or above `slots` are left out): the entries taken, or -1 when the part
 * is damaged (then nothing is taken). */
int rt_bench_record_part_decode(const uint8_t *in, uint32_t n, uint32_t slots)
{
    if (n < BENCH_PART_HEAD) return -1;
    uint32_t form = bench_get32(in), length = bench_get32(in + 4), entries = bench_get32(in + 8);
    if (form < 1 || length > n || length < BENCH_PART_HEAD) return -1;
    uint32_t at = BENCH_PART_HEAD;
    for (uint32_t e = 0; e < entries; e++) {                       /* the whole part first */
        if (length - at < ENTRY_HEAD || in[at + 8] > EXTRA || in[at + 9] > EXTRA) return -1;
        uint32_t rows = (uint32_t)(in[at + 8] + in[at + 9]) * ROW;
        if (length - at - ENTRY_HEAD < rows) return -1;
        at += ENTRY_HEAD + rows;
    }
    uint32_t maps = form >= 2 ? at : 0;                            /* version 2: a slot map an entry after them */
    if (maps && (length - maps) / MAP_BYTES < entries) return -1;
    store_clear();
    int taken = 0;
    at = BENCH_PART_HEAD;
    for (uint32_t e = 0; e < entries; e++) {
        uint32_t slot = bench_get32(in + at);
        uint8_t n0 = in[at + 8], n1 = in[at + 9];
        Stored *s = slot < slots ? store_slot(slot) : NULL;
        if (s) {
            s->check = bench_get32(in + at + 4);
            s->n[0] = n0;
            s->n[1] = n1;
            memcpy(s->rows[0], in + at + ENTRY_HEAD, (uint32_t)n0 * ROW);
            memcpy(s->rows[1], in + at + ENTRY_HEAD + (uint32_t)n0 * ROW, (uint32_t)n1 * ROW);
            memset(&s->map, 0xff, sizeof s->map);                  /* staff -1: not saved */
            s->mapped = 0;
            if (maps) {
                memcpy(s->map.row, in + maps + e * MAP_BYTES, MAP_BYTES);
                for (uint32_t k = 0; k < MAP_BYTES; k++) s->mapped |= s->map.row[k / MAP_SLOTS][k % MAP_SLOTS] != 0xff;
            }
            taken++;
        }
        at += ENTRY_HEAD + (uint32_t)(n0 + n1) * ROW;
    }
    return taken;
}




static void load_part(const char *path, uint32_t slots)
{
    char host[2048];
    uint8_t *data = NULL;
    uint32_t size = 0;
    int found = win_existing_file(path, host, sizeof host) ? bench_part_read(host, PART_NAME, 1u << 30, &data, &size) : 0;
    int taken = found > 0 ? rt_bench_record_part_decode(data, size, slots) : 0;
    free(data);
    if (found < 0 || taken < 0)
        fprintf(stderr, "cm0102_recomp: the part %s of the save %s is damaged; the match details show 20 rows a "
                "side\n", PART_NAME, path);
    else if (log_on())
        fprintf(stderr, "recomp: bench record: the save %s gives %d slots with extension rows\n", path, taken);
}

static int write_part(uint32_t archive)
{
    static uint32_t name_at, slot_at, chunk_at;
    enum { CHUNK = 4096 };
    if (!name_at) {
        name_at = win_static_alloc(sizeof PART_NAME);
        slot_at = win_static_alloc(4);
        chunk_at = win_static_alloc(CHUNK);
        memcpy(g_mem + name_at, PART_NAME, sizeof PART_NAME);
    }
    uint32_t size = rt_bench_record_part_size();
    uint8_t *data = malloc(size);
    if (!data) return 1;
    rt_bench_record_part_encode(data);
    uint32_t open_args[5] = {archive, name_at, 1, 0x16, 4};       /* as match_stats.dat: 0x72ae6f..0x72ae7b */
    uint32_t part = rt_callback(ZOPEN, 5, open_args);
    int bad = !part;
    for (uint32_t at = 0; part && at < size && !bad && !rt_unwinding; at += CHUNK) {
        uint32_t n = size - at < CHUNK ? size - at : CHUNK;
        memcpy(g_mem + chunk_at, data + at, n);
        uint32_t w[4] = {chunk_at, 1, n, part};
        bad |= rt_callback(ZWRITE, 4, w) != n;
    }
    free(data);
    if (part && !rt_unwinding) {
        wr32(g_mem, slot_at, part);
        rt_callback(ZCLOSE, 1, &slot_at);
    }
    return bad || rt_unwinding;
}

void o_00729000(void);

/* Match_Stats::Match_Stats, thiscall (archive or 0, count), ret 8: a load (0x729145) or a new file. */
RT_WRAP(00729000, record_stats_create)
{
    live_clear();
    store_clear();
    o_00729000();
}

void o_0072aa80(void);

/* Match_Stats::load, thiscall (archive), ret 4: nonzero when match_stats.dat is read. */
RT_WRAP(0072aa80, record_stats_load)
{
    uint32_t self = cpu.ecx, archive = rt_arg(0);
    store_clear();
    o_0072aa80();
    if (rt_unwinding || !cpu.eax || !archive) return;
    uint32_t result = cpu.eax;
    load_part(win_str(archive), rd32(g_mem, self + 0x1c));
    cpu.eax = result;
}

void o_0072adf0(void);

/* Match_Stats::save, thiscall (archive), ret 4: 1 when match_stats.dat is written. */
RT_WRAP(0072adf0, record_stats_save)
{
    uint32_t archive = rt_arg(0);
    o_0072adf0();
    if (rt_unwinding || cpu.eax != 1 || !stored_count || !archive) return;
    Cpu saved = cpu;
    int bad = write_part(archive);
    if (rt_unwinding) return;
    cpu = saved;
    if (bad)
        fprintf(stderr, "cm0102_recomp: the save could not write the part %s: the match details of matches with "
                "more than 9 named substitutes show 20 rows a side\n", PART_NAME);
    else if (log_on())
        fprintf(stderr, "recomp: bench record: saved %u slots with extension rows\n", stored_count);
}

void o_007293c0(void);

/* ~Match_Stats, thiscall (). */
RT_WRAP(007293c0, record_stats_free)
{
    o_007293c0();
    live_clear();
    store_clear();
}

/* For the tests: live entries and stored slots. */
uint32_t rt_bench_record_live_count(void);
uint32_t rt_bench_record_live_count(void) { return live_n; }
uint32_t rt_bench_record_stored_count(void);
uint32_t rt_bench_record_stored_count(void) { return stored_count; }
void rt_bench_record_reset(void)
{
    live_clear();
    store_clear();
}
/* The test of a fill without a world: the rows of fill_row for a slot (no squad numbers). */
int rt_bench_record_test_row(uint8_t out[ROW], uint32_t engine, uint32_t side, uint32_t slot)
{
    memset(out, 0, ROW);
    return fill_row(out, engine, side, slot, 0, 0);
}
/* The test of write and read without a file: the write of a record to a slot, the read of a slot into out. */
void rt_bench_record_test_write(uint32_t slot, uint32_t record);
void rt_bench_record_test_write(uint32_t slot, uint32_t record) { keep(slot, record); }
void rt_bench_record_test_read(uint32_t slot, uint32_t out);
void rt_bench_record_test_read(uint32_t slot, uint32_t out) { attach(slot, out); }

/* ---- the event log and the commentary (bench_record.py) ---- */

/* RECOMP_BENCH_ROWS_LOG prints each name once: a screen redraws its names many times. */
static int logged_once(uint32_t a, uint32_t b, uint32_t c)
{
    static uint32_t seen[512][3];
    static uint32_t next;
    for (uint32_t k = 0; k < 512; k++)
        if (seen[k][0] == a && seen[k][1] == b && seen[k][2] == c) return 1;
    seen[next][0] = a;
    seen[next][1] = b;
    seen[next][2] = c;
    next = (next + 1) % 512;
    return 0;
}

/* A key of a site's name for logged_once (FNV-1a). */
static uint32_t site_key(const char *site)
{
    uint32_t h = 2166136261u;
    while (*site) h = (h ^ (uint8_t)*site++) * 16777619u;
    return h;
}

/* A reader of the event log (+0x57, row byte +1, read signed) with a row of 20 or more, which fill_match_record
 * gives a player in an extension row (20 + its index, rt_bench_record_event_row): the base that the reader's
 * instructions add 0x190 + field to (row_at - 0x190), the extension row, or the empty row (ids -1, no name) when
 * the record has none. Only called for such rows, so the original's code runs for rows 0..19 and 0xff. */
uint32_t rt_bench_record_event_base(uint32_t record, uint32_t side, uint32_t row, const char *site)
{
    uint32_t at = rt_bench_record_row_at(record, side & 1u, row & 0xffu);
    if (rt_bench_rows_log_on()
        && !logged_once(record ^ site_key(site), (side & 1u) << 8 | (row & 0xffu), rd32(g_mem, at)))
        fprintf(stderr, "recomp: bench rows: event name %s side %u row %u staff %d\n", site, side & 1u, row & 0xffu,
                (int32_t)rd32(g_mem, at));
    return at - ROW0;
}

/* The commentary of a match, Match_Events::show_event_text 0x6d7b00 (0x6d7da3, 0x6d7f1e) and build_report_text
 * 0x6d8d10 (0x6d8e29, 0x6d8f39), passes an event's engine slot (+5 or +7, side +6 or +8) as the row to
 * match_events_format_player_name 0x6db2d0. The record ([0x6d7b00 arg 1], [0x6d8d10 arg 1]: MATCH_DAY_ENTRY +0x5f)
 * shows its rows in record_order (bench_engine.c) when more than 9 are named, so the slot is the row of its last
 * fill (rt_bench_record_fill_extension). A record without that map (no extension rows: rows are slots) gives the
 * slot. */
uint32_t rt_bench_record_slot_row(uint32_t record, uint32_t side, uint32_t slot, const char *site)
{
    slot &= 0xffu;
    side = (side & 0xffu) != 0;
    Live *l = live_n ? live_find(record) : NULL;
    if (!l || !l->mapped || slot >= MAP_SLOTS || l->map.row[side][slot] == 0xff) return slot;
    uint32_t row = l->map.row[side][slot];
    if (row != slot && rt_bench_rows_log_on()
        && !logged_once(record ^ site_key(site) ^ 0x80000000u, side << 8 | slot, l->map.staff[side][slot]))
        fprintf(stderr, "recomp: bench rows: commentary %s side %u slot %u row %u staff %d, slot staff %d\n", site, side,
                slot, row, (int32_t)rd32(g_mem, rt_bench_record_row_at(record, side, row)),
                (int32_t)l->map.staff[side][slot]);
    return row;
}
