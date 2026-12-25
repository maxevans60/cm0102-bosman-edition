/* The play-offs of the Argentine leagues that 0.7.4 slice 20 brings (issues 158 and 181): season_arg_po.c on the
 * stages of season_arg_stages.c, and the pure rules of season_arg_po_plan.c (ctest arg_po_plan). */
#ifndef RECOMP_SEASON_ARG_PO_H
#define RECOMP_SEASON_ARG_PO_H

#include <stdint.h>

/* ---- The plan (pure) ---- */

/* The tie-break match of a rules row of the Primera, played when two clubs are level on the line of a relegation
 * place: *avg on the table of averages, *tab on points in the annual table. */
void season_arg_tiebreak_of(int row, int *avg, int *tab);
/* The stages kept for it: one match for each level club but one, so up to 4 level clubs (0 in a row with no rule). */
#define SEASON_ARG_TIEBREAK_SLOTS 3
int season_arg_tiebreak_slots(int row);
/* The next match of m = above + down level clubs, best place first, of which `down` end below the line: the match
 * after `played` ones. */
int season_arg_tiebreak_next(int above, int down, int played);

/* The halves of the second division. */
int season_arg_halves_of(int row, int *reducido);
/* The stages of it: 2 tables, 2 finals and the Reducido. Never 6, the class's count. */
int season_arg_halves_stages(int reducido);

#define SEASON_ARG_HALVES_RED 4
typedef struct {
    int twice;                  /* 1: one club won both halves: the champion, and no first final */
    int final[2];               /* the first final, the better placed club first (rows of the overall table) */
    int second;                 /* the overall row of the second final's other club (with twice: the better of two) */
    int second_b;               /* with twice: the next club, the other side of the second final; else -1 */
    int promo;                  /* the row that goes straight to the promoción (reducido 0), else -1 */
    int red[SEASON_ARG_HALVES_RED];     /* the Reducido's clubs, best first */
} SeasonArgHalves;
/* The clubs of the play-offs as rows of the overall table (0 the top) of n clubs, from the rows of the Apertura's and
 * the Clausura's winners. */
int season_arg_halves_pick(int n, int ap, int cl, int reducido, SeasonArgHalves *out);

/* The Liguillas of row 2014. */
#define SEASON_ARG_LIG_LIB 4
#define SEASON_ARG_LIG_CLUBS 16
#define SEASON_ARG_LIG_FIRST 8
#define SEASON_ARG_LIG_STAGES 13
void season_arg_liguilla_first(int tie[SEASON_ARG_LIG_FIRST][2]);
/* The second round: in[8] the list indexes of the 6 Pre-Sudamericana winners and the 2 losing Pre-Libertadores
 * semi-finalists, any order; tie[k] the pairs 1st v 8th to 4th v 5th by list place, the better first. */
void season_arg_liguilla_second(const int in[8], int tie[4][2]);

/* The inter-zone derbies of the second division's zones: 0 none, 1 the two clubs that rest meet (two odd zones of one
 * size, row 2023), 2 a round of its own, the 7th and the 25th matchday (two even zones, row 2025 on). */
int season_arg_second_derbies(int row, int a, int b);
/* The row whose form an edition plays: a row after the last known one plays the last known one's. */
int season_arg_second_form_row(int row);

/* The text of the key piece form:<text> (season_shape.h) that the game builds, from the same plans: "" when the row
 * has none. file is arg_prm or arg_second. */
const char *season_arg_form_text(const char *file, int row, char *buf, int size);

/* ---- The game: the Primera ---- */

/* The stages that an edition can need for its tie-break matches. */
int season_arg_po_slots(uint32_t prm);
/* season_arg_advance, before the kind's own stages (`need` of them still to come, in `days` days): 1 when it drew a
 * tie-break match. */
int season_arg_po_tiebreak(uint32_t prm, int need, int days);
/* The winner and the loser of the k-th tie-break match of the edition that is complete. 0 at the end of them. */
int season_arg_po_tiebreak_result(uint32_t prm, int k, uint32_t *win, uint32_t *lose);
/* season_arg_advance of the kinds of this slice. */
void season_arg_po_superfinal(uint32_t prm);
void season_arg_po_liguilla(uint32_t prm);
/* The winner and the loser of the Superfinal. */
int season_arg_po_superfinal_result(uint32_t prm, uint32_t *win, uint32_t *lose);
/* After League::record_final_positions 0x68aa30 of any league: the Superfinal, the 2016 final and the Liguillas give
 * the Primera's continental places. */
