#include "setup_files.h"
#include "host.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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

static void list_read(const char *install, const char *file, List *l)
{
    char path[PATHS], line[PATHS];
    snprintf(path, sizeof path, "%s/%s", install, file);
    FILE *f = host_fopen(path, "rb");
    while (f && fgets(line, sizeof line, f)) {
        unsigned long long hash, size;
        int at = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (sscanf(line, "%llx\t%llu\t%n", &hash, &size, &at) == 2 && at && line[at]) add(l, line + at, hash, size);
    }
    if (f) fclose(f);
}

static int list_write(const char *install, const char *file, const List *l)
{
    char path[PATHS], part[PATHS];
    snprintf(path, sizeof path, "%s/%s", install, file);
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
    uint64_t hash, size;
    if (!find(l, rel) || !file_hash(path, &hash, &size)) return 0;
    for (int i = 0; i < l->count; i++)
        if (l->r[i].hash == hash && l->r[i].size == size && same_name(l->r[i].rel, rel, strlen(rel) + 1)) return 1;
    return 0;
}

/* The names in a folder, read before anything moves. */
static char **names_of(const char *dir, int *count)
{
    char **names = NULL;
    int n = 0;
    HostDir *d = host_opendir(dir);
    const char *name;
    if (!d) {
        *count = -1;
        return NULL;
    }
    while ((name = host_readdir(d))) {
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        char **more = realloc(names, (size_t)(n + 1) * sizeof *names);
        char *copy = more ? malloc(strlen(name) + 1) : NULL;
        if (more) names = more;
        if (!copy) break;
        strcpy(copy, name);
        names[n++] = copy;
    }
    host_closedir(d);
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
    ok = n >= 0;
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

/* The old files below stage/rel, into game. Returns how many could not move there. */
static int merge(const char *stage, const char *game, const char *rel, const List *old, int keep_zips)
{
    char dir[PATHS];
    int n, failed = 0;
    if (!join(dir, stage, rel)) return 1;
    char **names = names_of(dir, &n);
    if (n < 0) return 1;
    for (int i = 0; i < n; i++) {
        char below[PATHS], from[PATHS], to[PATHS];
        HostStat st, there;
        if (!join(below, rel, names[i]) || !join(from, stage, below) || !join(to, game, below) || host_stat(from, &st)) {
            failed++;
            continue;
        }
        int exists = !host_stat(to, &there);
        if (st.is_dir && exists && !there.is_dir) continue;     /* the new game has a file there: it is kept */
        if (st.is_dir) {
            /* A folder of the player's own moves whole, also when it is a link to another place. */
            if (!exists && !folder_listed(old, below) && !(keep_zips && same_name(below, "Seasons", 8))) {
                failed += host_rename_new(from, to) != 0;
                continue;
            }
            if (!exists) host_mkdir(to);
            failed += merge(stage, game, below, old, keep_zips);
            host_rmdir(from);           /* only when empty */
            if (!exists) host_rmdir(to);
        } else if (exists) {
            if (!there.is_dir && (same_file(from, to) || unchanged(old, below, from))) host_unlink(from);
        } else if (!(keep_zips && season_zip(below)) && unchanged(old, below, from)) {
            host_unlink(from);          /* a file that this release does not ship */
        } else {
            failed += host_rename_new(from, to) != 0;
        }
    }
    names_free(names, n);
    return failed;
}

/* The note that the game tells the player: a folder of files, and "stopped" when the setup could not finish. */
static void note_write(const char *install, const char *folder, int stopped)
{
    char note[PATHS];
    if (!join(note, install, SETUP_NOTE)) return;
    FILE *f = host_fopen(note, "wb");
    if (!f) return;
    fprintf(f, "%s\n%lld\n%s", folder, (long long)time(NULL), stopped ? "stopped\n" : "");  /* the time: a new note is a new text */
    fclose(f);
}

/* A note of a stopped setup no longer holds once the files are all in place. */
static void note_end_stopped(const char *install)
{
    char note[PATHS], text[PATHS + 100];
    if (!join(note, install, SETUP_NOTE)) return;
    FILE *f = host_fopen(note, "rb");
    if (!f) return;
    size_t n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n] = 0;
    if (strstr(text, "\nstopped")) host_unlink(note);
}

/* The stage folder, under the name of a kept folder, and the note that names it. */
static int keep_stage(const char *install, const char *stage, const char *kept)
{
    for (int i = 1; i < 100; i++) {
        char to[PATHS], name[300];
        HostStat st;
        if (i == 1) snprintf(name, sizeof name, "%s", kept);
        else snprintf(name, sizeof name, "%s (%d)", kept, i);
        if (!join(to, install, name) || !host_stat(to, &st)) continue;
        if (host_rename_new(stage, to)) return 0;
        note_write(install, to, 0);
        return 1;
    }
    return 0;
}

int setup_merge(const char *install, const char *kept, int keep_zips, int resume)
{
    char stage[PATHS], game[PATHS], path[PATHS];
    HostStat st;
    if (!join(stage, install, SETUP_STAGE) || !join(game, install, "game")) return 1;
    List old = {0}, now = {0};
    list_read(install, SETUP_LIST, &old);
    int ok = 1;
    if (resume) {
        list_read(install, SETUP_LIST ".new", &now);
    } else {
        /* Before the first move, game holds only the files of this setup. */
        ok = scan(game, "", &now) && now.count > 0 && list_write(install, SETUP_LIST ".new", &now);
    }
    int listed = now.count > 0;
    if (ok && !host_stat(stage, &st)) {
        note_end_stopped(install);
        ok = !merge(stage, game, "", &old, keep_zips);
        if (!ok) note_write(install, stage, 1);
        /* What is left in the stage differs from the new files: it gets a folder of its own. */
        if (ok && host_rmdir(stage)) ok = keep_stage(install, stage, kept);
    }
    if (ok && listed) {
        /* Season zips of an earlier setup that stay in game are still the setup's: the uninstaller takes them. */
        for (int i = 0; i < old.count; i++)
            if (season_zip(old.r[i].rel) && !find(&now, old.r[i].rel) && join(path, game, old.r[i].rel) &&
                unchanged(&old, old.r[i].rel, path))
                add(&now, old.r[i].rel, old.r[i].hash, old.r[i].size);
        ok = list_write(install, SETUP_LIST, &now);
        if (ok && join(path, install, SETUP_LIST ".new")) host_unlink(path);
    }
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
    char game[PATHS], path[PATHS], aside[PATHS];
    HostStat st;
    if (!join(game, install, "game") || !join(aside, install, "Seasons kept by setup")) return 1;
    List old = {0}, none = {0};
    list_read(install, SETUP_LIST, &old);
    list_read(install, SETUP_LIST ".new", &old);        /* a merge that stopped */
    for (int i = 0; i < old.count; i++) {
        const char *rel = old.r[i].rel;
        if (join(path, game, rel) && unchanged(&old, rel, path)) host_unlink(path);
        if (season_zip(rel) && join(path, aside, rel + 8) && unchanged(&old, rel, path)) host_unlink(path);
    }
    prune(game);
    host_rmdir(aside);
    if (join(path, install, SETUP_NOTE)) host_unlink(path);
    if (join(path, install, SETUP_LIST ".new")) host_unlink(path);
    int ok = 1;
    if (join(path, install, SETUP_LIST)) {
        /* With files of the player's left, the list stays and says that the folder is ours: a new install may go here. */
        if (!host_stat(game, &st)) ok = list_write(install, SETUP_LIST, &none);
        else host_unlink(path);
    }
    list_free(&old);
    return !ok;
}
