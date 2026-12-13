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

/* Held back in 0.8.2 (docs/research/2026-12-06-native-match-plan.md, "0.8.2 merge candidate"): with these 21 functions
 * native together, a continuous full-play season from s2001-leg0 ends with another save than the recompiled code
 * (each group of up to 6 alone gives the same save, and so do segments through a save and load). Unless
 * RECOMP_NATIVE_ONLY or RECOMP_NATIVE_SKIP is set, they run recompiled. RECOMP_NATIVE_SKIP= (empty) runs them native. */
static const char native_held[] = "69d1b0,69fc60,6e6340,6e86d0,8cca10,8c7560,8c5cf0,8c5e40,5408c0,5407e0,53d980,53d740,544590,544410,544520,53ca90,53b900,5409b0,4cf5a0,4cf5f0,600a50";
#include <stdlib.h>
static int in_held(uint32_t addr)
{
    for (const char *p = native_held; *p;) {
        char *e;
        unsigned long v = strtoul(p, &e, 16);
        if ((uint32_t)v == addr) return 1;
        p = *e ? e + 1 : e;
    }
    return 0;
}
#ifdef _WIN32
/* Windows: no fork, so no check mode. RECOMP_NATIVE=on works as elsewhere. */
#include <stdlib.h>
int native_mode, native_in_child, native_depth, native_tracking, native_rand_rec;
uint8_t native_ok[NI_COUNT];
uint8_t native_direct[NI_COUNT];
extern const uint32_t native_addr[NI_COUNT];
extern const uint8_t native_wrapped[NI_COUNT];
extern const int *const native_has[NI_COUNT];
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
void native_rand_log(uint32_t n, uint32_t r) { (void)n; (void)r; }
void native_touch(uint32_t a, uint32_t n) { (void)a; (void)n; }
void native_file_undo_note(const char *path, int fd, int64_t at, uint32_t n) { (void)path; (void)fd; (void)at; (void)n; }
__attribute__((constructor)) static void native_init(void)
{
    const char *v = getenv("RECOMP_NATIVE");
    native_mode = !v || !*v || !strcmp(v, "on") ? 1 : 0;   /* on by default (0.8.2): players get the native code */
    if (v && strcmp(v, "on") && strcmp(v, "off")) {
        fprintf(stderr, "recomp: RECOMP_NATIVE=%s: use off or on (no check mode on Windows)\n", v);
        exit(2);
    }
    for (uint32_t i = 0; i < NI_COUNT; i++) {
        native_ok[i] = (uint8_t)(native_mode && *native_has[i] && !in_held(native_addr[i]));
        native_direct[i] = (uint8_t)(native_ok[i] && native_wrapped[i] != 1);
    }
}
void native_run(uint32_t idx, RtFn orig, RtFn adapter) { (void)idx; (void)orig; adapter(); }
#else

#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <limits.h>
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

static uint32_t check_every = 1;
static uint32_t every_at[NI_COUNT];       /* RECOMP_NATIVE_EVERY_AT=hex:n,...: the check rate of one root; n 0: never
                                           * (utils_random 0x90cfc0 is never a root unless the list names it: its
                                           * millions of calls a day from recompiled code would each fork) */
/* N2 A4: RECOMP_NATIVE_CONTROL=1 runs the recompiled function in the parent too, so a difference that it finds
 * comes from the check itself (shared host state), not from native code. */
static int check_control;
static uint64_t calls[NI_COUNT], checked[NI_COUNT], leftover_calls[NI_COUNT], leftover_bytes[NI_COUNT];
static int32_t leftover_lo[NI_COUNT], leftover_hi[NI_COUNT];
static uint64_t pages_max[NI_COUNT], rand_total[NI_COUNT], ecx_edx_other[NI_COUNT];
static uint64_t check_ns;

/* the child of a check writes the game's files (injury_history.tmp through
 * fill_shortlist_slot), and files.c opens them by path, so the parent would read what the child wrote. The child
 * notes the old bytes of each write here (shared memory); the parent puts them back before the native side. */
