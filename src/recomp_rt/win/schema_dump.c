/* Table dump for the check of the schema file (Bosman Editor slice 1, tests/schema/save_check.py). Test runs only:
 * without RECOMP_SCHEMA_DUMP the entry point returns at once and changes nothing. It only reads the game's memory.
 *
 * RECOMP_SCHEMA_DUMP=<folder>: when the original's load of a save, load_game_data 0x82a9c0, returns with success
 * (season.c load_game, before the repairs of the Bosman Edition that follow it), the runtime writes for each table of
 * the database the bytes of its rows as the load left them, then the program ends with code 0. The check reads the
 * same save through schema.json and compares the two.
 *   tables.tsv    name, the address of the first row, the row count, the record size (one line per table pointer
 *                 below; the pointers into a shared array, the national clubs, the nation comps and the nation comp
 *                 history, have lines of their own with the same bytes file as their array)
 *   <name>.bin    the rows of the table: count * size bytes. A link holds a pointer of the game (a row address), 0
 *                 or an id, as the load left it.
 *   shown.bin     31 bytes a staff row: attributes 1 to 31 as the profile shows them (write_shown).
 *   np_shown.bin  12 bytes a staff row: non-player attributes 1 to 12 as the staff profile shows them
 *                 (write_np_shown).
 *   wages.bin     12 bytes a staff row: the main and loan contract index and the wage of the contract that the game's
 *                 get_contract returns (write_wages).
 *   done.txt      written last.
 * The pointers and counts are the globals of include/database.h (DAT_00ae23a4 and the rest), which the original's load
 * sets for a save as for a new game. */
#include "win.h"
#include "../host.h"

#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const struct {
    const char *name;
    uint32_t table, count, size;
    const char *bytes;            /* the .bin file: NULL for its own */
} tables[] = {
    {"club", 0xae23b4u, 0xae235cu, 0x245u, NULL},
    {"nat_club", 0xae23b8u, 0xae2360u, 0x245u, "club"},
    {"colour", 0xae23ecu, 0xae2394u, 0x3au, NULL},
    {"continent", 0xae23a4u, 0xae234cu, 0xc6u, NULL},
    {"nation", 0xae23a8u, 0xae2350u, 0x122u, NULL},
    {"stadium", 0xae23b0u, 0xae2358u, 0x4eu, NULL},
    {"staff", 0xae23bcu, 0xae2364u, 0x6eu, NULL},
    {"official", 0xae23e8u, 0xae2390u, 0x2bu, NULL},
    {"non_player", 0xae23c0u, 0xae2368u, 0x44u, NULL},
    {"player", 0xae23c4u, 0xae236cu, 0x46u, NULL},
    {"staff_comp", 0xae23e0u, 0xae2388u, 0x65u, NULL},
    {"club_comp", 0xae23d0u, 0xae2378u, 0x6bu, NULL},
    {"nation_comp", 0xae23d8u, 0xae2380u, 0x6bu, "club_comp"},
    {"first_name", 0xae23f0u, 0xae2398u, 0x3cu, NULL},
    {"second_name", 0xae23f4u, 0xae239cu, 0x3cu, NULL},
    {"common_name", 0xae23f8u, 0xae23a0u, 0x3cu, NULL},
    {"staff_history", 0xae23ccu, 0xae2374u, 0x11u, NULL},
    {"staff_comp_history", 0xae23e4u, 0xae238cu, 0x3au, NULL},
    {"comp_history", 0xae23d4u, 0xae237cu, 0x1au, NULL},
    {"nation_comp_history", 0xae23dcu, 0xae2384u, 0x1au, "comp_history"},
    {"city", 0xae23acu, 0xae2354u, 0x38u, NULL},
    {"preferences", 0xae23c8u, 0xae2370u, 0x34u, NULL},
};

/* Slice 3: the save parts that the game keeps outside the database tables. With O = [object], each array
 * is at [O + at] (deref 1) or [[O] + at] (deref 2); its count is the s32 at count_at, or the s32 at
 * O + count_off when count_at is 0. links: "rows" when the game keeps the save's values (the
 * check reads them as rows), "pointers" when the load turns them into pointers. */
