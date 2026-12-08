/* The chains of the Asian and South American club cups (0.7.4 slice 27, items C24 to C27, issue 193): the real form
 * of each edition as a list of phases, with the real dates. Pure: no game memory. Research, sources and the language
 * of a row: docs/research/2026-12-02-afc-conmebol-cups.md.
 *
 * A row is text. Phases are separated by "|", the steps of one phase (drawn together) by "&". A step:
 *   K8 (8 ties), K4/2 (4 ties in the West, 2 in the East), KW4, KE4 (one zone); G8x4 (8 groups of 4), G4/3x4, GW5x4;
 *   L3x4 (a league stage in each zone: 3 columns of 4 clubs, every club meets the clubs of the next column at home
 *   and of the column before away);
 *   @d.m,d.m  the dates of a step: the legs of a tie, or the match days. "+" after a date is the next year, "++" two
 *   years on. @E:... the dates of the East when they differ; @td.m,d.m,... (F384) the day of each tie of a step of one
 *   match, in tie order (the ties of one ground over two days);
 *   m1 one meeting a group (two is the default); sz4,3,4 the group sizes; neu a neutral ground;
 *   a pairing rule (s: the half is of each zone in a step with zones): d the sources in the order of their results (groups, third places), first against last, b pairs in the order of the sources, N two clubs of one nation, n two nations, s the first half
 *   of the sources (seeded, at home in the deciding leg) against the rest, x West against East, t place 1 against 8
 *   of a zone's table; none: by chance; slice 28: S as s and no tie of two clubs of one nation, the clubs in the order
 *   of reputation first; D the first half of the sources against the rest, not two clubs of one nation, at home by
 *   chance; t in a step with no zones pairs the first source with the last; P (groups) the pots are the sources in
 *   order; U as P, and a club of Mexico and one of the United States count as one nation;
 *   B as b, the second of a pair at home in the first leg; the ties of S come in a drawn order;
 *   h1 as b, and the club with the better record in the knockout phases from 1 on is at home in the second leg or in
 *   the one match (slice 28b); R as s, the clubs in the order of reputation first, two clubs of one nation may meet,
 *   and only the first three ties keep their order (the pre-seeded clubs), the others come in a drawn order;
 *   c the round of 16 of the CONCACAF Champions Cup from 2024: as b, the second clubs of ties 0, 1, 3, 4 and 7 (the
 *   five clubs with byes) change places by reputation: places 1, 5, 4, 2 and 3 (season_chain_seat);
 *   Y (slice 28c) as R, and every tie keeps its place: the first half in order are the pre-seeded teams of ties 0, 1, ...;
 *   Z as d, the clubs in the order of reputation first;
 *   F (slice 29c, groups) the real groups: of the edition's table (season_nat_qual_seat), else the sources in order;
 *   pen: penalties with no extra time; nag: no away goals (slice 28);
 *   slice i1: T2 the first source against the last, the second against the last but one, and the club with the higher
 *   seed of phase 2 is at home in the second leg or in the one match (a fixed bracket); V v e the bracket of 16 seeds
 *   (tie i: seed i + 1 against seed 16 - i, the higher seed at home in the second leg): V the first half of the sources
 *   has the even seeds and meets the rest, v the first half meets the rest, e any club meets any; mix the places of the
 *   ties are drawn; res the groups (and the winners of a phase) come in the order of their results; own two clubs of
 *   one nation in the semi-finals meet (with rule b the pairs 1 and 2, 3 and 4; else 1 and 4, 2 and 3), ownc as own, and two
 *   clubs of CONCACAF count as one nation (0.8.3, F421: Copa Sudamericana 2008); p (0.8.3, F420) as n, but only a nation
 *   with exactly two clubs in the step keeps them apart (AFC quarter-finals 2010 to 2013);
 *   sources: <f new clubs for the places left, <ARG4 new clubs of a nation, <H1 the holder, <w the winners of the
 *   phase before, <w1 of phase 1, <w1.3 of its tie 3, a club of that tie's zone (0.8.3) (<l0.2 the loser of tie 2 of phase 0), <g1.2 the second places of phase 1, <l the losers of the phase before, <b1.2x3 the best 3 second
 *   places of each zone, <t1.8 the first 8 of each table, <X8 the third places of the Copa Libertadores groups, <Q4
 *   the losers of its last qualifying stage, <A2/1 the qualifying losers of the AFC Champions League, 2 in the West and
 *   1 in the East. A step with zones takes new clubs for the places that its sources leave open; its nations are those
 *   of the West, then those of the East, and fill them all. */
