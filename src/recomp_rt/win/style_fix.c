/* The manager style fix in the game (RULE_MANAGER_STYLE_FIX, issue 289 slices 2, 3 and 5; the rule is in
 * style_fix_rule.c and style_fix.h). */
#include "win.h"
#include "rules.h"
#include "season.h"
#include "season_change.h"
#include "style_fix.h"
#include "style_marks.h"
#include "regen_rules_game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUB_TABLE 0xae23b4u
#define CLUB_TOTAL 0xae235cu
#define CLUB_SIZE 0x245u
#define NATIONS 0xae2350u
#define CLUB_MANAGER 0xcfu
#define CLUB_REPUTATION 0x80u
#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define HUMAN_ROWS 16u              /* the last rows of the staff table */
#define STAFF_NON_PLAYER 0x69u
#define NP_TABLE 0xae23c0u
#define NP_COUNT 0xae2368u

static int log_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_STYLE_FIX_LOG");
        on = v && *v && strcmp(v, "0");
    }
    return on;
}

/* A game runs and is not being made (create_game 0x828110 sets up its staff through 0x53bd10). */
static int playing(void) { return season_game_on() && !season_change_is_creating(); }
static int fix_on(void) { return rule_on(RULE_MANAGER_STYLE_FIX) && playing(); }
static int log_now(void) { return log_on() && playing(); }

/* The game's generator; no more draws once the game unwinds. */
static int fix_random(int n) { return rt_unwinding ? 0 : regen_game_random(n); }

/* The index of a club record, or -1. */
static int64_t club_index(uint32_t club)
{
    uint32_t base = rd32(g_mem, CLUB_TABLE), n = rd32(g_mem, CLUB_TOTAL);
    if (!club || !base || club < base || (club - base) % CLUB_SIZE) return -1;
    uint32_t i = (club - base) / CLUB_SIZE;
    return i < n ? (int64_t)i : -1;
}

static int national(uint32_t club)
{
    return (int32_t)rd32(g_mem, club) >= (int32_t)(rd32(g_mem, CLUB_TOTAL) - 2 * rd32(g_mem, NATIONS));
}

static int human_row(uint32_t staff)
{
    uint32_t table = rd32(g_mem, STAFF_TABLE), count = rd32(g_mem, STAFF_COUNT);
    return count >= HUMAN_ROWS && staff >= table + (count - HUMAN_ROWS) * STAFF_SIZE && staff < table + count * STAFF_SIZE;
}

/* The index of a non-player record, or -1. */
static int64_t np_index(uint32_t record)
{
    uint32_t base = rd32(g_mem, NP_TABLE);
    int32_t n = (int32_t)rd32(g_mem, NP_COUNT);
    if (!record || !base || n <= 0 || record < base || (record - base) % STYLE_ROW) return -1;
    uint32_t i = (record - base) / STYLE_ROW;
    return i < (uint32_t)n ? (int64_t)i : -1;
}

static int shared(uint32_t staff, uint32_t record)
{
    uint32_t table = rd32(g_mem, STAFF_TABLE), count = rd32(g_mem, STAFF_COUNT);
    for (uint32_t s = 0; table && s < count; s++) {
        uint32_t row = table + s * STAFF_SIZE;
        if (row != staff && rd32(g_mem, row + STAFF_NON_PLAYER) == record) return 1;
    }
    return 0;
}

/* Whether staff manages a national team, or a national team's manager has his non-player record. */
static int national_manager(uint32_t staff, uint32_t record)
{
    uint32_t table = rd32(g_mem, CLUB_TABLE), n = rd32(g_mem, CLUB_TOTAL), nations = rd32(g_mem, NATIONS);
    if (!table || !staff) return 0;
    for (uint32_t c = n > 2 * nations ? n - 2 * nations : 0; c < n; c++) {
        uint32_t club = table + c * CLUB_SIZE, m = rd32(g_mem, club + CLUB_MANAGER);
        if (!m || !national(club)) continue;
        if (m == staff || (record && rd32(g_mem, m + STAFF_NON_PLAYER) == record)) return 1;
    }
    return 0;
}

