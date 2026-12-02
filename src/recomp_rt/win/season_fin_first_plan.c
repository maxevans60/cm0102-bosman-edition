/* See season_fin_first_plan.h. */
#include "season_fin_first_plan.h"

#include <string.h>

static int has(const char *text, const char *part) { return text && strstr(text, part) != NULL; }

int season_fin_first_plan(int clubs, int up, int down, const char *playoffs, const char *split, FinFirstPlan *out)
{
    if (clubs < 4 || clubs > FIN_FIRST_MAX_CLUBS || up < 1 || down < 0 || has(split, "two zones")) return 0;
    out->clubs = clubs;
    out->meetings = clubs == 10 ? 3 : 2;
    out->up = up;
    out->down = down;
    out->ladder = has(playoffs, "2nd-4th play-off");
    out->upper = out->ladder || has(playoffs, "2nd v Veikkausliiga");
    out->down_po = has(playoffs, "11th-12th v Kakkonen clubs") ? 2 : has(playoffs, "9th v Ykk") ? 1 : 0;
    out->split = clubs == 2 * FIN_FIRST_SECTION && has(split, "promotion round (top 6) and relegation round (bottom 6)");
    return 1;
}

int season_fin_first_stages(const FinFirstPlan *p)
{
    return (p->split ? 2 : 0) + p->down_po + (p->ladder ? 2 : 0) + p->upper;
}

int season_fin_first_rounds(const FinFirstPlan *p, int n) { return p->meetings * (n % 2 ? n : n - 1); }

int season_fin_europe_season(int season) { return season == 2018 || (season >= 2021 && season <= 2023); }

void season_fin_europe_build(int cup_row, SeasonEuropeForm *f)
{
    int wait = cup_row >= 0 && cup_row < 3 ? 4 : 3;
    *f = (SeasonEuropeForm){0};
    f->brackets = 2;
    f->first = wait + 1;
    f->skip_cup_winner = 1;
    f->b[0] = (SeasonEuropeBracket){4, 1, 1, 1, {{SEASON_EUROPE_TABLE, 0}, {SEASON_EUROPE_TABLE, 0}}, 0};
    f->b[1] = (SeasonEuropeBracket){2, 0, 2, 0, {{SEASON_EUROPE_WINNER, 0}, {SEASON_EUROPE_PLACE, wait}}, 0};
}
