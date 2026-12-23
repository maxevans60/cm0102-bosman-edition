/* The European play-off shape (0.7.4 slice 3; shape key europe:N, docs/research/2026-12-01-format-shapes.md): a
 * play-off of clubs of a league table whose winner takes a continental place in place of a promotion. The plan is pure C
 * (season_europe_po_plan.c, ctest season_europe_po); the game part is season_europe_po.c.
 *
 * A nation calls the shape with one line in its own file:
 *
 *     static int my_form(int season, SeasonEuropeForm *f) { ... return 1 when the season has the play-off; }
 *     SEASON_EUROPE_PO("hol_prm", my_form)
 *
 * season is the start year of the rules row that the league's edition plays (season_sizes_row_season). The league must
 * be a plain league: advance_stage (vtable +0x28) the empty 0x5a8f60 and the result handler (+0x44) the base 0x686940,
 * with no stages of its own and no other kind that gives it stages in that season (season_playoffs.c, the Belgian
 * stages). A split league qualifies: the split engine keeps no stage (season_split.c). The shape then:
 *   - in the rules step of each edition (season_sizes_rules): the stage count +0x2c (one stage per bracket) and the
 *     shape note europe:N (N the clubs that play);
 *   - on the day the table is complete (advance_stage): the table brackets, one Cup_Stage each; then each later bracket
 *     once the brackets before it are complete;
 *   - at the final places (record_final_positions 0x68aa30, before the European places): the winner of each bracket
 *     with a prize takes the final place of the bracket's best placed entrant and that club the winner's, or the clubs of
 *     the form's prizes take the places in their order, so Uefa_Seeding gives them those places. The table keeps its
 *     order;
 *   - the season change of the league's entry waits for the brackets (season_playoffs_hold). */
#ifndef RECOMP_SEASON_EUROPE_PO_H
#define RECOMP_SEASON_EUROPE_PO_H

#include <stdint.h>

#define SEASON_EUROPE_PO_MAX_BRACKETS 4
#define SEASON_EUROPE_PO_MAX_CLUBS 4    /* the clubs of a bracket: 2 (a final) or 4 (semi-finals and a final) */
#define SEASON_EUROPE_PO_MAX_ROWS 64

/* Where the clubs of a later bracket come from. */
enum {
    SEASON_EUROPE_TABLE = 0,            /* a table bracket: the next clubs of the table */
    SEASON_EUROPE_WINNER,               /* the winner of bracket n */
    SEASON_EUROPE_FINALIST,             /* the loser of the last tie of bracket n */
    SEASON_EUROPE_SEMI_LOSERS,          /* both losing semi-finalists of bracket n (a bracket of 4): both clubs */
    SEASON_EUROPE_PLACE,                /* the club of table place n (from 1) */
    SEASON_EUROPE_LOSERS                /* a prize only: a loser of a bracket, n = SEASON_EUROPE_LOSER(bracket, k) */
};
#define SEASON_EUROPE_LOSER(bracket, k) ((bracket) * 8 + (k))   /* the k-th best placed loser (from 0) of the bracket */
#define SEASON_EUROPE_PO_MAX_PRIZES 8

typedef struct {
    int what;                   /* SEASON_EUROPE_* */
    int n;                      /* the bracket (from 0) or the table place (from 1) */
} SeasonEuropeFrom;

typedef struct {
    int clubs;                  /* 2 or 4; a later bracket has 2 */
    int legs;                   /* the legs of each semi-final: 1 or 2 (a bracket of 2 has none) */
    int final_legs;             /* 1 or 2 */
    int no_prize;               /* 1: the winner only goes on to a later bracket, and takes no place here */
    SeasonEuropeFrom from[2];   /* a later bracket: its two clubs (SEMI_LOSERS gives both, from[1] is then TABLE) */
    int cup_plays;              /* 1: a table bracket where the cup winner plays although the form skips it elsewhere */
} SeasonEuropeBracket;