void style_fix_first_day(void)
{
    uint32_t table = rd32(g_mem, CLUB_TABLE), n = rd32(g_mem, CLUB_TOTAL);
    StyleFirstDay *list = malloc((n ? n : 1) * sizeof *list);
    uint32_t k = 0;
    long sum[STYLE_BANDS] = {0};
    int count[STYLE_BANDS] = {0};
    for (uint32_t c = 0; list && table && c < n; c++) {
        uint32_t club = table + c * CLUB_SIZE, staff = rd32(g_mem, club + CLUB_MANAGER);
        if (!staff || national(club) || human_row(staff)) continue;
        uint32_t record = rd32(g_mem, staff + STAFF_NON_PLAYER);
        if (np_index(record) < 0) continue;
        StyleFirstDay p = {(uint8_t)style_band((int16_t)rd16(g_mem, club + CLUB_REPUTATION)),
                           (int8_t)g_mem[record + 0x0e], (int8_t)g_mem[record + 0x13], (int8_t)g_mem[record + 0x1f]};
        if (p.attacking < 1 || p.attacking > 20 || p.directness < 1 || p.directness > 20 || p.pressing < 1 ||
            p.pressing > 20)
            continue;
        list[k++] = p;
        sum[p.band] += p.attacking;
        count[p.band]++;
    }
    if (!list || !style_list_set(list, k, STYLE_FROM_NEW_GAME))
        fprintf(stderr, "recomp: style fix: no memory for the first-day list\n");
    free(list);
    if (log_on() || getenv("RECOMP_STYLE_MARKS_LOG")) {
        fprintf(stderr, "recomp: style fix: first-day list, %u managers; band people/mean Attacking:", k);
        for (int b = 0; b < STYLE_BANDS; b++)
            fprintf(stderr, " %d:%d/%.2f", b, count[b], count[b] ? (double)sum[b] / count[b] : 0.0);
        fprintf(stderr, "\n");
    }
}

/* ---- The test count ---- */
static uint32_t *seen, *day_before, *update_before;
static uint32_t clubs_room;
static int fresh = 1;               /* the count takes every club's manager at the next daily update */
static unsigned long long n_hook, n_refill, n_day_changes, n_missed;

static int room(void)
{
    uint32_t n = rd32(g_mem, CLUB_TOTAL);
    if (n <= clubs_room) return 1;
    uint32_t *a = realloc(seen, n * sizeof *a), *b = a ? realloc(day_before, n * sizeof *b) : NULL;
    if (a) seen = a;
    if (b) day_before = b;
    uint32_t *c = b ? realloc(update_before, n * sizeof *c) : NULL;
    if (c) update_before = c;
    if (!c) return 0;
    memset(seen + clubs_room, 0, (n - clubs_room) * sizeof *seen);
    memset(day_before + clubs_room, 0, (n - clubs_room) * sizeof *day_before);
    memset(update_before + clubs_room, 0, (n - clubs_room) * sizeof *update_before);
    clubs_room = n;
    return 1;
}

void style_fix_reset(void) { fresh = 1; }

static void log_end(void)
{
    fprintf(stderr, "recomp: style fix: %llu appointments seen by the hooks, %llu refilled; %llu manager changes seen by "
            "the daily check, %llu missed by the hooks\n", n_hook, n_refill, n_day_changes, n_missed);
}

/* ---- Appointments ---- */
static int in_update;

