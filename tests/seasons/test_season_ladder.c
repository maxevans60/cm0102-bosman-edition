/* Test of the play-off ladder's plan and rows (0.7.4 slice 2, src/recomp_rt/win/season_ladder_plan.c and
 * season_ladder_table.c).
 *
 * Usage: season_ladder_test <rules.tsv made by tools/seasons/make_rules.py>
 * The plan of 2 to 8 clubs: every club enters once, round 0 pairs seed i with seed k - 1 - i, and with no upset the
 * semi-finals are seed 1 v seed 4 and seed 2 v seed 3 and the final seed 1 v seed 2 (the bracket of the EFL
 * Championship from 2026/27: 3rd v the winner of 6th v 7th, 4th v the winner of 5th v 8th). The rows: each is a valid
 * form, and each covers exactly the seasons of its rules rows whose texts it names (P01: eng_first from 2026/27 on,
 * P09: ita_ser_b 2004/05 to 2012/13). */
#include "season_ladder.h"
#include "season_rules.h"
#include "season_tie_rules.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

/* Plays the plan with no upset (the higher seed wins each tie) and checks each round's seeds. */
static void play(int n)
{
    SeasonLadderPlan p;
    int rounds = season_ladder_plan(n, &p);
    CHECK(rounds >= 1 && rounds <= 3, "n %d: %d rounds", n, rounds);
    int seen[SEASON_LADDER_MAX] = {0}, entered = 0;
    for (int i = 0; i < n; i++) {
        CHECK(p.order[i] >= 0 && p.order[i] < n, "n %d: slot %d seed %d", n, i, p.order[i]);
        if (p.order[i] >= 0 && p.order[i] < n) seen[p.order[i]]++;
    }
    for (int i = 0; i < n; i++) CHECK(seen[i] == 1, "n %d: seed %d in %d slots", n, i, seen[i]);
    int winners[4], nw = 0;
    for (int r = 0; r < rounds; r++) {
        CHECK(p.clubs[r] == 2 * p.ties[r], "n %d round %d: %d clubs in %d ties", n, r, p.clubs[r], p.ties[r]);
        CHECK(p.clubs[r] == p.add[r] + nw, "n %d round %d: %d clubs, %d new, %d winners", n, r, p.clubs[r], p.add[r], nw);
        CHECK(!p.add[r] || p.from[r] == entered, "n %d round %d: new clubs from slot %d, want %d", n, r, p.from[r],
              entered);
        /* The sides in seed order: the new clubs (higher places than every club of an earlier round), then the
         * winners by tie. */
        int side[8], m = 0;
        for (int i = 0; i < p.add[r]; i++) side[m++] = p.order[entered + i];
        for (int a = 0; a < p.add[r]; a++)          /* by place */
            for (int b = a + 1; b < p.add[r]; b++)
                if (side[b] < side[a]) { int x = side[a]; side[a] = side[b]; side[b] = x; }
        for (int i = 0; i < nw; i++) side[m++] = winners[i];
        if (r == 0)
            for (int t = 0; t < p.ties[0]; t++)
                CHECK(p.order[2 * t] == side[t] && p.order[2 * t + 1] == side[2 * p.ties[0] - 1 - t],
                      "n %d: list pair %d is %d v %d, want %d v %d", n, t, p.order[2 * t], p.order[2 * t + 1], side[t],
                      side[2 * p.ties[0] - 1 - t]);
        entered += p.add[r];
        nw = 0;
        for (int t = 0; t < p.ties[r]; t++) {
            int hi, lo;
            season_ladder_pair(p.ties[r], t, &hi, &lo);
            winners[nw++] = side[hi] < side[lo] ? side[hi] : side[lo];
            if (p.type[r] == LADDER_ROUND_SEMI)
                CHECK((side[hi] == 0 && side[lo] == 3) || (side[hi] == 1 && side[lo] == 2),
                      "n %d: semi-final %d is seed %d v seed %d", n, t, side[hi] + 1, side[lo] + 1);
            if (p.type[r] == LADDER_ROUND_FINAL)
                CHECK(side[hi] == 0 && side[lo] == 1, "n %d: final seed %d v seed %d", n, side[hi] + 1, side[lo] + 1);
        }
    }
    CHECK(entered == n, "n %d: %d clubs entered", n, entered);
    CHECK(p.type[rounds - 1] == LADDER_ROUND_FINAL, "n %d: the last round is no final", n);
}

