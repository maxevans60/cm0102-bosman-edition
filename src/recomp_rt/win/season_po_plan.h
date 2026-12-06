/* The plans of the play-off group and the stage final (0.7.4 slice 4; spec docs/specs/2026-12-01-release-0.7.4-spec.md,
 * the shapes group:N, final:N and title:N of docs/research/2026-12-01-format-shapes.md). Pure functions: no game
 * memory, so tests/seasons/test_season_po_plan.c runs them alone. The runtime is season_po_shapes.c. */
#ifndef RECOMP_SEASON_PO_PLAN_H
#define RECOMP_SEASON_PO_PLAN_H

#define SEASON_PO_GROUP_MAX 8           /* the most clubs of a play-off group */

/* 1 when a playoffs text of the rules table names a promotion play-off group ("3rd-6th: promotion play-off group (one
 * place)"): the promotion play-off places play a mini-league after the season, not a ladder. The encoder reads the
 * same words (tools/seasons/encode_leagues.py GROUP_PLAYOFF), so the format table gives group:N for that row. */
int season_po_group_text(const char *playoffs_text);

/* The meetings of the clubs of such a group (1 when the text says "single round robin", else 2), and 1 when its matches are
 * at neutral grounds ("neutral venue"). */
int season_po_group_meetings(const char *text);
int season_po_group_neutral(const char *text);

/* The divisor of the start points of a play-off group of a file and season (the row's start year), or 0 for none.
 * Each club of the group starts with (its league points - the points of the lowest club of the group) / divisor,
 * rounded to the nearest (a half up). */
int season_po_group_divisor(const char *file, int season);

/* The start points of the clubs of a group from their league points: start[i] as season_po_group_divisor says. */
void season_po_group_start(const int *points, int n, int divisor, int *start);

/* The rounds of a group of n clubs that meet `meetings` times: meetings x (n - 1), n rounded up to even. */
int season_po_group_rounds(int n, int meetings);

/* The days of round `round` (0 first) of a knockout of n clubs (2 or 4) from today: the draw on *draw and the first
 * match on *play. The first round is drawn tomorrow and played on day 4. A final after semi-finals is drawn the day
 * after the semi-finals' last match (day 4, or day 4 + SEASON_PO_LEG_GAP with two legs) and played 3 days after its
 * draw. Returns 1, or 0 for no such round. */
#define SEASON_PO_LEG_GAP 4             /* days between two legs, as the English semi-finals (0x572b20) */
int season_po_knockout_round_days(int n, int semi_legs, int final_legs, int round, int *draw, int *play);

/* The days from today to the last match of a knockout of n clubs (2 or 4), or 0. */
int season_po_knockout_days(int n, int semi_legs, int final_legs);

/* The championship of two stage winners and the best clubs of the aggregate table (the K League 2004 to 2006):
 * order holds the clubs of the aggregate table, best first (n of them); w1 and w2 are the winners of the first and the
 * second stage. A club that wins both stages takes the first stage's place, and the best club of the aggregate table
 * that is not in takes the second's. The other two places go to the best two clubs of the aggregate table that are
 * not stage winners. The stage winner with the better aggregate place plays the lower of those two; the other stage
 * winner plays the higher. out gets the tree order of the knockout: {first stage winner, its opponent, second stage
 * winner, its opponent}; each stage winner is at home in the semi-final, and the winner of the first semi-final at
 * home in the first leg of the final. Returns 4, or 0 when the table has too few clubs. */
int season_po_stage_four(const int *order, int n, int w1, int w2, int out[4]);

/* A round of a play-off stage whose tie waits for the winner of a tie of the round before (F327). The round's ties are
 * count blocks of SEASON_PO_TIE_SIZE bytes (the stage's ties of the round, +0xad): side k has its list slot at +2k and
 * the tie and round it came from at +0x0a + 2k and +0x0e + 2k (Cup::set_home_teams_for_round 0x51e870), and +0x34 is
 * set once the round is drawn (Cup::draw_round 0x51c410, 0x51c633). Cup::draw_round waits a day only for a slot
 * with no club (0x51c47c..0x51c4b1, then 0x51c4e9 moves the draw dates); a side with slot -1 that waits for a winner
 * passes, so the round was drawn without its club. Returns the index of the tie of the round before that a side waits
 * for, or -1 when no side waits or the round is drawn already. */
#define SEASON_PO_TIE_SIZE 0x35
int season_po_open_tie(const unsigned char *ties, int count);

/* The day after day `day` of the year `year + *off` (a round date of a stage: day of the year and the year offset
 * from the stage's year +0x40): the next year's day 0 after the last day. */
void season_po_day_on(int year, int *day, int *off);

#endif