static const struct {
    const char *name;
    uint32_t object, at, count_at, count_off, size;
    int deref;
    const char *links;
} parts[] = {
    /* finance.dat: FinanceTable* at 0xae2a38 (0x82c770), its array at +0 (0x59a4ca), count all clubs */
    {"finance", 0xae2a38u, 0, 0xae235cu, 0, 0x167u, 1, "rows"},
};

static FILE *open_in(const char *dir, const char *name, const char *mode);

/* A buffer that grows, for the sections the dump builds from several places. */
typedef struct {
    uint8_t *bytes;
    size_t len, room;
    int32_t count;
} blob_t;

static int blob_failed;          /* a section that did not fit in memory: the dump is not written */

static int blob_add(blob_t *b, const void *src, size_t n)
{
    if (b->len + n > b->room) {
        size_t room = (b->len + n) * 2 + 4096;
        uint8_t *p = realloc(b->bytes, room);
        if (!p) {
            blob_failed = 1;
            return 0;
        }
        b->bytes = p;
        b->room = room;
    }
    memcpy(b->bytes + b->len, src, n);
    b->len += n;
    return 1;
}

/* One table of the dump from a buffer: a line in tables.tsv and <name>.bin (':' and '/' become '_'). */
static void put_blob(FILE *list, const char *dir, const char *name, uint32_t size, blob_t *b)
{
    char file[128];
    snprintf(file, sizeof file, "%s", name);
    for (char *c = file; *c; c++) if (*c == ':' || *c == '/') *c = '_';
    fprintf(list, "%s\t0\t%d\t%u\t%s\trows\n", name, b->count, size, file);
    char path[160];
    snprintf(path, sizeof path, "%s.bin", file);
    FILE *f = open_in(dir, path, "wb");
    if (!f || (b->len && fwrite(b->bytes, 1, b->len, f) != b->len)) blob_failed = 1;
    if (f) fclose(f);
    free(b->bytes);
    memset(b, 0, sizeof *b);
}

static void blob_array(blob_t *b, uint32_t base, int32_t count, uint32_t size)
{
    b->count = count > 0 && base ? count : 0;
    if (b->count) blob_add(b, g_mem + base, (size_t)count * size);
}

/* contract.dat: M = [0xae1050] (load_game_data 0x82c7ea). The arrays as the load left them (0x4db5c0); the offer
 * lists are LLISTs (0x68d020): +0 u16 count, +2 the first node; a node holds the record pointer at +0 and the next
 * node at +6 (0x68d1b0). The version byte is not kept. */
static void dump_contracts(FILE *list, const char *dir)
{
    uint32_t m = rd32(g_mem, 0xae1050u);
    blob_t b = {0};
    if (!m) return;
    blob_array(&b, rd32(g_mem, m + 0x28), (int32_t)rd32(g_mem, m + 0x2c), 0x15);
    put_blob(list, dir, "contract.dat:squad_status_offers", 0x15, &b);
    blob_array(&b, rd32(g_mem, m + 0x00), (int32_t)rd32(g_mem, m + 0x08), 0x50);
    put_blob(list, dir, "contract.dat:contracts", 0x50, &b);
    blob_array(&b, rd32(g_mem, m + 0x0c), (int32_t)rd32(g_mem, m + 0x14), 0x0e);
    put_blob(list, dir, "contract.dat:decision_dates", 0x0e, &b);
    blob_add(&b, g_mem + m + 0x18, 4);
    b.count = 1;
    put_blob(list, dir, "contract.dat:current_decision", 4, &b);
    static const char *const names[2] = {"contract.dat:offers", "contract.dat:held_offers"};
    for (int k = 0; k < 2; k++) {
        uint32_t l = rd32(g_mem, m + 0x34 + 4u * (uint32_t)k);
        if (l) {
            uint32_t node = rd32(g_mem, l + 2);
            for (int guard = 0; node && guard < 65536; guard++) {
                uint32_t rec = rd32(g_mem, node);
                if (rec) {
                    blob_add(&b, g_mem + rec, 0x6f);
                    b.count++;
                }
                node = rd32(g_mem, node + 6);
            }
            if (b.count != (int32_t)(g_mem[l] | g_mem[l + 1] << 8)) {
                blob_failed = 1;
                fprintf(stderr, "recomp: schema dump: offer list %d holds %d nodes, its count says %d\n", k, b.count,
                        g_mem[l] | g_mem[l + 1] << 8);
            }
        }
        put_blob(list, dir, names[k], 0x6f, &b);
    }
}

