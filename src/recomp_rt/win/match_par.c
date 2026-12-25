/* Match days on several cores (issue 76, N2 Decision 1; docs/research/2026-12-06-nm-par.md). A test switch for now,
 * off by default. Off, the game is that of the base, byte for byte.
 *
 * RECOMP_MATCH_SEEDS=1: the per-match seed mode. RECOMP_MATCH_THREADS=<n> (default 1): n worker processes; n above 1
 * sets the seed mode. Max approved this on 12 November 2026 (0.8.0 spec "Speed (76)", Q23): a match takes its numbers
 * from its own stream, so the results differ from the one-thread game, but follow the game's rules and repeat exactly
 * from a seed, for every n.
 *
 * Where. MATCH_DAY::play_matches 0x6b4360 plays the matches that are left at the end of the day. Its inline loop
 * (0x6b493d..0x6b4df0) takes the entries in order. For an entry not played (+0x47 is 0xff, 0x6b49db..0x6b49e8) with no
 * engine (+0x57, 0x6b49ee) and no human club (human_manager_is_human_club 0x600a50 with (club, 0, +0x44 or +0x45, 0, 0),
 * 0x6b4a06 and 0x6b4a1d), it starts the match: VIRTUAL_STAFF::fill_fixture_squads 0x90d2f0 (-2) on [0xde2f70]
 * (0x6b4a43), operator new 0xf63b 0x944cf1 (0x6b4a4d), the engine's constructor 0x6b7e50 (0x6b4a66), +0x57,
 * match_day_can_quick_simulate 0x6b66a0 (0x6b4ae3) and init_match 0x6b7f20 (0x6b4af2). It runs the engine,
 * run_match_steps 0x6b98c0 (-1), until it gives 2 or 8 (0x6b4afa..0x6b4b29: +0x67 the state, [day+0x25] one up at the
 * last call). It finishes the match: the stats (new 0xd7a, the vector constructor 0x9463af for 2 x 0x625 bytes at
 * +0x11f, +0x5f), the record 0x7293f0 on [0xb6b7c0] (0x6b4bf9), the engine's destructor 0x6b97a0 and delete 0x944c94
 * (0x6b4c07), +0x57 to 0, VIRTUAL_STAFF::free_fixture_squads 0x90d6b0 (0x6b4c23), and, for an engine whose byte +0 is 0,
 * a progress line (0x6b4c28..0x6b4dc9: sprintf 0x66f4e0 into 0xde1f64, then 0x802f80 on the window list 0xb74450). A
 * human club with the engine on (ENABLE_MATCH_ENGINE [0xa5a390]) leaves the loop (0x6b4a29 to 0x6b4df5): the current
 * background match finishes (0x6b5ce0 with 1), the loop starts again at 0x6b4383, and the watched branch plays it.
 * The loop starts with 0x5e8160 at 0x6b4928 (a getter of [0x9cd804]); this file wraps that call.
 *
 * The seed mode, at that call, for the entries that the loop would play before it leaves (a segment):
 * 1. The matches go in entry order, in batches of BATCH. Each match takes the numbers of the entry's own
 *    stream: the pool pointer [0xde1f60], offset [0xde1f5c] and C library seed [0xad6c30] are a hash of the main
 *    stream when MATCH_DAY::MATCH_DAY 0x6b3c10 made the day (match_numbers.c calls match_par_day), the date and the
 *    entry's index.
 * 2. Start and engine, in n forked workers. A worker takes the next match from a shared counter, sets its registers, x87
 *    state and stream, starts the match (the squads, the engine, init_match with the choice of both teams), runs
 *    0x6b98c0 as the loop above, and records every byte that the match changed: all of g_mem is
 *    read-only in the worker, and the fault handler keeps a copy of each page at its first write. Then it puts each
 *    written page back and makes it read-only again, so every match starts from the same memory in any worker.
 *    Blocks that the engine takes come from the match's slot of the arena at RT_ARENA_BASE (heap.c), so their
 *    addresses do not depend on the worker; a free of another block is noted and done later by the game process.
 * 3. Merge and finish, in the game process, in entry order: the changed bytes of each match, its noted frees, then
 *    the main stream as it was, then the finish of each match (stats, 0x7293f0, destructor, progress line) as the
 *    loop does it. The loop then finds these entries played (+0x47) and goes on as before.
 *
 * Host state in a worker. g_mem, cpu and fpu are set again for each match. The heap of the game process is not
 * touched (new blocks come from the slot; frees of other blocks wait). The work pump of user32.c (SDL events) is off.
 * The instant-result numbers of tier_a.c (turbo 4 and up) get a state per match. An error box (0x5e8290, MessageBoxA),
 * a file call (CreateFileA, ReadFile, WriteFile), an unwinding out of the engine and a fatal line end the worker, and the
 * game process plays the match (play_here). Counters of other runtime files that only print at the end (fullplay.c counts its matches at the start, in
 * the game process) may miss the worker's part. The SEH slot at g_mem 0 comes back to its value at the end of a match.
 *
 * RECOMP_MATCH_THREADS_CHECK=1: lists the bytes that two matches of a batch change (address, count), without the
 * stacks, the SEH slot, [0xb67a64] (the engine of compare_action_order 0x6bd840, read at 0x6bd84e) and the stream
 * words. It stops the run with a report when a block of a slot is still live after the batch's finish. Not on
 * Windows (no fork). */
#include "market_par.h"
#include "win.h"

#include <stdlib.h>

#ifdef _WIN32
void match_par_day(uint32_t day) { (void)day; }
int match_par_seeds(void) { return 0; }
void match_par_worker_stop(const char *what) { (void)what; }
int match_par_add_node(void) { return 0; }
int rt_sim_match(uint32_t fixture) { (void)fixture; return 0; }
void rt_sim_play(void) { }
#else
#include <signal.h>
#include <stdarg.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define RND_PTR 0xde1f60u          /* utils_random 0x90cfc0: the pointer into the pool */
#define RND_OFF 0xde1f5cu          /* the offset added to each word */
#define CRT_SEED 0xad6c30u         /* the seed of rand() 0x946a04 and srand() 0x9469fa */
#define POOL 0xaa2454u
#define POOL_WORDS 51000u
#define DATE 0xae2c90u             /* s16 day of the year, s16 year */
#define ENGINE_NOW 0xb67a64u       /* the engine that compare_action_order 0x6bd840 reads (0x6bd84e) */
#define MATCH_ENGINE_ON 0xa5a390u  /* ENABLE_MATCH_ENGINE */
#define STAFF 0xde2f70u            /* the VIRTUAL_STAFF object */
#define STATS_TABLE 0xb6b7c0u      /* this of the record 0x7293f0 */
#define LINES 0xb74450u            /* the window list of the progress lines (0x802f80) */
#define TEXT 0xde1f64u             /* the text buffer of the progress line */

#define F_GETTER 0x5e8160u
#define F_FILL_SQUADS 0x90d2f0u
#define F_NEW 0x944cf1u
#define F_ENGINE_NEW 0x6b7e50u
#define F_CAN_QUICK 0x6b66a0u
#define F_INIT_MATCH 0x6b7f20u
#define F_STEPS 0x6b98c0u
#define F_VEC_CTOR 0x9463afu
#define F_RECORD 0x7293f0u
#define F_ENGINE_FREE 0x6b97a0u
#define F_DELETE 0x944c94u
#define F_FREE_SQUADS 0x90d6b0u
#define F_HUMAN 0x600a50u
#define F_SPRINTF 0x66f4e0u
#define F_ADD_LINE 0x802f80u

#define RA_LOOP 0x6b492du          /* the return address of the call 0x5e8160 at 0x6b4928 */
#define ENTRY_SIZE 0x69u
#define FIXTURE_SIZE 0x4fu         /* the fixture of an entry, at +4 */
#define ENGINE_SIZE 0xf63bu
#define RECORD_SIZE 0xd7au         /* the statistics record of a match (0x6b4b2b) */
#define SIM_RECORD 0xdd7168u       /* the static one of the simulated matches (0x84c404) */

#define BATCH 512u                                 /* matches of one batch: fixed, not tied to n. A day has fewer, so
                                                    * its matches all start from the same memory, and n forks do */
#define SLOT_SIZE (RT_ARENA_SIZE / BATCH)          /* 512 KB of the arena for each match (it takes some 90 KB) */
#define RES_CAP (2u << 20)                         /* bytes of changes for each match */
#define MAX_DEFER 16384u
#define MAX_KNOCKS 1024u           /* noted calls of a match (knocks, referee, tactic results) */
#define INJURY 0xb63d28u           /* the Injury object; +0x28 its LLIST of the day's match knocks */
#define OFFICIALS 0xb74340u        /* the OfficialsManager; +0 its rows of 17 bytes per official */
#define TACTICS 0xde1d08u          /* the Tactics store; +0 its tactic statistics rows of 0x28 bytes */
/* Injury::update_player_fitness 0x62c680 keeps the season dates of the last club it asked for (0x62c94a..0x62c9a4):
 * +0 the day, +8 the flags of the static dates, +0x10 the start, +0x18 the end, +0x24 the club, +0x28 the answer. */