typedef struct {
    int brackets;               /* 1 to SEASON_EUROPE_PO_MAX_BRACKETS: the table brackets first, then the later ones */
    SeasonEuropeBracket b[SEASON_EUROPE_PO_MAX_BRACKETS];
    /* The table place (from 1) of the first entrant of bracket 0. 0: the place after the nation's direct league places
     * of the coming access list (season_uefa_league_places), so the play-off decides the nation's last league place. */
    int first;
    int skip_cup_winner;        /* the domestic cup winner (it has its own place) does not play (except in a bracket with
                                 * cup_plays): the next club plays */
    /* A season whose next seeding has no access list (UEFA seasons to 2008/09: the original's place counts by rank,
     * assign_champions_league_places 0x904210 and assign_uefa_cup_places 0x904580) and whose brackets play for places
     * of the real counts: the nation's real association rank in that seeding (from 1), with a fixed first place. The
     * seeding then ranks the nation there (real_ranks of season_europe_po.c), so its counts are the real ones. 0: the
     * game's own rank. */
    int real_rank;
    /* The clubs that the brackets send to Europe, the best prize first: they take the final places from `first` on in
     * this order, and the others follow in table order. With 0 prizes each winner takes the place of its bracket's best
     * placed entrant. */
    int prizes;
    SeasonEuropeFrom prize[SEASON_EUROPE_PO_MAX_PRIZES];
    int ticket_prize;           /* above 0: the prize that stands behind the next one when the cup's place goes to a club
                                 * outside the prizes (so one league place less comes to them) */
    int best_of_three;          /* 1: every tie is best of three (season_best_of_three.h) */
    int intertoto;              /* above 0: the nation's real Intertoto places in that seeding (entry +0xe, 0x904ff0) */
} SeasonEuropeForm;

#define SEASON_EUROPE_PO_MAX_RANK 55    /* the ranks of the longest access list (2024/25 on) */

typedef int (*SeasonEuropeFormFn)(int season, SeasonEuropeForm *out);

/* Adds a nation's form for a league file (at most 16). Called before main by SEASON_EUROPE_PO. */
void season_europe_po_register(const char *file, SeasonEuropeFormFn fn);
#define SEASON_EUROPE_PO(file, fn) \
    __attribute__((constructor)) static void season_europe_po_register_##fn(void) { season_europe_po_register(file, fn); }

/* ---- The plan (pure, season_europe_po_plan.c) ---- */

/* 1 when the form is one that the shape plays: counts and legs in range, the table brackets first, each later bracket of
 * 2 clubs from brackets before it or table places. */
int season_europe_po_valid(const SeasonEuropeForm *f);
/* The table brackets (the first ones). */
int season_europe_po_tables(const SeasonEuropeForm *f);
/* The clubs that play: those of the table brackets and the table places of the later brackets. */
int season_europe_po_clubs(const SeasonEuropeForm *f);
/* The row index (from 0) of the first entrant: the form's first place, or with first 0 the row after `direct` league
 * places (direct < 0: none known, no play-off). The cup place's club (cup_row, -1 for none) takes no league place, so
 * one above that row moves it one down. -1 when there is no such row. */
int season_europe_po_first_row(const SeasonEuropeForm *f, int direct, int cup_row, int rows);
/* The entrants of each table bracket as row indexes in table order, from row `first` on, the cup winner's row left out
 * when the form says so. out[b][k] is the k-th best placed club of bracket b. Returns 1 when every table bracket fills. */
int season_europe_po_pick(const SeasonEuropeForm *f, int first, int cup_row, int rows,
                          int out[SEASON_EUROPE_PO_MAX_BRACKETS][SEASON_EUROPE_PO_MAX_CLUBS]);
/* The list order of a bracket's Cup_Stage, as indexes into its entrants (best placed first). With fixed pairs the
 * stage pairs list 0 v 1 and 2 v 3, and list 0 is at home in the first match (Cup_Stage::map_fixture_tree 0x5241e0):
 * two legs give the better placed club the second leg at home (4th, 1st, 3rd, 2nd), one match gives it the match at
 * home (1st, 4th, 2nd, 3rd). */
