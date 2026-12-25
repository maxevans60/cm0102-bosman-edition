/* The round formats of the domestic cups by season (0.6.0 slice 21; spec docs/specs/2026-10-16-seasons-0.6.0-spec.md,
 * slice 21). */
#ifndef RECOMP_SEASON_CUPS_H
#define RECOMP_SEASON_CUPS_H

#include <stdint.h>

/* 0.7.4 slice 23: a group stage of an engine row (the `groups` column of the cup table, one spec for each G of the
 * types). */
#define SEASON_CUP_GROUP_MAX 3
#define SEASON_CUP_GROUPS_MAX 32        /* the groups of one group stage (the Coppa Italia Serie C of 2007/08: 22) */
typedef struct {
    int8_t groups;           /* g: the groups */
    int8_t meetings;         /* m: 1 a single round robin, 2 home and away */
    int8_t per;              /* p: the clubs of each group that go through */
    int8_t next;             /* x: the best clubs of the next place that go through (points a match, goal difference,
                              * goals) */
    int8_t pass;             /* pass: 1 the winners of the knockout before the groups skip them and join the knockout
                              * after them (the Russian Cup's regions path). */
    int8_t league;           /* league: 0.7.4 slice 24, a league phase: one table (g=1) in which each club plays this
                              * many matches (6), drawn by season_cup_league_draw; 0 a
                              * round robin. */
    int8_t early;            /* early: 0.7.4 slice 24, 1 the byes of the knockout after the groups enter it before the
                              * group winners (the Korean League Cup of 2007 and 2008).
                              * */
    /* 0.7.4 slice 24, third part: */
    int8_t title;            /* 1: the last word of the row, one table whose first wins the cup (the Korean League Cup
                              * of 2004 to 2006); no knockout after it. */
    int8_t up, uc, lp;       /* up groups hold the uc strongest clubs (p of each go through), the other groups the
                              * rest (lp of each go through, x the best of their next
                              * place): the Finnish Cup of 2019 to 2021. */
    int8_t low;              /* 1: the byes of the knockout after the groups are the weakest clubs and enter its first
                              * round (a row that starts with the groups). */
    int8_t pair;             /* the first round after the groups draws the weaker half against the stronger half: 1
                              * the weaker club at home, 2 the home side by chance. */
    int8_t north;            /* a league phase in two sections: this many clubs in the first, the northernmost of each
                              * pot; each section is drawn by itself
                              * (season_cup_league_draw). */
    int8_t pots;             /* the pots of a league phase, 3 or 4, by strength; a club meets no club of its own pot,
                              * and the clubs of the last pot (the B teams of the
                              * Challenge Cup) have no home match. */
    /* 0.8.3 (issue 184, X29): */
    int8_t pens;             /* 1: a level group match goes to penalties after 90 minutes, 2 points for the winner and
                              * 1 for the loser (the Russian Cup from 2020/21;
                              * season_cup_groups_result). */
    int8_t de;               /* the double elimination after the groups. */
} SeasonCupGroupSpec;

/* The most clubs of a league phase, and the matches of a club that season_cup_league_draw can draw. */
#define SEASON_CUP_LEAGUE_CLUBS 40
#define SEASON_CUP_LEAGUE_MATCHES 6
/* The matches of a league phase of `clubs` clubs in pots, the strongest first, one match a club on each of the 6
 * match days, no pair twice. */
int season_cup_league_draw(int clubs, int pots, int (*random_below)(int), int16_t *home, int16_t *away);
/* 1 when the count gives the pots (three pots: of an even number). */
int season_cup_league_pots(int clubs, int pots);
/* 1 when the draw can make a league phase of `clubs` clubs with `matches` matches a club. */
int season_cup_league_can(int clubs, int matches);

