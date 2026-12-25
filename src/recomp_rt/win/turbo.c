/* The test turbo RECOMP_TURBO=<level> (test only, never a game option). */
#include "shortlist_marks.h"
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

/* The steps of levels 3 (bits below 0x10) and 4. */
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

/* count_slots_with_bids 0x844540, thiscall (club, slot kind), ret 8. */
void o_00844540(void);

RT_WRAP(00844540, turbo_count_slots_with_bids)
{
    uint32_t mgr = cpu.ecx, shop = rt_arg(0);          /* issue 290: the stale marks of a computer club */
    if (shortlist_marks_waiting(g_mem, mgr, shop) && shortlist_marks_computer_club(g_mem, shop))
        shortlist_marks_drop(g_mem, mgr, shop);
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

/* Level 2. */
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

/* The window of one list of n rows (12 bytes each, the key +8 sorted from low to high): its first row, and in *hi the
 * row after its last. */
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
static uint32_t whole[LIST_WORDS];          /* the 48 words at the start of the outermost one: the whole lists. */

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

/* The self-test of turbo_window. */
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

/* Level 3, step 1. */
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

/* Level 3, step 2: background matches. */
int turbo_skip_background(void)
{
    return step_on(2) && in_play() && (step_on(0x40) || game_day() % TURBO_EVERY != 0);
}

/* Level 3, step 3. */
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

/* Level 4, step 3: instant results. */
int turbo_instant_result(void)
{
    return step_on(0x200) && in_play();
}

/* Level 5 (level 4b): level 4 plus three blocks of the daily staff pass body on the staff member's turbo day only. */
static long n_block_skip;

int rt_turbo_skip_staff_block(uint32_t id)
{
    if (!step_on(0x400) || !in_play() || turbo_day_of((int)(id % 0x7fffffffu), game_day())) return 0;
    n_block_skip++;
    return 1;
}

/* Level 6 (on claude/speed-all): level 5 plus the two steps below. */
/* Level 6, step 1. */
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

/* Level 6, step 2. */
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
