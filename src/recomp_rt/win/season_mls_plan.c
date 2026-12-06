/* The MLS of real life from 2002 (0.7.2 gap row 7): the season table and the regular season plan. See
 * season_mls_plan.h. Sources: docs/research/2026-11-15-mls-seasons.tsv and its second-source check
 * docs/research/2026-11-15-mls-second-source.tsv. */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "season_mls_plan.h"

/* The regular seasons (season, own, other, own_to, games, unit). The research rows give these splits:
 * - 2002: 4 meetings in the conference, 2 with each club of the other, and one designated rival of the other
 *   conference 4 times (28). 2003 and 2004: two designated rivals (30).
 * - 2005, 2006: 4 in the conference and 2 with the other (32).
 * - 2007 to 2009: every club twice, then regional rivals to 30. 2010 (30) and 2011 (34): every club twice.
 * - 2012 to 2014: the conference 2 or 3 times and the other conference once (34). 2013: the 2012 form with home
 *   and away reversed (the second-source check, docs/research/2026-11-15-mls-second-source.tsv).
 * - 2015 to 2019: the conference twice plus extra conference matches, the other conference once (34).
 * - 2020: the restart after the suspension, 23 matches, nearly all in the conference (the real clubs played 18 to 23).
 * - 2021: the conference 2 or 3 times to 32, then 2 matches with the other conference (34).
 * - 2022: the conference twice (26) and 8 with the other (34). 2023 to 2026: the conference twice to 28 and 6 with
 *   the other (34); 2026 the same (mlssoccer.com, second-source check).
 * - 2027, the sprint season: each club of the conference once, 14 matches, seven at home ("2027 Major League Soccer
 *   season"; mlssoccer.com "2027 MLS Sprint Season: what to know").
 * - 2028, the season 2027-28, and later: five divisions of six, each club of its division twice (10) and each other
 *   club once (24), 34 matches ("MLS Announces New Competition Format for the 2027-28 MLS Season", mlssoccer.com,
 *   3 December 2026; Inside World Football, 4 December 2026; docs/research/2026-12-06-mls-2027-format.md). */
static const MlsSchedule SCHEDULES[] = {
    {2002, 4, 2, 26, 28, 2}, {2003, 4, 2, 26, 30, 2}, {2004, 4, 2, 26, 30, 2}, {2005, 4, 2, 32, 32, 1},
    {2006, 4, 2, 32, 32, 1}, {2007, 2, 2, 30, 30, 1}, {2008, 2, 2, 30, 30, 1}, {2009, 2, 2, 30, 30, 1},
    {2010, 2, 2, 30, 30, 1}, {2011, 2, 2, 34, 34, 1}, {2012, 2, 1, 34, 34, 1}, {2013, 2, 1, 34, 34, 1},
    {2014, 2, 1, 34, 34, 1}, {2015, 2, 1, 34, 34, 1}, {2016, 2, 1, 34, 34, 1}, {2017, 2, 1, 34, 34, 1},
    {2018, 2, 1, 34, 34, 1}, {2019, 2, 1, 34, 34, 1}, {2020, 1, 0, 23, 23, 1}, {2021, 2, 0, 32, 34, 1},
    {2022, 2, 0, 26, 34, 1}, {2023, 2, 0, 28, 34, 1}, {2024, 2, 0, 28, 34, 1}, {2025, 2, 0, 28, 34, 1},
    {2026, 2, 0, 28, 34, 1}, {2027, 1, 0, 14, 14, 1}, {2028, 2, 1, 10, 34, 1, 5},
};