#define FITNESS_MEMO 0xb63d08u
#define FITNESS_MEMO_SIZE 0x2cu
#define MAX_PAGES 32768u
#define SPAN 0x100000000ull
#define GAME_STACK_LO 0x10000000u
#define GAME_STACK_HI 0x11000000u

void o_005e8160(void);
void o_0062be00(void);
void o_0079ce10(void);
void o_00896290(void);
void o_0068d0d0(void);

static int mode = -1;              /* -1: not read, 0: off, 1: seed mode */
static int threads = 1, check;

/* The match day: the main stream when MATCH_DAY::MATCH_DAY made it. */
static uint32_t day_obj, day_ptr, day_off, day_date;

void match_par_day(uint32_t day)
{
    day_obj = day;
    day_ptr = rd32(g_mem, RND_PTR);
    day_off = rd32(g_mem, RND_OFF);
    day_date = rd32(g_mem, DATE);
}

static uint32_t mix(uint32_t h)
{
    h ^= h >> 16;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    return h ^ (h >> 16);
}

typedef struct { uint32_t ptr, off, seed; } Stream;

static Stream read_stream(void)
{
    return (Stream){rd32(g_mem, RND_PTR), rd32(g_mem, RND_OFF), rd32(g_mem, CRT_SEED)};
}

static void write_stream(Stream s)
{
    wr32(g_mem, RND_PTR, s.ptr);
    wr32(g_mem, RND_OFF, s.off);
    wr32(g_mem, CRT_SEED, s.seed);
}

/* The stream of entry index i of the match day. */
static Stream entry_stream(uint32_t i)
{
    uint32_t h = mix(day_ptr * 0x27d4eb2fu ^ day_off * 0x165667b1u ^ day_date * 0x9e3779b1u ^ mix(i + 0x51ed27u));
    h = mix(h ^ 0x6a09e667u);
    return (Stream){POOL + 4u * (h % POOL_WORDS), (h >> 8) & 0x7fffu, mix(h ^ 0xbb67ae85u)};
}

/* ---- reports ---- */
static double now_s(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + t.tv_nsec / 1e9;
}

static uint64_t n_batches, n_matches, n_sims, n_segments, n_bytes, n_runs, n_defer, n_reruns, n_here;
static uint32_t max_pages, max_top, max_live_after;
static double t_engine, t_merge, t_finish;

/* Conflicts of the check: a byte range that two or more matches of a batch changed. */
typedef struct { uint32_t addr, len, most, batches, first_date, differ; } Conflict;
static Conflict *conf;
static uint32_t conf_n, conf_cap;

static void conflict_note(uint32_t addr, uint32_t len, uint32_t count, uint32_t differ)
{
    for (uint32_t i = 0; i < conf_n; i++)                 /* the list stays short: a linear search is enough */
        if (conf[i].addr == addr) {
            if (len > conf[i].len) conf[i].len = len;
            if (count > conf[i].most) conf[i].most = count;
            conf[i].batches++;
            conf[i].differ += differ;
            return;
        }
    if (conf_n == conf_cap) {
        conf_cap = conf_cap ? conf_cap * 2 : 256;
        conf = realloc(conf, conf_cap * sizeof *conf);
        if (!conf) rt_fatal("match threads: out of host memory");
    }
    conf[conf_n++] = (Conflict){addr, len, count, 1, rd32(g_mem, DATE), differ};
}

static int by_addr(const void *x, const void *y)
{
    const Conflict *a = x, *b = y;
    return a->addr < b->addr ? -1 : a->addr > b->addr;
}

static uint32_t block_holding(uint32_t x)
{
    if (x < RT_HEAP_BASE) return 0;
    for (uint32_t c = (x & ~15u); c > x - (4u << 20) && c >= RT_HEAP_BASE + 16; c -= 16)
        if (rd32(g_mem, c - 8) == 0x55534544u && c + rd32(g_mem, c - 12) > x) return c;
    return 0;
}

/* Who points at a block (research of the check): the image and the heap, three steps up. */
static void pointed_at(uint32_t b, int depth)
{
    uint32_t top = rt_heap_top(), hits = 0;
    for (uint32_t x = 0x401000u; x < top && hits < 4; x += 4) {
        if (x == 0x1000000u) x = RT_HEAP_BASE;
        if (rd32(g_mem, x) != b) continue;
        uint32_t ob = block_holding(x);
        fprintf(stderr, "recomp: match threads check: %*sblock %#x is pointed at from %#x (block %#x of %u bytes at +%#x, "
                "first word %#x)\n", 2 * depth, "", b, x, ob, ob ? rd32(g_mem, ob - 16) : 0, ob ? x - ob : 0,
                ob ? rd32(g_mem, ob) : 0);
        if (ob && depth < 3) pointed_at(ob, depth + 1);
        hits++;
    }
}

static void report(void)
{
    if (mode != 1) return;
    fprintf(stderr, "recomp: match threads: %d, %llu segments, %llu batches, %llu matches (%llu simulated); starts and engines %.1f s "
            "(wall), merge %.1f s, finish %.1f s; %llu matches ran again, %llu in the game process; %llu runs, %llu bytes, %llu frees noted; at most %u "
            "pages and %u arena bytes a match\n", threads, (unsigned long long)n_segments, (unsigned long long)n_batches,
            (unsigned long long)n_matches, (unsigned long long)n_sims, t_engine, t_merge, t_finish, (unsigned long long)n_reruns, (unsigned long long)n_here,
            (unsigned long long)n_runs,
            (unsigned long long)n_bytes, (unsigned long long)n_defer, max_pages, max_top);
    if (!check) return;
    qsort(conf, conf_n, sizeof *conf, by_addr);
    fprintf(stderr, "recomp: match threads check: %u byte ranges changed by two or more matches of a batch\n", conf_n);
    for (uint32_t i = 0; i < conf_n; i++) {
        char where[120] = "";
        uint32_t a = conf[i].addr;
        if (a >= RT_HEAP_BASE && a < RT_HEAP_BASE + RT_HEAP_ARENA)    /* the heap block that holds it: its header */
            for (uint32_t b = (a & ~15u); b > a - (8u << 20) && b >= RT_HEAP_BASE + 16; b -= 16)
                if (rd32(g_mem, b - 8) == 0x55534544u && b + rd32(g_mem, b - 12) > a) {
                    snprintf(where, sizeof where, ", block %#x of %u bytes at +%#x, first word %#x", b,
                             rd32(g_mem, b - 16), a - b, rd32(g_mem, b));
                    static uint32_t said[64], nsaid;
                    int seen = 0;
                    for (uint32_t q = 0; q < nsaid; q++) seen |= said[q] == b;
                    if (!seen && nsaid < 64) {
                        said[nsaid++] = b;
                        pointed_at(b, 0);
                    }
                    break;
                }
        fprintf(stderr, "recomp: match threads check: conflict %#x %u bytes, at most %u matches, %u batches, %s, first "
                "%d/%d%s\n", a, conf[i].len, conf[i].most, conf[i].batches,
                conf[i].differ ? "other values" : "the same value", (int16_t)conf[i].first_date,
                (int16_t)(conf[i].first_date >> 16), where);
    }
}

static void stop_run(const char *fmt, ...) __attribute__((noreturn, format(printf, 1, 2)));
static void stop_run(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "recomp: match threads: STOP at %d/%d: ", (int16_t)rd16(g_mem, DATE),
            (int16_t)rd16(g_mem, DATE + 2));
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    fflush(NULL);
    exit(86);
}

static void read_mode(void)
{
    const char *v = getenv("RECOMP_MATCH_THREADS");
    threads = v && atoi(v) > 0 ? atoi(v) : 1;
    if (threads > 64) threads = 64;
    v = getenv("RECOMP_MATCH_SEEDS");
    mode = (v && *v && strcmp(v, "0")) || threads > 1;
    v = getenv("RECOMP_MATCH_THREADS_CHECK");
    check = mode && v && *v && strcmp(v, "0");
    if (mode) {
        fprintf(stderr, "recomp: match threads: per-match seeds, %d worker%s%s\n", threads, threads > 1 ? "s" : "",
                check ? ", check" : "");
        atexit(report);
    }
}

/* Both sides of a network game must play the same matches, and the other side may run another mode: the original path. */
int match_par_seeds(void)
{
    if (mode < 0) read_mode();
    return mode && !net_session_joined() && !net_session_hosting();
}

/* ---- calls into the game ---- */
static void need_no_unwind(const char *what)
{
    if (rt_unwinding) match_par_worker_stop("an unwinding out of a call of the game");
    if (rt_unwinding) stop_run("an unwinding out of %s", what);
}

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    need_no_unwind("a call of the game");
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int n, const uint32_t *args)
{
    uint32_t r = rt_callback(fn, n, args);
    need_no_unwind("a call of the game");
    return r;
}

