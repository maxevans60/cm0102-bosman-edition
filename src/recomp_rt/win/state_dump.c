/* State dump for the state audit (test framework layer L4, track H6b). Test runs only: without RECOMP_STATE_DUMP the
 * two entry points return at once and change nothing. It only reads the game's memory.
 *
 * RECOMP_STATE_DUMP=<folder>: the runtime writes one subfolder of TSV files (Windows-1252 text, as the data) for each
 * dump point:
 *   load          right after the load of the database files 0x524d50 (season_dates.c), before the year shifts of
 *                 season_dates.c and the history fill of season_history.c: the data as the files hold it, after the
 *                 id pass (resolve_database_indexes 0x5315a0) has made the ids into pointers;
 *   create        at the creation of the game (season_history_log_create, after season_dates.c and the history
 *                 rows): the shifted data. careers.tsv is right here only: from the first turn the staff history
 *                 rows no longer point at the staff rows (season_dates.c log_careers);
 *   start-<Y>     at the first human turn of the game (Y the start year), before the rules report of that turn;
 *   turn-<Y>      instead of start-<Y>, at the first human turn of a game loaded a year or more after its start (Y the
 *                 year of the game date); such a run writes no end-<Y> of a season that ended before it;
 *   end-<Y>       at the first human turn on or after 1 June of Y + 1, the day of the rules report's end report
 *                 (season_report.c), so one dump for each season that ends in a soak.
 * tests/audit/state_audit.py reads the folders. Each folder holds:
 *   meta.tsv      key and value: phase, season, start year, the game date, the changing rules switch, the counts.
 *   clubs.tsv     every club and national side of the club table [0xae23b4] ([0xae235c] rows of 0x245 bytes,
 *                 include/database.h): row, id +0, long name +4, nation (+0x53 a nation pointer: id +0, name +4),
 *                 division (+0x57 a club_comp record: id +0, long name +4; set by resolve_database_indexes 0x5315a0
 *                 at 0x531625), reputation +0x80.
 *   staff.tsv     every staff row of [0xae23bc] ([0xae2364] rows of 0x6e bytes) with a name: row, id +0, the first,
 *                 second and common names (+4, +8, +0xc: name records with the text at +0), the birth date +0x10 (s16
 *                 day of the year from 0, u16 year; the year 1900 is an empty date), the age field +0x18, the age that
 *                 the game shows (below), nation +0x1a, club +0x39 and job +0x3d (11 a player; 12, 13, 15 player and
 *                 staff), the date joined +0x3e, the contract end of the data +0x46 (read by the contract set-up
 *                 0x4c7560), a player flag (+0x61 the player record is set), +0x5f (6 a reserve row, 1 a human
 *                 manager), and the main contract of the contract manager (below).
 *   history.tsv   every used row of the competition history [0xae23d4] ([0xae237c] rows of 0x1a bytes, the last
 *                 [0xae2384] the nation competition rows; docs/research/2026-10-17-competition-history-fill.md): row,
 *                 kind, the competition (+4, a club_comp record: id +0, long name +4), the label year +8 (u16), the
 *                 first +0xa, second +0xe, third +0x12 and host +0x16 (club pointers: id +0, name +4). A row with no
 *                 competition is a free row (0x4afce0 reuses it) and is left out.
 *   careers.tsv   every used row of the staff history [0xae23cc] ([0xae2374] rows of 0x11 bytes, include/database.h): row,
 *                 the staff row and id (+4, a staff pointer after the id pass), the year +8 (u16, the season the row
 *                 ends in, as season_dates.c shifts it), the club +0xa (id, name), and the bytes +0xe, +0xf, +0x10
 *                 (on loan, appearances, goals in the known file layout). A row with no staff is left out.
 *   done.txt      written last, so a dump cut short by a crash shows.
 *
 * Money (issue 240): clubs.tsv also holds the database cash +0x65 and the balance of the club's finance record (+0,
 * int64; empty before the FinanceTable exists) and this year's block of the record (+0x110: the int64 sums of players
 * bought and sold, then the 16 int32 lines +0x10 to +0x4c, joined by '.'). staff.tsv also holds the database wage +0x4e, the value +0x52 and the
 * weekly wage +0xc of the main contract.
 *
 * staff.tsv also holds "positions": the 11 position and side ratings of the player data +0x0f to +0x19 (goalkeeper,
 * sweeper, defender, defensive midfielder, midfielder, attacking midfielder, attacker, wing-back, right, left,
 * centre; position_keys.h), joined by '.', empty for a staff member with no player data.
 *
 * The age that the game shows: database_get_staff_age 0x53ab90 (cdecl: staff, date) returns the date's year +2 less
 * the birth year +0x12, less one more when the birth day of the year +0x10 is after the date's day +0 (0x53ac12 to
 * 0x53ac34); the screens pass today 0xae2c90. original_faults.c caps it at 127 (Q27). It is computed here the same way,
 * without the call.
 *
 * The main contract: the staff row of 79 bytes at [0xae2d0c] + id * 79 holds at +0 the index of his main contract, -1
 * for none (loan_release.c). A contract is 80 bytes in the table [[0xae1050]]: +4 the club id, +0x2d the end day of
 * the year and +0x2f the end year (CONTRACT_MANAGER::daily_update 0x4c7ac0 compares today with them at 0x4c7ea0 and
 * 0x4c7eaa). At the load the contract manager has no table yet: the columns are empty. */
