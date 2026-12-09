/* The forms of the new league and regional cups (0.7.4 slice 26, season_cup_forms.h): the parser, the match lists and
 * every row. */
#include "season_cup_forms.h"

#include <stdio.h>
#include <string.h>

static int bad;

static void check(int ok, const char *what)
{
    if (!ok) printf("FAIL: %s\n", what), bad++;
}

/* Every club plays once a day at most, meets the clubs that the form gives, and has at most a difference in home
 * matches that the count allows. */
static int test_rnd(int k, void *ctx)
{
    static unsigned x = 12345;
    (void)ctx;
    x = x * 1103515245u + 12345u;
    return (int)((x >> 8) % (unsigned)k);
}

static void list_check(char kind, int n, int groups, int meetings, int days)
{
    static CupFormList l;
    int meet[32][32] = {{0}}, home[32] = {0}, all[32] = {0}, ok = 1;
    char what[120];
    snprintf(what, sizeof what, "list %c of %d clubs in %d groups, %d meetings", kind, n, groups, meetings);
    if (season_cup_form_list(kind, n, groups, meetings, &l) != days) {
        check(0, what);
        return;
    }
    for (int d = 0; d < l.days; d++) {
        int used[32] = {0};
        ok &= l.matches[d] == n / 2;
        for (int i = 0; i < l.matches[d]; i++) {
            int a = l.home[d][i], b = l.away[d][i];
            ok &= a != b && a >= 0 && b >= 0 && a < n && b < n && !used[a] && !used[b];
            used[a] = used[b] = 1;
            meet[a][b]++, home[a]++, all[a]++, all[b]++;
        }
    }
    for (int a = 0; a < n; a++) {
        int cross = 0;
        for (int b = 0; b < n; b++) {
            int ga = season_cup_form_group_of(kind, groups, a), gb = season_cup_form_group_of(kind, groups, b);
            int m = meet[a][b] + meet[b][a];
            if (a == b) continue;
            if (kind == 'S') ok &= m == meetings;
            if (kind == 'C') ok &= m == (ga / 2 == gb / 2 && ga != gb ? meetings : 0);
            if (kind == 'Z' && ga == gb) ok &= m == meetings;
            if (kind == 'Z' && ga != gb) cross += m;
        }
        if (kind == 'Z') ok &= cross == 1;
        ok &= all[a] == all[0];
        int diff = 2 * home[a] - all[a];
        ok &= diff >= -2 && diff <= 2;
    }
    check(ok, what);
}

