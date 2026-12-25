/* The I liga's promotion play-off waits for the Ekstraklasa's last stage (0.6.2 open item 104). */
#include "win.h"
#include "season_names.h"
#include "season_pol_playoff.h"
#include "season_pol_first.h"

#include <stdlib.h>

#define COMP_OBJECTS 0x00adadfcu        /* g_comp_object_table */
#define COMP_SLOTS 0x00adadf8u
#define KEY_POL_FIRST 0x009cf858u       /* the Ekstraklasa's competition id (0x7cc245) */
#define TODAY 0x00ae2c90u               /* Date: day of the year +0, year +2 */
#define POL_SECOND_VTABLE 0x0096e4b4u   /* PolSecond (tools/seasons/make_comp_classes.py) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* League. */
static int league_complete(uint32_t lg)
{
    if (!readable(lg) || !readable(rd32(g_mem, lg + 0xb1u)) || g_mem[lg + 0xb5u] || !rd32(g_mem, lg + 0x45u))
        return 0;
    if (rd32(g_mem, lg + 0xddu)) return 1;
    int clubs = (int16_t)rd16(g_mem, lg + 0x3eu), matches = (int16_t)rd16(g_mem, lg + 0xa7u);
    if (matches == -1 && clubs > 0) matches = (int16_t)((clubs - 1) * (int16_t)rd16(g_mem, lg + 0x3cu));
    uint32_t rows = rd32(g_mem, lg + 0xb1u);
    for (int i = 0; i < clubs; i++)
        if ((int8_t)g_mem[rows + 0x3bu * (uint32_t)i + 0x11u] < matches) return 0;
    return 1;
}

/* The stage part of check_complete(1, ...) (0x689bb6..0x689be8, run for a parent league, +0x44 0xff, as the
 * Ekstraklasa is): every built stage (0 to +0x30) complete, and the last stage (+0x2c - 1) built. */
static int pol_first_done(uint32_t lg)
{
    if (!league_complete(lg)) return 0;
    int32_t built = (int32_t)rd32(g_mem, lg + 0x30u), count = (int32_t)rd32(g_mem, lg + 0x2cu);
    uint32_t stages = rd32(g_mem, lg + 0xcu);
    if (built < count - 1) return 0;
    for (int32_t i = 0; i <= built && i < 64; i++)
        if (!readable(stages) || !league_complete(rd32(g_mem, stages + 4u * (uint32_t)i))) return 0;
    return 1;
}

/* ---- The play-off's dates after a wait ---- */

#define ENTRIES 0x00b63d60u             /* league table entries, 0x48 bytes (game_season_update_pass 0x5d5bc8) */
#define ENTRY_SIZE 0x48u
#define ENTRY_COUNT 35
#define ENTRY_UPDATE_DAY 0x15u          /* the day of the year of the entry's season change (0x5d5bc8) */
#define DRAW_LEAD 3                     /* days from the draw to the first leg when the dates follow from today: the
                                         * original's 6 (25 to 31 May) would
                                         * put the second leg of a play-off
                                         * made on day 160 on day 171, after
                                         * the update day 170. */

static long abs_day(int y, int d) { return 365L * y + (y - 1) / 4 - (y - 1) / 100 + (y - 1) / 400 + d; }
static void from_abs(long a, int base, int *y, int *d)
{
    int yy = base - 1;
    while (abs_day(yy + 1, 0) <= a) yy++;
    *y = yy, *d = (int)(a - abs_day(yy, 0));
}

/* The update day of the entry that holds a competition, as an absolute day on or after today; -1 for none. */
static long update_day_of(uint32_t comp)
{
    int ty = (int16_t)rd16(g_mem, TODAY + 2u), td = (int16_t)rd16(g_mem, TODAY);
    for (int e = 0; e < ENTRY_COUNT; e++) {
        uint32_t at = ENTRIES + (uint32_t)e * ENTRY_SIZE, arr = rd32(g_mem, at + 0x10u);
        int32_t n = (int32_t)rd32(g_mem, at + 0xcu);
        for (int32_t k = 0; readable(arr) && k < n && k < 256; k++)
            if (rd32(g_mem, arr + 4u * (uint32_t)k) == comp) {
                int upd = (int16_t)rd16(g_mem, at + ENTRY_UPDATE_DAY);
                if (upd < 0 || upd > 365) return -1;
                return abs_day(upd >= td ? ty : ty + 1, upd);
            }
    }
    return -1;
}

