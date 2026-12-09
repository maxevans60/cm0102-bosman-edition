/* The forms of the Brazilian state championships (0.7.4 slice 21c, item S17), pure part: no game memory, no game call.
 * The row format: docs/research/2026-12-02-brazil-states-rows.md. tools/seasons/make_bra_formats.py makes the forms
 * (season_bra_form_table.c); season_bra_form.c holds the calls below (ctest season_bra_form); the game part
 * (season_bra_champ.c) builds the stages with them.
 *
 * A club is a number 0 to clubs - 1: its place in the entry order of the season ("@.1" is club 0), fixed all season. */
#ifndef RECOMP_SEASON_BRA_FORM_H
#define RECOMP_SEASON_BRA_FORM_H

#include <stdint.h>

#define BRA_CLUBS_MAX 24
#define BRA_GROUPS_MAX 6
#define BRA_STAGES_MAX 10
#define BRA_TIES_MAX 8
#define BRA_REFS_MAX 24                     /* the references of one list */
#define BRA_ROUNDS_MAX 60
#define BRA_MATCHES_MAX (BRA_CLUBS_MAX / 2) /* the matches of a round */

/* A reference. stage: the index of an earlier stage, BRA_ALL for '*', BRA_FIELD for '@'. */
#define BRA_ALL (-1)
#define BRA_FIELD (-2)
#define BRA_SUM (-3)        /* 'A+B': b = the mask of the stages (the first 8), BRA_PLACE or BRA_LAST with a */
#define BRA_RANK_PLACE 0x8000   /* in rank, 'A^': the place in the group of the table stage of the mask counts first */
enum {
    BRA_PLACE,              /* A.3, *.3, @.3: a = the place (1 up) */
    BRA_GROUP,              /* A.b2: a = the group (0 up), b = the place in it */
    BRA_RANKED,             /* A.r2.1: a = the place in the groups, b = the how-many-th best of them */
    BRA_LAST,               /* A.last2, *.last2: a from the end */
    BRA_WIN, BRA_LOSE,      /* S.w1, S.l1: a = the tie (1 up) */
    BRA_NEXT                /* *.next: the best of all matches that the list does not hold yet */
};
typedef struct {
    int8_t stage;
    uint8_t what, a, b;
} BraRef;

enum { BRA_TABLE, BRA_TIES };
enum { BRA_PAIR_LISTED, BRA_PAIR_BEST };
enum { BRA_HOME_BETTER, BRA_HOME_SECOND, BRA_HOME_FIRST, BRA_HOME_LOT, BRA_HOME_NEUTRAL };
enum { BRA_LV_BETTER, BRA_LV_PENS, BRA_LV_ET_PENS, BRA_LV_ET_BETTER, BRA_LV_AWAY_PENS, BRA_LV_AWAY_BETTER, BRA_LV_USUAL };

typedef struct {
    const char *name;               /* the stage id of the row files */
    uint8_t kind;                   /* BRA_TABLE, BRA_TIES */
    uint8_t all;                    /* 1: every club of the field (from is empty) */
    uint8_t from_count, when;       /* when: 0 always, 1 '!=', 2 '==' */
    BraRef from[BRA_REFS_MAX];
    BraRef when_a, when_b;
    uint8_t groups, size[BRA_GROUPS_MAX], in, out;  /* a table */
    uint16_t carry;                 /* bit i: the points of stage i go in (a table) */
    uint8_t bonus_count;
    struct { BraRef who; uint8_t points; } bonus[4];
    uint8_t legs, pair, home, level;                /* ties */
    uint16_t rank;                  /* bit i: "better ranked" counts stage i; 0: all matches so far ('*' or '-') */
    const char *named;              /* the first stage's groups that the page names (0.8.3, <uf>-groups.tsv): the
                                     * name keys of group a separated by ';', then '|' and group b, ...; NULL: none */
} BraStage;

typedef struct {
    const char *uf;                 /* "sp" */
    int season;                     /* the first year of the row: real season - 1 */
    int clubs, stages;
    BraStage stage[BRA_STAGES_MAX];
    BraRef champion[2];
    int champions;                  /* 1 or 2: the second when the first one's stage was not played */
    BraRef down[8];
    int downs;
    int usual;                      /* 1: status level, a level rule is not proved */
    /* F391: the cup (a file name of season_new_cups.c) whose clubs of the state are the first field_cup_clubs places of
     * the field ("@.1" up), as the real exemption named them (docs/research/bra-states/field-cups.tsv); NULL: the field
     * in reputation order. */
    const char *field_cup;
    int field_cup_clubs;
    /* F392: the day of the year (0 = 1 January) of the real first match (docs/research/bra-states/start-days.tsv); 0: none
     * known, the first table starts on the class's template day. */
    int start_day;
} BraForm;

