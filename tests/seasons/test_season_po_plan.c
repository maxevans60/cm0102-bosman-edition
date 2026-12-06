/* The plans of the play-off group and the stage final (0.7.4 slice 4): season_po_plan.c. */
#include "season_po_plan.h"
#include "season_po_shapes.h"

#include <stdio.h>
#include <string.h>

static int failed;

static void same(const char *what, int got, int want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s: got %d, want %d\n", what, got, want);
    failed = 1;
}

static void four(const char *what, const int *order, int n, int w1, int w2, const int want[4])
{
    int out[4] = {-9, -9, -9, -9};
    same(what, season_po_stage_four(order, n, w1, w2, out), 4);
    for (int i = 0; i < 4; i++) {
        char at[96];
        snprintf(at, sizeof at, "%s, tree place %d", what, i);
        same(at, out[i], want[i]);
    }
}

/* A tie of a play-off stage: side k with list slot slot[k], from tie from[k] of round rnd[k] (-1 none). */
static void tie_set(unsigned char *t, const int slot[2], const int from[2], const int rnd[2], int built)
{
    memset(t, 0, SEASON_PO_TIE_SIZE);
    for (int k = 0; k < 2; k++) {
        t[2 * k] = (unsigned char)(slot[k] & 0xff), t[2 * k + 1] = (unsigned char)((slot[k] >> 8) & 0xff);
        t[0x0a + 2 * k] = (unsigned char)(from[k] & 0xff), t[0x0b + 2 * k] = (unsigned char)((from[k] >> 8) & 0xff);
        t[0x0e + 2 * k] = (unsigned char)(rnd[k] & 0xff), t[0x0f + 2 * k] = (unsigned char)((rnd[k] >> 8) & 0xff);
    }
    t[0x34] = (unsigned char)built;
}

