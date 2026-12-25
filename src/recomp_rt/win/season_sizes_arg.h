/* The Argentine Primera at its real size. */
#ifndef RECOMP_SEASON_SIZES_ARG_H
#define RECOMP_SEASON_SIZES_ARG_H

#include <stdint.h>

enum { SEASON_ARG_RIVAL, SEASON_ARG_DRAW, SEASON_ARG_DERBY };

/* A club of a zone in the Apertura of a rules row (season 2024: the 2025 season). */
typedef struct {
    int season;
    char zone;              /* 'A' or 'B' */
    const char *club;       /* the long name of the club in the season's database (club.dat +4) */
} SeasonArgZone;

/* A match of an inter-zone or derby round of a rules row: the rival match of the round where both clubs rest, a match
 * of the round of drawn opponents, or a derby of the derby round. */
typedef struct {
    int season;
    int kind;               /* SEASON_ARG_RIVAL, _DRAW, _DERBY */
    int round;              /* the real round (fecha), from 1 */
    const char *home, *away;
} SeasonArgPair;

extern const SeasonArgZone season_arg_prm_zones[];
extern const int season_arg_prm_zone_count;
extern const SeasonArgPair season_arg_pairs[];
extern const int season_arg_pair_count;

/* After the original create_schedule 0x404570 of the Primera (season_sizes_schedule): the dates of the stage (-1 the
 * Apertura or the one table, 0 the Clausura) in the rounds of the row; the template in eax, its count at count_at. */
void season_arg_schedule(uint32_t obj, int stage, uint32_t count_at);

/* The matches of a club of the Primera with n clubs this edition (+0xa7 of the league object). */
int season_arg_matches(uint32_t obj, int n);

/* Before League::create_fixtures 0x6835c0 of any league: the fixed list of the Primera's zones or derby round for
 * this league (the Primera, or its Clausura stage being made), or 0. */
uint32_t season_arg_fixtures(uint32_t league);

/* 1 when a division record is the Argentine third division. */
int season_arg_third(uint32_t record);
/* That record (0 outside a season game): the clubs that the step sends down from the second division go there, where
 * the swap 0x4068d0 finds them again. */
uint32_t season_arg_third_record(void);

/* The order of the Primera's clubs for the size step. */
void season_arg_step_order(uint32_t obj, uint32_t *club, int n);

/* The relegation averages of an Argentine league object (+0x18, +0x34 records of 0x13 bytes. */
void season_arg_averages_fit(uint32_t self, int n, const char *file);
void season_arg_averages_empty(uint32_t self, int n);
/* A club of the second division that went up to the Primera keeps its record while it holds matches of the last three
 * seasons, so a club that comes back after one season counts its season before. */
int season_arg_averages_absent(uint32_t self);

/* tools/recomp/arg_prm.py: a constant of the class for 20 clubs plus (count - 20) in a season game. */
uint32_t rt_arg_count(uint32_t original);

/* tools/recomp/arg_prm.py: the Apertura's date count that create_schedule(0) checks (0x4054a8), 19 in the base game. */
uint32_t rt_arg_apertura_dates(uint32_t obj, uint32_t original);

/* Pure, for the test. */
#define SEASON_ARG_MAX_ROUNDS 64
#define SEASON_ARG_MAX_CLUBS 60
int season_arg_zone_plan(int z, const int *rival, const int *draw, int draw_at,
                         int round[][SEASON_ARG_MAX_CLUBS / 2][2]);

/* Pure: the rounds of one table of n clubs (n even), one meeting, and a derby round of derby[i] (the partner of club
 * i) at round derby_at. */
int season_arg_derby_plan(int n, const int *derby, int derby_at, int round[][SEASON_ARG_MAX_CLUBS / 2][2]);

/* Pure. */
int season_arg_derby_pairs(int n, const int *listed, const int *rep, int *derby);