#ifndef RECOMP_SEASON_CLUB_CHAIN_H
#define RECOMP_SEASON_CLUB_CHAIN_H

#include <stddef.h>
#include <stdint.h>

#define CHAIN_PHASES 12
#define CHAIN_STEPS 3
#define CHAIN_SRC 28
#define CHAIN_DAYS 10
#define CHAIN_STAGES 40
#define CHAIN_FORM_MAX 400              /* the form piece of the format-row check holds two */
#define CHAIN_ROWS 200                  /* at least season_chain_row_count (ctest season_club_chain) */
#define CHAIN_SIZES 16                  /* the groups of one step */
#define CHAIN_CLUBS 96                  /* the clubs of one step, and of a club list */

typedef struct { int8_t day, month, year; } ChainDay;      /* month 1 to 12, year 0 to 2 after the edition's year */

typedef struct {
    char kind;                          /* f w l g b t H X Q A, or n for a nation */
    char nation[4];
    int8_t phase, tie, place;           /* tie -1: all */
    int16_t count;
} ChainSrc;

typedef struct {
    char kind;                          /* K G L */
    char zone;                          /* 0 none, 'z' both with their own counts, 'W', 'E' */
    char rule;                          /* 0 b d N n s x t S D P U B h R c Y Z F T V v e */
    int8_t neutral, meetings, pens, no_away, record;
    int8_t mix, res, own;               /* own 2: ownc */
    int16_t west, east, all;            /* ties or groups (L: the columns of a zone in each) */
    int8_t size;                        /* clubs a group or column */
    int8_t sizes[CHAIN_SIZES], size_count;
    ChainDay day[CHAIN_DAYS], day_e[CHAIN_DAYS];
    int8_t days, days_e;
    ChainDay tday[CHAIN_DAYS];          /* F384, @t: the day of each tie of a step of one match, in tie order */
    int8_t tdays;
    ChainSrc src[CHAIN_SRC];
    int8_t srcs;
    int16_t stage, stages;              /* its first stage slot and their count */
    int16_t fresh_w, fresh_e, fresh;    /* new clubs; with zones fresh = fresh_w + fresh_e */
} ChainStep;

typedef struct {
    const char *file;
    int from;
    int phases, stages;
    int steps[CHAIN_PHASES];
    ChainStep step[CHAIN_PHASES][CHAIN_STEPS];
} SeasonChain;

typedef struct {
    const char *file;                   /* asia_club_champ, new_acl_two, new_sudamericana, new_liber_qual */
    int from;                           /* the object's year (+0x40) from which the row holds */
    const char *form;                   /* NULL: no chain from this year */
    const char *source;                 /* the pages read */
} SeasonChainRow;

extern const SeasonChainRow season_chain_rows[];
extern const int season_chain_row_count;

const SeasonChainRow *season_chain_row(const char *file, int y);
/* The parsed chain of a file in year y, or NULL. The pointer stays valid. */
const SeasonChain *season_chain(const char *file, int y);
int season_chain_parse(const char *form, SeasonChain *out);
int season_chain_is_file(const char *file);

/* The clubs that a step takes: 2 a tie, or the clubs of its groups. zone 'W', 'E' or 0 for all. */
int season_chain_step_clubs(const ChainStep *s, int zone);
/* The places of the club list: the new clubs of every step in order (a step's West before its East). */
int season_chain_list(const SeasonChain *c);
/* The place of the first new club of a step in that list. */
int season_chain_list_at(const SeasonChain *c, int phase, int step);

/* The form of a chain for the format-row check: each step's kind, counts, legs or meetings, rule and the clubs of
 * other competitions, without spaces. */
void season_chain_form(const SeasonChain *c, char *out, size_t n);

/* The level rule of a tie of a step (CUP_PENALTIES 1, CUP_EXTRA_TIME 2, 4 no away goals; season_club_chain_rows.c):
 * chain c of a file, the step's legs, final 1 for the last step of one tie. */