typedef struct {
    const char *file;        /* the source file of the cup class: eng_fa_cup */
    int season;              /* the first season of the format (start year), 2002 or later */
    int rounds;              /* the round count that the class makes (cup+0x3c); an engine row: its words (rounds and
                              * group stages) */
    const char *types;       /* one letter for each round: . E P R S L N Q H, and G for a group stage of an engine row
                              * (make_cups_table.py) */
    int16_t entry[24];       /* 0.7.4 slice 5. */
    SeasonCupGroupSpec groups[SEASON_CUP_GROUP_MAX];   /* 0.7.4 slice 23: the spec of each G, in order */
    const char *sentence;    /* the news sentence of the change */
    const char *who;         /* 0.7.4 slice 23: the entrant rule of the season (season_cup_engine_who), or NULL */
    const char *dates;       /* 0.7.4 slice 24: the dates of the rounds and group match days (season_cup_row_dates), or
                              * NULL: the class's dates */
    int regions;             /* 0.7.4 slice 24: the first rounds of a knockout row that are drawn within two regions (north
                              * and south); 0 none */
} SeasonCupRow;

extern const SeasonCupRow season_cup_rows[];     /* season_cups_table.c, sorted by file and season */
extern const int season_cup_row_count;

/* The latest row of the cup that is not later than the season, or NULL (the cup keeps the original's rounds). */
const SeasonCupRow *season_cups_row(const char *file, int season);

/* The five fields of a round. */
typedef struct {
    uint16_t first;          /* +0x0d match flags of the first match (both legs of a two-leg tie) */
    uint16_t deciding;       /* +0x0f flags of the deciding match */
    uint8_t replays;         /* +0x20 */
    uint8_t legs;            /* +0x21 */
    uint8_t days;            /* +0x22 */
} SeasonCupRound;

/* Match flag bits (the research notes, section 2). */
#define CUP_PENALTIES 0x0001u
#define CUP_EXTRA_TIME 0x0002u
#define CUP_NO_AWAY_GOALS 0x0004u
#define CUP_AWAY_AFTER_ET 0x4000u
#define CUP_RULE_BITS 0x4007u       /* the bits that a type sets; the draw bits 0x100, 0x200, 0x400 stay */

/* Sets a round to the type of a letter (. keeps it). Returns 1 when the round changed, 0 when it did not or the
 * letter is not a type. */
int season_cups_apply(char type, SeasonCupRound *round);

/* ---- The cup engine by season. */
#define SEASON_CUP_ENGINE_MAX 24         /* 0.8.3: 24 (the Russian Cup of 2022/23: 17 words, 22 dates) */

/* 1 for an engine row, 0 for a type row or NULL. */
int season_cup_engine_row(const SeasonCupRow *row);

/* 1 when entry[0..rounds-1] is a knockout: 2 to SEASON_CUP_ENGINE_MAX rounds, an even number of clubs (2 or more)
 * in each round, 2 in the last. */
int season_cup_engine_check(const int16_t *entry, int rounds);

/* The clubs of the layout: the sum of the new clubs. */
int season_cup_engine_clubs(const int16_t *entry, int rounds);

/* The clubs that round r of a layout holds (the winners of the round before, less the byes, the byes into it and its
 * new clubs). */
int season_cup_engine_teams(const int16_t *entry, int rounds, int r);

/* An entrant rule (who): words "N@L" and, last, "N@L+", the strongest first. */
#define SEASON_CUP_WHO_MAX 6
int season_cup_engine_who(const char *who, int *n, int *level, int *plus);

/* The layout of the row for a cup that holds `have` clubs. */
int season_cup_engine_fit(const int16_t *entry, int rounds, int have, int16_t *out);
/* The step of season_cup_engine_fit on the first `rounds` rounds of a knockout whose first round takes entry[0] new
 * clubs and no winners. */
int season_cup_engine_shrink(int16_t *entry, int rounds, int fewer);

