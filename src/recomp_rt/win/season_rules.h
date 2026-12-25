/* The rules table and the rules report (0.6.0 slice 12; spec docs/specs/2026-10-16-seasons-0.6.0-spec.md, "Testing"
 * and slice 12). */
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
    /* The foreign player rules of a nation row of a format file of version 2. */
    int squad_non_eu, squad_foreign, sign_non_eu, sign_foreign;
    /* Version 3 of the format file (Bosman Editor G6-2): the record (its long name in the database) and the form of a
     * created competition (comp_file user_...). "" in every other row and in the rules table. */
    const char *record, *form;
} SeasonRule;

#define SEASON_RULE_KEEP (-7)        /* a foreign player value: keep the rule of the season before */
#define SEASON_RULE_NONE (-8)        /* a foreign player value: no limit */
/* The largest foreign player numbers of a nation row. */
#define SEASON_RULE_SQUAD_MAX 20
#define SEASON_RULE_SIGN_MAX 50

/* Reads the table once at the start. */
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

/* The first year of an ended competition. */
#define SEASON_RULE_ENDED 2998
/* The latest season at or before season that has a row of file, or 0 when none has or season is the year of an ended
 * competition (SEASON_RULE_ENDED or later). */
int season_rules_last_season(int season, const char *file);

/* The Irish calendar move of 2003 (gap row 2 of 0.7.2, season_calendar.h). */
void season_rules_set_moved(int on);
/* 1 for a file of the move (ire_*) while the move is on. */
int season_rules_moved(const char *file);
/* The one mapping of a season or edition to its row, for every reader of the rules table that a file of the move can
 * reach. */
const SeasonRule *season_rules_row_of(const char *file, int year);

/* The format file. */
#define SEASON_FORMATS_MAGIC "#bosman-formats"
/* The latest version of the format file this game reads. */
#define SEASON_FORMATS_VERSION 3
#define SEASON_NATION_RULES_COMP "nation rules"
#define SEASON_FORMATS_FILE "formats.tsv"
/* Applies the text of a format file. */
int season_rules_formats_apply(const char *text, size_t len, int year, int strict, char *why, size_t room);
/* Back to the rules table alone. Nothing changes when no format file counts. */
void season_rules_formats_clear(void);
int season_rules_formats_on(void);       /* 1 while a format file counts */
int season_rules_formats_version(void);  /* its version (line 1), 0 when none */
/* The n-th nation row. */
const SeasonRule *season_rules_formats_nation_row(const char *nation, int n);
int season_rules_formats_year(void);     /* its start year, 0 when none */
/* The prefix of the key of a created competition. */
#define SEASON_USER_PREFIX "user_"
#define SEASON_USER_KEY_MAX 40
#define SEASON_USER_MAX 16
#define SEASON_USER_LEAGUE_CAP 21
/* 1 when one of the ";" files of comp_file starts with SEASON_USER_PREFIX. */
int season_rules_user_file(const char *comp_file);
/* The rows of created competitions (version 3) that count, in the order of the file: their number, and row i (NULL
 * out of range). */
int season_rules_formats_user_rows(void);
const SeasonRule *season_rules_formats_user_row(int i);
/* The largest tier number of the rules table's own league rows. */
int season_rules_nation_top_tier(const char *nation, int from, int to);
/* A number that changes with every change of the rows (a load, a format file, a clear): a cache made from the rows
 * starts again when it changes. */
int season_rules_generation(void);
/* 1 when the format file that counts names the competition file (eng_prm, new_bra_nordeste), 0 when not or when no
 * file counts. */
int season_rules_formats_has(const char *file);
/* 1 for a row of the format file. */
int season_rules_is_format_row(const SeasonRule *r);
/* The season whose build-time structure. */
int season_rules_structure_season(const char *file, int season);
/* The rows of the format file that counts. */
int season_rules_formats_file_rows(void);
const SeasonRule *season_rules_formats_file_row(int i, int *line, int *counts);
/* The n-th row. */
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

/* The rules report and the season jump of the test variables RECOMP_RULES_REPORT=<file> and RECOMP_SEASON_JUMP=<start
 * year of the last season>. */
void season_report_init(void);
void season_report_turn(void);
/* Each competition object of the report with its slot name (t<i> or e<entry>.<k>), in the order of the report. */
void season_report_each_object(void (*fn)(uint32_t obj, const char *slot, void *ctx), void *ctx);

#endif
