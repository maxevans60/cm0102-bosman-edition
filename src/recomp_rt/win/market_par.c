/* The AI transfer market on several cores.
 *
 * RECOMP_MARKET_THREADS=<n>: the two loops of the shortlist search run in n worker processes. Off by default, and on
 * other systems than macOS 14.4 on Apple silicon always off. The
 * results follow the game's rules but differ from the one-core game: each candidate takes its random numbers from a
 * stream of its own. They are the same for every n.
 *
 * How. The workers are forked once a game day with g_mem shared (minherit), so they see the live memory, while cpu, fpu
 * and the host state are their own, as match_par.c explains. In a worker g_mem is read-only, except private copies of
 * the stack and of the pages with scratch words that the search writes before it reads them (scratch[]). The game
 * process waits while a job runs, so the memory does not change under a worker. A worker writes nothing into the game:
 * a real write faults, and the item goes back to the game process ("serial"), which runs the original code for it at
 * its turn in the original order.
 *
 * The loops: fill_shortlist_slot 0x83f3a0 (native_fill.c) and add_player_to_club_shortlists 0x842c00 (market_clubs.c).
 * The daily fitness update 0x62c680 draws numbers and changes the player at his first look of the day. A worker skips
 * it, notes the player, and the game process makes the update after the job. */
#include "market_par.h"
#include "native.h"
#include "inflation.h"

#include <stdlib.h>

int mp_worker;
sigjmp_buf mp_jb;
MpNotes *mp_notes;

/* Macs with Apple silicon only: the page size, the registers of a fault and the pause of a spin are theirs. */
#if defined(__APPLE__) && defined(__aarch64__) && __has_include(<os/os_sync_wait_on_address.h>)
#include <mach-o/dyld.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <os/os_sync_wait_on_address.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#pragma clang diagnostic ignored "-Wunguarded-availability-new"   /* market_par_on asks for 14.4 */

void f_0062c680(void);

#define SPAN 0x100000000ull
#define RND_PTR 0xde1f60u
#define RND_OFF 0xde1f5cu
#define CRT_SEED 0xad6c30u
#define POOL 0xaa2454u
#define POOL_WORDS 51000u
#define DATE 0xae2c90u
#define INJURIES 0xb63d28u
#define TRANSFERS 0xde1f54u
#define GAME_STACK_LO 0x10000000u
#define GAME_STACK_SIZE 0x1000000u
#define PG 16384u
#define MAX_WORKERS 32
#define MAX_SCRATCH 12
#define ARG_CAP 4096u
#define FRAME_CAP 4096u
#define RES_CAP (16u << 20)
#define ARENA_LO 0x10100000u         /* new heap blocks of a worker: in the unused low end of its game stack */
#define ARENA_HI 0x10900000u
#define STALE 0x4000u
#define SPINS 3000

/* Words that the search writes before it reads them, or that a worker sets itself. */
static const uint32_t scratch[] = {
    0,                        /* fs:[0], the SEH chain */
    CRT_SEED, RND_PTR,        /* the random stream */
    0xadae10u,                /* the Comp_Stats object of a compare (0x4ad1a0) */
    0xae1080u,                /* a contract pointer that no code reads */
    0xae2470u,                /* static dates: 0xae2418..0xae24c8 */
    0xb679fcu,                /* League::sort_table */
};

typedef struct {
    _Alignas(128) uint32_t seq;       /* goes up with each job */
    _Alignas(128) uint32_t open;      /* 1 while the job may be read */
    _Alignas(128) uint32_t active;    /* workers inside a job */
    _Alignas(128) uint32_t next;      /* the next item */
    _Alignas(128) uint32_t done;      /* finished items */
    _Alignas(128) uint32_t quit;
    uint32_t n, res_size, arg_size, lo, hi, nscratch;
    uint32_t pages[MAX_SCRATCH];
    MpItem item;
    Cpu cpu;
    Fpu fpu;
    uint64_t faults;
    uint64_t fault_at[64];             /* the code address, as in the file */
    uint32_t fault_n[64];
    uint64_t copy_at[64];
    uint32_t copy_n[64], stray_at[64], stray_n[64];
    _Alignas(16) uint8_t arg[ARG_CAP];
    uint8_t frame[FRAME_CAP];
    _Alignas(16384) uint8_t page[MAX_SCRATCH][PG];
    _Alignas(128) uint8_t res[RES_CAP];
} Shared;