/* The play-offs (season, east, west, wild, legs to 8, 4, 2, 1 clubs, final_neutral). legs 0: no such round.
 * - 2002: the best 8 by points in one bracket, the conference winners first and second seed (Los Angeles and New
 *   England, 2nd with 38 points; San Jose 3rd with 45): 1 v 8, 4 v 5, 2 v 7, 3 v 6, first round and semi-finals series,
 *   the first to 5 points (win 3, draw 1, at most three games). A level game has a sudden-death period and is then a
 *   draw (New England 2-2 Columbus, 5 points to 2); a series level after three games goes on in sudden death (Dallas
 *   and Colorado, 4 to 4, Colorado). Source: "2002 Major League Soccer season", its play-off section, read 2 December
 *   2026. The game: a level game of a stage of one round, with golden goal extra time and no penalties, marks both
 *   clubs (process_fixture 0x51a6e0..0x51a7fe, +0x20 0 at 0x51a716), so each has a point. The third game of clubs level
 *   on points goes on to penalties. Not exact: the sudden death has the engine's 30 minutes, and a club that comes back
 *   from 1 point to 4 (a draw, a loss and a win) wins the third game inside 90 minutes, so its sudden death cannot
 *   follow: a fourth game (golden goal, penalties) decides.
 * - 2003 to 2006: 4 a conference, two-leg conference semi-finals, one-match conference finals.
 * - 2007 to 2010: 2 a conference and 4 wild cards by points, the same rounds.
 * - 2011: 3 a conference and 4 wild cards, one-match wild card round.
 * - The bracket is fixed from 2019 ("no rounds would be re-seeded unlike previous years", "2019 MLS Cup playoffs"; the
 *   pairs of the 2021 West, Colorado v Portland, and of the 2023 West, Seattle v Dallas; 2020: the winners of the play-in
 *   round were seeded again, the lowest v the 1st, then fixed). To 2018 the semi-finals are re-seeded ("2015 MLS Cup
 *   playoffs": "the top seed played the lowest remaining seed").
 * - 2027 (the sprint season): 8 a conference, single matches (mlssoccer.com "2027 MLS Sprint Season", 19 March and 29
 *   October 2026, and its schedule). Fixed as the seasons before (inference).
 * - 2012 to 2014: 5 a conference, one-match knockout round (4 v 5), two-leg semi-finals and finals.
 * - 2015 to 2018: 6 a conference, one-match knockout round (3 v 6, 4 v 5), two legs after.
 * - 2019, 2021, 2022: 7 a conference, all one match, a bye for the first.
 * - 2020: 10 East (two play-in matches) and 8 West, all one match.
 * - 2023 to 2026: 9 a conference, the wild card match (8 v 9), round one (best of three: the better seed hosts games
 *   1 and 3, a drawn game goes straight to penalties; 2023 to 2025 MLS Cup Playoffs pages; MLS_SERIES since 0.7.4
 *   slice 19, item P72), then one match.
 * - 2028 (the season 2027-28) and later: 16 clubs, the five division winners and the 11 best other clubs of the one
 *   table, seeded 1 to 16 by the one table in a fixed bracket (1 v 16, ...), the first round and the quarter-finals
 *   two legs on aggregate, the semi-finals and the MLS Cup one match at the better seed's ground (mlssoccer.com,
 *   3 December 2026).
 * The MLS Cup was at a neutral ground chosen before the season to 2011, at the better club's ground from 2012. */
static const MlsPlayoff PLAYOFFS[] = {
    {2002, 1, 1, 6, {0, MLS_SERIES, MLS_SERIES, 0}, 1, MLS_FIXED, 1, 1},
    {2003, 4, 4, 0, {0, 0, 2, 1}, 1, 0, 0, 0}, {2004, 4, 4, 0, {0, 0, 2, 1}, 1, 0, 0, 0},
    {2005, 4, 4, 0, {0, 0, 2, 1}, 1, 0, 0, 0}, {2006, 4, 4, 0, {0, 0, 2, 1}, 1, 0, 0, 0},
    {2007, 2, 2, 4, {0, 0, 2, 1}, 1, 0, 0, 0}, {2008, 2, 2, 4, {0, 0, 2, 1}, 1, 0, 0, 0},
    {2009, 2, 2, 4, {0, 0, 2, 1}, 1, 0, 0, 0}, {2010, 2, 2, 4, {0, 0, 2, 1}, 1, 0, 0, 0},
    {2011, 3, 3, 4, {0, 1, 2, 1}, 1, 0, 0, 0}, {2012, 5, 5, 0, {0, 1, 2, 2}, 0, 0, 0, 0},
    {2013, 5, 5, 0, {0, 1, 2, 2}, 0, 0, 0, 0}, {2014, 5, 5, 0, {0, 1, 2, 2}, 0, 0, 0, 0},
    {2015, 6, 6, 0, {0, 1, 2, 2}, 0, 0, 0, 0}, {2016, 6, 6, 0, {0, 1, 2, 2}, 0, 0, 0, 0},
    {2017, 6, 6, 0, {0, 1, 2, 2}, 0, 0, 0, 0}, {2018, 6, 6, 0, {0, 1, 2, 2}, 0, 0, 0, 0},
    {2019, 7, 7, 0, {0, 1, 1, 1}, 0, MLS_FIXED, 0, 0}, {2020, 10, 8, 0, {1, 1, 1, 1}, 0, MLS_FIXED_FROM_8, 0, 0},
    {2021, 7, 7, 0, {0, 1, 1, 1}, 0, MLS_FIXED, 0, 0}, {2022, 7, 7, 0, {0, 1, 1, 1}, 0, MLS_FIXED, 0, 0},
    {2023, 9, 9, 0, {1, MLS_SERIES, 1, 1}, 0, MLS_FIXED, 0, 0},
    {2024, 9, 9, 0, {1, MLS_SERIES, 1, 1}, 0, MLS_FIXED, 0, 0},
    {2025, 9, 9, 0, {1, MLS_SERIES, 1, 1}, 0, MLS_FIXED, 0, 0},
    {2026, 9, 9, 0, {1, MLS_SERIES, 1, 1}, 0, MLS_FIXED, 0, 0},
    {2027, 8, 8, 0, {0, 1, 1, 1}, 0, MLS_FIXED, 0, 0},
    {2028, 5, 0, 11, {2, 2, 1, 1}, 0, MLS_FIXED, 1, 0, 5},
};

