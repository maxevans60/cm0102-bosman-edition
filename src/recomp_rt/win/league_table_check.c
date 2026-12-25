/* A check of every league table (0.8.10, F535 follow-up). */
#include "win.h"
#include "league_table_check.h"
#include "options.h"
#include "rules.h"
#include "../rt.h"
#include "../rt_host.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_TABLE 0xadadfcu
#define COMP_SLOTS 0xadadf8u
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define NATIONS 0xae23a8u
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define SETTINGS 0xae3138u              /* the settings object: +4 & 7 the database size */
#define TODAY 0xae2c90u                 /* s16 day, s16 year */
#define ROW 0x3bu
#define MAX_ROWS 64

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int on(void)
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("RECOMP_TABLE_CHECK");
        v = !(e && !strcmp(e, "off"));
    }
    return v;
}

static int club_id(uint32_t club)
{
    uint32_t base = rd32(g_mem, CLUBS), n = rd32(g_mem, CLUB_COUNT);
    if (!readable(club) || !readable(base) || club < base || (club - base) % CLUB_SIZE) return -1;
    uint32_t i = (club - base) / CLUB_SIZE;
    return i < n ? (int)i : -1;
}

static FILE *out;
static int header_done;

static void settings_dump(FILE *f)
{
    uint32_t s = rd32(g_mem, SETTINGS);
    static const char *const size[] = {"0", "1", "2", "3", "4", "5", "6", "7"};
    fprintf(f, "  database size setting: %s (bits of settings +4 & 7)\n", readable(s) ? size[g_mem[s + 4u] & 7u] : "?");
    fprintf(f, "  clubs loaded: %u, nations loaded: %u\n", rd32(g_mem, CLUB_COUNT), rd32(g_mem, NATION_COUNT));
    uint32_t nat = rd32(g_mem, NATIONS), nn = rd32(g_mem, NATION_COUNT);
    fprintf(f, "  nation flag byte +284 (nation id:flag, flag not 0):");
    for (uint32_t i = 0; readable(nat) && i < nn && i < 400; i++) {
        uint8_t v = g_mem[nat + i * NATION_SIZE + 284u];
        if (v) fprintf(f, " %u:%u", i, v);
    }
    fprintf(f, "\n  rule options on:");
    for (int i = 0; i < rule_row_count; i++) {
        int n = rule_game_word(&rule_rows[i]);
        char word[16];
        if (!n) continue;
        rule_word(&rule_rows[i], n, word, sizeof word);
        fprintf(f, " %s=%s", rule_rows[i].key, word);
    }
    fprintf(f, "\n  settings:");
    for (int i = 0; i < OPT_COUNT; i++) {
        const char *vals = options_values((OptionId)i);
        if (!vals) continue;
        if (!strcmp(vals, "on|off")) fprintf(f, " %s=%s", options_name((OptionId)i), options_bool((OptionId)i) ? "on" : "off");
        else if (strchr(vals, '|')) fprintf(f, " %s=#%d", options_name((OptionId)i), options_enum((OptionId)i));
        else fprintf(f, " %s=%.40s", options_name((OptionId)i), options_string((OptionId)i));
    }
    fprintf(f, "\n");
}

static FILE *log_open(const char *when)
{
    if (!out) {
        char path[1100];
        snprintf(path, sizeof path, "%s/league-table-check.txt", win_user_dir);
        out = host_fopen(path, "a");
        if (!out) return NULL;
    }
    if (!header_done) {
        fprintf(out, "league table check, game date day %d of %d\n", (int16_t)rd16(g_mem, TODAY),
                (int16_t)rd16(g_mem, TODAY + 2u));
        settings_dump(out);
        header_done = 1;
    }
    fprintf(out, "[%s] game date day %d of %d\n", when, (int16_t)rd16(g_mem, TODAY), (int16_t)rd16(g_mem, TODAY + 2u));
    return out;
}

