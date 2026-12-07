/* The test turbo RECOMP_TURBO=<level> (test only, never a game option). Read once, off by default. Off, every hook
 * below runs the original at once, so the game is the same (Q152). On, the AI transfer market of the day loop does
 * less work, so a long test run reaches its years sooner. The game is not the same: the market keeps moving, but
 * each club looks for players on fewer days. A test aid like RECOMP_TIER_A (tier_a.c).
 *
 * Why the market. A profile of 60 game days from July 2002 with all nations (run-logs/speed-bench) gave
 * Shortlist_Manager::fill_shortlist_slot 0x83f3a0 72% of the main thread. The day loop's calls of
 * update_club_shortlist 0x83a730 (at 0x5cdd15) and make_club_bids 0x84a020 (at 0x5cdd6d) held 51% and 23%; they
 * reach 0x83f3a0 through allocate_transfer_budget 0x83b6e0 and update_staff_status 0x843e10.
 *
 * The club loop of the day loop, 0x5cdc4e..0x5cdd83 (only when the flag 0x9cd1f8 is set and 0xae2c88 is clear). For
 * each club in the random order of [0xae2d1c] with a nation (+0x53, 0x5cdcb4), with ebx the Shortlist_Manager
 * ([[0xde1f54] + 0x856], 0x5cdc70) and ebp the club's 9-byte row of [ebx + 0xdc] (index the club id +0, 0x5cdcc3):
 * - the counter byte row+8 goes up by one to at most 200 (0x5cdcce..0x5cdcd7);
 * - count_slots_with_bids 0x844540 (club, -1) at 0x5cdcdf. update_club_shortlist runs at once when it gives 0 and
 *   the state byte row+4 is 2 (0x5cdce4..0x5cdcec), else when the counter is above 30 + random(70) and random(5)
 *   is 0 (0x5cdcee..0x5cdd10);
 * - make_club_bids runs every day for a club of a nation with no loaded leagues (nation +0x11c clear, 0x5cdd1d)
 *   and a reputation (+0x80) above 0x186a (0x5cdd27), and for a club of a loaded nation whose division (+0x57) is
 *   not the one of [0x9cf764] (0x5cdd46..0x5cdd56). Every other club bids on one day in 7, when the day's
 *   random(2) [esp+0x34] (0x5cdc76) plus the club's index is a multiple of 7 (0x5cdd32..0x5cdd42).
 *
 * Level 1: each club runs its market work on one day in TURBO_EVERY, its own turbo day, when the club id plus the
 * game day is a multiple of TURBO_EVERY. The ids spread the clubs over the days, so the market moves every day.
 * - make_club_bids from 0x5cdd6d runs only on the club's turbo day for a club that bids every day. A club that
 *   bids on one day in 7 already keeps the original's days.
 * - update_club_shortlist from 0x5cdd15 on another day is skipped, and the club is marked. On its turbo day a
 *   marked club runs it once, from the hook of 0x844540 at 0x5cdcdf, before the original's count. So a club runs
 *   it at most once in TURBO_EVERY days, and only after a day on which the original would have run it.
 * The marks live in this program only: a load starts with none.
 *
 * Level 2: level 1 plus a cap of TURBO_CAP rows on each position list that fill_shortlist_slot reads for one slot
 * (see the cap below).
 *
 * Level 3: level 2 plus three steps on the next hot spots of a level 2 profile (three samples of 30 s in August 2002):
 * the offers of an available player go only to the clubs whose turbo day it is (0x842e10 from 0x842c00), the
 * background matches 0x84be20 run on one day in TURBO_EVERY, and a staff slot sees TURBO_CAP rows of its list
 * (0x669340 at 0x83f40a). Each step is cited where its code is. 60 days, each against a turbo-off game at the same
 * time (a loaded machine): level 2 0.48 of the time with 56% of the transfers, the offers step 0.43, with the
 * background matches 0.35, with the staff window 0.29 with 51% of the transfers. A season from July 2002: level 3
 * took 832 s against 3,344 s (0.25) with 5,494 transfers against 10,021 (55%), no box. Team selection (MATCH_MAN::pick_team
 * 0x6dbc50, 14% of a level 2 day) has no turbo step: its scoring 0x6e2f20 takes 14 arguments, and a reused selection
 * would need the checks of season_pick_rotation.c again.
 *
 * Level 4 (on claude/speed-all): level 3 plus no background matches, a cap of TURBO_CAP4 rows, and the Tier A
 * instant result for a simulated match. 60 days against level 3 at the same time: no background matches 0.95; the
 * instant result 0.94 of the run without it; all three 0.87 with 45% of the transfers of turbo-off (the cap of 256
 * took them to 38%, under the floor of 40%). Not kept: a sort of the position lists on one day in 7 (no gain); the favoured
 * team mate 0x548da0 of the daily staff pass 0x5ce2d0 on one day in 7 (no gain); and a skip of the rest of the staff
 * pass body (0x5ce4b6 to the next row at 0x5d5864) on six days in seven, which gained 13% but broke the game: an MLS
 * All-Star game with too few players (usa_mls_all_stars.cpp 476) and a ban (discipline.cpp 608) in the next season.
 * The body holds the AI contract offers (0x4cda70 at 0x5d19d7 and five more) and daily discipline work.
 * A season from July 2002: level 4 took 414 s against 484 s for level 3 (0.86), with 5,315 transfers (53% of
 * turbo-off), no box. A sort of the position lists on one day in 7 gained nothing and is not kept.
 *
 * Measured (run-logs/speed-turbo, 60 game days from the save of July 2002 with all nations, four games at once, the
 * same program with the turbo off as the reference): level 1 took 0.76 of the time with 77% of the transfers
 * (finalise_transfer 0x8c9390), level 2 0.62 with 55%. Variants not kept: level 1 with no marks (a skipped update is
 * lost) 0.60 with 54%; a cap that shows the 48 most valuable rows the budget pays for 0.55 with 38%, and 256 of them
 * 0.52 with 47%; a random window of 256 rows 0.59 with 45%. After level 2 with the cap of 48 the market was a quarter of
 * a day: matches (0x6b4360) 21%, background matches (0x84be20) 15% and the daily staff pass (0x5ce2d0) 15%. */