/* ---- shared results ---- */
typedef struct {
    volatile uint32_t done;        /* 0 waiting, 1 done, 2 stopped */
    uint32_t result, incs, nruns, bytes, ndefer, live, top, pages, worker, nknocks;
    int8_t quick_byte;             /* engine byte +0 after init_match: 0 gives a progress line (0x6b4aff, 0x6b4c28) */
    char why[200];
} FixRes;

typedef struct {
    volatile uint32_t next;
    uint32_t nfix;
    uint32_t pend[BATCH];          /* the batch indices of this round's matches */
} ShHead;

static uint8_t *shm;
static ShHead *sh;
static FixRes *res;
static uint32_t *sh_defer;         /* [BATCH][MAX_DEFER] */
static uint8_t *sh_data;           /* [BATCH][RES_CAP] */
/* A call that a worker notes and the game process makes at the merge. */
enum { OP_KNOCK = 1, OP_REFEREE, OP_TACTIC, OP_APPEND, OP_ADD_NODE };
typedef struct { uint8_t type, b[3]; uint32_t a, c; } Knock;
static Knock *sh_knocks;           /* [BATCH][MAX_KNOCKS] */

/* The matches of the batch (the game process fills these before the fork). */
static struct {
    uint32_t index, entry, slot;
} batch[BATCH];
static uint32_t batch_n;
static int sims;                   /* the batch is of simulated matches (rt_sim_play) */
static uint32_t slot_live[BATCH], slot_top[BATCH];

/* The virtual players. VIRTUAL_STAFF::fill_fixture_squads 0x90d2f0 tops a short squad up with made-up players, and
 * for a match that nobody watches (-2) they always sit in the same 50 rows of three tables, 25 a side (0x90e760:
 * 0x90e7d8, 0x90e88c): the original plays such matches one after the other. So the rows are no part of a match's
 * changes: those that the match filled go with it, and come back for its finish. The others keep what an earlier match
 * left there, as in the original: the day's statistics read the id of a row by pointer after all matches, and an id
 * below the staff count would be a real person. */
#define VIRT_FIRST 0x320u
#define VIRT_ROWS 50u
#define VIRT_BYTES (0x6eu + 0x46u + 0x4fu)     /* of one virtual player */
static uint8_t *sh_virt;           /* [BATCH][VIRT_ROWS][VIRT_BYTES] */
static uint8_t *sh_record;         /* [BATCH][RECORD_SIZE], of simulated matches */

static uint8_t *virt_row(int table, uint32_t i, uint32_t *size)
{
    static const struct { uint32_t table, count, size; } t[] = {
        {0xae23bcu, 0xae2364u, 0x6eu},         /* staff; +4 the first name, which a filled row has (0x90e133, 0x90e178) */
        {0xae23c4u, 0xae236cu, 0x46u},         /* player records (0x90e0f1..0x90e102) */
        {0xae2d0cu, 0xae2364u, 0x4fu},         /* the links to contracts and more */
    };
    *size = t[table].size;
    return g_mem + rd32(g_mem, t[table].table) + (rd32(g_mem, t[table].count) + VIRT_FIRST + i) * t[table].size;
}

static void virt_copy(uint8_t *host, int put)
{
    uint32_t size;
    for (uint32_t i = 0; i < VIRT_ROWS; i++)
        if (put ? rd32(host + i * VIRT_BYTES, 4) : 1)
            for (uint32_t t = 0, at = i * VIRT_BYTES; t < 3; t++, at += size) {
                uint8_t *g = virt_row((int)t, i, &size);
                if (!put) memcpy(host + at, g, size);
                else if (memcmp(g, host + at, size)) memcpy(g, host + at, size);
            }
}

/* ---- the worker ---- */
static int in_worker;
static uint32_t cur;               /* the batch index of the worker's match */
static uint32_t pg_size;
static uint32_t *trk_pages, trk_n, trk_overflow;
static uint8_t *undo;
static int tracking;
static uint32_t watch_lo, watch_hi;
static struct { uint32_t id; uint8_t category, severity; } knocks[MAX_KNOCKS];   /* the worker's view (0x62be00) */
static uint32_t knock_n;

static int is_stack(uint32_t a)
{
    return (a >= GAME_STACK_LO && a < GAME_STACK_HI) || (a >= RT_STACK_BASE && a < RT_STACK_BASE + RT_STACK_SIZE);
}

/* What goes back before the changes of a match are recorded: it is no result of the match, or it goes with it another
 * way. The memo of 0x62c680 (its fields belong together, so no merge of them), the virtual players' rows (three
 * tables), and of a simulated match the static record and the block of its engine, which is freed. */
static struct { uint32_t at, size; } aside[6];

