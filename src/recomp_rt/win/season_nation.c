/* The nation rules lookup (season_nation.h). Host code only. */
#include "season_nation.h"
#include "season_rules.h"

#include <string.h>

const SeasonNation *season_nation_find(const char *name)
{
    for (int i = 0; name && i < season_nation_count; i++)
        if (!strcmp(season_nations[i].name, name)) return &season_nations[i];
    return NULL;
}

/* A value of a nation row of the format file (season_rules.h) in the words of this table. */
static int file_value(int v)
{
    return v == SEASON_RULE_NONE ? SEASON_NATION_NONE : v >= 0 ? v : SEASON_NATION_KEEP;
}

static void take(int *to, int v)
{
    if (v != SEASON_NATION_KEEP) *to = v;
}

/* season_nation.h. The fillers, each read at its address (the first division's slot): */
static const struct { const char *nation; int kind; } squad_kinds[] = {
    {"Argentina", SEASON_NATION_KIND_FOREIGN},      /* 0x40aa10: +2 = 4 */
    {"Australia", SEASON_NATION_KIND_FOREIGN},      /* 0x412db0: +2 = 6 */
    {"Brazil", SEASON_NATION_KIND_FOREIGN},         /* 0x43f2a0: +2 = 2, none for the reserve competition */
    {"Croatia", SEASON_NATION_KIND_FOREIGN},        /* 0x518620: +0 = 4 */
    {"Denmark", SEASON_NATION_KIND_NON_EU},         /* 0x579c50: +5 = 3 */
    {"England", SEASON_NATION_KIND_NON_EU},         /* 0x579c50: +5 = 3 */
    {"France", SEASON_NATION_KIND_NON_EU},          /* 0x5c1a30: +5 = 5 or 3 */
    {"Germany", SEASON_NATION_KIND_NON_EU},         /* 0x5e02d0: +5 = 3 or 5 */
    {"Greece", SEASON_NATION_KIND_NON_EU},          /* 0x5ed020: +5 = 5 or 4 */
    {"Japan", SEASON_NATION_KIND_FOREIGN},          /* 0x667090: +2 = 3 */
    {"Norway", SEASON_NATION_KIND_NON_EU},          /* 0x794740: +5 = 2 */
    {"Poland", SEASON_NATION_KIND_FOREIGN},         /* 0x7cd960: +2 = 5 */
    {"Portugal", SEASON_NATION_KIND_NON_EU},        /* 0x7d43c0: +3 = 3 or 4 */
    {"South Korea", SEASON_NATION_KIND_FOREIGN},    /* 0x66e750: +0 = 3 */
    {"Spain", SEASON_NATION_KIND_NON_EU},           /* 0x859570: +5 = 2, 3 or 4 */
    {"Sweden", SEASON_NATION_KIND_NON_EU},          /* 0x579c50: +5 = 3 */
    {"Turkey", SEASON_NATION_KIND_FOREIGN},         /* 0x9021d0: +2 = 6 */
    {"United States", SEASON_NATION_KIND_FOREIGN},  /* 0x90ba60: +2 = 4, none for the MLS All-Stars */
};

int season_nation_squad_kind(const char *nation)
{
    for (size_t i = 0; nation && i < sizeof squad_kinds / sizeof squad_kinds[0]; i++)
        if (!strcmp(squad_kinds[i].nation, nation)) return squad_kinds[i].kind;
    return 0;
}

int season_nation_state(const char *nation, int season, SeasonNationState *out)
{
    return season_nation_state_at(nation, season, 0, out);
}

/* 1 when a format file's nation rows of the nation count in the game season (Bosman Editor G5). */
static int file_counts(const char *nation, int season)
{
    return nation && season_rules_formats_nation_row(nation, 0) && season >= season_rules_formats_year();
}