/* ---- Phases. */
#define SEASON_CUP_PHASE_MAX 12         /* 0.8.3: 12 (the Russian Cup's 9 or 10 bracket rounds) */
#define SEASON_CUP_STAGE_MAX 40         /* the stage objects of a row (CUP_ENGINE_STAGE_SLOTS, season_cup_engine.h) */
#define SEASON_CUP_GROUP_DAYS 14        /* the match days a group stage may have: 10, a title table 13 */
typedef struct {
    char kind;               /* 'K' a knockout, 'G' a group stage */
    int8_t word;             /* its first word of the row (types, entry) */
    int8_t rounds;           /* K: its rounds; G: 1 */
    int8_t ko_first;         /* K: its first round among the row's knockout rounds */
    int8_t spec;             /* G: its spec (row->groups) */
    int16_t clubs;           /* K: the clubs of its first round; G: the clubs drawn */
    int16_t out;             /* K: the winners of its last round; G: the qualifiers */
    int16_t list_new;        /* the clubs of the entrant list that enter in the phase */
    int16_t passed;          /* K after a G: the winners that skipped the G (pass) */
    int8_t stages;           /* the stage objects of the phase: K 1, G its groups */
    int8_t days;             /* G: its match days (the largest group) */
    int8_t bracket;          /* K (0.8.3): 1 + its round of the double elimination after the G before (SeasonCupBracket),
                              * 0 none */
} SeasonCupPhase;

/* ---- The double elimination (0.8.3, issue 184, X29: the Russian Cup from 2022/23) ---- A G with de=N is followed by
 * the rounds of a double elimination, one word and one phase each. */
#define SEASON_CUP_BRACKET_MAX 10
typedef struct {
    char a, b;               /* the sources: 'g' a place of the groups (from: 0 the 1sts), 'p' the passed winners, 'w'
                              * the winners and 'l' the losers of an earlier round of the
                              * bracket (from: its index); b 0: none. */
    int8_t a_from, b_from;
    char host;               /* the home side (of the first leg): 'a' the club of side a, 'd' drawn, 'p' the club with
                              * fewer group points, 'o' a club from outside the groups,
                              * of two group clubs the club of side b. */
} SeasonCupBracket;
/* The rounds of double elimination form de (1 to 3): writes out[] and returns their count, or 0. */
int season_cup_bracket(int de, SeasonCupBracket *out);
/* The clubs of round b of form de when the groups have `groups` groups (each source 'g' gives one club a group, 'p'
 * as many, 'w' and 'l' half of the round they name). */
int season_cup_bracket_clubs(int de, int b, int groups);

/* The phases of an engine row. */
int season_cup_phases(const SeasonCupRow *row, SeasonCupPhase *out);
/* The sizes of the groups of a spec for `clubs` clubs (a league phase and a title table: one size; up: the upper
 * groups first). */
int season_cup_spec_north(const SeasonCupGroupSpec *g, int clubs);
int season_cup_spec_sizes(const SeasonCupGroupSpec *g, int clubs, int *sizes);
/* 1 for an engine row with a group stage. */
int season_cup_engine_groups_row(const SeasonCupRow *row);
/* The knockout rounds of an engine row (its words less its group stages) and its groups (of every group stage). */
int season_cup_engine_ko_rounds(const SeasonCupRow *row);
int season_cup_engine_group_count(const SeasonCupRow *row);
/* The entrants of an engine row: the sum of list_new of its phases; 0 for a row that season_cup_phases refuses. */
int season_cup_engine_entrants(const SeasonCupRow *row);
/* A day in the form of the game's date setters (league_round_set_date 0x68a160, 0x521e60, 0x521eb0): the day of the
 * month from 1, the month from 0 and the years after `year`, from a serial day. */
void season_cup_day_date(int serial, int year, int *day, int *month, int *years);

/* The class round whose record round r of an engine table of `rounds` rounds copies (flags, prize money, venue):
 * aligned to the final, so the final copies the class's final; a round before the class's first copies its first. */
int season_cup_engine_source(int rounds, int class_rounds, int r);

/* The round code (+0x07) of round r of `rounds` (name function 0x4b4850): 150 the final, 130 the semi-finals, 120 the
 * quarter-finals, 10, 20, ... the rounds before them ("First Round" ...). */
int season_cup_engine_code(int rounds, int r);

