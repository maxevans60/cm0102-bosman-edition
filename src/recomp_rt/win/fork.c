/* Fork branching for test runs (brief H3, 5 December 2026). Only the environment switches it on. Play is unchanged
 * without it.
 *
 * RECOMP_FORK=<days>:<children>[:<seed>[:<step>]] or <days>:<children>:keep: at the first human turn `days` or more
 * game days after the first human turn (the count of RECOMP_SAVE_AFTER_DAYS, testrun.c), the program forks
 * `children` copies of itself. The memory of the game (g_mem) is shared copy on write, so a fork takes milliseconds
 * and needs no save and no load. Child k (from 1) gets the seed seed + (k - 1) * step (seed 1 and step 1 when not
 * given, step 0 gives every child the same seed). It sets the random state of the game from its seed
 * (fork_seed_state, fork_plan.c): the pool pointer [0xde1f60] and offset [0xde1f5c] of utils_random 0x90cfc0 and the
 * seed [0xad6c30] of the C library's rand() 0x946a04, which 0x90cfc0 calls for a new offset at the end of the pool
 * (0x90cff1). "keep" leaves the state as it is, so every child plays the game of the parent. The second stream of
 * the background matches (match_numbers.c) starts from the main stream at the next MATCH_DAY::MATCH_DAY 0x6b3c10,
 * so it follows the new seed from the next day.
 *
 * The folders. The root is RECOMP_FORK_ROOT, else the folder above the user folder (the leg folder of the test
 * runs: user/, home/, shots/, stderr.txt, report.tsv). The children go in RECOMP_FORK_DIR, else <root>/fork, child k
 * in c<k>. Each child copies the root into its folder (clones on APFS), leaving out the fork folder, then opens
 * every open regular file again (fork_reopen_files): a file below the root at its copy, any other file at its own
 * path, so that no two games share a file offset. Stderr is such a file in a test run, so the child goes on
 * writing its own stderr.txt after the lines of the parent; the rules report (RECOMP_RULES_REPORT, season_report.c)
 * stays open and moves the same way. The user folder (win_user_dir, files.c) and every variable of the environment
 * whose value is a path below the root move to the child's folder, so the game's list files (injury_history.tmp
 * and the others, opened at each write) and the end save samesave.sav (testrun.c) are the child's own.
 *
 * The parent plays no further. It waits for its children, writes <fork dir>/fork.tsv (child, seed, pid, result,
 * seconds) and ends with code 0 when every child ended with code 0, else 1. A child ends at its next human turn
 * when its parent has gone (a test harness stopped it by its PID), so no child plays on alone. Each child writes
 * its PID to c<k>/pid, so a harness can stop one child (tests/seasons/fork_run.py).
 *
 * RECOMP_RESEED=<days>:<seed>: the same new random state at the same human turn, with no fork. A child with seed S
 * plays the same game as a run with RECOMP_RESEED=<days>:S.
 *
 * Not on Windows (no fork). SDL runs with the dummy video driver in a test run and has no thread there; the
 * settings of the test runs turn the sound off (soak_run.py), so no audio thread is lost in the fork. */
#include "win.h"
#include "fork_plan.h"

#include <SDL.h>
#include <stdlib.h>

#define RND_PTR 0xde1f60u          /* utils_random 0x90cfc0: the pointer into the pool */
#define RND_OFF 0xde1f5cu          /* the offset added to each word */
#define CRT_SEED 0xad6c30u         /* the seed of rand() 0x946a04 and srand() 0x9469fa */
#define GAME_DATE 0xae2c90u        /* s16 day of the year, s16 year */

static int game_day(void)
{
    int day = (int16_t)rd16(g_mem, GAME_DATE), year = (int16_t)rd16(g_mem, GAME_DATE + 2);
    return year * 366 + day;       /* as testrun.c */
}

static void reseed(uint32_t seed)
{
    uint32_t ptr, off, crt;
    fork_seed_state(seed, &ptr, &off, &crt);
    wr32(g_mem, RND_PTR, ptr);
    wr32(g_mem, RND_OFF, off);
    wr32(g_mem, CRT_SEED, crt);
}

#ifdef _WIN32
void fork_turn(void)
{
    static int said;
    if (!said && getenv("RECOMP_FORK")) fprintf(stderr, "recomp: fork: RECOMP_FORK needs fork(), not on Windows\n");
    said = 1;
}
#else
#include <errno.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

