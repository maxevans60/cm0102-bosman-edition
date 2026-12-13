/* The Tactics selection store of the game in play with the selection layout on (bench of 15,
 * docs/specs/2026-12-13-bench-15-spec.md, bench_layout.h). Nothing here changes a game while
 * rt_bench_selection_on is 0 (play): each wrap then calls the original only.
 *
 * The store is the object at [0xde1d08]: +0x601 the record table, +0x605 the record count. A record of
 * 3.9.68 is 0x91 bytes (formation index, 20 staff IDs, 63 bytes of captain and set-piece metadata at
 * +0x52); an expanded record is 0xa9 bytes, six more IDs before the metadata. The methods 0x8968f0..0x8984d0
 * read the expanded layout (tools/recomp/bench_selections.py).
 *
 * - The constructor 0x893dc0 (new game 0x8289a5, load 0x82b91e with the path of the save) builds a table
 *   of 0x91-byte records: new game malloc 0x89600f and the init loop 0x896055..0x8960ce; load read_from_save
 *   0x8985c0 (malloc 0x899026, read 0x89907a, the 16 more records of each load 0x899468..0x899517, the ID
 *   check 0x899519..0x89959e). Neither calls a method of 0x8968f0..0x8984d0 (the calls of 0x893dc0..0x8961dd
 *   and 0x8985c0..0x8995ca were read: CRT, message box, zip and formation code only), so the wrap converts
 *   the table after the original returns: an expanded table in the zone (a runtime block that only this
 *   file frees), IDs 20..25 = -1, and on a load the
 *   IDs of the bench part. The original table stays allocated and unused, so the heap keeps the addresses of
 *   the original; free_data 0x8961e0 frees it at the moment the original frees its table (0x89625e).
 * - Only the constructor (0x896000, 0x89601b), read_from_save (0x898e4d, 0x899032, through [esi+0x605]) and
 *   free_data (0x896266, 0x89626c) write +0x601 or +0x605; no code outside 0x893dc0..0x899a50 names them.
 * - write_to_save 0x8995d0 (one caller, 0x82ed7d) writes tactics.dat: count +0x605 at 0x899874 and the
 *   records at 0x8998c1 (push 0x91). The wrap gives it an original table for that call, so tactics.dat keeps the
 *   3.9.68 format. Then, only when an extra slot holds a player, the wrap adds the bench part to the save
 *   with the game's own zopen 0x9326e0 / zwrite 0x932e10 / zclose 0x932b00 (the arguments of tactics.dat,
 *   0x89964f). A save without extra substitutes is the same, byte for byte.
 *
 * The bench part bosman_bench.dat, version 1, little endian:
 *   +0  u32 format version (1)
 *   +4  u32 length of the part in bytes (12 + 24 * records)
 *   +8  u32 records: the record count of tactics.dat in the same save
 *   +12 for each record in table order, the staff IDs of slots 20..25 (-1 for none)
 * A later version only adds fields after these. The original never opens the part: the load extracts only
 * parts that end in .tmp (0x82acbc). A load of a save without the part gives -1 to every extra slot. Each
 * load adds 16 records to the table (0x899498), so the table of a load is longer than the part: the new
 * records keep -1. */
#include "win.h"
#include "../host.h"
#include "bench_part.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAFF_COUNT 0x00ae2364u    /* the staff count: read_from_save sets each ID at or above it to -1 (0x899535) */
#define COPY_RECORD 0x008983f0u    /* thiscall (club, dest, team): 1 copied, 0 when the store has no record */
#define ZOPEN 0x009326e0u          /* cdecl (archive, name, write, header_arg, header_type): the part, or 0 */
#define ZWRITE 0x00932e10u         /* cdecl (data, size, count, part) */
#define ZCLOSE 0x00932b00u         /* cdecl (&part) */
#define PART_NAME "bosman_bench.dat"
#define PART_VERSION 1u
#define PART_MAX_RECORDS (1u << 20)

enum { EXTRA = BENCH_EXPANDED_PLAYERS - BENCH_ORIGINAL_PLAYERS, WIDE = BENCH_SELECTION_BYTES + 4 * EXTRA };
_Static_assert(WIDE == 0xa9, "expanded selection record");