/* A day as a serial number (days from 1 January 2000, the game counts 29 February) from a year and its day from 0. */
int season_cup_day_serial(int year, int day);
void season_cup_day_split(int serial, int *year, int *day);

/* The dates of a round: the draw, the first match and the last match (the second leg, or the first match). */
typedef struct {
    int draw, match, last;
} SeasonCupWhen;

/* The dates of an engine table of `rounds` rounds from the class's `class_rounds`. */
int season_cup_engine_when(const SeasonCupWhen *tmpl, int class_rounds, int rounds, const int *span,
                           SeasonCupWhen *out);

/* 0.7.4 slice 24. */
int season_cup_row_dates(const SeasonCupRow *row, int year, const SeasonCupWhen *final, SeasonCupWhen *out, int *span);

/* The dates of the phases of a row from the class's `class_rounds` (tmpl, serial days). span[k] is the days from the
 * first match of knockout round k to its last. */
int season_cup_phase_when(const SeasonCupWhen *tmpl, int class_rounds, const SeasonCupRow *row, int year, int *span,
                          SeasonCupWhen *ko, int day[][SEASON_CUP_GROUP_DAYS]);

/* The game part (season_cup_engine.c). */
int season_cup_engine_table(uint32_t cup, uint32_t count_ptr, const SeasonCupRow *row);
/* After create_round_table of a cup class that another file wraps (0.7.4 slice 24. */
void season_kind_cups_table(uint32_t self, uint32_t stage, uint32_t count_ptr);
/* Before Cup::map_fixture_tree 0x518790 (season_uefa_qual.c): an engine table's clubs, the weakest first. */
void season_cup_engine_order(uint32_t cup);
/* After Cup::randomize_round_teams 0x51e220 (season_new_cups.c): the rounds of a cup that are drawn within two
 * regions or between two halves (0.7.4 slice 24). */
void season_cup_engine_drawn(uint32_t cup, int round);
/* The knockout rounds of a cup of season_cup_groups.c that are regional; 0 for a round that is not. */
int season_cup_groups_regional(uint32_t parent, uint32_t stage, int round);
/* The section of a club of such a cup: 0 the first half of its groups (north), 1 the second, -1 in no group. */
int season_cup_groups_section(uint32_t parent, uint32_t club);
/* 1 for the knockout of a cup whose guests have no home match (the National League Cup). */
int season_cup_groups_guests_away(uint32_t parent, uint32_t stage);
/* The stage name of the engine's single table, or NULL (season_round_names_game.c). */
const char *season_cup_phases_name(int id);
/* After create_schedule of ItaCup or HolCup. */
void season_cup_engine_schedule(uint32_t self, uint32_t stage, uint32_t count_ptr, uint32_t first_ptr,
                                uint32_t out_ptr);
/* 0.7.4 slice 23, the phases of the engine. */
int season_cup_phases_owns(uint32_t obj);
int season_cup_phases_advance(uint32_t cup);
uint32_t season_cup_phases_ko(uint32_t cup);
void season_cup_phases_mapped(uint32_t cup);
void season_cup_phases_load(uint32_t cup);
void season_cup_phases_end(uint32_t cup);
/* The League classes of the engine. */
void season_cup_engine_after_constructor(uint32_t self);
/* 0.7.4 slice 24: the honours of KorLeagueCup in the wrap of 0x595160 (season_cup_groups.c); 1 when it ran them. */
int season_cup_engine_kor_honours(void (*original)(void));
int season_cup_engine_ko_fixture(uint32_t comp, uint32_t fixture);

/* League::create_fixtures 0x6835c0 of the Coppa Italia or the KNVB Cup in a knockout season makes no fixture
 * (season_uefa_league.c): 1 for such an object. */
int season_cup_engine_no_fixtures(uint32_t league);

/* Slice 21b (season_kind_cup_breaks.c): 1 while a constructor runs with SEASON_CUPS_NEVER, so League::create_fixtures
 * 0x6835c0 makes no fixture and returns 1 (its one wrap is in season_uefa_league.c). */
