/* The clubs of a state championship's record by edition (0.7.4 slice 21c), pure part (ctest season_bra_pick). */
#ifndef RECOMP_SEASON_BRA_PICK_H
#define RECOMP_SEASON_BRA_PICK_H

#include <stdint.h>

typedef struct {
    uint32_t club;
    int reputation, index;          /* the place in the club table */
    int record;                     /* 1: the championship's record, 0: its lower record */
    int stayed, down;               /* of the last edition: stayed up, went down */
} BraPickClub;

/* Puts the n clubs in pick order. known: the last edition is known. The clubs that came up (in the record, not stayed), the
 * other clubs of the record, the lower record, and last the clubs that went down; each by reputation, then index. */
void season_bra_pick_order(BraPickClub *c, int n, int known);

/* The record of an edition of `want` clubs: puts the clubs in order, the first want get record 1 and the others 0. Returns
 * the clubs with the record (fewer than want when n is). */
int season_bra_pick_record(BraPickClub *c, int n, int known, int want);

/* 1 when the record of an edition of the class's form is set to the class's count: fewer clubs than it, or more after an
 * edition of a form. have clubs with the record; known and form: the last edition is known and played a form. */
int season_bra_pick_class_acts(int have, int count, int known, int form);

/* The first row that goes down of n rows when `down` do, or -1 (no such table). */
int season_bra_pick_class_last(int n, int down);

#endif
