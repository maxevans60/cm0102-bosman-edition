/* Researched style marks in the game (issue 289 slice 1, style_marks.h). Nothing in the game reads them yet.
 *
 * A new game: database_player_initialisation 0x535a80 (one caller, create_game 0x828110) fills each blank style value
 * of a non-player record (database_player_initialisation, Ghidra lines 1771..1825: Directness +0x13 when 0, and for a
 * manager at a club of reputation over 6250 each of +0x0e, +0x13, +0x1b, +0x1f that is not 1 to 20), and its other
 * blanks copy a random staff record (lines 1854..1894). So the marks come from the table as the load of the database
 * files leaves it, before 0x535a80 runs.
 *
 * A reused record: player_regen_regenerate_as_non_player 0x7ab340, stdcall (staff), keeps the non-player record of
 * the staff row (+0x69) and gives the row a new person (names, date of birth, ability), so the record loses its marks.
 * A spare record: PLAYER_REGEN keeps a list of non-player records with no person (+0x1c, count +0x20). A retiring
 * player with no record (process_retirements 0x7a59e0), a person of the regen queue (process_regen_queue 0x7a65d0)
 * and a contract offer (CONTRACT_MANAGER::resolve_contract_offers 0x4ce4e0, through take_spare_non_player_record
 * 0x7a6e30) take the first record of the list and remove it with remove_spare_non_player_record 0x7a82b0. The record
 * keeps the style values of its last person: in a season from start.sav, Kahn took Rehhagel's record. So a record
 * removed from the list loses its marks.
 * A shared record: Shortlist_Manager::value_player_for_club 0x840d80 gives a club manager with no record a random
 * record of the table, which another person keeps too. The marks stay: they are the other
 * person's, and a record holds one set of style values for both.
 *
 * A load: the part of the save (season.c), else the database files whose people fit the game (database_of_game, 0.8.11;
 * before, the files of settings.txt, which name the next new game's database and can be another). The load of the
 * database files renumbers the staff and non-player rows (database_trim_staff_tables 0x524d70 drops the people of
 * nations that are not loaded), so a person is found by first and second name, with the day of birth when two people
 * share the names (style_db_marks).
 * A record reused before the save has its new person's names and finds no one, or a namesake. In start.sav, 2,028 of
 * the 2,427 people with a non-player record find a person this way, and the 896 found once by names and day get the
 * marks of their database record. The 407 whose names the database lacks get none. A record of
 * two staff rows (8 in start.sav, for example Kahn's) gets the marks of both people.
 *
 * Test log: RECOMP_STYLE_MARKS_LOG=1 prints the counts at a new game and a load, and each reused record. */
#include "win.h"
#include "style_marks.h"
#include "dbfolders.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define NP_TABLE 0xae23c0u
#define NP_COUNT 0xae2368u
#define STAFF_SIZE 0x6eu
#define STAFF_FIRST 0x04u
#define STAFF_SECOND 0x08u
#define STAFF_BORN_DAY 0x10u
#define STAFF_NON_PLAYER 0x69u

static int log_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_STYLE_MARKS_LOG");
        on = v && *v && strcmp(v, "0");
    }
    return on;
}

/* The count of the game's non-player table; 0 when it has none. */
static uint32_t np_count(void)
{
    int32_t n = (int32_t)rd32(g_mem, NP_COUNT);
    return rd32(g_mem, NP_TABLE) && n > 0 ? (uint32_t)n : 0;
}

/* The index of a non-player record in the game's table, or -1. */
static int64_t np_index(uint32_t record)
{
    uint32_t base = rd32(g_mem, NP_TABLE);
    if (!record || !base || record < base || (record - base) % STYLE_ROW) return -1;
    uint32_t i = (record - base) / STYLE_ROW;
    return i < np_count() ? (int64_t)i : -1;
}

static void log_counts(const char *when)
{
    if (!log_on()) return;
    fprintf(stderr, "recomp: style marks: %s, %u records, researched Attacking %u, Directness %u, Motivating %u, "
            "Pressing %u\n", when, style_marks_count(), style_marks_total(0), style_marks_total(1),
            style_marks_total(2), style_marks_total(3));
}

void o_00535a80(void);

/* database_player_initialisation, cdecl (game date). */
RT_WRAP(00535a80, player_setup)
{
    uint32_t n = np_count();
    if (!style_marks_from_rows(n ? g_mem + rd32(g_mem, NP_TABLE) : NULL, n, STYLE_ROW)) {
        style_marks_reset();
        fprintf(stderr, "recomp: style marks: no memory for %u records; the game has no marks\n", n);
    }
    log_counts("new game");
    o_00535a80();
}

void style_marks_reused(uint32_t staff)
{
    if (!staff || !style_marks_needed()) return;
    int64_t i = np_index(rd32(g_mem, staff + STAFF_NON_PLAYER));
    if (i < 0) return;
    uint8_t old = style_marks_clear((uint32_t)i);
    if (log_on())
        fprintf(stderr, "recomp: style marks: record %lld reused for a new person, marks 0x%x cleared\n", (long long)i,
                old);
}

