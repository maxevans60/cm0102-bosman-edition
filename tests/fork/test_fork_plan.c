/* Fork branching (RECOMP_FORK, src/recomp_rt/win/fork.c): the parse, the seeds, the random state, the paths, the
 * copy of the folder and the new opens of fork_plan.c. */
#include "fork_plan.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static void put(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    fputs(text, f);
    fclose(f);
}

static int has(const char *path, const char *text)
{
    char buf[256] = "";
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    buf[n] = 0;
    fclose(f);
    return !strcmp(buf, text);
}

static void test_parse(void)
{
    ForkPlan p;
    CHECK(fork_parse("30:8", &p) && p.days == 30 && p.children == 8 && p.seed == 1 && p.step == 1 && !p.keep);
    CHECK(fork_parse("0:2:7", &p) && p.days == 0 && p.seed == 7 && p.step == 1);
    CHECK(fork_parse("5:2:7:0", &p) && p.step == 0 && fork_child_seed(&p, 1) == 7 && fork_child_seed(&p, 2) == 7);
    CHECK(fork_parse("5:3:10:5", &p) && fork_child_seed(&p, 3) == 20);
    CHECK(fork_parse("5:2:keep", &p) && p.keep);
    CHECK(!fork_parse("", &p));
    CHECK(!fork_parse("30", &p));
    CHECK(!fork_parse("30:0", &p));
    CHECK(!fork_parse("30:65", &p));
    CHECK(!fork_parse("-1:2", &p));
    CHECK(!fork_parse("30:2:x", &p));
    CHECK(!fork_parse("30:2:3:", &p));
    CHECK(!fork_parse("30:2:keepx", &p));
}

static void test_seed_state(void)
{
    uint32_t a[3], b[3], c[3];
    fork_seed_state(1, &a[0], &a[1], &a[2]);
    fork_seed_state(1, &b[0], &b[1], &b[2]);
    fork_seed_state(2, &c[0], &c[1], &c[2]);
    CHECK(!memcmp(a, b, sizeof a));
    CHECK(a[0] != c[0] || a[1] != c[1]);
    for (uint32_t s = 0; s < 100000; s++) {
        uint32_t ptr, off, crt;
        fork_seed_state(s, &ptr, &off, &crt);
        if (ptr < 0xaa2454u || ptr > 0xad4130u || (ptr - 0xaa2454u) % 4 || off > 0x7fffu) {
            CHECK(!"state outside the pool");
            break;
        }
    }
}

static void test_map(void)
{
    char out[256] = "x";
    CHECK(fork_map_path("/a/work", "/a/work/fork/c1", "/a/work/user/x.tmp", out, sizeof out) &&
          !strcmp(out, "/a/work/fork/c1/user/x.tmp"));
    CHECK(fork_map_path("/a/work/", "/b", "/a/work", out, sizeof out) && !strcmp(out, "/b"));
    CHECK(!fork_map_path("/a/work", "/b", "/a/workx/user", out, sizeof out));
    CHECK(!fork_map_path("/a/work", "/b", "/a/wor", out, sizeof out));
}

/* Regular files open before the test opens its own. A Linux container under an emulator (Rosetta on a Mac) holds
 * the emulator's own files open, which the child cannot open again (0 on a real Mac or Linux). The child may fail
 * on these only; the checks of the reads and writes below show that the test's own files moved. */
static int open_before(void)
{
    int n = 0;
    for (int fd = 0; fd < 1024; fd++) {
        struct stat sb;
        if (!fstat(fd, &sb) && S_ISREG(sb.st_mode)) n++;
    }
    return n;
}

static void test_copy_and_reopen(const char *tmp)
{
    int before = open_before();
    char root[512], p[700], q[700], child[600], fork_dir[600], outside[600];
    snprintf(root, sizeof root, "%s/root", tmp);
    snprintf(fork_dir, sizeof fork_dir, "%s/fork", root);
    snprintf(child, sizeof child, "%s/c1", fork_dir);
    snprintf(outside, sizeof outside, "%s/outside.txt", tmp);
    mkdir(root, 0755);
    snprintf(p, sizeof p, "%s/user", root);
    mkdir(p, 0755);
    snprintf(p, sizeof p, "%s/user/injury_history.tmp", root);
    put(p, "list");
    mkdir(fork_dir, 0755);
    snprintf(p, sizeof p, "%s/old.txt", fork_dir);
    put(p, "not copied");
    put(outside, "0123456789");

    /* stderr.txt below the root, open for writing with text in it. */
    snprintf(p, sizeof p, "%s/stderr.txt", root);
    int log = open(p, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    CHECK(write(log, "ab", 2) == 2);
    int in = open(outside, O_RDONLY);
    char two[3] = "";
    CHECK(read(in, two, 2) == 2);

    pid_t pid = fork();
    if (pid == 0) {
        int bad = 0, failed = 0;
        if (fork_copy_tree(root, child, fork_dir)) _exit(10);
        if (fork_reopen_files(root, child, &failed) < 2 || failed > before) _exit(11);
        if (write(log, "cd", 2) != 2) bad = 12;
        char got[3] = "";
        if (read(in, got, 2) != 2 || strcmp(got, "23")) bad = 13;
        if (read(in, got, 2) != 2 || strcmp(got, "45")) bad = 14;   /* moves the child's offset only */
        _exit(bad);
    }
    int st = 0;
    waitpid(pid, &st, 0);
    CHECK(WIFEXITED(st) && WEXITSTATUS(st) == 0);
    CHECK(read(in, two, 2) == 2 && !strcmp(two, "23"));      /* the parent's offset did not move */
    CHECK(write(log, "ef", 2) == 2);
    close(log);
    close(in);
    snprintf(p, sizeof p, "%s/stderr.txt", root);
    CHECK(has(p, "abef"));
    snprintf(q, sizeof q, "%s/stderr.txt", child);
    CHECK(has(q, "abcd"));
    snprintf(q, sizeof q, "%s/user/injury_history.tmp", child);
    CHECK(has(q, "list"));
    snprintf(q, sizeof q, "%s/fork", child);
    struct stat sb;
    CHECK(stat(q, &sb) != 0);                                  /* the fork folder is not copied into itself */
    CHECK(fork_copy_tree(root, child, fork_dir) != 0);        /* the child folder must be new */
}

int main(void)
{
    char tmp[] = "/tmp/fork_plan_test.XXXXXX";
    if (!mkdtemp(tmp)) return 1;
    test_parse();
    test_seed_state();
    test_map();
    test_copy_and_reopen(tmp);
    char cmd[600];
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", tmp);
    if (system(cmd)) fprintf(stderr, "cannot remove %s\n", tmp);
    if (fails) fprintf(stderr, "fork_plan: %d checks failed\n", fails);
    else printf("fork_plan: all checks passed\n");
    return fails != 0;
}