int season_chain_level(const char *file, int from, int legs, int final);

/* The same for a step, with its own marks pen and nag (slice 28). */
int season_chain_step_level(const SeasonChain *c, int phase, const ChainStep *s);

/* Rule c: the place (from 0) in the order of reputation of the bye club of tie t of the round of 16, or -1. */
int season_chain_seat(int tie);

/* A result of two clubs of a record (rule h): points, goal difference, goals, away goals. */
typedef struct { int points, diff, goals, away; } ChainRecord;
void season_chain_record_add(ChainRecord *r, int goals, int against, int away_match);
int season_chain_record_cmp(const ChainRecord *a, const ChainRecord *b);

/* Days since 1970 of a chain day in year y. */
long season_chain_abs(const ChainDay *d, int y);

/* Slice i1 (S11): 1 when a club with this mark (club +0x1db) may take a place of cup `own`: it plays in none of the three
 * South American cups. A mark of any other value is no place of them. */
int season_chain_mark_free(uint32_t mark, uint32_t own, uint32_t lib, uint32_t sud, uint32_t qual);

/* 1 when a place of the chain of a file with no club of its own stays empty, so that no club of another nation takes it
 * (L28): every chain but the one of the Oceania League object and the CONCACAF cups, which have their own rule. */
int season_chain_empty_places(const char *file);

/* F370: the places of a chain's list that its nations give, in the order of the AFC pick (the last phase first, and in a
 * phase the last step first): at[k] the place in the list of n places, code[k] the nation. Returns their count (at most
 * max). */
int season_chain_nation_places(const SeasonChain *c, int n, int *at, const char **code, int max);
/* F370: the nation's next club that is not in used[0..un), or 0 (the game's league order, then reputation). */
typedef uint32_t (*ChainNextClub)(const char *code, const uint32_t *used, int un, void *ctx);
/* F370: a place that its nation gives and that is still empty after every named club took its place (a club of the real
 * edition that the database lacks, L28) takes the nation's next club, in the order of at[]. A nation with no free club
 * leaves its place empty (L28). used grows, to at most max. Returns the places filled. */
int season_chain_fill_gaps(uint32_t *out, const int *at, const char *const *code, int places, ChainNextClub next,
                           void *ctx, uint32_t *used, int *un, int max);
typedef int (*ChainRandom)(int n, void *ctx);           /* 0 to n - 1, or -1 to stop */

/* Slice i1: the match list of a league stage that has fewer clubs than the form (L28), 2 to 15: a round robin in at most
 * 8 match days, home and away in turn. Returns the matches a day, *days the match days, *most the matches that every
 * club has at least (League::check_complete 0x689ad0 wants them of each). */
int season_chain_circle(int clubs, ChainRandom rnd, void *ctx, int8_t home[8][8], int8_t away[8][8], int *days, int *most);

/* The match list of a league stage of `columns` columns of 4 (3 or 4): 8 match days, club numbers column * 4 + row.
 * Returns the matches a day. */
int season_chain_league(int columns, ChainRandom rnd, void *ctx, int8_t home[8][8], int8_t away[8][8]);

/* The pairing of the clubs of a knockout step: n clubs, with the nation, zone ('W' 'E' 0) and group (-1 none) of
 * each. out[2 * i] is at home in the first leg of tie i (rules s and t: the seeded club is at home in the second of
 * two legs, and in a single match). strict 0 relaxes the group and nation rules, never the zones or the seeds.
 * Returns 1 when a pairing is found. */
int season_chain_pairs(char rule, int zones, int legs, int n, const int *nation, const char *zone, const int *group,
                       int strict, ChainRandom rnd, void *ctx, int *out);

/* Dates of the Copa Libertadores of year y: six group days, then two legs of each round from the round of 16 to the
 * final (one leg: [1].day 0). Returns 0 before the first row (2005). */
typedef struct { int year; const char *days; const char *source; } SeasonLiberDates;
extern const SeasonLiberDates season_liber_rows[];
extern const int season_liber_row_count;
int season_liber_dates(int y, ChainDay group[6], ChainDay ko[4][2]);

#endif