#include "win.h"
#include "native.h"
#include "tier_a.h"
#include "turbo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_MADE 0xdd711cu   /* not 0 when the game is made (tier_a.c cites the writes) */
#define TURBO_EVERY 7
#define MAX_CLUBS 65536

int turbo_level(void)
{
    static int level = -1;
    if (level < 0) {
        const char *v = getenv("RECOMP_TURBO");
        level = v ? atoi(v) : 0;
        if (level < 0) level = 0;
        if (level > 6) level = 6;
        if (level) fprintf(stderr, "recomp: test turbo level %d: each club runs its market on one day in %d\n", level,
                           TURBO_EVERY);
    }
    return level;
}

/* The steps of levels 3 (bits below 0x10) and 4. Each step was measured on its own with a mask while it was built
 * (run-logs/speed-turbo and speed-turbo4). */
static int step_on(int bit) { return turbo_level() >= (bit < 0x10 ? 3 : bit < 0x400 ? 4 : bit < 0x800 ? 5 : 6); }

static int in_play(void) { return turbo_level() && !tier_a() && rd32(g_mem, GAME_MADE) != 0; }

static int game_day(void)
{
    return (int16_t)rd16(g_mem, 0xae2c92u) * 366 + (int16_t)rd16(g_mem, 0xae2c90u);   /* year and day of the year */
}

static uint8_t marked[MAX_CLUBS];
static int ran_on[MAX_CLUBS];             /* the game day + 1 of the last update run by the turbo, 0 none */

static int club_id(uint32_t club)
{
    uint32_t id = rd32(g_mem, club);      /* the club id +0, as 0x83a738 and 0x844567 index the rows with it */
    return id < MAX_CLUBS ? (int)id : -1;
}

static int turbo_day_of(int id, int day) { return (id + day) % TURBO_EVERY == 0; }

static int turbo_day(int id) { return turbo_day_of(id, game_day()); }

/* Counts for the log, written each game day of a new month. */
static long n_win, n_rows, n_shown, n_offer_skip;
static long n_upd_run, n_upd_skip, n_upd_late, n_bid_run, n_bid_skip;
static int last_month_day = -1;

static void log_counts(void)
{
    int day = game_day();
    if (last_month_day >= 0 && day - last_month_day < 30) return;
    if (last_month_day >= 0)
        fprintf(stderr, "recomp: turbo %d..%d: updates %ld run, %ld put off, %ld late; bids %ld run, %ld skipped; "
                "lists %ld, rows %ld, shown %ld; offers skipped %ld\n", last_month_day, day,
                n_upd_run, n_upd_skip, n_upd_late, n_bid_run, n_bid_skip, n_win, n_rows, n_shown, n_offer_skip);
    last_month_day = day;
    n_upd_run = n_upd_skip = n_upd_late = n_bid_run = n_bid_skip = n_win = n_rows = n_shown = n_offer_skip = 0;
}