#define UNDO_SIZE (8u << 20)
static uint8_t *undo_shm;            /* uint32_t used, then records {len16 path, int64 at, uint32 n, int64 oldsize, bytes} */
void native_file_undo_note(const char *path, int fd, int64_t at, uint32_t n)
{
    if (!undo_shm || !native_in_child || !path || at < 0) return;
    uint32_t used = *(uint32_t *)undo_shm;
    size_t pl = strlen(path) + 1;
    struct stat st_;
    if (fstat(fd, &st_)) return;
    size_t need = 4 + pl + 8 + 4 + 8 + n;
    if (4 + used + need > UNDO_SIZE) native_fatal(0, "file undo log full");
    uint8_t *p = undo_shm + 4 + used;
    uint32_t pl32 = (uint32_t)pl;
    memcpy(p, &pl32, 4); memcpy(p + 4, path, pl);
    memcpy(p + 4 + pl, &at, 8); memcpy(p + 12 + pl, &n, 4);
    int64_t sz = (int64_t)st_.st_size;
    memcpy(p + 16 + pl, &sz, 8);
    ssize_t g = pread(fd, p + 24 + pl, n, at);
    if (g < (ssize_t)n) memset(p + 24 + pl + (g > 0 ? g : 0), 0, n - (uint32_t)(g > 0 ? g : 0));
    *(uint32_t *)undo_shm = used + (uint32_t)need;
}

