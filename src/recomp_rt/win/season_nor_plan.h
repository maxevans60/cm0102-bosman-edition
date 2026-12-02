/* Norway's play-off between the 1. divisjon and the top division by season (0.7.4 slice 15, items P37 and X55).
 * Pure, so ctest season_den_plan runs it alone. The game side is the play-off over four of season_playoffs.c.
 *
 * Sources read on 2 December 2026 (seasons of the rules rows: the real year less 1):
 * - Rows 2008 and 2009: en.wikipedia "2009 Eliteserien promotion/relegation play-offs" and the page of 2010;
 *   no.wikipedia "Kvalifisering til Tippeligaen 2010". Semi-finals of one match: the 14th of the Tippeligaen at home to
 *   the 5th (Fredrikstad v Sarpsborg 08, Hønefoss v Ranheim after extra time), the 3rd at home to the 4th (Kongsvinger v
 *   Sogndal, Fredrikstad v Løv-Ham). A final of two legs, the first at the winner of the first (Sarpsborg 08, Hønefoss).
 * - Rows 2011 to 2017: en.wikipedia "2012 Eliteserien promotion/relegation play-offs" to 2015, and "2016 Norwegian First
 *   Division" to 2018. The 3rd at home to the 6th, the 4th at home to the 5th, a final of one match, then two legs against
 *   the 14th. The final was at the winner of the 3rd v the 6th (2012 Ull/Kisa, 6th, at home to Bodø/Glimt, 5th; 2013
 *   Mjøndalen, 6th, to Ranheim, 4th); for real 2018 the page names the better place.
 * - Rows 2018 on: en.wikipedia "2019 Norwegian First Division" to "2026 Norwegian First Division". The 5th at home to
 *   the 6th, the 4th at home to that winner, the 3rd at home to the next, one match each, then the 14th.
 * - The last tie's first leg: at the lower club in 2012, 2015, 2016, 2019, 2023 and 2024, at the upper club in 2013, 2014,
 *   2017, 2018, 2022 and 2025 ("2012 Tippeligaen" to "2025 Eliteserien"), so it is drawn. One match on neutral ground in
 *   2020 and 2021 (the rows' text). */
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