/* 2002 as 0.7.3 played it, for a save of it: season_mls_stage_count 5 (two tables, two rounds, the final). */
static const MlsPlayoff SAVED_2002 = {2002, 1, 1, 6, {0, 0, 2, 2}, 1, 0, 0, 0};
#define SAVED_2002_STAGES 5

const MlsPlayoff *season_mls_playoff_saved(int season, int stages)
{
    return season == SAVED_2002.season && stages == SAVED_2002_STAGES ? &SAVED_2002 : season_mls_playoff(season);
}

int season_mls_series_games(const MlsPlayoff *p) { return p && p->points ? MLS_POINTS_GAMES : MLS_SERIES_GAMES; }

int season_mls_reseeds(const MlsPlayoff *p, int t)
{
    return !p || p->fixed == MLS_RESEED || (p->fixed == MLS_FIXED_FROM_8 && t == 8);
}

static void points_of(const int *result, int games, int pts[2])
{
    pts[0] = pts[1] = 0;
    for (int g = 0; g < games; g++) {
        pts[0] += result[g] == MLS_GAME_A ? 3 : result[g] == MLS_GAME_DRAW;
        pts[1] += result[g] == MLS_GAME_B ? 3 : result[g] == MLS_GAME_DRAW;
    }
}

int season_mls_points_winner(const int *result, int games)
{
    int pts[2];
    for (int g = 2; g <= games && g <= MLS_SERIES_GAMES; g++) {
        points_of(result, g, pts);
        if (pts[0] >= 5) return 0;
        if (pts[1] >= 5) return 1;
    }
    if (games >= MLS_POINTS_GAMES) {
        int r = result[MLS_POINTS_GAMES - 1];
        return r == MLS_GAME_A ? 0 : r == MLS_GAME_B ? 1 : -1;
    }
    return -1;
}

int season_mls_points_decides(const int *result, int game)
{
    int pts[2];
    points_of(result, game, pts);
    return game >= MLS_POINTS_GAMES - 1 || (game == MLS_SERIES_GAMES - 1 && pts[0] == pts[1]);
}

void season_mls_form(const MlsPlayoff *p, char *out, int size)
{
    snprintf(out, (size_t)size, "%d+%d+%d.%d%d%d%d.%s%s%s%s", p->east, p->west, p->wild, p->legs[0], p->legs[1],
             p->legs[2], p->legs[3],
             p->fixed == MLS_FIXED ? "fixed" : p->fixed == MLS_FIXED_FROM_8 ? "fixed8" : "reseed",
             p->single ? ".top" : "", p->points ? ".pts" : "", p->final_neutral ? ".n" : "");
    if (p->divisions) {
        size_t used = strlen(out);
        if (used + 4 < (size_t)size) snprintf(out + used, (size_t)size - used, ".div");
    }
}

const MlsSchedule *season_mls_schedule(int season)
{
    if (season < MLS_FIRST_SEASON) return NULL;
    if (season > MLS_LAST_KNOWN) season = MLS_LAST_KNOWN;
    for (size_t k = 0; k < sizeof SCHEDULES / sizeof SCHEDULES[0]; k++)
        if (SCHEDULES[k].season == season) return &SCHEDULES[k];
    return NULL;
}

const MlsPlayoff *season_mls_playoff(int season)
{
    if (season < MLS_FIRST_SEASON) return NULL;
    if (season > MLS_LAST_KNOWN) season = MLS_LAST_KNOWN;
    for (size_t k = 0; k < sizeof PLAYOFFS / sizeof PLAYOFFS[0]; k++)
        if (PLAYOFFS[k].season == season) return &PLAYOFFS[k];
    return NULL;
}

/* The conference of a club by a word of its name, from the research's conference lists. The first row that
 * matches wins, so the longer names come first ("New York City" before "New York", "Galaxy" before "Los Angeles").
 * A club that moved has one row for each spell. */