#include "win.h"
#include "season.h"
#include "state_dump.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUB_TABLE 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define HISTORY_TABLE 0xae23d4u
#define HISTORY_COUNT 0xae237cu
#define HISTORY_NATION_COUNT 0xae2384u
#define HISTORY_SIZE 0x1au
#define CAREER_TABLE 0xae23ccu
#define CAREER_COUNT 0xae2374u
#define CAREER_SIZE 0x11u
#define POSITIONS 0x0fu             /* player data: 11 position and side ratings (position_keys.h) */
#define TODAY 0xae2c90u             /* s16 day of the year from 0, u16 year */
#define STAFF_ROWS 0xae2d0cu        /* 79-byte rows: +0 main contract index */
#define CONTRACT_MANAGER 0xae1050u  /* [this] is the contract table, 80-byte contracts */
#define STAFF_WAGE 0x4eu            /* the database wage (inflation.c) */
#define STAFF_VALUE 0x52u           /* the value */
#define CLUB_CASH 0x65u             /* s32 the database cash: Finance::init_for_club 0x5961d0 reads it at 0x5962be */
#define FINANCES 0xae2a38u          /* the FinanceTable: [+0] the records of 0x167 bytes by club id (0x5a0590) */
#define FINANCE_SIZE 0x167u

static const char *folder;          /* NULL: off */
static int started, last_end = -1;

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* A text of the game for a TSV field: at most 60 bytes, tabs and line ends as spaces. */
static const char *text(uint32_t p, char *out, size_t room)
{
    out[0] = 0;
    if (!readable(p)) return out;
    snprintf(out, room, "%.60s", win_str(p));
    for (char *c = out; *c; c++)
        if (*c == '\t' || *c == '\n' || *c == '\r') *c = ' ';
    return out;
}

/* The id (+0) and the name at +4 of a record pointer, as two fields. */
static void id_name(FILE *f, uint32_t p)
{
    char name[64];
    if (readable(p)) fprintf(f, "\t%d\t%s", (int32_t)rd32(g_mem, p), text(p + 4, name, sizeof name));
    else fprintf(f, "\t\t");
}

static FILE *open_in(const char *dir, const char *name)
{
    char path[1200];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = host_fopen(path, "w");
    if (!f) fprintf(stderr, "recomp: state dump: cannot write %s\n", path);
    return f;
}