int season_nation_state_at(const char *nation, int season, int moved, SeasonNationState *out)
{
    int found = 0, row = season_nation_row_season(nation, season, moved);
    memset(out, 0, sizeof *out);
    out->windows = out->squad_non_eu = out->squad_foreign = out->sign_non_eu = out->sign_foreign = SEASON_NATION_KEEP;
    /* A format file of version 2 with a nation row of this nation: from its start year Y on,
     * the table's rows give no foreign player value, and the file's rows give them. */
    int from = file_counts(nation, season) ? season_nation_row_season(nation, season_rules_formats_year(), moved) : 0;
    for (int i = 0; nation && i < season_nation_rule_count; i++) {
        const SeasonNationRule *r = &season_nation_rules[i];
        if (r->season > row || strcmp(r->nation, nation)) continue;
        found = 1;
        if (r->windows != SEASON_NATION_KEEP) {
            out->windows = r->windows;
            memcpy(out->win, r->win, sizeof out->win);
        }
        if (r->brexit) out->brexit = 1;
        if (from && r->season >= from) continue;
        take(&out->squad_non_eu, r->squad_non_eu);
        take(&out->squad_foreign, r->squad_foreign);
        take(&out->sign_non_eu, r->sign_non_eu);
        take(&out->sign_foreign, r->sign_foreign);
    }
    const SeasonRule *f;
    for (int n = 0; from && (f = season_rules_formats_nation_row(nation, n)) != NULL && f->season <= row; n++) {
        found = 1;
        take(&out->squad_non_eu, file_value(f->squad_non_eu));
        take(&out->squad_foreign, file_value(f->squad_foreign));
        take(&out->sign_non_eu, file_value(f->sign_non_eu));
        take(&out->sign_foreign, file_value(f->sign_foreign));
    }
    return found;
}

static void set_slots(uint8_t *rec, int first, int v)
{
    if (v == SEASON_NATION_KEEP) return;
    for (int s = first; s < first + 3; s++)
        if (rec[s] != 0xff) rec[s] = (uint8_t)v;
}

int season_nation_squad_record(uint8_t rec[6], const SeasonNationState *st, int top)
{
    uint8_t before[6];
    memcpy(before, rec, 6);
    if (st->squad_foreign == SEASON_NATION_NONE && st->squad_non_eu != SEASON_NATION_KEEP &&
        st->squad_non_eu != SEASON_NATION_NONE && rec[3] == 0xff && rec[4] == 0xff && rec[5] == 0xff)
        for (int s = 0; s < 3; s++)
            if (rec[s] != 0xff) {
                rec[s + 3] = rec[s];
                rec[s] = 0xff;
            }
    if (top || st->squad_non_eu == SEASON_NATION_NONE) set_slots(rec, 3, st->squad_non_eu);
    if (top || st->squad_foreign == SEASON_NATION_NONE) set_slots(rec, 0, st->squad_foreign);
    return memcmp(before, rec, 6) != 0;
}

int season_nation_comp_squad(const char *nation, const char *file, int season, SeasonNationState *st, int top)
{
    /* The rule below is a compiled rule of the nation rules: a format file's nation row of Poland replaces it (G5). */
    if (top || !nation || !file || strcmp(nation, "Poland") || season < 2015 || season > 2018 ||
        file_counts(nation, season))
        return top;
    if (!strcmp(file, "pol_second")) st->squad_non_eu = 1;
    return 1;
}

static int uk_nation(const char *n)
{
    return n && (!strcmp(n, "England") || !strcmp(n, "Scotland") || !strcmp(n, "Wales") || !strcmp(n, "Northern Ireland"));
}

int season_brexit_blocks(const char *club_nation, int season, int year, int rule_year, int eu, const char *nat1,
                         const char *nat2)
{
    SeasonNationState st;
    if (!uk_nation(club_nation) || year < rule_year || !eu) return 0;
    if (uk_nation(nat1) || uk_nation(nat2) || (nat1 && !strcmp(nat1, "Republic of Ireland")) ||
        (nat2 && !strcmp(nat2, "Republic of Ireland")))
        return 0;
    season_nation_state(club_nation, season, &st);
    return st.brexit;
}

int season_nation_row_season(const char *nation, int season, int moved)
{
    return moved && nation && !strcmp(nation, "Republic of Ireland") && season >= 2003 ? season - 1 : season;
}
