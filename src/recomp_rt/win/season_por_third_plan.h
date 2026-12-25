/* The plans of Portugal's third tier after its series (0.7.4 slices 12 and 12b, items P22 to P24, S12 and S13; spec
 * the research notes; the real forms in the research notes). */
#ifndef RECOMP_SEASON_POR_THIRD_PLAN_H
#define RECOMP_SEASON_POR_THIRD_PLAN_H

#include "season_template.h"

/* The forms of the second stage, by the season of the rules row (its start year). */
typedef enum {
    POR_NONE = 0,
    POR_PLAYOUT3,       /* 2001/02 to 2003/04: the 16th of each zone in a play-out of three, one meeting, neutral */
    POR_KO4,            /* 2005/06, 2006/07: a knockout of four, two-leg semi-finals, a final of one match, neutral */
    POR_GROUP3,         /* 2009/10 to 2011/12: the zone winners in a group of three, the first two go up */
    POR_GROUPS_KO4,     /* 2007/08: promotion groups of 6, relegation groups of 4, then the knockout of four */
    POR_GROUPS_TIE,     /* 2013/14, 2014/15: two promotion groups of 8, two relegation groups in each zone, the
                         * runners-up tie, a final, play-out ties. */
    POR_GROUPS_CROSS,   /* 2016/17: as POR_GROUPS_TIE2, the runners-up play the Segunda Liga's 17th and 18th */
    POR_LIGA3_TWO,      /* 2021/22, 2022/23: two promotion series of 4, a final, the runners-up tie, then the 16th
                         * above; relegation series of 4 */
    POR_LIGA3_ONE,      /* from 2023/24: one promotion series of 8, the 3rd plays the 16th of Liga Portugal 2;
                         * relegation series of 6 */
    POR_KO8,            /* 2017/18, 2018/19: a knockout of 8, two-leg quarter-finals and semi-finals, a final */
    POR_GROUPS2,        /* 2020/21: two promotion groups of 4, a final; the Liga 3 qualification groups of 4 */
    POR_GROUPS_KO4_ONE, /* 2008/09: promotion groups of 6, one relegation group of 6, then the knockout of four */
    POR_GROUPS_TIE2,    /* 2015/16: as POR_GROUPS_TIE with play-outs of two rounds */
    POR_BEST2,          /* 2019/20 (L22): the season in full, the two clubs with the most points go up, none down */
    POR_GROUPS2_NOQ     /* 2020/21 when the next season has no Liga 3 (no extra division): no qualification groups */
} PorForm;
#define POR_FORM_LAST POR_GROUPS2_NOQ

typedef struct {
    int first, last;            /* the start years of the rows (last 0: every later row) */
    PorForm form;
    char field;                 /* 'p' the playoffs text, 's' the split text, 'u' the up text of the row holds `part` */
    const char *part;
} PorFormRow;

/* The form rows, in order (season_por_third_plan.c). */
extern const PorFormRow season_por_third_rows[];
extern const int season_por_third_row_count;

/* The form of a season whose row has these texts (NULL counts as empty), or POR_NONE. A row whose text no longer
 * holds the part plays no second stage, so the format-row check shows a changed row. */
PorForm season_por_third_form(int season, const char *playoffs_text, const char *split_text, const char *up_text);

/* The clubs that go down from the play-out group of 2001/02 to 2003/04: 2 when the text says the other two go down
 * (2001/02), 1 when it says the last club goes down (2002/03, 2003/04). */
int season_por_third_playout_down(const char *playoffs_text);

/* The stages of phase k of a form: *promo promotion stages (groups, ties, finals), then *rel stages that decide who
 * goes down (relegation groups, play-out ties) or, in 2020/21, the Liga 3 qualification groups. */
int season_por_third_phase_stages(PorForm form, int k, int *promo, int *rel);

/* The stage slots of each phase after the base slots (`base`: 2 for the class's three zones, 1 for the two groups of
 * the new form). */
int season_por_third_phases(PorForm form, int base, int first[3], int last[3]);

/* The stage count of a form. */
int season_por_third_count(PorForm form, int base);

/* The rank of clubs by points per match, best first: points[i] in matches[i]. A level pair keeps the lower index
 * first. out gets the indexes. */
void season_por_third_rank(const int *points, const int *matches, int n, int *out);

/* Two groups of eight or four from a ranked list of 2k clubs (best first), in a snake: ranks 1, 4, 5, 8 in group a
 * and 2, 3, 6, 7 in group b (k = 4); k = 2: 1, 4 and 2, 3. */
int season_por_third_snake(int n, int *a, int *b);

/* g groups of `size` from a ranked list of g x size (index 0 best), in a snake over the rows: row r of g ranks goes
 * to the groups in order (r even) or backwards (r odd). out[i * size + j] gets the rank of club j of group i. */
int season_por_third_snake_groups(int g, int size, int *out);

