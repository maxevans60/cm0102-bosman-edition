/* The part of the cup rule kind that does not touch the game's memory (season_cups.h). */
#include "season_cups.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

const SeasonCupRow *season_cups_row(const char *file, int season)
{
    const SeasonCupRow *best = NULL;
    for (int i = 0; i < season_cup_row_count; i++) {
        const SeasonCupRow *r = &season_cup_rows[i];
        if (!strcmp(r->file, file) && r->season <= season && (!best || r->season > best->season)) best = r;
    }
    return best;
}

/* The days to a second leg when a single-match round becomes a two-leg round (the original's two-leg rounds use
 * 7 and 14: SpaCup 0x84d220, BelFaCup 0x41d310). */
#define SECOND_LEG_DAYS 7
/* The days to a replay when a round that had none gets one (the FA Cup rounds use 10, EngFaCup 0x56f320). */
#define REPLAY_DAYS 10

int season_cups_apply(char type, SeasonCupRound *r)
{
    SeasonCupRound was = *r;
    uint16_t keep = (uint16_t)(r->first & ~CUP_RULE_BITS);
    switch (type) {
    case 'E':                                   /* single match, extra time and penalties on the day */
        r->first = (uint16_t)(keep | CUP_EXTRA_TIME | CUP_PENALTIES);
        r->replays = 0;
        r->legs = 1;
        break;
    case 'P':                                   /* single match, penalties after 90 minutes */
        r->first = (uint16_t)(keep | CUP_PENALTIES);
        r->replays = 0;
        r->legs = 1;
        break;
    case 'R':                                   /* single match, one replay with extra time and penalties */
    case 'S':                                   /* the same, a level replay goes straight to penalties */
        r->first = keep;
        r->deciding = type == 'S' ? CUP_PENALTIES : CUP_EXTRA_TIME | CUP_PENALTIES;
        if (r->replays == 0) r->days = REPLAY_DAYS;
        r->replays = 1;
        r->legs = 1;
        break;
    case 'L':                                   /* two legs, away goals count */
    case 'N':                                   /* two legs, no away goals rule */
    case 'Q':                                   /* the same, penalties after the second leg, no extra time */
    case 'H':                                   /* two legs, away goals count only after extra time */
        r->first = (uint16_t)(keep | (type == 'H' ? CUP_AWAY_AFTER_ET : 0));
        r->deciding = (uint16_t)(type == 'Q' ? CUP_PENALTIES | CUP_NO_AWAY_GOALS :
                                 CUP_EXTRA_TIME | CUP_PENALTIES |
                                 (type == 'N' ? CUP_NO_AWAY_GOALS : type == 'H' ? CUP_AWAY_AFTER_ET : 0));
        r->replays = 0;
        if (r->legs != 2) r->days = SECOND_LEG_DAYS;
        r->legs = 2;
        break;
    default:
        return 0;
    }
    return was.first != r->first || was.deciding != r->deciding || was.replays != r->replays || was.legs != r->legs ||
           was.days != r->days;
}

/* ---- The cup engine by season (0.7.4 slice 5): the part that reads no game memory ---- */

int season_cup_engine_row(const SeasonCupRow *row) { return row && row->entry[0] > 0; }

int season_cup_engine_check(const int16_t *entry, int rounds)
{
    if (!entry || rounds < 2 || rounds > SEASON_CUP_ENGINE_MAX || entry[0] < 2) return 0;
    for (int r = 0; r < rounds; r++) {
        int teams = season_cup_engine_teams(entry, rounds, r);
        if (teams < 2 || teams % 2) return 0;
        /* A bye needs a round after the next (0x518fb5), and no bye comes into a round that gives byes itself. */
        if (entry[r] < 0 && (r == 0 || r > rounds - 2 || entry[r - 1] < 0)) return 0;
    }
    return season_cup_engine_teams(entry, rounds, rounds - 1) == 2;
}

int season_cup_engine_teams(const int16_t *entry, int rounds, int r)
{
    int carry = 0, byes = 0, teams = 0;
    for (int k = 0; k <= r && k < rounds; k++) {
        teams = carry + byes + entry[k];
        byes = entry[k] < 0 ? -entry[k] : 0;
        carry = teams / 2;
    }
    return teams;
}

