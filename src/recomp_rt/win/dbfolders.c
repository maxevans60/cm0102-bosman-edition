/* Custom data set folders (dbfolders.h). */
#include "dbfolders.h"
#include "../host.h"
#include "turkish_text.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static const char *const data_files[] = {
    "city.dat", "club.dat", "club_comp.dat", "club_comp_history.dat", "colour.dat", "common_names.dat",
    "continent.dat", "first_names.dat", "index.dat", "nat_club.dat", "nation.dat", "nation_comp.dat",
    "nation_comp_history.dat", "officials.dat", "second_names.dat", "stadium.dat", "staff.dat",
    "staff_comp.dat", "staff_comp_history.dat", "staff_history.dat"};
enum { FILE_COUNT = sizeof data_files / sizeof *data_files };

int dbfolders_valid(const char *dir)
{
    int seen[FILE_COUNT] = {0}, count = 0;
    HostDir *d = host_opendir(dir);
    if (!d) return 0;
    const char *e;
    while ((e = host_readdir(d))) {
        for (int i = 0; i < FILE_COUNT; i++) {
            if (!seen[i] && !strcasecmp(e, data_files[i])) {
                seen[i] = 1;
                count++;
                break;
            }
        }
    }
    host_closedir(d);
    return count == FILE_COUNT;
}

/* How many data files of the list dir holds. */
static int file_count(const char *dir)
{
    int seen[FILE_COUNT] = {0}, count = 0;
    HostDir *d = host_opendir(dir);
    if (!d) return 0;
    const char *e;
    while ((e = host_readdir(d)))
        for (int i = 0; i < FILE_COUNT; i++)
            if (!seen[i] && !strcasecmp(e, data_files[i])) { seen[i] = 1; count++; break; }
    host_closedir(d);
    return count;
}

/* The folder that holds the data files: dir, else the folder below it, down to DEPTH levels (a zip often
 * unpacks to Name/Name/ or Name/Data/). A folder called Data wins, else the first name. */
enum { DEPTH = 2 };
static int find_inner(const char *dir, int depth, char *out, size_t room)
{
    if (dbfolders_valid(dir)) return (size_t)snprintf(out, room, "%s", dir) < room;
    if (depth >= DEPTH) return 0;
    HostDir *d = host_opendir(dir);
    if (!d) return 0;
    char best[DBFOLDER_NAME] = "";
    const char *e;
    while ((e = host_readdir(d))) {
        if (e[0] == '.' || !strcasecmp(e, "__MACOSX") || strlen(e) >= DBFOLDER_NAME) continue;
        char sub[2400], tmp[2400];
        snprintf(sub, sizeof sub, "%s/%s", dir, e);
        HostStat st;
        if (host_stat(sub, &st) != 0 || !st.is_dir || !find_inner(sub, depth + 1, tmp, sizeof tmp)) continue;
        int better = !best[0] || (!strcasecmp(e, "data") && strcasecmp(best, "data")) ||
                     (!!strcasecmp(e, "data") == !!strcasecmp(best, "data") && strcmp(e, best) < 0);
        if (better) snprintf(best, sizeof best, "%s", e);
    }
    host_closedir(d);
    if (!best[0]) return 0;
    char sub[2400];
    snprintf(sub, sizeof sub, "%s/%s", dir, best);
    return find_inner(sub, depth + 1, out, room);
}

int dbfolders_find(const char *dir, char *out, size_t room) { return find_inner(dir, 0, out, room); }