/* The decision of a tie as the original makes it from the flags, with the hooks of season_ladder.c. Two legs
 * (Cup::decide_tie_winner 0x51f2f0): the 90-minute aggregate (0x51f621), then 0x800 or 0x1000 (0x51f64c, 0x51f673),
 * then extra time when the second leg's flags hold 0x2 (0x51f696), then penalties on 0x1 or 0x20 (0x51f79e), else
 * undecided (4, 0x51f875), which season_ladder_tie_result turns into the home side when the round's +0x11 holds 0x800
 * and its flags 0x2; still undecided an extra match ('R', 0x51ac80). One match (0x51c020): the score, extra time on 0x2
 * (0x51c10f), penalties on 0x21 (0x51c1c9), then 0x800 or 0x1000 (0x51c323, 0x51c349), else a replay ('R'). The
 * fixture of one match keeps only 0x800 of the round's 0x800 word when the home side is the higher place (0x51cdc1),
 * and season_ladder_fixture adds 0x2 back for a round with 0x800 | 0x2. Away goals: none of these rounds counts them
 * (0x4, or no second leg). et < 0: no extra time played. Gives 'H', 'A', 'P' (penalties) or 'R'. */
/* The list bytes +4 of the home and the away side of a second leg: season_ladder_draw_round writes the places, the home
 * side the better one. apply_round_rules 0x521d60 compares them when +0x0f holds 0x800: 0x800 stays (0x521ddf), turns into
 * 0x1000 (0x521dcb) or, with equal bytes, into penalties (0x521deb). */
static int home_byte = 1, away_byte = 2;

static char decide(int legs, unsigned first, unsigned dec, unsigned extra, int h, int a, int eth, int eta)
{
    if (legs == 2) {
        unsigned f = first | dec;
        if (h != a) return h > a ? 'H' : 'A';
        if (dec & 0x800u) {
            f &= ~0x800u;
            f |= home_byte < away_byte ? 0x800u : home_byte > away_byte ? 0x1000u : 0x1u;
        }
        if (f & 0x800u) return 'H';
        if (f & 0x1000u) return 'A';
        if ((f & 0x2u) && eth >= 0 && eth != eta) return eth > eta ? 'H' : 'A';
        if (f & 0x21u) return 'P';
        if ((extra & 0x800u) && (f & 0x2u)) return 'H';
        return 'R';
    }
    unsigned f = first;
    if (f & 0x800u) f = 0x800u | ((first & 0x802u) == 0x802u ? 0x2u : 0u);     /* create_tie_fixtures, then the hook */
    if (h != a) return h > a ? 'H' : 'A';
    if ((f & 0x2u) && eth >= 0 && eth != eta) return eth > eta ? 'H' : 'A';
    if (f & 0x21u) return 'P';
    if (f & 0x800u) return 'H';
    if (f & 0x1000u) return 'A';
    return 'R';
}

/* The flags of each level rule decide a level tie as the rule says. The template words are EngFirst's: two-leg
 * semi-finals +0x0d 0x200 (fixed pairs, removed by the caller) and +0x0f 3, a one-match final +0x0d 3. The home side of
 * a one-match tie and of a second leg is the higher place (season_ladder_draw_round). */
