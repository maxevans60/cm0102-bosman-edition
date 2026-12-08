/* Every form of season_bra_form_table.c played with the pure code (0.7.4 slice 21c): each stage gets its clubs, its ties or
 * fixtures, the season has a champion and its clubs down, all different, and the match days fit 14 January to 10 May.
 * The stages run in waves (F122), as the game makes them. */
#include "season_bra_form.h"
#include "season_cup_forms.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define DAYS 33     /* Sundays and Wednesdays of 14 January to 10 May: 33 or 34 */

static int fails, quiet;
static void fail(const BraForm *f, const char *what, int k)
{
    if (!quiet) printf("%s %d: %s %d\n", f->uf, f->season + 1, what, k);
    fails++;
}

/* One stage played: 0 a fault. */
static int play_stage(const BraForm *f, BraSeason *s, int i, int *days)
{
    static BraPlan p;
    const BraStage *st = &f->stage[i];
    BraPlayed *q = &s->stage[i];
    if (season_bra_form_when(f, s, i) < 0) {
        fail(f, "no club in the condition of stage", i);
        return 0;
    }
    if ((q->n = season_bra_form_clubs(f, s, i, q->club)) < 2) {
        fail(f, "no clubs in stage", i);
        return 0;
    }
    if (st->kind == BRA_TABLE) {
        int rounds = season_bra_form_plan(st, q->n, &p);
        if (rounds < 1) fail(f, "no fixtures in stage", i);
        *days = rounds;
        memcpy(q->order, q->club, sizeof q->order);
        for (int k = q->n - 1; k > 0; k--) {
            int j = rand() % (k + 1), t = q->order[k];
            q->order[k] = q->order[j], q->order[j] = t;
        }
        for (int k = 0; k < q->n; k++) q->points[q->order[k]] = 3 * (q->n - k);
    } else {
        int lots[BRA_TIES_MAX] = {0}, home[BRA_TIES_MAX], away[BRA_TIES_MAX], better[BRA_TIES_MAX];
        int t = season_bra_form_ties(f, s, i, lots, home, away, better);
        if (t * 2 != q->n) {
            fail(f, "no ties in stage", i);
            return 0;
        }
        *days = st->legs;
        for (int k = 0; k < t; k++) {
            int w = rand() % 2;
            q->win[k] = w ? home[k] : away[k], q->lose[k] = w ? away[k] : home[k];
        }
    }
    return 1;
}

/* The stages in waves, as the game makes them (season_bra_form_wave): a wave takes the days of its longest stage. Every
 * stage is played once, and the stages of a wave share no club. */
static void play(const BraForm *f)
{
    BraSeason s;
    BraLinks l;
    memset(&s, 0, sizeof s);
    season_bra_form_links(f, &l);
    int days = 0, wave[BRA_STAGES_MAX], n;
    if (!play_stage(f, &s, 0, &days)) return;
    s.stage[0].done = 1;
    while ((n = season_bra_form_wave(f, &l, &s, 0, wave)) > 0) {
        int most = 0, in[BRA_CLUBS_MAX] = {0};
        for (int k = 0; k < n; k++) {
            int d = 0, i = wave[k];
            if (s.stage[i].done) fail(f, "stage played twice", i);
            if (!play_stage(f, &s, i, &d)) return;
            for (int c = 0; c < s.stage[i].n; c++)
                if (in[s.stage[i].club[c]]++) fail(f, "a club in two stages of a wave, stage", i);
            if (d > most) most = d;
        }
        for (int k = 0; k < n; k++) s.stage[wave[k]].done = 1;
        days += most;
    }
    for (int i = 0; i < f->stages; i++)
        if (!s.stage[i].done) fail(f, "stage never played", i);
    int c = season_bra_form_champion(f, &s), seen = 0;
    if (c < 0) fail(f, "no champion", 0);
    if (season_bra_form_runner_up(f, &s) == c) fail(f, "the runner-up is the champion", c);
    for (int k = 0; k < f->downs; k++) {
        int d = season_bra_form_down(f, &s, k);
        if (d < 0 || (seen & (1 << d))) fail(f, "club down", k + 1);
        if (d >= 0) seen |= 1 << d;
    }
    if (days > DAYS) fail(f, "match days", days);
}

/* Forms with a fault that the play must find: one club twice in a tie, one club down twice, a condition on a skipped
 * stage. */