/* scout_manager.dat: M = [0xb74448] (load_game_data 0x82bb34). Searches: [M+0], count [M+8], 0x2b0 bytes each. The
 * save writes a search field by field (0x7b2360) in another order than memory: each run below is (file offset,
 * memory offset, bytes) of the 0x1f2-byte head. The results are at [search+0x1ee], count search+0x1f6 (0x7b2909);
 * the tail is search+0x1fa (0x7b29a9 .. 0x7b2ad5); the club table [search+0x170] (0x7b2b69) only when the assigned
 * club search+0x190 is a row (0x7b2b4d). Requests [M+0x5c], count [M+0x64]; the selected lists M+0x4c. */
static const struct { uint16_t file, mem, n; } search_runs[] = {
    {0x000, 0x000, 0x170}, {0x170, 0x174, 0x18}, {0x188, 0x190, 4}, {0x18c, 0x18c, 4},
    {0x190, 0x194, 0x11},  {0x1a1, 0x1ad, 8},    {0x1a9, 0x1a5, 8}, {0x1b1, 0x1b5, 0x39}, {0x1ea, 0x1f2, 8},
};

static void dump_scouts(FILE *list, const char *dir)
{
    uint32_t m = rd32(g_mem, 0xb74448u);
    blob_t head = {0}, results = {0}, tail = {0}, table = {0}, slots = {0}, b = {0};
    if (!m) return;
    uint32_t searches = rd32(g_mem, m);
    int32_t n = (int32_t)rd32(g_mem, m + 8);
    for (int32_t i = 0; searches && i < n; i++) {
        uint32_t s = searches + (uint32_t)i * 0x2b0u;
        uint8_t rec[0x1f2];
        for (size_t k = 0; k < sizeof search_runs / sizeof search_runs[0]; k++)
            memcpy(rec + search_runs[k].file, g_mem + s + search_runs[k].mem, search_runs[k].n);
        blob_add(&head, rec, sizeof rec);
        head.count++;
        uint32_t res = rd32(g_mem, s + 0x1ee);
        int32_t rn = (int32_t)rd32(g_mem, s + 0x1f6);
        if (rn > (int32_t)rd32(g_mem, s + 0x1f2)) {          /* more results than the load made room for */
            fprintf(stderr, "recomp: schema dump: search %d holds %d results, room for %d\n", i, rn,
                    (int32_t)rd32(g_mem, s + 0x1f2));
            blob_failed = 1;
            rn = 0;
        }
        if (res && rn > 0) {
            blob_add(&results, g_mem + res, (size_t)rn * 0x2d);
            results.count += rn;
        }
        blob_add(&tail, g_mem + s + 0x1fa, 0xb6);
        tail.count++;
        uint32_t ct = rd32(g_mem, s + 0x170);
        if ((int32_t)rd32(g_mem, s + 0x190) >= 0 && ct) {
            blob_add(&table, g_mem + ct, 4);
            table.count++;
            blob_add(&slots, g_mem + ct + 4, 50 * 0x1a2);
            slots.count += 50;
        }
    }
    put_blob(list, dir, "scout_manager.dat:searches/search", 0x1f2, &head);
    put_blob(list, dir, "scout_manager.dat:searches/results", 0x2d, &results);
    put_blob(list, dir, "scout_manager.dat:searches/tail", 0xb6, &tail);
    put_blob(list, dir, "scout_manager.dat:searches/club_table", 4, &table);
    put_blob(list, dir, "scout_manager.dat:searches/club_slots", 0x1a2, &slots);
    blob_array(&b, rd32(g_mem, m + 0x5c), (int32_t)rd32(g_mem, m + 0x64), 0x11);
    put_blob(list, dir, "scout_manager.dat:requests", 0x11, &b);
    blob_add(&b, g_mem + m + 0x4c, 16);
    b.count = 1;
    put_blob(list, dir, "scout_manager.dat:selected_lists", 16, &b);
}