static int check_league(uint32_t league, const char *when)
{
    uint32_t table = rd32(g_mem, league + 0xb1u), rec = rd32(g_mem, league + 4u);
    int rows = (int16_t)rd16(g_mem, league + 0x3eu);
    if (!readable(table) || !readable(rec) || rows < 2 || rows > MAX_ROWS) return 0;
    int bad[MAX_ROWS], nbad = 0;
    uint32_t seen[MAX_ROWS];
    for (int i = 0; i < rows; i++) {
        uint32_t club = rd32(g_mem, table + ROW * (uint32_t)i);
        seen[i] = club;
        int dup = 0;
        for (int j = 0; j < i; j++) dup |= club && seen[j] == club;
        if (club_id(club) < 0 || rd32(g_mem, club + 0x57u) != rec || dup) bad[nbad++] = i;
    }
    uint32_t count = rd32(g_mem, CLUB_COUNT), base = rd32(g_mem, CLUBS);
    int missing[MAX_ROWS], nmiss = 0, members = 0;
    for (uint32_t i = 0; readable(base) && i < count; i++) {
        uint32_t club = base + CLUB_SIZE * i;
        if (rd32(g_mem, club + 0x57u) != rec) continue;
        members++;
        int found = 0;
        for (int r = 0; r < rows; r++) found |= rd32(g_mem, table + ROW * (uint32_t)r) == club;
        if (!found && nmiss < MAX_ROWS) missing[nmiss++] = (int)i;
    }
    /* Tables of national sides (qualifiers) hold no club of the record. */
    if (!members) return 0;
    if (members > rows) nmiss = 0;
    if (!nbad && !nmiss) return 0;
    FILE *f = log_open(when);
    if (!f) return 1;
    fprintf(f, "  division %.50s (record at 0x%x, edition %d): %d rows, %d clubs hold the division\n", win_str(rec + 4u), rec,
            (int16_t)rd16(g_mem, league + 0x40u), rows, members);
    for (int k = 0; k < nbad; k++) {
        uint32_t club = rd32(g_mem, table + ROW * (uint32_t)bad[k]);
        int id = club_id(club);
        fprintf(f, "    row %d is empty or wrong: club pointer 0x%x, club id %d (%.50s), division record 0x%x, games %d\n",
                bad[k] + 1, club, id, id >= 0 ? win_str(club + 4u) : "none", id >= 0 ? rd32(g_mem, club + 0x57u) : 0u,
                g_mem[table + ROW * (uint32_t)bad[k] + 0x11u]);
    }
    for (int k = 0; k < nmiss; k++)
        fprintf(f, "    club id %d (%.50s) holds the division and has no row\n", missing[k],
                win_str(base + CLUB_SIZE * (uint32_t)missing[k] + 4u));
    fprintf(f, "    club ids in the rows:");
    for (int i = 0; i < rows; i++) fprintf(f, " %d", club_id(seen[i]));
    fprintf(f, "\n");
    fflush(f);
    fprintf(stderr, "recomp: league table check: %.50s has %d empty rows and %d clubs with no row (league-table-check.txt)\n",
            win_str(rec + 4u), nbad, nmiss);
    return 1;
}

static int check_all(const char *when)
{
    if (!on()) return 0;
    uint32_t comps = rd32(g_mem, COMP_TABLE), slots = rd32(g_mem, COMP_SLOTS);
    if (!readable(comps) || slots > 100000u) return 0;
    int bad = 0, tables = 0;
    for (uint32_t id = 0; id < slots; id++) {
        uint32_t c = rd32(g_mem, comps + 4u * id);
        if (readable(c) && g_mem[c + 0x43u] == 2) { bad += check_league(c, when); tables++; }
    }
    fprintf(stderr, "recomp: league table check (%s): %d leagues read, %d with a problem\n", when, tables, bad);
    return bad;
}

/* A hash of the editions of all leagues with a table: it changes when a season starts. */
static uint32_t editions(void)
{
    uint32_t comps = rd32(g_mem, COMP_TABLE), slots = rd32(g_mem, COMP_SLOTS), h = 17;
    if (!readable(comps) || slots > 100000u) return 0;
    for (uint32_t id = 0; id < slots; id++) {
        uint32_t c = rd32(g_mem, comps + 4u * id);
        if (readable(c) && g_mem[c + 0x43u] == 2) h = h * 31u + (uint32_t)(int16_t)rd16(g_mem, c + 0x40u) + id;
    }
    return h;
}

static uint32_t last_hash;
static int armed, again;

void league_table_check_new_game(void)
{
    if (!on()) return;
    check_all("end of new game setup");
    last_hash = editions();
    armed = 1;
    again = 0;
}

void league_table_check_turn(void)
{
    if (!armed || !on()) return;
    uint32_t h = editions();
    if (h != last_hash) {
        last_hash = h;
        check_all("first day of a season");
        again = 1;                      /* the tables may fill one turn later: check once more */
    } else if (again) {
        again = 0;
        check_all("day after the start of a season");
    }
}

/* RECOMP_TABLE_CHECK=load (a test aid): the check also runs when a save loads, before the repair of league_blank_row.c. */
void league_table_check_load(void)
{
    const char *e = getenv("RECOMP_TABLE_CHECK");
    if (e && !strcmp(e, "load")) check_all("load");
}

void league_table_check_reset(void)
{
    armed = again = 0;
    last_hash = 0;
    header_done = 0;
}
