/* The saved teams of issue 67 (saved_teams.c) as data and as the text of their file, without game memory, so that
 * tests/teams can test them. */
#ifndef RECOMP_SAVED_TEAMS_FILE_H
#define RECOMP_SAVED_TEAMS_FILE_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ST_SLOTS 20         /* the selection store holds 20 slots (research 2026-10-15, "Writing the selection") */
#define ST_ELEVEN 11
#define ST_MAX 64           /* saved teams in one game, all clubs */
#define ST_CLUB 6           /* saved teams of one club and team: the Save box lists them all */
#define ST_NAME 24          /* bytes of a name, with its end */

typedef struct {
    char name[ST_NAME];
    int32_t club;           /* the club id (club +0) */
    int32_t team;           /* 0 first team, 1 reserves */
    int32_t captain;        /* the captain's slot, -1 none */
    int32_t staff[ST_SLOTS];/* staff ids (staff +0), -1 empty */
} SavedTeam;

typedef struct {
    int n;
    SavedTeam t[ST_MAX];
} SavedTeams;

/* A name as the file and the drop-down take it: no tab, no line end, no control byte, no space at either end. An
 * empty result means no name. */
static inline void st_clean_name(const char *in, char *out)
{
    int k = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && k < ST_NAME - 1; p++)
        out[k++] = *p < 0x20 || *p == 0x7f ? ' ' : (char)*p;
    out[k] = 0;
    while (k > 0 && out[k - 1] == ' ') out[--k] = 0;
    int s = 0;
    while (out[s] == ' ') s++;
    if (s) memmove(out, out + s, strlen(out + s) + 1);
}

/* The index of the team of this name for club and team, or -1. Names compare without case. */
static inline int st_find(const SavedTeams *st, const char *name, int32_t club, int32_t team)
{
    for (int i = 0; i < st->n; i++) {
        const SavedTeam *t = &st->t[i];
        if (t->club != club || t->team != team) continue;
        const char *a = t->name, *b = name;
        while (*a && *b && (*a | 0x20) == (*b | 0x20)) a++, b++;
        if (!*a && !*b) return i;
    }
    return -1;
}

/* Puts t in: in place of the team of the same name of its club and team, else at the end. */
static inline int st_put(SavedTeams *st, const SavedTeam *t)
{
    if (!t->name[0]) return -1;
    int i = st_find(st, t->name, t->club, t->team);
    if (i < 0) {
        int k = 0;
        for (int j = 0; j < st->n; j++) k += st->t[j].club == t->club && st->t[j].team == t->team;
        if (k >= ST_CLUB || st->n >= ST_MAX) return -1;
        i = st->n++;
    }
    st->t[i] = *t;
    return i;
}

static inline void st_remove(SavedTeams *st, int i)
{
    if (i < 0 || i >= st->n) return;
    memmove(&st->t[i], &st->t[i + 1], sizeof st->t[0] * (size_t)(st->n - i - 1));
    st->n--;
    memset(&st->t[st->n], 0, sizeof st->t[0]);
}

/* The teams of club and team, by index into st, in file order; returns their count (at most max). */
static inline int st_of_club(const SavedTeams *st, int32_t club, int32_t team, int *out, int max)
{
    int k = 0;
    for (int i = 0; i < st->n && k < max; i++)
        if (st->t[i].club == club && st->t[i].team == team) out[k++] = i;
    return k;
}

/* The slot whose player a load makes captain: the saved captain's slot when the same player is in it after the load
 * (now: the staff ids of the 20 slots after the load), else -1 (the game's captain stays). */
static inline int st_captain_slot(const SavedTeam *t, const int32_t now[ST_SLOTS])
{
    int c = t->captain;
    if (c < 0 || c >= ST_SLOTS || t->staff[c] < 0) return -1;
    return now[c] == t->staff[c] ? c : -1;
}

static inline void st_write(FILE *f, const SavedTeams *st)
{
    fprintf(f, "# Bosman Edition saved teams (option saved_teams). One line a team: name, club id, team, captain slot,\n"
               "# then the staff ids of the 20 selection slots (-1 empty). The game writes this file at each save.\n");
    for (int i = 0; i < st->n; i++) {
        const SavedTeam *t = &st->t[i];
        fprintf(f, "team\t%s\t%d\t%d\t%d\t", t->name, (int)t->club, (int)t->team, (int)t->captain);
        for (int s = 0; s < ST_SLOTS; s++) fprintf(f, "%s%d", s ? " " : "", (int)t->staff[s]);
        fprintf(f, "\n");
    }
}

/* One line into t: 1 when it parses. */
static inline int st_parse_line(const char *line, SavedTeam *t)
{
    if (strncmp(line, "team\t", 5)) return 0;
    const char *p = line + 5, *tab = strchr(p, '\t');
    if (!tab || tab == p || tab - p >= ST_NAME) return 0;
    char name[ST_NAME];
    memcpy(name, p, (size_t)(tab - p));
    name[tab - p] = 0;
    memset(t, 0, sizeof *t);
    st_clean_name(name, t->name);
    if (!t->name[0]) return 0;
    p = tab + 1;
    long v[3 + ST_SLOTS];
    for (int k = 0; k < 3 + ST_SLOTS; k++) {
        char *end;
        v[k] = strtol(p, &end, 10);
        if (end == p) return 0;
        p = end;
        if (k < 3 + ST_SLOTS - 1) {
            if (*p != '\t' && *p != ' ') return 0;
            p++;
        }
    }
    while (*p == ' ' || *p == '\r' || *p == '\n') p++;
    if (*p) return 0;
    if (v[0] < 0 || v[1] < 0 || v[1] > 1 || v[2] < -1 || v[2] >= ST_SLOTS) return 0;
    t->club = (int32_t)v[0];
    t->team = (int32_t)v[1];
    t->captain = (int32_t)v[2];
    for (int s = 0; s < ST_SLOTS; s++) {
        if (v[3 + s] < -1 || v[3 + s] > 0x7fffffffL) return 0;
        t->staff[s] = (int32_t)v[3 + s];
    }
    return 1;
}

/* Reads the teams of f into st (st is emptied first). Returns the count of lines that did not parse. */
static inline int st_read(FILE *f, SavedTeams *st)
{
    memset(st, 0, sizeof *st);
    char line[512];
    int bad = 0;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r' || !line[0]) continue;
        SavedTeam t;
        if (!st_parse_line(line, &t) || st_put(st, &t) < 0) bad++;
    }
    return bad;
}

/* The path of the teams file of a save: "x.sav" gives "x.teams", another name gets ".teams" added. 0 when it does not
 * fit. */
static inline int st_path(const char *save, char *out, size_t size)
{
    size_t n = strlen(save);
    if (n >= 4 && (save[n - 4] == '.') && (save[n - 3] | 0x20) == 's' && (save[n - 2] | 0x20) == 'a' &&
        (save[n - 1] | 0x20) == 'v')
        n -= 4;
    int w = snprintf(out, size, "%.*s.teams", (int)n, save);
    return w > 0 && (size_t)w < size;
}

#endif