/* What has been played. The game part fills a stage when it is complete. */
typedef struct {
    int done;                       /* 1 played, 2 skipped (its 'when' was false) */
    int n;
    int club[BRA_CLUBS_MAX];        /* the clubs in the order of the stage's list (groups one after the other) */
    int order[BRA_CLUBS_MAX];       /* table: the clubs from the game's table, best first (carry and bonus in) */
    int points[BRA_CLUBS_MAX], wins[BRA_CLUBS_MAX], gd[BRA_CLUBS_MAX], gf[BRA_CLUBS_MAX];   /* by club number, this
                                     * stage's matches alone (ties too, 3 1 0) */
    int win[BRA_TIES_MAX], lose[BRA_TIES_MAX];
} BraPlayed;

typedef struct {
    BraPlayed stage[BRA_STAGES_MAX];
} BraSeason;

/* ---- The calls ---- */

/* The overall order of the clubs: the points of the stages of mask (0: every stage played), then wins, goal difference,
 * goals, then the club number. order gets form->clubs numbers. */
void season_bra_form_overall(const BraForm *f, const BraSeason *s, uint16_t mask, int *order);

/* The club of a reference, or -1 (its stage is not done, was skipped, or it has no such place). taken: the clubs that the
 * list holds already (BRA_NEXT). */
int season_bra_form_ref(const BraForm *f, const BraSeason *s, BraRef r, const int *taken, int ntaken);

/* The clubs of stage i in list order; returns their count, or -1 when a reference has no club or a club is there twice. */
int season_bra_form_clubs(const BraForm *f, const BraSeason *s, int i, int *club);

/* 1 when stage i is played, 0 when its 'when' is false, -1 when a reference of the condition has no club. */
int season_bra_form_when(const BraForm *f, const BraSeason *s, int i);

/* The next stage to play after stage i (-1: the first), skipped ones marked done 2 in s, or form->stages at the end. */
int season_bra_form_next(const BraForm *f, BraSeason *s, int i);

/* Stages at the same time (F122). A later stage needs the earlier stages that its clubs, its condition, its carry, its
 * bonus and its "better ranked" read ('*' and a ties stage ranked by all matches so far: every stage before it). Two
 * stages are apart when no club can be in both in any season: each pair of their references names different clubs of
 * one stage (A.1 and A.5, A.a1 and A.b1, S.w1 and S.l1, @.2 and @.3), also through the clubs that a later stage takes in
 * (S.w1 is A.1 or A.4 when tie 1 of S is A.1 v A.4). A stage with every club of the field is apart from none.
 *
 * The stages that start together (a wave): the stages not done whose needs are done (or skipped), each apart from every
 * stage before it in the row that is not done yet, so stages that share a club keep the order of the row. In the
 * Campeonato Carioca 2021 the Taça Rio (A.5 to A.8) is apart from the semi-finals (A.1 to A.4): both start when the Taça
 * Guanabara ends, and the two finals start together. */
typedef struct {
    uint16_t needs[BRA_STAGES_MAX];         /* bit j: stage j */
    uint16_t apart[BRA_STAGES_MAX];         /* bit j: stage j is apart from this one */
} BraLinks;
void season_bra_form_links(const BraForm *f, BraLinks *l);

/* Marks each stage not done whose needs are done and whose condition is false as skipped (done 2). */
void season_bra_form_skip(const BraForm *f, const BraLinks *l, BraSeason *s);

/* 1 when every stage that stage i needs is done or skipped. */
int season_bra_form_needs_done(const BraLinks *l, const BraSeason *s, int i);

/* The wave: the later stages to make now, in row order, into wave; returns their count. Skips as season_bra_form_skip.
 * busy: bit i, stage i is being played (it is not made again). */
int season_bra_form_wave(const BraForm *f, const BraLinks *l, BraSeason *s, uint16_t busy, int *wave);