int style_marks_spare(uint32_t regen, uint32_t id)
{
    if (!regen || !style_marks_needed()) return 0;
    uint32_t rows = rd32(g_mem, regen + 0x1c);
    int32_t n = (int32_t)rd32(g_mem, regen + 0x20);
    for (int32_t i = 0; rows && i < n; i++)
        if (rd32(g_mem, rows + (uint32_t)i * 16) == id) return 1;
    return 0;
}

void style_marks_spare_taken(uint32_t id)
{
    if (id >= np_count()) return;
    uint8_t old = style_marks_clear(id);
    if (log_on())
        fprintf(stderr, "recomp: style marks: spare record %u taken for a new person, marks 0x%x cleared\n", id, old);
}

/* The score of the database files against the people of the loaded game (style_db_score). */
static StyleDbScore score_of(const StyleDb *db)
{
    StyleDbScore sc = {0, 0};
    uint32_t staff_n = (uint32_t)rd32(g_mem, STAFF_COUNT), base = rd32(g_mem, STAFF_TABLE);
    for (uint32_t s = 0; base && (int32_t)staff_n > 0 && s < staff_n; s++) {
        uint32_t staff = base + s * STAFF_SIZE;
        uint32_t record = rd32(g_mem, staff + STAFF_NON_PLAYER);
        uint32_t first = rd32(g_mem, staff + STAFF_FIRST), second = rd32(g_mem, staff + STAFF_SECOND);
        if (np_index(record) < 0 || !first || !second) continue;
        style_db_score(db, g_mem + first, g_mem + second, (int16_t)rd16(g_mem, staff + STAFF_BORN_DAY),
                       g_mem + record, &sc);
    }
    return sc;
}

#define CANDIDATES (4 + DBFOLDER_MAX)

/* The folders of database files that a save can come from: the data set of settings.txt first (the game's Data when it
 * names none), then the game's Data, its folders Data-3.9.60 and Data-3.9.65, and each usable folder of Databases. */
static int candidates(char dirs[][1100], const char *data)
{
    int n = 0;
    const char *set = win_data_set_dir();
    snprintf(dirs[n++], 1100, "%s", set && set[0] ? set : data);
    if (set && set[0]) snprintf(dirs[n++], 1100, "%s", data);
    static const char *const versions[] = {"Data-3.9.60", "Data-3.9.65"};
    HostDir *d = host_opendir(win_game_dir);
    const char *e;
    while (d && (e = host_readdir(d)))
        for (int v = 0; v < 2 && n < CANDIDATES; v++)
            if (!strcasecmp(e, versions[v])) snprintf(dirs[n++], 1100, "%s/%s", win_game_dir, e);
    if (d) host_closedir(d);
    static char names[DBFOLDER_MAX][DBFOLDER_NAME];
    int k = dbfolders_list(win_databases_root(), names, DBFOLDER_MAX);
    for (int i = 0; i < k && n < CANDIDATES; i++)
        if (dbfolders_path(win_databases_root(), names[i], dirs[n], 1100)) n++;
    /* One folder once: the real path of each, the first stays. */
    for (int i = 0; i < n; i++) {
        char real[1100];
        if (host_realpath(dirs[i], real, sizeof real)) snprintf(dirs[i], 1100, "%s", real);
    }
    int out = 0;
    for (int i = 0; i < n; i++) {
        int seen = 0;
        for (int j = 0; j < out && !seen; j++) seen = !strcmp(dirs[j], dirs[i]);
        if (!seen && out != i) memcpy(dirs[out], dirs[i], 1100);
        out += !seen;
    }
    return out;
}

static char data_real[1100];         /* the game's Data, as candidates() writes it */

static const char *last_part(const char *path)
{
    if (!strcmp(path, data_real)) return "the game's Data";
    const char *s = strrchr(path, '/'), *b = strrchr(path, '\\');
    if (b && (!s || b > s)) s = b;
    return s && s[1] ? s + 1 : path;
}

/* The database files of the loaded game (0.8.11): the files of settings.txt name the next new game's database, not the
 * save's, so each folder of candidates() is scored against the people of the game (style_marks.h) and the best that
 * fits is taken. When none fits, the people of the files are gone from the game and nothing can tell its database:
 * the files of settings.txt stay, as before 0.8.11. NULL when no folder can be read; *chosen names the folder. */