static const struct {
    const char *word;
    int from, to, conf;
} WORDS[] = {
    {"red bull", 0, 9999, MLS_EAST},       {"metrostars", 0, 9999, MLS_EAST},  {"new york city", 0, 9999, MLS_EAST},
    {"nycfc", 0, 9999, MLS_EAST},          {"galaxy", 0, 9999, MLS_WEST},      {"chivas", 0, 9999, MLS_WEST},
    {"los angeles", 0, 9999, MLS_WEST},    {"lafc", 0, 9999, MLS_WEST},        {"chicago", 0, 9999, MLS_EAST},
    {"columbus", 0, 9999, MLS_EAST},       {"d.c.", 0, 9999, MLS_EAST},        {"dc united", 0, 9999, MLS_EAST},
    {"washington", 0, 9999, MLS_EAST},     {"new england", 0, 9999, MLS_EAST}, {"toronto", 0, 9999, MLS_EAST},
    {"montreal", 0, 9999, MLS_EAST},       {"montréal", 0, 9999, MLS_EAST},    {"philadelphia", 0, 9999, MLS_EAST},
    {"orlando", 0, 9999, MLS_EAST},        {"atlanta", 0, 9999, MLS_EAST},     {"cincinnati", 0, 9999, MLS_EAST},
    {"miami", 0, 9999, MLS_EAST},          {"charlotte", 0, 9999, MLS_EAST},   {"tampa", 0, 9999, MLS_EAST},
    {"kansas city", 0, 2004, MLS_WEST},    {"kansas city", 2005, 2014, MLS_EAST},
    {"kansas city", 2015, 9999, MLS_WEST}, {"houston", 0, 2010, MLS_WEST},     {"houston", 2011, 2014, MLS_EAST},
    {"houston", 2015, 9999, MLS_WEST},     {"nashville", 0, 2021, MLS_EAST},   {"nashville", 2022, 2022, MLS_WEST},
    {"nashville", 2023, 9999, MLS_EAST},   {"dallas", 0, 9999, MLS_WEST},      {"colorado", 0, 9999, MLS_WEST},
    {"san jose", 0, 9999, MLS_WEST},       {"salt lake", 0, 9999, MLS_WEST},   {"seattle", 0, 9999, MLS_WEST},
    {"portland", 0, 9999, MLS_WEST},       {"vancouver", 0, 9999, MLS_WEST},   {"minnesota", 0, 9999, MLS_WEST},
    {"austin", 0, 9999, MLS_WEST},         {"st. louis", 0, 9999, MLS_WEST},   {"st louis", 0, 9999, MLS_WEST},
    {"san diego", 0, 9999, MLS_WEST},
};

static int has_word(const char *name, const char *word)
{
    size_t n = strlen(name), w = strlen(word);
    for (size_t i = 0; i + w <= n; i++) {
        size_t k = 0;
        while (k < w && tolower((unsigned char)name[i + k]) == (unsigned char)word[k]) k++;
        if (k == w) return 1;
    }
    return 0;
}

int season_mls_conference(const char *name, int season)
{
    if (!name) return -1;
    for (size_t k = 0; k < sizeof WORDS / sizeof WORDS[0]; k++)
        if (season >= WORDS[k].from && season <= WORDS[k].to && has_word(name, WORDS[k].word)) return WORDS[k].conf;
    return -1;
}

/* The divisions of 2027-28 by a word of the name (mlssoccer.com, 3 December 2026). Longer names first. A club of
 * another time takes the division of its city (Tampa Bay, Miami Fusion: Southeast; Chivas USA: Southwest). */
static const struct {
    const char *word;
    int division;
} DIVISION_WORDS[] = {
    {"red bull", MLS_NORTHEAST},     {"metrostars", MLS_NORTHEAST},  {"new york", MLS_NORTHEAST},
    {"nycfc", MLS_NORTHEAST},        {"new england", MLS_NORTHEAST}, {"philadelphia", MLS_NORTHEAST},
    {"toronto", MLS_NORTHEAST},      {"montreal", MLS_NORTHEAST},    {"montréal", MLS_NORTHEAST},
    {"atlanta", MLS_SOUTHEAST},      {"charlotte", MLS_SOUTHEAST},   {"d.c.", MLS_SOUTHEAST},
    {"dc united", MLS_SOUTHEAST},    {"washington", MLS_SOUTHEAST},  {"miami", MLS_SOUTHEAST},
    {"nashville", MLS_SOUTHEAST},    {"orlando", MLS_SOUTHEAST},     {"tampa", MLS_SOUTHEAST},
    {"chicago", MLS_CENTRAL},        {"cincinnati", MLS_CENTRAL},    {"columbus", MLS_CENTRAL},
    {"kansas city", MLS_CENTRAL},    {"minnesota", MLS_CENTRAL},     {"st. louis", MLS_CENTRAL},
    {"st louis", MLS_CENTRAL},       {"colorado", MLS_NORTHWEST},    {"portland", MLS_NORTHWEST},
    {"salt lake", MLS_NORTHWEST},    {"seattle", MLS_NORTHWEST},     {"san jose", MLS_NORTHWEST},
    {"vancouver", MLS_NORTHWEST},    {"austin", MLS_SOUTHWEST},      {"dallas", MLS_SOUTHWEST},
    {"houston", MLS_SOUTHWEST},      {"lafc", MLS_SOUTHWEST},        {"los angeles", MLS_SOUTHWEST},
    {"galaxy", MLS_SOUTHWEST},       {"chivas", MLS_SOUTHWEST},      {"san diego", MLS_SOUTHWEST},
};

int season_mls_division(const char *name)
{
    if (!name) return -1;
    for (size_t k = 0; k < sizeof DIVISION_WORDS / sizeof DIVISION_WORDS[0]; k++)
        if (has_word(name, DIVISION_WORDS[k].word)) return DIVISION_WORDS[k].division;
    return -1;
}

int season_mls_group(const char *name, int season)
{
    const MlsSchedule *s = season_mls_schedule(season);
    return s && s->divisions ? season_mls_division(name) : season_mls_conference(name, season);
}

