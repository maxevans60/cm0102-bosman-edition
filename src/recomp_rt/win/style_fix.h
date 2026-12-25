/* The manager style fix (RULE_MANAGER_STYLE_FIX, issue 289, spec the research notes). */
#ifndef RECOMP_STYLE_FIX_H
#define RECOMP_STYLE_FIX_H

#include <stdint.h>

#include "style_marks.h"

typedef int (*StyleFixRandom)(int n);                      /* 0 to n - 1 */

typedef struct {
    uint8_t *record;        /* the person's non-player record (0x44 bytes) */
    uint8_t marks;          /* researched: bit 0 Attacking, 1 Directness, 3 Pressing (style_marks.h) */
    int reputation;         /* the club's (+0x80) */
    const StyleFirstDay *list;
    uint32_t list_n;
} StyleFixPerson;

/* The band that the rule draws from for a club band: the band itself when it has people, else the nearest band with
 * people, the lower one on a tie. -1 when the list is empty. */
int style_fix_draw_band(const StyleFirstDay *list, uint32_t n, int band);

/* Why a new manager gets no refill, or STYLE_FIX_DONE. */
enum {
    STYLE_FIX_DONE = 0,
    STYLE_FIX_NO_MARKS,     /* the game has no researched marks (style_marks_needed 0) */
    STYLE_FIX_HUMAN,        /* a human manager */
    STYLE_FIX_NATIONAL,     /* a national team */
    STYLE_FIX_SHARED,       /* a record of two staff rows */
    STYLE_FIX_NO_RECORD,
    STYLE_FIX_RESEARCHED,   /* all three values are researched */
    STYLE_FIX_NO_LIST       /* the game has no first-day list, or it is empty */
};

/* The bits of the three values that the fix covers. */
#define STYLE_FIX_BITS 0x0bu

/* The refill of one new manager. */
int style_fix_refill(StyleFixPerson *p, int marks_known, int human, int national, int shared, StyleFixRandom random);

/* The Repair button of a running game: what it still has to run. */
enum { STYLE_REPAIR_POSITIONING = 1, STYLE_REPAIR_STYLE = 2 };
int style_fix_repair_due(int positioning_done, int style_on, int style_done, int marks_known);
/* The question of the confirm: Turn on (turn_on 1), else Repair by what it runs (STYLE_REPAIR_* bits). */
const char *style_fix_confirm_text(int turn_on, int due);

/* The game side (style_fix.c): after a writer of club +0xcf whose manager before was old. */
/* A new game was made (season.c, create_game): the first-day list from the managers of its clubs. */
void style_fix_first_day(void);
void style_fix_seen(uint32_t club, uint32_t old, const char *where);
/* A game ends, starts or loads (season.c): the test count takes the managers again at the next daily update. */
void style_fix_reset(void);
/* The game's Repair: what it still has to run (style_fix_repair_due for the running game). */
int style_fix_repair_now(void);
/* The style refill of Repair: the rule for every computer club's current manager, once; sets the mark in the rules
 * part. */
int style_fix_repair(void);

#endif