static void on_fault(int sig, siginfo_t *si, void *uc)
{
    (void)uc;
    uintptr_t p = (uintptr_t)si->si_addr, b = (uintptr_t)g_mem;
    if (tracking && p >= b && p - b < SPAN) {
        uint32_t a = (uint32_t)(p - b) & ~(pg_size - 1);
        if (watch_lo && (uint32_t)(p - b) >= watch_lo && (uint32_t)(p - b) < watch_hi) {
            /* RECOMP_MATCH_THREADS_WATCH=<lo>-<hi> (research): the first write of a match into the page of the range
             * names the return addresses of the game on the stack. */
            char line[600];
            int n = snprintf(line, sizeof line, "recomp: match threads watch: write at %#x, stack",
                             (uint32_t)(p - b));
            for (uint32_t k = 0, hits = 0; k < 300 && hits < 14 && n < 560; k++) {
                uint32_t v = rd32(g_mem, cpu.esp + 4 * k);
                if (v >= 0x401000u && v < 0x944000u) n += snprintf(line + n, sizeof line - n, " %#x", v), hits++;
            }
            snprintf(line + n, sizeof line - n, "\n");
            write(2, line, strlen(line));
        }
        if (trk_n < MAX_PAGES) {
            memcpy(undo + (size_t)trk_n * pg_size, g_mem + a, pg_size);
            trk_pages[trk_n++] = a;
            mprotect(g_mem + a, pg_size, PROT_READ | PROT_WRITE);
        } else {
            trk_overflow = 1;          /* the page stays writable and is not put back: the match fails below */
            mprotect(g_mem + a, pg_size, PROT_READ | PROT_WRITE);
        }
        return;
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

static void worker_fail(const char *what)
{
    FixRes *r = &res[cur];
    snprintf(r->why, sizeof r->why, "%s", what);
    r->worker = (uint32_t)getpid();
    r->done = 2;
    fflush(NULL);
    _exit(3);
}

void match_par_worker_stop(const char *what)
{
    if (mp_worker) mp_bail();                  /* a worker of market_par.c leaves the item to the game process */
    if (in_worker) worker_fail(what);
}

static void worker_fatal(void)
{
    worker_fail("a fatal line (see the log)");
}

static void defer_note(uint32_t addr)
{
    FixRes *r = &res[cur];
    if (r->ndefer >= MAX_DEFER) worker_fail("more frees of other blocks than the list holds");
    sh_defer[(size_t)cur * MAX_DEFER + r->ndefer++] = addr;
}

static int by_u32(const void *x, const void *y)
{
    uint32_t a = *(const uint32_t *)x, b = *(const uint32_t *)y;
    return a < b ? -1 : a > b;
}

/* Records the changed bytes of the match's pages, puts the pages back and makes them read-only again. */
static void collect_and_restore(FixRes *r)
{
    uint8_t *out = sh_data + (size_t)cur * RES_CAP, *end = out + RES_CAP;
    uint32_t used = 0, runs = 0;
    /* The page copies follow trk_pages: sort an index, not the pages. */
    uint32_t *order = malloc((size_t)trk_n * 8);
    if (!order) worker_fail("out of host memory");
    for (uint32_t i = 0; i < trk_n; i++) order[2 * i] = trk_pages[i], order[2 * i + 1] = i;
    qsort(order, trk_n, 8, by_u32);
    for (uint32_t k = 0; k < trk_n; k++) {
        uint32_t a = order[2 * k], i = order[2 * k + 1];
        const uint8_t *was = undo + (size_t)i * pg_size;
        uint8_t *now = g_mem + a;
        for (uint32_t t = 0; t < sizeof aside / sizeof *aside; t++) {
            uint32_t lo = aside[t].at, hi = lo + aside[t].size;
            if (lo < a) lo = a;
            if (hi > a + pg_size) hi = a + pg_size;
            if (lo < hi) memcpy(now + (lo - a), was + (lo - a), hi - lo);
        }
        if (!is_stack(a) && memcmp(now, was, pg_size)) {
            uint32_t j = 0;
            while (j < pg_size) {
                if (!(j & 7) && !memcmp(now + j, was + j, 8)) { j += 8; continue; }   /* most of a page */
                if (now[j] == was[j]) { j++; continue; }
                uint32_t s = j;
                while (j < pg_size && now[j] != was[j]) j++;
                uint32_t len = j - s, room = 8 + ((len + 3) & ~3u);
                if (out + used + room > end) worker_fail("more changed bytes than the result holds");
                wr32(out + used, 0, a + s);
                wr32(out + used + 4, 0, len);
                memcpy(out + used + 8, now + s, len);
                used += room;
                runs++;
            }
        }
        memcpy(now, was, pg_size);
        mprotect(now, pg_size, PROT_READ);
    }
    free(order);
    r->pages = trk_n;
    r->nruns = runs;
    r->bytes = used;
    trk_n = 0;
}

static void play_match(uint32_t k);

static void worker_main(int w)
{
    in_worker = 1;
    win_work_limit = 0xffffffffu;              /* no SDL event pump in a worker (user32.c) */
    rt_on_fatal = worker_fatal;
    rt_arena_defer = defer_note;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGSEGV, &sa, NULL);
    Cpu c0 = cpu;
    Fpu f0 = fpu;
    const char *wv = getenv("RECOMP_MATCH_THREADS_WATCH");
    if (wv) {
        char *e;
        watch_lo = (uint32_t)strtoul(wv, &e, 16);
        watch_hi = *e == '-' ? (uint32_t)strtoul(e + 1, NULL, 16) : watch_lo + 1;
    }
    for (uint32_t t = 0, size; t < 3; t++) {
        aside[t].at = (uint32_t)(virt_row((int)t, 0, &size) - g_mem);
        aside[t].size = VIRT_ROWS * size;
    }
    aside[3].at = FITNESS_MEMO, aside[3].size = FITNESS_MEMO_SIZE;
    if (sims) aside[4].at = SIM_RECORD, aside[4].size = RECORD_SIZE;
    trk_n = 0;
    tracking = 1;
    mprotect(g_mem, SPAN, PROT_READ);
    for (;;) {
        uint32_t q = __atomic_fetch_add(&sh->next, 1u, __ATOMIC_SEQ_CST);
        if (q >= sh->nfix) break;
        uint32_t j = sh->pend[q];
        cur = j;
        FixRes *r = &res[j];
        r->worker = (uint32_t)w;
        cpu = c0;
        fpu = f0;
        rt_unwinding = 0;
        uint32_t lo = RT_ARENA_BASE + batch[j].slot * SLOT_SIZE;
        rt_arena_begin(lo, lo + SLOT_SIZE);
        knock_n = 0;
        play_match(j);
        r->live = rt_arena_end(&r->top);
        if (trk_overflow) worker_fail("more written pages than the worker holds");
        collect_and_restore(r);
        __atomic_store_n(&r->done, 1u, __ATOMIC_SEQ_CST);
    }
    fflush(NULL);
    _exit(0);
}

/* Injury::record_match_injury 0x62be00, thiscall (Injury [0xb63d28], staff, &category, &severity), ret 0xc. The day's
 * match knocks are one list of the Injury object at +0x28 (LLIST: +0 count, +2 head, +6 tail, +0xa cursor; a node:
 * +0 data, +6 next). The function makes the list when there is none (0x62be1c..0x62be50), walks it with the cursor
 * (0x68d1b0) for the staff's entry (6 bytes: staff id, category, severity), and either merges the knock into it
 * (0x62bebc..0x62bf53: the same category adds the severity up to 100, else the worse knock stays) and writes the
 * entry back to the two arguments, or adds a new entry at the tail (0x68d0d0). All matches of a batch append to the
 * one list, so the merge of their bytes would lose entries. In a worker this wrap does the same on a view of its own
 * (the list as the batch found it, plus the knocks of this match) and notes the call; the game process makes the call
 * at the merge, in match order. A player plays one match a day, so a match sees the same entries as in the game of
 * one thread. The only caller is 0x6d09ed in the injury step 0x6d0980, which reads only the two arguments after it. */

RT_WRAP(0062be00, injury_record_match_knock)
{
    if (!in_worker) {
        o_0062be00();
        return;
    }
    uint32_t staff = rt_arg(0), cat_at = rt_arg(1), sev_at = rt_arg(2), id = rd32(g_mem, staff);
    uint8_t cat = rd8(g_mem, cat_at), sev = rd8(g_mem, sev_at);
    FixRes *r = &res[cur];
    if (r->nknocks >= MAX_KNOCKS) worker_fail("more match knocks than the list holds");
    sh_knocks[(size_t)cur * MAX_KNOCKS + r->nknocks++] = (Knock){OP_KNOCK, {cat, sev, 0}, staff, 0};
    int found = -1;
    for (uint32_t i = 0; i < knock_n; i++)
        if (knocks[i].id == id) found = (int)i;
    if (found < 0) {
        uint32_t list = rd32(g_mem, rd32(g_mem, INJURY) + 0x28);
        for (uint32_t node = list ? rd32(g_mem, list + 2) : 0; node; node = rd32(g_mem, node + 6)) {
            uint32_t d = rd32(g_mem, node);
            if (rd32(g_mem, d) != id) continue;
            if (knock_n >= MAX_KNOCKS) worker_fail("more match knocks than the list holds");
            knocks[knock_n] = (typeof(knocks[0])){id, rd8(g_mem, d + 4), rd8(g_mem, d + 5)};
            found = (int)knock_n++;
            break;
        }
    }
    if (found < 0) {
        if (knock_n >= MAX_KNOCKS) worker_fail("more match knocks than the list holds");
        knocks[knock_n++] = (typeof(knocks[0])){id, cat, sev};
    } else {
        typeof(knocks[0]) *k = &knocks[found];
        if (k->category == cat) {
            int sum = (int8_t)sev + (int8_t)k->severity;
            k->severity = sum > 100 ? 100 : (uint8_t)(sev + k->severity);
        } else if ((int8_t)sev > (int8_t)k->severity) {
            k->severity = sev;
            k->category = cat;
        }
        wr8(g_mem, cat_at, k->category);
        wr8(g_mem, sev_at, k->severity);
    }
    rt_ret_stdcall(cpu.eax, 3);
}

static void note_call(uint8_t type, uint32_t a, uint8_t b0, uint8_t b1, uint8_t b2)
{
    FixRes *r = &res[cur];
    if (r->nknocks >= MAX_KNOCKS) worker_fail("more noted calls than the list holds");
    sh_knocks[(size_t)cur * MAX_KNOCKS + r->nknocks++] = (Knock){type, {b0, b1, b2}, a, 0};
}

/* OfficialsManager::record_match_stats 0x79ce10, thiscall (OfficialsManager [0xb74340], stats), ret 4: adds the
 * match to the referee's row (+0xf cards, +8 and +0xa sums, +0x10 last rating, +0xc games, +4 the average; rows of 17
 * bytes at [this], 0x79ce46..0x79ced7). Its only caller is CM3_MATCH_ENGINE::record_referee_rating 0x6d4a20 (0x6d4b58)
 * at the end of a match, with the stats on its stack (+0 the official's index, +4..+6 three bytes). A referee can
 * have two matches of a batch, and the merge would keep one of the two additions. A worker notes the call, and the game
 * process makes it at the merge. */
RT_WRAP(0079ce10, officials_record_match)
{
    if (!in_worker) {
        o_0079ce10();
        return;
    }
    uint32_t st = rt_arg(0);
    if (st) note_call(OP_REFEREE, rd32(g_mem, st), rd8(g_mem, st + 4), rd8(g_mem, st + 5), rd8(g_mem, st + 6));
    else note_call(OP_REFEREE, 0, 0, 0, 0xff);
    rt_ret_stdcall(cpu.eax, 1);
}

/* Tactics::record_tactic_result 0x896290, thiscall (Tactics [0xde1d08], fixture), ret 4: adds the result to the row
 * of the tactic of each AI club ([this+0x601] at the club id times 0x91, +0: the tactic; the row of 0x28 bytes at
 * [this] + tactic * 0x28: played, won, drawn, lost, goals, points and three ratios, 0x89640b..0x896531). It reads the
 * fixture's clubs (+0x1c, +0x20) and their scores (0x7e4750). run_match_steps 0x6b98c0 calls it once at the end of a
 * match (0x6ba9a0), after the final score (0x6ba954..0x6ba98b). Two clubs of a batch with one tactic would lose an
 * addition in the merge. A worker notes the call, and the game process makes it at the merge with the merged fixture. */
RT_WRAP(00896290, tactics_record_result)
{
    if (!in_worker) {
        o_00896290();
        return;
    }
    note_call(OP_TACTIC, rt_arg(0), 0, 0, 0);
    rt_ret_stdcall(1, 1);
}

/* LLIST::add_tail 0x68d0d0, thiscall (list, data, s16 size), ret 8: appends a node with a copy of the data and returns
 * the copy. The engine's end of match, match_eng_update_post_match_reputations 0x6d1cc0, appends records of 0x19 bytes
 * to the match day's list [0xb67dc8] (made by MATCH_DAY::MATCH_DAY at 0x6b3c7a; 0x6d1dfb, 0x6d1f0c, 0x6d203b,
 * 0x6d233a, 0x6d2512) and reads only whether the list exists (0x6d1cdc, 0x6d2117), never the return. Matches of a
 * batch would each append to the one tail. A worker copies the data into its slot, notes the call and returns the
 * copy; the game process appends the copy at the merge and frees it. The same for the list of the filled fixtures,
 * VIRTUAL_STAFF +0x5c (0x90d40b), from which the finish of the match takes its entry. Other lists keep the original. */
RT_WRAP(0068d0d0, llist_add_tail)
{
    uint32_t list = cpu.ecx;
    if (!in_worker || !list || (list != rd32(g_mem, 0xb67dc8u) && list != rd32(g_mem, STAFF) + 0x5cu)) {
        o_0068d0d0();
        return;
    }
    uint32_t data = rt_arg(0), size = (uint32_t)(int32_t)(int16_t)rd16(g_mem, cpu.esp + 8);
    uint32_t copy = rt_alloc(size ? size : 1);
    memcpy(g_mem + copy, g_mem + data, size);
    FixRes *r = &res[cur];
    if (r->nknocks >= MAX_KNOCKS) worker_fail("more noted calls than the list holds");
    sh_knocks[(size_t)cur * MAX_KNOCKS + r->nknocks++] = (Knock){OP_APPEND, {(uint8_t)size, (uint8_t)(size >> 8), 0},
                                                                  list, copy};
    rt_ret_stdcall(copy, 2);
}

/* FILE_LLIST::add_node 0x58e340 (the wrap is in history_trim.c), thiscall (&head, &tail, data), ret 0xc: writes the data
 * of [this+4] bytes to the list's file and its place to the ends of the list. The start of a match calls it for a player
 * whose injury has ended (0x62c680, 0x62e7bd: injury_history.tmp, the ends at +0x14 and +0x18 of his row). A worker
 * notes the call with a copy of the data, which 0x62e700 clears right after (0x62e7fa), and gives 1; the game process
 * makes the call at the merge. */
int match_par_add_node(void)
{
    if (!in_worker) return 0;
    uint32_t file = cpu.ecx, head = rt_arg(0), tail = rt_arg(1), size = rd32(g_mem, file + 4);
    if (is_stack(head) || is_stack(tail)) worker_fail("a list on disk with its ends on the stack");
    uint32_t copy = rt_alloc(8 + size);
    wr32(g_mem, copy, head);
    wr32(g_mem, copy + 4, tail);
    memcpy(g_mem + copy + 8, g_mem + rt_arg(2), size);
    note_call(OP_ADD_NODE, file, 0, 0, 0);
    sh_knocks[(size_t)cur * MAX_KNOCKS + res[cur].nknocks - 1].c = copy;
    rt_ret_stdcall(cpu.eax, 3);
    return 1;
}

/* The calls that a match noted, made in the game process in the match's order. */
static void replay_knocks(uint32_t k)
{
    for (uint32_t i = 0; i < res[k].nknocks; i++) {
        const Knock *n = &sh_knocks[(size_t)k * MAX_KNOCKS + i];
        uint32_t esp = cpu.esp;
        cpu.esp -= 0x20;                               /* room for the arguments, below the frame */
        uint32_t at = cpu.esp;
        if (n->type == OP_KNOCK) {
            wr8(g_mem, at, n->b[0]);
            wr8(g_mem, at + 4, n->b[1]);
            uint32_t a3[3] = {n->a, at, at + 4};
            call_this(0x62be00u, rd32(g_mem, INJURY), 3, a3);
        } else if (n->type == OP_REFEREE) {
            uint32_t arg = 0;
            if (n->b[2] != 0xff || n->a) {
                wr32(g_mem, at, n->a);
                wr8(g_mem, at + 4, n->b[0]);
                wr8(g_mem, at + 5, n->b[1]);
                wr8(g_mem, at + 6, n->b[2]);
                arg = at;
            }
            call_this(0x79ce10u, rd32(g_mem, OFFICIALS), 1, &arg);
        } else if (n->type == OP_TACTIC) {
            uint32_t fixture = n->a;
            call_this(0x896290u, rd32(g_mem, TACTICS), 1, &fixture);
        } else if (n->type == OP_ADD_NODE) {
            uint32_t a3[3] = {rd32(g_mem, n->c), rd32(g_mem, n->c + 4), n->c + 8};
            call_this(0x58e340u, n->a, 3, a3);
            rt_free(n->c);
        } else {
            uint32_t a2[2] = {n->c, (uint32_t)(int32_t)(int16_t)(n->b[0] | n->b[1] << 8)};
            call_this(0x68d0d0u, n->a, 2, a2);
            rt_free(n->c);
        }
        cpu.esp = esp;
    }
}

/* ---- the game process ---- */
static void slot_freed(uint32_t addr)
{
    uint32_t s = (addr - RT_ARENA_BASE) / SLOT_SIZE;
    if (s < BATCH && slot_live[s]) slot_live[s]--;
}

/* The pages that taken matches of the round wrote, by page number: the bytes from before the round, or NULL. */
static uint8_t **taken;
static uint32_t *taken_list, taken_n;
static uint32_t taken_frees[BATCH * 64], taken_frees_n;

static int in_slots(uint32_t a) { return a >= RT_ARENA_BASE && a < RT_ARENA_BASE + RT_ARENA_SIZE; }   /* one match's own */

static int setup_done;

static void setup(void)
{
    setup_done = 1;
    pg_size = (uint32_t)getpagesize();
    size_t size = sizeof(ShHead) + BATCH * sizeof(FixRes) + (size_t)BATCH * MAX_DEFER * 4 +
                  (size_t)BATCH * MAX_KNOCKS * sizeof(Knock) + (size_t)BATCH * RES_CAP +
                  BATCH * (VIRT_ROWS * VIRT_BYTES + RECORD_SIZE);
    shm = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    trk_pages = calloc(MAX_PAGES, 4);
    taken = calloc(SPAN / pg_size, sizeof *taken);
    taken_list = calloc(SPAN / pg_size, sizeof *taken_list);
    undo = mmap(NULL, (size_t)MAX_PAGES * pg_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (shm == MAP_FAILED || undo == MAP_FAILED || !trk_pages || !taken || !taken_list) stop_run("no memory for the workers");
    sh = (ShHead *)shm;
    res = (FixRes *)(shm + sizeof(ShHead));
    sh_defer = (uint32_t *)(res + BATCH);
    sh_knocks = (Knock *)(sh_defer + (size_t)BATCH * MAX_DEFER);
    sh_data = (uint8_t *)(sh_knocks + (size_t)BATCH * MAX_KNOCKS);
    sh_virt = sh_data + (size_t)BATCH * RES_CAP;
    sh_record = sh_virt + BATCH * VIRT_ROWS * VIRT_BYTES;
    rt_arena_freed = slot_freed;
}

/* The start of a match (0x6b4a36..0x6b4af7), with the entry's own stream, in its worker. Gives the engine. */
static uint32_t start_match(uint32_t k)
{
    uint32_t e = batch[k].entry;
    write_stream(entry_stream(batch[k].index));
    uint32_t a3[3] = {e + 4, 0xfffffffeu, 0};
    call_this(F_FILL_SQUADS, rd32(g_mem, STAFF), 3, a3);
    uint32_t size = ENGINE_SIZE;
    uint32_t engine = call_cdecl(F_NEW, 1, &size);
    if (!engine) {
        match_par_worker_stop("no memory for the engine");
        stop_run("no memory for the engine of entry %u", batch[k].index);
    }
    engine = call_this(F_ENGINE_NEW, engine, 0, NULL);
    wr32(g_mem, e + 0x57, engine);
    uint32_t fixture = e + 4;
    uint32_t quick = sims ? 1 : call_cdecl(F_CAN_QUICK, 1, &fixture);     /* 0x84c3e3 */
    uint32_t a4[4] = {e + 4, quick, 0, 0};
    call_this(F_INIT_MATCH, engine, 4, a4);
    return engine;
}

static void engine_free(uint32_t engine)
{
    call_this(F_ENGINE_FREE, engine, 0, NULL);
    call_cdecl(F_DELETE, 1, &engine);
}

/* Start and engine of match k, on its own stream; for a simulated match also its record (0x84c40a), the last use of the
 * engine, whose block is most of what a match changes. */
static void play_match(uint32_t k)
{
    FixRes *r = &res[k];
    for (uint32_t i = 0, size; i < VIRT_ROWS; i++) {             /* no name: not filled by this match */
        uint8_t *row = virt_row(0, i, &size);
        if (rd32(row, 4)) wr32(row, 4, 0);
    }
    uint32_t engine = start_match(k);
    r->quick_byte = (int8_t)rd8(g_mem, engine);
    Stream after = read_stream();
    tier_a_rng_set((uint64_t)mix(after.ptr ^ after.seed) << 32 | mix(after.off + batch[k].index));
    /* The loop of 0x6b4afa..0x6b4b29: run_match_steps (-1) until it gives 2 or 8. */
    uint32_t e = batch[k].entry, state = rd8(g_mem, e + 0x67);
    while (state != 2 && state != 8) {
        uint32_t arg = 0xffffffffu;
        state = call_this(F_STEPS, engine, 1, &arg) & 0xffu;
        wr8(g_mem, e + 0x67, (uint8_t)state);
        if (state == 2 || state == 8) r->incs++;
        if (sims) break;                       /* 0x84c3f8: one call */
    }
    if (sims) {
        uint32_t a3[3] = {engine, SIM_RECORD, 0};
        call_this(0x729ff0u, rd32(g_mem, STATS_TABLE), 3, a3);
        memcpy(sh_record + (size_t)k * RECORD_SIZE, g_mem + SIM_RECORD, RECORD_SIZE);
        engine_free(engine);
        aside[5].at = engine, aside[5].size = ENGINE_SIZE;
    }
    virt_copy(sh_virt + (size_t)k * VIRT_ROWS * VIRT_BYTES, 0);
}

/* A match that its worker left (FixRes.why: a file call, a full list) or that no worker was left to take: the game
 * process plays it after the others of its round, so nothing can stop the run that would not stop the original. */
static void play_here(uint32_t k)
{
    fprintf(stderr, "recomp: match threads: %d/%d, entry %u plays in the game process: %s\n", (int16_t)rd16(g_mem, DATE),
            (int16_t)rd16(g_mem, DATE + 2), batch[k].index, res[k].done == 2 ? res[k].why : "no result");
    memset(&res[k], 0, sizeof *res);
    play_match(k);
    n_here++;
}

/* The progress line of 0x6b4c28..0x6b4dc9. */
static void progress_line(uint32_t day, uint32_t e)
{
    uint32_t comp = rd32(g_mem, e + 0x18), count = rd32(g_mem, day + 0x21);
    int32_t pct = count ? (int32_t)(rd32(g_mem, day + 0x25) * 100u) / (int32_t)count : 0;
    uint32_t home = rd32(g_mem, e + 0x20), away = rd32(g_mem, e + 0x24);
    int extra = (int8_t)rd8(g_mem, e + 0x4b) > -1;            /* cmp al, 0xff; jle (0x6b4c42, 0x6b4d1f) */
    uint32_t hs = (uint32_t)(int32_t)(int8_t)rd8(g_mem, e + (extra ? 0x4b : 0x47));
    uint32_t as = (uint32_t)(int32_t)(int8_t)rd8(g_mem, e + (extra ? 0x4c : 0x48));
    uint32_t hb = (uint32_t)(int32_t)(int8_t)rd8(g_mem, home + 0x52), ab = (uint32_t)(int32_t)(int8_t)rd8(g_mem, away + 0x52);
    uint32_t p8 = (uint32_t)(int32_t)(int8_t)(uint8_t)pct;
    if (comp) {
        uint32_t c37 = (uint32_t)(int32_t)(int8_t)rd8(g_mem, comp + 0x37);
        uint32_t a[15] = {TEXT, 0xa157b4u, c37, c37, hb, hb, ab, ab, comp + 4, home + 0x38, hs, away + 0x38, as, p8,
                          0xa15850u};
        call_cdecl(F_SPRINTF, 15, a);
    } else {
        uint32_t a[12] = {TEXT, 0xa15734u, hb, hb, ab, ab, home + 0x38, hs, away + 0x38, as, p8, 0xa15850u};
        call_cdecl(F_SPRINTF, 12, a);
    }
    uint32_t a4[4] = {TEXT, 0xffffffffu, 0, 0xffffffffu};
    call_this(F_ADD_LINE, LINES, 4, a4);
}

/* The finish of a match (0x6b4b2b..0x6b4dc9). */
static void finish_match(uint32_t day, uint32_t k)
{
    uint32_t e = batch[k].entry, engine = rd32(g_mem, e + 0x57);
    virt_copy(sh_virt + (size_t)k * VIRT_ROWS * VIRT_BYTES, 1);
    uint32_t size = 0xd7au;
    uint32_t stats = call_cdecl(F_NEW, 1, &size);
    if (!stats) stop_run("no memory for the stats of entry %u", batch[k].index);
    uint32_t v[5] = {stats + 0x11f, 0x625, 2, 0x453c30u, 0x453c10u};
    call_cdecl(F_VEC_CTOR, 5, v);
    wr32(g_mem, e + 0x5f, stats);
    uint32_t a2[2] = {engine, stats};
    call_this(F_RECORD, rd32(g_mem, STATS_TABLE), 2, a2);
    engine_free(engine);
    wr32(g_mem, e + 0x57, 0);
    uint32_t fixture = e + 4;
    call_this(F_FREE_SQUADS, rd32(g_mem, STAFF), 1, &fixture);
    if (!res[k].quick_byte) progress_line(day, e);
}

/* The finish of a simulated match (0x84c40f..0x84c493): the player statistics, the contracts, the injuries, the awards
 * and the transfers take its record. */
static void finish_sim(uint32_t k)
{
    static const struct { uint32_t fn, self; } take[] = {
        {0x7c0d70u, 0xb74350u}, {0x4ca6d0u, 0xae1050u}, {0x62c080u, INJURY}, {0x4134c0u, 0xad9c60u}, {0x8c39f0u, 0xde1f54u},
    };
    uint32_t a2[2] = {batch[k].entry + 4, SIM_RECORD};
    virt_copy(sh_virt + (size_t)k * VIRT_ROWS * VIRT_BYTES, 1);
    memcpy(g_mem + SIM_RECORD, sh_record + (size_t)k * RECORD_SIZE, RECORD_SIZE);
    for (uint32_t i = 0; i < sizeof take / sizeof *take; i++) call_this(take[i].fn, rd32(g_mem, take[i].self), 2, a2);
    call_this(F_FREE_SQUADS, rd32(g_mem, STAFF), 1, a2);
}

static void apply_changes(uint32_t k)
{
    const uint8_t *p = sh_data + (size_t)k * RES_CAP, *end = p + res[k].bytes;
    while (p < end) {
        uint32_t a = rd32((uint8_t *)p, 0), len = rd32((uint8_t *)p, 4);
        const uint8_t *d = p + 8;
        if (a < 4) {                               /* the SEH slot at g_mem 0 stays as the game process has it */
            uint32_t skip = 4 - a < len ? 4 - a : len;
            a += skip, d += skip, len -= skip;
        }
        if (len) memcpy(g_mem + a, d, len);
        p += 8 + ((rd32((uint8_t *)p, 4) + 3) & ~3u);
    }
    for (uint32_t i = 0; i < res[k].ndefer; i++) rt_free(sh_defer[(size_t)k * MAX_DEFER + i]);
    replay_knocks(k);
}

/* The check: byte ranges that two or more matches of the batch changed. The runs of one match never overlap, so a
 * sweep over the run ends gives the count of matches at each byte. */
typedef struct { uint32_t at; int32_t step; } Ev;

static int ev_cmp(const void *x, const void *y)
{
    const Ev *p = x, *q = y;
    return p->at < q->at ? -1 : p->at > q->at ? 1 : p->step - q->step;
}

static int expected_byte(uint32_t a)
{
    return a < 4 || (a >= ENGINE_NOW && a < ENGINE_NOW + 4) || (a >= RND_PTR && a < RND_PTR + 4) ||
           (a >= RND_OFF && a < RND_OFF + 4) || (a >= CRT_SEED && a < CRT_SEED + 4);
}

/* The runs of each match, by address (a match's runs come sorted). */
static uint32_t *run_at[BATCH], run_n[BATCH];

static int value_in(uint32_t k, uint32_t a, uint8_t *v)
{
    const uint8_t *base = sh_data + (size_t)k * RES_CAP;
    uint32_t lo = 0, hi = run_n[k];
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2, s = rd32((uint8_t *)base + run_at[k][mid], 0), len = rd32((uint8_t *)base + run_at[k][mid], 4);
        if (a < s) hi = mid;
        else if (a >= s + len) lo = mid + 1;
        else {
            *v = base[run_at[k][mid] + 8 + (a - s)];
            return 1;
        }
    }
    return 0;
}

/* 1 when the matches that changed byte a left other values in it. */
static int values_differ(uint32_t a)
{
    int have = 0;
    uint8_t first = 0, v;
    for (uint32_t k = 0; k < batch_n; k++)
        if (value_in(k, a, &v)) {
            if (have && v != first) return 1;
            first = v, have = 1;
        }
    return 0;
}

static void conflict_span(uint32_t lo, uint32_t hi, uint32_t count)
{
    /* Cut out the expected words, note the rest. */
    uint32_t a = lo;
    while (a < hi) {
        while (a < hi && expected_byte(a)) a++;
        uint32_t s = a, differ = 0;
        while (a < hi && !expected_byte(a)) differ += values_differ(a++);
        if (a > s) conflict_note(s, a - s, count, differ);
    }
}

static void check_conflicts(void)
{
    size_t n = 0;
    for (uint32_t k = 0; k < batch_n; k++) n += res[k].nruns;
    Ev *ev = malloc((2 * n + 1) * sizeof *ev);
    if (!ev) rt_fatal("match threads: out of host memory");
    size_t m = 0;
    for (uint32_t k = 0; k < batch_n; k++) {
        const uint8_t *p = sh_data + (size_t)k * RES_CAP, *end = p + res[k].bytes, *p0 = p;
        run_at[k] = realloc(run_at[k], (res[k].nruns + 1) * sizeof(uint32_t));
        run_n[k] = 0;
        while (p < end) {
            uint32_t a = rd32((uint8_t *)p, 0), len = rd32((uint8_t *)p, 4);
            run_at[k][run_n[k]++] = (uint32_t)(p - p0);
            ev[m++] = (Ev){a, 1};
            ev[m++] = (Ev){a + len, -1};
            p += 8 + ((len + 3) & ~3u);
        }
    }
    qsort(ev, m, sizeof *ev, ev_cmp);
    int32_t depth = 0;
    uint32_t span_lo = 0, span_most = 0;
    for (size_t i = 0; i < m; i++) {
        uint32_t at = ev[i].at;
        if (depth >= 2 && i && at > ev[i - 1].at && (uint32_t)depth > span_most) span_most = (uint32_t)depth;
        int was = depth >= 2;
        depth += ev[i].step;
        if (!was && depth >= 2) span_lo = at, span_most = (uint32_t)depth;
        else if (was && depth < 2) conflict_span(span_lo, at, span_most);
    }
    free(ev);
}

/* Comp_Stats::find_club_entry 0x4a4850 sorts the team statistics table of a competition back into club order when
 * its order byte +0x18 is not 0xff (0x4a4994..0x4a49b5: qsort 0x945333 of [+0xc], [+0x14] rows of 0x76 bytes, compare
 * 0x4ad1a0), then searches it (bsearch 0x946464). MATCH_MAN::choose_mentality 0x6df460 calls it in the match (0x6df8e0,
 * 0x6df9dd) on [object + 8] of the competition (object: [0xadadfc] at the record id, fixture +0x14). Two matches of a
 * competition would each sort the table from the same rows, and the merge of the second would put back the rows of
 * the first as they were. So the game process sorts each table of the batch before the workers, by the same call.
 * The key is the club, one row each, so the order is the one the match would make. */
static void presort_stats(uint32_t e)
{
    uint32_t rec = rd32(g_mem, e + 0x18), table = rd32(g_mem, 0xadadfcu);
    if (!rec || !table) return;
    uint32_t obj = rd32(g_mem, table + 4u * rd32(g_mem, rec));
    uint32_t stats = obj ? rd32(g_mem, obj + 8) : 0;
    if (!stats || !rd32(g_mem, stats + 0xc) || rd8(g_mem, stats + 0x18) == 0xff) return;
    uint32_t club = rd32(g_mem, e + 0x20);
    call_this(0x4a4850u, stats, 1, &club);
}

/* Lost updates. The matches of a round run from the same memory, so when two of them write one byte, the merge keeps
 * the second value and loses the first. When both wrote the same value nothing is lost (the in-place
 * sorts of tables, which every match makes alike). When they wrote other values, the later match (in the order of the
 * merge) does not merge: it runs again in the next round, from the memory with the earlier one merged, as in the game
 * of one thread for that pair. The 60-day check found such bytes only in a few globals that the game writes before it
 * reads them in each use, so their last value reaches no decision:
 *   [0xadae10] the Comp_Stats object of the compare 0x4ad1a0, written before each qsort and bsearch (0x4a49a0,
 *              0x4a49bf); [0xb679fc] and [0xb67a00] the League and rows of League::sort_table 0x6827d0 for its compares
 *              (0x68281e, 0x682884; read at 0x682904, 0x68323f, 0x683438); [0xae1080] a contract pointer that 545
 *              places write and none reads; the static result dates of Date::get_difference 0x54cc30 (0xae2428),
 *              Date::days_since 0x54cdb0 (0xae2470) and Date::sub_days 0x54c8e0 (0xae24c0).
 * Those, the SEH slot, [0xb67a64] and the stream words do not count. The season found single bytes of a table of
 * 1.3 MB of the database (an early block) that two matches of a day wrote with other values; those matches run again. */
static int scratch_byte(uint32_t a)
{
    static const uint32_t words[][2] = {
        {0xadae10u, 4}, {0xb679fcu, 4}, {0xb67a00u, 4}, {0xae1080u, 4}, {0xae2428u, 8}, {0xae2470u, 8}, {0xae24c0u, 8},
    };
    if (expected_byte(a)) return 1;
    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++)
        if (a >= words[i][0] && a < words[i][0] + words[i][1]) return 1;
    return 0;
}