static void flags_test(void)
{
    unsigned f, d, x;
    /* Equal list bytes turn the higher place's rule into penalties: the draw must write them (audit B follow-up). */
    season_ladder_round_flags(LADDER_HIGHER_PLACE, 2, 0, 3, &f, &d, &x);
    home_byte = away_byte = 0;
    CHECK(decide(2, f, d, x, 1, 1, -1, -1) == 'P', "equal list bytes: penalties");
    home_byte = 2, away_byte = 1;
    CHECK(decide(2, f, d, x, 1, 1, -1, -1) == 'A', "the away side better");
    home_byte = 1, away_byte = 2;
    for (int legs = 1; legs <= 2; legs++) {
        unsigned tf = legs == 2 ? 0u : 3u, td = legs == 2 ? 3u : 0u;
        season_ladder_round_flags(LADDER_PENALTIES, legs, tf, td, &f, &d, &x);
        CHECK(decide(legs, f, d, x, 1, 1, 0, 0) == 'P' && decide(legs, f, d, x, 1, 1, 0, 1) == 'A',
              "penalties, %d legs: extra time and penalties", legs);
        season_ladder_round_flags(LADDER_HIGHER_PLACE, legs, tf, td, &f, &d, &x);
        CHECK(decide(legs, f, d, x, 1, 1, -1, -1) == 'H' && !(f & 0x2u) && !((f | d) & 0x21u),
              "higher place, %d legs: no extra time, the higher place through", legs);
        CHECK(decide(legs, f, d, x, 1, 2, -1, -1) == 'A', "higher place, %d legs: the score first", legs);
        season_ladder_round_flags(LADDER_ET_HIGHER, legs, tf, td, &f, &d, &x);
        CHECK(decide(legs, f, d, x, 1, 1, 0, 1) == 'A', "extra time then higher, %d legs: a goal in extra time counts",
              legs);
        CHECK(decide(legs, f, d, x, 1, 1, 1, 1) == 'H', "extra time then higher, %d legs: level, the higher place",
              legs);
        CHECK(!((f | d) & 0x21u), "extra time then higher, %d legs: no penalties", legs);
    }
    /* The rule of level points on a two-leg tie of the better place: not level on points, the better place on a level
     * aggregate; level on points, extra time, then penalties. */
    season_ladder_round_flags(LADDER_HIGHER_PLACE, 2, 0u, 3u, &f, &d, &x);
    unsigned keep = season_ladder_points_decide(d, 0), level = season_ladder_points_decide(d, 1);
    CHECK(keep == d && decide(2, f, keep, x, 1, 1, -1, -1) == 'H', "level points: apart, the better place");
    CHECK(decide(2, f, level, x, 1, 1, 0, 1) == 'A' && decide(2, f, level, x, 1, 1, 1, 1) == 'P' &&
          decide(2, f, level, x, 2, 1, -1, -1) == 'H' && (level & 0x4u) && !(level & 0x1800u),
          "level points: extra time, then penalties, no away goals");
}

/* A two-leg tie with away goals, as the original decides it: the aggregate after 90 minutes; with bit 0x4 clear the
 * away goals (the match engine plays no extra time then, 0x6bdab9; the tie code, 0x51f74c..0x51f751); extra time when
 * the second leg's flags hold 0x2 (0x51f696), its goals and then the away goals again (0x51f74c, no 0x4000: away goals
 * count in extra time too); penalties on 0x1 or 0x20; else undecided, which season_ladder_tie_result gives the home side
 * of the second leg (the higher place) when the round's +0x11 holds 0x800 and its flags 0x2. h, a: the aggregate; ah,
 * aa: the away goals of the home side of the second leg and of its opponent; eh, ea: the goals of extra time (eh home);
 * the away side of the second leg scores away in extra time. */
static char decide_away(unsigned first, unsigned dec, unsigned extra, int h, int a, int ah, int aa, int eh, int ea)
{
    unsigned f = first | dec;
    if (h != a) return h > a ? 'H' : 'A';
    if (!(f & 0x4u) && ah != aa) return ah > aa ? 'H' : 'A';
    if (f & 0x2u) {
        if (eh != ea) return eh > ea ? 'H' : 'A';
        if (!(f & 0x4u) && ea > 0) return 'A';          /* level in extra time: the visitor's goals there are away */
    }
    if (f & 0x21u) return 'P';
    if ((extra & 0x800u) && (f & 0x2u)) return 'H';
    return 'R';
}