int season_cup_breaks_no_fixtures(void);

/* ---- Cups that the rules table does not hold in some seasons (slice 21b, season_cup_breaks.c) ---- An edition of a
 * cup is its season year (cup+0x40). */
#define SEASON_CUPS_NEVER 2999   /* the edition of a cup that the table never holds again */

/* 1 when the table puts edition Y of the cup in the row of season Y - 1: its first row (2001/02) holds the real
 * season 2002 alone. 0 for a split-season cup and for a file with no row. */
int season_cups_calendar(const char *file);

/* 1 when the table holds the edition, 0 when the row says not held, -1 with no row. After the last row of the
 * table the rule stays. */
int season_cups_held(const char *file, int edition);

/* The first edition from `edition` on that the table holds, SEASON_CUPS_NEVER when none, 0 with no row. */
int season_cups_next(const char *file, int edition);

/* ---- Four-club super cups (slice 21c, season_cups_more.c; the game part is season_super_cups.c) ---- A super cup
 * class of the original makes one round of two clubs. */
typedef struct {
    const char *file;        /* the class file (ita_super), or the file of a new competition (new_tur_super) */
    int season;              /* the first season of these dates */
    uint16_t flags;          /* the match flags (+0x0d) of both rounds: CUP_PENALTIES, and CUP_EXTRA_TIME */
    int8_t sf_day, sf_month, sf_year;   /* the semi-finals: day 1 to 28, month 0 to 11, year after the season year */
    int8_t f_day, f_month, f_year;      /* the final */
} SeasonSuperFour;

/* The four-club row of a cup in a season, or NULL when the rules table gives it two clubs (or no row). */
const SeasonSuperFour *season_super_four(const char *file, int season);

/* The four clubs: league[] holds the league's clubs of the last season by place (league[0] the winner, league[1] the
 * runner-up, 0 ends the list), cw and cru the cup winner and runner-up (0: none). */
int season_super_four_pick(const uint32_t *league, int count, uint32_t cw, uint32_t cru, uint32_t out[4]);

/* The rules report lines "cupmore" of slice 21c (season_super_cups.c); file is the report's FILE *. */
void season_cups_more_report(void *file, int season, const char *phase);

/* ---- New cups. */
typedef struct {
    int8_t legs;             /* 1 or 2 */
    uint16_t flags;          /* the match flags of the deciding match: CUP_PENALTIES, CUP_EXTRA_TIME */
    int8_t day, month, year; /* the first match */
    int8_t gap;              /* the days from the first leg to the second */
} SeasonNewRound;

typedef struct {
    const char *file;        /* new_tur_super */
    int from;                /* the first edition of this format */
    int row_shift;
    int clubs;               /* 2: league champion v cup winner; 0: every club of the division; n: n clubs; -1: the
                              * game does not play these editions (the reason is in the
                              * table's comment). */
    SeasonNewRound round[5]; /* from the final back: final, semi-finals, quarter-finals, the rounds before them */
    int8_t picks[2];         /* item 145: the clubs of each division by last place (0, 0: half from each, the rest
                              * from the other) */
    uint16_t extra;          /* item 145: NEW_CUP_CUP_WINNERS, NEW_CUP_HOLDERS; item 148: NEW_CUP_PAIRED; slice 25 */
} SeasonNewCup;

/* Item 145, the clubs that a row adds to its picks. */
#define NEW_CUP_CUP_WINNERS 1u
#define NEW_CUP_HOLDERS 2u
/* Item 148: each tie of the first round drawn pairs a club of the first division with a club of the second
 * (season_new_cups.c, paired_draw). */
#define NEW_CUP_PAIRED 4u
/* 0.7.4 slice 25, a super cup of two clubs (clubs 2) whose champion also won the cup (or whose second source names
 * the champion). */