static FILE *open_in(const char *dir, const char *name, const char *mode)
{
    char path[1200];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = host_fopen(path, mode);
    if (!f) fprintf(stderr, "recomp: schema dump: cannot write %s\n", path);
    return f;
}

/* shown.bin: for each staff row, 31 bytes: attributes 1 to 31 as the player's profile shows them, from the getter
 * 0x543540 (staff, player data, attribute), which the profile 0x87a510 calls for its cells. 0 for a row with no
 * player data. Bosman Editor's search test compares its ratings with these. */
static void write_shown(const char *dir)
{
    uint32_t staff = rd32(g_mem, 0xae23bcu);
    int32_t count = (int32_t)rd32(g_mem, 0xae2364u);
    if (!staff || count <= 0) return;
    FILE *f = open_in(dir, "shown.bin", "wb");
    if (!f) return;
    for (int32_t r = 0; r < count; r++) {
        uint32_t s = staff + (uint32_t)r * 0x6eu, player = rd32(g_mem, s + 0x61);
        uint8_t row[31] = {0};
        for (uint32_t k = 1; player && k <= 31; k++) {
            uint32_t a[3] = {s, player, k};
            Cpu saved = cpu;
            row[k - 1] = (uint8_t)rt_callback(0x543540u, 3, a);
            if (!rt_unwinding) cpu = saved;
        }
        fwrite(row, 1, sizeof row, f);
    }
    fclose(f);
}

/* np_shown.bin: for each staff row, 12 bytes: the non-player attributes 1 to 12 as the staff profile shows them,
 * from staff_compute_non_player_attribute 0x543fd0 (staff, non-player data, attribute), which the Profile tab
 * 0x87a510 calls for its cells (0x87ada2). Attributes 1 and 4 (Adaptability, Determination) come from the staff
 * record (+0x56, +0x58), the rest from the non-player data. 0 for a row with no non-player data (0x543fd0 would
 * open an error box). Bosman Editor's non-player
 * attribute test compares its ratings with these (docs/research/2026-12-23-non-player-attributes.md). */
static void write_np_shown(const char *dir)
{
    uint32_t staff = rd32(g_mem, 0xae23bcu);
    int32_t count = (int32_t)rd32(g_mem, 0xae2364u);
    if (!staff || count <= 0) return;
    FILE *f = open_in(dir, "np_shown.bin", "wb");
    if (!f) return;
    for (int32_t r = 0; r < count; r++) {
        uint32_t s = staff + (uint32_t)r * 0x6eu, np = rd32(g_mem, s + 0x69);
        uint8_t row[12] = {0};
        for (uint32_t k = 1; np && k <= 12; k++) {
            uint32_t a[3] = {s, np, k};
            Cpu saved = cpu;
            row[k - 1] = (uint8_t)rt_callback(0x543fd0u, 3, a);
            if (!rt_unwinding) cpu = saved;
        }
        fwrite(row, 1, sizeof row, f);
    }
    fclose(f);
}

/* wages.bin: for each staff row, three s32: the main contract index ([0xae2d0c] + id * 0x4f + 0), the loan contract
 * index (+4), and the weekly wage +0xc of the contract that CONTRACT_MANAGER::get_contract 0x4cf5a0 (thiscall, this
 * [0xae1050], staff) returns, or INT32_MIN when it returns none. Bosman Editor's wage test
 * compares its wage column with these. */