/* P18 2010/11 to 2020/21: the ladder's words of the row, then the away goals row of tie_rules.tsv as season_ties_round
 * applies it before the round's fixtures (season_tie_round). 2011/12 on: away goals, extra time, then the higher place;
 * 2010/11: away goals, extra time, penalties; 2021/22 on: no away goals. */
static void away_test(void)
{
    static const struct { int season; char level_et, away_et, level_after; } want[] = {
        {2010, 'P', 'A', 'P'}, {2015, 'H', 'A', 'H'}, {2020, 'H', 'A', 'H'}, {2021, 'H', 'H', 'H'},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; i++) {
        const SeasonLadder *l = season_ladder_find("spa_second", want[i].season);
        if (!l) continue;
        unsigned f, d, x;
        season_ladder_round_flags(l->level_final, 2, 0x204u & ~0x200u, 3u, &f, &d, &x);
        uint16_t f16 = (uint16_t)f, d16 = (uint16_t)d, x16 = (uint16_t)x;
        int away = season_tie_away("spa_second", want[i].season);
        season_tie_round(SEASON_TIE_KEEP, away, 2, 1, &f16, &d16, &x16);
        int on = away == SEASON_TIE_AWAY_YES;
        CHECK(on == (want[i].season < 2021), "P18 %d: away goals %s", want[i].season, on ? "on" : "off");
        /* 1-1 and 1-1: the visitor of the second leg scored once away more than the home side. */
        char r = decide_away(f16, d16, x16, 2, 2, 1, 1, 0, 0);
        CHECK(r == want[i].level_after, "P18 %d: level after extra time: %c", want[i].season, r);
        r = decide_away(f16, d16, x16, 2, 2, 0, 1, 0, 0);
        CHECK(r == (on ? 'A' : want[i].level_after), "P18 %d: more away goals: %c", want[i].season, r);
        r = decide_away(f16, d16, x16, 3, 3, 1, 1, 1, 1);
        CHECK(r == want[i].away_et, "P18 %d: 1-1 in extra time: %c", want[i].season, r);
    }
}

/* P18 (0.7.4 slice 11): the Segunda División's play-off of the 3rd to the 6th from 2010/11. The level rule of each
 * season (2010/11 extra time and penalties; from 2011/12 extra time, then the higher place; away goals come from
 * tools/seasons/tie_rules.tsv) and the days between the legs of the final (3 to 2019/20 but 4 in 2014/15, then 7,
 * 8, 6, 7, 6 and 6 from 2020/21). The semi-finals and the other rows keep the gap of EngFirst's semi-finals (4 days,
 * 0x572b20). */
static void spain_test(void)
{
    static const struct { int season, level, final_gap; } want[] = {
        {2010, LADDER_PENALTIES, 3}, {2011, LADDER_ET_HIGHER, 3}, {2014, LADDER_ET_HIGHER, 4}, {2015, LADDER_ET_HIGHER, 3},
        {2019, LADDER_ET_HIGHER, 3}, {2020, LADDER_ET_HIGHER, 7}, {2021, LADDER_ET_HIGHER, 8},
        {2022, LADDER_ET_HIGHER, 6}, {2023, LADDER_ET_HIGHER, 7}, {2024, LADDER_ET_HIGHER, 6},
        {2025, LADDER_ET_HIGHER, 6}, {2027, LADDER_ET_HIGHER, 6},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; i++) {
        const SeasonLadder *l = season_ladder_find("spa_second", want[i].season);
        CHECK(l && l->clubs == 4 && l->first_place == 3 && l->semi_legs == 2 && l->final_at == LADDER_TWO_LEGS,
              "P18: spa_second %d: no ladder of the 3rd to the 6th", want[i].season);
        if (!l) continue;
        CHECK(l->level_semi == want[i].level && l->level_final == want[i].level, "P18: spa_second %d: level rule %d",
              want[i].season, l->level_final);
        CHECK(season_ladder_leg_gap(l, LADDER_ROUND_FINAL, 4) == want[i].final_gap,
              "P18: spa_second %d: final legs %d days apart, want %d", want[i].season,
              season_ladder_leg_gap(l, LADDER_ROUND_FINAL, 4), want[i].final_gap);
        CHECK(season_ladder_leg_gap(l, LADDER_ROUND_SEMI, 4) == 4, "P18: spa_second %d: semi-final legs",
              want[i].season);
    }
    CHECK(!season_ladder_find("spa_second", 2009), "spa_second 2009: no play-off");
    away_test();
    const SeasonLadder *eng = season_ladder_find("eng_first", 2026), *ita = season_ladder_find("ita_ser_b", 2008);
    CHECK(eng && season_ladder_leg_gap(eng, LADDER_ROUND_FINAL, 4) == 0 &&
          season_ladder_leg_gap(eng, LADDER_ROUND_SEMI, 4) == 4, "eng_first: a one-match final, the default gap");
    CHECK(ita && season_ladder_leg_gap(ita, LADDER_ROUND_FINAL, 4) == 4 &&
          season_ladder_leg_gap(ita, LADDER_ROUND_PRE, 4) == 0, "ita_ser_b: the default gap, none for one match");
}