/* Before match k merges: keep each page it will write as it is now (the first time in the batch). */
static void note_taken(uint32_t k)
{
    const uint8_t *p = sh_data + (size_t)k * RES_CAP, *end = p + res[k].bytes;
    while (p < end) {
        uint32_t a = rd32((uint8_t *)p, 0), len = rd32((uint8_t *)p, 4);
        for (uint32_t pg = a / pg_size; !in_slots(a) && pg <= (a + len - 1) / pg_size; pg++)
            if (!taken[pg]) {
                taken[pg] = malloc(pg_size);
                if (!taken[pg]) rt_fatal("match threads: out of host memory");
                memcpy(taken[pg], g_mem + (size_t)pg * pg_size, pg_size);
                taken_list[taken_n++] = pg;
            }
        p += 8 + ((len + 3) & ~3u);
    }
    for (uint32_t i = 0; i < res[k].ndefer && taken_frees_n < sizeof taken_frees / 4; i++)
        taken_frees[taken_frees_n++] = sh_defer[(size_t)k * MAX_DEFER + i];
}

static void taken_clear(void)
{
    for (uint32_t i = 0; i < taken_n; i++) free(taken[taken_list[i]]), taken[taken_list[i]] = NULL;
    taken_n = 0;
    taken_frees_n = 0;
}

