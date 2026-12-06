/* Fork branching for test runs: parse, seeds, paths, the copy of the folder and the new opens (fork_plan.h). */
#include "fork_plan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int fork_parse(const char *spec, ForkPlan *plan)
{
    ForkPlan p = {0, 0, 0, 1, 1};
    if (!spec || !*spec) return 0;
    char *end;
    long days = strtol(spec, &end, 10);
    if (end == spec || *end != ':' || days < 0) return 0;
    const char *s = end + 1;
    long children = strtol(s, &end, 10);
    if (end == s || children < 1 || children > FORK_MAX_CHILDREN) return 0;
    p.days = (int)days;
    p.children = (int)children;
    if (*end == ':') {
        s = end + 1;
        if (!strcmp(s, "keep")) {
            p.keep = 1;
            end = (char *)s + 4;
        } else {
            unsigned long seed = strtoul(s, &end, 10);
            if (end == s) return 0;
            p.seed = (uint32_t)seed;
            if (*end == ':') {
                s = end + 1;
                unsigned long step = strtoul(s, &end, 10);
                if (end == s) return 0;
                p.step = (uint32_t)step;
            }
        }
    }
    if (*end) return 0;
    *plan = p;
    return 1;
}

uint32_t fork_child_seed(const ForkPlan *plan, int k)
{
    return plan->seed + (uint32_t)(k - 1) * plan->step;
}

/* The finaliser of MurmurHash3, as match_numbers.c uses it. */
static uint32_t mix(uint32_t h)
{
    h ^= h >> 16;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    return h ^ (h >> 16);
}

#define POOL 0xaa2454u             /* the first word of the pool of utils_random 0x90cfc0 */
#define POOL_WORDS 51000u          /* the last word is 0xad4130, the end compare at 0x90cfe0 */

void fork_seed_state(uint32_t seed, uint32_t *ptr, uint32_t *off, uint32_t *crt)
{
    uint32_t h = mix(seed * 0x9e3779b1u ^ 0x5bd1e995u);
    *ptr = POOL + 4u * (h % POOL_WORDS);
    *off = (h >> 8) & 0x7fffu;
    *crt = mix(h ^ 0x9e3779b9u);
}

int fork_map_path(const char *root, const char *child, const char *path, char *out, size_t room)
{
    size_t n = strlen(root);
    while (n > 1 && root[n - 1] == '/') n--;
    if (strncmp(path, root, n) || (path[n] != '/' && path[n] != 0)) return 0;
    int w = snprintf(out, room, "%s%s", child, path + n);
    return w >= 0 && (size_t)w < room;
}

#ifdef _WIN32
int fork_copy_tree(const char *from, const char *to, const char *skip) { (void)from; (void)to; (void)skip; return -1; }
int fork_reopen_files(const char *root, const char *child, int *failed) { (void)root; (void)child; *failed = 0; return 0; }
#else
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __APPLE__
#include <sys/clonefile.h>
#include <sys/param.h>
#endif

static int copy_file(const char *from, const char *to, mode_t mode)
{
#ifdef __APPLE__
    if (!clonefile(from, to, 0)) return 0;
#endif
    int in = open(from, O_RDONLY);
    if (in < 0) return -1;
    int out = open(to, O_WRONLY | O_CREAT | O_EXCL, mode & 0777);
    if (out < 0) { close(in); return -1; }
    char buf[1 << 16];
    ssize_t r;
    int bad = 0;
    while ((r = read(in, buf, sizeof buf)) > 0) {
        for (ssize_t done = 0; done < r;) {
            ssize_t w = write(out, buf + done, (size_t)(r - done));
            if (w <= 0) { bad = 1; break; }
            done += w;
        }
        if (bad) break;
    }
    if (r < 0) bad = 1;
    close(in);
    if (close(out)) bad = 1;
    return bad ? -1 : 0;
}

int fork_copy_tree(const char *from, const char *to, const char *skip)
{
    struct stat st;
    if (stat(from, &st) || !S_ISDIR(st.st_mode)) return -1;
    if (mkdir(to, st.st_mode & 0777)) return -1;
    DIR *d = opendir(from);
    if (!d) return -1;
    struct dirent *e;
    int bad = 0;
    while (!bad && (e = readdir(d)) != NULL) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char a[PATH_MAX], b[PATH_MAX];
        if (snprintf(a, sizeof a, "%s/%s", from, e->d_name) >= (int)sizeof a ||
            snprintf(b, sizeof b, "%s/%s", to, e->d_name) >= (int)sizeof b) { bad = 1; break; }
        if (skip && !strcmp(a, skip)) continue;
        if (lstat(a, &st)) { bad = 1; break; }
        if (S_ISDIR(st.st_mode)) {
            bad = fork_copy_tree(a, b, skip) != 0;
        } else if (S_ISREG(st.st_mode)) {
            bad = copy_file(a, b, st.st_mode) != 0;
        } else if (S_ISLNK(st.st_mode)) {
            char t[PATH_MAX];
            ssize_t n = readlink(a, t, sizeof t - 1);
            if (n < 0) { bad = 1; break; }
            t[n] = 0;
            bad = symlink(t, b) != 0;
        }                                   /* sockets and pipes (the link socket, host/link_pass.c) stay */
    }
    closedir(d);
    return bad ? -1 : 0;
}

/* The path of an open descriptor. */
static int fd_path(int fd, char *out, size_t room)
{
#ifdef __APPLE__
    char p[MAXPATHLEN];
    if (fcntl(fd, F_GETPATH, p) == -1) return 0;
    return snprintf(out, room, "%s", p) < (int)room;
#else
    char link[64];
    snprintf(link, sizeof link, "/proc/self/fd/%d", fd);
    ssize_t n = readlink(link, out, room - 1);
    if (n <= 0) return 0;
    out[n] = 0;
    return out[0] == '/';
#endif
}

int fork_reopen_files(const char *root, const char *child, int *failed)
{
    char real_root[PATH_MAX];
    if (!realpath(root, real_root)) snprintf(real_root, sizeof real_root, "%s", root);
    int count = 0, top = (int)sysconf(_SC_OPEN_MAX);
    if (top <= 0 || top > 65536) top = 65536;
    *failed = 0;
    for (int fd = 0; fd < top; fd++) {
        struct stat st;
        if (fstat(fd, &st) || !S_ISREG(st.st_mode)) continue;
        char path[PATH_MAX], target[PATH_MAX];
        if (!fd_path(fd, path, sizeof path)) { (*failed)++; continue; }
        if (!fork_map_path(real_root, child, path, target, sizeof target) &&
            !fork_map_path(root, child, path, target, sizeof target))
            snprintf(target, sizeof target, "%s", path);
        int fl = fcntl(fd, F_GETFL), fdfl = fcntl(fd, F_GETFD);
        off_t pos = lseek(fd, 0, SEEK_CUR);
        int nfd = open(target, fl & (O_ACCMODE | O_APPEND));
        if (nfd < 0) { (*failed)++; continue; }
        if ((pos > 0 && lseek(nfd, pos, SEEK_SET) != pos) || dup2(nfd, fd) < 0) {
            close(nfd);
            (*failed)++;
            continue;
        }
        close(nfd);
        if (fdfl >= 0) fcntl(fd, F_SETFD, fdfl);
        count++;
    }
    return count;
}
#endif