static int state = -1;             /* -1: not read, 0: off or done, 1: waiting for the day */
static int first_day = -1;
static ForkPlan plan;
static int reseed_days = -1;
static uint32_t reseed_seed;
static pid_t parent_pid;           /* in a child: the parent, else 0 */

static void end_program(int code)
{
    fflush(NULL);
    if (rt_on_fatal) rt_on_fatal();
    SDL_Quit();
    exit(code);
}

/* The child's side: its own folder, files, user folder and random state. */
static void become_child(int k, const char *root, const char *dir)
{
    char child[1100];
    snprintf(child, sizeof child, "%s/c%d", dir, k);
    if (fork_copy_tree(root, child, dir)) {
        fprintf(stderr, "recomp: fork: child %d cannot copy %s to %s (%s)\n", k, root, child, strerror(errno));
        _exit(2);
    }
    int failed = 0, moved = fork_reopen_files(root, child, &failed);
    char user[1100];
    if (fork_map_path(root, child, win_user_dir, user, sizeof user))
        snprintf(win_user_dir, sizeof win_user_dir, "%s", user);
    /* Variables read later (getenv) see the child's paths. */
    int n = 0;
    while (environ[n]) n++;
    char **moves = calloc((size_t)n + 1, sizeof *moves);
    int m = 0;
    for (int i = 0; i < n; i++) {
        const char *eq = strchr(environ[i], '=');
        char to[1100];
        if (eq && fork_map_path(root, child, eq + 1, to, sizeof to)) {
            size_t len = (size_t)(eq - environ[i]);
            moves[m] = malloc(len + 1 + strlen(to) + 1);
            snprintf(moves[m], len + 2 + strlen(to), "%.*s=%s", (int)len, environ[i], to);
            m++;
        }
    }
    for (int i = 0; i < m; i++) {
        char *eq = strchr(moves[i], '=');
        *eq = 0;
        setenv(moves[i], eq + 1, 1);
        free(moves[i]);
    }
    free(moves);
    uint32_t seed = fork_child_seed(&plan, k);
    if (!plan.keep) reseed(seed);
    char pidfile[1200];
    snprintf(pidfile, sizeof pidfile, "%s/pid", child);
    FILE *f = fopen(pidfile, "w");
    if (f) { fprintf(f, "%d\n", (int)getpid()); fclose(f); }
    fprintf(stderr, "recomp: fork: child %d of %d, seed %s%u, folder %s, %d files opened again, %d shared\n", k,
            plan.children, plan.keep ? "kept, " : "", plan.keep ? 0u : seed, child, moved, failed);
}

static double now_s(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + t.tv_nsec / 1e9;
}