/* 1 when match k wrote a byte that a match taken before it in this round changed to another value, or frees a block that
 * one freed. A match that waits runs in the next round, and the first match of a round always merges, so the batch
 * ends. */
static int lost_update(uint32_t k)
{
    const uint8_t *p = sh_data + (size_t)k * RES_CAP, *end = p + res[k].bytes;
    while (p < end) {
        uint32_t a = rd32((uint8_t *)p, 0), len = rd32((uint8_t *)p, 4);
        const uint8_t *v = p + 8;
        for (uint32_t i = 0; i < len && !in_slots(a); i++) {
            uint32_t b = a + i;
            const uint8_t *t = taken[b / pg_size];
            if (!t) {
                i += (pg_size - ((b + 1) & (pg_size - 1))) & (pg_size - 1);   /* the rest of this page */
                continue;
            }
            uint8_t was = t[b & (pg_size - 1)], now = g_mem[b];
            if (now != was && now != v[i] && !scratch_byte(b)) {
                if (check)
                    fprintf(stderr, "recomp: match threads: entry %u runs again: %#x was %#x, taken %#x, its %#x\n",
                            batch[k].index, b, was, now, v[i]);
                return 1;
            }
        }
        p += 8 + ((len + 3) & ~3u);
    }
    for (uint32_t i = 0; i < res[k].ndefer; i++)
        for (uint32_t j = 0; j < taken_frees_n; j++)
            if (taken_frees[j] == sh_defer[(size_t)k * MAX_DEFER + i]) return 1;
    return 0;
}

