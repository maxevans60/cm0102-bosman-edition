/* The rules of the Belgian play-offs by season (season_bel_plan.c). Pure: no game state. */
#ifndef RECOMP_SEASON_BEL_PLAN_H
#define RECOMP_SEASON_BEL_PLAN_H

#define SEASON_BEL_PO3_WINNER (-1)  /* season_bel_top_entrants: the winner of the relegation play-off */

typedef struct {
    int final_legs;     /* the Play-off II final: 2 legs or 1 match */
    int europa_legs;    /* the Europa League play-off: 2 legs or 1 match */
    int b_clubs;        /* the second-division clubs in Play-off II */
    int stages;         /* the stages of the top division after its table */
    int po1;            /* the clubs of Play-off I */
    int po1_free;       /* 1: no match when the cup winner ends in Play-off I (its league place goes on to the 5th) */
} SeasonBelForm;

/* 1 and the form for a season with a match for a European place (row year: 2009 for 2009/10), else 0. final_legs 0: one
 * Europe play-off group, whose first club plays the match. */
int season_bel_form(int season, SeasonBelForm *f);

/* The place of the Play-off I club in the Europa League play-off. cup_winner_place: the cup winner's final place in
 * the top division, 0 when it has none in Play-off I. */
int season_bel_europa_place(int season, int cup_winner_place);

/* The Play-off II group (0 A, 1 B) of a place of the table (from 1), or -1. */
int season_bel_group_of_place(int place);

/* The Play-off II group of the second-division club of rank b (from 0), or -1. */
int season_bel_group_of_b(int b);

/* 1 when the 15th and 16th play the relegation play-off. */
int season_bel_relegation_playoff(int season);

/* The top-division clubs in the second division's final round: the count and their rows (from 0) of a table of n
 * clubs, or SEASON_BEL_PO3_WINNER. */
int season_bel_top_entrants(int season, int n, int row[2]);

/* 1 when top-division entrant k goes down. winner: the entrant that won the final round, -1 for a second-division
 * club. */
int season_bel_final_round_down(int entrants, int winner, int k);

/* Who goes up from the second division. */
#define SEASON_BEL_UP_BOTH 0        /* the champion and the winner of the final round */
#define SEASON_BEL_UP_CHAMPION 1    /* the champion alone: no final round */
#define SEASON_BEL_UP_FINAL 2       /* the winner of the final between the period winners alone */
int season_bel_second_up(int season);

/* ---- The second division's own stages after its periods (0.7.4 slice 13) ---- */

enum {
    SEASON_BEL_CLASS = 0,       /* the class's final round, or none (season_bel_second_up) */
    SEASON_BEL_QUALIFY,         /* 2008/09: 4th v 2nd and 5th v 3rd, then a group with the top flight's 15th and 16th */
    SEASON_BEL_FINAL,           /* the final of the two period winners (and the play-out group of the bottom four) */
    SEASON_BEL_TIE,             /* the best club that does not go up directly v a top-flight club */
    SEASON_BEL_LADDER           /* four places, semi-finals and a final of two legs (and a tie with a top-flight club) */
};

#define SEASON_BEL_KEEP (-1)    /* a count of places that stays as the class and the size engine set it */

typedef struct {
    int kind;                   /* SEASON_BEL_* */
    int stages;                 /* the stages after the periods (0 for the class's own kind) */
    int first, clubs;           /* the first place (from 1, 0 for no table places) and the clubs of the play-off */
    int playout;                /* the clubs of the relegation play-off group, 0 for none */
    int top_from_end;           /* the top-flight club of the tie: its place counted from the last, 0 for none */
    int up, down_po, down;      /* the second division's places: direct up, relegation play-off, direct down */
    int top_down_po, top_down;  /* the top flight's relegation play-off and direct places */
    int europe;                 /* the clubs that go to Play-off II of the top flight */
    const char *form;           /* the form piece of the format-row check, NULL for none */
} SeasonBelSecond;

/* The second division's stages and places of a season. Returns 1 when the season has stages of its own. */
int season_bel_second_form(int season, SeasonBelSecond *f);

/* 1 when the second division's rounds are weekly, so that its play-offs end in the spring as in real life. */
int season_bel_weekly(int season);
/* The winter break in days of `rounds` weekly rounds from a first day (days from 1 January of the first year). */
int season_bel_winter_break(int season, int first, int rounds);

/* The club that goes down from a play-out group: the index of the lowest of n clubs in table order (points[k]). half[k] 1:
 * its start points were rounded up, so it stands below the others on its points. */
int season_bel_playout_last(const int *points, const int *half, int n);

#endif