extern int rt_heap_zone_once;      /* heap.c: the next allocation goes to the zone */

static int log_on(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_BENCH_SELECTION_LOG") != NULL;
    return on;
}

/* ---- Blocks in the zone: they leave the heap of the game as it is ---- */

/* The runtime's own blocks (the expanded table, the original table of a save): only the runtime frees them,
 * never the CRT, so they come from rt_alloc directly. */
static uint32_t zone_block(uint32_t size)
{
    rt_heap_zone_once = 1;
    uint32_t at = rt_alloc(size);
    rt_heap_zone_once = 0;
    return at;
}

/* The heap block of the original's store, allocated in its place and freed when the store is freed: the
 * expanded store lives in the zone, and every later heap block keeps the address it has in the original
 * (the saves hold some of these addresses, for example in general.dat and the league .tmp parts). */
static uint32_t placeholder_waiting;

uint32_t rt_bench_selection_state_alloc(void)
{
    if (rt_bench_selection_on) {
        /* operator new 0x944cf1 -> 0x944e58 -> HeapAlloc with (size + 0xf) & ~0xf (0x944ee1..0x944ef0) */
        if (placeholder_waiting) rt_free(placeholder_waiting);
        placeholder_waiting = rt_alloc((BENCH_SELECTION_STATE_BYTES + 0xfu) & ~0xfu);
        rt_heap_zone_once = 1;     /* taken by that HeapAlloc: the expanded store goes to the zone */
    }
    return rt_bench_selection_state_bytes();
}

/* ---- The expanded stores and the original tables the original allocated for them ---- */

typedef struct { uint32_t store, original, placeholder; } Shadow;
static Shadow shadows[4];

static Shadow *shadow_of(uint32_t store)
{
    for (unsigned i = 0; i < sizeof shadows / sizeof *shadows; i++)
        if (store && shadows[i].store == store) return &shadows[i];
    return NULL;
}

uint32_t rt_bench_selection_original_table(uint32_t store)
{
    Shadow *s = shadow_of(store);
    return s ? s->original : 0;
}

static uint32_t extra_at(uint32_t table, uint32_t row, uint32_t slot)
{
    return table + row * WIDE + 2 + (BENCH_ORIGINAL_PLAYERS + slot) * 4;
}

/* ---- The bench part of a save file (host reading only) ---- */





/* Gives the IDs of the bench part of the save at path (a Windows path) to the expanded table. */
static void load_part(const char *path, uint32_t table, uint32_t count)
{
    char host[2048];
    uint8_t *data = NULL;
    uint32_t size = 0;
    int found = win_existing_file(path, host, sizeof host) ? bench_part_read(host, PART_NAME, BENCH_PART_HEAD + 4u * EXTRA * PART_MAX_RECORDS, &data, &size) : 0;
    if (found <= 0) {
        if (found < 0)
            fprintf(stderr, "cm0102_recomp: the bench part of the save %s is damaged; the substitutes beyond "
                    "the ninth are not loaded\n", path);
        else if (log_on())
            fprintf(stderr, "recomp: bench selection: the save %s has no bench part\n", path);
        return;
    }
    uint32_t form = bench_get32(data), length = bench_get32(data + 4), records = bench_get32(data + 8);
    if (form < 1 || length > size || length < BENCH_PART_HEAD || records > PART_MAX_RECORDS ||
        BENCH_PART_HEAD + 4ull * EXTRA * records > length) {
        fprintf(stderr, "cm0102_recomp: the bench part of the save %s is damaged; the substitutes beyond the "
                "ninth are not loaded\n", path);
        free(data);
        return;
    }
    /* As read_from_save 0x899535..0x89953f: an ID at or above the staff count (signed jl) becomes -1. */
    int32_t staff = (int32_t)rd32(g_mem, STAFF_COUNT);
    uint32_t players = 0;
    for (uint32_t r = 0; r < records && r < count; r++)
        for (uint32_t s = 0; s < EXTRA; s++) {
            uint32_t id = bench_get32(data + BENCH_PART_HEAD + (r * EXTRA + s) * 4);
            if ((int32_t)id >= staff) id = UINT32_MAX;
            players += (int32_t)id >= 0;
            wr32(g_mem, extra_at(table, r, s), id);
        }
    if (log_on())
        fprintf(stderr, "recomp: bench selection: the bench part gives %u records (table %u), %u players\n",
                records, count, players);
    free(data);
}

