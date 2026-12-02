/* The plan of the European play-off shape and the Eredivisie's forms (0.7.4 slice 3, item P26). The real entrants are
 * those of the season pages (en.wikipedia.org "20xx-yy Eredivisie", nl.wikipedia.org "Eredivisie 20xx/yy") and the
 * KNVB rules of 1 August 2026, art. 2. */
#include "season_europe_po.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

/* The game file registers the forms; here the test keeps the Dutch one. */
static SeasonEuropeFormFn ned;

void season_europe_po_register(const char *file, SeasonEuropeFormFn fn)
{
    if (!strcmp(file, "hol_prm")) ned = fn;
}

/* The table places (from 1) of bracket b, from a first row, direct places and a cup winner's row. */
static int places(const SeasonEuropeForm *f, int direct, int cup_row, int rows, int b, int out[4])
{
    int pick[SEASON_EUROPE_PO_MAX_BRACKETS][SEASON_EUROPE_PO_MAX_CLUBS];
    int first = season_europe_po_first_row(f, direct, cup_row, rows);
    if (first < 0 || !season_europe_po_pick(f, first, cup_row, rows, pick)) return 0;
    for (int k = 0; k < f->b[b].clubs; k++) out[k] = pick[b][k] + 1;
    return 1;
}

static int same(const int *a, int p, int q, int r, int s) { return a[0] == p && a[1] == q && a[2] == r && a[3] == s; }

static void check_forms(void)
{
    SeasonEuropeForm f;
    CHECK(ned != NULL);
    if (!ned) return;
    CHECK(!ned(2001, &f) && !ned(2004, &f));                     /* the nacompetitie groups, no European play-off */
    /* 2005/06 and 2006/07: three table brackets, the third with no prize, then its winner v the UEFA Cup final's loser;
     * the cup winner (Ajax) played. */
    CHECK(ned(2005, &f) && f.brackets == 4 && f.first == 2 && !f.skip_cup_winner && season_europe_po_tables(&f) == 3);
    CHECK(f.b[2].no_prize && !f.b[0].no_prize && !f.b[1].no_prize && f.b[2].legs == 2 && f.b[2].final_legs == 2);
    CHECK(f.b[3].clubs == 2 && f.b[3].from[0].what == SEASON_EUROPE_WINNER && f.b[3].from[0].n == 2 &&
          f.b[3].from[1].what == SEASON_EUROPE_FINALIST && f.b[3].from[1].n == 1 && !f.b[3].no_prize);
    CHECK(season_europe_po_clubs(&f) == 12);
    CHECK(ned(2006, &f) && f.brackets == 4 && !f.skip_cup_winner);
    /* 2007/08: the losing Champions League semi-finalists play for a UEFA Cup place; its loser meets the winner of the
     * second table bracket. */
    CHECK(ned(2007, &f) && f.brackets == 4 && f.first == 2 && f.skip_cup_winner && season_europe_po_tables(&f) == 2);
    CHECK(f.b[1].no_prize && f.b[2].from[0].what == SEASON_EUROPE_SEMI_LOSERS && f.b[2].from[0].n == 0);
    CHECK(f.b[3].from[0].what == SEASON_EUROPE_WINNER && f.b[3].from[0].n == 1 &&
          f.b[3].from[1].what == SEASON_EUROPE_FINALIST && f.b[3].from[1].n == 2);
    CHECK(season_europe_po_clubs(&f) == 8);
    CHECK(ned(2008, &f) && f.brackets == 1 && f.first == 0 && f.b[0].legs == 2 && f.b[0].final_legs == 2);
    CHECK(ned(2018, &f) && f.b[0].legs == 2);
    CHECK(!ned(2019, &f));                                      /* abandoned */
    CHECK(ned(2020, &f) && f.b[0].legs == 1 && f.b[0].final_legs == 1);
    CHECK(ned(2021, &f) && f.b[0].legs == 2 && ned(2022, &f) && f.b[0].final_legs == 2);
    CHECK(ned(2023, &f) && f.b[0].legs == 1 && ned(2026, &f) && f.b[0].legs == 1 && ned(2030, &f));
    /* Item 306: the Netherlands' association rank in the seeding after each season with the original's place counts
     * (kassiesa.net crank2005, crank2006, crank2007: 7th, 7th, 8th), so it has the real places of the brackets: two
     * Champions League places and four UEFA Cup places, the cup winner's among them (ranks 7 and 8 of the access lists
     * of 2006/07 to 2008/09). From 2008/09 the access list gives the places (first 0), with no fixed rank. */
    CHECK(ned(2005, &f) && f.real_rank == 7);
    CHECK(ned(2006, &f) && f.real_rank == 7);
    CHECK(ned(2007, &f) && f.real_rank == 8);
    CHECK(ned(2008, &f) && f.real_rank == 0);
    for (int s = 2005; s <= 2030; s++)
        if (ned(s, &f)) {
            CHECK(season_europe_po_valid(&f));
            if (s >= 2008) CHECK(f.brackets == 1 && f.skip_cup_winner && season_europe_po_clubs(&f) == 4);
        }
}