void season_europe_po_order(int clubs, int legs, int order[SEASON_EUROPE_PO_MAX_CLUBS]);
/* 1 when the club of row a is the first side (at home first) of a final with the club of row b: two legs the lower placed
 * club, one match the better placed club. */
int season_europe_po_final_first(int legs, int row_a, int row_b);
/* A nation's clubs in the order of the places for Europe (comp -1: no place): the index of the club with a fair play place
 * (the UEFA Cup, code 2) whose place goes to *to, the next club with no place. -1 for none. */
int season_europe_po_fair_play_move(const int *comp, const int *code, int n, int uefa, int *to);
/* The prizes in the order that counts (outside: the cup's place is with a club outside them). Returns their count. */
int season_europe_po_prize_order(const SeasonEuropeForm *f, int outside, int out[SEASON_EUROPE_PO_MAX_PRIZES]);
/* The season (start year) whose form the seeding of a year follows, or -1. */
int season_europe_po_seeding_season(int year, int start, int changing);
/* The new place of each club by its old place (places[1..n], n the table's clubs): the m clubs with the old places
 * order[0..m) take the places from `first` on, the others with places from `first` on follow in their own order. */
void season_europe_po_prize_places(int first, int n, const int *order, int m, int *places);
/* Moves entry `from` of an array of n entries of `size` bytes to index `to`; the entries between move one place towards
 * `from`, the others keep theirs. 0 when an index is out of range. */
int season_europe_po_move_entry(uint8_t *a, int size, int n, int from, int to);

/* ---- The game (season_europe_po.c) ---- */

/* After season_playoffs_rules in season_sizes_rules: the stage count and the shape note of the edition, or no stages. */
/* 1 when the cup is a bracket of a form whose ties are best of three. */
int season_europe_po_best_of_three(uint32_t cup);
void season_europe_po_rules(uint32_t obj);
/* The wrap of 0x5a8f60 (season_uefa_cup.c): 1 when obj is a league of the shape (the wrap then returns). */
int season_europe_po_advance(uint32_t obj);
/* Before Cup::draw_round 0x51c410 (season_playoffs_draw_round): the sides of a bracket's final. 1 when the cup is one. */
int season_europe_po_draw_round(uint32_t cup, int round);
int season_europe_po_round_waits(uint32_t cup, int round);      /* 1 when the draw of the final waits for a semi-final */
/* After assign_uefa_cup_places 0x904580 (season_uefa_seeding.c), with its records and their count: a fair play place. */
void season_europe_po_fair_play(uint32_t self, uint32_t records, int count);
/* The wrap of 0x686940 (season_playoffs.c): 1 when the result is one of a bracket (no news of promotion or relegation). */
int season_europe_po_result(uint32_t obj, int stage, uint32_t club, int code);
/* The wrap of 0x68aa30 (season_bel_playoffs.c), after the original: the winners take their places. */
void season_europe_po_final_places(uint32_t obj);
/* 1 when the seeding that the places of obj's edition are for has run already (also for season_den_playoffs.c). */
int season_europe_po_seeded_already(uint32_t obj);
/* season_playoffs_hold: 0 when entry e holds no league of the shape that waits, 1 when all are complete, 2 when one is
 * not (*file gets its file). */
int season_europe_po_unfinished(int e, int year, const char **file);
/* 1 when obj is a league of the shape this edition whose table is complete (season_playoffs.c leaves it out of the net). */
int season_europe_po_holds(uint32_t obj);

/* For another play-off of the same places (season_uk_po.c): seeded_already (the seeding that the edition's places are for
 * has run) and the winner's line after the seeding (a test line). */
int season_europe_po_seeded(uint32_t obj);
void season_europe_po_remember(uint32_t club, uint32_t league, int year, const char *file);

#endif
