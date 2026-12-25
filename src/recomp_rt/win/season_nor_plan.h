/* Norway's play-off between the 1. divisjon and the top division by season (0.7.4 slice 15, items P37 and X55). */
#ifndef RECOMP_SEASON_NOR_PLAN_H
#define RECOMP_SEASON_NOR_PLAN_H

#include <stddef.h>
#include <stdint.h>

#define NOR_NEUTRAL_TEXT "one match on neutral ground"      /* of the rows' play-off text */

typedef enum { NOR_FOUR, NOR_THREE, NOR_LADDER } NorForm;

typedef struct {
    NorForm form;
    int lower;                                  /* the play-off places of the 1. divisjon */
    int rounds;
    int final_better;                           /* NOR_FOUR: the final at the better place, else at the first tie's winner */
    uint16_t clubs[4], ties[4], add[4], from[4];    /* a round's clubs, ties, new clubs and first new list entry */
} NorPlan;

/* The plan of a row's season, or 0 for a season with another play-off (one tie, or none). */
int season_nor_plan(int season, NorPlan *p);

/* The form for the format-row check (tools/seasons/play_off_forms.tsv). neutral: the last tie is one match on neutral
 * ground. Returns out. */
const char *season_nor_text(const NorPlan *p, int neutral, char *out, size_t size);

#endif
