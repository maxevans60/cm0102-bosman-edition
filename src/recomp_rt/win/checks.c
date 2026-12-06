/* Daily invariant checks, test only: RECOMP_CHECKS=1 (track H4). Off by default; off, nothing runs and nothing
 * changes. On, at the first human turn of each game day (the wrap of 0x5cde40 in testrun.c; the day loop 0x5cccd0
 * calls the turn after the day's processing) the scans of checks_core.c read the game data, and each failure prints
 *     recomp: check failed: <name>: <detail>
 * once for each object (the name and the key of checks_core.c), so a run shows the day a state went bad and does not
 * repeat it each day. The checks only read: the game is the same with them on (Q152).
 *
 * RECOMP_CHECKS=1 runs every check; RECOMP_CHECKS=<hex mask> with a leading x (x1ff) runs the checks of the mask
 * (bit i = checks_names[i]). Each month of game days a line gives the time the checks took, for the cost (the
 * research note docs/research/2026-12-05-daily-checks.md). */
#include "win.h"
#include "checks_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define GAME_DATE 0xae2c90u
#define GAME_MADE 0xdd711cu     /* not 0 when the game is made (tier_a.c cites the writes) */
#define SEEN_MAX 65536
#define PRINT_MAX 200           /* new failures printed for one check in a run */

static uint32_t mask_on;
static int last_day = -1000000, days, month_days;
static double secs, month_secs;
static uint64_t seen[SEEN_MAX];
static int seen_n, printed[64], dropped[64];

static uint64_t mix(const char *name, uint64_t key)
{
    uint64_t h = 1469598103934665603ull;
    for (const char *p = name; *p; p++) h = (h ^ (uint8_t)*p) * 1099511628211ull;
    return (h ^ key) * 0x9e3779b97f4a7c15ull | 1;
}

static int check_index(const char *name)
{
    for (int i = 0; i < checks_count; i++)
        if (!strcmp(checks_names[i], name)) return i;
    return 0;
}

/* Prints a failure once for its name and key. */
static void on_fail(void *ctx, const char *name, uint64_t key, const char *detail)
{
    (void)ctx;
    uint64_t h = mix(name, key);
    uint32_t at = (uint32_t)(h >> 40) % SEEN_MAX;
    for (int n = 0; seen[at] && n < SEEN_MAX; n++, at = (at + 1) % SEEN_MAX)
        if (seen[at] == h) return;
    if (seen_n >= SEEN_MAX * 3 / 4) return;
    seen[at] = h;
    seen_n++;
    int i = check_index(name);
    if (printed[i] >= PRINT_MAX) {
        if (!dropped[i]++) fprintf(stderr, "recomp: checks: %s printed %d failures, the rest are counted only\n", name,
                                   PRINT_MAX);
        return;
    }
    printed[i]++;
    fprintf(stderr, "recomp: check failed: %s: day %d of %d: %s\n", name, (int16_t)rd16(g_mem, GAME_DATE),
            (int16_t)rd16(g_mem, GAME_DATE + 2), detail);
}

static uint32_t read_mask(void)
{
    const char *v = getenv("RECOMP_CHECKS");
    if (!v || !*v || !strcmp(v, "0")) return 0;
    uint32_t all = (uint32_t)((1ull << checks_count) - 1);
    if (*v == 'x') return (uint32_t)strtoul(v + 1, NULL, 16) & all;
    return all;
}

static double now_secs(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

/* The stage array of a league: a HolFirst has room for eight when the size step is on (rt_league_stage_bytes). */
static uint32_t stage_slots(void *ctx, uint32_t comp, uint32_t count)
{
    (void)ctx;
    return rt_league_stage_bytes(comp, count * 4u) / 4u;
}

void checks_turn(void)
{
    static int read;
    if (!read) {
        read = 1;
        mask_on = read_mask();
        if (mask_on) fprintf(stderr, "recomp: checks on, mask %#x of %d checks\n", mask_on, checks_count);
    }
    if (!mask_on || !rd32(g_mem, GAME_MADE)) return;
    int day = (int16_t)rd16(g_mem, GAME_DATE + 2) * 366 + (int16_t)rd16(g_mem, GAME_DATE);
    if (day == last_day) return;
    last_day = day;
    double t0 = now_secs();
    ChecksMem c = {g_mem, 0xfff00000ull, on_fail, NULL, stage_slots};
    checks_run(&c, mask_on);
    double dt = now_secs() - t0;
    secs += dt;
    month_secs += dt;
    days++;
    if (++month_days >= 30) {
        fprintf(stderr, "recomp: checks: %d days, %.1f ms a day this month, %.3f s in all\n", days,
                1000.0 * month_secs / month_days, secs);
        month_days = 0;
        month_secs = 0;
    }
}
