/* Background matches take their own numbers (open item 155, original-faults group match_numbers). */
#include "win.h"

#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

#define RND_PTR 0xde1f60u          /* the pointer into the pool (one word on per call) */
#define RND_OFF 0xde1f5cu          /* the offset added to each word */
#define CRT_SEED 0xad6c30u         /* the seed of the C library's rand() 0x946a04 and srand() 0x9469fa */
#define POOL 0xaa2454u             /* the first word of the pool */
#define POOL_WORDS 51000u
#define DATE 0xae2c90u             /* the game date: day of the year (word), year (word) */

/* The second stream of the match day. The game has one match day at a time ([0xb67a50]); a step of another one
 * keeps the main stream. */
static struct {
    uint32_t day;                  /* the MATCH_DAY object, 0: none */
    uint32_t ptr, off, seed;       /* the second stream: pool pointer, offset, C library seed */
} second;

static int depth;                  /* > 0 while a background step runs with the second stream */

/* A 32-bit hash step (the finaliser of MurmurHash3). */
static uint32_t mix(uint32_t h)
{
    h ^= h >> 16;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    return h ^ (h >> 16);
}

void o_006b3c10(void);
void o_006b5ce0(void);
void o_006b5a70(void);

/* MATCH_DAY::MATCH_DAY, thiscall (date, slice): the second stream of the new match day starts here. */
RT_WRAP(006b3c10, match_day_new)
{
    uint32_t day = cpu.ecx;
    o_006b3c10();
    match_par_day(day);                        /* the per-match streams of match_par.c start from the same state */
    if (!win_match_numbers_fix_on()) return;
    uint32_t h = mix(rd32(g_mem, RND_PTR) * 0x9e3779b1u ^ rd32(g_mem, RND_OFF) * 0x85ebca6bu ^
                     rd32(g_mem, DATE) * 0xc2b2ae35u);
    second.day = day;
    second.ptr = POOL + 4u * (h % POOL_WORDS);
    second.off = (h >> 8) & 0x7fffu;           /* rand() & 0xffff, as at 0x90cff1: at most 0x7fff */
    second.seed = mix(h ^ 0x9e3779b9u);
}

/* Runs the original with the second stream in place of the main stream. */
static void with_stream(void (*original)(void))
{
    if (!depth && (!second.day || cpu.ecx != second.day)) {
        original();
        return;
    }
    uint32_t main_ptr = 0, main_off = 0, main_seed = 0;
    if (!depth++) {
        main_ptr = rd32(g_mem, RND_PTR);
        main_off = rd32(g_mem, RND_OFF);
        main_seed = rd32(g_mem, CRT_SEED);
        wr32(g_mem, RND_PTR, second.ptr);
        wr32(g_mem, RND_OFF, second.off);
        wr32(g_mem, CRT_SEED, second.seed);
    }
    original();
    if (!--depth) {
        second.ptr = rd32(g_mem, RND_PTR);
        second.off = rd32(g_mem, RND_OFF);
        second.seed = rd32(g_mem, CRT_SEED);
        wr32(g_mem, RND_PTR, main_ptr);
        wr32(g_mem, RND_OFF, main_off);
        wr32(g_mem, CRT_SEED, main_seed);
    }
}

static uint32_t bg_steps;           /* the count of steps of a live background match, for user32.c */

/* 1 when the match day has a background match in progress: [day+0x2f] is its index (0 or more), and its entry
 * ([day+0x19] + index * 0x69) has an engine at +0x57. 0x6b5ce0 reads them so (0x6b5ce0 returns 0 without them). */
static int bg_live(uint32_t day)
{
    if (!day) return 0;
    int32_t i = (int32_t)rd32(g_mem, day + 0x2fu);
    return i >= 0 && rd32(g_mem, rd32(g_mem, day + 0x19u) + (uint32_t)i * 0x69u + 0x57u) != 0;
}

/* MATCH_DAY::step_background_match, thiscall (MATCH_DAY, run_to_end). */
RT_WRAP(006b5ce0, step_background_match)
{
    /* Test runs only. */
    static int slow = -1;
    if (slow < 0) slow = getenv("RECOMP_TEST_BG_SLOW") ? atoi(getenv("RECOMP_TEST_BG_SLOW")) : 0;
    if (bg_live(cpu.ecx)) {
        if (slow > 0) usleep((useconds_t)slow);
        bg_steps++;
    }
    with_stream(o_006b5ce0);
}

/* For the script runner of the tests. */
int win_background_match_running(uint32_t *steps)
{
    *steps = bg_steps;
    return bg_live(rd32(g_mem, 0xb67a50u));
}

/* MATCH_DAY::start_next_background_match, fastcall (MATCH_DAY in ecx). */
RT_WRAP(006b5a70, start_next_background_match)
{
    with_stream(o_006b5a70);
}