static void check_places(void)
{
    SeasonEuropeForm f;
    int p[4];
    if (!ned) return;
    /* 2005/06: 2 to 5, 6 to 9 and 10 to 13, the cup winner (Ajax, 4th) among them. */
    ned(2005, &f);
    CHECK(places(&f, -1, 3, 18, 0, p) && same(p, 2, 3, 4, 5));
    CHECK(places(&f, -1, 3, 18, 1, p) && same(p, 6, 7, 8, 9));
    CHECK(places(&f, -1, 3, 18, 2, p) && same(p, 10, 11, 12, 13));
    /* 2007/08: the cup winner Feyenoord (6th) did not play: Groningen 7th, NEC 8th, Roda 9th and Utrecht 10th did. */
    ned(2007, &f);
    CHECK(places(&f, -1, 5, 18, 0, p) && same(p, 2, 3, 4, 5));
    CHECK(places(&f, -1, 5, 18, 1, p) && same(p, 7, 8, 9, 10));
    /* A cup winner 2nd to 5th plays the Champions League bracket (Ajax, 2nd); the next bracket is 6 to 9. */
    CHECK(f.b[0].cup_plays && !f.b[1].cup_plays);
    CHECK(places(&f, -1, 1, 18, 0, p) && same(p, 2, 3, 4, 5));
    CHECK(places(&f, -1, 1, 18, 1, p) && same(p, 6, 7, 8, 9));
    /* From 2008/09: the four clubs after the direct places. 2012/13: four direct places, Utrecht 5th to Heerenveen 8th. */
    ned(2012, &f);
    CHECK(places(&f, 4, -1, 18, 0, p) && same(p, 5, 6, 7, 8));
    /* 2008/09: the cup winner Heerenveen (5th) did not play: 6th to 9th. */
    ned(2008, &f);
    CHECK(places(&f, 4, 4, 18, 0, p) && same(p, 6, 7, 8, 9));
    /* 2024/25 and 2025/26: the cup winner 7th did not play: 5, 6, 8 and 9. */
    ned(2024, &f);
    CHECK(places(&f, 4, 6, 18, 0, p) && same(p, 5, 6, 8, 9));
    /* 2026/27 (KNVB art. 2): three direct places, so 4th to 7th; a cup winner 1st to 3rd gives its place on: 5th to 8th;
     * a cup winner 4th to 7th does not play and the 8th does. */
    ned(2026, &f);
    CHECK(places(&f, 3, -1, 18, 0, p) && same(p, 4, 5, 6, 7));
    CHECK(places(&f, 3, 1, 18, 0, p) && same(p, 5, 6, 7, 8));
    CHECK(places(&f, 3, 4, 18, 0, p) && same(p, 4, 6, 7, 8));
    /* No known places (the original's seeding) or a table too short: no play-off. */
    CHECK(!places(&f, -1, -1, 18, 0, p));
    CHECK(!places(&f, 16, -1, 18, 0, p));
}

static void check_order(void)
{
    int o[4];
    /* Two legs: the better placed club at home in the second leg (list 0 is at home first): 4th v 1st, 3rd v 2nd. */
    season_europe_po_order(4, 2, o);
    CHECK(same(o, 3, 0, 2, 1));
    /* One match at the better placed club: 1st v 4th, 2nd v 3rd. */
    season_europe_po_order(4, 1, o);
    CHECK(same(o, 0, 3, 1, 2));
    season_europe_po_order(2, 2, o);
    CHECK(o[0] == 1 && o[1] == 0);
    season_europe_po_order(2, 1, o);
    CHECK(o[0] == 0 && o[1] == 1);
}

/* P26: the better placed club has the final's second leg, or its one match, at home (audit H, M3: Ajax 2nd v AZ 3rd in
 * 2007, Utrecht v AZ in 2024); the final is not drawn. */
static void check_final(void)
{
    CHECK(season_europe_po_final_first(2, 2, 1) && !season_europe_po_final_first(2, 1, 2));
    CHECK(season_europe_po_final_first(1, 1, 2) && !season_europe_po_final_first(1, 2, 1));
}

/* Item 306, the run g2006 (2006/07): the original drew a fair play place (UEFA Cup, code 2) for the Netherlands and gave it
 * to ADO, the winner of the Intertoto tie. It goes to the next club with no place, Heerenveen; the Intertoto place, given
 * next, is ADO's again. 326 Champions League, 328 UEFA Cup, -1 none. */