static Shared *sh;
static int threads = -1;
static int check;                  /* RECOMP_MARKET_CHECK=1: the counts of the writes, at the end */
static pid_t pid[MAX_WORKERS];
static int live;
static uint32_t pool_date;
static pid_t owner;
static uint64_t n_forks;
static double fork_s;
static struct { uint64_t jobs, items, serial, notes; double par, all; } stat_[MP_KINDS];

double mp_now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + t.tv_nsec / 1e9;
}

void mp_count(int kind, uint32_t items, uint32_t serial, uint32_t notes, double par_s, double all_s)
{
    stat_[kind].jobs++;
    stat_[kind].items += items;
    stat_[kind].serial += serial;
    stat_[kind].notes += notes;
    stat_[kind].par += par_s;
    stat_[kind].all += all_s;
}

static void pool_stop(void);
static void report(void)
{
    if (getpid() != owner) return;
    pool_stop();
    static const char *name[MP_KINDS] = {"fill", "clubs"};
    fprintf(stderr, "recomp: market threads: %d, %llu starts, %.2f s\n", threads, (unsigned long long)n_forks, fork_s);
    for (int k = 0; k < MP_KINDS; k++)
        fprintf(stderr, "recomp: market threads: %s: %llu jobs, %llu items, %llu serial, %llu updates, %.2f s in "
                        "workers, %.2f s in all\n", name[k], (unsigned long long)stat_[k].jobs,
                (unsigned long long)stat_[k].items, (unsigned long long)stat_[k].serial,
                (unsigned long long)stat_[k].notes, stat_[k].par, stat_[k].all);
    if (!check) return;
    fprintf(stderr, "recomp: market threads: %llu page copies, changed by:", (unsigned long long)sh->faults);
    for (int i = 0; i < 64 && sh->fault_n[i]; i++) fprintf(stderr, " %#llx x%u", (unsigned long long)sh->fault_at[i], sh->fault_n[i]);
    fprintf(stderr, "\nrecomp: market threads: copies by:");
    for (int i = 0; i < 64 && sh->copy_n[i]; i++) fprintf(stderr, " %#llx x%u", (unsigned long long)sh->copy_at[i], sh->copy_n[i]);
    fprintf(stderr, "\nrecomp: market threads: stray:");
    for (int i = 0; i < 64 && sh->stray_n[i]; i++) fprintf(stderr, " %#x x%u", sh->stray_at[i], sh->stray_n[i]);
    fprintf(stderr, "\n");
}

/* ---- random streams ---- */
static uint32_t mix(uint32_t h)
{
    h ^= h >> 16;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    return h ^ (h >> 16);
}

MpStream mp_stream(void) { return (MpStream){rd32(g_mem, RND_PTR), rd32(g_mem, RND_OFF), rd32(g_mem, CRT_SEED)}; }

void mp_stream_set(MpStream s)
{
    wr32(g_mem, RND_PTR, s.ptr);
    wr32(g_mem, RND_OFF, s.off);
    wr32(g_mem, CRT_SEED, s.seed);
}

uint32_t mp_seed(uint32_t salt)
{
    uint32_t r = c_0090cfc0(cpu.esp - 0x40u, 0, 0, 0x7fff);
    return mix(rd32(g_mem, RND_PTR) * 0x27d4eb2fu ^ rd32(g_mem, RND_OFF) * 0x165667b1u ^ rd32(g_mem, DATE) * 0x9e3779b1u ^
               mix(salt + r * 0x51ed27u));
}

void mp_stream_item(uint32_t seed, uint32_t item)
{
    uint32_t h = mix(seed ^ mix(item + 0x6a09e667u));
    mp_stream_set((MpStream){POOL + 4u * (h % POOL_WORDS), (h >> 8) & 0x7fffu, mix(h ^ 0xbb67ae85u)});
}

/* ---- the daily update of a player ---- */