static void file_undo_apply(void)
{
    uint32_t used = *(uint32_t *)undo_shm, n_rec = 0;
    uint32_t offs[65536];
    for (uint32_t o = 0; o < used && n_rec < 65536;) {
        offs[n_rec++] = o;
        uint8_t *p = undo_shm + 4 + o;
        uint32_t pl, n;
        memcpy(&pl, p, 4);
        memcpy(&n, p + 12 + pl, 4);
        o += 4 + pl + 8 + 4 + 8 + n;
    }
    while (n_rec--) {
        uint8_t *p = undo_shm + 4 + offs[n_rec];
        uint32_t pl, n;
        int64_t at, sz;
        memcpy(&pl, p, 4);
        const char *path = (const char *)(p + 4);
        memcpy(&at, p + 4 + pl, 8); memcpy(&n, p + 12 + pl, 4); memcpy(&sz, p + 16 + pl, 8);
        int fd = open(path, O_WRONLY);
        if (fd < 0) native_fatal(0, "file undo: open failed");
        if (at < sz) pwrite(fd, p + 24 + pl, (size_t)(at + n <= sz ? n : sz - at), at);
        ftruncate(fd, sz);
        close(fd);
    }
    *(uint32_t *)undo_shm = 0;
}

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
    /* On by default (0.8.2): players get the native code. RECOMP_NATIVE=off runs the recompiled code. */
    native_mode = !v || !*v || !strcmp(v, "on") ? 1 : !strcmp(v, "off") ? 0 : !strcmp(v, "check") ? 2 : -1;
    if (native_mode < 0) {
        fprintf(stderr, "recomp: RECOMP_NATIVE=%s: use off, on or check\n", v);
        exit(2);
    }
    /* The test aids that wrap these functions (turbo.c, tier_a.c) need the recompiled path. */
    if (native_mode && ((v = getenv("RECOMP_TURBO")) && *v && strcmp(v, "0"))) native_mode = 0;
    if (native_mode && ((v = getenv("RECOMP_TIER_A")) && *v && strcmp(v, "0"))) native_mode = 0;
    const char *only = getenv("RECOMP_NATIVE_ONLY"), *skip = getenv("RECOMP_NATIVE_SKIP");
    if (!only && !skip) skip = native_held;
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
    if ((v = getenv("RECOMP_NATIVE_EVERY")) && atoi(v) > 0) check_every = (uint32_t)atoi(v);
    every_at[NI_0090cfc0] = UINT32_MAX;
    for (const char *p = getenv("RECOMP_NATIVE_EVERY_AT"); p && *p;) {
        char *e;
        unsigned long a = strtoul(p, &e, 16), n = *e == ':' ? strtoul(e + 1, &e, 10) : 0;
        uint32_t i = native_index_of((uint32_t)a);
        if (i < NI_COUNT) every_at[i] = n ? (uint32_t)n : UINT32_MAX;
        p = *e ? e + 1 : e;
    }
    if (native_mode == 2) {
        check_control = (v = getenv("RECOMP_NATIVE_CONTROL")) && *v == '1';
        pg_size = (uint32_t)getpagesize();
        pg_shift = (uint32_t)__builtin_ctz(pg_size);
        trk_pages = calloc(MAX_PAGES, 4);
        undo = mmap(NULL, (size_t)MAX_PAGES * pg_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        size_t shm_size = sizeof(ShmHead) + (size_t)MAX_RAND * 8 + (size_t)MAX_PAGES * 4 + (size_t)MAX_PAGES * pg_size;
        shm = mmap(NULL, shm_size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
        my_rand = malloc((size_t)MAX_RAND * 8);
        undo_shm = mmap(NULL, UNDO_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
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
    /* the child shares the file offsets of the parent (fork), and files.c reads
     * at the shared offset. Run the child first, then put the offsets back, then the native side. */
    static int64_t fd_at[256], fd_size[256];
    for (int fd = 0; fd < 256; fd++) {
        struct stat st_;
        fd_at[fd] = lseek(fd, 0, SEEK_CUR);
        fd_size[fd] = fd_at[fd] >= 0 && !fstat(fd, &st_) && S_ISREG(st_.st_mode) ? (int64_t)st_.st_size : -1;
    }
    *(uint32_t *)undo_shm = 0;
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
    int status0 = 0;
    while (waitpid(pid, &status0, 0) < 0) { }
    file_undo_apply();
    for (int fd = 0; fd < 256; fd++) {
        struct stat st_;
        if (fd_size[fd] >= 0 && !fstat(fd, &st_) && st_.st_size > fd_size[fd]) ftruncate(fd, fd_size[fd]);
        if (fd_at[fd] >= 0) lseek(fd, fd_at[fd], SEEK_SET);
    }
    rand_log = my_rand;
    rand_n = &my_nrand;
    native_rand_rec = 1;
    native_depth++;
    if (check_control) orig(); else adapter();   /* RECOMP_NATIVE_CONTROL=1: the recompiled code on both sides */
    native_depth--;
    native_rand_rec = 0;
    native_tracking = 0;
    int status = status0;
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
    uint32_t every = every_at[idx] ? every_at[idx] : check_every;
    if (native_depth || every == UINT32_MAX || n % every) {
        native_depth++;
        adapter();
        native_depth--;
        return;
    }
    check_root(idx, addr, orig, adapter);
}
#endif

/* The bench of 15 (bench_layout.h, bench_game.c): an expanded match engine keeps its players in a bank of 28 rows a
 * side at +0xf640, and tools/recomp/bench_engine.py widens the recompiled match engine, team selection and MATCH_PLAYER
 * code to it. The native versions of those functions (nmatch_eng.c, nteamsel_*.c) read the original's bank, 20 rows a
 * side at +0x4796, so while the expanded layout is on, every native function in 0x6b0000..0x720000 runs its recompiled
 * code. Off, each gets back the state of the start. Called when a game starts or ends, never inside a match. */
#define BENCH_LO 0x6b0000u
#define BENCH_HI 0x720000u
void native_hold_bench(int on)
{
    static uint8_t held[NI_COUNT];      /* 1: native_ok was 1 and the hold set it to 0 */
    static int holding;
    if (on == holding) return;
    holding = on;
    int n = 0;
    for (uint32_t i = 0; i < NI_COUNT; i++) {
        if (native_addr[i] < BENCH_LO || native_addr[i] >= BENCH_HI) continue;
        if (on && native_ok[i]) {
            held[i] = 1;
            native_ok[i] = native_direct[i] = 0;
            n++;
        } else if (!on && held[i]) {
            held[i] = 0;
            native_ok[i] = 1;
            native_direct[i] = (uint8_t)(native_wrapped[i] != 1);
            n++;
        }
    }
    if (n) fprintf(stderr, "recomp: native: %d functions of %#x..%#x run %s (bench of 15 %s)\n", n, BENCH_LO, BENCH_HI,
                   on ? "recompiled" : "native again", on ? "on" : "off");
}
