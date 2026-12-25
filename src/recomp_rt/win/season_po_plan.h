/* The plans of the play-off group and the stage final (0.7.4 slice 4; spec
 * the research notes, the shapes group:N, final:N and title:N of
 * the research notes). */
#ifndef RECOMP_SEASON_PO_PLAN_H
#define RECOMP_SEASON_PO_PLAN_H

#define SEASON_PO_GROUP_MAX 8           /* the most clubs of a play-off group */

/* 1 when a playoffs text of the rules table names a promotion play-off group ("3rd-6th: promotion play-off group (one
 * place)"): the promotion play-off places play a mini-league after the season, not a ladder. */
int season_po_group_text(const char *playoffs_text);

/* The meetings of the clubs of such a group (1 when the text says "single round robin", else 2), and 1 when its
 * matches are at neutral grounds ("neutral venue"). */
int season_po_group_meetings(const char *text);
int season_po_group_neutral(const char *text);

/* The divisor of the start points of a play-off group of a file and season (the row's start year), or 0 for none. */
int season_po_group_divisor(const char *file, int season);

/* The start points of the clubs of a group from their league points: start[i] as season_po_group_divisor says. */
void season_po_group_start(const int *points, int n, int divisor, int *start);

/* The rounds of a group of n clubs that meet `meetings` times: meetings x (n - 1), n rounded up to even. */
int season_po_group_rounds(int n, int meetings);

/* The days of round `round` (0 first) of a knockout of n clubs (2 or 4) from today: the draw on *draw and the first
 * match on *play. */
#define SEASON_PO_LEG_GAP 4             /* days between two legs, as the English semi-finals (0x572b20) */
int season_po_knockout_round_days(int n, int semi_legs, int final_legs, int round, int *draw, int *play);

/* The days from today to the last match of a knockout of n clubs (2 or 4), or 0. */
int season_po_knockout_days(int n, int semi_legs, int final_legs);

/* The championship of two stage winners and the best clubs of the aggregate table. */
int season_po_stage_four(const int *order, int n, int w1, int w2, int out[4]);

/* A round of a play-off stage whose tie waits for the winner of a tie of the round before (F327). */
#define SEASON_PO_TIE_SIZE 0x35
int season_po_open_tie(const unsigned char *ties, int count);

/* The day after day `day` of the year `year + *off` (a round date of a stage: day of the year and the year offset
 * from the stage's year +0x40): the next year's day 0 after the last day. */
void season_po_day_on(int year, int *day, int *off);

#endif