static void do_fork(void)
{
    char root[1024], dir[1100];
    const char *r = getenv("RECOMP_FORK_ROOT");
    if (r && *r) snprintf(root, sizeof root, "%s", r);
    else {
        snprintf(root, sizeof root, "%s", win_user_dir);
        char *slash = strrchr(root, '/');
        if (slash && slash != root) *slash = 0;
    }
    const char *d = getenv("RECOMP_FORK_DIR");
    if (d && *d) snprintf(dir, sizeof dir, "%s", d);
    else snprintf(dir, sizeof dir, "%s/fork", root);
    if (mkdir(dir, 0755) && errno != EEXIST) {
        fprintf(stderr, "recomp: fork: cannot create %s (%s)\n", dir, strerror(errno));
        end_program(1);
    }
    fprintf(stderr, "recomp: fork: %d children at game day %d/%d, folder %s\n", plan.children,
            (int16_t)rd16(g_mem, GAME_DATE), (int16_t)rd16(g_mem, GAME_DATE + 2), dir);
    fflush(NULL);                  /* no buffered line goes out twice */
    pid_t pids[FORK_MAX_CHILDREN];
    double start = now_s();
    pid_t me = getpid();
    for (int k = 1; k <= plan.children; k++) {
        pid_t p = fork();
        if (p == 0) {
            parent_pid = me;
            become_child(k, root, dir);
            return;                /* the child plays on */
        }
        if (p < 0) {
            fprintf(stderr, "recomp: fork: fork of child %d failed (%s)\n", k, strerror(errno));
            pids[k - 1] = 0;
            continue;
        }
        pids[k - 1] = p;
    }
    /* The parent: wait for every child. */
    int status[FORK_MAX_CHILDREN];
    double took[FORK_MAX_CHILDREN];
    int left = 0;
    for (int k = 0; k < plan.children; k++) {
        status[k] = -1;
        took[k] = 0;
        if (pids[k]) left++;
    }
    while (left > 0) {
        int st;
        pid_t p = waitpid(-1, &st, 0);
        if (p < 0) {
            if (errno == EINTR) continue;
            break;
        }
        for (int k = 0; k < plan.children; k++)
            if (pids[k] == p) {
                status[k] = st;
                took[k] = now_s() - start;
                left--;
            }
    }
    char tsv[1200];
    snprintf(tsv, sizeof tsv, "%s/fork.tsv", dir);
    FILE *f = fopen(tsv, "w");
    int bad = 0;
    if (f) fprintf(f, "child\tseed\tpid\tresult\tseconds\n");
    for (int k = 0; k < plan.children; k++) {
        char result[40];
        int st = status[k];
        if (!pids[k]) snprintf(result, sizeof result, "no fork");
        else if (st < 0) snprintf(result, sizeof result, "lost");
        else if (WIFEXITED(st)) snprintf(result, sizeof result, "code %d", WEXITSTATUS(st));
        else if (WIFSIGNALED(st)) snprintf(result, sizeof result, "signal %d", WTERMSIG(st));
        else snprintf(result, sizeof result, "status %d", st);
        if (strcmp(result, "code 0")) bad = 1;
        char seed[16];
        if (plan.keep) snprintf(seed, sizeof seed, "keep");
        else snprintf(seed, sizeof seed, "%u", fork_child_seed(&plan, k + 1));
        if (f) fprintf(f, "%d\t%s\t%d\t%s\t%.1f\n", k + 1, seed, (int)pids[k], result, took[k]);
        fprintf(stderr, "recomp: fork: child %d (pid %d) %s after %.1f s\n", k + 1, (int)pids[k], result, took[k]);
    }
    if (f) fclose(f);
    end_program(bad);
}

/* At each human turn, before the save of RECOMP_SAVE_AFTER_DAYS (testrun.c). */
void fork_turn(void)
{
    if (parent_pid && getppid() != parent_pid) {
        fprintf(stderr, "recomp: fork: the parent has gone, this child ends\n");
        end_program(3);
    }
    if (state == 0) return;
    if (state < 0) {
        state = 0;
        const char *v = getenv("RECOMP_FORK");
        if (v && *v) {
            if (!fork_parse(v, &plan)) {
                fprintf(stderr, "recomp: fork: RECOMP_FORK=%s is not <days>:<children>[:<seed>[:<step>]]\n", v);
                end_program(2);
            }
            state = 1;
        }
        const char *s = getenv("RECOMP_RESEED");
        if (s && *s) {
            ForkPlan p;
            char spec[100];
            snprintf(spec, sizeof spec, "%s", s);
            char *colon = strchr(spec, ':');
            /* "<days>:<seed>" is parsed as one child of that seed. */
            if (colon) {
                char again[120];
                snprintf(again, sizeof again, "%.*s:1:%s", (int)(colon - spec), spec, colon + 1);
                if (fork_parse(again, &p) && !p.keep) {
                    reseed_days = p.days;
                    reseed_seed = p.seed;
                    state = 1;
                }
            }
            if (reseed_days < 0) {
                fprintf(stderr, "recomp: fork: RECOMP_RESEED=%s is not <days>:<seed>\n", s);
                end_program(2);
            }
        }
        if (!state) return;
    }
    int today = game_day();
    if (first_day < 0) first_day = today;
    if (reseed_days >= 0 && today - first_day >= reseed_days) {
        reseed(reseed_seed);
        fprintf(stderr, "recomp: fork: reseed %u at game day %d/%d\n", reseed_seed, (int16_t)rd16(g_mem, GAME_DATE),
                (int16_t)rd16(g_mem, GAME_DATE + 2));
        reseed_days = -1;
    }
    if (plan.children && today - first_day >= plan.days) {
        state = 0;
        do_fork();                 /* the parent ends in it; a child returns and plays on */
        return;
    }
    if (reseed_days < 0 && !plan.children) state = 0;
}
#endif