/* ---- The constructor and free_data ---- */

void o_00893dc0(void);

/* Tactics selection store constructor, thiscall (archive: the path of the save, or 0 for a new game),
 * ret 4: the store. */
RT_WRAP(00893dc0, selection_store_create)
{
    uint32_t store = cpu.ecx, archive = rt_arg(0);
    Shadow *stale = shadow_of(store);  /* a store at this address that free_data never saw */
    if (stale) stale->store = stale->original = stale->placeholder = 0;
    o_00893dc0();
    if (rt_unwinding || !rt_bench_selection_on || !store) return;
    uint32_t result = cpu.eax;
    Shadow *s = NULL;
    for (unsigned i = 0; !s && i < sizeof shadows / sizeof *shadows; i++)
        if (!shadows[i].store) s = &shadows[i];
    if (!s) rt_fatal("bench selection: more than %u stores", (unsigned)(sizeof shadows / sizeof *shadows));
    s->store = store;
    s->original = 0;
    s->placeholder = placeholder_waiting;
    placeholder_waiting = 0;
    /* The undo records of the expanded layout follow the original object (bench_layout.h); the constructor
     * cleared their flags (0x893eda, patched). Nothing is outstanding in a new or loaded store. */
    memset(g_mem + store + BENCH_SELECTION_STATE_BYTES, 0, 16u * rt_bench_selection_undo_bytes());
    uint32_t table = rd32(g_mem, store + BENCH_SELECTION_TABLE);
    int32_t count = (int32_t)rd32(g_mem, store + BENCH_SELECTION_COUNT);
    if (!table || count <= 0) return;                  /* a load that failed early: no table to convert */
    if ((uint64_t)count * WIDE > 0x7fffffffu) rt_fatal("bench selection: a table of %d records", count);
    uint32_t wide = zone_block((uint32_t)count * WIDE);
    if (!wide) rt_fatal("bench selection: no memory for %d records", count);
    for (uint32_t r = 0; r < (uint32_t)count; r++) {
        uint32_t from = table + r * BENCH_SELECTION_BYTES, to = wide + r * WIDE;
        memcpy(g_mem + to, g_mem + from, BENCH_SELECTION_METADATA);
        memset(g_mem + to + BENCH_SELECTION_METADATA, 0xff, 4 * EXTRA);
        memcpy(g_mem + to + BENCH_SELECTION_METADATA + 4 * EXTRA, g_mem + from + BENCH_SELECTION_METADATA,
               BENCH_SELECTION_TAIL_BYTES);
    }
    s->original = table;
    wr32(g_mem, store + BENCH_SELECTION_TABLE, wide);
    if (archive) load_part(win_str(archive), wide, (uint32_t)count);
    if (log_on())
        fprintf(stderr, "recomp: bench selection: %s store %08x, %d records expanded\n", archive ? "loaded" : "new",
                store, count);
    cpu.eax = result;
}

void o_008961e0(void);

/* free_data, thiscall (): frees the formation banks, the record table (0x89625e) and the statistics. The
 * expanded table is a zone block; the original frees the original table it allocated, at its own moment. */
RT_WRAP(008961e0, selection_store_free)
{
    Shadow *s = shadow_of(cpu.ecx);
    uint32_t placeholder = 0;
    if (s) {
        uint32_t wide = rd32(g_mem, s->store + BENCH_SELECTION_TABLE);
        if (s->original && wide && wide != s->original) {
            rt_free(wide);
            wr32(g_mem, s->store + BENCH_SELECTION_TABLE, s->original);
        }
        placeholder = s->placeholder;
        s->store = s->original = s->placeholder = 0;
    }
    o_008961e0();
    /* The one caller frees the store right after (0x830054 free_data, 0x83005a operator delete): its heap
     * block goes now, in the same order as in the original. */
    if (placeholder) rt_free(placeholder);
}

