/* The Superliga's play-offs after its split and Norway's play-off by season (0.7.4 slice 15): season_den_plan.c and
 * season_nor_plan.c. The results played are the real ones of the season pages, so the clubs that go down and up must be
 * the real clubs. */
#include "season_den_plan.h"
#include "season_nor_plan.h"

#include <stdio.h>
#include <string.h>

static int failed;

static void is(const char *what, long got, long want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s: got %ld, want %ld\n", what, got, want);
    failed = 1;
}

static void text(const char *what, const char *got, const char *want)
{
    if (!strcmp(got, want)) return;
    fprintf(stderr, "FAIL %s: got %s, want %s\n", what, got, want);
    failed = 1;
}

/* A model of the stages: the clubs by source, the winner of each pair, the cup winner. */
typedef struct {
    unsigned src[12], cup, pair[DEN_TIES_MAX][2], wins[16];
    int made, played, nwins;
} Model;

static unsigned m_club(void *c, int src) { return ((Model *)c)->src[src]; }
static int m_out(void *c, unsigned club) { return ((Model *)c)->cup == club; }
static int m_at(void *c, int slot, unsigned *a, unsigned *b)
{
    Model *m = c;
    if (slot >= m->made) return 0;
    *a = m->pair[slot][0], *b = m->pair[slot][1];
    return 1;
}
static int m_result(void *c, int slot, unsigned *w, unsigned *l)
{
    Model *m = c;
    if (slot >= m->played) return 0;
    unsigned a = m->pair[slot][0], b = m->pair[slot][1];
    for (int i = 0; i < m->nwins; i++)
        if (m->wins[i] == 100 * a + b || m->wins[i] == 100 * b + a) {
            *w = m->wins[i] / 100;
            *l = m->wins[i] % 100;
            return 1;
        }
    fprintf(stderr, "FAIL no result of %u v %u\n", a, b);
    failed = 1;
    return 0;
}

/* The result of any pair: the club of the higher number wins. */
static int m_result_high(void *c, int slot, unsigned *w, unsigned *l)
{
    Model *m = c;
    if (slot >= m->played) return 0;
    unsigned a = m->pair[slot][0], b = m->pair[slot][1];
    *w = a > b ? a : b;
    *l = a > b ? b : a;
    return 1;
}

static void play(const DenPlan *p, Model *m, DenState *st)
{
    DenSide s = {m, m_club, m_out, m_at, m_result};
    for (int guard = 0; guard < 30; guard++) {
        season_den_walk(p, &s, st);
        if (st->next >= 0) {
            m->pair[m->made][0] = st->a, m->pair[m->made++][1] = st->b;
        } else if (m->played < m->made) {
            m->played++;
        } else {
            return;
        }
    }
}

/* Clubs: A1 to A4 10 to 13, B1 to B4 20 to 23, X 30, the 7th 31, the 1st Division's 2nd 42 and 3rd 43. */
static Model model(void)
{
    Model m;
    memset(&m, 0, sizeof m);
    for (int i = 0; i < 4; i++) m.src[DEN_A + i] = 10u + (unsigned)i, m.src[DEN_B + i] = 20u + (unsigned)i;
    m.src[DEN_X] = 30, m.src[DEN_P7] = 31, m.src[DEN_F2] = 42, m.src[DEN_F3] = 43;
    return m;
}

static void win(Model *m, unsigned winner, unsigned loser) { m->wins[m->nwins++] = 100u * winner + loser; }

/* 1 when the tie of the two clubs is made, a at home first. */
static int tie(const Model *m, unsigned a, unsigned b)
{
    for (int i = 0; i < m->made; i++)
        if (m->pair[i][0] == a && m->pair[i][1] == b) return 1;
    return 0;
}

static void season_2016(void)
{
    DenPlan p;
    DenState st;
    is("2016 plan", season_den_plan(2016, 14, &p), 1);
    Model m = model();
    /* A: Randers, OB, Horsens, Esbjerg; B: Silkeborg, AaB, AGF, Viborg; X Midtjylland; Vendsyssel 2nd, Helsingør 3rd. */
    win(&m, 10, 21), win(&m, 11, 20), win(&m, 22, 13), win(&m, 23, 12);     /* Randers, OB, AGF, Viborg */
    win(&m, 10, 11), win(&m, 22, 23), win(&m, 12, 13);                      /* Randers, AGF, Horsens */
    win(&m, 30, 10), win(&m, 43, 23), win(&m, 12, 42);                      /* Midtjylland, Helsingør, Horsens */
    m.src[DEN_X] = 0;                                                       /* the cup final comes late */
    play(&p, &m, &st);
    is("2016 without X yet", m.made, 9);
    is("2016 X open", st.open, 1);
    m.src[DEN_X] = 30;
    play(&p, &m, &st);
    is("2016 ties", m.made, 10);
    is("2016 open", st.open, 0);
    is("2016 Esbjerg v AGF", tie(&m, 13, 22), 1);
    is("2016 Midtjylland v Randers", tie(&m, 30, 10), 1);
    is("2016 Helsingør v Viborg", tie(&m, 43, 23), 1);
    is("2016 Horsens v Vendsyssel", tie(&m, 12, 42), 1);
    DenSide s = {&m, m_club, m_out, m_at, m_result};
    /* The European rank, the cup and the 1st Division's order can read otherwise later: the made ties stand. */
    m.src[DEN_X] = 35, m.src[DEN_F2] = 45, m.src[DEN_F3] = 46, m.cup = 30;
    season_den_walk(&p, &s, &st);
    is("2016 a later X", st.open * 100 + st.slots, 10);
    is("2016 the final's winner", st.win[p.final], 30);
    is("2016 down 1 Esbjerg", season_den_source(&s, &st, p.down[0]), 13);
    is("2016 down 2 Viborg", season_den_source(&s, &st, p.down[1]), 23);
    is("2016 down 3 Vendsyssel stays", season_den_source(&s, &st, p.down[2]), 42);
}

