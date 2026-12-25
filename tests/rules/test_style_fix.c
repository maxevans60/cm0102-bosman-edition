/* The rule of the manager style fix (issue 289 slice 5, src/recomp_rt/win/style_fix_rule.c): a copy from the
 * first-day list by reputation band. */
#include "style_fix.h"

#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

#define ROW 0x44
#define A 0x0e
#define D 0x13
#define M 0x1b
#define P 0x1f

static unsigned seed = 1;
static int rnd(int n) { seed = seed * 1103515245u + 12345u; return n > 0 ? (int)((seed >> 16) % (unsigned)n) : 0; }

/* A random source that logs each draw and gives back a set answer. */
static int answer, draws, last_n;
static int fixed(int n)
{
    draws++;
    last_n = n;
    return answer < n ? answer : n - 1;
}

static void record(uint8_t *r, int ability, int value)
{
    memset(r, 0, ROW);
    r[4] = (uint8_t)ability;
    r[A] = r[D] = r[M] = r[P] = (uint8_t)value;
}

static StyleFixPerson person(uint8_t *r, uint8_t marks, int reputation, const StyleFirstDay *list, uint32_t n)
{
    StyleFixPerson p = {r, marks, reputation, list, n};
    return p;
}

static void bands(void)
{
    CHECK(style_band(-5) == 0 && style_band(0) == 0 && style_band(999) == 0 && style_band(1000) == 1);
    CHECK(style_band(6250) == 6 && style_band(8999) == 8 && style_band(9000) == 9 && style_band(10000) == 9);
    CHECK(style_band(32767) == 9);
    StyleFirstDay list[] = {{2, 5, 5, 5}, {5, 9, 9, 9}, {7, 15, 15, 15}, {7, 16, 16, 16}};
    CHECK(style_fix_draw_band(list, 4, 2) == 2 && style_fix_draw_band(list, 4, 7) == 7);
    CHECK(style_fix_draw_band(list, 4, 3) == 2);             /* nearest: 2 is 1 away, 5 is 2 away */
    CHECK(style_fix_draw_band(list, 4, 4) == 5);
    CHECK(style_fix_draw_band(list, 4, 6) == 5);             /* a tie (5 and 7): the lower one */
    CHECK(style_fix_draw_band(list, 4, 9) == 7 && style_fix_draw_band(list, 4, 0) == 2);
    CHECK(style_fix_draw_band(list, 0, 4) == -1);
}

/* One person gives all three values, as he has them, from the band of the club. */
static void same_person(void)
{
    StyleFirstDay list[] = {{3, 4, 5, 6}, {6, 11, 12, 13}, {6, 17, 2, 19}, {3, 7, 8, 9}, {6, 20, 1, 14}};
    uint8_t r[ROW];
    for (int k = 0; k < 3; k++) {
        record(r, 100, 0);
        StyleFixPerson p = person(r, 0, 6500, list, 5);
        answer = k;
        draws = 0;
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, fixed) == STYLE_FIX_DONE);
        CHECK(draws == 1 && last_n == 3);                     /* one draw among the 3 people of band 6 */
        const StyleFirstDay *want = &list[k == 0 ? 1 : k == 1 ? 2 : 4];
        CHECK(r[A] == want->attacking && r[D] == want->directness && r[P] == want->pressing);
        CHECK(r[M] == 0 && r[4] == 100);                      /* Motivating and ability stay */
    }
    /* Many draws: every value set is one person's set. */
    for (int k = 0; k < 2000; k++) {
        record(r, 50, 10);
        StyleFixPerson p = person(r, 0, 3100, list, 5);
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, rnd) == STYLE_FIX_DONE);
        CHECK((r[A] == 4 && r[D] == 5 && r[P] == 6) || (r[A] == 7 && r[D] == 8 && r[P] == 9));
    }
}

/* No ability term: the value is the person's value at any ability; the band decides. */
static void no_ability(void)
{
    StyleFirstDay list[] = {{1, 9, 9, 9}, {8, 16, 14, 12}, {8, 3, 4, 5}};
    for (int ability = 1; ability <= 200; ability += 199) {
        uint8_t r[ROW];
        record(r, ability, 3);
        StyleFixPerson p = person(r, 0, 8200, list, 3);
        answer = 0;
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, fixed) == STYLE_FIX_DONE);
        CHECK(r[A] == 16 && r[D] == 14 && r[P] == 12 && last_n == 2);
        record(r, ability, 3);
        p = person(r, 0, 1500, list, 3);
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, fixed) == STYLE_FIX_DONE);
        CHECK(r[A] == 9 && r[D] == 9 && r[P] == 9);
        record(r, ability, 3);
        p = person(r, 0, 5000, list, 3);                     /* band 5: 1 is 4 away, 8 is 3 away */
        answer = 1;
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, fixed) == STYLE_FIX_DONE && last_n == 2);
        CHECK(r[A] == 3 && r[D] == 4 && r[P] == 5);
    }
}