static int write_clubs(const char *dir)
{
    FILE *f = open_in(dir, "clubs.tsv");
    if (!f) return 0;
    fprintf(f, "row\tid\tname\tnation_id\tnation\tdivision_id\tdivision\treputation\tcash\tbalance\tyear_block\n");
    uint32_t table = rd32(g_mem, CLUB_TABLE);
    int32_t n = (int32_t)rd32(g_mem, CLUB_COUNT), out = 0;
    char name[64];
    for (int32_t i = 0; readable(table) && i < n && i < 1000000; i++) {
        uint32_t c = table + (uint32_t)i * CLUB_SIZE;
        fprintf(f, "%d\t%d\t%s", i, (int32_t)rd32(g_mem, c), text(c + 4, name, sizeof name));
        id_name(f, rd32(g_mem, c + 0x53));
        id_name(f, rd32(g_mem, c + 0x57));
        fprintf(f, "\t%d\t%d\t", (int16_t)rd16(g_mem, c + 0x80), (int32_t)rd32(g_mem, c + CLUB_CASH));
        uint32_t fin = rd32(g_mem, FINANCES), recs = readable(fin) ? rd32(g_mem, fin) : 0;
        if (readable(recs)) {
            uint32_t r = recs + rd32(g_mem, c) * FINANCE_SIZE, y = r + 0x110u;     /* this year's block */
            fprintf(f, "%lld\t%lld.%lld", (long long)(int64_t)rd64(g_mem, r), (long long)(int64_t)rd64(g_mem, y),
                    (long long)(int64_t)rd64(g_mem, y + 8u));
            for (uint32_t k = 0x10u; k < 0x50u; k += 4u) fprintf(f, ".%d", (int32_t)rd32(g_mem, y + k));
        } else fprintf(f, "\t");
        fprintf(f, "\n");
        out++;
    }
    fclose(f);
    return out;
}

/* The age as database_get_staff_age 0x53ab90 gives it on the date (day, year), capped at 127. */
static int shown_age(uint32_t s, int day, int year)
{
    int age = (int16_t)(year - rd16(g_mem, s + 0x12));
    if ((int16_t)rd16(g_mem, s + 0x10) - day > 0) age--;
    return age > 127 ? 127 : age;
}

static void date_fields(FILE *f, uint32_t a)
{
    fprintf(f, "\t%d\t%d", (int16_t)rd16(g_mem, a + 2), (int16_t)rd16(g_mem, a));
}