/* abs_day: the days from a fixed origin (leap years by the Gregorian rule, as Date::Date 0x549f70). */
static void dates_from_today(uint32_t self, uint32_t t)
{
    if (!readable(t)) return;
    int base = (int16_t)rd16(g_mem, self + 0x40u), gap = g_mem[t + 0x22u];
    long today = abs_day((int16_t)rd16(g_mem, TODAY + 2u), (int16_t)rd16(g_mem, TODAY));
    long draw = abs_day(base + (int8_t)g_mem[t + 2u], (int16_t)rd16(g_mem, t));
    long leg1 = abs_day(base + (int8_t)g_mem[t + 5u], (int16_t)rd16(g_mem, t + 3u));
    long was_draw = draw, was_leg1 = leg1, upd = update_day_of(self);
    if (draw <= today) draw = today + 1;
    if (leg1 < draw + DRAW_LEAD) leg1 = draw + DRAW_LEAD;
    /* A first leg that would put the second on or after the update day comes earlier, as late as the gap allows and
     * at least a day after the draw (so the lead can be shorter than DRAW_LEAD). */
    if (upd >= 0 && leg1 + gap >= upd && upd - 1 - gap > draw) leg1 = upd - 1 - gap;
    if (draw == was_draw && leg1 == was_leg1) return;
    int dy, dd, ly, ld, sy, sd;
    from_abs(draw, base, &dy, &dd);
    from_abs(leg1, base, &ly, &ld);
    from_abs(leg1 + gap, base, &sy, &sd);
    wr16(g_mem, t, (uint16_t)dd);
    g_mem[t + 2u] = (uint8_t)(int8_t)(dy - base);
    wr16(g_mem, t + 3u, (uint16_t)ld);
    g_mem[t + 5u] = (uint8_t)(int8_t)(ly - base);
    fprintf(stderr, "recomp: playoffs: pol_second %d: the play-off draws on day %d of %d, legs on day "
                    "%d of %d and day %d of %d (update day %ld days after today)\n", base, dd, dy, ld, ly, sd, sy,
            upd >= 0 ? upd - today : -1L);
}

/* season_playoffs_hold. */
int season_pol_playoff_unfinished(int e, int year, const char **file)
{
    if (!season_game_changes() || e < 0 || e >= ENTRY_COUNT) return 0;
    uint32_t at = ENTRIES + (uint32_t)e * ENTRY_SIZE, arr = rd32(g_mem, at + 0x10u);
    int32_t n = (int32_t)rd32(g_mem, at + 0xcu);
    for (int32_t k = 0; readable(arr) && k < n && k < 256; k++) {
        uint32_t c = rd32(g_mem, arr + 4u * (uint32_t)k), vt = readable(c) ? rd32(g_mem, c) : 0;
        if (vt != POL_SECOND_VTABLE || (int16_t)rd16(g_mem, c + 0x40u) >= year) continue;
        int32_t built = (int32_t)rd32(g_mem, c + 0x30u), count = (int32_t)rd32(g_mem, c + 0x2cu);
        uint32_t stages = rd32(g_mem, c + 0xcu), st = built >= 0 && readable(stages) ? rd32(g_mem, stages) : 0;
        int done = league_complete(c) && built >= count - 1 && (count < 1 || (readable(st) && g_mem[st + 0xb1u]));
        if (!done) {
            *file = "pol_second";
            return 2;
        }
        uint32_t t = readable(st) ? rd32(g_mem, st + 0xa3u) : 0;
        int upd = (int16_t)rd16(g_mem, at + ENTRY_UPDATE_DAY), base = (int16_t)rd16(g_mem, st + 0x40u);
        if (!readable(t) || upd < 0) return 0;
        /* The last match of the play-off: the I liga's own play-off has 2 rounds (the semi-finals, then the final 4
         * or more days later, season_playoffs.c), the play-off against the Ekstraklasa has 1. */
        long leg2 = 0;
        for (int r = 0, rounds = season_pol_first_own_playoff(c) ? 2 : 1; r < rounds; r++) {
            uint32_t tr = t + 0x68u * (uint32_t)r;
            long d = abs_day(base + (int8_t)g_mem[tr + 5u], (int16_t)rd16(g_mem, tr + 3u)) + g_mem[tr + 0x22u];
            if (d > leg2) leg2 = d;
        }
        return leg2 >= abs_day(year, upd) ? 1 : 0;
    }
    return 0;
}