const char *season_mls_division_name(int division)
{
    static const char *const NAMES[MLS_MAX_GROUPS] = {"Northeast", "Southeast", "Central", "Northwest", "Southwest"};
    return division >= 0 && division < MLS_MAX_GROUPS ? NAMES[division] : "?";
}

/* Rounds 2, 6, 10, 14, 18 (one a month from July to November) and 30 to 34 of 34, counted from 0. */
static const int DIVISION_ROUNDS[10] = {1, 5, 9, 13, 17, 29, 30, 31, 32, 33};

int season_mls_division_round(int round)
{
    for (int k = 0; k < 10; k++)
        if (DIVISION_ROUNDS[k] == round) return 1;
    return 0;
}

int season_mls_playoff_rounds(const MlsPlayoff *p, int ne, int nw, int bracket[2], int targets[4])
{
    if (!p) return 0;
    if (p->divisions) {         /* one bracket of the division winners and the best others: ne + nw clubs in all */
        int r1 = 0, all = p->east + p->west + p->wild;
        bracket[0] = all < ne + nw ? all : ne + nw;
        bracket[1] = 0;
        if (bracket[0] > 8) targets[r1++] = 8;
        if (bracket[0] > 4) targets[r1++] = 4;
        if (bracket[0] > 2) targets[r1++] = 2;
        return r1;
    }
    int e = p->east < ne ? p->east : ne, w = p->west < nw ? p->west : nw;
    int wild = p->wild, rest = ne + nw - e - w;
    if (wild > rest) wild = rest;
    if (p->single) {            /* one bracket in bracket[0]; its last two clubs play the final */
        int r1 = 0;
        bracket[0] = e + w + wild;
        bracket[1] = 0;
        if (bracket[0] > 8) targets[r1++] = 8;
        if (bracket[0] > 4) targets[r1++] = 4;
        if (bracket[0] > 2) targets[r1++] = 2;
        return r1;
    }
    bracket[0] = e;
    bracket[1] = w;
    /* A wild club joins the bracket with fewer clubs (they fill to the same size), as the conference of each wild
     * club decides only which of two equal brackets it takes (season_mls.c). */
    for (int k = 0; k < wild; k++) bracket[bracket[1] < bracket[0] ? 1 : 0]++;
    int most = bracket[0] > bracket[1] ? bracket[0] : bracket[1], r = 0;
    static const int T[4] = {8, 4, 2, 1};
    for (int k = 0; k < 4; k++)
        if (T[k] < most) targets[r++] = T[k];
    return r;
}

int season_mls_round_legs(const MlsPlayoff *p, int t)
{
    int legs = p ? p->legs[t == 8 ? 0 : t == 4 ? 1 : t == 2 ? 2 : 3] : 1;
    return legs < 1 ? 1 : legs;
}

int season_mls_stage_count(const MlsPlayoff *p, int ne, int nw)
{
    int bracket[2], targets[4], rounds = season_mls_playoff_rounds(p, ne, nw, bracket, targets), count = 3 + rounds;
    for (int r = 0; r < rounds; r++)
        if (season_mls_round_legs(p, targets[r]) == MLS_SERIES) count += season_mls_series_games(p) - 1;
    return count;
}

int season_mls_series_winner(int wins_a, int wins_b)
{
    int need = MLS_SERIES_GAMES / 2 + 1;
    return wins_a >= need ? 0 : wins_b >= need ? 1 : -1;
}

int season_mls_round_pairs(int c, int t, int *pairs)
{
    int m = c - t;
    if (m <= 0) return 0;
    for (int k = 0; k < m; k++) {
        pairs[2 * k] = c - 2 * m + k;
        pairs[2 * k + 1] = c - 1 - k;
    }
    return m;
}

/* ---- The plan ---- */

enum { SAME, OTHER, ANY };

static int pair_kind_ok(const MlsPlan *p, int i, int j, int kind)
{
    if (kind == ANY) return 1;
    return (p->conf[i] == p->conf[j]) == (kind == SAME);
}

/* Adds matches of `unit` meetings until each club has `target` games: the club short of the most games meets the
 * club of the right kind short of the most, then the pair met the fewest times, then the turned order. A pair meets
 * at most `cap` times. */
static void fill(MlsPlan *p, const int *ord, int target, int kind, int unit, int cap)
{
    int stuck[MLS_MAX_CLUBS] = {0};
    for (;;) {
        int i = -1;
        for (int k = 0; k < p->n; k++) {
            int c = ord[k];
            if (!stuck[c] && target - p->games[c] >= unit && (i < 0 || p->games[c] < p->games[i])) i = c;
        }
        if (i < 0) return;
        int j = -1;
        for (int k = 0; k < p->n; k++) {
            int c = ord[k];
            if (c == i || !pair_kind_ok(p, i, c, kind) || target - p->games[c] < unit || p->meet[i][c] + unit > cap)
                continue;
            if (j < 0 || p->games[c] < p->games[j] || (p->games[c] == p->games[j] && p->meet[i][c] < p->meet[i][j]))
                j = c;
        }
        if (j < 0) {
            stuck[i] = 1;
            continue;
        }
        p->meet[i][j] += unit;
        p->meet[j][i] += unit;
        p->games[i] += unit;
        p->games[j] += unit;
    }
}