void season_arg_po_final_places(uint32_t league);

/* ---- The game: the second division ---- */

/* 1 when the edition plays halves; *reducido its Reducido. */
int season_arg_halves_spec(uint32_t second, int *reducido);
/* The halves of an edition in play, also from a save: its first stage is the Apertura's table. */
int season_arg_halves_live(uint32_t second);
/* After League::add_result 0x685d30 of any league (season_kor_stages.c holds the wrap): the half's table. */
void season_arg_halves_result(uint32_t league, uint32_t match);
/* The end of the overall table, and each day the ties made are complete (season_arg_reducido_advance). */
void season_arg_halves_advance(uint32_t second);
/* The title of the champion of a season of halves. */
void season_arg_halves_champion(uint32_t second, uint32_t club);
/* 1 when a tie of the edition (stage) sends its winner up. */
int season_arg_halves_goes_up(uint32_t second, int stage);
/* The clubs that go up so far, the champion first. */
int season_arg_halves_up(uint32_t second, uint32_t *club, uint32_t *runner_up);
/* The promoción's clubs: club[0] plays the 17th of the averages, club[1] the 18th. 2, 0 (not yet) or -1 (none). */
int season_arg_halves_promo(uint32_t second, uint32_t *club);

/* 1 when the edition can play the tie-break for the 3rd place (row 2013). */
int season_arg_third_spec(uint32_t second);
void season_arg_third_advance(uint32_t second);
int season_arg_third_goes_up(uint32_t second, int stage);

/* ---- Shared (season_arg_stages.c, season_sizes_arg.c) ---- */

enum { SEASON_ARG_LEVEL_BETTER, SEASON_ARG_LEVEL_EXTRA, SEASON_ARG_LEVEL_PENS };
/* One tie at stage index: one match at the better club (or a neutral ground), or two legs with the second at the
 * better club. */
uint32_t season_arg_tie(uint32_t league, int index, uint32_t better, uint32_t worse, int legs, int code, int level,
                        int neutral, int name);
/* The Primera's clubs by the relegation averages, the worst first, as the tie-break matches left them. */
int season_arg_avg_order(uint32_t prm, int32_t *id, float *avg, int max);
/* The clubs that go down by the averages and the annual table this season (season_arg_down_places). */
void season_arg_prm_down(uint32_t prm, int *avg, int *tab, int *season);
/* A club of the second division goes up or down, as its class does it (0x408d54, 0x4086ad..0x4086ed). */
void season_arg_second_go_up(uint32_t second, uint32_t club);
void season_arg_second_go_down(uint32_t second, uint32_t club);

#define SEASON_ARG_NAME_TIEBREAK 0x452      /* "Relegation Playoff" (BelThird 0x4222a1) */
#define SEASON_ARG_NAME_CHAMPIONSHIP 0x46b  /* "Championship" */
#define SEASON_ARG_NAME_LIB 0xa0            /* "Playoff": the Liguilla Pre-Libertadores */
#define SEASON_ARG_NAME_SUD 0x458           /* "Promotion Playoff" (BelThird 0x4220b9): the Liguilla Pre-Sudamericana,
                                             * and the second division's
                                             * second final. */
#define SEASON_ARG_NAME_REDUCIDO 0x45a      /* the class's Reducido (ArgSecond::create_schedule 0x4078a7) */

/* Pure: how a row of the second division relegates by its averages (audit H of 0.7.4): 0 no, 1 the worst averages, 2
 * the worst average of each affiliation (es.wikipedia Campeonato de Primera B Nacional 2002-03 to 2011-12). */
int season_arg_second_avg_of(int row);
/* Pure: the clubs that go down. */
int season_arg_second_avg_pick(int mode, const int *direct, const int *skip, int n, int down, int *out);
/* Pure: 1 when a club has direct affiliation: its zone record, and the four clubs of Rosario and Santa Fe that the
 * databases hold in the Interior Zone (es.wikipedia Anexo:Clubes directamente afiliados a la AFA). */
int season_arg_direct(const char *zone, const char *club);

#endif
