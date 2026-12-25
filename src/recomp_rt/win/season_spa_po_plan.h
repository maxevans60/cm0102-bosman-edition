/* Spain's third tier play-offs: the part that does not touch the game's memory (0.7.4 slice 11, items P19 to P21 and
 * S14; season_spa_playoffs.c plays them, ctest season_spa_po). */
#ifndef RECOMP_SEASON_SPA_PO_PLAN_H
#define RECOMP_SEASON_SPA_PO_PLAN_H

#include <stddef.h>

enum { FORM_NONE = 0, FORM_P19, FORM_P20, FORM_P21, FORM_S14 };
enum { LEVEL_AWAY = 0, LEVEL_NO_AWAY = 1, LEVEL_ET_HIGHER = 2 };

typedef struct {
    int form;
    int legs;           /* 1 (at neutral grounds) or 2 (the play-off's ties) */
    int title;          /* 0 none, else the legs of the title final */
    int level;          /* LEVEL_AWAY: away goals (two legs), extra time and penalties; LEVEL_NO_AWAY: no away goals;
                         * LEVEL_ET_HIGHER: extra time, then the better league place,
                         * penalties for the same place. */
    int no_playout;     /* 1: nobody goes down and the 16th-placed clubs play no tie (2019/20) */
} SpaPoForm;

/* The form of a rules row's play-offs text (NULL: none). */
SpaPoForm season_spa_po_form(const char *text);
/* The play-off's Cup_Stages. */
int season_spa_po_stages(const SpaPoForm *f);
/* The form for the format-row check (tools/seasons/play_off_forms.tsv): the clubs, the legs (n: neutral grounds), the
 * level rule and the title final; "" for a form with no row there. */
const char *season_spa_po_text(const SpaPoForm *f, char *out, size_t size);
/* 1 when club a (league place pa) is the first side of a tie with club b: one match the better place (the designated
 * home club), two legs the lower place (at home in the first leg; the same place: a). */
int season_spa_po_first(int legs, int pa, int pb);
/* n clubs (2 to 8, even) in pairs (out: indexes, the better place first): the better places v the worse, and then the
 * fewest pairs of one group. */
void season_spa_po_pair(int n, const int *place, const int *group, int *out);
/* The match flags of a one-match tie of LEVEL_ET_HIGHER: extra time 0x2 and then the better place (0x800 the home
 * side, 0x1000 the away side); the same place: extra time and penalties 0x3. */
unsigned season_spa_po_one_flags(int home_place, int away_place);
/* The same for the second leg's flags: penalties 0x1 come in for the same place. */
unsigned season_spa_po_second_flags(unsigned flags, int home_place, int away_place);

#endif