static int write_staff(const char *dir)
{
    FILE *f = open_in(dir, "staff.tsv");
    if (!f) return 0;
    fprintf(f, "row\tid\tfirst\tsecond\tcommon\tborn_year\tborn_day\tage_field\tage\tnation_id\tnation\tclub_id\tclub"
               "\tjob\tjoined_year\tjoined_day\tdata_end_year\tdata_end_day\tplayer\tkind\tcontract_club_id"
               "\tcontract_end_year\tcontract_end_day\tpositions\twage_data\tvalue\tcontract_wage\n");
    uint32_t table = rd32(g_mem, STAFF_TABLE), rows = rd32(g_mem, STAFF_ROWS);
    uint32_t cm = rd32(g_mem, CONTRACT_MANAGER), contracts = readable(cm) ? rd32(g_mem, cm) : 0;
    int32_t n = (int32_t)rd32(g_mem, STAFF_COUNT), out = 0;
    int day = (int16_t)rd16(g_mem, TODAY), year = rd16(g_mem, TODAY + 2);
    char a[64], b[64], c[64];
    for (int32_t i = 0; readable(table) && i < n && i < 2000000; i++) {
        uint32_t s = table + (uint32_t)i * STAFF_SIZE;
        uint32_t first = rd32(g_mem, s + 4), second = rd32(g_mem, s + 8), common = rd32(g_mem, s + 0xc);
        if (!readable(first) && !readable(second) && !readable(common)) continue;
        uint32_t id = rd32(g_mem, s);
        fprintf(f, "%d\t%d\t%s\t%s\t%s", i, (int32_t)id, text(first, a, sizeof a), text(second, b, sizeof b),
                text(common, c, sizeof c));
        date_fields(f, s + 0x10);
        fprintf(f, "\t%d\t%d", (int16_t)rd16(g_mem, s + 0x18), shown_age(s, day, year));
        id_name(f, rd32(g_mem, s + 0x1a));
        id_name(f, rd32(g_mem, s + 0x39));
        fprintf(f, "\t%d", (int8_t)g_mem[s + 0x3d]);
        date_fields(f, s + 0x3e);
        date_fields(f, s + 0x46);
        fprintf(f, "\t%d\t%d", readable(rd32(g_mem, s + 0x61)) ? 1 : 0, g_mem[s + 0x5f]);
        int32_t k = -1;
        if (readable(rows) && readable(contracts) && id < (uint32_t)n) k = (int32_t)rd32(g_mem, rows + id * 79u);
        if (k >= 0 && k < 4000000) {
            uint32_t ct = contracts + (uint32_t)k * 80u;
            fprintf(f, "\t%d\t%d\t%d", (int32_t)rd32(g_mem, ct + 4), (int16_t)rd16(g_mem, ct + 0x2f),
                    (int16_t)rd16(g_mem, ct + 0x2d));
        } else fprintf(f, "\t\t\t");
        uint32_t pl = rd32(g_mem, s + 0x61);
        fprintf(f, "\t");
        for (uint32_t k = 0; readable(pl) && k < 11; k++) fprintf(f, k ? ".%d" : "%d", g_mem[pl + POSITIONS + k]);
        fprintf(f, "\t%d\t%d\t", (int32_t)rd32(g_mem, s + STAFF_WAGE), (int32_t)rd32(g_mem, s + STAFF_VALUE));
        if (k >= 0 && k < 4000000) fprintf(f, "%d", (int32_t)rd32(g_mem, contracts + (uint32_t)k * 80u + 0xcu));
        fprintf(f, "\n");
        out++;
    }
    fclose(f);
    return out;
}

static int write_history(const char *dir)
{
    FILE *f = open_in(dir, "history.tsv");
    if (!f) return 0;
    fprintf(f, "row\tkind\tcomp_id\tcomp\tyear\tfirst_id\tfirst\tsecond_id\tsecond\tthird_id\tthird\thost_id\thost\n");
    uint32_t table = rd32(g_mem, HISTORY_TABLE);
    int32_t n = (int32_t)rd32(g_mem, HISTORY_COUNT), nations = (int32_t)rd32(g_mem, HISTORY_NATION_COUNT), out = 0;
    for (int32_t i = 0; readable(table) && i < n && i < 1000000; i++) {
        uint32_t r = table + (uint32_t)i * HISTORY_SIZE, comp = rd32(g_mem, r + 4);
        if (!readable(comp)) continue;
        fprintf(f, "%d\t%s", i, i >= n - nations ? "nation" : "club");
        id_name(f, comp);
        fprintf(f, "\t%d", rd16(g_mem, r + 8));
        for (uint32_t k = 0; k < 4; k++) id_name(f, rd32(g_mem, r + 0xa + 4 * k));
        fprintf(f, "\n");
        out++;
    }
    fclose(f);
    return out;
}

