/* The tie rule lookups (season_tie_rules.h). Host code only. */
#include "season_tie_rules.h"

#include <stdlib.h>
#include <string.h>

int season_tie_rules_off(void)
{
    static int off = -1;
    if (off < 0) {
        const char *v = getenv("RECOMP_SEASON_TIES");
        off = v && !strcmp(v, "off");
    }
    return off;
}

/* The latest row of file that is not later than season and whose field (picked by get) is not KEEP, or NULL. */
static const SeasonTieRow *latest(const char *file, int season, int (*get)(const SeasonTieRow *))
{
    const SeasonTieRow *best = NULL;
    for (int i = 0; i < season_tie_row_count; i++) {
        const SeasonTieRow *r = &season_tie_rows[i];
        if (r->season > season || strcmp(r->file, file) || get(r) == SEASON_TIE_KEEP) continue;
        if (!best || r->season > best->season) best = r;
    }
    return best;
}

static int golden_of(const SeasonTieRow *r) { return r->golden == SEASON_TIE_UNKNOWN ? SEASON_TIE_KEEP : r->golden; }
static int away_of(const SeasonTieRow *r) { return r->away == SEASON_TIE_UNKNOWN ? SEASON_TIE_KEEP : r->away; }
static int final_of(const SeasonTieRow *r) { return r->final; }
/* A count of keep or unknown gives no count: the latest earlier count stays. */
static int used_of(const SeasonTieRow *r) { return r->used >= 0 ? r->used : SEASON_TIE_KEEP; }
static int bench_of(const SeasonTieRow *r) { return r->bench >= 0 ? r->bench : SEASON_TIE_KEEP; }

int season_tie_golden(const char *file, int season)
{
    if (!file) return SEASON_TIE_KEEP;
    const SeasonTieRow *own = latest(file, season, golden_of), *all = latest("*", season, golden_of);
    const SeasonTieRow *r = own && (!all || own->season >= all->season) ? own : all;
    return r ? r->golden : SEASON_TIE_KEEP;
}

int season_tie_away(const char *file, int season)
{
    const SeasonTieRow *r = file ? latest(file, season, away_of) : NULL;
    return r ? r->away : SEASON_TIE_KEEP;
}

int season_tie_final(const char *file, int season)
{
    const SeasonTieRow *r = file ? latest(file, season, final_of) : NULL;
    return r ? r->final : SEASON_TIE_FINAL_AS_ROUNDS;
}

void season_tie_final_rule(int final, int *away, uint16_t *deciding)
{
    if (final == SEASON_TIE_FINAL_AS_ROUNDS) return;
    *away = SEASON_TIE_AWAY_NO;
    if (final == SEASON_TIE_FINAL_NO_AWAY_ET) *deciding |= SEASON_TIE_FLAG_EXTRA_TIME;
}

/* Ligue 2's play-off of one match (the 4th v the 5th, the winner v the 3rd): penalties after 90 minutes in the LFP rules
 * of 2023/24 (lfp.fr, "23_24 Règlement Championnats", play-offs: "si à l'issue du temps règlementaire les équipes n'ont pu
 * se départager, des tirs au but"), 2024/25 and 2025/26. Extra time before: 2017/18 (Ajaccio v Le Havre) and 2021/22
 * (Auxerre v Sochaux) were played with extra time (en.wikipedia "2017-18 Ligue 2", "2021-22 Ligue 2"), and 2022/23 had
 * no play-off. */
int season_tie_single_no_et(const char *file, int season)
{
    return file && !strcmp(file, "fra_second") && season >= 2023;
}

int season_tie_counts(const char *file, int season, int *used, int *bench, int *used_from, int *bench_from)
{
    if (!file || season_tie_rules_off()) return 0;
    int found = 0;
    const SeasonTieRow *u = latest(file, season, used_of), *b = latest(file, season, bench_of);
    if (u) {
        if (used) *used = u->used;
        if (used_from) *used_from = u->season;
        found |= 1;
    }
    if (b) {
        if (bench) *bench = b->bench;
        if (bench_from) *bench_from = b->season;
        found |= 2;
    }
    return found;
}

int season_tie_round(int golden, int away, int legs, int second_used, uint16_t *first, uint16_t *deciding,
                     uint16_t *second)
{
    uint16_t f = *first, d = *deciding, s = *second;
    if (golden == SEASON_TIE_NONE || golden == SEASON_TIE_SILVER) {
        f &= (uint16_t)~SEASON_TIE_FLAG_GOLDEN;
        d &= (uint16_t)~SEASON_TIE_FLAG_GOLDEN;
        if (second_used) s &= (uint16_t)~SEASON_TIE_FLAG_GOLDEN;
    }
    if (golden == SEASON_TIE_SET) {     /* the match that decides: the first of one match, the second leg of two */
        uint16_t *w = legs == 2 ? &d : &f;
        if (*w & SEASON_TIE_FLAG_EXTRA_TIME) *w |= SEASON_TIE_FLAG_GOLDEN;
    }
    if (legs == 2 && away == SEASON_TIE_AWAY_NO) {
        f &= (uint16_t)~SEASON_TIE_FLAG_AWAY_AFTER_ET;
        d = (uint16_t)((d & ~SEASON_TIE_FLAG_AWAY_AFTER_ET) | SEASON_TIE_FLAG_NO_AWAY);
    } else if (legs == 2 && away == SEASON_TIE_AWAY_YES) {
        f &= (uint16_t)~SEASON_TIE_FLAG_NO_AWAY;
        d &= (uint16_t)~SEASON_TIE_FLAG_NO_AWAY;
    }
    int changed = f != *first || d != *deciding || s != *second;
    *first = f;
    *deciding = d;
    *second = s;
    return changed;
}