static StyleDb *database_of_game(const char *data, char *chosen, size_t room, char *reason, size_t reason_room)
{
    static char dirs[CANDIDATES][1100];
    int n = candidates(dirs, data);
    if (!host_realpath(data, data_real, sizeof data_real)) snprintf(data_real, sizeof data_real, "%s", data);
    StyleDb *best = NULL, *first = NULL;
    StyleDbScore best_sc = {0, 0}, first_sc = {0, 0};
    int best_i = -1;
    for (int i = 0; i < n; i++) {
        char why[200] = "";
        StyleDb *db = style_db_read(dirs[i], strcmp(dirs[i], data) ? data : NULL, why, sizeof why);
        if (!db) {
            if (i == 0) snprintf(reason, reason_room, "%s", why);
            continue;
        }
        StyleDbScore sc = score_of(db);
        fprintf(stderr, "recomp: style marks: database %s%s: %u of %u researched values of its people are those of the "
                "game\n", i == 0 ? "of settings.txt, " : "", last_part(dirs[i]), sc.agree, sc.compared);
        if (i == 0) first = db, first_sc = sc;
        if (best_i < 0 ? style_db_fits(&sc) : style_db_better(&sc, &best_sc)) {
            if (best && best != first) style_db_free(best);
            best = db, best_sc = sc, best_i = i;
        } else if (db != first) {
            style_db_free(db);
        }
    }
    if (best) {
        if (first && first != best) style_db_free(first);
        snprintf(chosen, room, "%s%s", best_i == 0 ? "of settings.txt, " : "", last_part(dirs[best_i]));
        if (best_i > 0)
            fprintf(stderr, "recomp: style marks: the people of the game fit the database %s, not the one of "
                    "settings.txt (%u of %u values agree)\n", last_part(dirs[best_i]), best_sc.agree, best_sc.compared);
        return best;
    }
    if (first) {
        snprintf(chosen, room, "of settings.txt, %s", last_part(dirs[0]));
        fprintf(stderr, "recomp: style marks: the people of the game fit no database (%u of %u values agree with the "
                "one of settings.txt); its files are used unchecked\n", first_sc.agree, first_sc.compared);
    }
    return first;
}

/* The marks of a loaded game without a fitting part (marks 1), and the first-day list of a save without one (slice 5,
 * Q698): from the database files of the game (database_of_game). */
static void from_database(const char *why, int marks)
{
    char data[1100], reason[200] = "no database", chosen[1200] = "";
    snprintf(data, sizeof data, "%s/Data", win_game_dir);
    StyleDb *db = database_of_game(data, chosen, sizeof chosen, reason, sizeof reason);
    if (!db) {
        if (marks) style_marks_drop();          /* a list of the save stays */
        fprintf(stderr, "recomp: style marks: %s, and the database files cannot be read (%s); the game has no "
                "%s\n", why, reason, marks ? "marks" : "first-day list");
        return;
    }
    if (!style_list_source()) {
        uint32_t ln = 0;
        const StyleFirstDay *l = style_db_list(db, &ln);
        if (!style_list_set(l, ln, STYLE_FROM_DATABASE))
            fprintf(stderr, "recomp: style marks: no memory for the first-day list\n");
        else
            fprintf(stderr, "recomp: style marks: the save has no first-day list; %u researched managers of the "
                    "database %s\n", ln, chosen);
    }
    if (!marks) {
        style_db_free(db);
        return;
    }
    uint32_t n = np_count(), staff_n = (uint32_t)rd32(g_mem, STAFF_COUNT), base = rd32(g_mem, STAFF_TABLE);
    uint32_t people = 0, found = 0;
    if (!style_marks_start(n, STYLE_FROM_DATABASE)) {
        style_db_free(db);
        fprintf(stderr, "recomp: style marks: no memory for %u records; the game has no marks\n", n);
        return;
    }
    for (uint32_t s = 0; base && (int32_t)staff_n > 0 && s < staff_n; s++) {
        uint32_t staff = base + s * STAFF_SIZE;
        int64_t i = np_index(rd32(g_mem, staff + STAFF_NON_PLAYER));
        uint32_t first = rd32(g_mem, staff + STAFF_FIRST), second = rd32(g_mem, staff + STAFF_SECOND);
        if (i < 0 || !first || !second) continue;
        int k = 0;
        uint8_t m = style_db_marks(db, g_mem + first, g_mem + second, (int16_t)rd16(g_mem, staff + STAFF_BORN_DAY), &k);
        people++;
        found += k > 0;
        style_marks_set((uint32_t)i, style_marks_get((uint32_t)i) | m);
    }
    style_db_free(db);
    fprintf(stderr, "recomp: style marks: %s; %u of %u people found in the database %s\n", why, found, people, chosen);
    log_counts("load");
}

void style_marks_loaded(int part)
{
    uint32_t n = np_count();
    if (part == 1 && style_marks_count() == n) {
        log_counts("load");
        if (!style_list_source()) from_database("the save has no first-day list", 0);
        return;
    }
    char why[120];
    if (part == 1) snprintf(why, sizeof why, "the marks of the save are for %u records, the game has %u",
                            style_marks_count(), n);
    else snprintf(why, sizeof why, "%s", part < 0 ? "the marks of the save are damaged" : "the save has no marks");
    from_database(why, 1);
}