/* 0x62c680 does nothing more when the player's entry holds today (0x62c760..0x62c790) or he has no player record. */
void mp_note_refresh(uint32_t staff)
{
    if (!staff || rd32(g_mem, staff) >= rd32(g_mem, 0xae2364u) || !rd32(g_mem, staff + 0x61u)) return;
    if (rd32(g_mem, rd32(g_mem, rd32(g_mem, INJURIES)) + rd32(g_mem, staff) * 31u) == rd32(g_mem, DATE)) return;
    MpNotes *n = mp_notes;
    if (!n) mp_bail();
    for (uint32_t i = n->n; i-- > 0 && i + 4 > n->n;)
        if (n->id[i] == staff) return;
    if (n->n >= MP_NOTES) mp_bail();
    n->id[n->n++] = staff;
}

void mp_refresh(const MpNotes *n)
{
    for (uint32_t i = 0; i < n->n; i++) nx_call(f_0062c680, cpu.esp - 0x40u, 0, rd32(g_mem, INJURIES), 1, &n->id[i]);
}

/* ---- the worker ---- */
void mp_bail(void)
{
    siglongjmp(mp_jb, 1);
}

/* A write of a worker to the game's memory. Most are trial values that the code puts back before it ends (the inflation
 * frame, a list's cursor). So the page becomes a private copy and the code goes on; mp_settle compares the copy with the
 * live page (live: a second view of g_mem) at the end of the row or club, and puts the live page back. */
#define MAX_DIRTY 256
static uint8_t *live_view;
static struct { uint32_t page; uint64_t pc; } dirty[MAX_DIRTY];
int mp_dirty;

static void count_pc(uint64_t *at, uint32_t *num, uint64_t pc)
{
    for (int i = 0; i < 64; i++) {
        if (!num[i]) at[i] = pc;
        if (at[i] != pc) continue;
        __atomic_fetch_add(&num[i], 1u, __ATOMIC_RELAXED);
        break;
    }
}

static void on_fault(int sig, siginfo_t *si, void *uc)
{
    uintptr_t p = (uintptr_t)si->si_addr, b = (uintptr_t)g_mem;
    if (p < b || p - b >= SPAN) {
        signal(sig, SIG_DFL);
        raise(sig);
        return;
    }
    if (mp_dirty == MAX_DIRTY) siglongjmp(mp_jb, 1);
    uint32_t a = (uint32_t)(p - b) & ~(PG - 1u);
    if (mmap(g_mem + a, PG, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0) == MAP_FAILED) _exit(4);
    memcpy(g_mem + a, live_view + a, PG);
    dirty[mp_dirty].page = a;
    dirty[mp_dirty++].pc = ((ucontext_t *)uc)->uc_mcontext->__ss.__pc - (uint64_t)_dyld_get_image_vmaddr_slide(0);
    count_pc(sh->copy_at, sh->copy_n, dirty[mp_dirty - 1].pc);
    __atomic_fetch_add(&sh->faults, 1u, __ATOMIC_RELAXED);
}

static void put_back(uint32_t page)
{
    mach_vm_address_t to = (mach_vm_address_t)(g_mem + page);
    vm_prot_t cur, max;
    if (mach_vm_remap(mach_task_self(), &to, PG, 0, VM_FLAGS_FIXED | VM_FLAGS_OVERWRITE, mach_task_self(),
                      (mach_vm_address_t)(live_view + page), FALSE, &cur, &max, VM_INHERIT_NONE)) _exit(4);
}

#define ALIAS_AT 0x10018000u
#define ALIAS_ROOM 0x180u
static struct { uint32_t real, copy; } alias[128];
int mp_alias_n;

uint32_t mp_held_slow(uint32_t addr)
{
    for (int i = mp_alias_n - 1; i >= 0; i--)
        if (alias[i].real == addr) return alias[i].copy;
    return addr;
}

uint32_t mp_alias(uint32_t addr, uint32_t size)
{
    if (addr - GAME_STACK_LO < GAME_STACK_SIZE) return addr;       /* private already */
    uint32_t c = mp_held_slow(addr);
    if (c != addr) return c;
    if (mp_alias_n == 128) mp_bail();
    c = ALIAS_AT + (uint32_t)mp_alias_n * ALIAS_ROOM;
    memcpy(g_mem + c, g_mem + addr, size);
    alias[mp_alias_n].real = addr;
    alias[mp_alias_n++].copy = c;
    return c;
}

