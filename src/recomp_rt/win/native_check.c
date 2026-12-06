/* The switch and the check mode of the native AI transfer search (native.h).
 *
 * RECOMP_NATIVE=check, at each root (an entry from recompiled code into a native function, native_run):
 * 1. All of g_mem becomes read-only. The fault handler notes each page at its first write, keeps a copy of the page
 *    as it was (the parent) and makes it writable again.
 * 2. fork(). The child runs the recompiled function (every native entry inside it takes the recompiled path), then
 *    puts its registers, x87 state, random log and every page it wrote into a shared block and ends.
 * 3. The parent waits for the child, puts back the file offsets that it shares with the child (files.c), runs the
 *    native function and compares: every byte of every
 *    page that either wrote, the random calls (argument and result, in order), eax or st0 and the x87 top, and the
 *    kept registers ebx, esi, edi, ebp and esp. A byte of the stack below the esp after the return is a leftover
 *    byte: the check counts it and takes the child's value. Any other difference stops the program with a report
 *    (exit code 86).
 * 4. The parent then takes the child's stack pages, registers and x87 state, so a check run plays the game of the
 *    recompiled code, and each root starts from the recompiled state.
 * Host state outside g_mem (the heap lists of heap.c, open files, the statics of runtime files) is not compared:
 * with the same calls in the same order it ends the same.
 * Kernel writes into g_mem (ReadFile, files.c) call native_touch first, so the kernel never meets a read-only page. */
#include "native.h"

void files_offsets_save(void);
void files_offsets_restore(void);

#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define SPAN 0x100000000ull
#define GAME_STACK_LO 0x10000000u
#define GAME_STACK_HI 0x11000000u
#define RT_STACK_LO RT_STACK_BASE
#define RT_STACK_HI (RT_STACK_BASE + RT_STACK_SIZE)
#define GAME_DATE 0xae2c90u

int native_mode;
int native_in_child;
int native_depth;
int native_tracking;
int native_rand_rec;
uint8_t native_ok[NI_COUNT];
uint8_t native_direct[NI_COUNT];
extern const uint32_t native_addr[NI_COUNT];
extern const uint8_t native_wrapped[NI_COUNT];
extern const int *const native_has[NI_COUNT];
extern const uint8_t native_float[NI_COUNT];

static uint32_t check_every[NI_COUNT];       /* N2 A1: one n per function (RECOMP_NATIVE_EVERY) */
static uint8_t no_check[NI_COUNT];           /* N2 A3: RECOMP_NATIVE_NOCHECK=<hex,...>: roots that run native unchecked */
/* N2 A4: RECOMP_NATIVE_CONTROL=1 runs the recompiled function in the parent too, so a difference that it finds
 * comes from the check itself (shared host state), not from native code. */
static int check_control;
static uint64_t calls[NI_COUNT], checked[NI_COUNT], leftover_calls[NI_COUNT], leftover_bytes[NI_COUNT];
static int32_t leftover_lo[NI_COUNT], leftover_hi[NI_COUNT];
static uint64_t pages_max[NI_COUNT], rand_total[NI_COUNT], ecx_edx_other[NI_COUNT];
static uint64_t check_ns;

uint32_t native_index_of(uint32_t addr)
{
    for (uint32_t i = 0; i < NI_COUNT; i++)
        if (native_addr[i] == addr) return i;
    return NI_COUNT;
}

void native_fatal(uint32_t addr, const char *why)
{
    fprintf(stderr, "recomp: native: 0x%x: %s\n", addr, why);
    fflush(stderr);
    _exit(87);
}

/* ---- page tracking ---- */
#define MAX_PAGES 16384u
#define MAX_RAND (4u << 20)
static uint32_t pg_size, pg_shift;
static uint32_t *trk_pages;           /* the pages written, in order */
static uint32_t trk_n, trk_overflow;
static uint8_t *undo;                 /* the parent: each page as it was, in the order of trk_pages */
static int is_child;

