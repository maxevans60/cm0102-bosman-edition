/* The play-off group and the stage final (0.7.4 slice 4; the shapes group:N, final:N and title:N of
 * docs/research/2026-12-01-format-shapes.md). The stages that a league plays after or beside its table, built from
 * the original's own stage classes:
 * - a play-off group: a League_Stage of a few clubs that meet at home and away on dates of their own, as BelSecond::
 *   create_playoff_group 0x420230 makes its group (League_Stage::League_Stage 0x68b100 at 0x420417);
 * - a stage table: a League_Stage of all the league's clubs with no dates, that takes the league's results of one
 *   stage, as JapJ1::create_half_season_stage 0x663c20 (0x68b100 at 0x663d77) and JapJ1::add_result 0x663940;
 * - a knockout of 2 or 4 clubs: a Cup_Stage (Cup_Stage::Cup_Stage 0x522e00) with a round table made here (0x68 bytes a
 *   round, docs/research/2026-10-17-cup-round-record.md), the fixed bracket of tree mode 1 (Cup_Stage::
 *   map_fixture_tree 0x5241e0: entrant i in tie i / 2, home first; the winner of tie t in tie t / 2 of the next round).
 * Each sits in the league's stage array (+0xc, +0x2c the stages of the season, +0x30 the last one made), which the
 * League save 0x6891c0 and load 0x687b10 walk from 0 to +0x30, so a stage is in the array before +0x30 counts it.
 * League::update_for_date 0x6847c0 closes the season only when +0x30 = +0x2c - 1 and the table and every stage up to
 * +0x30 are complete (0x6849aa..0x6849e3); before that it calls advance_stage (vtable +0x28), where the caller makes
 * the next stage.
 *
 * The callers own the rules of a nation; the functions here only build and read. The base game never calls them (each
 * caller acts only in season games). */
#ifndef RECOMP_SEASON_PO_SHAPES_H
#define RECOMP_SEASON_PO_SHAPES_H

#include <stdint.h>

#define SEASON_PO_NAME_PLAYOFF 0xa0     /* the name of a play-off stage: BelSecond's group 0x41f9a8, England's 0x57316b */
#define SEASON_PO_NAME_FIRST 0x439      /* the first stage of a season of two (JapJ1 0x663d07: 0x439 + half) */
#define SEASON_PO_NAME_SECOND 0x43a
#define SEASON_PO_NAME_CHAMPIONSHIP 0x46b   /* "Championship" (season_arg_stages.c) */
#define SEASON_PO_KNOCKOUT_DAYS 12      /* a knockout of 4 with semi-finals of one match: semi-finals on day 4, final
                                         * legs on days 8 and 12 (season_po_knockout_days(4, 1, 2)) */
#define SEASON_PO_VENUE_HOME 0          /* the venue flags of a round: the home club's ground */
#define SEASON_PO_VENUE_NEUTRAL 4       /* a neutral venue (Stadium::set_fixture_venue 0x85c260; EngFirst's final) */

/* A play-off group of n clubs (at most SEASON_PO_GROUP_MAX, list order) at stage index of the league. The clubs meet
 * twice; the rounds are weekly from the first day at least 2 days away that has the weekday of the league's last
 * date, with that date's record (its time and match slots). start gives each club's start points (NULL: none).
 * Returns the stage, or 0; *days gets the days from today to the last round. */
uint32_t season_po_group_make(uint32_t league, int index, const uint32_t *club, int n, const int *start, int *days);

/* The same with the meetings (1 or 2) and the venue of every round (SEASON_PO_VENUE_HOME or SEASON_PO_VENUE_NEUTRAL). */
uint32_t season_po_group_make_at(uint32_t league, int index, const uint32_t *club, int n, const int *start,
                                 int meetings, int venue, int *days);

/* The clubs of a League_Stage or a league in the order of their places (it sorts the table first). Returns the count. */
int season_po_order(uint32_t stage, uint32_t *club, int max);

/* The table row index of a club in a league, or -1. */
int season_po_row_of(uint32_t league, uint32_t club);

/* The points of a club in a League_Stage or a league (row +0x19), or 0 when it has no row. */
int season_po_points(uint32_t league, uint32_t club);

/* A stage table at index: a League_Stage of all the league's clubs with no dates, in which each club plays `matches`
 * matches (League::check_complete 0x689ad0 compares +0x11 of each row with them, 0x689b47..0x689b58). name: the stage
 * name id. Returns the stage, or 0. */
uint32_t season_po_table_make(uint32_t league, int index, int name, int matches);

/* Gives a league match to the stage table at index: League::add_result 0x685d30 with match +0x42 the index and no
 * stats (as ArgPrm::add_result gives its zone tables, season_arg_stages.c), then sorts that table. */