int main(void)
{
    static CupForm f;
    char err[120];
    for (int i = 0; i < 2 * season_cup_form_row_count; i++) {
        const CupFormRow *r = &season_cup_form_rows[i / 2];
        const char *form = i % 2 ? r->late : r->form;       /* the late form of a row too */
        if (!form) continue;
        char what[200];
        int ok = season_cup_form_parse(form, &f, err, sizeof err);
        snprintf(what, sizeof what, "%s %d: %s", r->file, r->from, ok ? "" : err);
        check(ok, what);
        if (!ok) continue;
        long last = -100000;
        for (int k = 0; k < f.steps; k++) {
            const CupFormStep *s = &f.step[k];
            int in = 0;
            for (int d = 0; d < s->days; d++) {
                long day = season_cup_form_abs(&s->day[d], r->from);
                snprintf(what, sizeof what, "%s %d step %d: day %d is not after the one before", r->file, r->from, k + 1, d + 1);
                check(day > last, what);
                last = day;
            }
            for (int x = 0; x < s->srcs; x++) {
                const CupFormSrc *c = &s->src[x];
                if (c->kind == 'w' || c->kind == 'l') in += f.step[c->step].clubs / 2;
                else if (c->kind == 'g') in += c->group >= 0 ? 1 : f.step[c->step].groups;
                else if (c->kind == 'b' || c->kind == 'S' || c->kind == 'N' || c->kind == 'F') in += c->count;
                else if (strchr("DOURT", c->kind)) in += c->from ? c->to - c->from + 1 : 1000;
                else in++;
                /* A label of a source is one of the real clubs of the edition (L33), and the page gives no more of them than
                 * the places of the sources with that label, or a few more (a page that counts itself otherwise). */
                if (c->label) {
                    int real = -1;
                    for (int n = 0; n < season_cup_form_entry_count; n++) {
                        const CupFormEntry *e = &season_cup_form_entries[n];
                        if (!strcmp(e->file, r->file) && e->edition == r->from && e->label == c->label) real = e->real;
                    }
                    snprintf(what, sizeof what, "%s %d: no real clubs with the label %c", r->file, r->from, c->label);
                    check(real > 0 || (c->kind == 'F' && c->count <= 2), what);
                }
                if (c->kind == 'w' || c->kind == 'l') check(f.step[c->step].kind == 'K', r->file);
                if (c->kind == 'g' || c->kind == 'b') check(f.step[c->step].kind != 'K', r->file);
            }
            snprintf(what, sizeof what, "%s %d step %d: the sources give %d clubs of %d", r->file, r->from, k + 1, in, s->real);
            check(in >= 1000 || in == s->real, what);
            if (strchr("CZS", s->kind)) {
                static CupFormList l;
                snprintf(what, sizeof what, "%s %d step %d: its matches", r->file, r->from, k + 1);
                int days = season_cup_form_list(s->kind, s->clubs, s->groups, s->meetings, &l);
                check(days > 0 && days <= s->days, what);
            }
        }
    }
    list_check('S', 16, 1, 1, 15);
    list_check('C', 16, 2, 1, 8);
    list_check('C', 12, 2, 1, 6);
    list_check('C', 20, 4, 1, 5);
    list_check('Z', 26, 2, 1, 13);
    list_check('Z', 28, 2, 1, 14);
    check(!season_cup_form_parse("K16 @1.1 <F16", &f, err, sizeof err), "no final");
    check(!season_cup_form_parse("G4x4 @1.1,2.1 <F16|K2 @3.1", &f, err, sizeof err), "too few days");
    check(!season_cup_form_parse("K2 <F2", &f, err, sizeof err), "no dates");
    check(season_cup_form_parse("K100 @1.2 P <F100|K64 @1.3 P <w <F14|K2 @1.4 P", &f, err, sizeof err), err);
    int fresh[CUP_FORM_STEPS] = {40, 14, 0};
    CupFormPlan plan;
    check(season_cup_form_plan(&f, fresh, &plan) == 2 && plan.slot[0] == -1 && plan.clubs[1] == 54,
          "40 of 100 clubs: the first round is not played");
    fresh[0] = 60;
    check(season_cup_form_plan(&f, fresh, &plan) == 3 && plan.clubs[1] == 64, "60 of 100 clubs: 10 ties and 40 byes");
    check(season_cup_form_ties(100, 60) == 10 && season_cup_form_ties(64, 64) == 32, "ties");
    for (int y = 1999; y < 2030; y++)
        for (int m = 0; m < 12; m++) {
            CupFormDay d = {28, (int8_t)m, 0};
            int yy, mm, dd;
            season_cup_form_date(season_cup_form_abs(&d, y), &yy, &mm, &dd);
            check(yy == y && mm == m && dd == 28, "dates");
        }
    /* The real clubs by name (L33): HJK and IFK Mariehamn are in group A of the Liigacup of 2024, AC Oulu in B; a name of a
     * database finds the club, a part of a name does not. */
    int hjk = season_cup_form_club('F', "HJK Helsinki"), ifk = season_cup_form_club('F', "IFK Mariehamn");
    int oulu = season_cup_form_club('F', "AC Oulu"), list[300];
    check(hjk >= 0 && hjk == season_cup_form_club('F', "Helsingin Jalkapalloklubi") && ifk >= 0 && oulu >= 0, "names");
    check(season_cup_form_club('F', "HJK") < 0 && season_cup_form_club('A', "HJK Helsinki") < 0, "a part of a name");
    check(season_cup_form_names("new_fin_lge_cup", 2024, 'a', hjk) && season_cup_form_names("new_fin_lge_cup", 2024, 0, ifk) &&
              !season_cup_form_names("new_fin_lge_cup", 2024, 'a', oulu), "the groups of 2024");
    check(season_cup_form_together("new_fin_lge_cup", hjk, ifk) > season_cup_form_together("new_fin_lge_cup", hjk, oulu), "together");
    int named = season_cup_form_named("new_bra_nordeste", 2002, 0, list, 300);
    check(named == 16, "the 16 clubs of the Copa do Nordeste of 2002 are in the databases");
    check(season_cup_form_nation("new_aus_cup") == 'U' && !season_cup_form_nation("new_por_lge_cup"), "nations");
    /* The Australia Cup of 2015: 8 preliminary rounds, 639 clubs in them (the page: 648 with 9 of the A-League). */
    const CupForm *aus = season_cup_form("new_aus_cup", 2015), *late = season_cup_form_at("new_aus_cup", 2015, 1);
    int in = 0;
    for (int k = 0; aus && k < aus->steps; k++)
        for (int x = 0; x < aus->step[k].srcs; x++)
            if (aus->step[k].src[x].kind == 'F' && k < 8) in += aus->step[k].src[x].count;
    check(aus && aus->steps == 13 && in == 638 && late && late->steps == 5, "the Australia Cup of 2015");
    CupFormDay d = {1, 0, 0};
    check(season_cup_form_abs(&d, 2000) == 0 && season_cup_form_abs(&d, 2001) == 366, "1 January 2000 is day 0");
    char key[40];
    season_cup_form_step_key(&f.step[0], key, sizeof key);
    check(!strcmp(key, "K100l1P"), key);
    /* F137: the League Cup of 2022 after a played season: step 1 gets 29 clubs of 28 (one second team fewer in division
     * 2). The club that its draw leaves out leaves the list; the same club as a new club of another step stays. */
    {
        uint8_t l[6 * 5] = {0};
        uint32_t clubs[5] = {0x1000, 0x2000, 0x3000, 0x4000, 0x2000};
        uint8_t steps[5] = {1, 1, 2, 1, 3};
        for (int i = 0; i < 5; i++) {
            for (int b = 0; b < 4; b++) l[6 * i + b] = (uint8_t)(clubs[i] >> (8 * b));
            l[6 * i + 4] = steps[i] | (i == 1 ? 0x20 : 0);
        }
        uint32_t out[2] = {0x2000, 0x3000};
        int n = season_cup_form_leave_out(l, 5, 0, out, 2);
        check(n == 4 && l[6 * 1 + 1] == 0x30 && l[6 * 1 + 4] == 2 && l[6 * 2 + 1] == 0x40 && l[6 * 3 + 1] == 0x20 &&
                  l[6 * 3 + 4] == 3, "F137: a club left out by the draw of step 1 leaves the list, the others keep their order");
    }
    /* F136: the first step of the Copa do Nordeste of 2021 is on 11 November 2020: its stage is of 2020. A step of the
     * edition's year or the year after keeps the edition's year. */
    {
        const CupForm *ne = season_cup_form("new_bra_nordeste", 2021);
        long first = ne ? season_cup_form_abs(&ne->step[0].day[0], 2021) : 0, second = ne ? season_cup_form_abs(&ne->step[1].day[0], 2021) : 0;
        CupFormDay jan = {20, 0, 1};             /* 20 January of the year after (the Copa Verde of 2020) */
        check(ne && season_cup_form_stage_year(first, 2021) == 2020 && season_cup_form_stage_year(second, 2021) == 2021 &&
                  season_cup_form_stage_year(season_cup_form_abs(&jan, 2020), 2020) == 2020,
              "F136: a round in the year before the edition is a stage of that year");
    }
    /* F326: the Copa do Nordeste of 2026 has 20 places of nine states (BA 3, CE 3, the others 2). A game of a 2016
     * database holds one club of Piauí, so its own sources give 19 clubs and the edition never started. The region of
     * the step names all nine states, and its fill gives the 20th place, so the form can be played. */
    {
        const CupForm *ne = season_cup_form("new_bra_nordeste", 2026);
        CupFormSrc wide;
        int states = ne ? season_cup_form_region(&ne->step[0], &wide) : 0, places = 0, pi = 0, ba = 0;
        for (int x = 0; ne && x < ne->step[0].srcs; x++)
            if (ne->step[0].src[x].kind == 'S') places += ne->step[0].src[x].count;
        for (int i = 0; i < states; i++) pi |= !strcmp(wide.states[i], "PI"), ba |= !strcmp(wide.states[i], "BA");
        int short_by_one[CUP_FORM_STEPS] = {places - 1}, filled[CUP_FORM_STEPS] = {places};
        check(ne && states == 9 && pi && ba && wide.kind == 'S' && places == 20,
              "F326: the region of the Copa do Nordeste of 2026 is its nine states, 20 places");
        check(ne && !season_cup_form_can_play(ne, short_by_one, places - 1) && season_cup_form_can_play(ne, filled, places),
              "F326: 19 clubs cannot play the 2026 form, 20 can");
        const CupForm *k = season_cup_form("new_bra_nordeste", 2025);
        check(k && !season_cup_form_region(&k->step[1], &wide), "F326: a step with no state places has no region");
    }
    /* Issue 192: the Australia Cup's draws and grounds. */
    {
        check(season_cup_form_aus_zone("NNSW", "Broadmeadow Magic") == 'E' && season_cup_form_aus_zone("NT", "x") == 'N' &&
                  season_cup_form_aus_zone("", "Wellington Phoenix") == 'S' &&
                  season_cup_form_aus_zone("", "Melbourne Victory") == 'W' && !season_cup_form_aus_zone("", "Unknown FC"),
              "2021 zones: federations and A-League clubs");
        check(season_cup_form_aus_nz("Wellington Phoenix FC") && season_cup_form_aus_nz("Auckland FC") &&
                  !season_cup_form_aus_nz("Sydney FC"), "the clubs of New Zealand");
        /* 2014 to 2019: 4 pot A, 6 pot B, 22 federation clubs: 4 A v C, 3 B v B, 9 C v C. */
        int kind[32], out[32], ac = 0, bb = 0, cc = 0, seen[32] = {0}, all = 1;
        for (int i = 0; i < 32; i++) kind[i] = i < 4 ? 0 : i < 10 ? 1 : 2;
        check(season_cup_form_kind_pairs('a', 32, kind, test_rnd, NULL, out), "pa: 32 clubs pair");
        for (int t = 0; t < 16; t++) {
            int a = kind[out[2 * t]], b = kind[out[2 * t + 1]];
            ac += (a == 0 && b == 2) || (a == 2 && b == 0), bb += a == 1 && b == 1, cc += a == 2 && b == 2;
        }
        for (int i = 0; i < 32; i++) seen[out[i]]++;
        for (int i = 0; i < 32; i++) all &= seen[i] == 1;
        check(all && ac == 4 && bb == 3 && cc == 9, "pa: 4 pot A v federation, 3 A-League ties, 9 federation ties");
        /* pm with 7 A-League and 9 federation clubs: 3 and 4 ties of their own, one mixed. */
        int mix = 0;
        for (int i = 0; i < 16; i++) kind[i] = i < 7 ? 0 : 1;
        check(season_cup_form_kind_pairs('m', 16, kind, test_rnd, NULL, out), "pm: 16 clubs pair");
        for (int t = 0; t < 8; t++) mix += kind[out[2 * t]] != kind[out[2 * t + 1]];
        check(mix == 1, "pm: one mixed tie");
        const CupForm *k14 = season_cup_form("new_aus_cup", 2014), *k26 = season_cup_form("new_aus_cup", 2026);
        int r32 = k14 ? k14->steps - 5 : 0;
        check(k14 && k14->step[r32].pair == 'a' && k14->step[r32].home == 'f' && k14->step[r32 + 1].pair == 'm',
              "2014: the round of 32 by pots, the round of 16 by kind, the federation club at home");
        check(k26 && k26->step[k26->steps - 6].pair == 'v' && k26->step[k26->steps - 6].day[0].day == 16,
              "2026: the Victorian play-off on 16 June");
    }
    printf("%d forms, %s\n", season_cup_form_row_count, bad ? "FAIL" : "ok");
    return bad != 0;
}