int mp_settle(void)
{
    int same = 1;
    for (int i = 0; i < mp_dirty; i++) {
        uint32_t a = dirty[i].page;
        if (memcmp(g_mem + a, live_view + a, PG)) {
            same = 0;
            count_pc(sh->fault_at, sh->fault_n, dirty[i].pc);
            if (check) {
                uint32_t tm = rd32(g_mem, TRANSFERS), o = 0;
                while (g_mem[a + o] == live_view[a + o]) o++;
                fprintf(stderr, "diff pc %#llx tm%+d flags%+d cm%+d at %#x: %02x > %02x\n", (unsigned long long)dirty[i].pc, (int)(a + o - tm),
                        (int)(a + o - rd32(g_mem, tm + 0x86eu)), (int)(a + o - rd32(g_mem, 0xae1050u)), a + o, live_view[a + o], g_mem[a + o]);
            }
        }
        put_back(a);
    }
    mp_dirty = 0;
    return same;
}

/* After a stop inside the game's code. */
void mp_recover(void)
{
    mp_settle();
    infl_reset();
    mp_alias_n = 0;
    rt_arena_begin(ARENA_LO, ARENA_HI);
    rt_unwinding = 0;
}

static void arena_foreign(uint32_t addr) { (void)addr; mp_bail(); }

static void private_pages(uint32_t a, uint32_t size)
{
    if (mmap(g_mem + a, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0) == MAP_FAILED) _exit(4);
}

/* RECOMP_MARKET_CHECK=1: the words of the private pages that an item left changed (they would be lost). */
static void stray(void)
{
    for (uint32_t i = 0; i < sh->nscratch; i++)
        for (uint32_t o = 0; o < PG; o += 4) {
            uint32_t a = sh->pages[i] + o;
            if (rd32(g_mem, a) == rd32(sh->page[i], o)) continue;
            for (int k = 0; k < 64; k++) {
                if (!sh->stray_n[k]) sh->stray_at[k] = a;
                if (sh->stray_at[k] != a) continue;
                __atomic_fetch_add(&sh->stray_n[k], 1u, __ATOMIC_RELAXED);
                break;
            }
        }
}

static void worker_main(void)
{
    mp_worker = 1;
    win_work_limit = 0xffffffffu;
    rt_on_fatal = mp_bail;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGSEGV, &sa, NULL);
    mprotect(g_mem, SPAN, PROT_READ);
    mach_vm_address_t view = 0;
    vm_prot_t cur, max;
    if (mach_vm_remap(mach_task_self(), &view, SPAN, 0, VM_FLAGS_ANYWHERE, mach_task_self(), (mach_vm_address_t)g_mem, FALSE,
                      &cur, &max, VM_INHERIT_NONE)) _exit(4);
    live_view = (uint8_t *)view;
    rt_arena_defer = arena_foreign;
    private_pages(GAME_STACK_LO, GAME_STACK_SIZE);
    private_pages(RT_STACK_BASE, RT_STACK_SIZE);
    for (uint32_t i = 0; i < sh->nscratch; i++) private_pages(sh->pages[i], PG);
    static _Alignas(16) uint8_t arg[ARG_CAP];
    uint32_t last = 0;
    for (;;) {
        for (int spin = 0; __atomic_load_n(&sh->seq, __ATOMIC_SEQ_CST) == last;) {
            if (++spin < SPINS) {
                __builtin_arm_isb(15);
                continue;
            }
            if (getppid() == 1) _exit(0);
            os_sync_wait_on_address_with_timeout(&sh->seq, last, 4, OS_SYNC_WAIT_ON_ADDRESS_SHARED,
                                                 OS_CLOCK_MACH_ABSOLUTE_TIME, 1000000000ull);
        }
        last = __atomic_load_n(&sh->seq, __ATOMIC_SEQ_CST);
        if (__atomic_load_n(&sh->quit, __ATOMIC_SEQ_CST)) _exit(0);
        __atomic_fetch_add(&sh->active, 1u, __ATOMIC_SEQ_CST);
        if (__atomic_load_n(&sh->open, __ATOMIC_SEQ_CST) && __atomic_load_n(&sh->next, __ATOMIC_SEQ_CST) < sh->n) {
            for (uint32_t i = 0; i < sh->nscratch; i++) memcpy(g_mem + sh->pages[i], sh->page[i], PG);
            memcpy(arg, sh->arg, sh->arg_size);
            for (;;) {
                uint32_t i = __atomic_fetch_add(&sh->next, 1u, __ATOMIC_SEQ_CST);
                if (i >= sh->n) break;
                cpu = sh->cpu;
                fpu = sh->fpu;
                rt_unwinding = 0;
                rt_arena_begin(ARENA_LO, ARENA_HI);
                /* The game may read old stack words: the same ones in every worker. */
                memset(g_mem + sh->lo - STALE, 0, STALE);
                memcpy(g_mem + sh->lo, sh->frame, sh->hi - sh->lo);
                sh->item(arg, i, mp_res(i));
                if (check) {
                    stray();
                    for (uint32_t k = 0; k < sh->nscratch; k++) memcpy(g_mem + sh->pages[k], sh->page[k], PG);
                }
                if (__atomic_add_fetch(&sh->done, 1u, __ATOMIC_SEQ_CST) == sh->n)
                    os_sync_wake_by_address_any(&sh->done, 4, OS_SYNC_WAKE_BY_ADDRESS_SHARED);
            }
        }
        __atomic_fetch_sub(&sh->active, 1u, __ATOMIC_SEQ_CST);
    }
}