typedef struct {
    Cpu cpu;
    Fpu fpu;
    uint32_t npages, nrand, overflow, done;
} ShmHead;
static uint8_t *shm;                  /* ShmHead, rand log, page list, page data */
static ShmHead *sh;
static uint32_t *sh_rand, *sh_pages;
static uint8_t *sh_data;
static uint32_t *my_rand, my_nrand;   /* the parent's random log */
static uint32_t *rand_log;            /* the log in use: my_rand or sh_rand */
static uint32_t *rand_n;

void native_rand_log(uint32_t n, uint32_t r)
{
    if (!native_rand_rec) return;
    uint32_t i = *rand_n;
    if (i < MAX_RAND) {
        rand_log[2 * i] = n;
        rand_log[2 * i + 1] = r;
    }
    *rand_n = i + 1;
}

static void on_fault(int sig, siginfo_t *si, void *uc)
{
    (void)uc;
    uintptr_t p = (uintptr_t)si->si_addr, b = (uintptr_t)g_mem;
    if (native_tracking && p >= b && p - b < SPAN) {
        uint32_t a = (uint32_t)(p - b) & ~(pg_size - 1);
        if (trk_n < MAX_PAGES) {
            if (!is_child) memcpy(undo + (size_t)trk_n * pg_size, g_mem + a, pg_size);
            trk_pages[trk_n++] = a;
        } else
            trk_overflow = 1;
        mprotect(g_mem + a, pg_size, PROT_READ | PROT_WRITE);
        return;
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

void native_touch(uint32_t a, uint32_t n)
{
    if (!native_tracking || !n) return;
    for (uint32_t p = a & ~(pg_size - 1); p < a + n; p += pg_size) {
        volatile uint8_t *q = g_mem + (p < a ? a : p);
        *q = *q;
    }
}

static void report(void)
{
    if (native_mode != 2) return;
    for (uint32_t i = 0; i < NI_COUNT; i++)
        if (checked[i])
            fprintf(stderr, "recomp: native check: 0x%x: %llu of %llu root calls checked equal, %llu random calls; %llu "
                    "calls left other stack bytes below esp (%llu bytes, esp %d to %d); ecx or edx other in %llu; at "
                    "most %llu pages\n", native_addr[i], (unsigned long long)checked[i], (unsigned long long)calls[i],
                    (unsigned long long)rand_total[i], (unsigned long long)leftover_calls[i],
                    (unsigned long long)leftover_bytes[i], leftover_lo[i], leftover_hi[i],
                    (unsigned long long)ecx_edx_other[i], (unsigned long long)pages_max[i]);
    fprintf(stderr, "recomp: native check: %.1f s in checks\n", (double)check_ns / 1e9);
}

static int in_list(const char *list, uint32_t addr)
{
    for (const char *p = list; p && *p;) {
        char *e;
        unsigned long v = strtoul(p, &e, 16);
        if (e == p) break;
        if ((uint32_t)v == addr) return 1;
        p = *e ? e + 1 : e;
    }
    return 0;
}

__attribute__((constructor)) static void native_init(void)
{
    const char *v = getenv("RECOMP_NATIVE");
    native_mode = !v || !strcmp(v, "off") ? 0 : !strcmp(v, "on") ? 1 : !strcmp(v, "check") ? 2 : -1;
    if (native_mode < 0) {
        fprintf(stderr, "recomp: RECOMP_NATIVE=%s: use off, on or check\n", v);
        exit(2);
    }
    /* The test aids that wrap these functions (turbo.c, tier_a.c) need the recompiled path. */
    if (native_mode && ((v = getenv("RECOMP_TURBO")) && *v && strcmp(v, "0"))) native_mode = 0;
    if (native_mode && ((v = getenv("RECOMP_TIER_A")) && *v && strcmp(v, "0"))) native_mode = 0;
    const char *only = getenv("RECOMP_NATIVE_ONLY"), *skip = getenv("RECOMP_NATIVE_SKIP");
    int n_on = 0;
    for (uint32_t i = 0; i < NI_COUNT; i++) {
        int ok = native_mode && *native_has[i] && (!only || in_list(only, native_addr[i])) &&
                 !(skip && in_list(skip, native_addr[i]));
        native_ok[i] = (uint8_t)ok;
        native_direct[i] = (uint8_t)(ok && native_wrapped[i] != 1);
        n_on += ok;
    }
    if (!native_mode) return;
    fprintf(stderr, "recomp: native: %s, %d of %d functions native\n", native_mode == 2 ? "check" : "on", n_on,
            (int)NI_COUNT);
    /* N2 A1: RECOMP_NATIVE_EVERY=n for all, or hex:n items for single functions (717410:20000,6c3aa0:1000,100). */
    for (uint32_t i = 0; i < NI_COUNT; i++) check_every[i] = 1;
    for (const char *p = getenv("RECOMP_NATIVE_EVERY"); p && *p;) {
        char *e;
        unsigned long a = strtoul(p, &e, 16), n;
        if (*e == ':') {
            n = strtoul(e + 1, &e, 10);
            uint32_t i = native_index_of((uint32_t)a);
            if (i < NI_COUNT && n) check_every[i] = (uint32_t)n;
        } else if ((n = strtoul(p, &e, 10)) > 0)
            for (uint32_t i = 0; i < NI_COUNT; i++) check_every[i] = (uint32_t)n;
        if (e == p) break;
        p = *e ? e + 1 : e;
    }
    /* N2 A3: utils_random 0x90cfc0 must be native in the parent of a check (only the native one logs its calls
     * there), but a check of it as a root forks at the start screen, where the child's window pump takes the
     * script's events. RECOMP_NATIVE_NOCHECK=90cfc0 runs those roots native without a check. */
    for (uint32_t i = 0; i < NI_COUNT; i++) no_check[i] = (uint8_t)in_list(getenv("RECOMP_NATIVE_NOCHECK"), native_addr[i]);
    if (native_mode == 2) {
        check_control = (v = getenv("RECOMP_NATIVE_CONTROL")) && *v == '1';
        pg_size = (uint32_t)getpagesize();
        pg_shift = (uint32_t)__builtin_ctz(pg_size);
        trk_pages = calloc(MAX_PAGES, 4);
        undo = mmap(NULL, (size_t)MAX_PAGES * pg_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        size_t shm_size = sizeof(ShmHead) + (size_t)MAX_RAND * 8 + (size_t)MAX_PAGES * 4 + (size_t)MAX_PAGES * pg_size;
        shm = mmap(NULL, shm_size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
        my_rand = malloc((size_t)MAX_RAND * 8);
        if (!trk_pages || undo == MAP_FAILED || shm == MAP_FAILED || !my_rand) {
            fprintf(stderr, "recomp: native check: no memory for the check\n");
            exit(2);
        }
        sh = (ShmHead *)shm;
        sh_rand = (uint32_t *)(shm + sizeof(ShmHead));
        sh_pages = sh_rand + 2 * (size_t)MAX_RAND;
        sh_data = (uint8_t *)(sh_pages + MAX_PAGES);
        struct sigaction sa;
        memset(&sa, 0, sizeof sa);
        sa.sa_sigaction = on_fault;
        sa.sa_flags = SA_SIGINFO;
        sigaction(SIGBUS, &sa, NULL);
        sigaction(SIGSEGV, &sa, NULL);
    }
    atexit(report);
}

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

/* The page index of a in the list, or -1. */
static int find_page(const uint32_t *list, uint32_t n, uint32_t a)
{
    for (uint32_t i = 0; i < n; i++)
        if (list[i] == a) return (int)i;
    return -1;
}

static void stop(uint32_t addr, uint64_t call, const char *what, uint32_t at, uint32_t native_v, uint32_t orig_v)
{
    fprintf(stderr, "recomp: native check: DIFFERENCE at root 0x%x, call %llu, game day %d of %d: %s at 0x%x: native "
            "0x%x, recompiled 0x%x\n", addr, (unsigned long long)call, (int16_t)rd16(g_mem, GAME_DATE),
            (int16_t)rd16(g_mem, GAME_DATE + 2), what, at, native_v, orig_v);
    const char *path = getenv("RECOMP_NATIVE_REPORT");
    FILE *f = path ? fopen(path, "a") : NULL;
    if (f) {
        fprintf(f, "root 0x%x call %llu day %d year %d: %s at 0x%x: native 0x%x recompiled 0x%x\n", addr,
                (unsigned long long)call, (int16_t)rd16(g_mem, GAME_DATE), (int16_t)rd16(g_mem, GAME_DATE + 2), what, at,
                native_v, orig_v);
        fclose(f);
    }
    fflush(stderr);
    exit(86);
}

static void check_root(uint32_t idx, uint32_t addr, RtFn orig, RtFn adapter)
{
    uint64_t t0 = now_ns(), call = calls[idx];
    uint32_t esp0 = cpu.esp;
    uint32_t stack_lo = esp0 >= GAME_STACK_LO && esp0 < GAME_STACK_HI ? GAME_STACK_LO
                        : esp0 >= RT_STACK_LO && esp0 < RT_STACK_HI ? RT_STACK_LO : esp0;
    trk_n = 0;
    trk_overflow = 0;
    sh->done = 0;
    sh->nrand = 0;
    my_nrand = 0;
    files_offsets_save();
    mprotect(g_mem, SPAN, PROT_READ);
    native_tracking = 1;
    pid_t pid = fork();
    if (pid < 0) native_fatal(addr, "fork failed");
    if (pid == 0) {
        is_child = 1;
        native_in_child = 1;
        rand_log = sh_rand;
        rand_n = &sh->nrand;
        native_rand_rec = 1;
        orig();
        if (addr == 0x90cfc0u) native_rand_log(rd32(g_mem, esp0 + 4), cpu.eax);   /* the root itself: user32.c logs
                                                                                     * only the calls through f_ */
        native_rand_rec = 0;
        native_tracking = 0;
        sh->cpu = cpu;
        sh->fpu = fpu;
        sh->overflow = trk_overflow;
        for (uint32_t i = 0; i < trk_n; i++) {
            sh_pages[i] = trk_pages[i];
            memcpy(sh_data + (size_t)i * pg_size, g_mem + trk_pages[i], pg_size);
        }
        sh->npages = trk_n;
        sh->done = 1;
        _exit(0);
    }
    Cpu in_cpu = cpu;
    (void)in_cpu;
    /* The child first: it shares the file offsets with this process (files.c), so they go back before the native
     * run. */
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) { }
    files_offsets_restore();
    rand_log = my_rand;
    rand_n = &my_nrand;
    native_rand_rec = 1;
    native_depth++;
    if (check_control) orig(); else adapter();   /* RECOMP_NATIVE_CONTROL=1: the recompiled code on both sides */
    native_depth--;
    native_rand_rec = 0;
    native_tracking = 0;
    mprotect(g_mem, SPAN, PROT_READ | PROT_WRITE);
    if (!sh->done) stop(addr, call, "the recompiled child ended early", 0, 0, (uint32_t)status);
    if (trk_overflow || sh->overflow) stop(addr, call, "more pages than the check holds", 0, trk_n, sh->npages);
    /* Registers. */
    Cpu nc = cpu;
    const Cpu *oc = &sh->cpu;
    if (native_float[idx]) {
        double a = ST(0), b = sh->fpu.st[sh->fpu.top & 7];
        if (memcmp(&a, &b, 8)) {
            uint64_t x, y;
            memcpy(&x, &a, 8);
            memcpy(&y, &b, 8);
            stop(addr, call, "st0 (high word)", 0, (uint32_t)(x >> 32), (uint32_t)(y >> 32));
        }
    } else if (nc.eax != oc->eax)
        stop(addr, call, "eax", 0, nc.eax, oc->eax);
    if (fpu.top != sh->fpu.top) stop(addr, call, "the x87 top", 0, fpu.top, sh->fpu.top);
    if (nc.esp != oc->esp) stop(addr, call, "esp", 0, nc.esp, oc->esp);
    if (nc.ebx != oc->ebx) stop(addr, call, "ebx", 0, nc.ebx, oc->ebx);
    if (nc.esi != oc->esi) stop(addr, call, "esi", 0, nc.esi, oc->esi);
    if (nc.edi != oc->edi) stop(addr, call, "edi", 0, nc.edi, oc->edi);
    if (nc.ebp != oc->ebp) stop(addr, call, "ebp", 0, nc.ebp, oc->ebp);
    if (nc.ecx != oc->ecx || nc.edx != oc->edx) ecx_edx_other[idx]++;
    /* The random calls. */
    uint32_t nr = my_nrand < sh->nrand ? my_nrand : sh->nrand;
    if (nr > MAX_RAND) nr = MAX_RAND;
    for (uint32_t i = 0; i < nr; i++) {
        if (my_rand[2 * i] != sh_rand[2 * i]) stop(addr, call, "the argument of random call (index in at)", i,
                                                    my_rand[2 * i], sh_rand[2 * i]);
        if (my_rand[2 * i + 1] != sh_rand[2 * i + 1]) stop(addr, call, "the result of random call (index in at)", i,
                                                            my_rand[2 * i + 1], sh_rand[2 * i + 1]);
    }
    if (my_nrand != sh->nrand) stop(addr, call, "the count of random calls", 0, my_nrand, sh->nrand);
    rand_total[idx] += my_nrand;
    /* Memory: every page that either side wrote. */
    uint32_t final_esp = oc->esp, leftover = 0;
    int32_t lo = 0, hi = 0;
    for (int side = 0; side < 2; side++) {
        uint32_t n = side ? trk_n : sh->npages;
        for (uint32_t i = 0; i < n; i++) {
            uint32_t a = side ? trk_pages[i] : sh_pages[i];
            int ci = side ? find_page(sh_pages, sh->npages, a) : (int)i;
            if (side && ci >= 0) continue;               /* done in the first pass */
            const uint8_t *want;
            if (ci >= 0)
                want = sh_data + (size_t)ci * pg_size;
            else {
                int pi = find_page(trk_pages, trk_n, a);
                want = undo + (size_t)pi * pg_size;          /* only the native side wrote it: the page as it was */
            }
            uint8_t *have = g_mem + a;
            if (!memcmp(have, want, pg_size)) continue;
            int stack_page = 0;
            for (uint32_t j = 0; j < pg_size; j++) {
                if (have[j] == want[j]) continue;
                uint32_t at = a + j;
                if (at >= stack_lo && at < final_esp) {
                    leftover++;
                    int32_t off = (int32_t)(at - esp0);
                    if (!lo || off < lo) lo = off;
                    if (!hi || off > hi) hi = off;
                    stack_page = 1;
                    continue;
                }
                stop(addr, call, "memory", at, have[j], want[j]);
            }
            if (stack_page) memcpy(have, want, pg_size);   /* take the recompiled stack bytes */
        }
    }
    if (leftover) {
        leftover_calls[idx]++;
        leftover_bytes[idx] += leftover;
        if (!leftover_lo[idx] || lo < leftover_lo[idx]) leftover_lo[idx] = lo;
        if (!leftover_hi[idx] || hi > leftover_hi[idx]) leftover_hi[idx] = hi;
    }
    uint32_t np = trk_n > sh->npages ? trk_n : sh->npages;
    if (np > pages_max[idx]) pages_max[idx] = np;
    cpu = sh->cpu;
    fpu = sh->fpu;
    checked[idx]++;
    check_ns += now_ns() - t0;
}

void native_run(uint32_t idx, RtFn orig, RtFn adapter)
{
    uint32_t addr = native_addr[idx];
    uint64_t n = calls[idx]++;
    if (native_depth || n % check_every[idx] || no_check[idx]) {
        native_depth++;
        adapter();
        native_depth--;
        return;
    }
    check_root(idx, addr, orig, adapter);
}