#define NEW_CUP_DOUBLE_CUP_RU 8u
#define NEW_CUP_DOUBLE_NOT_PLAYED 16u
/* 0.7.4 slice 7b (audit A, S8): the home side of a super cup of two clubs (the first leg of two). */
#define NEW_CUP_HOME_FIRST 32u
#define NEW_CUP_HOME_SECOND 64u
#define NEW_CUP_NEUTRAL 128u
/* The draw (and the pick of the clubs) 2 days before the first match, in place of 10: a cup a week after the last
 * round of its league. */
#define NEW_CUP_DRAW_LATE 256u

/* 0.7.4 slice 25. */
int season_super_two_pick(uint32_t a, uint32_t a_ru, uint32_t b, uint32_t b_ru, unsigned extra, uint32_t out[2]);

/* F376: the clubs that the before hook of a super cup's season change picked (season_new_cups.c, new_before), for the
 * team picker of the start_new_season that follows. */
typedef struct {
    uint32_t cup;
    int edition, n;
    uint32_t clubs[32];
} SeasonSuperKept;
void season_super_keep(SeasonSuperKept *k, uint32_t cup, int edition, const uint32_t *clubs, int n);
int season_super_take(SeasonSuperKept *k, uint32_t cup, int edition, uint32_t *clubs);

/* The format of an edition, or NULL (no format: before the first, or a file that is not a new cup). */
const SeasonNewCup *season_new_cup(const char *file, int edition);

/* The format that the game plays for an edition. */
const SeasonNewCup *season_new_cup_played(const char *file, int edition, int rules, int start);

/* 1 when the game plays the edition (the table holds it and the format can be played), 0 when not, -1 with no row. */
int season_new_cup_held(const char *file, int edition);

/* The edition that the row of season s holds: s, or s + 1 for a calendar-year cup in the row of the season before
 * (row_shift 1). */
int season_new_cup_row_edition(const char *file, int season);

/* The late start of the All-Ireland cup. */
#define SEASON_NEW_CUP_LATE_DAY 170
int season_new_cup_late(int day, int entry_day, int edition, int year, int held);

/* The first edition from `edition` on that the game plays, SEASON_CUPS_NEVER when none, 0 with no row. */
int season_new_cup_next(const char *file, int edition);

/* The knockout of n clubs: the ties of the first round and the round count (a first round with byes when n is not a
 * power of 2). */
int season_new_cup_layout(int clubs, int *ties0, int *rounds);

/* The round code of round r of n (name function 0x4b4850): 150 the final, 130 the semi-finals, 120 the
 * quarter-finals, 10, 20, 30 the rounds before them from the first. */
int season_new_cup_round_code(int rounds, int r);

/* The game part of the new cups. */
const char *season_new_cups_making(void);
int season_new_cups_teams(uint32_t cup, const char *file);
int season_new_cups_clubs_ready(const char *file, int edition, uint32_t record);
int season_new_cups_rounds(uint32_t cup, const char *file, uint32_t count_ptr);

/* The game part of the group stages. */
void season_cup_groups_table(uint32_t cup, uint32_t stage, uint32_t count_ptr);
int season_cup_groups_advance(uint32_t cup);
uint32_t season_cup_groups_ko(uint32_t cup);
void season_cup_groups_load(uint32_t cup);

/* After League::add_result 0x685d30 of a group (the wrap in season_kor_stages.c): the bonus point of its penalties. */
void season_cup_groups_result(uint32_t stage, uint32_t match);
/* The latitude of a club's city; the `north` northernmost of n clubs first, the order within both parts kept. */
double season_cup_latitude(uint32_t club);
void season_cup_north_first(uint32_t *clubs, int n, int north);

/* Forgets the big stage arrays of this game (season_change_reset: a new game, a load, the end of a game). */
void season_cup_groups_reset(void);

/* ---- The academy sides of the EFL Trophy (0.7.4 slice 24, C18; season_academy_table.c, season_cups_more.c) ---- */
typedef struct {
    int season;              /* the start year */
    const char *club;        /* the parent club */
} SeasonAcademy;
extern const SeasonAcademy season_academy_rows[];
extern const int season_academy_row_count;
/* The parent clubs of the season (the last season of the table after it): writes out[16], returns 16, or 0 before
 * 2016/17. */