/* A researched value stays; the others come from the same person. */
static void researched(void)
{
    StyleFirstDay list[] = {{4, 15, 16, 17}};
    for (int marks = 0; marks < 16; marks++) {
        uint8_t r[ROW];
        record(r, 100, 7);
        StyleFixPerson p = person(r, (uint8_t)marks, 4500, list, 1);
        draws = 0;
        answer = 0;
        int why = style_fix_refill(&p, 1, 0, 0, 0, fixed);
        if ((marks & STYLE_FIX_BITS) == STYLE_FIX_BITS) {
            CHECK(why == STYLE_FIX_RESEARCHED && draws == 0);
        } else {
            CHECK(why == STYLE_FIX_DONE && draws == 1);
        }
        CHECK(r[A] == (marks & 1 ? 7 : why ? 7 : 15));
        CHECK(r[D] == (marks & 2 ? 7 : why ? 7 : 16));
        CHECK(r[P] == (marks & 8 ? 7 : why ? 7 : 17));
        CHECK(r[M] == 7);
    }
}

/* Who is left alone, with no draw and no change. */
static void left_alone(void)
{
    StyleFirstDay list[] = {{4, 15, 16, 17}};
    uint8_t r[ROW], before[ROW];
    record(r, 100, 7);
    memcpy(before, r, ROW);
    StyleFixPerson p = person(r, 0, 4500, list, 1);
    draws = 0;
    CHECK(style_fix_refill(&p, 0, 0, 0, 0, fixed) == STYLE_FIX_NO_MARKS);
    CHECK(style_fix_refill(&p, 1, 1, 0, 0, fixed) == STYLE_FIX_HUMAN);
    CHECK(style_fix_refill(&p, 1, 0, 1, 0, fixed) == STYLE_FIX_NATIONAL);
    CHECK(style_fix_refill(&p, 1, 0, 0, 1, fixed) == STYLE_FIX_SHARED);
    p = person(r, 0, 4500, list, 0);
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, fixed) == STYLE_FIX_NO_LIST);
    p = person(r, 0, 4500, NULL, 0);
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, fixed) == STYLE_FIX_NO_LIST);
    p = person(NULL, 0, 4500, list, 1);
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, fixed) == STYLE_FIX_NO_RECORD);
    CHECK(draws == 0 && !memcmp(r, before, ROW));
}

static void repair_due(void)
{
    enum { POS = STYLE_REPAIR_POSITIONING, S = STYLE_REPAIR_STYLE };
    CHECK(style_fix_repair_due(0, 0, 0, 1) == POS);
    CHECK(style_fix_repair_due(0, 1, 0, 1) == (POS | S));
    CHECK(style_fix_repair_due(1, 1, 0, 1) == S);          /* the Positioning repair ran: the refill alone */
    CHECK(style_fix_repair_due(1, 1, 1, 1) == 0);          /* both ran: no button */
    CHECK(style_fix_repair_due(1, 0, 0, 1) == 0);          /* option off: no refill */
    CHECK(style_fix_repair_due(0, 1, 1, 1) == POS);
    CHECK(style_fix_repair_due(1, 1, 0, 0) == 0);          /* no marks: the refill cannot run */
    CHECK(style_fix_repair_due(0, 1, 0, 0) == POS);
    for (int k = 0; k < 16; k++) {
        int pos = k & 1, on = k >> 1 & 1, done = k >> 2 & 1, marks = k >> 3 & 1;
        CHECK(style_fix_repair_due(pos, on, done, marks) == ((pos ? 0 : POS) | (on && !done && marks ? S : 0)));
    }
    /* The confirm names what runs. */
    CHECK(strstr(style_fix_confirm_text(1, 0), "Turn on") && strstr(style_fix_confirm_text(1, POS | S), "Turn on"));
    CHECK(strstr(style_fix_confirm_text(0, POS), "Positioning") && !strstr(style_fix_confirm_text(0, POS), "manager"));
    CHECK(strstr(style_fix_confirm_text(0, S), "manager") && !strstr(style_fix_confirm_text(0, S), "Positioning"));
    CHECK(strstr(style_fix_confirm_text(0, POS | S), "manager") && strstr(style_fix_confirm_text(0, POS | S), "Positioning"));
    CHECK(strstr(style_fix_confirm_text(0, S), "Researched styles stay") &&
          strstr(style_fix_confirm_text(0, POS | S), "Researched styles stay"));
    for (int d = 0; d < 4; d++) CHECK(strlen(style_fix_confirm_text(d == 0, d)) < 256);
}

int main(void)
{
    bands();
    same_person();
    no_ability();
    researched();
    left_alone();
    repair_due();
    if (fails) printf("%d checks failed\n", fails);
    else printf("style fix: all checks passed\n");
    return fails != 0;
}
