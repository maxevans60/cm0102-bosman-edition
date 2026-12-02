/* The play-off ladder and the play-out (0.7.4 slice 2; spec docs/specs/2026-12-01-release-0.7.4-spec.md, shape words
 * ladder:N and playout:N of docs/research/2026-12-01-format-shapes.md).
 *
 * A ladder is a promotion play-off of 2 to 8 clubs of one division, in places in a row: one-leg preliminary ties for the
 * lower places, byes for the higher places, semi-finals of one or two legs and a final at a neutral ground, at the
 * higher or the lower place, or over two legs. A play-out is a tie of two legs between the two places just above the
 * direct relegation places: its loser goes down. Both can have a points-gap rule ("not held if the 3rd leads the 4th by
 * more than 9 points"). The rows of season_ladder_table.c say which division plays which ladder in which seasons; the
 * game code is season_ladder.c. A nation slice adds rows there (one line each) and, for a league class with its own
 * play-off code, wires its class as season_ladder.c does EngFirst and ItaSerB. */
#ifndef RECOMP_SEASON_LADDER_H
#define RECOMP_SEASON_LADDER_H

#include <stdint.h>

#define SEASON_LADDER_MAX 8

/* The final. */
enum {
    LADDER_NEUTRAL = 0,         /* one match at a neutral ground */
    LADDER_AT_HIGHER = 1,       /* one match at the ground of the higher place */
    LADDER_AT_LOWER = 2,        /* one match at the ground of the lower place */
    LADDER_TWO_LEGS = 3,        /* two legs, the second at the higher place */
};

/* A level tie (after one match, or on aggregate after two legs). */
enum {
    LADDER_PENALTIES = 0,       /* extra time and penalties */
    LADDER_HIGHER_PLACE = 1,    /* the higher place goes through, with no extra time and no away goals */
    LADDER_ET_HIGHER = 2,       /* extra time, then the higher place goes through (no penalties, no away goals) */
};

/* The deciding flags (+0x0f) of a two-leg final or play-out of a row with level_points, at its draw: `decide` as the
 * level rule gave them, or extra time, penalties and no away goals (0x2 | 0x1 | 0x4, the other decide bits cleared)
 * when the two clubs ended level on points. */
unsigned season_ladder_points_decide(unsigned decide, int level_on_points);

/* Round types of a plan. */
enum { LADDER_ROUND_PRE = 0, LADDER_ROUND_SEMI = 1, LADDER_ROUND_FINAL = 2 };

typedef struct {
    const char *file;           /* comp_file of the division: eng_first */
    int first, last;            /* the seasons (start years) of the rules rows that play it; last 0: every later row */
    const char *text;           /* a part of the row's playoffs text (NULL: none): a row with another text plays none */
    int clubs;                  /* the clubs of the ladder, 2 to 8 */
    int first_place;            /* the table place of its first club (3 for the 3rd); the places above go up directly */
    int semi_legs;              /* 1 or 2 */
    int final_at;               /* LADDER_NEUTRAL, ... */
    int level_pre, level_semi, level_final;     /* LADDER_PENALTIES or LADDER_HIGHER_PLACE */
    int gap;                    /* > 0: not held when the first club leads the second by more than gap points; the
                                 * first club then goes up */
    int window;                 /* > 0: only the clubs within window points of the first club play (2 to clubs) */
    int playout_direct;         /* > 0: a play-out of the two places just above this many direct relegation places */
    const char *playout_text;   /* a part of the row's down text (NULL: none) */
    int playout_gap;            /* >= 0: not held when the higher club leads the lower by more than this; the lower
                                 * club then goes down. -1: always held */
    int reseed;                 /* 1: each round pairs its clubs by their table places (the highest left v the lowest
                                 * left); 0: a fixed bracket (a preliminary winner takes the seed of its tie) */
    int upper_tie;              /* 1: no ladder; the club of first_place (clubs 1) plays one tie of two legs with the
                                 * play-off club of the division above (season_playoffs.c TIE_PAIRS), the club of the
                                 * division above at home first. The winner is in the division above next season */
    int level_points;           /* 1: a two-leg final and the play-out go to extra time and penalties (no away goals)
                                 * when their two clubs ended level on points; else their level rule holds */
    int final_gap;              /* > 0: the days between the legs of a two-leg final; 0: the gap of EngFirst's
                                 * semi-finals (+0x22, 4 days, 0x572b20), as every two-leg round of the ladder */
} SeasonLadder;

extern const SeasonLadder season_ladder_rows[];
extern const int season_ladder_row_count;

/* The ladder of a division in a season: the row of season_ladder_rows whose file is file, whose seasons hold the
 * season of the rules row that the season plays (season_rules_row_of, the after-table rule Q248) and whose texts are
 * in that row. NULL when none. Host code: reads only the tables. */
