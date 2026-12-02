/* Tie rules, bench and substitutes of the cups and continental competitions by season (0.7.4 slice 7, issues 223
 * and 224; spec docs/specs/2026-12-01-release-0.7.4-spec.md, decision L11). Research and the addresses of the
 * original: docs/research/2026-12-01-tie-rules.md.
 *
 * The rows are in tools/seasons/tie_rules.tsv, a table of its own beside the rules table (one row per competition
 * file and first season of new values). tools/seasons/make_tie_rules.py makes season_tie_table.c from it. This file
 * holds the part that does not touch the game's memory, so a test on the host can run it. season_ties.c is the game
 * part (the round records before their fixtures are made), and season_subs_rule.c reads the counts. */
#ifndef RECOMP_SEASON_TIE_RULES_H
#define RECOMP_SEASON_TIE_RULES_H

#include <stdint.h>

#define SEASON_TIE_KEEP (-1)       /* the row does not set this value */
#define SEASON_TIE_UNKNOWN (-2)    /* not known in this season: for a count, the latest earlier count stays (as
                                    * "unknown" in the rules table, item 274); for golden and away goals, as KEEP */

/* golden */
#define SEASON_TIE_NONE 0          /* full extra time, no sudden death */
#define SEASON_TIE_GOLDEN 1        /* golden goal in extra time (the original's bit stays) */
#define SEASON_TIE_SILVER 2        /* silver goal: the match engine has none, so full extra time (lead decision) */
#define SEASON_TIE_SET 3             /* golden goal: the bit is set in a round with extra time (0.7.4 slice j2) */
/* away_goals */
#define SEASON_TIE_AWAY_NO 0
#define SEASON_TIE_AWAY_YES 1
/* final (0.7.4 slice 7b, audit A, M8): the away goals rule of a final of two legs, where it differs from the other
 * rounds */
#define SEASON_TIE_FINAL_AS_ROUNDS 0    /* as the other rounds (ends an earlier exception) */
#define SEASON_TIE_FINAL_NO_AWAY 1      /* no away goals rule in the final */
#define SEASON_TIE_FINAL_NO_AWAY_ET 2   /* and 30 minutes of extra time in its second leg */

typedef struct {
    const char *file;        /* the class file (bel_fa_cup), or "*" for every competition */
    int season;              /* the competition's year as the game holds it (+0x40): the start year of a split
                              * season, the year of the edition of a calendar-year competition */
    int8_t golden;           /* SEASON_TIE_NONE, _GOLDEN, _SILVER, _SET or SEASON_TIE_KEEP */
    int8_t away;             /* SEASON_TIE_AWAY_NO, _YES or SEASON_TIE_KEEP */
    int8_t used, bench;      /* a count, SEASON_TIE_KEEP or SEASON_TIE_UNKNOWN */
    int8_t final;            /* a final of two legs: SEASON_TIE_FINAL_ or SEASON_TIE_KEEP (the rule stays) */
} SeasonTieRow;

extern const SeasonTieRow season_tie_rows[];     /* season_tie_table.c, sorted by file and season */
extern const int season_tie_row_count;

/* Test switch RECOMP_SEASON_TIES=off (read once): the game plays as before slice 7. The rounds keep the class's
 * words, the table gives no counts, and a knockout stage keeps the substitutes kind's old lookup. The same-save set
 * uses it to show that slice 7 is the only change of a season game. 1 when off. */
int season_tie_rules_off(void);

/* The golden goal rule of the file in the season: the latest row of the file or of "*" that is not later than the
 * season and sets it (a row of the file wins over a "*" row of the same season). SEASON_TIE_KEEP when none. */
int season_tie_golden(const char *file, int season);

/* The away goals rule: the latest row of the file that sets it, or SEASON_TIE_KEEP. */
int season_tie_away(const char *file, int season);

/* The rule of a final of two legs: the latest row of the file that sets it, SEASON_TIE_FINAL_AS_ROUNDS when none. */
int season_tie_final(const char *file, int season);

/* The bits 1 (substitutes used) and 2 (bench) of the counts that the table gives for the file in the season: the
 * latest row not later than the season that gives the count as a number (rows with keep or unknown are passed
 * over). *used and *bench, and the seasons of the rows that gave them, *used_from and *bench_from (any may be
 * NULL), are written only for the counts found. The counts are not clamped here. */
int season_tie_counts(const char *file, int season, int *used, int *bench, int *used_from, int *bench_from);

/* Round flag bits (docs/research/2026-10-17-cup-round-record.md, section 2). */
#define SEASON_TIE_FLAG_EXTRA_TIME 0x0002u
#define SEASON_TIE_FLAG_NO_AWAY 0x0004u
#define SEASON_TIE_FLAG_GOLDEN 0x0080u
#define SEASON_TIE_FLAG_AWAY_AFTER_ET 0x4000u

/* The three flag words of a round record (+0x0d the first match or both legs, +0x0f the deciding match, +0x11 a
 * second replay or the play-off after two legs) after the rules golden and away (SEASON_TIE_KEEP leaves a rule as
 * it is). golden NONE or SILVER clears the golden goal bit in the first two, and in +0x11 when second_used is 1
 * (the round has a second replay or a play-off after two legs; else +0x11 can hold heap bytes and stays). golden SET sets it in the
 * word of the match that decides (the first of one match, the second leg of two) when that word has extra time. away NO on
 * a round of two legs sets the no away goals bit in the deciding word and clears the League Cup bit 0x4000 in both;
 * away YES on a round of two legs clears the no away goals bit in both. A round of one match keeps its away goals
 * bits. Returns 1 when a word changed. */
int season_tie_round(int golden, int away, int legs, int second_used, uint16_t *first, uint16_t *deciding,
                     uint16_t *second);

/* The rule of a final on the round's away goals rule and its deciding word: with an exception *away is
 * SEASON_TIE_AWAY_NO, and NO_AWAY_ET sets extra time in *deciding. */
void season_tie_final_rule(int final, int *away, uint16_t *deciding);

/* 1 when the one-match rounds of the file's knockout play-off have no extra time in the season (penalties after 90
 * minutes). */
int season_tie_single_no_et(const char *file, int season);

/* The game part (season_ties.c). The competition whose rules a cup object plays, with its class file in *file: the
 * object itself, or for a knockout stage (Cup_Stage) the object of its record in the competition table. 0 (and
 * "?") when none is known. */
uint32_t season_ties_competition(uint32_t obj, const char **file);
/* Before Cup::create_tie_fixtures 0x51cb90 makes the fixtures of a round (the wrap in season_kind_cup_breaks.c). */
void season_ties_round(uint32_t cup, int round);

#endif