void season_po_table_add(uint32_t league, uint32_t match, int index);

/* A knockout of n clubs (2 or 4, tree order: club 2i at home to club 2i + 1 in the first round) at stage index. A
 * semi-final of one match (extra time and penalties) or two legs; a final of one or two legs (extra time and
 * penalties in the deciding match). The draws and matches from today (season_po_knockout_round_days): semi-finals on
 * day 4 (second legs day 8), the final drawn the day after the semi-finals' last match and played 3 days later (its
 * second leg 4 days after); a final alone on day 4 (second leg day 8). season_po_knockout_days gives the total. name:
 * the stage name id. Returns the stage, or 0. */
uint32_t season_po_knockout_make(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                 int final_legs, int name);

/* The same with the venue of the final (SEASON_PO_VENUE_HOME or SEASON_PO_VENUE_NEUTRAL). */
uint32_t season_po_knockout_make_at(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                    int final_legs, int name, int final_venue);

/* The same with the away goals rule of its rounds of two legs: away_off 1 turns it off (the caller reads the season's
 * tie rule, season_tie_away of season_tie_rules.h); 0, as the two functions above, leaves it on. */
uint32_t season_po_knockout_make_rules(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                       int final_legs, int name, int final_venue, int away_off);

/* The same with the level rule of every round (0.7.4 slice 19b): SEASON_PO_LEVEL_PENALTIES as above;
 * SEASON_PO_LEVEL_HOME: a round of one match, the home side goes through after 90 minutes (round +0x0d 0x800, which
 * Cup::create_tie_fixtures 0x51cb90 turns into 0x800 on the fixture when the home side's list byte +4 is below the away
 * side's, 0x51cdb6..0x51cdc1: the seeds here are the list order); SEASON_PO_LEVEL_AWAY_HOST: a round of two legs, away
 * goals, then the side with the second leg at home (season_po_tie_result); SEASON_PO_LEVEL_AWAY_OFF: a round of two legs
 * without the away goals rule (season_po_knockout_make_rules). */
#define SEASON_PO_LEVEL_PENALTIES 0
#define SEASON_PO_LEVEL_HOME 1
#define SEASON_PO_LEVEL_AWAY_HOST 2
#define SEASON_PO_LEVEL_AWAY_OFF 3
uint32_t season_po_knockout_make_level(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                       int final_legs, int name, int final_venue, int level);

/* From the wrap of Cup::decide_tie_winner 0x51f2f0 (season_uefa.c), after the original, with its result in cpu.eax: a
 * tie of a SEASON_PO_LEVEL_AWAY_HOST round. Its deciding word +0x0f is 0, so the original tests no 0x800 (0x51f652), no
 * extra time (0x51f696), then the away goals (0x51f751..0x51f788), then no penalties (0x51f79e) and gives 4: undecided
 * (0x51f877). The second leg's home side then goes through as 0x800 sends it (+0x3d 8, result 1, 0x51f65d). The mark of
 * such a round is 0x800 in +0x11, which is read only for the extra match after such a tie (0x51ac80). 1 when it did. */
int season_po_tie_result(uint32_t fixture);

/* The winner (result 1) and the finalist (result 2) of a complete knockout stage. */
int season_po_knockout_winners(uint32_t stage, uint32_t *win, uint32_t *second);

/* The stage at index of a league (0 to +0x30), or 0. */
uint32_t season_po_stage_at(uint32_t league, int index);

/* 1 when a League_Stage or Cup_Stage is complete (its vtable +0x10, check_complete(0, 1), as 0x6849b3..0x6849be). */
int season_po_stage_done(uint32_t stage);

/* The days to the update day of the league's table entry (its season change), or -1. */
int season_po_days_to_change(uint32_t league);

/* For League::record_season_honours 0x684640, which reads the clubs of rows 0, 1 and 2 (0x68464b..0x684663): the
 * winner to row 0 and the finalist to row 1 (the club pointers, each club stays once). saved gets the club of each row
 * (at most max rows); returns the rows saved, or 0. season_po_rows_restore puts them back. */
int season_po_rows_swap(uint32_t league, uint32_t win, uint32_t second, uint32_t *saved, int max);
void season_po_rows_restore(uint32_t league, const uint32_t *saved, int n);

/* After League::record_final_positions 0x68aa30 (club +0x5f the row index + 1 of each club of the division, 0x68aa6d):
 * the winner takes place 1, the finalist place 2, and the other clubs of the division follow in their table order. */
void season_po_final_places(uint32_t league, uint32_t win, uint32_t second);

#endif