/* One batch: starts and engines in workers, merge, finish. base: the entries; day: 0 for simulated matches. */
static void play_batch(uint32_t day, uint32_t base, const uint32_t *indices, uint32_t n)
{
    double t0 = now_s();
    Stream main_stream = read_stream();
    /* The slots: the first free ones, in slot order. */
    uint32_t s = 0;
    for (uint32_t k = 0; k < n; k++) {
        while (s < BATCH && slot_live[s]) s++;
        if (s == BATCH) stop_run("no free slot of the match arena");
        batch[k].slot = s++;
    }
    for (uint32_t k = 0; k < n; k++) batch[k].index = indices[k], batch[k].entry = base + indices[k] * ENTRY_SIZE;
    batch_n = n;
    for (uint32_t k = 0; k < n; k++) presort_stats(batch[k].entry);
    /* Rounds. A match whose changes meet those of a match taken before it in this batch, with other values, waits:
     * it runs again in the next round, from the memory with the taken matches merged (see the comment of
     * lost_update). The first round has every match. */
    uint32_t pend[BATCH], npend = n;
    for (uint32_t k = 0; k < n; k++) pend[k] = k;
    double t2 = t0;
    for (int round = 0; npend; round++) {
        double r0 = now_s();
        taken_clear();                         /* a round starts from the memory with the earlier rounds merged */
        for (uint32_t q = 0; q < npend; q++) {
            memset(&res[pend[q]], 0, sizeof *res);
            sh->pend[q] = pend[q];
        }
        sh->next = 0;
        sh->nfix = npend;
        fflush(NULL);                          /* no buffered line goes out twice */
        int w = threads < (int)npend ? threads : (int)npend;
        pid_t pids[64];
        for (int i = 0; i < w; i++) {
            pid_t p = fork();
            if (p < 0) stop_run("fork of worker %d failed", i);
            if (!p) worker_main(i);
            pids[i] = p;
        }
        for (int i = 0; i < w; i++) {
            int st;
            while (waitpid(pids[i], &st, 0) < 0) { }
        }
        t2 = now_s();
        t_engine += t2 - r0;
        if (check && !round) check_conflicts();
        uint32_t wait[BATCH], nwait = 0, here[BATCH], nhere = 0;
        for (uint32_t q = 0; q < npend; q++) {
            uint32_t k = pend[q];
            if (res[k].done != 1) {
                here[nhere++] = k;
                continue;
            }
            if (lost_update(k)) {
                wait[nwait++] = k;
                n_reruns++;
                continue;
            }
            slot_live[batch[k].slot] += res[k].live;     /* before the frees of apply_changes count down */
            note_taken(k);
            apply_changes(k);
            slot_top[batch[k].slot] = res[k].top;
            n_runs += res[k].nruns;
            n_bytes += res[k].bytes;
            n_defer += res[k].ndefer;
            if (res[k].pages > max_pages) max_pages = res[k].pages;
            uint32_t used = res[k].top - (RT_ARENA_BASE + batch[k].slot * SLOT_SIZE);
            if (used > max_top) max_top = used;
        }
        for (uint32_t q = 0; q < nhere; q++) play_here(here[q]);
        write_stream(main_stream);
        t_merge += now_s() - t2;
        memcpy(pend, wait, nwait * sizeof *wait);
        npend = nwait;
    }
    taken_clear();
    double t3 = now_s();
    for (uint32_t k = 0; k < n; k++) {
        if (sims) {
            finish_sim(k);
            continue;
        }
        /* [day+0x25] goes up at the last call of the run (0x6b4b21), before the progress line reads it (0x6b4c51). */
        wr32(g_mem, day + 0x25, rd32(g_mem, day + 0x25) + res[k].incs);
        finish_match(day, k);
    }
    t_finish += now_s() - t3;
    n_batches++;
    n_matches += n;
    if (check)
        for (uint32_t k = 0; k < n; k++) {
            uint32_t sl = batch[k].slot;
            if (!slot_live[sl]) continue;
            fprintf(stderr, "recomp: match threads check: entry %u left %u live blocks in its slot:", batch[k].index,
                    slot_live[sl]);
            uint32_t lo = RT_ARENA_BASE + sl * SLOT_SIZE;
            for (uint32_t a = lo + 16; a < slot_top[sl]; a += 16 + rd32(g_mem, a - 12))
                if (rd32(g_mem, a - 8) == 0x55534544u) fprintf(stderr, " %#x (%u bytes, from %#x)", a, rd32(g_mem, a - 16),
                                                                   rd32(g_mem, a - 4));
            fprintf(stderr, "\n");
            stop_run("a block of the match arena is still live after the batch");
        }
}