int season_cup_engine_who(const char *who, int *n, int *level, int *plus)
{
    int words = 0;
    for (const char *p = who; p && *p;) {
        char *end;
        if (words >= SEASON_CUP_WHO_MAX || (words && plus[words - 1])) return 0;
        long count = strtol(p, &end, 10);
        if (end == p || *end != '@' || count < 1 || count > 512) return 0;
        p = end + 1;
        long at = strtol(p, &end, 10);
        if (end == p || at < 1 || at > 20) return 0;
        n[words] = (int)count;
        level[words] = (int)at;
        plus[words] = *end == '+';
        p = end + plus[words];
        words++;
        if (*p == ' ') p++;
        else if (*p) return 0;
    }
    return words;
}

int season_cup_engine_clubs(const int16_t *entry, int rounds)
{
    int n = 0;
    for (int r = 0; r < rounds && r < SEASON_CUP_ENGINE_MAX; r++) n += entry[r] > 0 ? entry[r] : 0;
    return n;
}

int season_cup_engine_fit(const int16_t *entry, int rounds, int have, int16_t *out)
{
    if (!season_cup_engine_check(entry, rounds)) return 0;
    for (int r = 0; r < rounds; r++) out[r] = entry[r];
    int n = season_cup_engine_clubs(out, rounds);
    if (n > have && season_cup_engine_shrink(out, rounds, n - have)) return 0;
    n = season_cup_engine_clubs(out, rounds);
    return n <= have && season_cup_engine_check(out, rounds) ? n : 0;
}

int season_cup_engine_shrink(int16_t *entry, int rounds, int fewer)
{
    /* Two fewer new clubs in round r is one winner fewer in round r + 1, which one more new club of round r + 1
     * fills: one club fewer, and the rounds after r keep their size. Round r keeps 2 clubs or more. */
    for (int r = 0; r + 1 < rounds && fewer > 0; r++)
        while (fewer > 0 && entry[r] >= 2 && season_cup_engine_teams(entry, rounds, r) - 2 >= 2) {
            entry[r] = (int16_t)(entry[r] - 2);
            /* A round of byes after it keeps its ties: one bye fewer, and the round that the bye led to takes one more
             * new club. */
            if (entry[r + 1] < 0 && r + 2 < rounds) entry[r + 2] = (int16_t)(entry[r + 2] + 1);
            entry[r + 1] = (int16_t)(entry[r + 1] + 1);
            fewer--;
        }
    return fewer;
}

int season_cup_engine_source(int rounds, int class_rounds, int r)
{
    int k = r - (rounds - class_rounds);
    return k < 0 ? 0 : k >= class_rounds ? class_rounds - 1 : k;
}

int season_cup_engine_code(int rounds, int r)
{
    int from_final = rounds - 1 - r;
    if (from_final == 0) return 150;
    if (from_final == 1) return 130;
    if (from_final == 2) return 120;
    return 10 * (r + 1);
}