/* ---- the game process ---- */
static void pool_stop(void)
{
    if (!live) return;
    __atomic_store_n(&sh->quit, 1u, __ATOMIC_SEQ_CST);
    __atomic_fetch_add(&sh->seq, 1u, __ATOMIC_SEQ_CST);
    os_sync_wake_by_address_all(&sh->seq, 4, OS_SYNC_WAKE_BY_ADDRESS_SHARED);
    for (int i = 0; i < live; i++)
        while (waitpid(pid[i], NULL, 0) < 0) { }
    live = 0;
}

static void add_page(uint32_t a)
{
    a &= ~(PG - 1);
    for (uint32_t i = 0; i < sh->nscratch; i++)
        if (sh->pages[i] == a) return;
    if (sh->nscratch < MAX_SCRATCH) sh->pages[sh->nscratch++] = a;
}

/* The database is freed: the workers hold the host state (options, prices) of the game that ends. */
void market_par_forget(void) { pool_stop(); }

static int pool_start(void)
{
    double t0 = mp_now();
    pool_stop();
    sh->nscratch = 0;
    for (uint32_t i = 0; i < sizeof scratch / sizeof *scratch; i++) add_page(scratch[i]);
    sh->seq = sh->open = sh->active = sh->quit = 0;
    fflush(NULL);
    if (minherit(g_mem, SPAN, VM_INHERIT_SHARE)) return 0;
    for (int i = 0; i < threads; i++) {
        pid_t p = fork();
        if (!p) worker_main();
        if (p < 0) break;
        pid[live++] = p;
    }
    minherit(g_mem, SPAN, VM_INHERIT_COPY);
    pool_date = rd32(g_mem, DATE);
    n_forks++;
    fork_s += mp_now() - t0;
    return live > 0;
}