/* The wrap of the getter 0x5e8160: the inline loop of play_matches starts after the call at 0x6b4928. */
RT_WRAP(005e8160, match_par_loop_start)
{
    uint32_t ra = rd32(g_mem, cpu.esp);
    o_005e8160();
    if (ra != RA_LOOP || !match_par_seeds()) return;
    if (!setup_done) setup();
    Cpu saved = cpu;
    uint32_t day = rd32(g_mem, cpu.esp + 0x14);           /* play_matches keeps this at [esp+0x14] (0x6b437f) */
    if (day != day_obj) match_par_day(day);                /* a day not made since the load: the stream of now */
    uint32_t count = rd32(g_mem, day + 0x21), base = rd32(g_mem, day + 0x19);
    uint32_t list[BATCH], n = 0;
    int any = 0;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t e = base + i * ENTRY_SIZE;
        if (rd8(g_mem, e + 0x47) != 0xff || rd32(g_mem, e + 0x57)) continue;
        uint32_t h[5] = {rd32(g_mem, e + 0x20), 0, rd8(g_mem, e + 0x44), 0, 0};
        uint32_t human = call_cdecl(F_HUMAN, 5, h);
        if (!human) {
            h[0] = rd32(g_mem, e + 0x24), h[2] = rd8(g_mem, e + 0x45);
            human = call_cdecl(F_HUMAN, 5, h);
        }
        if (human && rd8(g_mem, MATCH_ENGINE_ON)) break;  /* the loop leaves here (0x6b4a29) */
        list[n++] = i;
        any = 1;
        if (n == BATCH) {
            play_batch(day, base, list, n);
            n = 0;
        }
    }
    if (n) play_batch(day, base, list, n);
    if (any) n_segments++;
    cpu = saved;
}

/* The simulated matches. SimulatedStats::play_daily_matches 0x84be20 (from the day loop, 0x5cdac9) lets the clubs with
 * no match and no loaded league play for their players' statistics: each group of up to 16 clubs on its day of the week,
 * the free clubs in pairs (0x84c249..0x84c4bb), each match with the quick engine on a fixture on its stack. A club is
 * in one group and one pair, so in seed mode these matches play in batches like those of a match day: the sites of
 * tools/recomp/multicore.py keep the fixture of each pair, and at the end of the function the matches play from entries
 * of their own, with streams from the main stream of that moment. (init_match gives 0 only for an engine with +0x8eba
 * set, which no code does; the original would try the pair again.) */
static uint8_t *sim_fixtures;
static uint32_t sim_n, sim_cap;

int rt_sim_match(uint32_t fixture)
{
    if (!match_par_seeds()) return 0;
    if (sim_n == sim_cap) {
        sim_cap += 256;
        sim_fixtures = realloc(sim_fixtures, (size_t)sim_cap * FIXTURE_SIZE);
        if (!sim_fixtures) stop_run("out of host memory");
    }
    uint8_t *f = sim_fixtures + (size_t)sim_n++ * FIXTURE_SIZE;
    memcpy(f, g_mem + fixture, FIXTURE_SIZE);
    /* 0x84be20 builds this record on its stack and never sets the word +0x38, which the match reads as the rule for
     * extra time and penalties (0x6bfeb1, 0x6bff82). What the stack holds there depends on what this process ran
     * before, so it is 0 here: no extra time, as in cm0102-rust (docs/DEFEITOS_DO_ORIGINAL.md). */
    wr16(f, 0x38, 0);
    return 1;
}

void rt_sim_play(void)
{
    if (!sim_n) return;
    if (!setup_done) setup();
    Cpu saved = cpu;
    uint32_t obj = day_obj, ptr = day_ptr, off = day_off, date = day_date;
    match_par_day(0);
    uint32_t base = rt_alloc(sim_n * ENTRY_SIZE), list[BATCH], n = 0;
    memset(g_mem + base, 0, sim_n * ENTRY_SIZE);
    sims = 1;
    for (uint32_t i = 0; i < sim_n; i++) {
        memcpy(g_mem + base + i * ENTRY_SIZE + 4, sim_fixtures + (size_t)i * FIXTURE_SIZE, FIXTURE_SIZE);
        list[n++] = i;
        if (n == BATCH || i + 1 == sim_n) {
            play_batch(0, base, list, n);
            n = 0;
        }
    }
    sims = 0;
    rt_free(base);
    n_sims += sim_n;
    sim_n = 0;
    day_obj = obj, day_ptr = ptr, day_off = off, day_date = date;
    cpu = saved;
}
#endif

#ifdef _WIN32
/* Windows has no fork, so no seed mode and no workers. The generator still routes the five calls above through
 * f_<addr> on every platform, so Windows needs them as plain calls of the original (F372). At the end of the file,
 * so the lines of the code above stay the same on the Mac and Linux. */
void o_0062be00(void);
void o_0079ce10(void);
void o_00896290(void);
void o_0068d0d0(void);
void o_005e8160(void);
RT_WRAP(0062be00, injury_record_match_knock) { o_0062be00(); }
RT_WRAP(0079ce10, officials_record_match) { o_0079ce10(); }
RT_WRAP(00896290, tactics_record_result) { o_00896290(); }
RT_WRAP(0068d0d0, llist_add_tail) { o_0068d0d0(); }
RT_WRAP(005e8160, match_par_loop_start) { o_005e8160(); }
#endif