void o_007cc1c0(void);

static int waiting_edition = -1;        /* the I liga edition whose play-off waits, for the log lines only */

/* Test switch RECOMP_TEST_POL_WAIT=<day>. */
static int test_wait_day(void)
{
    static int day = -2;
    if (day == -2) {
        const char *v = getenv("RECOMP_TEST_POL_WAIT");
        day = v && *v ? atoi(v) : -1;
    }
    return day;
}

void o_007cb4a0(void);

#define MAKE_PLAYOFF_RET 0x007cc393u   /* create_play_off_stage's call of vtable +0x3c (0x7cc390) */

/* PolSecond. */
RT_WRAP(007cb4a0, pol_second_schedule)
{
    uint32_t self = cpu.ecx, ret = rd32(g_mem, cpu.esp);
    int stage = (int8_t)g_mem[cpu.esp + 4u];
    o_007cb4a0();
    if (!rt_unwinding && ret == MAKE_PLAYOFF_RET && stage == 0) season_pol_first_playoff_round(self, cpu.eax);
    if (!rt_unwinding && ret == MAKE_PLAYOFF_RET && stage == 0 && season_game_changes())
        dates_from_today(self, cpu.eax);
}

/* PolSecond::advance_stage, thiscall, no arguments. */
RT_WRAP(007cc1c0, pol_second_advance)
{
    uint32_t self = cpu.ecx, table = rd32(g_mem, COMP_OBJECTS), id = rd32(g_mem, KEY_POL_FIRST);
    uint32_t first = readable(table) && id < rd32(g_mem, COMP_SLOTS) ? rd32(g_mem, table + 4u * id) : 0;
    /* Only the step that makes the play-off (+0x30 from -1 to 0, 0x7cc276..0x7cc281) waits. */
    if (season_game_changes() && (int32_t)rd32(g_mem, self + 0x30u) == -1 && readable(first) &&
        league_complete(first) && (!pol_first_done(first) || (int16_t)rd16(g_mem, TODAY) < test_wait_day())) {
        int edition = (int16_t)rd16(g_mem, self + 0x40u);
        if (waiting_edition != edition) {
            fprintf(stderr, "recomp: playoffs: pol_second %d: the play-off waits for the end of the Ekstraklasa's "
                            "last stage (day %d of %d)\n", edition, (int16_t)rd16(g_mem, TODAY),
                    (int16_t)rd16(g_mem, TODAY + 2u));
            waiting_edition = edition;
        }
        rt_ret_stdcall(cpu.eax, 0);
        return;
    }
    int waited = waiting_edition == (int16_t)rd16(g_mem, self + 0x40u) && (int32_t)rd32(g_mem, self + 0x30u) == -1;
    o_007cc1c0();
    if (waited && !rt_unwinding && (int32_t)rd32(g_mem, self + 0x30u) == 0) {
        fprintf(stderr, "recomp: playoffs: pol_second %d: the play-off is made on day %d of %d, after the wait\n",
                waiting_edition, (int16_t)rd16(g_mem, TODAY), (int16_t)rd16(g_mem, TODAY + 2u));
        waiting_edition = -1;
    }
}
