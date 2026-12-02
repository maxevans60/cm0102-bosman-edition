/* The play-offs of Northern Ireland, the Republic of Ireland and Wales by season (season_uk_po_plan.h). Pure. */
#include "season_uk_po_plan.h"

#include <stdio.h>
#include <string.h>

static FinSide seed(int k) { return (FinSide){FIN_SEED, k, 0}; }
static FinSide won(int t) { return (FinSide){FIN_WIN, t, 0}; }

static void add(FinPlan *p, FinSide a, FinSide b, int legs, int host)
{
    if (p->n < FIN_TIES_MAX) p->tie[p->n++] = (FinTie){a, b, legs, host, FIN_LEVEL_PENALTIES};
}

/* ---- The European play-offs ----
 *
 * Wales (wel_first). "20xx-yy Welsh Premier League" and "20xx-yy Cymru Premier" of en.wikipedia, section play-offs:
 * - 2010/11 to 2012/13: the 3rd to the 8th, less the club with the cup's place. 2010/11 (Llanelli, 4th, had it): 7th v 8th,
 *   3rd v that winner, 5th v 6th, the final at the better placed. 2011/12: Neath (3rd) had no licence, so the 4th to the
 *   8th played. 2012/13 (Prestatyn, 5th, cup winner): the 3rd, 4th, 6th, 7th and 8th.
 * - From 2013/14: the 3rd to the 7th less that club (2013/14 Aberystwyth, 7th, had the cup's place). A cup winner in the
 *   top two sends the 3rd to Europe directly (2014/15, 2015/16, 2016/17, 2020/21, 2022/23, 2023/24). 2018/19 and 2025/26:
 *   a cup winner among the places. 2017/18: three clubs, the 5th with a bye to the final.
 * - 2019/20: abandoned, no play-off.
 * - 2021/22: two league places, for the 1st and the 2nd, so the four clubs played for a place in the Scottish Challenge
 *   Cup ("Scottish Challenge Cup play-offs").
 * - 2024/25 and 2026/27 (one place before the play-off): the 2nd to the 7th, quarter-finals 4th v 7th and 5th v 6th, the
 *   2nd and the 3rd in the semi-finals. 2024/25: the cup winner was 1st, the 2nd went to Europe directly, the winners of
 *   the quarter-finals met and the 3rd had a bye to the final.
 *
 * Northern Ireland (nir_prm), "20xx-yy NIFL Premiership" and "NIFL Premiership": from 2015/16 the 3rd to the 7th less the
 * Irish Cup winner; a cup winner in the top two sends the 3rd to Europe directly. Five clubs: 6th v 7th, and the two best
 * of the semi-finals are at home to the two worst. Three clubs: the best has a bye to the final (2015/16). 2019/20: no
 * play-off (the season ended early). From 2025/26 the League Cup winner goes to the final (Linfield, 4th, 2025/26: 6th v
 * 7th, the 5th v that winner, the 4th in the final; uk.sports.yahoo.com "BetMcLean Cup winners on path to Europe"; a
 * three-year sponsorship from 2025/26). Two conflicts of the sources: the article says that the League Cup winner is the
 * away team in the final, but Linfield hosted the final of 2026, so the better placed club hosts here. The page of
 * 2024/25 says that the 4th to the 7th play quarter-finals and the 3rd goes to the final; the ties of that season
 * (semi-finals 3rd v 7th and 5th v 6th) and of 2025/26 follow the form above, so the game keeps it. Inferences: a League
 * Cup winner below the 7th joins in the final, one with a European place does not, one of the First Division does not.
 *
 * One match a tie at the better placed side, extra time and penalties ("2020-21 NIFL Premiership", play-offs). */
int uk_euro_form(const char *file, int season, UkEuroForm *f)
{
    *f = (UkEuroForm){0};
    if (!file || season == 2019) return 0;
    f->last = 7;
    f->prize = 1;
    if (!strcmp(file, "wel_first")) {
        if (season < 2010) return 0;
        if (season <= 2012) f->last = 8;
        if (season == 2021) f->prize = 0;
        f->six = 1;
        return 1;
    }
    if (strcmp(file, "nir_prm") || season < 2015) return 0;
    f->ticket = season >= 2025;
    return 1;
}

int uk_prm_no_tie(const char *playoffs)
{
    if (!strcmp(playoffs, "none")) return 1;
    return strstr(playoffs, "European play-off") && !strstr(playoffs, "relegation play-off") &&
           !strstr(playoffs, "Championship");
}