static int write_careers(const char *dir)
{
    FILE *f = open_in(dir, "careers.tsv");
    if (!f) return 0;
    fprintf(f, "row\tstaff_row\tstaff_id\tyear\tclub_id\tclub\tloan\tapps\tgoals\n");
    uint32_t table = rd32(g_mem, CAREER_TABLE), staff = rd32(g_mem, STAFF_TABLE);
    int32_t n = (int32_t)rd32(g_mem, CAREER_COUNT), out = 0;
    uint32_t n_staff = rd32(g_mem, STAFF_COUNT);
    char name[64];
    for (int32_t i = 0; readable(table) && readable(staff) && i < n && i < 4000000; i++) {
        uint32_t r = table + (uint32_t)i * CAREER_SIZE, who = rd32(g_mem, r + 4);
        if (who < staff || (who - staff) % STAFF_SIZE || (who - staff) / STAFF_SIZE >= n_staff) continue;
        uint32_t club = rd32(g_mem, r + 0xa);
        fprintf(f, "%d\t%u\t%d\t%d", i, (who - staff) / STAFF_SIZE, (int32_t)rd32(g_mem, who), rd16(g_mem, r + 8));
        if (readable(club)) fprintf(f, "\t%d\t%s", (int32_t)rd32(g_mem, club), text(club + 4, name, sizeof name));
        else fprintf(f, "\t\t");
        fprintf(f, "\t%d\t%d\t%d\n", g_mem[r + 0xe], g_mem[r + 0xf], g_mem[r + 0x10]);
        out++;
    }
    fclose(f);
    return out;
}

static void dump(const char *phase, int season)
{
    char dir[1100], name[64];
    if (season >= 0) snprintf(name, sizeof name, "%s-%d", phase, season);
    else snprintf(name, sizeof name, "%s", phase);
    snprintf(dir, sizeof dir, "%s/%s", folder, name);
    host_mkdir(folder);
    host_mkdir(dir);
    int y = 0, m = 0, d = 0;
    win_game_date(&y, &m, &d);
    int clubs = write_clubs(dir), staff = write_staff(dir), history = write_history(dir);
    int careers = write_careers(dir);
    FILE *f = open_in(dir, "meta.tsv");
    if (f) {
        fprintf(f, "key\tvalue\nphase\t%s\nseason\t%d\nstart_year\t%d\ngame_date\t%04d-%02d-%02d\ngame_day\t%d\n"
                   "game_year\t%d\nchanging_rules\t%s\nclubs\t%d\nstaff\t%d\nhistory\t%d\ncareers\t%d\n",
                phase, season, season_start_year(), y, m, d, (int16_t)rd16(g_mem, TODAY), rd16(g_mem, TODAY + 2),
                season_changing_rules() ? "on" : "off", clubs, staff, history, careers);
        fclose(f);
    }
    f = open_in(dir, "done.txt");
    if (f) {
        fprintf(f, "done\n");
        fclose(f);
    }
    fprintf(stderr, "recomp: state dump: %s: %d clubs, %d staff, %d history rows\n", name, clubs, staff, history);
}

static int on(void)
{
    static int init;
    if (!init) {
        init = 1;
        const char *v = getenv("RECOMP_STATE_DUMP");
        folder = v && *v ? v : NULL;
    }
    return folder != NULL;
}

void state_dump_loaded(void)
{
    if (on() && !rt_unwinding) dump("load", -1);
}

void state_dump_created(void)
{
    if (on() && !rt_unwinding) dump("create", -1);
}

void state_dump_turn(void)
{
    if (!on()) return;
    int y = 0, m = 0, d = 0;
    if (!win_game_date(&y, &m, &d)) return;
    if (!started) {
        /* A game loaded in a later season (a fan-out leg) writes turn-<year> and no end dump of a season that ended
         * before this run: before 0.8.3 every leg wrote start-<start year> and, at its next turn in July, end-<Y> of
         * the season before, over the dumps of the leg that played them (issue 240). */
        int later = y * 12 + m >= (season_start_year() + 1) * 12 + 7;
        started = 1;
        last_end = m >= 6 ? y - 1 : y - 2;
        dump(later ? "turn" : "start", later ? y : season_start_year());
        return;
    }
    /* The end of a season: the first human turn from 1 June to 31 July of the next year (season_report_turn). */
    if (m >= 6 && m < 8 && y - 1 > last_end && y - 1 >= season_start_year()) {
        last_end = y - 1;
        dump("end", y - 1);
    }
}