/* A club c two or more games short when no other club is short: one extra meeting a v b (above the base) becomes
 * c v a and c v b, so a and b keep their games and c gains two. */
static void switch_short(MlsPlan *p, const int *ord, int target, int own, int other, int cap)
{
    for (int k = 0; k < p->n; k++) {
        int c = ord[k];
        while (target - p->games[c] >= 2) {
            int done = 0;
            for (int x = 0; x < p->n && !done; x++)
                for (int y = x + 1; y < p->n && !done; y++) {
                    int a = ord[x], b = ord[y];
                    if (a == c || b == c) continue;
                    int base = p->conf[a] == p->conf[b] ? own : other;
                    if (p->meet[a][b] <= base || p->meet[c][a] + 1 > cap || p->meet[c][b] + 1 > cap) continue;
                    p->meet[a][b]--;
                    p->meet[b][a]--;
                    p->meet[c][a]++;
                    p->meet[a][c]++;
                    p->meet[c][b]++;
                    p->meet[b][c]++;
                    p->games[c] += 2;
                    done = 1;
                }
            if (!done) break;
        }
    }
}

/* The home side of each pair: a pair that meets k times plays k / 2 at each ground, and the meeting left over
 * when k is odd goes to the ground that an Euler walk over the odd pairs gives, so every club has at most one home
 * game more or fewer than away (a walk enters and leaves each club it passes). first[i][j] is the home club of the
 * pair's first meeting; the meetings alternate after it. */
static void orient(MlsPlan *p, const int *ord)
{
    static unsigned char left[MLS_MAX_CLUBS][MLS_MAX_CLUBS];
    int deg[MLS_MAX_CLUBS] = {0};
    for (int i = 0; i < p->n; i++)
        for (int j = 0; j < p->n; j++) {
            left[i][j] = (unsigned char)(i != j && (p->meet[i][j] & 1));
            deg[i] += left[i][j];
            p->first[i][j] = -1;
        }
    for (;;) {
        int start = -1;
        for (int k = 0; k < p->n && start < 0; k++)
            if (deg[ord[k]] & 1) start = ord[k];
        for (int k = 0; k < p->n && start < 0; k++)
            if (deg[ord[k]]) start = ord[k];
        if (start < 0) break;
        for (int at = start;;) {
            int to = -1;
            for (int k = 0; k < p->n && to < 0; k++)
                if (left[at][ord[k]]) to = ord[k];
            if (to < 0) break;
            left[at][to] = left[to][at] = 0;
            deg[at]--;
            deg[to]--;
            p->first[at][to] = p->first[to][at] = at;      /* the odd meeting at `at`'s ground */
            at = to;
        }
    }
    for (int i = 0; i < p->n; i++)
        for (int j = i + 1; j < p->n; j++)
            if (p->first[i][j] < 0) p->first[i][j] = p->first[j][i] = ((i + j) & 1) ? i : j;
}

/* The group of each club (a club of no known one goes to the group with fewest clubs, the last of them when level:
 * with two conferences the West) and their counts. groups: 2 conferences, or the divisions. */
static int groups_of(const MlsSchedule *s) { return s->divisions > 0 && s->divisions <= MLS_MAX_GROUPS ? s->divisions : 2; }

static void conferences(int n, const int *conf, int groups, int *out, int count[MLS_MAX_GROUPS])
{
    for (int c = 0; c < MLS_MAX_GROUPS; c++) count[c] = 0;
    for (int i = 0; i < n; i++)
        if (conf[i] >= 0 && conf[i] < groups) count[conf[i]]++;
    for (int i = 0; i < n; i++) {
        int c = conf[i];
        if (c < 0 || c >= groups) {
            c = groups - 1;
            for (int g = groups - 1; g >= 0; g--)
                if (count[g] < count[c]) c = g;
            count[c]++;
        }
        out[i] = c;
    }
}

int season_mls_row_games(const MlsSchedule *s, int n, const int *conf)
{
    int out[MLS_MAX_CLUBS], count[MLS_MAX_GROUPS], most = s->games;
    if (n < 2 || n > MLS_MAX_CLUBS) return most;
    conferences(n, conf, groups_of(s), out, count);
    for (int c = 0; c < groups_of(s); c++)
        if (count[c] - 1 > most) most = count[c] - 1;
    return most;
}

/* ---- The real schedule of 2027-28: 5 divisions of 6 clubs in 34 rounds ----
 * A club is (d, i): division d, place i in its division (the club order). The rounds of the Division Series: each
 * division plays its single round robin of 6 (the circle method, 5 rounds) and then the same rounds with home and
 * away swapped. The other 24 rounds hold every pair of clubs of two divisions once, as 24 perfect matchings:
 * - the places 0 to 5 have the 5 matchings M0 to M4 of the circle method;
 * - each pair of places {i, j} of M1 to M4 gives 4 matchings, (d, i) v (d + s, j) for s = 1 to 4 (mod 5);
 * - each pair {i, j} of M0 gives 8: the 10 clubs (d, i) and (d, j) less the pairs of one division are the factors 1
 *   to 8 of the circle method on 10 whose factor 0 is the pairs (d, i), (d, j) of one division.
 * So 8 + 16 = 24 rounds, each pair of clubs of two divisions once. (d, i) hosts (e, j), d < e, when i + j + turn is
 * even: 3 of the 6 clubs of each other division, 12 in all. */
