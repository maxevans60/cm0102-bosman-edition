/* The Italian rules of the league sizes that depend only on numbers (0.7.2 gap fixes, rows 30 and 32 of the size
 * gaps; season_sizes_ita.c applies them to the game). */
#ifndef SEASON_ITA_RULES_H
#define SEASON_ITA_RULES_H

/* The last season of the tie-break match. */
#define ITA_SPAREGGIO_LAST 2004

/* The tie-break zone of row `row` of a Serie B table of `clubs` rows in the season of `year` with `up` direct
 * promotion places and `down` direct relegation places. */
int ita_serie_b_zone(int year, int clubs, int up, int down, int row);

/* The first season in which Serie A again plays a tie-break match, for the title and the relegation line only
 * (open item 254). */
#define ITA_SERIE_A_SPAREGGIO_BACK 2022

/* The tie-break zone of row `row` of a Serie A table of `clubs` rows with `down` direct relegation places. */
int ita_serie_a_zone(int year, int clubs, int down, int row, int class_zone);

/* A club as compare_clubs_by_seeding_pot 0x640590 reads it. */
typedef struct {
    int has_last, last_is_b, last_is_a, cur_is_b, last_is_cur, place;
} ItaCupClub;

/* The seeding pot of a club in the Coppa Italia (0x640590): 4 down from Serie A into Serie B or Serie B 3rd to 6th, 3
 * Serie B 7th to 14th, 2 Serie B 15th to the 3rd-last or now in Serie B from below, 1 any other. */
int ita_cup_pot(const ItaCupClub *club, int b_count);

/* The count of the last Serie B that ita_cup_pot takes. */
int ita_cup_b_count(int scanned, int season, int start);

/* The play-out of a C1 group. */
typedef struct {
    int ties, slot[4], direct;
} ItaPlayout;
void ita_c1_playout(int year, int clubs, ItaPlayout *p);

/* The points gap of the play-out: no tie when its clubs are more than 8 points apart, and the lower club goes down.
 * */
#define ITA_PLAYOUT_GAP 8
int ita_c1_gap_rule(int year);

/* Takes out each tie of `p` whose rows are more than ITA_PLAYOUT_GAP apart on `points` (by row): its lower row goes
 * to down[], its higher row to safe[], in the order of the ties. */
int ita_c1_playout_gap(ItaPlayout *p, const int *points, int *down, int *safe);

/* The form of Serie A's tie-break round from 2022/23 (item P17 of 0.7.4; rows ita-359 to ita-444). */
typedef struct {
    int legs;                   /* +0x21 */
    unsigned first;             /* +0x0d: the bits to set after 0x83 (golden goal, extra time, penalties) are cleared */
    unsigned decide;            /* +0x0f */
    unsigned venue;             /* +0x13: 0 the clubs' grounds, 4 neutral */
    int lower_home_first;       /* 1: each tie's two clubs swap, so the club ahead is at home in the second leg */
} ItaTiebreakForm;

/* The form of a tie-break round of the season of `year` (the rules row's start year) whose ties include the title tie
 * (title 1) or not. 0 for a season before 2022/23: the class's round stays. */
int ita_serie_a_tiebreak_form(int year, int title, ItaTiebreakForm *f);

/* 1 when the title tie (one match) and the relegation ties (two legs) of a season are played in two stages: 2023/24
 * on. */
int ita_serie_a_tiebreak_split(int year);

/* From 2026/27 Serie A's tie-break play-off is not held when a club in it is a finalist of a UEFA club competition:
 * the head-to-head table decides (FIGC C.U. 244/A, 27 May 2026, point iv; rows ita-427 and ita-444). */
#define ITA_SERIE_A_UEFA_FINAL_FIRST 2026

/* The tie-break zone of row k of a block of m adjacent Serie A rows level on points, in the season of `year`. */
int ita_serie_a_final_zone(int year, int m, const int *zone, const int *finalist, int k);

#endif