/* The relegation groups of each series: 2007/08 2 (places 7, 9, 11, 13 and 8, 10, 12, 14: the season page), 2008/09
 * and 2013/14 to 2016/17 1. 0 for a form with none. */
int season_por_third_rel_groups(PorForm form);

/* The relegated places of a relegation group of a form. */
int season_por_third_rel_places(PorForm form, int size, int down_each, int *flags);

/* The points a club takes into a group of the second stage from its points in the series: 2007/08 and 2008/09 half,
 * rounded up, in every group (the season pages' tables. */
int season_por_third_carry(PorForm form, int rel, int points);

/* The start points in Liga 3's relegation series of a club at a place of its series. */
int season_por_third_liga3_bonus(PorForm form, int season, int place, int points);

/* Liga 3 2021/22 and 2022/23 (en.wikipedia.org, "Format" of the season pages): the series (0 A, 1 B) that gives the
 * club of a place (0 the top, 3 the 4th) to promotion series g (0: 1A 2B 3B 4A; 1: 1B 2A 3A 4B). */
int season_por_third_liga3_cross(int g, int place);

/* The place (5 to 12) of club j of relegation series g of 2021/22 and 2022/23, and its series in *series: 5A 7A 9A
 * 11A, 6A 8A 10A 12A, 5B 7B 9B 11B, 6B 8B 10B 12B (the same pages). */
int season_por_third_liga3_rel(int g, int j, int *series);

/* 1 when the upper league's club of tie i is at home first. 2016/17: tie 0 (the 17th v the North runner-up) 1, tie 1
 * (the 18th v the South runner-up) 0 (Viseu 2-0 Merelinense and Praiense 0-1 Leixões on 27 May 2017). */
int season_por_third_upper_first(int season, int i);

/* The group (0 North or series 1, 1 South or series 2) whose runner-up is at home first in the runners-up's tie. */
int season_por_third_runner_first(int season);

/* The play-outs of 2013/14 to 2016/17 over the eight relegation groups (0 A to 7 H), home first: the season pages. */
int season_por_third_playout_ties(int season, int *home, int *away);

/* Round 2 (2015/16, 2016/17), from the ties of round 1: home[i] v away[i]. 2015/16: the winners of ties 3 v 2 and 1 v
 * 4; 2016/17: 3 v 1 and 2 v 4 (here from 0). */
int season_por_third_playout_second(int season, int *home, int *away);

/* The real series of a season from the clubs text of its row: "58 (Série A 14, B 14, C 14, D 16)", "80 (8 series of
 * 10)", "48 (3 zones of 16)". sizes gets the clubs of each (north to south). */
#define POR_SERIES_MAX 8
int season_por_third_series(const char *clubs_text, int *sizes);

/* The real series of the clubs of a season (season_por_series_table.c): the long name of the club record, or the name
 * of the list when the season's database has none. */
typedef struct {
    int season, series;
    const char *name;
} PorSeriesClub;
extern const PorSeriesClub season_por_series_clubs[];
extern const int season_por_series_club_count;

/* 1 when the base series. */
int season_por_third_holds(PorForm form, int season, int n, const int *sizes);

/* Series that hold no table (L28): of[i] is the series of club i of `count` (-1: none), n the series. */
int season_por_third_few(int n, int *of, int count);

/* The sizes of the series when the tier has only `have` clubs: the largest series (the last of them) gives one club
 * at a time. */
int season_por_third_short(int n, int *sizes, int have);

/* The clubs that go down directly from a series of `size`: the row's `down`, at most half of the series. */
int season_por_third_down_cap(int size, int down);

/* The clubs of each series that go down directly, from the down text. */
void season_por_third_series_down(const char *down_text, int n, int *down);

/* The worst clubs of the place above the direct places over the zones that go down too ("the 2 worst 12th-placed
 * clubs", 2009/10 and 2011/12), or 0. */
int season_por_third_worst(const char *down_text);

/* The knockout of four of 2005/06 to 2008/09: the series winners A to D (0 to 3) in tree order, home first in the
 * first leg. */
void season_por_third_ko4_tree(int season, int *tree);

/* 2020/21: place (2 to 5) and series of club j (0 to 3) of qualification group g (0 to 7): the pairs of series A and
 * B, C and D, E and F, G and H give two groups each, 2nd and 3rd of one with 4th and 5th of the other (the page). */
int season_por_third_qualify(int g, int j, int *series);

/* 2013/14 to 2016/17: the place (3 to 10) and series of club j (0 to 7) of relegation group g (0 A to 7 H): the 3rd
 * to 10th of the series; in 2016/17 the 7th to 10th of neighbouring series (A and B, ...) swap. */
int season_por_third_rel8(int season, int g, int j, int *series);

/* The days that a form needs after the last round of its zones or series. */
int season_por_third_need_days(PorForm form);

/* The zones' dates moved earlier so that the second stage fits. */
int season_por_third_zone_dates(int base, const int *days, int n, int target, int mode, SeasonTemplateDate *out,
                                char *why, int why_size);

#endif