static void season_2018(void)
{
    DenPlan p;
    DenState st;
    is("2018 plan", season_den_plan(2018, 14, &p), 1);
    Model m = model();
    /* A: AGF, SønderjyskE, Horsens, Vejle; B: Randers, AaB, Vendsyssel, Hobro; Viborg 2nd, Lyngby 3rd. */
    win(&m, 10, 21), win(&m, 20, 11), win(&m, 12, 22), win(&m, 23, 13), win(&m, 20, 10), win(&m, 30, 20);
    win(&m, 43, 22), win(&m, 23, 42);
    play(&p, &m, &st);
    DenSide s = {&m, m_club, m_out, m_at, m_result};
    is("2018 ties", m.made, 8);
    is("2018 Lyngby v Vendsyssel", tie(&m, 43, 22), 1);
    is("2018 Hobro v Viborg", tie(&m, 23, 42), 1);
    is("2018 down Vejle", season_den_source(&s, &st, p.down[0]), 13);
    is("2018 down Vendsyssel", season_den_source(&s, &st, p.down[1]), 22);
}

static void season_2019(void)
{
    DenPlan p;
    DenState st;
    is("2019 plan", season_den_plan(2019, 14, &p), 1);
    Model m = model();
    /* A: OB, SønderjyskE (cup winner), Lyngby, Silkeborg; B: Horsens, Randers, Hobro, Esbjerg. Horsens goes on. */
    m.cup = 11;
    win(&m, 10, 21), win(&m, 12, 22), win(&m, 10, 20), win(&m, 30, 10);
    play(&p, &m, &st);
    DenSide s = {&m, m_club, m_out, m_at, m_result};
    is("2019 ties (one not played)", m.made, 4);
    is("2019 no match", st.slot[1], -2);
    is("2019 OB v Horsens", tie(&m, 10, 20), 1);
    is("2019 Silkeborg down", season_den_source(&s, &st, p.down[0]), 13);
    is("2019 Esbjerg down", season_den_source(&s, &st, p.down[1]), 23);
    is("2019 Hobro down", season_den_source(&s, &st, p.down[2]), 22);
    is("2019 AGF keeps the place", st.win[p.final], 30);
}

/* One step of a season: the day's update makes the next tie, or the next made tie ends. 0 at the end. */
static int one_step(const DenPlan *p, Model *m, DenState *st)
{
    DenSide s = {m, m_club, m_out, m_at, m_result_high};
    memset(st, 0xa5, sizeof *st);                   /* nothing is kept outside the stages */
    season_den_walk(p, &s, st);
    if (st->next >= 0) m->pair[m->made][0] = st->a, m->pair[m->made++][1] = st->b;
    else if (m->played < m->made) m->played++;
    else return 0;
    return 1;
}

/* A save between ties (P28, P34, P35). A load keeps only the stages with their clubs and results (League save 0x6891c0),
 * and a later day can read the championship club, the 7th, the cup winner and the 1st Division's clubs anew. At each step
 * of the season the game is "saved": the places of the ties that are made read another club from then on. The ties, the
 * results and the clubs that go down must be those of the season without a save. */