static void write_wages(const char *dir)
{
    uint32_t staff = rd32(g_mem, 0xae23bcu), links = rd32(g_mem, 0xae2d0cu), manager = rd32(g_mem, 0xae1050u);
    int32_t count = (int32_t)rd32(g_mem, 0xae2364u);
    if (!staff || !links || !manager || count <= 0) {
        fprintf(stderr, "recomp: schema dump: no contract links for wages.bin\n");
        return;
    }
    FILE *f = open_in(dir, "wages.bin", "wb");
    if (!f) return;
    for (int32_t r = 0; r < count; r++) {
        uint32_t s = staff + (uint32_t)r * 0x6eu, id = rd32(g_mem, s);
        int32_t row[3] = {-1, -1, INT32_MIN};
        if ((int32_t)id >= 0 && (int32_t)id < count) {
            row[0] = (int32_t)rd32(g_mem, links + id * 0x4fu);
            row[1] = (int32_t)rd32(g_mem, links + id * 0x4fu + 4u);
        }
        Cpu saved = cpu;
        cpu.ecx = manager;
        uint32_t a[1] = {s};
        uint32_t c = rt_callback(0x4cf5a0u, 1, a);
        if (!rt_unwinding) cpu = saved;
        if (c) row[2] = (int32_t)rd32(g_mem, c + 0xcu);
        fwrite(row, 4, 3, f);
    }
    fclose(f);
}

static void write_dump(const char *dir)
{
    host_mkdir(dir);
    FILE *list = open_in(dir, "tables.tsv", "w");
    if (!list) return;
    fprintf(list, "name\taddress\tcount\tsize\tbytes\tlinks\n");
    for (size_t i = 0; i < sizeof tables / sizeof tables[0]; i++) {
        uint32_t base = rd32(g_mem, tables[i].table);
        int32_t count = (int32_t)rd32(g_mem, tables[i].count);
        fprintf(list, "%s\t%u\t%d\t%u\t%s\tpointers\n", tables[i].name, base, count, tables[i].size,
                tables[i].bytes ? tables[i].bytes : tables[i].name);
        if (tables[i].bytes || !base || count <= 0) continue;
        char name[64];
        snprintf(name, sizeof name, "%s.bin", tables[i].name);
        FILE *f = open_in(dir, name, "wb");
        if (!f) continue;
        fwrite(g_mem + base, tables[i].size, (size_t)count, f);
        fclose(f);
    }
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) {
        uint32_t object = rd32(g_mem, parts[i].object);
        uint32_t base = 0;
        int32_t count = 0;
        if (object) {
            base = parts[i].deref == 2 ? rd32(g_mem, rd32(g_mem, object) + parts[i].at) : rd32(g_mem, object + parts[i].at);
            count = (int32_t)(parts[i].count_at ? rd32(g_mem, parts[i].count_at)
                                                : rd32(g_mem, object + parts[i].count_off));
        }
        fprintf(list, "%s\t%u\t%d\t%u\t%s\t%s\n", parts[i].name, base, count, parts[i].size, parts[i].name,
                parts[i].links);
        if (!base || count <= 0) continue;
        char name[96];
        snprintf(name, sizeof name, "%s.bin", parts[i].name);
        for (char *c = name; *c; c++) if (*c == ':') *c = '_';
        FILE *f = open_in(dir, name, "wb");
        if (!f) continue;
        fwrite(g_mem + base, parts[i].size, (size_t)count, f);
        fclose(f);
    }
    dump_contracts(list, dir);
    dump_scouts(list, dir);
    fclose(list);
    write_shown(dir);
    write_np_shown(dir);
    write_wages(dir);
    if (blob_failed) {          /* no done.txt: the check fails instead of comparing a part dump */
        fprintf(stderr, "recomp: schema dump: a save part section could not be dumped\n");
        return;
    }
    FILE *f = open_in(dir, "done.txt", "w");
    if (f) {
        fprintf(f, "done\n");
        fclose(f);
    }
    fprintf(stderr, "recomp: schema dump written to %s\n", dir);
}

/* Without RECOMP_SCHEMA_DUMP it returns at once. With it, it writes the dump and ends the program. */
void schema_dump_loaded(void)
{
    const char *dir = getenv("RECOMP_SCHEMA_DUMP");
    if (!dir || !*dir) return;
    write_dump(dir);
    if (rt_on_fatal) rt_on_fatal();
    SDL_Quit();
    exit(0);
}
