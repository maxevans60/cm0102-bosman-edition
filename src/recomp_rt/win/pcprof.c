/* A sampling profile of the main thread for speed work (track F, 5 December 2026). RECOMP_PCPROF=<file>: a CPU
 * timer of 1 ms records the program counter of the main thread, and at exit the file gets one line per program
 * counter: the address relative to the load address of the program, and the count. With a build that has line
 * tables, atos maps each address to a line of the generated C. Off by default; the game is the same either way. */
#if defined(__APPLE__) && defined(__aarch64__)
#include <mach-o/dyld.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/ucontext.h>

#define PC_SLOTS (1u << 20)
static uint64_t pc_key[PC_SLOTS];
static uint32_t pc_count[PC_SLOTS];
static uint64_t pc_lost, pc_other;
static pthread_t pc_main;
static const char *pc_file;

static void pc_tick(int sig, siginfo_t *info, void *ctx)
{
    (void)sig; (void)info;
    if (!pthread_equal(pthread_self(), pc_main)) { pc_other++; return; }
    uint64_t pc = ((ucontext_t *)ctx)->uc_mcontext->__ss.__pc;
    uint32_t h = (uint32_t)((pc >> 2) * 0x9e3779b1u) & (PC_SLOTS - 1);
    for (uint32_t i = 0; i < 64; i++, h = (h + 1) & (PC_SLOTS - 1)) {
        if (pc_key[h] == pc) { pc_count[h]++; return; }
        if (!pc_key[h]) { pc_key[h] = pc; pc_count[h] = 1; return; }
    }
    pc_lost++;
}

static void pc_dump(void)
{
    struct itimerval off = {{0, 0}, {0, 0}};
    setitimer(ITIMER_PROF, &off, NULL);
    FILE *f = fopen(pc_file, "w");
    if (!f) return;
    uint64_t slide = (uint64_t)_dyld_get_image_vmaddr_slide(0);
    fprintf(f, "# slide %#llx lost %llu other-thread %llu\n", (unsigned long long)slide, (unsigned long long)pc_lost,
            (unsigned long long)pc_other);
    for (uint32_t i = 0; i < PC_SLOTS; i++)
        if (pc_key[i]) fprintf(f, "%#llx\t%u\n", (unsigned long long)(pc_key[i] - slide), pc_count[i]);
    fclose(f);
}

__attribute__((constructor)) static void pc_start(void)
{
    pc_file = getenv("RECOMP_PCPROF");
    if (!pc_file || !*pc_file) return;
    pc_main = pthread_self();
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = pc_tick;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(SIGPROF, &sa, NULL);
    atexit(pc_dump);
    struct itimerval t = {{0, 1000}, {0, 1000}};
    setitimer(ITIMER_PROF, &t, NULL);
}
#endif
