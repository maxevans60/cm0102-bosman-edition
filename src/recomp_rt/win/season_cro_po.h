/* The Croatian promotion play-offs of two groups, 2001/02 to 2004/05, and 2005/06 with none (0.7.4 slice 14, item P47): season_cro_po.c. */
#ifndef RECOMP_SEASON_CRO_PO_H
#define RECOMP_SEASON_CRO_PO_H

#include <stdint.h>

/* After each set_up_rules of a Croatian league (season_sizes_cro_rules, the last rules step): the places, the stage
 * count and the notes of a season with the play-offs. */
void season_cro_po_rules(uint32_t obj);

/* CroA2a::advance_stage 0x516060 and the result handler 0x7ebc40: 1 when the North plays the play-offs this season. */
int season_cro_po_advance(uint32_t obj);
int season_cro_po_result(uint32_t obj, int stage);

/* Before the chain CroA1 0x5150f0: after a season of form 3 the North's winner does not go up. */
void season_cro_po_chain(void);

/* For season_playoffs_hold: 2 entry e waits for the play-offs, 1 they are settled, 0 none. */
int season_cro_po_unfinished(int e, int year, const char **file);

/* Pure. */
int season_cro_po_form(int season, const char *playoffs_text);

#define CRO_PO_TIES 2
#define CRO_PO_TEXT 64
enum { CRO_PO_N1, CRO_PO_S1, CRO_PO_LOSER, CRO_PO_A11, CRO_PO_A12 };   /* the sides of a tie */

/* What a season plays: the sides of each tie, its legs and the side (0 the first, 1 the second) at home in the first
 * leg. */
typedef struct {
    int together;               /* 1: both ties are drawn at once */
    int upper_places;           /* the Prva HNL's places in the ties */
    struct { int a, b, legs, host; } tie[CRO_PO_TIES];
} CroPoPlan;

/* The plan of a form (season_cro_po_form) in a season; 0 for none. */
int season_cro_po_plan(int season, int form, CroPoPlan *p);

/* The form:<text> of the format-row check, made from the plan: 1, or 0 for none. */
int season_cro_po_text(int season, int form, char out[CRO_PO_TEXT]);

#endif
