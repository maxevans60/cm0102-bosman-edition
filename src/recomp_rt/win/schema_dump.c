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

static void write_dump(const char *dir)
{
    host_mkdir(dir);
    FILE *list = open_in(dir, "tables.tsv", "w");
    if (!list) return;
    fprintf(list, "name\taddress\tcount\tsize\tbytes\n");
    for (size_t i = 0; i < sizeof tables / sizeof tables[0]; i++) {
        uint32_t base = rd32(g_mem, tables[i].table);
        int32_t count = (int32_t)rd32(g_mem, tables[i].count);
        fprintf(list, "%s\t%u\t%d\t%u\t%s\n", tables[i].name, base, count, tables[i].size,
                tables[i].bytes ? tables[i].bytes : tables[i].name);
        if (tables[i].bytes || !base || count <= 0) continue;
        char name[64];
        snprintf(name, sizeof name, "%s.bin", tables[i].name);
        FILE *f = open_in(dir, name, "wb");
        if (!f) continue;
        fwrite(g_mem + base, tables[i].size, (size_t)count, f);
        fclose(f);
    }
    fclose(list);
    write_shown(dir);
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
