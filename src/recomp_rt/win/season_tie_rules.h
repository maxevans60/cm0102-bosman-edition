/* Tie rules, bench and substitutes of the cups and continental competitions by season (0.7.4 slice 7, issues 223 and
 * 224; spec the research notes, decision L11). */
#ifndef RECOMP_SEASON_TIE_RULES_H
#define RECOMP_SEASON_TIE_RULES_H

#include <stdint.h>

#define SEASON_TIE_KEEP (-1)       /* the row does not set this value */
#define SEASON_TIE_UNKNOWN (-2)    /* not known in this season: for a count, the latest earlier count stays (as
                                    * "unknown" in the rules table, item 274); for
                                    * golden and away goals, as KEEP. */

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
    int season;              /* the competition's year as the game holds it (+0x40): the start year of a split season,
                              * the year of the edition of a calendar-year competition.
                              * */
    int8_t golden;           /* SEASON_TIE_NONE, _GOLDEN, _SILVER, _SET or SEASON_TIE_KEEP */
    int8_t away;             /* SEASON_TIE_AWAY_NO, _YES or SEASON_TIE_KEEP */
    int8_t used, bench;      /* a count, SEASON_TIE_KEEP or SEASON_TIE_UNKNOWN */
    int8_t final;            /* a final of two legs: SEASON_TIE_FINAL_ or SEASON_TIE_KEEP (the rule stays) */
} SeasonTieRow;

extern const SeasonTieRow season_tie_rows[];     /* season_tie_table.c, sorted by file and season */
extern const int season_tie_row_count;

/* Test switch RECOMP_SEASON_TIES=off (read once): the game plays as before slice 7. */
int season_tie_rules_off(void);

/* The golden goal rule of the file in the season: the latest row of the file or of "*" that is not later than the
 * season and sets it (a row of the file wins over a "*" row of the same season). */
int season_tie_golden(const char *file, int season);

/* The away goals rule: the latest row of the file that sets it, or SEASON_TIE_KEEP. */
int season_tie_away(const char *file, int season);

/* The rule of a final of two legs: the latest row of the file that sets it, SEASON_TIE_FINAL_AS_ROUNDS when none. */
int season_tie_final(const char *file, int season);

/* The bits 1. */
int season_tie_counts(const char *file, int season, int *used, int *bench, int *used_from, int *bench_from);

/* Round flag bits (the research notes, section 2). */
#define SEASON_TIE_FLAG_EXTRA_TIME 0x0002u
#define SEASON_TIE_FLAG_NO_AWAY 0x0004u
#define SEASON_TIE_FLAG_GOLDEN 0x0080u
#define SEASON_TIE_FLAG_AWAY_AFTER_ET 0x4000u

/* The three flag words of a round record. */
int season_tie_round(int golden, int away, int legs, int second_used, uint16_t *first, uint16_t *deciding,
                     uint16_t *second);

/* The rule of a final on the round's away goals rule and its deciding word: with an exception *away is
 * SEASON_TIE_AWAY_NO, and NO_AWAY_ET sets extra time in *deciding. */
void season_tie_final_rule(int final, int *away, uint16_t *deciding);

/* 1 when the one-match rounds of the file's knockout play-off have no extra time in the season (penalties after 90
 * minutes). */
int season_tie_single_no_et(const char *file, int season);

/* The game part (season_ties.c). */
uint32_t season_ties_competition(uint32_t obj, const char **file);
/* Before Cup::create_tie_fixtures 0x51cb90 makes the fixtures of a round (the wrap in season_kind_cup_breaks.c). */
void season_ties_round(uint32_t cup, int round);

#endif
