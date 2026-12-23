/* The rules table and the rules report (0.6.0 slice 12; spec docs/specs/2026-10-16-seasons-0.6.0-spec.md,
 * "Testing" and slice 12).
 *
 * The rules table: one row per league or competition per season, 2001/02 to 2027/28. The research parts are
 * docs/research/rules-0.6.0/<part>.tsv. tools/seasons/make_rules.py turns them into one file, Seasons/rules.tsv
 * of the download, with the structured columns as values (its docstring gives the format). The game reads
 * the file once at the start (season_rules_init). This slice changes no rule: later slices (15 to 29) read
 * the rows through this API. A missing or damaged file leaves the table empty and the game plays as before.
 *
 * The rules report (Q265, season_report.c): a test flag that writes the competitions that the game holds at
 * the start of each season. tests/seasons/rules_report_check.py compares the report with the table. */
#ifndef RECOMP_SEASON_RULES_H
#define RECOMP_SEASON_RULES_H

#include <stddef.h>
#include <stdint.h>

/* The limits of a row. tools/seasons/make_rules.py has the same, so a bad table stops the build. */
#define SEASON_RULE_FIRST 2001       /* the seasons of a table row: 2001 to 2099 (after the last row the rule stays) */
#define SEASON_RULE_LAST 2099
#define SEASON_RULE_MAX_COUNT 100000 /* the largest count */

/* A count of the table: a number from 0 to SEASON_RULE_MAX_COUNT, or one of these codes. */
#define SEASON_RULE_NA (-1)          /* n/a: the column does not apply */
#define SEASON_RULE_UNKNOWN (-2)     /* the research found no value */
#define SEASON_RULE_NOT_HELD (-3)    /* the competition is not held in that season */
#define SEASON_RULE_SEE_EACH (-4)    /* see each competition (a row of nation rules) */
#define SEASON_RULE_AS_CL (-5)       /* as the Champions League */
#define SEASON_RULE_TEXT (-6)        /* a description with no single count: read the text */

/* A tier that is not a number. */
#define SEASON_TIER_CUP (-1)
#define SEASON_TIER_SUPER_CUP (-2)
#define SEASON_TIER_OTHER (-3)       /* state_1, international, national_teams, world, nation: tier_code says */
#define SEASON_TIER_NA (-4)

typedef struct {
    const char *id;                  /* eng-28 */
    int season;                      /* start year: 2001 for 2001/02 */
    const char *nation;
    const char *comp_file;           /* source file of the original's class (eng_prm), "new", "na", or "a;b" */
    const char *comp;
    int tier;                        /* 1 = top division, or SEASON_TIER_* */
    const char *tier_code;           /* the value of the file: "1", "cup", "state_1", ... */
    const char *name;                /* the real name of that season */
    int clubs, up, down, subs_used, bench;          /* counts or SEASON_RULE_* */
    const char *playoffs, *split, *format;          /* codes: na, unknown, none, not_held, see_format, ..., text */
    const char *clubs_text, *up_text, *down_text, *playoffs_text, *split_text, *format_text, *subs_used_text,
        *bench_text;
    const char *real_season, *foreign, *work_permit, *registration, *windows, *notes, *sources;
    /* The foreign player rules of a nation row of a format file of version 2 (Bosman Editor G5; comp_file na, comp
     * "nation rules"): a number, SEASON_RULE_KEEP or SEASON_RULE_NONE. SEASON_RULE_NA in every other row (the rows of
     * the rules table, whose nation rules the build encodes into season_nation_table.c, and a file of version 1). The
     * meaning is that of the same words of season_nation.h. */
    int squad_non_eu, squad_foreign, sign_non_eu, sign_foreign;
    /* Version 3 of the format file (Bosman Editor G6-2): the record (its long name in the database) and the form of a
     * created competition (comp_file user_...). "" in every other row and in the rules table. */
    const char *record, *form;
} SeasonRule;

#define SEASON_RULE_KEEP (-7)        /* a foreign player value: keep the rule of the season before */
#define SEASON_RULE_NONE (-8)        /* a foreign player value: no limit */
/* The largest foreign player numbers of a nation row: a match squad holds 11 and at most 9 named substitutes
 * (SEASON_SUBS_MAX), and a club's squad 50 players (the 50 slots +0xd7 that TRANSFER_RULES::can_sign_player 0x8e8560
 * counts against its caps, which it and can_make_offer 0x8e8800 compare as signed bytes, 0x8e8662 and 0x8e89ab). */
#define SEASON_RULE_SQUAD_MAX 20
#define SEASON_RULE_SIGN_MAX 50

/* Reads the table once at the start: RECOMP_RULES_TABLE (test runs) or Seasons/rules.tsv of the game folder
 * game_dir. It uses host memory only and never the game's memory. Returns the row count, 0 when the file is
 * missing or damaged. */
int season_rules_init(const char *game_dir);

/* Reads a table file (also for tests). Returns the row count, or 0 and keeps no row when the file is
 * damaged. A later call replaces the table. */
int season_rules_load(const char *path);

int season_rules_count(void);
const SeasonRule *season_rules_row(int i);           /* NULL out of range */