int turbo_skip_update(uint32_t club)
{
    if (!in_play() || rd32(g_mem, cpu.esp) != 0x5cdd1au) return 0;
    int id = club_id(club);
    if (id < 0) return 0;
    log_counts();
    if (!turbo_day(id)) {
        marked[id] = 1;
        n_upd_skip++;
        return 1;
    }
    if (ran_on[id] == game_day() + 1) return 1;          /* run today already, from the hook of 0x844540 */
    marked[id] = 0;
    n_upd_run++;
    return 0;
}

/* 1 when the day loop's club makes bids every day (0x5cdd1a..0x5cdd56, cited at the top). */
static int bids_daily(uint32_t club)
{
    uint32_t nation = rd32(g_mem, club + 0x53);
    if (!g_mem[nation + 0x11c]) return (int16_t)rd16(g_mem, club + 0x80) > 0x186a;
    uint32_t div = rd32(g_mem, club + 0x57);
    return div && rd32(g_mem, div) != rd32(g_mem, 0x9cf764u);
}

int turbo_skip_bids(uint32_t club)
{
    if (!in_play() || rd32(g_mem, cpu.esp) != 0x5cdd72u) return 0;
    int id = club_id(club);
    if (id < 0 || !bids_daily(club)) return 0;
    if (turbo_day(id)) { n_bid_run++; return 0; }
    n_bid_skip++;
    return 1;
}

/* count_slots_with_bids 0x844540, thiscall (club, slot kind), ret 8. From the club loop (0x5cdcdf) on the club's
 * turbo day, a marked club first runs update_club_shortlist (thiscall (club), ret 4, ecx the same Shortlist_Manager
 * as at 0x5cdd13). */
void o_00844540(void);

RT_WRAP(00844540, turbo_count_slots_with_bids)
{
    if (in_play() && rd32(g_mem, cpu.esp) == 0x5cdce4u) {
        uint32_t club = rt_arg(0);
        int id = club_id(club);
        if (id >= 0 && marked[id] && turbo_day(id)) {
            Cpu saved = cpu;
            uint32_t a[1] = {club};
            marked[id] = 0;
            ran_on[id] = game_day() + 1;
            n_upd_late++;
            rt_callback(0x83a730u, 1, a);
            if (rt_unwinding) return;
            cpu = saved;
        }
    }
    NATIVE_OR(00844540);
}

/* Level 2: the cap. fill_shortlist_slot 0x83f3a0 (thiscall (slot, club, excluded), ret 0xc) looks at every row of
 * the position lists of the slot's positions, from bl to [esp+0xe] (0x83f9da..0x840aad), and keeps the best
 * candidate; it never stops early. The lists of the Shortlist_Manager (this, ecx): 16 positions, list pointers
 * +0x18 (rows for a transfer) and +0x58 (rows for a loan), one row count for both at +0x98 (read at 0x83f9e4,
 * 0x83f9fc). The transfer or loan choice is [esp+0x33]: the slot's bit 0 of +0x24 for a player slot (type +0 0xb,
 * 0x83f8f7..0x83f90c). A row is 12 bytes: the staff index +0, +4, a key +8. sort_position_lists 0x83a780 sorts each
 * list by +8, then +4 (the compare 0x83b670, sorts at 0x83a994 and 0x83a9ad); in a transfer list +8 is the value of
 * the player (his asking price +0x52, 0x83a819, or 0 with no contract, 0x83a886). A transfer row whose value times
 * [0x968de8] is above the slot's budget +7 is passed over (0x83fb97..0x83fbad), so in a sorted list all rows past the
 * last one the club can pay for are passed over. In August 2002 a list held about 10,600 rows.
 * The cap shows fill_shortlist_slot a window of each list for one slot: for a transfer TURBO_CAP rows in a row,
 * from a random start, of the rows that the budget pays for (the rows past them it passes over in any case), for a
 * loan the first TURBO_CAP rows
 * (the lowest keys: -1000 for a player listed for loan, 0x83a920). The window is set when the slot's position index
 * is known, at the call of shortlist_position_mask_to_index 0x83bd00 at 0x83f8c2, which is made only for a player
 * slot. Every call of fill_shortlist_slot comes from allocate_transfer_budget 0x83b6e0 (the one call 0x83bab7) or
 * from itself (0x840d46, the retry for a loan), so the wrap of 0x83b6e0 keeps the 48 words at its start and puts them
 * back at its end. The lists are then the same as before for every other reader (the build 0x839e60, the sort
 * 0x83a780 and the save, 0x83ad83). */