int uk_euro_pick(const UkEuroForm *f, int places, int cup_row, int rows, int out[UK_EURO_MAX])
{
    int direct = f->prize ? places - 1 : places, n = 0, taken = 0;
    if (direct < 0) return 0;
    for (int row = 0; row < rows && row < f->last && n < UK_EURO_MAX; row++) {
        if (row == cup_row) continue;
        if (taken < direct) taken++;
        else out[n++] = row;
    }
    return n >= 2 ? n : 0;
}

int uk_euro_bye(const UkEuroForm *f, int places, const int *row, int n)
{
    int direct = f->prize ? places - 1 : places;
    /* A full bracket has `last` - 1 clubs, from the 2nd on: the five are the 2nd to the 7th less one club. The 2nd
     * (which then has a league place) or the 3rd is the absent one. */
    return f->six && f->last == 7 && n == 5 && direct == 1 && !(row[0] == 1 && row[1] == 2);
}

static int plan(int n, int bye, FinPlan *p)
{
    memset(p, 0, sizeof *p);
    p->clubs = n;
    switch (n) {
    case 2:
        add(p, seed(0), seed(1), 1, FIN_HOST_A);
        return 1;
    case 3:
        add(p, seed(1), seed(2), 1, FIN_HOST_A);
        add(p, seed(0), won(0), 1, FIN_HOST_A);
        return 1;
    case 4:
        add(p, seed(0), seed(3), 1, FIN_HOST_A);
        add(p, seed(1), seed(2), 1, FIN_HOST_A);
        add(p, won(0), won(1), 1, FIN_HOST_HIGH);
        return 1;
    case 5:
        if (bye) {
            add(p, seed(1), seed(4), 1, FIN_HOST_A);
            add(p, seed(2), seed(3), 1, FIN_HOST_A);
            add(p, won(0), won(1), 1, FIN_HOST_HIGH);
            add(p, seed(0), won(2), 1, FIN_HOST_A);
        } else {
            add(p, seed(3), seed(4), 1, FIN_HOST_A);
            add(p, seed(0), won(0), 1, FIN_HOST_A);
            add(p, seed(1), seed(2), 1, FIN_HOST_A);
            add(p, won(1), won(2), 1, FIN_HOST_HIGH);
        }
        return 1;
    case 6:
        add(p, seed(2), seed(5), 1, FIN_HOST_A);
        add(p, seed(3), seed(4), 1, FIN_HOST_A);
        add(p, seed(0), (FinSide){FIN_LOW, 0, 1}, 1, FIN_HOST_A);
        add(p, seed(1), (FinSide){FIN_HIGH, 0, 1}, 1, FIN_HOST_A);
        add(p, won(2), won(3), 1, FIN_HOST_HIGH);
        return 1;
    }
    return 0;
}

static void remap(FinSide *s, int ticket)
{
    if (s->kind == FIN_SEED && s->ref >= ticket) s->ref++;
}

int uk_euro_plan(int n, int bye, int ticket, FinPlan *p)
{
    if (ticket < 0) return plan(n, bye, p);
    if (ticket >= n || n > UK_EURO_MAX + 1) return 0;
    if (n == 2) return plan(2, 0, p);
    if (!plan(n - 1, 0, p)) return 0;
    for (int t = 0; t < p->n; t++) remap(&p->tie[t].a, ticket), remap(&p->tie[t].b, ticket);
    p->clubs = n;
    add(p, won(p->n - 1), seed(ticket), 1, FIN_HOST_HIGH);
    return 1;
}

static int join(char *out, int size, int *at, const char *text)
{
    int w = snprintf(out + *at, (size_t)(size - *at), "%s%s", *at ? "|" : "", text);
    if (w < 0 || w >= size - *at) return 0;
    *at += w;
    return 1;
}