/* The refill of the manager staff of a computer club (club). */
static int refill(uint32_t club, uint32_t staff, int log, const char *where)
{
    int64_t c = club_index(club);
    uint32_t record = rd32(g_mem, staff + STAFF_NON_PLAYER);
    int64_t i = np_index(record);
    uint8_t copy[STYLE_ROW];
    if (i >= 0) memcpy(copy, g_mem + record, STYLE_ROW);
    StyleFixPerson p = {0};
    p.record = i >= 0 ? copy : NULL;
    p.marks = i >= 0 ? style_marks_get((uint32_t)i) : 0;
    p.reputation = (int16_t)rd16(g_mem, club + CLUB_REPUTATION);
    p.list = style_list(&p.list_n);
    uint8_t before[3] = {0};
    if (p.record) before[0] = p.record[0x0e], before[1] = p.record[0x13], before[2] = p.record[0x1f];
    int why = style_fix_refill(&p, style_marks_needed(), 0, national_manager(staff, i >= 0 ? record : 0),
                               i >= 0 && shared(staff, record), fix_random);
    if (rt_unwinding) return STYLE_FIX_NO_RECORD;   /* the record stays as it was */
    if (why == STYLE_FIX_DONE) {
        g_mem[record + 0x0e] = copy[0x0e];
        g_mem[record + 0x13] = copy[0x13];
        g_mem[record + 0x1f] = copy[0x1f];
    }
    if (log)
        fprintf(stderr, "recomp: style fix: %s: club %lld (reputation %d) manager row %u, record %lld marks 0x%x: %s"
                "%d/%d/%d -> %d/%d/%d\n", where, (long long)c, p.reputation,
                (staff - rd32(g_mem, STAFF_TABLE)) / STAFF_SIZE, (long long)i, p.marks,
                why == STYLE_FIX_DONE ? "" : "left, ", (int8_t)before[0], (int8_t)before[1], (int8_t)before[2],
                p.record ? (int8_t)p.record[0x0e] : 0, p.record ? (int8_t)p.record[0x13] : 0,
                p.record ? (int8_t)p.record[0x1f] : 0);
    return why;
}

static void appointed(uint32_t club, uint32_t staff, const char *where)
{
    int64_t c = club_index(club);
    if (c < 0 || !staff) return;
    if (!playing()) return;
    int log = log_on(), computer = !national(club) && !human_row(staff);
    if (log && room()) {
        static int ended;
        if (!ended) atexit(log_end), ended = 1;
        seen[c] = staff;
        n_hook += computer;
    }
    if (!fix_on() || !computer) return;
    if (refill(club, staff, log, where) == STYLE_FIX_DONE) n_refill++;
}

/* ---- Repair ---- */
int style_fix_repair_now(void)
{
    if (!playing()) return 0;
    uint32_t people = 0;
    style_list(&people);                /* without a first-day list the refill changes no one: not due */
    return style_fix_repair_due(rule_on(RULE_LONG_GAME_REPAIR), rule_on(RULE_MANAGER_STYLE_FIX),
                                rules_mark(RULE_MARK_STYLE_REFILL), style_marks_needed() && people > 0);
}

/* Every club in the table order, as the daily check reads them: each computer club's manager (club +0xcf) gets the
 * rule of an appointment, by the club's reputation of today. */
static int listed(const uint32_t *list, int n, uint32_t staff)
{
    for (int k = 0; k < n; k++)
        if (list[k] == staff) return 1;
    return 0;
}