const SeasonLadder *season_ladder_find(const char *file, int season);

/* The rounds of a ladder of n clubs (2 to 8). Round r has type[r], clubs[r] clubs in ties[r] ties, add[r] new clubs
 * from list slot from[r]. order[i] is the seed (0 the highest place) of list slot i: the clubs of round 0 in tie order
 * (seed i v seed k - 1 - i), then the byes. Returns the round count, 0 for a bad n. */
typedef struct {
    int rounds;
    int type[3], clubs[3], ties[3], add[3], from[3];
    int order[SEASON_LADDER_MAX];
} SeasonLadderPlan;
int season_ladder_plan(int n, SeasonLadderPlan *p);

/* The days between the legs of a round of type `type` of the ladder (LADDER_ROUND_PRE: 0, one match): the row's
 * final_gap for a two-leg final that has one, else eng_gap (the gap of EngFirst's semi-finals); 0 for a round of one
 * match. */
int season_ladder_leg_gap(const SeasonLadder *l, int type, int eng_gap);

/* The seeds of a round's ties: the 2k sides in seed order (new clubs by place, then the winners by the index of the
 * tie they won). Tie i is seed i v seed 2k - 1 - i, so that the highest seed meets the lowest. */
void season_ladder_pair(int k, int tie, int *high, int *low);

/* The match flags of a round of `legs` legs for a level rule, from the template's words (EngFirst's rows): first is
 * +0x0d (each match), decide +0x0f (OR'd into a second leg after the first, 0x521d76), extra +0x11. Penalties keep the
 * template's words (extra time and penalties, 3). The higher place: two legs 0x800 | 0x4 in decide (the tie code sends
 * the second leg's home side through on a level aggregate, 0x51f64c), one match 0x800 in first. Extra time, then the
 * higher place: two legs 0x2 | 0x4 in decide and 0x800 in extra (the mark of season_ladder_tie_result); one match
 * 0x800 | 0x2 in first (season_ladder_fixture keeps the 0x2 on the fixture). The other decide bits (penalties 0x1 and
 * 0x20, golden goal 0x80, 0x800, 0x1000) are cleared. */
void season_ladder_round_flags(int level, int legs, unsigned first_in, unsigned decide_in, unsigned *first,
                               unsigned *decide, unsigned *extra);

/* Game code (season_ladder.c). */
/* After set_up_rules of a league (season_playoffs_rules calls it first): 1 when the division plays a ladder this
 * season and its places, stage count and stages are set for it. */
int season_ladder_rules(uint32_t obj);
/* 1 when obj plays a ladder this season and its places are set for it (a save holds them). */
int season_ladder_marked(uint32_t obj);
/* The play-off of a plain league (the wrap of 0x5a8f60 through season_playoffs_advance): 1 when obj is marked; it
 * builds the stages then. */
int season_ladder_advance(uint32_t obj);
/* For a league class with its own play-off code (EngFirst, ItaSerB; a nation slice wires its own class the same way):
 * from a wrap of the class's stage builder, which its advance_stage calls with +0x30 0, build the ladder's stages and
 * give 1 when obj is marked (the wrap then returns), else 0 (the wrap calls the original); from a wrap of its result
 * handler (+0x44), 1 when a result of stage `stage` (the third argument, 0xff for the league's own results) must go to
 * the English handler 0x576c50 instead (rt_jump), which also plays the play-out's results. The class's vtable must be in
 * ladder_class (season_ladder.c). */
int season_ladder_build(uint32_t obj);
int season_ladder_to_english(uint32_t obj, int stage);
/* From the wrap of the fixture add 0x5aa680 (season_kind_cup_breaks.c), before the original: a one-match tie of a round
 * of the rule LADDER_ET_HIGHER gets its extra time back (Cup::create_tie_fixtures keeps only 0x800 or 0x1000 of such a
 * round's flags, 0x51cd87..0x51cdce). */
void season_ladder_fixture(uint32_t fixture);
/* From the wrap of Cup::decide_tie_winner 0x51f2f0 (season_uefa.c), after the original, with its result in cpu.eax: a
 * two-leg tie of a LADDER_ET_HIGHER round that is level after extra time (result 4) goes to the second leg's home
 * side, the higher place (+0x3d 8, result 1, as 0x51f65d). 1 when it did. */
int season_ladder_tie_result(uint32_t fixture);
/* Before Cup::draw_round 0x51c410 (season_playoffs_draw_round): the ties of a round of a ladder or play-out stage.
 * 1 when cup is such a stage. */
int season_ladder_draw_round(uint32_t cup, int round);

#endif