/* ---- The save ---- */

static int write_part(uint32_t archive, uint32_t table, uint32_t count)
{
    static uint32_t name_at, slot_at, chunk_at;
    enum { CHUNK_RECORDS = 256 };
    if (!name_at) {
        name_at = win_static_alloc(sizeof PART_NAME);
        slot_at = win_static_alloc(4);
        chunk_at = win_static_alloc(CHUNK_RECORDS * EXTRA * 4);
        memcpy(g_mem + name_at, PART_NAME, sizeof PART_NAME);
    }
    uint32_t open_args[5] = {archive, name_at, 1, 0x16, 4};   /* as tactics.dat: 0x89964f..0x89965b */
    uint32_t part = rt_callback(ZOPEN, 5, open_args);
    if (rt_unwinding || !part) return 1;
    int bad = 0;
    uint32_t head[3] = {PART_VERSION, BENCH_PART_HEAD + count * EXTRA * 4, count};
    for (int k = 0; k < 3; k++) wr32(g_mem, chunk_at + 4u * k, head[k]);
    uint32_t args[4] = {chunk_at, 1, BENCH_PART_HEAD, part};
    bad |= rt_callback(ZWRITE, 4, args) != BENCH_PART_HEAD;
    for (uint32_t r = 0; r < count && !bad && !rt_unwinding; r += CHUNK_RECORDS) {
        uint32_t n = count - r < CHUNK_RECORDS ? count - r : CHUNK_RECORDS;
        for (uint32_t k = 0; k < n; k++)
            memcpy(g_mem + chunk_at + k * EXTRA * 4, g_mem + extra_at(table, r + k, 0), EXTRA * 4);
        uint32_t w[4] = {chunk_at, 1, n * EXTRA * 4, part};
        bad |= rt_callback(ZWRITE, 4, w) != n * EXTRA * 4;
    }
    if (rt_unwinding) return 1;
    wr32(g_mem, slot_at, part);
    rt_callback(ZCLOSE, 1, &slot_at);
    return bad || rt_unwinding;
}

void o_008995d0(void);

/* write_to_save, thiscall (archive: the path of the save file), ret 4: 1 when tactics.dat is written. */
RT_WRAP(008995d0, selection_store_save)
{
    uint32_t store = cpu.ecx, archive = rt_arg(0);
    Shadow *s = rt_bench_selection_on ? shadow_of(store) : NULL;
    uint32_t wide = s && s->original ? rd32(g_mem, store + BENCH_SELECTION_TABLE) : 0;
    int32_t count = s ? (int32_t)rd32(g_mem, store + BENCH_SELECTION_COUNT) : 0;
    if (!s || !wide || count <= 0) {
        o_008995d0();
        return;
    }
    /* An original table for this call only, in the zone: IDs 0..19 and the metadata of each record. */
    uint32_t original = zone_block((uint32_t)count * BENCH_SELECTION_BYTES);
    if (!original) rt_fatal("bench selection: no memory to save %d records", count);
    int extras = 0;
    for (uint32_t r = 0; r < (uint32_t)count; r++) {
        uint32_t from = wide + r * WIDE, to = original + r * BENCH_SELECTION_BYTES;
        memcpy(g_mem + to, g_mem + from, BENCH_SELECTION_METADATA);
        memcpy(g_mem + to + BENCH_SELECTION_METADATA, g_mem + from + BENCH_SELECTION_METADATA + 4 * EXTRA,
               BENCH_SELECTION_TAIL_BYTES);
        for (uint32_t k = 0; k < EXTRA; k++) extras |= (int32_t)rd32(g_mem, extra_at(wide, r, k)) >= 0;
    }
    wr32(g_mem, store + BENCH_SELECTION_TABLE, original);
    o_008995d0();
    wr32(g_mem, store + BENCH_SELECTION_TABLE, wide);
    rt_free(original);
    if (rt_unwinding) return;
    uint32_t result = cpu.eax;
    if (result == 1 && extras) {
        if (write_part(archive, wide, (uint32_t)count))
            fprintf(stderr, "cm0102_recomp: the save could not write the part %s: the substitutes beyond the "
                    "ninth are not saved\n", PART_NAME);
        else if (log_on())
            fprintf(stderr, "recomp: bench selection: saved %d records with extra substitutes\n", count);
        if (rt_unwinding) return;
    }
    cpu.eax = result;
}