int main(void)
{
    /* The texts of the Greek rows gre-pol-cro-63 to -66 (P49), and texts that are no promotion play-off group. */
    same("gre 2009/10", season_po_group_text("3rd-6th: promotion play-off group (one place); 13th-16th: relegation "
                                             "play-out group (one place)"), 1);
    same("gre 2010/11", season_po_group_text("3rd-6th: promotion play-off group"), 1);
    same("gre 2012/13", season_po_group_text("4th-7th: promotion play-off group (one place)"), 1);
    same("a ladder", season_po_group_text("3rd to 6th play off; winner plays the top flight relegation play-off"), 0);
    same("Croatian split group", season_po_group_text("1st of play-off group: promotion play-off"), 0);
    same("no text", season_po_group_text(NULL), 0);
    /* P43: the Turkish row rus-tur-198 (2009/10), one meeting at a neutral venue. */
    const char *tur = "3rd to 6th play a single round robin promotion play-off group at a neutral venue for the third place";
    same("tur 2009/10", season_po_group_text(tur), 1);
    same("tur meetings", season_po_group_meetings(tur), 1);
    same("tur neutral", season_po_group_neutral(tur), 1);
    same("tur rounds", season_po_group_rounds(4, season_po_group_meetings(tur)), 3);
    same("gre meetings", season_po_group_meetings("3rd-6th: promotion play-off group"), 2);
    same("gre neutral", season_po_group_neutral("3rd-6th: promotion play-off group"), 0);

    /* The start points: the Greek seasons of P49 divide by 4; other files and seasons have none. */
    same("gre 2009 divisor", season_po_group_divisor("gre_second", 2009), 4);
    same("gre 2012 divisor", season_po_group_divisor("gre_second", 2012), 4);
    same("gre 2013 divisor", season_po_group_divisor("gre_second", 2013), 0);
    same("gre 2008 divisor", season_po_group_divisor("gre_second", 2008), 0);
    same("other file", season_po_group_divisor("tur_second", 2010), 0);
    /* 2009/10: OFI 62, Ethnikos 53, Panserraikos 52, Pierikos 50 give 3, 1, 1, 0 (the season page's points and starts). */
    int pts[4] = {62, 53, 52, 50}, start[4];
    season_po_group_start(pts, 4, 4, start);
    same("2009/10 OFI", start[0], 3);
    same("2009/10 Ethnikos", start[1], 1);
    same("2009/10 Panserraikos", start[2], 1);
    same("2009/10 Pierikos", start[3], 0);
    season_po_group_start(pts, 4, 0, start);
    same("no divisor", start[0] + start[1] + start[2] + start[3], 0);

    same("group of 4, two meetings", season_po_group_rounds(4, 2), 6);
    same("group of 5, two meetings", season_po_group_rounds(5, 2), 10);
    same("group of 1", season_po_group_rounds(1, 2), 0);
    same("group of 3, one meeting", season_po_group_rounds(3, 1), 3);
    same("group of 8, two meetings", season_po_group_rounds(8, 2), 14);

    /* The days of a knockout (draw, play) from today. A final is drawn the day after the semi-finals' last match and
     * played 3 days after its draw. Before 0.7.4 slice 12b a knockout of 4 with two-leg semi-finals drew its final on
     * day 5 and played it on day 8, the day of the semi-finals' second leg. */
    int draw, play;
    same("ko4 1-leg semis", season_po_knockout_round_days(4, 1, 2, 0, &draw, &play), 1);
    same("ko4 1-leg semis days", draw * 100 + play, 104);
    season_po_knockout_round_days(4, 1, 2, 1, &draw, &play);
    same("ko4 1-leg semis final", draw * 100 + play, 508);
    same("ko4 1-leg semis, 2-leg final total", season_po_knockout_days(4, 1, 2), 12);
    season_po_knockout_round_days(4, 2, 1, 1, &draw, &play);
    same("ko4 2-leg semis final drawn after the second leg", draw > 8, 1);
    same("ko4 2-leg semis final", draw * 100 + play, 912);
    same("ko4 2-leg semis, 1-leg final total", season_po_knockout_days(4, 2, 1), 12);
    same("ko4 2-leg semis, 2-leg final total", season_po_knockout_days(4, 2, 2), 16);
    same("ko2 2 legs total", season_po_knockout_days(2, 1, 2), 8);
    same("ko2 1 leg total", season_po_knockout_days(2, 1, 1), 4);
    same("ko of 3", season_po_knockout_round_days(3, 1, 1, 0, &draw, &play), 0);
    same("round past the last", season_po_knockout_round_days(2, 1, 1, 1, &draw, &play), 0);
    same("K League days (one-leg semis, two-leg final)", season_po_knockout_days(4, 1, 2), SEASON_PO_KNOCKOUT_DAYS);

    /* The K League championships of 2004 to 2006 (en.wikipedia.org season pages and their Championship pages). Clubs:
     * 1 Suwon, 2 Ulsan, 3 Jeonnam, 4 Pohang, 5 Incheon, 6 Seongnam, 7 Busan, 8 FC Seoul, 9 others. */
    /* 2004: Pohang won stage 1, Suwon stage 2 and the aggregate table; Ulsan and Jeonnam came next. Semi-finals Pohang v
     * Ulsan at Pohang, Suwon v Jeonnam at Suwon; the final's first leg at Pohang. */
    int y2004[6] = {1, 2, 3, 9, 4, 10};
    four("2004", y2004, 6, 4, 1, (const int[4]){4, 2, 1, 3});
    /* 2005: Busan won stage 1, Seongnam stage 2; aggregate Incheon, Seongnam, Ulsan. Semi-finals Busan v Incheon,
     * Seongnam v Ulsan. */
    int y2005[6] = {5, 6, 2, 9, 10, 7};
    four("2005", y2005, 6, 7, 6, (const int[4]){7, 5, 6, 2});
    /* 2006: Seongnam won stage 1 and the aggregate table, Suwon stage 2; aggregate Seongnam, Pohang, Suwon, FC Seoul.
     * Semi-finals Seongnam v FC Seoul, Suwon v Pohang. */
    int y2006[6] = {6, 4, 1, 8, 9, 10};
    four("2006", y2006, 6, 6, 1, (const int[4]){6, 8, 1, 4});
    /* One club wins both stages: the best other club of the aggregate table takes the second stage's place. */
    int both[5] = {1, 2, 3, 4, 5};
    four("both stages", both, 5, 3, 3, (const int[4]){3, 2, 1, 4});
    int out[4];
    same("too few clubs", season_po_stage_four(both, 3, 1, 2, out), 0);

    /* F327: the J2 play-off of 2022 (0.8.1 full-detail chain). Round 2 holds the J1 club (list slot 4) and a side that
     * waits for the winner of the final (tie 0 of round 1). On the day of its draw the final was still to play: the
     * round waits. Once the winner is in the side (slot 2), or once the round is drawn, it does not. */
    unsigned char ties[2 * SEASON_PO_TIE_SIZE];
    tie_set(ties, (const int[2]){-1, 4}, (const int[2]){0, -1}, (const int[2]){1, -1}, 0);
    same("F327: round 2 waits for the final", season_po_open_tie(ties, 1), 0);
    tie_set(ties, (const int[2]){4, -1}, (const int[2]){-1, 0}, (const int[2]){-1, 1}, 0);
    same("F327: the waiting side away", season_po_open_tie(ties, 1), 0);
    tie_set(ties, (const int[2]){2, 4}, (const int[2]){0, -1}, (const int[2]){1, -1}, 0);
    same("F327: the winner is known", season_po_open_tie(ties, 1), -1);
    tie_set(ties, (const int[2]){-1, 4}, (const int[2]){0, -1}, (const int[2]){1, -1}, 3);
    same("F327: a round drawn already", season_po_open_tie(ties, 1), -1);
    /* The final of the semi-finals: the first semi-final is played (slot 1), the second (tie 1) is not. */
    tie_set(ties, (const int[2]){-1, 1}, (const int[2]){1, 0}, (const int[2]){0, 0}, 0);
    same("F327: the final waits for semi-final 2", season_po_open_tie(ties, 1), 1);
    tie_set(ties, (const int[2]){0, 1}, (const int[2]){-1, -1}, (const int[2]){-1, -1}, 0);
    tie_set(ties + SEASON_PO_TIE_SIZE, (const int[2]){2, 3}, (const int[2]){-1, -1}, (const int[2]){-1, -1}, 0);
    same("F327: new clubs only", season_po_open_tie(ties, 2), -1);
    int day = 364, off = 0;
    season_po_day_on(2022, &day, &off);
    same("F327: the day after 31 December 2022", day * 10 + off, 1);
    day = 364, off = 0;
    season_po_day_on(2024, &day, &off);
    same("F327: 30 December 2024 goes to 31 December", day * 10 + off, 3650);

    if (!failed) printf("PASS\n");
    return failed;
}
