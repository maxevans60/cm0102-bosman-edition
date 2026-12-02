/* The plans of the Greek play-offs and play-outs (0.7.4 slice 14, items P27, P50 to P52; spec
 * docs/specs/2026-12-01-release-0.7.4-spec.md; the forms and sources in docs/research/2026-12-02-greece-croatia.md).
 * Pure functions: no game memory, so tests/seasons/test_season_gre_cro_po.c runs them alone. The runtime is
 * season_gre_po.c. */
#ifndef RECOMP_SEASON_GRE_PO_PLAN_H
#define RECOMP_SEASON_GRE_PO_PLAN_H

typedef enum {
    GRE_PO_NONE = 0,
    GRE_PO_EUROPE,      /* gre_prm 2007/08 to 2016/17: the 2nd to 5th in a group, the group's order takes places 2 to 5 */
    GRE_PO_2009,        /* gre_second 2009/10: the 3rd to 6th in a promotion group, the 13th to 16th in a play-out group */
    GRE_PO_2013,        /* 2013/14: the top 4 of both groups in a group of 8 (2 up), the 3rd v the Super League's 16th */
    GRE_PO_2014,        /* 2014/15: the top 3 of both groups in a group of 6 (2 up), the 5th to 10th of each in a group of 6 */
    GRE_PO_2021         /* 2021/22: the group winners over two legs, the loser v the Super League's 13th */
} GrePoForm;

/* The form of a season (the start year of its rules row) of gre_prm or gre_second whose row has this playoffs text
 * (NULL counts as empty). A row whose text no longer holds the form's words has no form, so the format-row check
 * shows a changed row. */
GrePoForm season_gre_po_form(const char *file, int season, const char *playoffs_text);

#define GRE_PO_GROUPS 2
#define GRE_PO_TEXT 96

/* What a form plays. The game builds its stages from this and the form text is made from it. */
typedef struct {
    int stages;                 /* the stages that the form makes */
    int groups;                 /* groups of one table, all drawn at once (GRE_PO_EUROPE, GRE_PO_2009) */
    struct {
        int first, clubs;       /* the first place and the clubs */
        int divisor;            /* of the start points (season_po_group_start) */
        int up, down;           /* the clubs that go up from the top, down from the bottom */
    } group[GRE_PO_GROUPS];
    int joint;                  /* the top `joint` of both tables in one group (2013/14, 2014/15) */
    int joint_up;               /* its clubs that go up */
    int rel_first, rel_clubs, rel_down;     /* the relegation group of each table (2014/15) */
    int title_legs;             /* the tie of the group winners, the North at home first (2021/22) */
    int tie_place;              /* the tie with the Super League: the place in the joint group, 0 the loser of the title
                                 * tie, -1 no tie */
    int upper_place;            /* the place of the Super League's club */
    int tie_legs, tie_neutral;  /* two legs: the second tier's club is at home first */
} GrePoPlan;

/* The plan of a form in a season; 0 for GRE_PO_NONE. */
int season_gre_po_plan(GrePoForm f, int season, GrePoPlan *p);

/* The stage count of a form: its stages and one advance that settles them (League::update_for_date 0x6847c0 calls
 * advance_stage while +0x30 < +0x2c - 1, 0x6849d1..0x6849e3). 0 for GRE_PO_NONE. */
int season_gre_po_count(GrePoForm f);

/* The form:<text> of the format-row check (tools/seasons/play_off_forms.tsv), made from the plan: 1, or 0 for none. */
int season_gre_po_text(GrePoForm f, int season, char out[GRE_PO_TEXT]);

/* The divisor of the start points of the European group: 3 in 2007/08, then 5 (the season pages). */
int season_gre_po_europe_divisor(int season);

/* The start points of the clubs of one group of the second tier in the joint promotion group (2013/14, 2014/15), best
 * first: the lead over the 3rd divided by 3, rounded to the nearest, 3 more for the first, 0 below the 3rd. */
void season_gre_po_promotion_start(const int *points, int n, int *start);

/* The start points of the six clubs of a relegation group of 2014/15, best first: the lead over the fifth of the six
 * divided by 2.5, rounded up, 2 more for the first. */
void season_gre_po_relegation_start(const int *points, int n, int *start);

/* The days from today to the last of the weekly rounds of a group of n clubs that meet twice, at most. */
int season_gre_po_group_days(int n);

/* The days that the second stage of a form takes after the last round of the groups (weekly rounds, the first at
 * most 8 days after today, then the tie): 0 when the class's dates leave room (only 2013/14 and 2014/15 need a cut). */
int season_gre_po_need_days(GrePoForm f);

/* The tie of the two divisions in a season of one group of the second tier (season_playoffs.c): 1 with its legs (1 or
 * 2), its ground (1 neutral) and the host of the first leg (1 the Super League club), or 0 for no such season. */
int season_gre_po_tie(int season, int *legs, int *neutral, int *upper_first);

#endif
