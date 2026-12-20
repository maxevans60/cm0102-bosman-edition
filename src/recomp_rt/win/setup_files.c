#include "setup_files.h"
#include "host.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PATHS 2400

typedef struct { char *rel; uint64_t hash, size; } Record;
typedef struct { Record *r; int count, room; } List;

static int add(List *l, const char *rel, uint64_t hash, uint64_t size)
{
    if (l->count == l->room) {
        int room = l->room ? 2 * l->room : 1024;
        Record *r = realloc(l->r, (size_t)room * sizeof *r);
        if (!r) return 0;
        l->r = r;
        l->room = room;
    }
    char *copy = malloc(strlen(rel) + 1);
    if (!copy) return 0;
    strcpy(copy, rel);
    l->r[l->count++] = (Record){copy, hash, size};
    return 1;
}

static void list_free(List *l)
{
    for (int i = 0; i < l->count; i++) free(l->r[i].rel);
    free(l->r);
}

/* Windows file names ignore case. */
static int same_name(const char *a, const char *b, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        unsigned char x = (unsigned char)a[i], y = (unsigned char)b[i];
        if (x >= 'A' && x <= 'Z') x += 32;
        if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return 0;
        if (!x) break;
    }
    return 1;
}

/* FNV-1a of the bytes of a file and its size: enough to know a file that nobody changed. 0 when unreadable. */
static int file_hash(const char *path, uint64_t *hash, uint64_t *size)
{
    FILE *f = host_fopen(path, "rb");
    if (!f) return 0;
    uint64_t h = 1469598103934665603ull, n = 0;
    static unsigned char b[65536];
    size_t got;
    while ((got = fread(b, 1, sizeof b, f)) > 0) {
        for (size_t i = 0; i < got; i++) h = (h ^ b[i]) * 1099511628211ull;
        n += got;
    }
    int ok = !ferror(f);
    fclose(f);
    *hash = h;
    *size = n;
    return ok;
}

static void list_read(const char *install, List *l)
{
    char path[PATHS], line[PATHS];
    snprintf(path, sizeof path, "%s/" SETUP_LIST, install);
    FILE *f = host_fopen(path, "rb");
    while (f && fgets(line, sizeof line, f)) {
        unsigned long long hash, size;
        int at = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (sscanf(line, "%llx\t%llu\t%n", &hash, &size, &at) == 2 && at && line[at]) add(l, line + at, hash, size);
    }
    if (f) fclose(f);
}

static int list_write(const char *install, const List *l)
{
    char path[PATHS], part[PATHS];
    snprintf(path, sizeof path, "%s/" SETUP_LIST, install);
    snprintf(part, sizeof part, "%s.part", path);
    FILE *f = host_fopen(part, "wb");
    if (!f) return 0;
    fputs("The files that the setup of CM 01/02: Bosman Edition wrote. Keep this file here.\n", f);
    for (int i = 0; i < l->count; i++)
        fprintf(f, "%llx\t%llu\t%s\n", (unsigned long long)l->r[i].hash, (unsigned long long)l->r[i].size, l->r[i].rel);
    int ok = !ferror(f);
    if (fclose(f) || !ok) return 0;
    return !host_replace(part, path);
}

static const Record *find(const List *l, const char *rel)
{
    for (int i = 0; i < l->count; i++)
        if (same_name(l->r[i].rel, rel, strlen(rel) + 1)) return &l->r[i];
    return NULL;
}

static int folder_listed(const List *l, const char *rel)
{
    size_t n = strlen(rel);
    for (int i = 0; i < l->count; i++)
        if (same_name(l->r[i].rel, rel, n) && l->r[i].rel[n] == '/') return 1;
    return 0;
}

/* 1 when the file at path is the file that the last setup wrote at rel. */
static int unchanged(const List *l, const char *rel, const char *path)
{
    const Record *r = find(l, rel);
    uint64_t hash, size;
    return r && file_hash(path, &hash, &size) && hash == r->hash && size == r->size;
}

/* The names in a folder, read before anything moves. */
static char **names_of(const char *dir, int *count)
{
    char **names = NULL;
    int n = 0;
    HostDir *d = host_opendir(dir);
    const char *name;
    while (d && (name = host_readdir(d))) {
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        char **more = realloc(names, (size_t)(n + 1) * sizeof *names);
        char *copy = more ? malloc(strlen(name) + 1) : NULL;
        if (more) names = more;
        if (!copy) break;
        strcpy(copy, name);
        names[n++] = copy;
    }
    if (d) host_closedir(d);
    *count = n;
    return names;
}

static void names_free(char **names, int n)
{
    for (int i = 0; i < n; i++) free(names[i]);
    free(names);
}

static int join(char *out, const char *a, const char *b)
{
    return snprintf(out, PATHS, *a ? "%s/%s" : "%s%s", a, b) < PATHS;
}