/* Pure (item 286): the clubs that a rules row of the Primera sends down, by the averages and by the annual table. */
void season_arg_down_places(int row, int *avg, int *tab);
/* The clubs that the swap 0x4068d0 exchanges at most (cmp bl, 4 at 0x4069fb). */
#define SEASON_ARG_SWAP_DOWN 4
/* Pure (item 286): the second division's relegation places of a row. */
int season_arg_second_down_places(int row_down, int changing_rules);
/* The clubs that ArgSecond::create_promotion_cup_stage 0x408630 sends down by the averages (cmp bp, 2 at 0x408666). */
#define SEASON_ARG_CLASS_DOWN 2
/* Pure (item 291): the clubs that leave the second division's class form: the class's 2 and the surplus over the next
 * row's count, which the size step sends down. next_clubs -1: no next row. */
int season_arg_second_class_down(int clubs, int next_clubs);
/* The places that the rules report shows for an Argentine league: the moves that the season plays, where the classes
 * keep them outside the place bytes. */
void season_arg_report_places(uint32_t obj, int *up, int *po_up, int *po_down, int *down);
/* The second division's clubs for the size step in the class's form, best average first (item 291). */
void season_arg_second_step_order(uint32_t obj, uint32_t *club, int n);

/* The Torneo Reducido of the second division (item 291). */
#define SEASON_ARG_REDUCIDO_ROUNDS 4
typedef struct { int fresh, ties, legs; } SeasonArgReducidoRound;
typedef struct {
    int places;             /* the clubs that take part, from the 2nd place on */
    int rounds, stages;     /* the rounds, and the ties of all rounds */
    int final_pens;         /* a level final: 1 extra time and penalties, 2 penalties, 0 the better placed club goes through */
    int zone_last;          /* zone rows: the last zone place that enters (4 or 8); 0: one table */
    int loser_round;        /* zone rows: the round that the loser of the zone winners' final enters, else -1 */
    int final_one;          /* 1: the final is one match on neutral ground */
    int level_pens;         /* 1: a level tie of two legs goes to penalties in every round */
    int down_each;          /* zone rows: the clubs that each zone sends down */
    int rel_tie;            /* zone rows: 1 when the second last clubs of the zones play for one more relegation */
    SeasonArgReducidoRound round[SEASON_ARG_REDUCIDO_ROUNDS];
} SeasonArgReducido;
/* Zone rows. */
#define SEASON_ARG_ZONE_ROUNDS 40
#define SEASON_ARG_ZONE_TIES 20
/* Pure: zone[i] (0 A, 1 B) of the i-th club of n sorted by club id: in turn until zone A holds a clubs. */
void season_arg_second_zone_split(int n, int a, int *zone);
/* Pure: both zones in home and away rounds (clubs 0 to a - 1, then a to a + b - 1). */
int season_arg_second_zone_plan(int a, int b, int derbies, int round[][SEASON_ARG_ZONE_TIES][2]);
/* A club of a zone of the second division (season_arg_second_table.c, docs/research/arg-zones-0.7.4): a row's zones,
 * with the club's database id and long name. */
typedef struct {
    int season;
    char zone;
    int derby;
    int id;
    const char *club;
} SeasonArgSecondZone;
extern const SeasonArgSecondZone season_arg_second_zone_table[];
extern const int season_arg_second_zone_count;
/* Pure: the Reducido of a rules row of the second division. Returns 0 for a row with none. */
int season_arg_reducido_of(int row, SeasonArgReducido *out);
/* Pure: the ties of n survivors (n even) sorted best place first: out[2i] the better, out[2i + 1] the worse place. */
void season_arg_reducido_pairs(const int *sorted, int n, int *out);
/* The second division's edition plays this Reducido now. */
int season_arg_reducido_marked(uint32_t obj);
/* The places and the stage array of an edition with a Reducido, after the row's places. */
void season_arg_reducido_rules(uint32_t obj);
/* The next round, the day every tie made so far is complete (ArgSecond::advance_stage 0x4080c0). */
void season_arg_reducido_advance(uint32_t obj);
/* A result of a tie of the edition: 1 when the class's handler takes it as the winner of its Reducido, 0 when it is done. */
int season_arg_reducido_result(uint32_t obj, int stage, int result, uint32_t club);
/* The edition plays two zones (n clubs): 1, with the sizes of the zones and the derbies (season_arg_second_derbies). */
int season_arg_second_zones(uint32_t obj, int n, int *a, int *b, int *derbies);
/* The same for the edition being played: its stages are the zone rows' (a count that a save holds). */
int season_arg_second_zones_live(uint32_t obj, int n, int *a, int *b, int *derbies);
/* The fixed list of two zones, or 0; the entries with no match are dropped by season_arg_second_drop_fixture. */
uint32_t season_arg_second_zone_fixtures(uint32_t league);
void season_arg_second_zone_fixtures_end(void);
/* Before the Primera's chain: only the two winners of a season of two zones go up. */
void season_arg_reducido_chain(uint32_t second);
int season_arg_second_drop_fixture(uint32_t fixture);