/* The clubs placed P of a group: the order of group g of table stage i (the game's order, the clubs of the group only). */
int season_bra_form_group(const BraForm *f, const BraSeason *s, int i, int g, int *club);

/* The ties of stage i: tie k is home[k] (at home in the only or the first leg) v away[k], better[k] the better ranked of
 * the two. lots: one random bit a tie (BRA_HOME_LOT). Returns the ties, or -1. For one leg with BRA_HOME_BETTER the better
 * ranked club is home; with two legs it is at home in the second leg, so it is away[k]. */
int season_bra_form_ties(const BraForm *f, const BraSeason *s, int i, const int *lots, int *home, int *away, int *better);

/* The champion, and the k-th club down; -1 none yet. The runner-up: the loser of the stage that the champion won by a
 * tie, or the 2nd of the champion's table; -1 none. */
int season_bra_form_champion(const BraForm *f, const BraSeason *s);
int season_bra_form_runner_up(const BraForm *f, const BraSeason *s);
int season_bra_form_down(const BraForm *f, const BraSeason *s, int k);

/* The extra points of the clubs of table stage i before its first match (carry and bonus), by club number. */
void season_bra_form_extra(const BraForm *f, const BraSeason *s, int i, int *points);

/* The fixtures of a table stage for n positions (the list order; a group is size[g] positions in a row). Each round holds
 * each position at most once; match m of round r is at[r][m][0] at home to at[r][m][1]; matches[r] of them. Home and away
 * are within one of each other over a single meeting; the second meeting swaps them, so in = 2 is a first half and its
 * mirror. The rounds with no match are left out. Returns the rounds (as few as the groups allow: all groups play on the
 * same rounds; meetings across come after the meetings inside), or 0 on a bad input or more than BRA_ROUNDS_MAX. */
typedef struct {
    int rounds;
    int matches[BRA_ROUNDS_MAX];
    uint8_t at[BRA_ROUNDS_MAX][BRA_MATCHES_MAX][2];
} BraPlan;
int season_bra_form_plan(const BraStage *g, int n, BraPlan *p);

/* The matches of position k in a plan. */
int season_bra_form_plan_matches(const BraPlan *p, int k);

/* The days from today (weekday 0 Monday .. 6 Sunday) to the match day of a round of ties of a later stage: the first
 * Sunday at least BRA_TIE_DRAW_DAYS away. A second leg comes BRA_LEG_DAYS after the first, on a Sunday too. A tie on a
 * Wednesday met the midweek rounds of the Copa Libertadores (fixture priority +0x3a 7, the state tie 6): each round that
 * a club of the tie played, added one by one, made FIXTURE_MANAGER::add_fixture 0x5aa680 move the weaker stored tie
 * (0x5aaa25), and find_new_fixture_date 0x5ab510 tries Wednesday and Tuesday first (the weekday groups at 0x5ab593..
 * 0x5ab5c5, the search 0x5ab8c3..0x5aba4a), so the tie went to the next Wednesday, into the next round. */
#define BRA_TIE_DRAW_DAYS 3
#define BRA_LEG_DAYS 7
int season_bra_form_tie_in(int weekday);

/* Named groups (0.8.3). The key of a club name of the game (code page 1252): ASCII letters and digits in lower case,
 * accents dropped, the words of make_bra_formats.py NAME_STOP and a state code in brackets left out, the words joined
 * by one space. check_bra_states.py name_key gives the same key for the names of the page. */
void season_bra_form_name_key(const char *cp1252, char *out, int size);
/* 2: the page's key and the game's key are the same; 1: the page key's words stand in the same order in the game key;
 * 0: no. */
int season_bra_form_name_meets(const char *page, const char *game);
/* The group of each club of the first stage, which has groups: keys[i] is the key of the i-th club in pick order. The
 * clubs that meet a name of s->named go to its group (same keys first, then words in order; the first club in pick order
 * takes a name), the others are dealt over the free places: 1st to group a, 2nd to b, ... and back, a full group
 * skipped. With no named groups this is the deal of 0.7.4. group[i] gets the group of club i. */
void season_bra_form_deal(const BraStage *s, int clubs, const char (*keys)[64], int *group);

/* The forms. */
extern const BraForm season_bra_forms[];
extern const int season_bra_form_count;
const BraForm *season_bra_form_find(const char *uf, int season);    /* NULL: the 0.7.3 form */

#endif