static int leap_year(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int season_cup_day_serial(int year, int day)
{
    int n = day;
    for (int y = 2000; y < year; y++) n += 365 + leap_year(y);
    for (int y = year; y < 2000; y++) n -= 365 + leap_year(y);
    return n;
}

void season_cup_day_split(int serial, int *year, int *day)
{
    int y = 2000;
    while (serial < 0) serial += 365 + leap_year(--y);
    while (serial >= 365 + leap_year(y)) serial -= 365 + leap_year(y++);
    *year = y;
    *day = serial;
}

#define WEEK 7
#define KEEP_LAST 3             /* the quarter-finals, semi-finals and final keep the class's dates */

/* The plan of season_cup_engine_when; front: every extra round goes before the class's first round (0.7.4 slice 23). */
static int plan_when(const SeasonCupWhen *tmpl, int class_rounds, int rounds, const int *span, SeasonCupWhen *out,
                     int front)
{
    if (class_rounds < 1 || class_rounds > SEASON_CUP_ENGINE_MAX || rounds < 1 || rounds > SEASON_CUP_ENGINE_MAX)
        return 0;
    /* The class round whose dates each engine round takes, or -1 for an extra round (0.7.4 slice 23). */
    int src[SEASON_CUP_ENGINE_MAX];
    if (rounds <= class_rounds) {
        for (int r = 0; r < rounds; r++) {
            src[r] = season_cup_engine_source(rounds, class_rounds, r);
            out[r] = tmpl[src[r]];
        }
    } else {
        /* The class's first matches in order, then each extra round into the largest gap that may take one: a gap
         * whose earlier round is before the last three (the gap into the quarter-finals counts, so the quarter-finals,
         * semi-finals and final keep their dates). */
        int match[SEASON_CUP_ENGINE_MAX], from[SEASON_CUP_ENGINE_MAX], n = class_rounds;
        for (int r = 0; r < n; r++) match[r] = tmpl[r].match, from[r] = r;
        while (n < rounds) {
            int best = -1, gap = 0, keep = n < KEEP_LAST ? n : KEEP_LAST;
            for (int r = 0; r + 1 <= n - keep; r++)
                if (match[r + 1] - match[r] > gap) gap = match[r + 1] - match[r], best = r;
            int weeks = best < 0 || front ? 0 : gap / (2 * WEEK);   /* the middle of the gap, in whole weeks */
            if (weeks < 1) {
                /* No gap takes one (0.7.4 slice 23: the Emperor's Cup plays its class rounds a week apart or less,
                 * from 29 November, JapEmpCup::create_round_table 0x661ff0): the extra round goes a week before the
                 * first round, drawn on the class's first draw day, so no draw comes before the class's own first. */
                for (int r = n; r > 0; r--) match[r] = match[r - 1], from[r] = from[r - 1];
                match[0] = match[1] - WEEK;
                from[0] = -2;
                n++;
                continue;
            }
            for (int r = n; r > best + 1; r--) match[r] = match[r - 1], from[r] = from[r - 1];
            match[best + 1] = match[best] + weeks * WEEK;
            from[best + 1] = -1;                /* an extra round: no class date of its own */
            n++;
        }
        for (int r = 0; r < rounds; r++) {
            src[r] = from[r] >= 0 ? from[r] : -1;
            if (from[r] >= 0) {
                out[r] = tmpl[from[r]];
            } else if (from[r] == -2) {
                out[r].match = match[r];            /* a round before the class's first: its first draw day */
                out[r].draw = tmpl[0].draw;
            } else {
                /* The class's first round gives the days from the draw to the match. */
                out[r].match = match[r];
                out[r].draw = match[r] - (tmpl[0].match - tmpl[0].draw);
            }
        }
    }
    for (int r = 0; r < rounds; r++) {
        out[r].last = out[r].match + (span ? span[r] : 0);
        if (r > 0 && out[r].draw <= out[r - 1].last) out[r].draw = out[r - 1].last + 1;
        if (out[r].draw > out[r].match) return 0;
        /* Two rounds that keep two rounds of the class in a row keep the class's own gap: JapEmpCup::create_round_table
         * 0x661ff0 sets round 4 on 20 December, its quarter-finals on 23 December, its semi-finals on day 0x1b of
         * December (push 0x1b, 0xb at 0x6623bc) and its final on day 2 of January of the next year (push 2 at 0x66245f,
         * month 0 at 0x66245e, the next year 1 at 0x66245c), three, four and six days apart, which a week's gap refused, so no engine row of the Emperor's Cup was applied (0.7.4
         * slice 23). Any other pair needs a week. */
        int least = r > 0 && src[r] >= 0 && src[r - 1] >= 0 && src[r] == src[r - 1] + 1 ? 1 : WEEK;
        if (r > 0 && (out[r].match - out[r - 1].match < least || out[r - 1].last >= out[r].match)) return 0;
    }
    return 1;
}

int season_cup_engine_when(const SeasonCupWhen *tmpl, int class_rounds, int rounds, const int *span,
                           SeasonCupWhen *out)
{
    /* Extra rounds in the gaps between the class's rounds; when that does not fit (a gap of a week or two after a
     * two-leg round: the Greek Cup of nine rounds on GreCup's five, create_schedule 0x5e8bf0, whose second legs come a
     * week after the first), every extra round before the class's first round instead (0.7.4 slice 23). A row that
     * fitted before keeps its dates. */
    return plan_when(tmpl, class_rounds, rounds, span, out, 0) || plan_when(tmpl, class_rounds, rounds, span, out, 1);
}

/* ---- Phases (0.7.4 slice 23): an engine row with group stages ---- */

/* Group sizes and match days (slice 21c; in season_cups.c since 0.7.4 slice 23). */
int season_cup_group_sizes(int clubs, int groups, int *sizes)
{
    if (groups < 1 || clubs < 2 * groups || clubs > 10 * groups) return 0;
    for (int g = 0; g < groups; g++) sizes[g] = clubs / groups + (g < clubs % groups ? 1 : 0);
    return 1;
}

int season_cup_group_days(int clubs, int meetings)
{
    return (clubs % 2 ? clubs : clubs - 1) * meetings;
}

int season_cup_guest_matches(int guests, int8_t *home, int8_t *away, int *days)
{
    if (guests == 1) {
        static const int8_t day[6][2] = {{0, 3}, {1, 2}, {1, 3}, {2, 0}, {2, 3}, {0, 1}};
        for (int i = 0; i < 6; i++) home[i] = day[i][0], away[i] = day[i][1];
        *days = 3;
        return 6;
    }
    if (guests != 2) return 0;
    for (int d = 0; d < 4; d++)
        for (int i = 0; i < 4; i++) home[4 * d + i] = (int8_t)i, away[4 * d + i] = (int8_t)(4 + (i + d) % 4);
    *days = 4;
    return 16;
}

int season_cup_league_can(int clubs, int matches)
{
    return matches == SEASON_CUP_LEAGUE_MATCHES && clubs >= 12 && clubs <= SEASON_CUP_LEAGUE_CLUBS && clubs % 2 == 0;
}

int season_cup_league_pots(int clubs, int pots)
{
    return (pots == 3 || pots == 4) && clubs >= 12 && clubs % (pots == 3 ? 6 : 4) == 0;
}

int season_cup_league_draw(int clubs, int pots, int (*random_below)(int), int16_t *home, int16_t *away)
{
    if (!season_cup_league_can(clubs, SEASON_CUP_LEAGUE_MATCHES) || pots < 3 || pots > 4) return 0;
    int n = 0;
    if (!season_cup_league_pots(clubs, pots)) {     /* two halves by chance, one moved on by a place a day */
        int all[SEASON_CUP_LEAGUE_CLUBS], m = clubs / 2, guests = clubs / pots;
        for (int i = 0; i < clubs; i++) all[i] = i;
        for (int i = clubs - guests - 1; i > 0; i--) {      /* the guests stay the last of the second half */
            int j = random_below(i + 1), t = all[i];
            all[i] = all[j], all[j] = t;
        }
        for (int d = 0; d < SEASON_CUP_LEAGUE_MATCHES; d++)
            for (int i = 0; i < m; i++, n++) {
                int x = all[i], y = all[m + (i + d) % m], turn = d % 2 && y < clubs - guests;
                home[n] = (int16_t)(turn ? y : x);
                away[n] = (int16_t)(turn ? x : y);
            }
        return n;
    }
    int p = clubs / pots, order[4][SEASON_CUP_LEAGUE_CLUBS / 3];
    for (int k = 0; k < pots; k++) {
        for (int i = 0; i < p; i++) order[k][i] = k * p + i;
        for (int i = p - 1; i > 0; i--) {
            int j = random_below(i + 1), t = order[k][i];
            order[k][i] = order[k][j], order[k][j] = t;
        }
    }
#define MATCH(h, a) (home[n] = (int16_t)(h), away[n++] = (int16_t)(a))
    if (pots == 4) {
        /* Two rounds of three days; a day pairs the pots two and two. The second round moves one pot on by a place and
         * turns the home side round, so each club has one home match of its two against a pot, but the last pot none. */
        static const int8_t pair[3][4] = {{0, 1, 2, 3}, {0, 2, 1, 3}, {1, 2, 0, 3}};
        for (int d = 0; d < SEASON_CUP_LEAGUE_MATCHES; d++)
            for (int k = 0; k < 4; k += 2) {
                const int *a = order[pair[d % 3][k]], *b = order[pair[d % 3][k + 1]];
                int turn = d >= 3 && pair[d % 3][k + 1] != 3;
                for (int i = 0; i < p; i++) {
                    int x = a[i], y = b[(i + d / 3) % p];
                    MATCH(turn ? y : x, turn ? x : y);
                }
            }
        return n;
    }
    /* Three pots A, B, C, each in two halves of q clubs. On a day one half of A plays one half of B, the other half of A a
     * half of C, and the other half of B the other half of C. The halves of the six days below give each club three days
     * against each other pot, and two halves meet at most twice, each time moved on by a place, so every opponent is new
     * (q is 2 or more). turn: the home side of A against B, so that each club has one or two home matches of the three. */
    static const int8_t half[SEASON_CUP_LEAGUE_MATCHES][4] = {   /* A against B, B against A, C against A, turn */
        {0, 0, 0, 0}, {0, 0, 1, 1}, {0, 1, 0, 0}, {1, 0, 1, 1}, {1, 1, 0, 0}, {1, 1, 1, 1}};
    int q = p / 2, used[3][2][2] = {{{0}}};
    for (int d = 0; d < SEASON_CUP_LEAGUE_MATCHES; d++) {
        int i = half[d][0], j = half[d][1], k = half[d][2];
        int ab = used[0][i][j]++, ac = used[1][1 - i][k]++, bc = used[2][1 - j][1 - k]++;
        for (int t = 0; t < q; t++) {
            int a = order[0][i * q + t], b = order[1][j * q + (t + ab) % q];
            MATCH(half[d][3] ? b : a, half[d][3] ? a : b);
            MATCH(order[0][(1 - i) * q + t], order[2][k * q + (t + ac) % q]);
            MATCH(order[1][(1 - j) * q + t], order[2][(1 - k) * q + (t + bc) % q]);
        }
    }
#undef MATCH
    return n;
}

int season_cup_engine_groups_row(const SeasonCupRow *row)
{
    return season_cup_engine_row(row) && row->types && strchr(row->types, 'G') != NULL;
}

int season_cup_spec_north(const SeasonCupGroupSpec *g, int clubs)
{
    int rest = clubs - g->north;
    return g->north && season_cup_league_pots(g->north, g->pots) && season_cup_league_pots(rest, g->pots) &&
           season_cup_league_can(g->north, g->league) && season_cup_league_can(rest, g->league) ? g->north : 0;
}

int season_cup_spec_sizes(const SeasonCupGroupSpec *g, int clubs, int *sizes)
{
    if (g->league) {
        if (g->groups != 1 || g->meetings != 1 || g->next || g->pots < 3 || g->pots > 4 || !season_cup_league_can(clubs, g->league)) return 0;
        sizes[0] = clubs;
        return 1;
    }
    if (g->title) {
        if (g->groups != 1 || g->meetings != 1 || g->next || g->up || clubs < 2 || clubs > SEASON_CUP_GROUP_DAYS) return 0;
        sizes[0] = clubs;
        return 1;
    }
    if (!g->up) return season_cup_group_sizes(clubs, g->groups, sizes);
    return g->up < g->groups && g->lp > 0 && g->uc < clubs && season_cup_group_sizes(g->uc, g->up, sizes) &&
           season_cup_group_sizes(clubs - g->uc, g->groups - g->up, sizes + g->up);
}

/* 0.8.3 (issue 184, X29). The rounds in the order the game plays them, one after the other (a phase is built when the one
 * before it is complete): upper quarter-finals, lower quarter-finals stage 1 and 2, upper semi-finals, lower semi-finals
 * stage 1 and 2, upper final, the lower final (2022/23: in two stages, its winner against the upper final's loser), the
 * superfinal. Hosts: the upper quarter-final's group runner-up at home first (the 2023/24 draw rules), the regions path
 * winners at home to the group 3rds; form 3 (2026/27) adds the club with fewer group points at home first in the upper
 * semi-finals and final, and in the second stages of the lower rounds a club from outside the Premier League at home, of
 * two Premier League clubs the club out of the upper bracket. The other rounds are drawn. */
int season_cup_bracket(int de, SeasonCupBracket *out)
{
    static const SeasonCupBracket base[] = {
        {'g', 'g', 1, 0, 'a'},      /* 0 upper quarter-finals: the 2nds at home first to the 1sts of other groups */
        {'p', 'g', 0, 2, 'a'},      /* 1 lower quarter-finals stage 1: the regions path winners at home to the 3rds */
        {'w', 'l', 1, 0, 'd'},      /* 2 lower quarter-finals stage 2: the winners of 1 against the losers of 0 */
        {'w', 0, 0, 0, 'd'},        /* 3 upper semi-finals */
        {'w', 0, 2, 0, 'd'},        /* 4 lower semi-finals stage 1 */
        {'w', 'l', 4, 3, 'd'},      /* 5 lower semi-finals stage 2 */
        {'w', 0, 3, 0, 'd'},        /* 6 upper final */
        {'w', 0, 5, 0, 'd'},        /* 7 lower final (2022/23: its stage 1) */
    };
    if (de < 1 || de > 3) return 0;
    int n = 0;
    for (int i = 0; i < 8; i++) out[n++] = base[i];
    if (de == 1) out[n++] = (SeasonCupBracket){'w', 'l', 7, 6, 'd'};   /* 8 lower final stage 2: v the upper final's loser */
    out[n] = (SeasonCupBracket){'w', 'w', 6, (int8_t)(n - 1), 'd'};      /* the superfinal: v the lower final's winner */
    n++;
    if (de == 3) out[2].host = out[5].host = 'o', out[3].host = out[6].host = 'p';
    return n;
}

int season_cup_bracket_clubs(int de, int b, int groups)
{
    SeasonCupBracket br[SEASON_CUP_BRACKET_MAX];
    int m = season_cup_bracket(de, br);
    if (b < 0 || b >= m || groups < 1) return 0;
    int n = 0;
    for (int s = 0; s < 2; s++) {
        char k = s ? br[b].b : br[b].a;
        int from = s ? br[b].b_from : br[b].a_from;
        if (k == 'g' || k == 'p') n += groups;
        else if (k == 'w' || k == 'l') {
            if (from < 0 || from >= b) return 0;
            n += season_cup_bracket_clubs(de, from, groups) / 2;
        } else if (k) return 0;
    }
    return n >= 2 && n % 2 == 0 ? n : 0;
}

/* The bracket phases after the G at word w - 1 (spec g) from out[n] on: returns their count, or 0. */
static int bracket_phases(const SeasonCupRow *row, const SeasonCupGroupSpec *g, int w, int passed, SeasonCupPhase *out,
                          int n, int *ko)
{
    SeasonCupBracket br[SEASON_CUP_BRACKET_MAX];
    int m = season_cup_bracket(g->de, br);
    if (!m || !g->pass || g->groups != 4 || g->per != 3 || g->next || g->up || g->league || g->title || g->low ||
        g->pair || passed != g->groups || row->rounds - w != m || n + m > SEASON_CUP_PHASE_MAX)
        return 0;
    for (int b = 0; b < m; b++, w++) {
        int clubs = season_cup_bracket_clubs(g->de, b, g->groups);
        if (!clubs || row->types[w] == 'G' || row->entry[w] != 0) return 0;
        SeasonCupPhase *p = &out[n + b];
        memset(p, 0, sizeof *p);
        p->kind = 'K';
        p->word = (int8_t)w;
        p->rounds = 1;
        p->ko_first = (int8_t)(*ko)++;
        p->clubs = (int16_t)clubs;
        p->out = (int16_t)(clubs / 2);
        p->passed = (int16_t)(br[b].a == 'p' || br[b].b == 'p' ? passed : 0);
        p->stages = 1;
        p->bracket = (int8_t)(b + 1);
    }
    return br[m - 1].b && season_cup_bracket_clubs(g->de, m - 1, g->groups) == 2 ? m : 0;
}

int season_cup_phases(const SeasonCupRow *row, SeasonCupPhase *out)
{
    if (!season_cup_engine_row(row) || !row->types) return 0;
    int words = row->rounds;
    if (words < (row->groups[0].title ? 1 : 2) || words > SEASON_CUP_ENGINE_MAX || (int)strlen(row->types) != words) return 0;
    int n = 0, w = 0, ko = 0, spec = 0, carry = 0, passed = 0, after_groups = 0;
    while (w < words) {
        if (n >= SEASON_CUP_PHASE_MAX) return 0;
        SeasonCupPhase *p = &out[n];
        memset(p, 0, sizeof *p);
        p->word = (int8_t)w;
        if (row->types[w] == 'G') {
            if (spec >= SEASON_CUP_GROUP_MAX || (w < words - 1 && row->types[w + 1] == 'G')) return 0;
            const SeasonCupGroupSpec *g = &row->groups[spec];
            if ((w == words - 1) != (g->title != 0) || ((g->low || g->pair) && w > 0)) return 0;
            int clubs = (g->pass ? 0 : carry) + row->entry[w], sizes[SEASON_CUP_GROUPS_MAX];
            if (g->groups < 1 || g->groups > SEASON_CUP_GROUPS_MAX || g->meetings < 1 || g->meetings > 2 || g->per < 1 || g->next < 0 ||
                g->next > g->groups || row->entry[w] < 0)
                return 0;
            if (!season_cup_spec_sizes(g, clubs, sizes)) return 0;
            int least = sizes[g->groups - 1], days = g->league ? g->league : season_cup_group_days(sizes[0], g->meetings);
            if (g->up) {
                int lower = season_cup_group_days(sizes[g->up], g->meetings);
                if (g->per > sizes[g->up - 1] || g->lp + (g->next > 0) > least || g->next > g->groups - g->up) return 0;
                if (lower > days) days = lower;
            } else if (g->per + (g->next > 0) > least)
                return 0;
            if (days > (g->title ? SEASON_CUP_GROUP_DAYS : 10)) return 0;
            p->kind = 'G';
            p->rounds = 1;
            p->spec = (int8_t)spec++;
            p->clubs = (int16_t)clubs;
            p->out = (int16_t)(g->up ? g->up * g->per + (g->groups - g->up) * g->lp + g->next : g->groups * g->per + g->next);
            p->list_new = row->entry[w];
            p->stages = g->groups;
            p->days = (int8_t)days;
            passed = g->pass ? carry : 0;
            carry = p->out;
            after_groups = 1;
            w++;
            if (g->de) {
                int m = bracket_phases(row, g, w, passed, out, n + 1, &ko);
                if (!m) return 0;
                n += 1 + m;
                w = words;
                carry = 1;
                continue;
            }
        } else {
            int first = w, pool = 0;
            p->kind = 'K';
            p->ko_first = (int8_t)ko;
            /* Byes of winners (entry below 0) in a plain knockout only, not in a row with groups. */
            if (!strchr(row->types, 'G')) {
                if (!season_cup_engine_check(row->entry, words)) return 0;
                p->rounds = (int8_t)words;
                p->clubs = (int16_t)season_cup_engine_teams(row->entry, words, 0);
                p->list_new = (int16_t)season_cup_engine_clubs(row->entry, words);
                p->out = 1;
                p->stages = 1;
                for (int i = 0; i < SEASON_CUP_GROUP_MAX; i++)
                    if (row->groups[i].groups) return 0;    /* a spec with no G */
                return 1;
            }
            for (; w < words && row->types[w] != 'G'; w++, ko++) {
                if (row->entry[w] < 0) return 0;
                /* After a G the first round holds its pool's clubs alone, not the qualifiers as winners. */
                int teams = w == first && after_groups ? row->entry[w] : carry + row->entry[w];
                if (after_groups) pool += row->entry[w];
                else p->list_new = (int16_t)(p->list_new + row->entry[w]);
                if (w == first) p->clubs = (int16_t)teams;
                if (teams < 2 || teams % 2) return 0;
                carry = teams / 2;
            }
            p->rounds = (int8_t)(w - first);
            p->out = (int16_t)carry;
            p->stages = 1;
            if (after_groups) {
                /* The pool: the qualifiers of the G before, the passed winners and the byes of the entrant list. */
                int byes = pool - out[n - 1].out - passed;
                if (byes < 0) return 0;
                p->passed = (int16_t)passed;
                p->list_new = (int16_t)byes;
            }
            passed = 0;
        }
        n++;
    }
    if (carry != 1 || (out[n - 1].kind != 'K' && !row->groups[out[n - 1].spec].title)) return 0;
    int stages = 0;
    for (int i = 0; i < n; i++) stages += out[i].stages;
    if (stages > SEASON_CUP_STAGE_MAX) return 0;    /* the stage array of the engine (season_cup_engine.h) */
    for (int i = spec; i < SEASON_CUP_GROUP_MAX; i++)
        if (row->groups[i].groups) return 0;            /* a spec with no G */
    return n;
}

int season_cup_engine_ko_rounds(const SeasonCupRow *row)
{
    int n = 0;
    for (int w = 0; row && row->types && w < row->rounds && row->types[w]; w++) n += row->types[w] != 'G';
    return n;
}

int season_cup_engine_group_count(const SeasonCupRow *row)
{
    int n = 0, spec = 0;
    for (int w = 0; row && row->types && w < row->rounds && row->types[w]; w++)
        if (row->types[w] == 'G' && spec < SEASON_CUP_GROUP_MAX) n += row->groups[spec++].groups;
    return n;
}

int season_cup_engine_entrants(const SeasonCupRow *row)
{
    SeasonCupPhase ph[SEASON_CUP_PHASE_MAX];
    int n = season_cup_phases(row, ph), clubs = 0;
    for (int i = 0; i < n; i++) clubs += ph[i].list_new;
    return clubs;
}

void season_cup_day_date(int serial, int year, int *day, int *month, int *years)
{
    static const int len[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int y = 0, d = 0, m = 0;
    season_cup_day_split(serial, &y, &d);
    while (m < 11 && d >= len[m] + (m == 1 && leap_year(y))) {
        d -= len[m] + (m == 1 && leap_year(y));
        m++;
    }
    *day = d + 1;
    *month = m;
    *years = y - year;
}

int season_cup_row_dates(const SeasonCupRow *row, int year, const SeasonCupWhen *final, SeasonCupWhen *out, int *span)
{
    static const int before[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    if (!row || !row->dates) return 0;
    int n = 0, last_month = 0, add = *row->dates == '+', last = -1;
    for (const char *p = row->dates + add; *p; n++) {
        if (n >= SEASON_CUP_ENGINE_MAX) return 0;
        int d = 0, m = 0, s = 0, at = 0;
        if (*p == '.' && (!p[1] || p[1] == ' ')) {
            if (p[1]) return 0;                         /* the final alone */
            out[n] = *final;
            p++;
        } else {
            if (sscanf(p, "%d/%d%n", &d, &m, &at) != 2 || d < 1 || d > 31 || m < 1 || m > 12) return 0;
            p += at;
            if (*p == ':') {
                if (sscanf(p, ":%d%n", &s, &at) != 1 || s < 1 || s > 60) return 0;
                p += at;
            }
            if (*p && *p != ' ') return 0;
            if (m < last_month) add++;
            last_month = m;
            int y0 = row->season + add, y = year + add, day0 = before[m - 1] + d - 1 + (m > 2 && leap_year(y0)),
                day = before[m - 1] + d - 1 + (m > 2 && leap_year(y));
            int base = season_cup_day_serial(y0, day0), serial = season_cup_day_serial(y, day);
            int off = ((base - serial) % 7 + 7) % 7;
            out[n].match = serial + (off > 3 ? off - 7 : off);
            out[n].last = out[n].match + s;
            out[n].draw = out[n].match - 10;
        }
        if (last >= 0 && out[n].draw < last) out[n].draw = last;
        if (out[n].match <= last || out[n].draw > out[n].match) return 0;
        span[n] = s;
        last = out[n].last;
        if (*p == ' ') p++;
    }
    return n;
}

int season_cup_phase_when(const SeasonCupWhen *tmpl, int class_rounds, const SeasonCupRow *row, int year, int *span,
                          SeasonCupWhen *ko, int day[][SEASON_CUP_GROUP_DAYS])
{
    SeasonCupPhase ph[SEASON_CUP_PHASE_MAX];
    int n = season_cup_phases(row, ph), v = 0, k = 0;
    if (!n) return 0;
    /* The virtual rounds: each knockout round, and each match day of a group stage. season_cup_engine_when plans at
     * most SEASON_CUP_ENGINE_MAX rounds. */
    int vspan[SEASON_CUP_ENGINE_MAX];
    SeasonCupWhen vw[SEASON_CUP_ENGINE_MAX];
    for (int i = 0; i < n; i++) {
        int count = ph[i].kind == 'G' ? ph[i].days : ph[i].rounds;
        if (v + count > SEASON_CUP_ENGINE_MAX) return 0;
        for (int d = 0; d < count; d++) vspan[v++] = ph[i].kind == 'G' || !span ? 0 : span[k++];
    }
    if (row->dates) {
        if (season_cup_row_dates(row, year, &tmpl[class_rounds - 1], vw, vspan) != v) return 0;
        v = 0, k = 0;
        for (int i = 0; i < n; i++)
            for (int d = 0; d < (ph[i].kind == 'G' ? ph[i].days : ph[i].rounds); d++, v++)
                if (ph[i].kind != 'G' && span) span[k++] = vspan[v];
    } else if (!season_cup_engine_when(tmpl, class_rounds, v, vspan, vw)) return 0;
    v = 0, k = 0;
    for (int i = 0; i < n; i++) {
        if (ph[i].kind == 'G')
            for (int d = 0; d < ph[i].days; d++) day[ph[i].word][d] = vw[v++].match;
        else
            for (int r = 0; r < ph[i].rounds; r++) ko[k++] = vw[v++];
    }
    return 1;
}