/* Adds every file below root/rel to l. */
static int scan(const char *root, const char *rel, List *l)
{
    char dir[PATHS];
    int n, ok = 1;
    if (!join(dir, root, rel)) return 0;
    char **names = names_of(dir, &n);
    for (int i = 0; i < n && ok; i++) {
        char below[PATHS], path[PATHS];
        HostStat st;
        if (!join(below, rel, names[i]) || !join(path, root, below) || host_stat(path, &st)) continue;
        uint64_t hash, size;
        if (st.is_dir) ok = scan(root, below, l);
        else if (file_hash(path, &hash, &size)) ok = add(l, below, hash, size);
        else ok = 0;
    }
    names_free(names, n);
    return ok;
}

static int same_file(const char *a, const char *b)
{
    uint64_t ha, sa, hb, sb;
    return file_hash(a, &ha, &sa) && file_hash(b, &hb, &sb) && ha == hb && sa == sb;
}

static int season_zip(const char *rel)
{
    size_t n = strlen(rel);
    return n > 12 && same_name(rel, "Seasons/", 8) && same_name(rel + n - 4, ".zip", 5);
}

/* The old files below stage/rel, into game. */
static void merge(const char *stage, const char *game, const char *rel, const List *old, int keep_zips, List *now)
{
    char dir[PATHS];
    int n;
    if (!join(dir, stage, rel)) return;
    char **names = names_of(dir, &n);
    for (int i = 0; i < n; i++) {
        char below[PATHS], from[PATHS], to[PATHS];
        HostStat st, there;
        if (!join(below, rel, names[i]) || !join(from, stage, below) || !join(to, game, below) || host_stat(from, &st))
            continue;
        int exists = !host_stat(to, &there);
        if (st.is_dir) {
            /* A folder of the player's own moves whole, also when it is a link to another place. */
            if (!exists && !folder_listed(old, below) && !(keep_zips && same_name(below, "Seasons", 8))) {
                host_rename_new(from, to);
                continue;
            }
            if (!exists) host_mkdir(to);
            merge(stage, game, below, old, keep_zips, now);
            host_rmdir(from);           /* only when empty */
            if (!exists) host_rmdir(to);
        } else if (exists) {
            if (!there.is_dir && (same_file(from, to) || unchanged(old, below, from))) host_unlink(from);
        } else if (keep_zips && season_zip(below)) {
            const Record *r = find(old, below);
            if (!host_rename_new(from, to) && r) add(now, below, r->hash, r->size);
        } else if (unchanged(old, below, from)) {
            host_unlink(from);          /* a file that this release does not ship */
        } else {
            host_rename_new(from, to);
        }
    }
    names_free(names, n);
}

int setup_merge(const char *install, const char *kept, int keep_zips)
{
    char stage[PATHS], game[PATHS];
    HostStat st;
    if (!join(stage, install, SETUP_STAGE) || !join(game, install, "game")) return 1;
    List old = {0}, now = {0};
    list_read(install, &old);
    /* Before the merge: game holds only the files of this setup. */
    int ok = scan(game, "", &now) && now.count > 0;
    if (ok && !host_stat(stage, &st)) {
        merge(stage, game, "", &old, keep_zips, &now);
        if (host_rmdir(stage)) {
            int done = 0;
            for (int i = 1; i < 100 && !done; i++) {
                char to[PATHS], name[300];
                if (i == 1) snprintf(name, sizeof name, "%s", kept);
                else snprintf(name, sizeof name, "%s (%d)", kept, i);
                if (join(to, install, name) && host_stat(to, &st)) done = !host_rename_new(stage, to);
            }
            ok = done;
        }
    }
    if (ok) ok = list_write(install, &now);
    list_free(&old);
    list_free(&now);
    return !ok;
}

/* Removes the empty folders below dir, and dir when it is empty then. */
static void prune(const char *dir)
{
    int n;
    char **names = names_of(dir, &n);
    for (int i = 0; i < n; i++) {
        char path[PATHS];
        HostStat st;
        if (join(path, dir, names[i]) && !host_stat(path, &st) && st.is_dir) prune(path);
    }
    names_free(names, n);
    host_rmdir(dir);
}

int setup_remove(const char *install)
{
    char game[PATHS], path[PATHS];
    HostStat st;
    if (!join(game, install, "game")) return 1;
    List old = {0}, none = {0};
    list_read(install, &old);
    for (int i = 0; i < old.count; i++)
        if (join(path, game, old.r[i].rel) && unchanged(&old, old.r[i].rel, path)) host_unlink(path);
    prune(game);
    int ok = 1;
    if (join(path, install, SETUP_LIST)) {
        /* With files of the player's left, the list stays and says that the folder is ours: a new install may go here. */
        if (!host_stat(game, &st)) ok = list_write(install, &none);
        else host_unlink(path);
    }
    list_free(&old);
    return !ok;
}