int dbfolders_problem(const char *save_dir, char *out, size_t room)
{
    char dbs[2048];
    snprintf(dbs, sizeof dbs, "%s/Databases", save_dir);
    HostDir *d = host_opendir(dbs);
    if (!d) return 0;
    const char *e;
    char bad[DBFOLDER_NAME] = "";
    int bad_count = 0, bad_files = -1;
    while ((e = host_readdir(d))) {
        if (e[0] == '.' || strlen(e) >= DBFOLDER_NAME) continue;
        char path[2400], inner[2400];
        snprintf(path, sizeof path, "%s/%s", dbs, e);
        HostStat st;
        if (host_stat(path, &st) != 0 || !st.is_dir || dbfolders_find(path, inner, sizeof inner)) continue;
        int n = file_count(path);
        if (n > bad_files || (n == bad_files && strcmp(e, bad) < 0)) { bad_files = n; snprintf(bad, sizeof bad, "%s", e); }
        bad_count++;
    }
    host_closedir(d);
    if (!bad_count) return 0;
    char label[DBFOLDER_NAME], path[2400];
    dbfolders_label(bad, label, sizeof label);
    snprintf(path, sizeof path, "%s/%s", dbs, bad);
    if (bad_files <= 0)
        snprintf(out, room, "%s holds no database files (.dat).", label);
    else
        snprintf(out, room, "%s holds %d of the %d database files.", label, bad_files, FILE_COUNT);
    return bad_count;
}

static const char *const months[] = {"january", "february", "march", "april", "may", "june", "july",
                                     "august", "september", "october", "november", "december"};

/* The month of the word p (len bytes), or 0. */
static int month_word(const char *p, size_t len)
{
    if (len == 6 && !strncasecmp(p, "spring", 6)) return 4;
    if (len == 6 && !strncasecmp(p, "autumn", 6)) return 10;
    if (len == 4 && !strncasecmp(p, "sept", 4)) return 9;
    for (int i = 0; i < 12; i++)
        if ((len == 3 || len == strlen(months[i])) && !strncasecmp(p, months[i], len)) return i + 1;
    return 0;
}

int dbfolders_date(const char *name, int *year, int *month)
{
    int y = 0, m = 0;
    const char *p = name;
    while (*p) {
        if (!isalnum((unsigned char)*p)) { p++; continue; }
        const char *w = p;
        while (isalnum((unsigned char)*p)) p++;
        size_t len = (size_t)(p - w);
        if (len == 4 && isdigit((unsigned char)w[0]) && isdigit((unsigned char)w[1]) &&
            isdigit((unsigned char)w[2]) && isdigit((unsigned char)w[3])) {
            if (!y) y = atoi(w);
        } else if (!m) {
            m = month_word(w, len);
        }
    }
    if (!y || !m) return 0;
    *year = y;
    *month = m;
    return 1;
}

int dbfolders_season(const char *name, char *out, size_t room)
{
    int y, m;
    if (!dbfolders_date(name, &y, &m)) return 0;
    int start = m >= 7 ? y : y - 1;
    snprintf(out, room, "%04d/%02d", start, (start + 1) % 100);
    return 1;
}

static int by_name(const void *a, const void *b)
{
    int c = strcasecmp((const char *)a, (const char *)b);
    return c ? c : strcmp((const char *)a, (const char *)b);
}

/* The order of dbfolders_sort. */
static int by_date(const void *a, const void *b)
{
    int ya, ma, yb, mb;
    int da = dbfolders_date((const char *)a, &ya, &ma), db = dbfolders_date((const char *)b, &yb, &mb);
    if (da != db) return db - da;
    if (da && ya * 12 + ma != yb * 12 + mb) return ya * 12 + ma < yb * 12 + mb ? -1 : 1;
    return by_name(a, b);
}

void dbfolders_sort(char names[][DBFOLDER_NAME], int n)
{
    qsort(names, (size_t)n, DBFOLDER_NAME, by_date);
}