int market_par_asked(void)
{
    if (threads < 0) {
        const char *v = getenv("RECOMP_MARKET_THREADS");
        threads = v ? atoi(v) : 0;
        if (threads < 0) threads = 0;
        if (threads > MAX_WORKERS) threads = MAX_WORKERS;
        if (native_mode != 1) threads = 0;
        if (__builtin_available(macOS 14.4, *)) { } else threads = 0;
        if (threads) {
            sh = mmap(NULL, sizeof *sh, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
            if (sh == MAP_FAILED) threads = 0;
            else {
                owner = getpid();
                check = getenv("RECOMP_MARKET_CHECK") != NULL;
                atexit(report);
                fprintf(stderr, "recomp: market threads: %d workers\n", threads);
            }
        }
    }
    return threads > 0;
}

int market_par_on(void)
{
    /* Both sides of a network game must make the same decisions, so it keeps the original path. */
    return market_par_asked() && !mp_worker && getpid() == owner && !win_random_hook && !net_session_joined() && !net_session_hosting();
}

void *mp_res(uint32_t i) { return sh->res + (size_t)i * sh->res_size; }

/* A worker that ended (no memory left, say) would be waited for without end. Then all of them end, and the market goes on
 * in the game process. */
static int worker_gone(void)
{
    int gone = 0;
    for (int i = live; i-- > 0;)
        if (waitpid(pid[i], NULL, WNOHANG) == pid[i]) pid[i] = pid[--live], gone = 1;
    if (!gone) return 0;
    fprintf(stderr, "recomp: market threads: a worker ended, off from here\n");
    for (int i = 0; i < live; i++) kill(pid[i], SIGKILL), waitpid(pid[i], NULL, 0);
    live = threads = 0;
    return 1;
}

int mp_run(MpItem item, const void *arg, uint32_t arg_size, uint32_t n, uint32_t res_size, uint32_t lo, uint32_t hi)
{
    if (!n || infl_depth() || arg_size > ARG_CAP || hi - lo > FRAME_CAP || (size_t)n * res_size > RES_CAP) return 0;
    if ((!live || pool_date != rd32(g_mem, DATE)) && !pool_start()) return 0;
    for (uint32_t spin = 1; __atomic_load_n(&sh->active, __ATOMIC_SEQ_CST); spin++) {
        __builtin_arm_isb(15);
        if (!(spin & 0xfffffu) && worker_gone()) return 0;
    }
    sh->item = item;
    sh->n = n;
    sh->res_size = res_size;
    sh->arg_size = arg_size;
    memcpy(sh->arg, arg, arg_size);
    sh->lo = lo;
    sh->hi = hi;
    memcpy(sh->frame, g_mem + lo, hi - lo);
    for (uint32_t i = 0; i < sh->nscratch; i++) memcpy(sh->page[i], g_mem + sh->pages[i], PG);
    sh->cpu = cpu;
    sh->fpu = fpu;
    sh->next = sh->done = 0;
    __atomic_store_n(&sh->open, 1u, __ATOMIC_SEQ_CST);
    __atomic_fetch_add(&sh->seq, 1u, __ATOMIC_SEQ_CST);
    os_sync_wake_by_address_all(&sh->seq, 4, OS_SYNC_WAKE_BY_ADDRESS_SHARED);
    for (int spin = 0;;) {
        uint32_t d = __atomic_load_n(&sh->done, __ATOMIC_SEQ_CST);
        if (d >= n) break;
        if (++spin < SPINS) {
            __builtin_arm_isb(15);
            continue;
        }
        if (!os_sync_wait_on_address_with_timeout(&sh->done, d, 4, OS_SYNC_WAIT_ON_ADDRESS_SHARED,
                                                  OS_CLOCK_MACH_ABSOLUTE_TIME, 2400000ull)) continue;
        if (worker_gone()) return 0;               /* the wait ended by its time */
    }
    __atomic_store_n(&sh->open, 0u, __ATOMIC_SEQ_CST);
    return 1;
}
#else
int mp_dirty;
int mp_settle(void) { return 1; }
void mp_recover(void) { }
int mp_alias_n;
uint32_t mp_held_slow(uint32_t addr) { return addr; }
uint32_t mp_alias(uint32_t addr, uint32_t size) { (void)size; return addr; }
/* No workers on this system: the original path. */
void mp_bail(void) { abort(); }
int market_par_asked(void) { return 0; }
int market_par_on(void) { return 0; }
void market_par_forget(void) { }
void mp_note_refresh(uint32_t staff) { (void)staff; }
void mp_refresh(const MpNotes *n) { (void)n; }
MpStream mp_stream(void) { return (MpStream){0, 0, 0}; }
void mp_stream_set(MpStream s) { (void)s; }
uint32_t mp_seed(uint32_t salt) { return salt; }
void mp_stream_item(uint32_t seed, uint32_t item) { (void)seed; (void)item; }
int mp_run(MpItem item, const void *arg, uint32_t arg_size, uint32_t n, uint32_t res_size, uint32_t lo, uint32_t hi)
{ (void)item; (void)arg; (void)arg_size; (void)n; (void)res_size; (void)lo; (void)hi; return 0; }
void *mp_res(uint32_t i) { (void)i; return 0; }
double mp_now(void) { return 0; }
void mp_count(int kind, uint32_t items, uint32_t serial, uint32_t notes, double par_s, double all_s)
{ (void)kind; (void)items; (void)serial; (void)notes; (void)par_s; (void)all_s; }
#endif