static void save_between(int season, int n, unsigned cup)
{
    DenPlan p;
    DenState st, after;
    is("save: plan", season_den_plan(season, n, &p), 1);
    Model whole = model();
    whole.cup = cup;
    int steps = 0;
    while (steps < 60 && one_step(&p, &whole, &st)) steps++;
    is("save: the season ends", steps > 0 && steps < 60, 1);
    for (int save = 0; save <= steps; save++) {
        Model m = model();
        m.cup = cup;
        for (int k = 0; k < 60; k++) {
            if (k >= save) {
                DenSide s = {&m, m_club, m_out, m_at, m_result_high};
                season_den_walk(&p, &s, &st);
                for (int t = 0; t < p.n; t++) {
                    if (st.slot[t] < 0) continue;
                    if (p.t[t].first == DEN_X) m.src[DEN_X] = 33;
                    if (p.t[t].second == DEN_P7) m.src[DEN_P7] = 34;
                    if (p.t[t].first == DEN_F3) m.src[DEN_F3] = 46;
                    if (p.t[t].second == DEN_F2) m.src[DEN_F2] = 45;
                }
            }
            if (!one_step(&p, &m, &st)) break;
        }
        is("save: ties", m.made, whole.made);
        for (int i = 0; i < whole.made; i++) {
            is("save: first", m.pair[i][0], whole.pair[i][0]);
            is("save: second", m.pair[i][1], whole.pair[i][1]);
        }
        DenSide a = {&m, m_club, m_out, m_at, m_result_high}, w = {&whole, m_club, m_out, m_at, m_result_high};
        season_den_walk(&p, &a, &after);
        season_den_walk(&p, &w, &st);
        is("save: open", after.open, 0);
        for (int t = 0; t < p.n; t++) {
            is("save: slot", after.slot[t], st.slot[t]);
            is("save: winner", after.win[t], st.win[t]);
            is("save: loser", after.lose[t], st.lose[t]);
        }
        for (int d = 0; d < p.ndown; d++)
            is("save: down", season_den_source(&a, &after, p.down[d]), season_den_source(&w, &st, p.down[d]));
    }
}

int main(void)
{
    DenPlan p;
    for (int y = 2016; y <= 2019; y++) save_between(y, 14, 0), save_between(y, 14, 11);
    for (int y = 2020; y <= 2021; y++) save_between(y, 12, 0);
    char buf[240];
    is("2015 none", season_den_plan(2015, 12, &p), 0);
    is("2016 of 12 none", season_den_plan(2016, 12, &p), 0);
    season_2016();
    season_2018();
    season_2019();
    for (int y = 2020; y <= 2030; y++) {
        is("2020 on", season_den_plan(y, 12, &p), 1);
        text("2020 text", season_den_text(&p, buf, sizeof buf), "0=Xv7.1");
    }
    is("2020 europe clubs", season_den_clubs(&p, DEN_EUROPE), 2);
    season_den_plan(2017, 14, &p);
    is("2017 europe clubs", season_den_clubs(&p, DEN_EUROPE), 5);
    is("2017 relegation clubs", season_den_clubs(&p, DEN_RELEGATION), 4);
    text("2017 text", season_den_text(&p, buf, sizeof buf),
         "0=B2vA1.2,1=A2vB1.2,2=A4vB3.2,3=B4vA3.2,4=W0vW1.2s,5=W2vW3.2s,6=L2vL3.2s,7=XvW4.1,8=F3vL5.2,9=W6vF2.2");
    /* No championship-round club with a place (no access list), then the cup winner as the winner of the two groups' ties. */
    {
        season_den_plan(2018, 14, &p);
        Model m = model();
        DenState st;
        m.src[DEN_X] = DEN_NONE;
        win(&m, 10, 21), win(&m, 20, 11), win(&m, 12, 22), win(&m, 23, 13), win(&m, 20, 10), win(&m, 43, 22), win(&m, 23, 42);
        play(&p, &m, &st);
        is("no X: the other ties", m.made, 7);
        is("no X: all resolved", st.open, 0);
    }
    {
        season_den_plan(2020, 12, &p);
        Model m = model();
        DenState st;
        win(&m, 31, 30);
        play(&p, &m, &st);
        m.src[DEN_X] = 33, m.src[DEN_P7] = 34, m.cup = 31;
        DenSide s = {&m, m_club, m_out, m_at, m_result};
        season_den_walk(&p, &s, &st);
        is("2020 a later X", (long)st.win[0] * 10 + st.open, 310);
    }
    {
        season_den_plan(2020, 12, &p);
        Model m = model();
        DenState st;
        m.src[DEN_X] = DEN_NONE;
        play(&p, &m, &st);
        is("2020 no X", m.made * 10 + st.open, 0);
    }
    NorPlan n;
    is("Norway 2007", season_nor_plan(2007, &n), 0);
    is("Norway 2010", season_nor_plan(2010, &n), 0);
    for (int y = 2008; y <= 2028; y++) {
        if (!season_nor_plan(y, &n)) continue;
        is("Norway lower", n.lower, y <= 2009 ? 3 : 4);
        is("Norway rounds", n.rounds, y <= 2009 ? 2 : y <= 2017 ? 3 : 4);
        int left = 0;
        for (int r = 0; r < n.rounds; r++) {
            is("Norway round", n.clubs[r], left + n.add[r]);
            left = n.ties[r];
        }
        is("Norway one winner", left, 1);
    }
    season_nor_plan(2009, &n);
    text("Norway 2009", season_nor_text(&n, 0, buf, sizeof buf), "Uv5.1a,3v4.1a,W0vW1.2a");
    season_nor_plan(2012, &n);
    text("Norway 2012", season_nor_text(&n, 0, buf, sizeof buf), "3v6.1a,4v5.1a,W0vW1.1a,W2vU.2d");
    season_nor_plan(2019, &n);
    text("Norway 2019", season_nor_text(&n, 1, buf, sizeof buf), "5v6.1a,4vW0.1a,3vW1.1a,W2vU.1n");
    return failed;
}