#define TURBO_CAP 1024
#define TURBO_CAP4 512                      /* level 4 */
#define LIST_WORDS 48                       /* +0x18..+0xd4: 16 transfer lists, 16 loan lists, 16 counts */

/* splitmix64 of the host, as in tier_a.c: the window takes no random number of the game. */
static uint64_t rng_state = 0x7475726230ull;

static uint64_t rng_next(void)
{
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

/* The window of one list of n rows (12 bytes each, the key +8 sorted from low to high): its first row, and in *hi
 * the row after its last. A transfer list: the rows whose key times k is not above the budget, the rows from 0 to
 * the first one above (0x83fb97..0x83fbad passes over the rest), and of these TURBO_CAP in a row from a random
 * start r. A loan list: its first TURBO_CAP rows. */
uint32_t turbo_window(const uint8_t *rows, uint32_t n, int loan, double k, double budget, uint64_t r, uint32_t cap,
                      uint32_t *hi)
{
    uint32_t lo = 0, end = n;
    if (!loan) {
        uint32_t a = 0, b = n;
        while (a < b) {
            uint32_t m = a + (b - a) / 2;
            int32_t key;
            memcpy(&key, rows + 12 * (size_t)m + 8, 4);
            if ((double)key * k > budget) b = m; else a = m + 1;
        }
        end = a;
        if (end > cap) {
            lo = (uint32_t)(r % (end - cap + 1));
            end = lo + cap;
        }
    } else if (end > cap)
        end = cap;
    *hi = end;
    return lo;
}


static uint32_t cap_now(void) { return step_on(0x80) ? TURBO_CAP4 : TURBO_CAP; }

static int depth;                           /* the calls of 0x83b6e0 open now */
static uint32_t whole[LIST_WORDS];          /* the 48 words at the start of the outermost one: the whole lists. A
                                               window is cut from these, as an inner call (0x843e10 at 0x83f968,
                                               the retry at 0x840d46) starts with the window of the outer slot */

void o_0083b6e0(void);

RT_WRAP(0083b6e0, turbo_allocate_transfer_budget)
{
    if (turbo_level() < 2 || !in_play()) { NATIVE_OR(0083b6e0); return; }
    uint32_t mgr = cpu.ecx, keep[LIST_WORDS];
    for (int i = 0; i < LIST_WORDS; i++) keep[i] = rd32(g_mem, mgr + 0x18 + 4u * (uint32_t)i);
    if (!depth++) memcpy(whole, keep, sizeof whole);
    NATIVE_OR(0083b6e0);
    depth--;
    for (int i = 0; i < LIST_WORDS; i++) wr32(g_mem, mgr + 0x18 + 4u * (uint32_t)i, keep[i]);
}

void o_0083bd00(void);

RT_WRAP(0083bd00, turbo_position_index)
{
    if (depth && turbo_level() >= 2 && in_play() && rd32(g_mem, cpu.esp) == 0x83f8c7u) {
        uint32_t mgr = cpu.ecx;                  /* [esp+0x10] of 0x83f3a0, loaded at 0x83f8bd */
        uint32_t slot = rd32(g_mem, cpu.ebp + 8);
        int loan = g_mem[slot + 0x24] & 1;
        double k, budget = (double)(int32_t)rd32(g_mem, slot + 7);
        memcpy(&k, g_mem + 0x968de8u, 8);
        for (uint32_t p = 0; p < 16; p++) {
            uint32_t list = whole[p + (loan ? 16 : 0)], n = whole[32 + p];
            if ((int32_t)n <= 0) continue;
            uint32_t lo, hi = lo = 0;
            if (list < 0x10000u || (uint64_t)list + 12ull * n > 0xfff00000ull) continue;     /* as transfer_log.c readable */
            lo = turbo_window(g_mem + list, n, loan, k, budget, rng_next(), cap_now(), &hi);
            n_win++, n_rows += n, n_shown += hi - lo;
            wr32(g_mem, mgr + (loan ? 0x58 : 0x18) + 4 * p, list + 12 * lo);
            wr32(g_mem, mgr + 0x98 + 4 * p, hi - lo);
        }
    }
    NATIVE_OR(0083bd00);
}

/* The self-test of turbo_window (RECOMP_QSORT_TEST, crt.c, the ctest qsort6): sorted lists of 0 to 3,000 rows with
 * equal, negative and zero keys and budgets equal to a key, against a count of the rows one by one; the staff
 * window with no cut by value; and the turbo days of the clubs over 70 days. Returns 1 when one differs. */
int rt_turbo_skip_staff_block(uint32_t id);

int turbo_self_test(void)
{
    static uint8_t rows[3000 * 12];
    uint64_t seed = 12345;
    int lists = 0, fails = 0;
    for (int t = 0; t < 4000; t++) {
        seed = seed * 6364136223846793005ull + 1442695040888963407ull;
        uint32_t n = (uint32_t)(seed >> 33) % (t < 2000 ? 3000u : 40u);
        if (t % 11 == 0) n = TURBO_CAP - 2 + (uint32_t)(t / 11) % 4;  /* the edge of the cap */
        int32_t key = (int32_t)((seed >> 20) % 2000) - 1000;
        for (uint32_t i = 0; i < n; i++) {
            seed = seed * 6364136223846793005ull + 1442695040888963407ull;
            if ((seed >> 60) < 6) key += (int32_t)((seed >> 33) % 50000);    /* else an equal key */
            memcpy(rows + 12 * (size_t)i + 8, &key, 4);
        }
        int loan = t % 5 == 0;
        double k = 1.0 + (double)(t % 7) / 4, budget = (double)((int64_t)(seed >> 34) % 3000000) - 1000;
        if (t % 11 == 0) budget = 1e18;                             /* the budget pays for every row */
        else if (n && t % 3 == 0) {                                      /* a budget equal to a row's key times k */
            int32_t v;
            memcpy(&v, rows + 12 * (size_t)((seed >> 40) % n) + 8, 4);
            budget = (double)v * k;
        }
        uint32_t hi, lo = turbo_window(rows, n, loan, k, budget, seed, TURBO_CAP, &hi);
        uint32_t pay = 0;                                           /* the rows the budget pays for, one by one */
        for (uint32_t i = 0; i < n; i++) {
            int32_t v;
            memcpy(&v, rows + 12 * (size_t)i + 8, 4);
            if ((double)v * k <= budget) pay = i + 1;
        }
        uint32_t end = loan ? n : pay, want = end < TURBO_CAP ? end : TURBO_CAP;
        int ok = hi - lo == want && hi <= end && (loan ? lo == 0 : 1);
        fails += !ok;
        lists++;
    }
    for (int t = 0; t < 500; t++) {                                 /* the staff window: no cut by value */
        seed = seed * 6364136223846793005ull + 1442695040888963407ull;
        uint32_t n = t % 4 == 0 ? TURBO_CAP - 2 + (uint32_t)(t / 4) % 4 : (uint32_t)(seed >> 33) % 3000u;
        for (uint32_t i = 0; i < n; i++) {
            int32_t key = (int32_t)i * 7 - 500;
            memcpy(rows + 12 * (size_t)i + 8, &key, 4);
        }
        uint32_t hi, lo = turbo_window(rows, n, 0, 0.0, 1e300, seed, TURBO_CAP, &hi);
        uint32_t want = n < TURBO_CAP ? n : TURBO_CAP;
        fails += !(hi - lo == want && hi <= n);
        lists++;
    }
    int days = 0;                                                   /* each club: one turbo day in TURBO_EVERY */
    for (int id = 0; id < 20000; id += 7) {
        int k = 0;
        for (int d = 730000; d < 730000 + 70; d++) k += turbo_day_of(id, d);
        fails += k != 70 / TURBO_EVERY;
        days++;
    }
    for (int t = 0; t < 400; t++) {                                 /* the cap of level 4 at its edge */
        uint32_t n = TURBO_CAP4 - 2 + (uint32_t)t % 5, hi;
        for (uint32_t i = 0; i < n; i++) {
            int32_t key = (int32_t)i;
            memcpy(rows + 12 * (size_t)i + 8, &key, 4);
        }
        uint32_t lo = turbo_window(rows, n, t & 1, 1.0, 1e18, (uint64_t)t * 7919u, TURBO_CAP4, &hi);
        fails += !(hi - lo == (n < TURBO_CAP4 ? n : TURBO_CAP4) && hi <= n && ((t & 1) ? lo == 0 : 1));
        lists++;
    }
    for (uint32_t id = 0; id < 1000; id++) fails += rt_turbo_skip_staff_block(id) != 0;   /* off: the body runs */
    for (uint32_t t = 0; t < 300; t++) {                            /* the offers: k clubs in a row, round the end */
        uint32_t n = 1 + t * 7 % 400, k = 1 + t % 150, start = (t * 13) % n, src[400], out[150];
        for (uint32_t i = 0; i < n; i++) src[i] = 1000 + i;
        if (k > n) k = n;
        turbo_offer_part((const uint8_t *)src, n, start, k, (uint8_t *)out);
        for (uint32_t i = 0; i < k; i++) fails += out[i] != 1000 + (start + i) % n;
        lists++;
    }
    fprintf(stderr, "turbo test: %d windows and %d clubs' days, %d differ\n", lists, days, fails);
    return fails != 0;
}

/* Level 3, step 1: the offers of an available player to the clubs. add_player_to_club_shortlists 0x842c00
 * (thiscall (player, flag), ret 8) goes through every club in the random order of [0xae2d1c] (0x842d84..0x842df5)
 * and calls try_add_player_to_club_shortlist 0x842e10 (thiscall (player, club, position mask), ret 0xc, at 0x842dd4)
 * for each club that is not a national side (0x53b900) and is not his own (+0x39), until 5 clubs took him (the count
 * [esp+0x28] goes up when eax is not 0, 0x842ddd; it stops at 5, 0x842dae). In the profile of level 2 these calls
 * were about a fifth of a game day (the daily staff pass 0x5ce2d0 calls 0x842c00 at 0x5cfaf6 and 0x5d585f). At
 * level 3 only the clubs whose turbo day it is look at him: a skipped call gives 0, "not taken". */
void o_00842e10(void);

RT_WRAP(00842e10, turbo_try_add_to_shortlist)
{
    if (step_on(1) && in_play() && rd32(g_mem, cpu.esp) == 0x842dd9u) {
        int id = club_id(rt_arg(1));
        if (id >= 0 && !turbo_day(id)) {
            n_offer_skip++;
            rt_ret_stdcall(0, 3);
            return;
        }
    }
    NATIVE_OR(00842e10);
}

/* Level 3, step 2: background matches. SimulatedStats::play_daily_matches 0x84be20 (thiscall, no arguments, called
 * at 0x5cdac9) draws random pairs of its clubs (0x84be93..0x84bf31) and writes player stats of clubs with no loaded
 * league; it writes no fixture, table or history row (tier_a.c, which skips it in a Tier A run). It keeps no date of
 * its last run, so a skipped day is not played later. At level 3 it runs on one game day in TURBO_EVERY. The wrap is
 * in tier_a.c. */
int turbo_skip_background(void)
{
    return step_on(2) && in_play() && (step_on(0x40) || game_day() % TURBO_EVERY != 0);
}

/* Level 3, step 3: the cap for a staff slot (not a player, type +0 not 0xb). fill_shortlist_slot reads only list 15
 * for it ([esp+0xf] = 0xf at 0x83f8cf, the end the same at 0x83f9b6) with the transfer pointer (+0x18, [esp+0x33]
 * clear, 0x83f90c), and for each row it calls get_contract 0x4cf5a0 and days_to_end_date 0x85fa00 (0x83fbdf..
 * 0x83fc34); it has no cut by value. In the profile of level 2, days_to_end_date was 27% of fill_shortlist_slot.
 * The window: TURBO_CAP rows in a row from a random start. It is set at the slot's first call,
 * key_nation_index_of_nation 0x669340 at 0x83f40a (cdecl, every slot with a nation), with the this of 0x83f3a0
 * from its [esp+0x10] (0x83f3c4), as the level 2 window, and the wrap of 0x83b6e0 puts the lists back. */
void o_00669340(void);

RT_WRAP(00669340, turbo_staff_slot_window)
{
    if (depth && step_on(4) && in_play() && rd32(g_mem, cpu.esp) == 0x83f40fu) {
        uint32_t slot = rd32(g_mem, cpu.ebp + 8);
        uint32_t mgr = rd32(g_mem, cpu.esp + 8 + 0x10);   /* the return address and the pushed nation */
        uint32_t list = whole[15], n = whole[32 + 15];
        if (g_mem[slot] != 0xb && (int32_t)n > 0 && list >= 0x10000u && (uint64_t)list + 12ull * n <= 0xfff00000ull) {
            uint32_t hi, lo = turbo_window(g_mem + list, n, 0, 0.0, 1e300, rng_next(), cap_now(), &hi);
            n_win++, n_rows += n, n_shown += hi - lo;
            wr32(g_mem, mgr + 0x18 + 4 * 15, list + 12 * lo);
            wr32(g_mem, mgr + 0x98 + 4 * 15, hi - lo);
        }
    }
    o_00669340();
}

/* Level 4, step 3: instant results. CM3_MATCH_ENGINE::quick_simulate_match 0x6beeb0 (thiscall, its one caller
 * run_match_steps 0x6b98c0 at 0x6b98d7) plays a match the game simulates: about a tenth of a level 4 day before this
 * step. At level 4 its wrap in tier_a.c writes the Tier A instant result instead (the score from the two sides'
 * reputations, with the original's rules for extra time, away goals and penalties, cited there). The result apply
 * 0x6b5f00 then updates the table and the cup tie as before, so every fixture gets a result. No scorers, cards,
 * injuries or ratings of the match. The team selection before it (init_match 0x6b7f20) is not changed. */
int turbo_instant_result(void)
{
    return step_on(0x200) && in_play();
}

/* Level 5 (level 4b): level 4 plus three blocks of the daily staff pass body on the staff member's turbo day only.
 * The body (0x5ce4b6..0x5d5864, per staff row) was split by the addresses that every path from its start to its end
 * passes (a script over its control flow, run-logs/speed-turbo4/analysis/sections.py), and timed with marks before
 * instructions (analysis/marks.py): over 20 days at level 4 the body took about 3 s of 35 s of play, in four parts:
 * 0x5ce4b6..0x5cf584 1.0 s (block A), the player part 0x5d377a..0x5d5864 0.8 s (blocks D and E), 0x5cfa64..0x5cfd65
 * 0.7 s (the offer of a player to the clubs, 0x842c00 at 0x5cfaf6, on a roll of 1 in 20 at 0x5cfac6: market work, not
 * skipped) and the rest of 0x5cf584..0x5d377a 0.5 s, which holds the AI contract offers (0x4cda70 at 0x5d19d7,
 * 0x5d1a1f, 0x5d1cc8, 0x5d1cfa, 0x5d1dc5, 0x5d1e03) and is not skipped. No call of the body is a discipline or ban
 * function. Each skip uses a branch of the original that skips the same block (turbo_steps.py), so the state after
 * it is one the original makes:
 * - A, 0x5ce4e7..0x5cf391, run when the byte +0xa of the staff's static row is below 50 (jae 0x5cf391 at 0x5ce4e1):
 *   rolls of utils_random 0x90cfc0 (95 calls) for form and morale moods, a training report (news_post_training_report),
 *   a disliked team mate (staff_add_disliked_staff). Random daily moods: on one day in seven they come less often.
 * - D, 0x5d379e..0x5d38f9, a player with a club (je 0x5d38f9 at 0x5d3798 when edi is 0): a roll (0x5d3816) for an
 *   injury in training (0x62c510, 0x62bd10) when he is fit and not on national duty (0x7757d0). Fewer such injuries.
 * - E, 0x5d578d..0x5d5864, the end of a player's row: a roll (0x5d5792, 0x5d581a, 0x5d5826) to offer him to the clubs
 *   (0x842c00 at 0x5d585f). The original ends the row at 0x5d5864 from 0x5d5838, 0x5d583f and 0x5d584d, with ebp the
 *   staff row from [esp+0x6c].
 * The player part's training (0x5d393e..0x5d578d) runs only on a player's three days of the year (0x5d38f9..0x5d3938)
 * and is not changed. Measured against level 4 at the same time: 60 days 0.98; a season from July 2002 308 s against
 * 314 s (0.98) with 5,398 transfers against 5,315, no box; the soak 2025 to 2026/27 passed. */
static long n_block_skip;

int rt_turbo_skip_staff_block(uint32_t id)
{
    if (!step_on(0x400) || !in_play() || turbo_day_of((int)(id % 0x7fffffffu), game_day())) return 0;
    n_block_skip++;
    return 1;
}

/* Level 6 (on claude/speed-all): level 5 plus the two steps below. Profiles of level 5 (60 game days from the saves
 * of July 2002, November 2002 and March 2003, run-logs/speed-turbo6) put the contract pass 0x4c7ac0 at 10%, 18% and
 * 35% of a day, nine tenths of it in the offers of add_player_to_club_shortlists 0x842c00 in March, and the sort of
 * the position lists at 9%. Measured against level 5 at the same time: 60 days from March 0.79 with the offers loop
 * and the sort, 0.73 with the cap of OFFER_CLUBS too (transfers 276 against 284); from July 0.97. A season from July
 * 2002: 472 s against 654 s (0.72), 4,286 transfers against 5,315 (43% of turbo-off), no box; the soak 2025 to
 * 2026/27 passed. Not kept: the favoured team mate 0x548da0 on one day in 7 (no gain, twice). */
/* Level 6, step 1: the offers loop. add_player_to_club_shortlists 0x842c00 (cited at level 3) goes through all the
 * clubs of the random order [0xae2d1c], [0xae235c] of them (0x842d84..0x842df5), and calls is_national_team 0x53b900
 * for each before the level 3 test of try_add_player_to_club_shortlist 0x842e10. At level 6 the loop sees only the
 * clubs whose turbo day it is, in the same order: the wrap of 0x842c00 (tier_a.c) points [0xae2d1c] at a list of them
 * and [0xae235c] at its length for the call, and puts both back after it. try_add_player_to_club_shortlist
 * (0x842e10..0x84312b) reads neither. Of those clubs the loop sees OFFER_CLUBS in a row of the list from a random
 * start (the list is in the random order of the day). In March the contract pass 0x4c7ac0 spends nine tenths of its
 * time in these offers (a level 5 profile from the save of March 2003: the contract pass 35% of a day). */
#define OFFER_CLUBS 128u
static uint32_t offer_list, offer_cap, offer_n, offer_part;
static int offer_day = -1, offer_on;
static uint32_t offer_keep_order, offer_keep_count;

/* k list entries in a row from start, round the end of the list: n words at list, k words to out. */
void turbo_offer_part(const uint8_t *list, uint32_t n, uint32_t start, uint32_t k, uint8_t *out)
{
    for (uint32_t i = 0; i < k; i++) memcpy(out + 4 * (size_t)i, list + 4 * (size_t)((start + i) % n), 4);
}

int turbo_offers_swap(void)
{
    if (!step_on(0x800) || !in_play() || offer_on) return 0;
    uint32_t order = rd32(g_mem, 0xae2d1cu), n = rd32(g_mem, 0xae235cu), base = rd32(g_mem, 0xae23b4u);
    if (order < 0x10000u || base < 0x10000u || (int32_t)n <= 0) return 0;
    if (n > offer_cap) {
        offer_list = rt_alloc(4 * n);
        if (!offer_list) return 0;
        offer_cap = n;
        offer_day = -1;
    }
    if (offer_day != game_day()) {
        offer_n = 0;
        for (uint32_t i = 0; i < n; i++) {
            uint32_t idx = rd32(g_mem, order + 4 * i), id = rd32(g_mem, base + idx * 0x245u);
            if (id < 0x7fffffffu && turbo_day_of((int)id, game_day())) wr32(g_mem, offer_list + 4 * offer_n++, idx);
        }
        offer_day = game_day();
    }
    offer_keep_order = order;
    offer_keep_count = n;
    uint32_t show = offer_list, count = offer_n;
    if (step_on(0x4000) && offer_n > OFFER_CLUBS) {   /* OFFER_CLUBS of them in a row, from a random start */
        if (!offer_part) offer_part = rt_alloc(4 * OFFER_CLUBS);
        if (offer_part) {
            turbo_offer_part(g_mem + offer_list, offer_n, (uint32_t)(rng_next() % offer_n), OFFER_CLUBS,
                             g_mem + offer_part);
            show = offer_part;
            count = OFFER_CLUBS;
        }
    }
    wr32(g_mem, 0xae2d1cu, show);
    wr32(g_mem, 0xae235cu, count);
    offer_on = 1;
    return 1;
}

void turbo_offers_restore(void)
{
    wr32(g_mem, 0xae2d1cu, offer_keep_order);
    wr32(g_mem, 0xae235cu, offer_keep_count);
    offer_on = 0;
}

/* Level 6, step 2: the sort of the position lists (sort_position_lists 0x83a780, called each day at 0x5cda56) on the
 * day of a build (0x839e60 at 0x5cda46) and on one game day in TURBO_EVERY. The keys +8 change only in the sort, so
 * the lists stay sorted for the window. The wraps are in tier_a.c. */
static int built_day = -1;

void turbo_note_build(void)
{
    if (rd32(g_mem, cpu.esp) == 0x5cda4bu) built_day = game_day();
}

int turbo_skip_sort(void)
{
    return step_on(0x2000) && in_play() && rd32(g_mem, cpu.esp) == 0x5cda5bu && built_day != game_day() &&
           game_day() % TURBO_EVERY != 0;
}