/* The n-th row (from 0) of a season whose comp_file holds file (one of the ";" names), or NULL. */
const SeasonRule *season_rules_find(int season, const char *file, int n);
/* The same by a scan of every row, for the test of the index that season_rules_find uses. */
const SeasonRule *season_rules_find_scan(int season, const char *file, int n);
/* The file of a row of a new cup of slices 21c, 25 and 26 (comp_file "new"; new_bra_nordeste for the Copa do
 * Nordeste), found by its nation and comp, or NULL. season_rules_find finds such a row by that file only. */
const char *season_rules_new_cup_file(const SeasonRule *r);

/* The first year of an ended competition: an object that the table never holds again waits with year 2999 (NEVER
 * of season_comps.c, IDLE_YEAR of season_divisions_ita.c), or with 2998 (the Greek group of season_divisions.c
 * waits with the year before its next edition, 2999 when none comes). */
#define SEASON_RULE_ENDED 2998
/* The latest season at or before season that has a row of file, or 0 when none has or season is the year of an
 * ended competition (SEASON_RULE_ENDED or later). The after-table rule (Q248): after the last row of the file that
 * row stays, with no lookback limit, so the league, play-off, size and nation rules go on (0.6.2 faults 8 and 9). */
int season_rules_last_season(int season, const char *file);

/* The Irish calendar move of 2003 (gap row 2 of 0.7.2, season_calendar.h). From 2003/04 the rows of the League of
 * Ireland and of its FAI, League, Leinster and President's Cups hold calendar years ("2004" in row 2003/04), and while
 * the move is on in a game their edition Y (also the season S of the February change of Y) plays the row that holds
 * the real season Y. The game sets the switch at each new game and load (season_calendar_game.c); off it the rows of
 * a season stand, as before. */
void season_rules_set_moved(int on);
/* 1 for a file of the move (ire_*) while the move is on. */
int season_rules_moved(const char *file);
/* The one mapping of a season or edition to its row, for every reader of the rules table that a file of the move can
 * reach (tests/seasons/rules_readers_check.py lists them): for a file of the move while it is on, row Y when its real
 * season begins with Y, else a row of Y - 1 (any of its rows) whose real season does, else as below; for any other
 * file, the row of season Y or the last before it (Q248). NULL when none. */
const SeasonRule *season_rules_row_of(const char *file, int year);

/* The format file (Bosman Editor slice G3, Q672 and Q673; the contract is docs/format-file.md). A file formats.tsv in a
 * database folder holds rows in the shape of the rules table: line 1 "#bosman-formats<TAB>1<TAB><row count>", line 2
 * the columns of the rules table, then the rows, with the limits of a rules table row. A row names its competition by
 * the files of its comp_file list, or a new competition by its one key (new_conference_league, new_bra_nordeste); it
 * then takes the nation and comp of the table's rows. For each competition of the file, the rows of the rules table from
 * the game's start year on make way for the rows of the file, which come after the table's rows in the order of the
 * file. A row of the file before the start year counts from the start year when it is the latest of its competition
 * at or before that year; an earlier one is left out. The rows of the table before the start year stay. */
#define SEASON_FORMATS_MAGIC "#bosman-formats"
/* The latest version of the format file this game reads. Version 1 has the 30 columns of the rules table; version 2
 * (Bosman Editor G5) adds squad_non_eu, squad_foreign, sign_non_eu and sign_foreign, and nation rows (comp_file na, comp
 * "nation rules") that give a nation's foreign player rules from their season on (season_rules_formats_nation_row).
 * A competition row of version 2 holds na in the four columns. Version 3 (Bosman Editor G6-2) adds record and form,
 * and the rows of created competitions: comp_file user_ and a key (season_rules_formats_user_row). Record and form are
 * empty in every other row. */
#define SEASON_FORMATS_VERSION 3
#define SEASON_NATION_RULES_COMP "nation rules"
#define SEASON_FORMATS_FILE "formats.tsv"
/* Applies the text of a format file (len bytes) from the start year `year`, in place of any earlier one. strict 1 (a
 * new game) refuses the file when the text is damaged, an id is in two rows, a row has comp_file "new", names a
 * competition that the table lacks, or names a new competition with another file, or when a table row from the year on
 * holds a competition of the file and one that the file does not name. A row of comp_file "na" is refused in version 1;
 * in version 2 it must be a nation row (comp "nation rules", a nation, the four foreign player values keep, none or a
 * number within the limits above), one for each nation and season, and a competition row holds na in the four columns.
 * In version 3 a row whose comp_file names a key user_ is a row of a created competition: it is kept apart from the view
 * (season_rules_formats_user_row) and checked by the format check, and every other row holds an empty record and form.
 * strict 0 (the file of a save) refuses only a damaged text and the rows' forms above; it leaves out a row of a
 * competition that the table lacks and takes the rows of the table as they are. It keeps every row of a created
 * competition. A nation row counts as a competition
 * row does for its seasons: from the start year on, the latest one at or before it counts from it. Returns the rows
 * that count, nation rows included (0 for a file of no rows), or -1 when the file is refused:
 * then why holds the line and the reason ("line 5: a bad count") and the table is unchanged. A row pointer that a
 * reader got before stays valid until the next apply or clear. */
