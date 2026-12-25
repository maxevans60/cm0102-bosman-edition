/* The structured league rules of the rules table. */
#ifndef RECOMP_SEASON_LEAGUE_H
#define RECOMP_SEASON_LEAGUE_H

#include "season_rules.h"

#define SEASON_LEAGUE_PARTS 4   /* zones of a division, sections of a split */

typedef struct {
    const char *file;       /* comp_file of the row: eng_first */
    int season;             /* start year of the row: 2001 for 2001/02 */
    int po_up;              /* promotion play-off places of the division (0 for none) */
    int po_up_first;        /* the first of them (3 for 3rd to 6th), 0 for none */
    int po_down;            /* relegation play-off places */
    int exact;              /* 1: the tool read the whole text; 0: only a part (the gaps file says why) */
    int split_after;        /* a split after this many matches, 0 for none */
    int split_top;          /* the clubs of the top group of the split */
    int calendar;           /* 0 a season over two years, 1 a calendar year, 2 a transition row */
    int split_points;       /* 0 points kept, 1 halved, 2 unknown, 3 by section (split_halved) */
    /* The structure of the row (0.7.2 league sizes, slice 1). 0 for a row of a file that is not a league. */
    int meetings;           /* times each pair meets in the table (in each half, zone, group, before a split);
                             * 0: the class's own meetings stay */
    int halves;             /* 1: two halves (Apertura and Clausura, two stages), each a table of the meetings; -1
                             * (with zones, extra_rounds and periods -1): a future row
                             * with unknown clubs, whose structure is the last known row's
                             * (season_league_row). */
    int zones;              /* zones of one division, 0 for none */
    int zone_size[SEASON_LEAGUE_PARTS]; /* the clubs of each zone */
    int extra_rounds;       /* rounds beyond meetings x (n' - 1) (derby, inter-zone rounds); -1 unknown */
    int periods;            /* period titles of the season; 0 none, -1 unknown */
    int split_size[SEASON_LEAGUE_PARTS];     /* the clubs of each section of the split (split_size[0] = split_top) */
    int split_meetings[SEASON_LEAGUE_PARTS]; /* the meetings in each section; 0 unknown */
    int rounds;             /* rounds of the table (of a half, of a zone): meetings x (n' - 1) + extra_rounds, n' the
                             * count (the largest zone) rounded up to even; 0 unknown. */
    int split_halved[SEASON_LEAGUE_PARTS];   /* 1: the section halves its points at the split (rounded up) */
} SeasonLeagueRule;

extern const SeasonLeagueRule season_league_rules[];
extern const int season_league_rule_count;

/* The encoded row of a file and season, or NULL (season_playoffs.c). */
const SeasonLeagueRule *season_league_rule(const char *file, int season);

/* The row whose structure a league plays in a season: the row of that season, or by the after-table rule the last row
 * before it; a future row with unknown clubs (halves -1) gives the last row before it with known clubs. */
const SeasonLeagueRule *season_league_row(const char *file, int season);

/* The meetings of a league in a season: the row of that season, or by the after-table rule the last row before it. */
int season_league_meetings(const char *file, int season);

/* The rules table row. */
const SeasonRule *season_league_edition_row(const char *file, int year);

/* 0.7.4 slice 22: the row of the transition season of a short calendar move (season_calendar_move_game.c), asked
 * first by the two lookups; NULL for none. */
void season_league_set_move_row(const SeasonRule *(*fn)(const char *file, int year));

/* 1 when the real season of a rules table row begins with the year ("2011", "2010/11", "2002–03 (short season)"). */
int season_league_real_starts(const SeasonRule *r, int year);

/* The season of that row when its real season begins with the year, else the year (season_sizes_edition). */
int season_league_edition(const char *file, int year);

/* The encoded row of a rules table row r of the file: the k-th encoded row of r's season and file, r being the k-th
 * rules table row of them (the groups of a division, the two Irish rows of 2002/03). */
const SeasonLeagueRule *season_league_rule_of(const char *file, const SeasonRule *r);

/* The meetings of a league in the season of rules table row r: those of its own encoded row when it is a second row
 * of its season with known meetings, else season_league_meetings(file, r->season). */
int season_league_meetings_of(const char *file, const SeasonRule *r);

#endif