int uk_euro_forms(const char *file, int season, char *out, int size)
{
    UkEuroForm f;
    int at = 0;
    if (size < 1 || !uk_euro_form(file, season, &f)) return 0;
    out[0] = 0;
    for (int n = 2; n <= UK_EURO_MAX; n++)
        for (int bye = 0; bye <= (n == 5 && f.six && f.last == 7); bye++) {
            FinPlan p;
            char text[64];
            if (!plan(n, bye, &p)) return 0;
            fin_plan_text(&p, text, sizeof text);
            if (!join(out, size, &at, text)) return 0;
        }
    /* The League Cup winner in the final: the other clubs play one of the forms above, and their winner meets it. */
    for (int n = 3; f.ticket && n <= UK_EURO_MAX + 1; n++)
        for (int ticket = 0; ticket < n; ticket++) {
            FinPlan p;
            char text[64];
            if (n == UK_EURO_MAX + 1 && ticket < n - 1) continue;   /* seven: a club below the six */
            if (!uk_euro_plan(n, 0, ticket, &p)) return 0;
            fin_plan_text(&p, text, sizeof text);
            if (!join(out, size, &at, text)) return 0;
        }
    return 1;
}

/* ---- The promotion and relegation ties ----
 *
 * The League of Ireland (ire_first; the season of the rules row, the year before the calendar year), from the pages
 * "2002-03 League of Ireland First Division" and "20xx League of Ireland First Division":
 * - 2002-03 and 2003 (both in row 2002): the 2nd v the 3rd and the Premier Division's club v the 4th, two legs; the
 *   winners meet over two legs. The second leg is at the better placed, and at the Premier Division's club.
 * - 2007: the 2nd v the 3rd in one match at the 2nd, the winner v the Premier Division's club over two legs, the second
 *   at the Premier Division's club. 2009 and 2010 the same.
 * - 2012 to 2016: the 2nd v the 3rd over two legs (the second at the 2nd), the winner v the Premier Division's club, the
 *   first leg at the Premier Division's club.
 * - 2018 and 2019: the 3rd v the 4th, the 2nd v that winner, the Premier Division's club v that winner; two legs each,
 *   the second at the better placed.
 *
 * Northern Ireland (nir_first), "20xx-yy NIFL Premiership" (pre-play-off): 2016/17 the 2nd v the 3rd over two legs, the
 * second at the 2nd (2017/18 the same, "were set to take part (over two legs)"; the 3rd did not apply for a licence);
 * 2018/19 one match at the 2nd. Then the tie with the Premiership's 11th, the second leg at the Premiership's club. */
int uk_tie_plan(const char *file, int season, FinPlan *p, int *places)
{
    memset(p, 0, sizeof *p);
    if (!file) return 0;
    if (!strcmp(file, "ire_first")) {
        if (season == 2002) {
            add(p, seed(1), seed(2), 2, FIN_HOST_A);
            add(p, seed(0), seed(3), 2, FIN_HOST_A);
            add(p, won(0), won(1), 2, FIN_HOST_HIGH);
            *places = 3;
        } else if (season == 2006 || season == 2008 || season == 2009) {
            add(p, seed(1), seed(2), 1, FIN_HOST_A);
            add(p, seed(0), won(0), 2, FIN_HOST_A);
            *places = 2;
        } else if (season >= 2011 && season <= 2015) {
            add(p, seed(1), seed(2), 2, FIN_HOST_A);
            add(p, seed(0), won(0), 2, FIN_A_FIRST);
            *places = 2;
        } else if (season == 2017 || season == 2018) {
            add(p, seed(2), seed(3), 2, FIN_HOST_A);
            add(p, seed(1), won(0), 2, FIN_HOST_A);
            add(p, seed(0), won(1), 2, FIN_HOST_A);
            *places = 3;
        } else {
            return 0;
        }
    } else if (!strcmp(file, "nir_first") && season >= 2016 && season <= 2018) {
        add(p, seed(1), seed(2), season == 2018 ? 1 : 2, FIN_HOST_A);
        add(p, seed(0), won(0), 2, FIN_HOST_A);
        *places = 2;
    } else {
        return 0;
    }
    p->clubs = *places + 1;
    return 1;
}

/* "2010 League of Ireland Premier Division": Galway United (8th) v Bray Wanderers (9th), one match at the 8th, the loser
 * v the First Division's club. The rule of 2009 was the same: rsssf.org/tablesi/ier09.html says that Derry City's
 * demotion after the season saved Bray (10th) from direct relegation and Galway (8th) from the play-off, so the 9th
 * and the 10th played. The game plays the rule. */
int uk_playout_season(const char *file, int season)
{
    return file && !strcmp(file, "ire_prm") && (season == 2008 || season == 2009);
}

void uk_playout_plan(FinPlan *p)
{
    memset(p, 0, sizeof *p);
    add(p, seed(0), seed(1), 1, FIN_HOST_A);
    p->clubs = 2;
}