int style_fix_repair(void)
{
    if (!(style_fix_repair_now() & STYLE_REPAIR_STYLE) || rt_unwinding) return -1;
    uint32_t table = rd32(g_mem, CLUB_TABLE), n = rd32(g_mem, CLUB_TOTAL);
    if (!table) return -1;
    uint32_t *seen_staff = malloc((n ? n : 1) * sizeof *seen_staff);
    if (!seen_staff) return -1;
    int log = log_on(), done = 0, managers = 0, kept = 0, why_count[STYLE_FIX_NO_LIST + 1] = {0}, listed_n = 0;
    for (uint32_t c = 0; c < n; c++) {
        uint32_t club = table + c * CLUB_SIZE, staff = rd32(g_mem, club + CLUB_MANAGER);
        if (!staff || national(club) || human_row(staff)) continue;
        managers++;
        if (listed(seen_staff, listed_n, staff)) {      /* a second club */
            kept++;
            continue;
        }
        seen_staff[listed_n++] = staff;
        int why = refill(club, staff, log, "repair");   /* a national manager stays (STYLE_FIX_NATIONAL) */
        if (rt_unwinding) {
            free(seen_staff);
            return -1;
        }
        if (why >= 0 && why <= STYLE_FIX_NO_LIST) why_count[why]++;
        done += why == STYLE_FIX_DONE;
    }
    free(seen_staff);
    rules_set_mark(RULE_MARK_STYLE_REFILL);
    fprintf(stderr, "recomp: style fix: repair: %d computer club managers, %d refilled, %d researched, %d shared, "
            "%d no record, %d national, %d no list, %d kept (a second club)\n", managers, done,
            why_count[STYLE_FIX_RESEARCHED], why_count[STYLE_FIX_SHARED], why_count[STYLE_FIX_NO_RECORD],
            why_count[STYLE_FIX_NATIONAL], why_count[STYLE_FIX_NO_LIST], kept);
    return done;
}

void style_fix_seen(uint32_t club, uint32_t old, const char *where)
{
    if (rt_unwinding || !club || (!log_now() && !fix_on())) return;
    uint32_t now = rd32(g_mem, club + CLUB_MANAGER);
    if (now && now != old) {
        int64_t c = club_index(club);
        if (in_update && c >= 0 && room()) update_before[c] = now;     /* the daily update's own check skips it */
        appointed(club, now, where);
    }
}

void o_0053bd10(void);

/* database_add_staff_to_club, cdecl (club, staff, job, date, set link, as player). */
RT_WRAP(0053bd10, style_fix_add_staff)
{
    uint32_t club = rt_arg(0);
    int watch = club && (log_now() || fix_on());
    uint32_t old = watch ? rd32(g_mem, club + CLUB_MANAGER) : 0;
    o_0053bd10();
    if (watch) style_fix_seen(club, old, "add staff");
}

void o_0068f9c0(void);

/* MANAGER_MANAGER::daily_update, thiscall. */
RT_WRAP(0068f9c0, style_fix_daily)
{
    int log = log_now(), watch = log || fix_on();
    uint32_t table = rd32(g_mem, CLUB_TABLE), n = rd32(g_mem, CLUB_TOTAL);
    if (watch && (!table || !room())) watch = 0;
    if (watch && log && fresh) {                    /* a new game, a load: no day before */
        memset(seen, 0, clubs_room * sizeof *seen);
        for (uint32_t c = 0; c < n; c++) day_before[c] = rd32(g_mem, table + c * CLUB_SIZE + CLUB_MANAGER);
    }
    if (watch) fresh = 0;
    if (watch) {
        for (uint32_t c = 0; c < n; c++) {
            uint32_t now = rd32(g_mem, table + c * CLUB_SIZE + CLUB_MANAGER);
            if (log && now != day_before[c]) {
                uint32_t club = table + c * CLUB_SIZE;
                if (now && !national(club) && !human_row(now)) {
                    n_day_changes++;
                    if (seen[c] != now) {
                        n_missed++;
                        fprintf(stderr, "recomp: style fix: missed: club %u has manager row %u, no hook saw it\n", c,
                                (now - rd32(g_mem, STAFF_TABLE)) / STAFF_SIZE);
                    }
                }
                day_before[c] = now;
            }
            update_before[c] = now;
        }
    }
    in_update++;
    o_0068f9c0();
    in_update--;
    if (!watch || rt_unwinding) return;
    for (uint32_t c = 0; c < n && c < clubs_room; c++) {
        uint32_t club = table + c * CLUB_SIZE, now = rd32(g_mem, club + CLUB_MANAGER);
        if (now && now != update_before[c]) appointed(club, now, "daily update");
        if (rt_unwinding) return;
    }
}