static void check_fair_play(void)
{
    const int comp[8] = {326, 326, 328, 328, 328, 328, -1, -1}, code[8] = {1, 2, 1, 1, 1, 2, 1, 2};
    int to = -1;
    CHECK(season_europe_po_fair_play_move(comp, code, 8, 328, &to) == 5 && to == 6);
    const int none[8] = {326, 326, 328, 328, 328, -1, -1, -1};
    CHECK(season_europe_po_fair_play_move(none, code, 8, 328, &to) == -1);
    CHECK(season_europe_po_fair_play_move(comp, code, 6, 328, &to) == -1);          /* no club after it */
}

static void check_valid(void)
{
    SeasonEuropeForm f = {0};
    CHECK(!season_europe_po_valid(&f));
    f.brackets = 1;
    f.b[0] = (SeasonEuropeBracket){4, 2, 1};
    CHECK(season_europe_po_valid(&f));
    f.b[0].clubs = 3;
    CHECK(!season_europe_po_valid(&f));
    f.b[0] = (SeasonEuropeBracket){2, 0, 2};
    CHECK(season_europe_po_valid(&f));
    f.b[0].final_legs = 3;
    CHECK(!season_europe_po_valid(&f));
    f.b[0].final_legs = 1;
    f.brackets = SEASON_EUROPE_PO_MAX_BRACKETS + 1;
    CHECK(!season_europe_po_valid(&f));
    /* A later bracket: two clubs from earlier brackets or table places, never a table bracket after it. */
    f.brackets = 2;
    f.b[0] = (SeasonEuropeBracket){4, 2, 2, 0, {{0, 0}, {0, 0}}};
    f.b[1] = (SeasonEuropeBracket){2, 0, 1, 0, {{SEASON_EUROPE_WINNER, 0}, {SEASON_EUROPE_PLACE, 3}}};
    CHECK(season_europe_po_valid(&f) && season_europe_po_tables(&f) == 1 && season_europe_po_clubs(&f) == 5);
    f.b[1].from[0] = (SeasonEuropeFrom){SEASON_EUROPE_WINNER, 1};      /* itself */
    CHECK(!season_europe_po_valid(&f));
    f.b[1].from[0] = (SeasonEuropeFrom){SEASON_EUROPE_SEMI_LOSERS, 0};
    CHECK(!season_europe_po_valid(&f));                                /* semi losers are both clubs */
    f.b[1].from[1] = (SeasonEuropeFrom){SEASON_EUROPE_TABLE, 0};
    CHECK(season_europe_po_valid(&f));
    f.b[1].clubs = 4;
    CHECK(!season_europe_po_valid(&f));
    f.b[1].clubs = 2;
    f.brackets = 3;
    f.b[2] = (SeasonEuropeBracket){4, 2, 2, 0, {{0, 0}, {0, 0}}};      /* a table bracket after a later one */
    CHECK(!season_europe_po_valid(&f));
    /* A real rank: 0 (none) or 1 to SEASON_EUROPE_PO_MAX_RANK, and only with a fixed first place (the seasons with no
     * access list). */
    f.brackets = 1;
    f.first = 2;
    f.real_rank = 7;
    CHECK(season_europe_po_valid(&f));
    f.real_rank = SEASON_EUROPE_PO_MAX_RANK + 1;
    CHECK(!season_europe_po_valid(&f));
    f.real_rank = -1;
    CHECK(!season_europe_po_valid(&f));
    f.real_rank = 7;
    f.first = 0;
    CHECK(!season_europe_po_valid(&f));
}

/* Item 306: the seeding entry of a nation moves to its real rank, the entries between move one place, the others keep
 * theirs. */
static void check_move(void)
{
    uint8_t a[10 * 3];
    for (int i = 0; i < 30; i++) a[i] = (uint8_t)(i / 3);              /* entry i holds i, 3 bytes each */
    CHECK(season_europe_po_move_entry(a, 3, 10, 8, 6));                /* rank 9 to rank 7 */
    const uint8_t up[10] = {0, 1, 2, 3, 4, 5, 8, 6, 7, 9};
    for (int i = 0; i < 10; i++) CHECK(a[3 * i] == up[i] && a[3 * i + 1] == up[i] && a[3 * i + 2] == up[i]);
    CHECK(season_europe_po_move_entry(a, 3, 10, 6, 8));                /* and back */
    for (int i = 0; i < 10; i++) CHECK(a[3 * i] == i);
    CHECK(season_europe_po_move_entry(a, 3, 10, 2, 6));                /* rank 3 down to rank 7 */
    const uint8_t down[10] = {0, 1, 3, 4, 5, 6, 2, 7, 8, 9};
    for (int i = 0; i < 10; i++) CHECK(a[3 * i] == down[i]);
    CHECK(season_europe_po_move_entry(a, 3, 10, 4, 4));                /* in place: nothing moves */
    for (int i = 0; i < 10; i++) CHECK(a[3 * i] == down[i]);
    CHECK(!season_europe_po_move_entry(a, 3, 10, 10, 6) && !season_europe_po_move_entry(a, 3, 10, 2, -1));
    for (int i = 0; i < 10; i++) CHECK(a[3 * i] == down[i]);
}