int main(int argc, char **argv)
{
    if (argc != 2 || season_rules_load(argv[1]) <= 0) {
        fprintf(stderr, "usage: season_ladder_test <rules.tsv>\n");
        return 2;
    }
    SeasonLadderPlan p;
    CHECK(!season_ladder_plan(1, &p) && !season_ladder_plan(9, &p), "plans of 1 and 9 clubs");
    for (int n = 2; n <= SEASON_LADDER_MAX; n++) play(n);
    /* The EFL Championship's bracket: list 5th v 8th, 6th v 7th, then the 3rd and the 4th. */
    season_ladder_plan(6, &p);
    CHECK(p.order[0] == 2 && p.order[1] == 5 && p.order[2] == 3 && p.order[3] == 4 && p.order[4] == 0 &&
          p.order[5] == 1, "six: list %d %d %d %d %d %d", p.order[0], p.order[1], p.order[2], p.order[3], p.order[4],
          p.order[5]);

    for (int i = 0; i < season_ladder_row_count; i++) {
        const SeasonLadder *l = &season_ladder_rows[i];
        CHECK(((l->clubs >= 2 && !l->upper_tie) || (l->clubs == 1 && l->upper_tie)) && l->clubs <= SEASON_LADDER_MAX &&
              l->first_place >= 1 && (l->semi_legs == 1 ||
              l->semi_legs == 2) && l->final_at >= LADDER_NEUTRAL && l->final_at <= LADDER_TWO_LEGS,
              "row %d (%s): a bad form", i, l->file);
        CHECK(l->last == 0 || l->last >= l->first, "row %d (%s): seasons %d to %d", i, l->file, l->first, l->last);
        /* Every season of the row finds it, and only through a rules row of its file that names its texts. */
        int end = l->last ? l->last : l->first + 5;
        for (int s = l->first; s <= end; s++)
            CHECK(season_ladder_find(l->file, s) == l, "row %d (%s): season %d does not find it", i, l->file, s);
        CHECK(season_ladder_find(l->file, l->first - 1) != l, "row %d (%s): season %d finds it", i, l->file,
              l->first - 1);
        if (l->last) CHECK(season_ladder_find(l->file, l->last + 1) != l, "row %d (%s): season %d finds it", i,
                           l->file, l->last + 1);
    }
    const SeasonLadder *eng = season_ladder_find("eng_first", 2026), *ita = season_ladder_find("ita_ser_b", 2008);
    CHECK(eng && eng->clubs == 6 && eng->first_place == 3 && eng->final_at == LADDER_NEUTRAL && eng->reseed,
          "P01: eng_first 2026");
    CHECK(!season_ladder_find("eng_first", 2025), "eng_first 2025: the play-off of four (class)");
    CHECK(ita && ita->clubs == 4 && ita->gap == 9 && ita->final_at == LADDER_TWO_LEGS &&
          ita->level_semi == LADDER_HIGHER_PLACE && ita->level_final == LADDER_ET_HIGHER &&
          !ita->reseed && ita->playout_direct == 3 && ita->playout_gap == 4, "P09: ita_ser_b");
    /* P08 and the play-out of 2003/04 (P12): the 6th plays one tie with Serie A's 15th, no ladder; the 20th v the 21st
     * of 24 over two legs above 3 direct places, not held over 5 points. Only that season. */
    const SeasonLadder *p08 = season_ladder_find("ita_ser_b", 2003);
    CHECK(p08 && p08->upper_tie && p08->clubs == 1 && p08->first_place == 6 && p08->playout_direct == 3 &&
          p08->playout_gap == 5 && !p08->level_points, "P08: ita_ser_b 2003");
    CHECK(!season_ladder_find("ita_ser_b", 2002) && !season_ladder_find("ita_ser_a", 2003), "P08: only 2003/04");
    CHECK(ita && !ita->upper_tie && !ita->level_points, "P09: no tie with Serie A, no rule of level points");
    /* P10 (2013/14 to 2016/17): 3rd to 8th within 14 points of the 3rd. P11 (from 2017/18): 3rd to 8th, the gap rule
     * at 14 points. Both: one-match preliminary ties with extra time, then the higher place; two-leg semi-finals and
     * final to the higher place; the play-out (P12) above 3 direct places. */
    const SeasonLadder *p10 = season_ladder_find("ita_ser_b", 2013), *p11 = season_ladder_find("ita_ser_b", 2017);
    CHECK(p10 && p10 != ita && p10->clubs == 6 && p10->first_place == 3 && p10->gap == 9 && p10->window == 14 &&
          p10->final_at == LADDER_TWO_LEGS && p10->level_pre == LADDER_ET_HIGHER &&
          p10->level_semi == LADDER_HIGHER_PLACE && p10->level_final == LADDER_HIGHER_PLACE && !p10->reseed &&
          p10->playout_direct == 3 && p10->playout_gap == 4, "P10: ita_ser_b 2013");
    CHECK(season_ladder_find("ita_ser_b", 2014) == p10 && !p10->level_points, "P10: ita_ser_b 2014, the better place");
    /* From 2015/16 a two-leg final or play-out of two clubs level on points goes to extra time and penalties. */
    const SeasonLadder *p10b = season_ladder_find("ita_ser_b", 2015);
    CHECK(p10b && p10b != p10 && p10b->level_points && p10b->window == 14 && p10b->gap == 9 &&
          p10b->level_final == LADDER_HIGHER_PLACE && p10b->playout_gap == 4, "P10: ita_ser_b 2015");
    CHECK(season_ladder_find("ita_ser_b", 2016) == p10b, "P10: ita_ser_b 2016");
    CHECK(p11 && p11 != p10 && p11->clubs == 6 && p11->gap == 14 && p11->window == 0 &&
          p11->level_pre == LADDER_ET_HIGHER && p11->level_final == LADDER_HIGHER_PLACE && !p11->reseed &&
          p11->playout_direct == 3 && p11->playout_gap == 4 && p11->level_points && !p11->upper_tie,
          "P11: ita_ser_b 2017");
    for (int s = 2018; s <= 2027; s++)
        CHECK(season_ladder_find("ita_ser_b", s) == p11, "P11, P12: ita_ser_b %d (the play-out of 2018/19 is the "
              "15th v the 16th of 19)", s);
    CHECK(!season_ladder_find("eng_second", 2026) && !season_ladder_find(NULL, 2026), "other files");
    /* Open item 309: no season of the Argentine Primera has a row, so the reset of season_ladder_rules (two stages after
     * a season with a play-out row) leaves its own two stages. */
    for (int y = 2001; y <= 2030; y++) CHECK(!season_ladder_find("arg_prm", y), "arg_prm %d: no ladder", y);
    flags_test();
    spain_test();

    if (failures) {
        fprintf(stderr, "season_ladder_test: %d failures\n", failures);
        return 1;
    }
    printf("season_ladder_test: plans of 2 to %d clubs, %d rows: ok\n", SEASON_LADDER_MAX, season_ladder_row_count);
    return 0;
}