static void circle6(int r, int pairs[3][2])
{
    pairs[0][0] = 5;
    pairs[0][1] = r;
    for (int k = 1; k <= 2; k++) {
        pairs[k][0] = (r + k) % 5;
        pairs[k][1] = (r - k + 5) % 5;
    }
}

static void add_match(MlsPlan *p, int home, int away, int round)
{
    p->m[p->matches++] = (MlsMatch){home, away, round};
    p->meet[home][away]++;
    p->meet[away][home]++;
    p->games[home]++;
    p->games[away]++;
    p->home[home]++;
    if (round + 1 > p->rounds) p->rounds = round + 1;
}

static int real_plan(MlsPlan *p, int turn)
{
    int club[MLS_MAX_GROUPS][MLS_DIVISION_CLUBS], in[MLS_MAX_GROUPS] = {0};
    for (int i = 0; i < p->n; i++) club[p->conf[i]][in[p->conf[i]]++] = i;
    int flip = turn & 1, rounds_inter[24], ni = 0;
    for (int r = 0; r < 34; r++)
        if (!season_mls_division_round(r)) rounds_inter[ni++] = r;
    /* The Division Series. */
    for (int layer = 0; layer < 2; layer++)
        for (int r = 0; r < 5; r++) {
            int pairs[3][2];
            circle6(r, pairs);
            for (int d = 0; d < MLS_MAX_GROUPS; d++)
                for (int k = 0; k < 3; k++) {
                    int a = club[d][pairs[k][0]], b = club[d][pairs[k][1]];
                    int a_home = ((r + k + d + flip + layer) & 1) == 0;
                    add_match(p, a_home ? a : b, a_home ? b : a, DIVISION_ROUNDS[layer * 5 + r]);
                }
        }
    /* The 24 rounds of the other divisions, turned by the season so the months differ. */
    int shift = (turn % 24 + 24) % 24, round = 0;
    int m0[3][2];
    circle6(0, m0);
    static const int CP[9][2] = {{0, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 1}, {4, 0}, {3, 0}, {2, 0}, {1, 0}};
    for (int f = 1; f <= 8; f++, round++) {
        int at = rounds_inter[(round + shift) % 24];
        for (int k = 0; k < 3; k++) {
            int pos[2] = {m0[k][0] < m0[k][1] ? m0[k][0] : m0[k][1], m0[k][0] < m0[k][1] ? m0[k][1] : m0[k][0]};
            /* the circle on 10: point 9 (infinity) is (0, place 0); points 0 to 8 are CP */
            int edge[5][2], ne = 0;
            edge[ne][0] = 9;
            edge[ne++][1] = f;
            for (int t = 1; t <= 4; t++) {
                edge[ne][0] = (f - t + 9) % 9;
                edge[ne++][1] = (f + t) % 9;
            }
            for (int e = 0; e < ne; e++) {
                int v[2][2];
                for (int x = 0; x < 2; x++) {
                    int c = edge[e][x];
                    v[x][0] = c == 9 ? 0 : CP[c][0];
                    v[x][1] = c == 9 ? 0 : CP[c][1];
                }
                int a = club[v[0][0]][pos[v[0][1]]], b = club[v[1][0]][pos[v[1][1]]];
                int ia = pos[v[0][1]], ib = pos[v[1][1]];
                int lo_a = v[0][0] < v[1][0];
                int lo_home = ((ia + ib + turn) & 1) == 0;
                add_match(p, lo_a == lo_home ? a : b, lo_a == lo_home ? b : a, at);
            }
        }
    }
    for (int m = 1; m <= 4; m++) {
        int mk[3][2];
        circle6(m, mk);
        for (int s = 1; s <= 4; s++, round++) {
            int at = rounds_inter[(round + shift) % 24];
            for (int k = 0; k < 3; k++) {
                int i = mk[k][0] < mk[k][1] ? mk[k][0] : mk[k][1], j = mk[k][0] < mk[k][1] ? mk[k][1] : mk[k][0];
                for (int d = 0; d < MLS_MAX_GROUPS; d++) {
                    int e = (d + s) % MLS_MAX_GROUPS, a = club[d][i], b = club[e][j];
                    int lo_a = d < e, lo_home = ((i + j + turn) & 1) == 0;
                    add_match(p, lo_a == lo_home ? a : b, lo_a == lo_home ? b : a, at);
                }
            }
        }
    }
    p->own = 2;
    p->other = 1;
    p->real = 1;
    for (int i = 0; i < p->n; i++)
        for (int j = 0; j < p->n; j++) p->first[i][j] = -1;
    return p->rounds;
}