/* The title stages of a season. */
/* 0.7.4 slice 20 (season_arg_po.h): the Superfinal (2012, 2013), the Liguillas (2014), or a tie-break match only (2022). */
enum { SEASON_ARG_KO_NONE, SEASON_ARG_KO_ZONES, SEASON_ARG_KO_FINAL, SEASON_ARG_KO_TABLE, SEASON_ARG_KO_PROMO,
       SEASON_ARG_KO_SUPER, SEASON_ARG_KO_LIGUILLA, SEASON_ARG_KO_TIEBREAK };
/* The rows of the promoción that the Primera plays (2002/03 to 2011/12; row 2001 keeps the second division's own). */
#define SEASON_ARG_PROMO_FIRST 2002
#define SEASON_ARG_PROMO_LAST 2011
int season_arg_stage_kind(uint32_t obj, int *season);
/* The clubs of zone A and zone B of the Primera's plan this edition (made with its fixtures); returns the zone size,
 * 0 when there is none. */
int season_arg_zone_lists(uint32_t obj, uint32_t *a, uint32_t *b);
/* The club records that go down at the end of the season (arg_down), for the Clausura's knockout. Returns the count. */
int season_arg_relegated(uint32_t prm, uint32_t *club, int max);
/* The 17th and 18th of the averages (club[0] the 17th), the clubs of the promoción. Returns 2, or 0. */
int season_arg_promo_primera(uint32_t prm, uint32_t *club);
/* The promoción's results once its ties are complete: the Primera clubs that lost (down) and the second division
 * clubs that beat them (up), in pairs. */
int season_arg_promo_results(uint32_t prm, uint32_t *down, uint32_t *up);
/* The complete ties of the promoción in stage order (the 17th's first): each winner and loser. Returns the count. */
int season_arg_promo_ties(uint32_t prm, uint32_t *win, uint32_t *lose);

/* season_arg_stages.c: after ArgPrm::create_stages 0x405950 (the wrap in season_sizes_arg.c). */
void season_arg_stages_made(uint32_t self);
/* After League::update_for_date 0x6847c0 of any league (season_split.c): the Apertura's knockout when its table is
 * complete. */
void season_arg_update(uint32_t obj);
/* The empty advance_stage 0x5a8f60 (season_uefa_cup.c): 1 when it built the Primera's last stages. */
int season_arg_advance(uint32_t obj);
/* League's +0x44 base 0x686940 (season_playoffs.c): 1 when the result is of a knockout stage of the Primera. */
int season_arg_ko_result(uint32_t obj, int stage);
/* League. */
#define SEASON_ARG_HONOURS_ROWS 64
int season_arg_honours_swap(uint32_t league, uint32_t *saved);
void season_arg_honours_restore(uint32_t league, const uint32_t *saved);
/* The round name wrap (season_round_names_game.c): the names of the zone tables of the Primera, or NULL. */
const char *season_arg_stage_name(uint32_t context, int id);

/* 0.7.4 slice 22b, the transition of 2014. */
int season_arg_trans_spec(uint32_t second);
int season_arg_trans_step_order(uint32_t second, uint32_t *club, int n);
void season_arg_trans_advance(uint32_t second);
/* season_arg_stages.c: the zone (0 or 1) of each of n clubs of the edition's zones, 0 when it has none; and the clubs
 * of a league in the order of the table. */
int season_arg_tie_result(uint32_t stage, uint32_t *win, uint32_t *lose);
int season_arg_second_zone_map(uint32_t second, const uint32_t *club, int n, int *zone);

#endif