int season_rules_formats_apply(const char *text, size_t len, int year, int strict, char *why, size_t room);
/* Back to the rules table alone. Nothing changes when no format file counts. */
void season_rules_formats_clear(void);
int season_rules_formats_on(void);       /* 1 while a format file counts */
int season_rules_formats_version(void);  /* its version (line 1), 0 when none */
/* The n-th nation row (from 0) of the format file that counts for the nation, in the order of their seasons (the start
 * year for a row before it; rows of one season cannot occur), or NULL. The rows are not rows of the view: the readers
 * of the table never see them, and the table's own nation rows stay. season_nation_state (season_nation.c) reads them:
 * from the start year on, they replace the four foreign player values of the nation's rows of season_nation_table.c. */
const SeasonRule *season_rules_formats_nation_row(const char *nation, int n);
int season_rules_formats_year(void);     /* its start year, 0 when none */
/* The prefix of the key of a created competition (comp_file of a row of version 3): user_ and 1 to SEASON_USER_KEY_MAX
 * lower-case letters, digits or _. At most SEASON_USER_MAX created competitions in a file; a created league holds 2 to
 * SEASON_USER_LEAGUE_CAP clubs (the grown cap of its host class GreSecond, tools/recomp/league_sizes.py). */
#define SEASON_USER_PREFIX "user_"
#define SEASON_USER_KEY_MAX 40
#define SEASON_USER_MAX 16
#define SEASON_USER_LEAGUE_CAP 21
/* 1 when one of the ";" files of comp_file starts with SEASON_USER_PREFIX. */
int season_rules_user_file(const char *comp_file);
/* The rows of created competitions (version 3) that count, in the order of the file: their number, and row i (NULL out
 * of range). A row before the start year that counts holds the start year. They are no rows of the view: no reader of
 * the table sees them. A strict apply takes them as they are; the format check (season_format_check.h) checks them. A
 * save's file keeps every one. */
int season_rules_formats_user_rows(void);
const SeasonRule *season_rules_formats_user_row(int i);
/* The largest tier number of the rules table's own league rows (a number in tier; never comp_file na or new) of the
 * nation that are in force in a season from `from` to `to`: a row is in force from its season to the season before the
 * next row of its comp_file, and the last row stays. 0 when none is in force, -1 when the table holds no league row of
 * the nation or no nation rules row of it (a confederation such as UEFA is no nation). */
int season_rules_nation_top_tier(const char *nation, int from, int to);
/* A number that changes with every change of the rows (a load, a format file, a clear): a cache made from the rows
 * starts again when it changes. */
int season_rules_generation(void);
/* 1 when the format file that counts names the competition file (eng_prm, new_bra_nordeste), 0 when not or when no
 * file counts. */
int season_rules_formats_has(const char *file);
/* 1 for a row of the format file. */
int season_rules_is_format_row(const SeasonRule *r);
/* The season whose build-time structure (season_league_table.c: meetings, halves, zones, play-off places, split,
 * calendar) a league of the file plays in `season`: from the start year on, the season of the table's row in force at
 * the start year; else season. The structure follows the text of the file from G4 on. */
int season_rules_structure_season(const char *file, int season);
/* The rows of the format file that counts (Bosman Editor G4, the format check): their number (0 for none), and row i,
 * with its line in the file (3 for the first row) and 1 in counts when it counts (season_rules_formats_apply: a row
 * before the start year that is not the latest of its competition does not). A row that counts holds its season, or
 * the start year when that is later. */
int season_rules_formats_file_rows(void);
const SeasonRule *season_rules_formats_file_row(int i, int *line, int *counts);
/* The n-th row (from 0) of the rules table alone (never a row of the format file) of the latest season at or before
 * season whose comp_file holds file, the last of that season when it has fewer rows, or NULL. Rows of comp_file new are
 * not found. */
const SeasonRule *season_rules_table_row(const char *file, int season, int n);

/* The competition classes of the original (comp_classes.c of the build, tools/seasons/make_comp_classes.py). */
typedef enum { SEASON_KIND_COMP, SEASON_KIND_LEAGUE, SEASON_KIND_CUP } SeasonCompKind;
typedef struct {
    uint32_t vtable;
    const char *file;                /* eng_prm */
    const char *cls;                 /* EngPrm */
    SeasonCompKind kind;
} SeasonCompClass;
extern const SeasonCompClass season_comp_classes[];
extern const int season_comp_class_count;

/* The rules report and the season jump of the test variables RECOMP_RULES_REPORT=<file> and
 * RECOMP_SEASON_JUMP=<start year of the last season> (season_report.c). season_report_init reads them at the
 * start (main.c) and stops the program on a bad value. season_report_turn runs at each human turn (testrun.c). */
void season_report_init(void);
void season_report_turn(void);
/* Each competition object of the report with its slot name (t<i> or e<entry>.<k>), in the order of the report. */
void season_report_each_object(void (*fn)(uint32_t obj, const char *slot, void *ctx), void *ctx);

#endif