int season_mls_plan(const MlsSchedule *s, int n, const int *conf, int turn, MlsPlan *p, char *why, int why_size)
{
    if (why_size > 0) why[0] = 0;
    if (!s || n < 2 || n > MLS_MAX_CLUBS) {
        snprintf(why, (size_t)why_size, "no schedule or %d clubs", n);
        return 0;
    }
    memset(p, 0, sizeof *p);
    p->n = n;
    int count[MLS_MAX_GROUPS], groups = groups_of(s);
    p->groups = groups;
    conferences(n, conf, groups, p->conf, count);
    if (s->divisions == MLS_MAX_GROUPS && n == MLS_MAX_GROUPS * MLS_DIVISION_CLUBS) {
        int ok = 1;
        for (int c = 0; c < groups; c++) ok &= count[c] == MLS_DIVISION_CLUBS;
        if (ok) return real_plan(p, turn);
    }
    int ord[MLS_MAX_CLUBS];
    int t = turn % n;
    if (t < 0) t += n;
    for (int k = 0; k < n; k++) ord[k] = (k + t) % n;
    /* The base meetings. With more clubs than the real season (a club count that is not the row's), the base can
     * pass the games: the meetings step down, the larger first, until every club fits. */
    int own = s->own, other = s->other;
    for (;;) {
        int worst = 0;
        for (int c = 0; c < groups; c++)
            if (count[c]) {
                int g = (count[c] - 1) * own + (n - count[c]) * other;
                if (g > worst) worst = g;
            }
        if (worst <= s->games || (own <= 1 && other <= 0)) break;
        if (other > 0 && (other >= own || own <= 1)) other--;
        else own--;
    }
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (i != j) {
                p->meet[i][j] = p->conf[i] == p->conf[j] ? own : other;
                p->games[i] += p->meet[i][j];
            }
    int most = own > other ? own : other;
    fill(p, ord, s->own_to, SAME, 1, own + 1);
    fill(p, ord, s->games, OTHER, s->unit, other + s->unit);
    fill(p, ord, s->games, ANY, 1, most + 2);
    switch_short(p, ord, s->games, own, other, most + 2);
    p->own = own;
    p->other = other;
    orient(p, ord);
    /* One meeting a pair of a conference is the least (the sprint season of 2027): a conference of more clubs than the
     * real one then plays as many games as its round robin has. */
    int least = 0;
    for (int c = 0; c < groups && own <= 1 && other <= 0; c++)
        if (count[c] - 1 > least) least = count[c] - 1;
    for (int i = 0; i < n; i++)
        if (p->games[i] > s->games && p->games[i] > least) {
            snprintf(why, (size_t)why_size, "club %d has %d games of %d", i, p->games[i], s->games);
            return 0;
        }
    /* The matches: each pair's meetings in layers (every pair's first meeting, then the second, ...), a layer in
     * the order of the circle method on the turned clubs, so the first layer of a full league is a round robin. */
    int even = n + (n & 1), max_meet = 0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (p->meet[i][j] > max_meet) max_meet = p->meet[i][j];
    int last_round[MLS_MAX_CLUBS][MLS_MAX_CLUBS], last_home[MLS_MAX_CLUBS][MLS_MAX_CLUBS];
    memset(last_round, -1, sizeof last_round);
    memset(last_home, -1, sizeof last_home);
    static unsigned char busy[MLS_MAX_ROUNDS][MLS_MAX_CLUBS];
    memset(busy, 0, sizeof busy);
    int rounds = 0;
    for (int layer = 0; layer < max_meet; layer++)
        for (int r = 0; r < even - 1; r++)
            for (int k = 0; k < even / 2; k++) {
                int a = k == 0 ? even - 1 : (r + k) % (even - 1), b = k == 0 ? r : (r - k + even - 1) % (even - 1);
                if (a >= n || b >= n) continue;
                int i = ord[a], j = ord[b];
                if (p->meet[i][j] <= layer) continue;
                if (p->matches >= MLS_MAX_MATCHES) {
                    snprintf(why, (size_t)why_size, "more than %d matches", MLS_MAX_MATCHES);
                    return 0;
                }
                int home = last_home[i][j] >= 0 ? (last_home[i][j] == i ? j : i) : p->first[i][j];
                int away = home == i ? j : i;
                int round = last_round[i][j] + 1;
                while (round < MLS_MAX_ROUNDS && (busy[round][i] || busy[round][j])) round++;
                if (round >= MLS_MAX_ROUNDS) {
                    snprintf(why, (size_t)why_size, "more than %d rounds", MLS_MAX_ROUNDS);
                    return 0;
                }
                busy[round][i] = busy[round][j] = 1;
                last_round[i][j] = last_round[j][i] = round;
                last_home[i][j] = last_home[j][i] = home;
                p->home[home]++;
                p->m[p->matches++] = (MlsMatch){home, away, round};
                if (round + 1 > rounds) rounds = round + 1;
            }
    p->rounds = rounds;
    return rounds;
}