/* Item 306: the prizes of 2005/06 to 2007/08 in order. The clubs of the order take the places from 2 on, the others
 * follow in table order. */
static void check_prizes(void)
{
    SeasonEuropeForm f;
    /* 2005/06, real: Ajax (4th) the Champions League place; AZ, Feyenoord and Groningen lost; Heerenveen (7th) won 6 to
     * 9; Twente (9th) won the Intertoto tie. The prize clubs: Ajax, AZ, Feyenoord, Heerenveen, Groningen, Twente. */
    CHECK(ned(2005, &f) && f.prizes == 6);
    CHECK(f.prize[0].what == SEASON_EUROPE_WINNER && f.prize[0].n == 0);
    CHECK(f.prize[1].what == SEASON_EUROPE_LOSERS && f.prize[1].n == SEASON_EUROPE_LOSER(0, 0));
    CHECK(f.prize[2].what == SEASON_EUROPE_LOSERS && f.prize[2].n == SEASON_EUROPE_LOSER(0, 1));
    CHECK(f.prize[3].what == SEASON_EUROPE_WINNER && f.prize[3].n == 1);
    CHECK(f.prize[4].what == SEASON_EUROPE_LOSERS && f.prize[4].n == SEASON_EUROPE_LOSER(0, 2));
    CHECK(f.prize[5].what == SEASON_EUROPE_WINNER && f.prize[5].n == 3);
    /* 2007/08: the Champions League place, the final's loser, the semi-finalists' tie, the last tie's winner (UEFA Cup)
     * and its loser (Intertoto Cup). */
    CHECK(ned(2007, &f) && f.prizes == 5);
    CHECK(f.prize[1].what == SEASON_EUROPE_FINALIST && f.prize[1].n == 0 && f.prize[2].n == 2 && f.prize[3].n == 3);
    CHECK(f.prize[4].what == SEASON_EUROPE_FINALIST && f.prize[4].n == 3);
    /* One Intertoto place, as in real life; the cup's ticket at a club outside the prizes sends the third loser of 2 to 5
     * behind the Intertoto tie's winner (2005/06 and 2006/07). */
    int by[SEASON_EUROPE_PO_MAX_PRIZES];
    CHECK(f.intertoto == 1 && season_europe_po_prize_order(&f, 1, by) == 5 && by[3] == 3 && by[4] == 4);
    CHECK(ned(2006, &f) && f.intertoto == 1 && season_europe_po_prize_order(&f, 0, by) == 6 && by[4] == 4 && by[5] == 5);
    CHECK(season_europe_po_prize_order(&f, 1, by) == 6 && by[3] == 3 && by[4] == 5 && by[5] == 4);
    CHECK(ned(2008, &f) && f.prizes == 0 && f.intertoto == 0);
    /* The season of a form at the seeding of a year: the season that ended with changing rules on, the start season
     * after the start with them off. */
    CHECK(season_europe_po_seeding_season(2006, 2001, 1) == 2005 && season_europe_po_seeding_season(2006, 2003, 0) == 2003);
    CHECK(season_europe_po_seeding_season(2005, 2005, 0) == -1);
    CHECK(ned(2005, &f) && season_europe_po_valid(&f));
    f.ticket_prize = f.prizes - 1;
    CHECK(!season_europe_po_valid(&f));
    f.ticket_prize = 0;
    f.prizes = SEASON_EUROPE_PO_MAX_PRIZES + 1;
    CHECK(!season_europe_po_valid(&f));
    /* Clubs by place 1 to 10; the order 4, 2, 3, 7, 5, 9 takes 2 to 7; 6, 8 and 10 follow. */
    const int order[6] = {4, 2, 3, 7, 5, 9};
    int places[11];
    season_europe_po_prize_places(2, 10, order, 6, places);
    const int want[11] = {0, 1, 3, 4, 2, 6, 8, 5, 9, 7, 10};
    for (int p = 1; p <= 10; p++) CHECK(places[p] == want[p]);
}

int main(void)
{
    check_final();
    check_fair_play();
    check_valid();
    check_forms();
    check_places();
    check_order();
    check_move();
    check_prizes();
    printf("%s (%d failures)\n", failures ? "FAIL" : "ok", failures);
    return failures != 0;
}