/* ---- MATCH_MAN: the copy of one record ---- */

typedef struct { uint32_t match_man, club, team; uint8_t ids[4 * EXTRA]; } Waiting;
static Waiting waiting[16];
static unsigned waiting_next;

static uint32_t record_buffer(int which)
{
    static uint32_t at[2];
    if (!at[which]) at[which] = win_static_alloc(WIDE + 15);
    return at[which];
}

static uint32_t match_man_team(uint32_t match_man)
{
    return (uint32_t)(int32_t)(int8_t)g_mem[match_man + 0x19];   /* movsx edx, byte [ebp+0x19] at 0x6dbae6 */
}

static Waiting *waiting_of(uint32_t match_man)
{
    for (unsigned i = 0; i < sizeof waiting / sizeof *waiting; i++)
        if (waiting[i].match_man == match_man) return &waiting[i];
    return NULL;
}

uint32_t rt_bench_match_record_in(uint32_t match_man)
{
    return rt_bench_selection_on ? record_buffer(0) : match_man + BENCH_MATCH_MAN_RECORD;
}

void rt_bench_match_record_split(uint32_t match_man, uint32_t copied)
{
    if (!rt_bench_selection_on) return;
    Waiting *w = waiting_of(match_man);
    if (!copied) {                 /* no record: MATCH_MAN+0x3f keeps what it held, as in the original */
        if (w) w->match_man = 0;
        return;
    }
    uint32_t buffer = record_buffer(0), view = match_man + BENCH_MATCH_MAN_RECORD;
    memcpy(g_mem + view, g_mem + buffer, BENCH_SELECTION_METADATA);
    memcpy(g_mem + view + BENCH_SELECTION_METADATA, g_mem + buffer + BENCH_SELECTION_METADATA + 4 * EXTRA,
           BENCH_SELECTION_TAIL_BYTES);
    if (!w) {
        w = &waiting[waiting_next];
        waiting_next = (waiting_next + 1) % (sizeof waiting / sizeof *waiting);
    }
    w->match_man = match_man;
    w->club = rd32(g_mem, match_man + 0x2f);
    w->team = match_man_team(match_man);
    memcpy(w->ids, g_mem + buffer + BENCH_SELECTION_METADATA, sizeof w->ids);
}

uint32_t rt_bench_match_record_out(uint32_t match_man)
{
    if (!rt_bench_selection_on) return match_man + BENCH_MATCH_MAN_RECORD;
    uint32_t buffer = record_buffer(1), view = match_man + BENCH_MATCH_MAN_RECORD;
    uint32_t club = rd32(g_mem, match_man + 0x2f), team = match_man_team(match_man);
    Waiting *w = waiting_of(match_man);
    if (w && w->club == club && w->team == team) {
        memcpy(g_mem + buffer + BENCH_SELECTION_METADATA, w->ids, sizeof w->ids);
    } else {
        /* No copy of this side's record waits (a MATCH_MAN that init did not fill): the extra IDs that the
         * store holds now. 0x6dbb10 reaches here only with a club and a store (0x6dbb13, 0x6dbb20). */
        memset(g_mem + buffer, 0xff, WIDE);
        Cpu saved = cpu;
        cpu.ecx = rd32(g_mem, BENCH_SELECTION_GLOBAL);
        uint32_t args[3] = {club, buffer, team};
        rt_callback(COPY_RECORD, 3, args);
        if (rt_unwinding) return buffer;
        cpu = saved;
    }
    memcpy(g_mem + buffer, g_mem + view, BENCH_SELECTION_METADATA);
    memcpy(g_mem + buffer + BENCH_SELECTION_METADATA + 4 * EXTRA, g_mem + view + BENCH_SELECTION_METADATA,
           BENCH_SELECTION_TAIL_BYTES);
    return buffer;
}