#define R(s, w, n) {s, BRA_##w, n, 0}
#define TABLE(n_) {.name = n_, .kind = BRA_TABLE, .all = 1, .groups = 1, .size = {6}, .in = 1}
#define TIE(n_, ...) {.name = n_, .kind = BRA_TIES, .from_count = 2, .from = {__VA_ARGS__}, .legs = 1}
static const BraForm bad[] = {
    {.uf = "twice", .clubs = 6, .stages = 3, .champions = 1, .champion = {R(2, WIN, 1)},
     .stage = {TABLE("A"), TABLE("B"), TIE("F", R(0, PLACE, 1), R(1, PLACE, 1))}},
    {.uf = "down twice", .clubs = 6, .stages = 2, .champions = 1, .champion = {R(0, PLACE, 1)}, .downs = 2,
     .down = {R(0, LAST, 1), R(1, LAST, 1)}, .stage = {TABLE("A"), TABLE("B")}},
    {.uf = "skipped", .clubs = 6, .stages = 4, .champions = 2, .champion = {R(2, WIN, 1), R(0, PLACE, 1)},
     .stage = {TABLE("A"), TABLE("B"),
               {.name = "F", .kind = BRA_TIES, .from_count = 2, .from = {R(0, PLACE, 1), R(1, PLACE, 1)}, .legs = 1, .when = 1,
                .when_a = R(0, PLACE, 1), .when_b = R(1, PLACE, 1)},
               {.name = "G", .kind = BRA_TIES, .from_count = 2, .from = {R(0, PLACE, 2), R(0, PLACE, 3)}, .legs = 1, .when = 1,
                .when_a = R(2, WIN, 1), .when_b = R(0, PLACE, 2)}}},
};

static int bad_forms(void)
{
    int missed = 0;
    quiet = 1;
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        int before = fails;
        for (int k = 0; k < 400; k++) srand((unsigned)k), play(&bad[i]);
        if (fails == before) printf("the fault of the form \"%s\" was not found\n", bad[i].uf), missed++;
        fails = before;
    }
    quiet = 0;
    return missed;
}

/* F391: a form whose first places of the field are the clubs of a cup (field_cup) names as many clubs as the cup's
 * edition of the same year takes from the state (its S sources, as season_cup_forms_state_clubs picks them first), and
 * its first stage leaves those places out (they enter later, as the real exemption did). The Cearense of 2021 (row
 * bra-668): two clubs, the Copa do Nordeste 2021 takes <SCE.2. Returns the faults. */
static int field_cups(void)
{
    int bad = 0, seen = 0;
    for (int i = 0; i < season_bra_form_count; i++) {
        const BraForm *f = &season_bra_forms[i];
        if (!f->field_cup) continue;
        seen++;
        const CupForm *c = season_cup_form(f->field_cup, f->season + 1);
        int places = 0;
        for (int k = 0; c && k < c->steps; k++)
            for (int x = 0; x < c->step[k].srcs; x++) {
                const CupFormSrc *src = &c->step[k].src[x];
                for (int y = 0; src->kind == 'S' && y < src->state_count; y++)
                    if (!strncasecmp(src->states[y], f->uf, 2)) places += src->count;
            }
        if (!c || places != f->field_cup_clubs) {
            printf("%s %d: %s takes %d clubs of the state, the form names %d\n", f->uf, f->season + 1, f->field_cup, places,
                   f->field_cup_clubs);
            bad++;
        }
        const BraStage *a = &f->stage[0];
        for (int k = 0; k < a->from_count; k++)
            if (a->from[k].stage == BRA_FIELD && a->from[k].what == BRA_PLACE && a->from[k].a <= f->field_cup_clubs) {
                printf("%s %d: the first stage takes @.%d, a club of %s\n", f->uf, f->season + 1, a->from[k].a, f->field_cup);
                bad++;
            }
    }
    if (seen != 5) printf("%d forms with a field cup, want 5 (field-cups.tsv)\n", seen), bad++;
    return bad;
}

/* F392: every Paulista and Cearense form has its real first match day (start-days.tsv), in January to March, except
 * the Cearense of 2027, which no source dates yet. Returns the faults. */
static int start_days(void)
{
    int bad = 0, seen = 0;
    for (int i = 0; i < season_bra_form_count; i++) {
        const BraForm *f = &season_bra_forms[i];
        if (strcmp(f->uf, "sp") && strcmp(f->uf, "ce")) continue;
        int undated = !strcmp(f->uf, "ce") && f->season + 1 == 2027;
        if (undated ? f->start_day != 0 : f->start_day < 1 || f->start_day > 90) {
            printf("%s %d: start day %d\n", f->uf, f->season + 1, f->start_day);
            bad++;
        }
        seen += f->start_day > 0;
    }
    if (seen != 38) printf("%d Paulista and Cearense forms with a start day, want 38\n", seen), bad++;
    return bad;
}

int main(void)
{
    int missed = bad_forms() + field_cups() + start_days();
    for (int i = 0; i < season_bra_form_count; i++)
        for (int k = 0; k < 400; k++) {
            int before = fails;
            srand((unsigned)(1000 * i + k));
            play(&season_bra_forms[i]);
            if (fails > before) break;
        }
    printf("%d forms, %d faults\n", season_bra_form_count, fails);
    return fails || missed;
}