int dbfolders_list(const char *save_dir, char names[][DBFOLDER_NAME], int max)
{
    char dbs[2048], path[2400];
    snprintf(dbs, sizeof dbs, "%s/Databases", save_dir);
    HostDir *d = host_opendir(dbs);
    if (!d) return 0;
    int n = 0;
    const char *e;
    while ((e = host_readdir(d))) {
        if (e[0] == '.' || strlen(e) >= DBFOLDER_NAME) continue;
        snprintf(path, sizeof path, "%s/%s", dbs, e);
        HostStat st;
        char inner[2400];
        if (host_stat(path, &st) != 0 || !st.is_dir || !dbfolders_find(path, inner, sizeof inner)) continue;
        if (n < max) {
            snprintf(names[n++], DBFOLDER_NAME, "%s", e);
            continue;
        }
        /* The list is full: the folders that sort first stay, whatever order the disk gives. */
        int last = 0;
        for (int i = 1; i < n; i++)
            if (by_date(names[i], names[last]) > 0) last = i;
        if (n > 0 && by_date(e, names[last]) < 0) snprintf(names[last], DBFOLDER_NAME, "%s", e);
    }
    host_closedir(d);
    dbfolders_sort(names, n);
    return n;
}

int dbfolders_path(const char *save_dir, const char *name, char *out, size_t room)
{
    if (!name[0] || name[0] == '.' || strchr(name, '/') || strchr(name, '\\') || strlen(name) >= DBFOLDER_NAME)
        return 0;
    char path[2400];
    snprintf(path, sizeof path, "%s/Databases/%s", save_dir, name);
    HostStat st;
    char inner[2400];
    if (host_stat(path, &st) != 0 || !st.is_dir || !dbfolders_find(path, inner, sizeof inner)) return 0;
    if (strlen(inner) >= room) return 0;
    snprintf(out, room, "%s", inner);
    return 1;
}

/* The code point of code page 1252 byte 0x80 to 0x9f, in the order of the byte; 0 when none. */
static const unsigned short high[32] = {
    0x20ac, 0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017d, 0,
    0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0, 0x017e, 0x0178};

void dbfolders_label(const char *utf8, char *out, size_t room)
{
    size_t n = 0;
    const unsigned char *p = (const unsigned char *)utf8;
    while (*p && n + 1 < room) {
        unsigned cp;
        int len;
        if (*p < 0x80) { cp = *p; len = 1; }
        else if ((*p & 0xe0) == 0xc0) { cp = *p & 0x1f; len = 2; }
        else if ((*p & 0xf0) == 0xe0) { cp = *p & 0x0f; len = 3; }
        else if ((*p & 0xf8) == 0xf0) { cp = *p & 0x07; len = 4; }
        else { cp = 0xfffd; len = 1; }
        for (int i = 1; i < len; i++) {
            if ((p[i] & 0xc0) != 0x80) { cp = 0xfffd; len = i; break; }
            cp = cp << 6 | (p[i] & 0x3f);
        }
        p += len;
        int byte = '?';
        /* A Turkish game holds Ğ ğ İ ı Ş ş in their own byte slots, and 0xa4 is one of them, so the sign
         * for that byte (the currency sign) has none. */
        if (tr_session() && tr_byte(cp)) byte = tr_byte(cp);
        else if (cp >= 0x20 && cp < 0x7f) byte = (int)cp;
        else if (cp >= 0xa0 && cp <= 0xff) byte = tr_session() && tr_unicode((unsigned char)cp) ? '?' : (int)cp;
        else for (int i = 0; i < 32; i++) if (high[i] == cp && cp) byte = 0x80 + i;
        out[n++] = (char)byte;
    }
    out[n] = 0;
}

void dbfolders_button_text(const char *name, char *out, size_t room)
{
    char season[16];
    if (!dbfolders_season(name, season, sizeof season)) {
        dbfolders_label(name, out, room);
        return;
    }
    char both[DBFOLDER_NAME + 32], text[DBFOLDER_NAME + 32];
    snprintf(both, sizeof both, "%s (%s)", season, name);
    dbfolders_label(both, text, sizeof text);
    snprintf(out, room, "%s", strlen(text) < room ? text : season);
}

size_t dbfolders_label_room(unsigned screen_w)
{
    size_t room = 24u * screen_w / 800u;
    return room < 24 ? 24 : room > DBFOLDER_NAME ? DBFOLDER_NAME : room;
}