int season_academy_clubs(int season, const char *out[16]);
/* The same for the National League Cup from 2024/25 (C19; 0 before). */
int season_nlc_academy_clubs(int season, const char *out[16]);
/* 1 when `name` is a second-team record (Chelsea Reserves, Chelsea FC U21) of the parent club. */
int season_academy_side(const char *name, const char *club);

/* ---- Group stages. */
typedef struct {
    const char *file;        /* sco_lge_cup */
    int from;                /* the first season of the format */
    int groups;              /* 0: the class's format from this season */
    int base_rounds;         /* the class's rounds before the groups */
    int meetings;            /* 1 single, 2 double round robin */
    int per_group;           /* the clubs of each group that go through */
    int byes;                /* 1: the European clubs of the cup go straight to the knockout */
    int ko_clubs;            /* the clubs of the knockout: a power of 2 */
    int8_t days[10][3];      /* the group match days: day, month (0 to 11), year after the season year */
    SeasonNewRound ko[5];    /* the knockout rounds from the final back */
    int nation_pots;         /* item 145: 1 the pots take the clubs of one division after the other (each group gets
                              * the same share of each division); 0 the pots by strength
                              * alone. */
    int8_t draw[3];          /* item 145: the day of the group draw (day, month 0 to 11, year after the season year);
                              * day 0: at once, when the season's round table is made. */
    /* 0.7.4 slice 24 (C17 to C19, docs/research/2026-12-02-cups-part2-rows.md): */
    int8_t pens;             /* 1: a level group match goes to penalties, 2 points for the winner and 1 for the loser */
    int8_t guests;           /* the last clubs of the draw are guests that play away only: 1 one in each group of four
                              * (EFL Trophy), 2 four in each group of eight, the other
                              * four host them and no club meets its own kind (National
                              * League Cup). */
    int8_t regions;          /* 1: the first half of the groups holds the northern clubs, the second the southern */
    int8_t ko_regions;       /* the knockout rounds (from its first) that are drawn within the regions */
    int8_t plain_order;      /* 1: level clubs by goal difference and goals, with no head-to-head */
    int8_t bye_seeds;        /* 1: the byes and the best group winners are the seeds of the knockout */
} SeasonCupGroups;

/* The fixed matches of a group with guests (guests 1 or 2 of SeasonCupGroups): the hosts are the places 0 to 2 (0 to
 * 3), the guests the places after them. */
int season_cup_guest_matches(int guests, int8_t *home, int8_t *away, int *days);

/* The group format of a cup in a season, or NULL (the class's format). After the last row the rule stays. */
const SeasonCupGroups *season_cup_groups(const char *file, int season);

/* The sizes of g groups for n clubs, as even as they can be (the larger groups first). */
int season_cup_group_sizes(int clubs, int groups, int *sizes);

/* The match days of a group of n clubs that meet `meetings` times: n - 1 rounds a meeting, n with a club resting when
 * n is odd (League::create_fixtures 0x6835c0 adds a resting place, 0x683c1b). */
int season_cup_group_days(int clubs, int meetings);

/* After Cup::map_fixture_tree 0x518790 of a cup (season_cup_groups.c): a cup with base rounds and groups marks its
 * later slots. */
void season_cup_groups_mapped(uint32_t self);

/* Before Cup::map_fixture_tree 0x518790 (season_cup_entrants.c): a domestic cup's empty places get clubs of its
 * nation from the lowest division of its list and below (gate fix O151). */
void season_cup_fill_entrants(uint32_t cup);

/* Test only, RECOMP_CUP_GROUPS_READ=1: reads the cup's round table as Comp::build_match_date_list 0x48d500 does (the
 * Schedule tab, scout duty), before the rules report writes its cupmore line (season_super_cups.c). */
void season_cup_groups_read_test(uint32_t cup);

void season_super_cups_trace(uint32_t cup, uint32_t today);   /* test log, RECOMP_SUPER_TRACE (O326) */

#endif
