/* The play-offs of Northern Ireland, the Republic of Ireland and Wales by season (0.7.4 slice 18, items P29, P30, P55,
 * P57 and P59). Pure C (ctest season_uk_po_plan); the game part is season_uk_po.c. The ties are the plans of
 * season_finals_plan.h: one match with extra time and penalties, or two legs (the away goals rule of the season comes
 * from tools/seasons/tie_rules.tsv).
 *
 * Sources (pages read on 2 December 2026): the season pages of en.wikipedia.org named at each form, and for the rules of
 * the entrants "Cymru Premier", "NIFL Premiership" and faw.cymru "2025/26 JD Cymru Premier European Play-Offs
 * explained". */
#ifndef RECOMP_SEASON_UK_PO_PLAN_H
#define RECOMP_SEASON_UK_PO_PLAN_H

#include "season_finals_plan.h"

/* ---- The European play-offs of Wales and Northern Ireland ---- */

#define UK_EURO_MAX 6

typedef struct {
    int last;           /* the last table place (from 1) that can play */
    int prize;          /* 1: the winner takes a European place; 0: it plays for a place outside the game */
    int six;            /* 1: with one league place before the play-off six places can play (Wales): five clubs whose
                         * absent club is 2nd or 3rd give the best of them a bye to the final */
    int ticket;         /* 1: the League Cup winner of the league goes to the final (Northern Ireland from 2025/26) */
} UkEuroForm;

/* Pure: 1 when the play-offs text of a nir_prm row has no play-off with the First Division. */
int uk_prm_no_tie(const char *playoffs);

/* The form of a season (the start year of the rules row) of wel_first or nir_prm. 0: no play-off. */
int uk_euro_form(const char *file, int season, UkEuroForm *f);

/* The entrants as row indexes (from 0) in table order. places: the league places of the nation in the coming access
 * list, the champion's included. cup_row: the row of the club that takes the cup place, -1 for one outside the table.
 * The direct places go to the best clubs less the cup club; with a prize the last of `places` is the play-off's, with no
 * prize the play-off comes after all of them. Returns the count (0 when fewer than 2 can play). */
int uk_euro_pick(const UkEuroForm *f, int places, int cup_row, int rows, int out[UK_EURO_MAX]);

/* 1 when five clubs give the best of them a bye to the final (f->six): the first two of the entrants are not the
 * places of a full bracket. */
int uk_euro_bye(const UkEuroForm *f, int places, const int *row, int n);

/* The ties of n clubs (seed 0 the best placed): 2 to 6. bye: the form of five above. ticket: the seed of the club that
 * goes to the final, or -1. Every tie is one match at the better placed side. Returns 0 for a count with no form. */
int uk_euro_plan(int n, int bye, int ticket, FinPlan *p);

/* The texts of every plan that a season can play, joined by "|": the list of play_off_forms.tsv (the ctest compares
 * them; the game notes the one form that it plays). 0: no play-off or no room. */
int uk_euro_forms(const char *file, int season, char *out, int size);

/* ---- The promotion and relegation ties of Ireland and Northern Ireland ---- */

/* The plan of a season of ire_first or nir_first: seed 0 the club of the division above, seed 1 on the play-off places of
 * the division below. *places gets those places. 0: the class plays. */
int uk_tie_plan(const char *file, int season, FinPlan *p, int *places);

/* 1 in a season of ire_prm whose two places above the direct place play one match, whose loser plays the First
 * Division's club (2009 and 2010). */
int uk_playout_season(const char *file, int season);
void uk_playout_plan(FinPlan *p);

#endif
