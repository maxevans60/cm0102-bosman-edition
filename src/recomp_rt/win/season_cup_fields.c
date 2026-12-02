/* The real fields of the engine's cups: the look-ups (season_cup_fields.h). */
#include "season_cup_fields.h"

#include <string.h>

const SeasonCupField *season_cup_field(const char *file, int season)
{
    const SeasonCupField *best = NULL;
    for (int i = 0; file && i < season_cup_field_count; i++)
        if (!strcmp(season_cup_fields[i].file, file) && season_cup_fields[i].season <= season) best = &season_cup_fields[i];
    return best;
}

const SeasonCupFieldNames *season_cup_field_named(const char *file, int season)
{
    const SeasonCupFieldNames *best = NULL;
    for (int i = 0; file && i < season_cup_field_names_count; i++)
        if (!strcmp(season_cup_field_names[i].file, file) && season_cup_field_names[i].season <= season)
            best = &season_cup_field_names[i];
    return best;
}

static int club_number(const char *file, const char *name)
{
    int lo = 0, hi = season_cup_field_club_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        const SeasonCupFieldClub *c = &season_cup_field_clubs[mid];
        int d = strncmp(c->nation, file, 3);
        if (!d) d = strcmp(c->name, name);
        if (!d) return mid;
        if (d < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

int season_cup_field_names_club(const SeasonCupFieldNames *names, const char *name)
{
    int x = names && name ? club_number(names->file, name) : -1;
    if (x < 0) return 0;
    int lo = 0, hi = names->count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (names->clubs[mid].club == x) return names->clubs[mid].real + 1;
        if (names->clubs[mid].club < x) lo = mid + 1;
        else hi = mid - 1;
    }
    return 0;
}

int season_cup_field_division(const char *list, const char *division)
{
    size_t len = division ? strlen(division) : 0;
    int at = 0;
    for (const char *p = list; p && len;) {
        size_t n = strcspn(p, ";/");
        if (n == len && !strncmp(p, division, len)) return at;
        at += p[n] == ';';
        p = p[n] ? p + n + 1 : NULL;
    }
    return -1;
}

int season_cup_field_second(const char *name)
{
    if (!name || !strncmp(name, "Willem II", 9)) return 0;
    for (const char *p = name; *p;) {
        size_t n = strcspn(p, " -");
        int first = p == name, dash = !first && p[-1] == '-';
        if (!first && ((n == 1 && (*p == '2' || *p == '3' || (*p == 'M' && dash))) ||
                       (n == 2 && !strncmp(p, "II", 2)) || (n == 3 && !strncmp(p, "III", 3))))
            return 1;
        p += n + (p[n] != 0);
    }
    return 0;
}

static int cmp(const SeasonCupFieldPick *a, const SeasonCupFieldPick *b, int groups)
{
    if (groups && a->group != b->group) return a->group - b->group;
    if (a->tier != b->tier) return a->tier - b->tier;
    if (a->level != b->level) return b->level - a->level;
    return b->reputation - a->reputation;
}

static void sort(SeasonCupFieldPick *c, int n, int groups)
{
    for (int i = 1; i < n; i++) {
        SeasonCupFieldPick x = c[i];
        int k = i;
        for (; k > 0 && cmp(&c[k - 1], &x, groups) > 0; k--) c[k] = c[k - 1];
        c[k] = x;
    }
}

int season_cup_field_pick(SeasonCupFieldPick *c, int n, int want)
{
    for (int i = 0; i < n; i++) {
        c[i].group = c[i].full >= 0 ? 0 : c[i].real ? 1 : 2;                     /* 3 below */
        c[i].tier = c[i].full >= 0 ? c[i].full : c[i].near >= 0 ? 100 + c[i].near : 1000;
    }
    sort(c, n, 1);
    for (int i = 0; i < n; i++)                         /* one club a real club: the first stays */
        for (int j = 0; j < i && c[i].group == 1; j++)
            if (c[j].real == c[i].real && c[j].group < 2) c[i].group = 3;
    sort(c, n, 1);
    if (n > want) n = want;
    sort(c, n, 0);
    return n;
}
