/* The plans of the Greek play-offs and play-outs (0.7.4 slice 14). See season_gre_po_plan.h. */
#include "season_gre_po_plan.h"

#include "season_po_plan.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

static const struct {
    const char *file;
    int first, last;
    GrePoForm form;
    const char *part;           /* words of the row's playoffs text */
} FORMS[] = {
    {"gre_prm", 2007, 2016, GRE_PO_EUROPE, "2nd-5th: European play-off mini-league"},
    {"gre_second", 2009, 2009, GRE_PO_2009, "13th-16th: relegation play-out group"},
    /* 0.8.3 (issue 156, R8 decision P1-3): 2010/11 plays the groups of 2009/10 (the real play-outs were cancelled after the
     * demotions, an outcome, Q272). */
    {"gre_second", 2010, 2010, GRE_PO_2009, "13th-16th: relegation play-out group"},
    {"gre_second", 2013, 2013, GRE_PO_2013, "top 4 of each group: promotion play-off round of 8"},
    {"gre_second", 2014, 2014, GRE_PO_2014, "top 3 of each group: promotion play-off round of 6"},
    {"gre_second", 2021, 2021, GRE_PO_2021, "group winners: title and promotion play-off"},
};

GrePoForm season_gre_po_form(const char *file, int season, const char *playoffs_text)
{
    for (size_t i = 0; file && playoffs_text && i < sizeof FORMS / sizeof FORMS[0]; i++)
        if (!strcmp(file, FORMS[i].file) && season >= FORMS[i].first && season <= FORMS[i].last &&
            strstr(playoffs_text, FORMS[i].part))
            return FORMS[i].form;
    return GRE_PO_NONE;
}

int season_gre_po_europe_divisor(int season) { return season <= 2007 ? 3 : 5; }

int season_gre_po_plan(GrePoForm f, int season, GrePoPlan *p)
{
    memset(p, 0, sizeof *p);
    p->tie_place = -1;
    switch (f) {
    case GRE_PO_EUROPE:
        p->stages = p->groups = 1;
        p->group[0].first = 2, p->group[0].clubs = 4, p->group[0].divisor = season_gre_po_europe_divisor(season);
        return 1;
    case GRE_PO_2009:
        p->stages = p->groups = 2;
        p->group[0].first = 3, p->group[0].clubs = 4, p->group[0].divisor = 4, p->group[0].up = 1;
        p->group[1].first = 13, p->group[1].clubs = 4, p->group[1].divisor = 4, p->group[1].down = 1;
        return 1;
    case GRE_PO_2013:
        p->stages = 2;
        p->joint = 4, p->joint_up = 2;
        p->tie_place = 3, p->upper_place = 16, p->tie_legs = 1, p->tie_neutral = 1;
        return 1;
    case GRE_PO_2014:
        p->stages = 3;
        p->joint = 3, p->joint_up = 2;
        p->rel_first = 5, p->rel_clubs = 6, p->rel_down = 3;
        return 1;
    case GRE_PO_2021:
        p->stages = 2;
        p->title_legs = 2;
        p->tie_place = 0, p->upper_place = 13, p->tie_legs = 2;
        return 1;
    default: return 0;
    }
}

int season_gre_po_count(GrePoForm f)
{
    GrePoPlan p;
    return season_gre_po_plan(f, 0, &p) ? p.stages + 1 : 0;
}

int season_gre_po_text(GrePoForm f, int season, char out[GRE_PO_TEXT])
{
    GrePoPlan p;
    int n = 0;
    out[0] = 0;
    if (!season_gre_po_plan(f, season, &p)) return 0;
    for (int g = 0; g < p.groups; g++) {
        n += snprintf(out + n, (size_t)(GRE_PO_TEXT - n), "%s%d-%d.group2.div%d", g ? "," : "", p.group[g].first,
                      p.group[g].first + p.group[g].clubs - 1, p.group[g].divisor);
        if (p.group[g].up) n += snprintf(out + n, (size_t)(GRE_PO_TEXT - n), ".up%d", p.group[g].up);
        if (p.group[g].down) n += snprintf(out + n, (size_t)(GRE_PO_TEXT - n), ".down%d", p.group[g].down);
    }
    if (p.joint) n += snprintf(out + n, (size_t)(GRE_PO_TEXT - n), "1-%dx2.group2.lead3div3+3.up%d", p.joint, p.joint_up);
    if (p.rel_clubs)
        n += snprintf(out + n, (size_t)(GRE_PO_TEXT - n), ",%d-%dx2.group2.down%d", p.rel_first, p.rel_first + p.rel_clubs - 1,
                      p.rel_down);
    if (p.title_legs) n += snprintf(out + n, (size_t)(GRE_PO_TEXT - n), "1x2.title.%dN", p.title_legs);
    if (p.tie_place > 0) n += snprintf(out + n, (size_t)(GRE_PO_TEXT - n), ",%drd.v%d", p.tie_place, p.upper_place);
    if (p.tie_place == 0) n += snprintf(out + n, (size_t)(GRE_PO_TEXT - n), ",loser.v%d", p.upper_place);
    if (p.tie_place >= 0) snprintf(out + n, (size_t)(GRE_PO_TEXT - n), ".%d%s", p.tie_legs, p.tie_neutral ? "n" : "l");
    return 1;
}

void season_gre_po_promotion_start(const int *points, int n, int *start)
{
    for (int i = 0; i < n; i++) {
        int lead = n >= 3 ? points[i] - points[2] : 0;
        start[i] = i < 2 && lead > 0 ? (2 * lead + 3) / 6 : 0;
        if (i == 0) start[i] += 3;
    }
}

void season_gre_po_relegation_start(const int *points, int n, int *start)
{
    for (int i = 0; i < n; i++) {
        int lead = n >= 5 ? points[i] - points[4] : 0;
        start[i] = lead > 0 ? (2 * lead + 4) / 5 : 0;
        if (i == 0) start[i] += 2;
    }
}

/* The first round at most 8 days away (season_po_shapes.c: at least 2 days, on the weekday of the last date). */
int season_gre_po_group_days(int n) { return 8 + 7 * (season_po_group_rounds(n, 2) - 1); }

int season_gre_po_need_days(GrePoForm f)
{
    GrePoPlan p;
    if (!season_gre_po_plan(f, 0, &p) || !p.joint) return 0;
    /* The group, the tie after it (an advance and season_po_knockout_days) and the advance that settles. */
    int days = season_gre_po_group_days(p.rel_clubs > 2 * p.joint ? p.rel_clubs : 2 * p.joint) + 2;
    return p.tie_place > 0 ? days + 1 + season_po_knockout_days(2, 1, p.tie_legs) : days;
}

int season_gre_po_tie(int season, int *legs, int *neutral, int *upper_first)
{
    /* 1 June 2003 at Volos and 30 May 2004 at the Makedonikos Stadium, one match; 2018/19 and 2020/21 the second tier's
     * club at home first (Platanias, Xanthi); 2019/20 the Super League's 13th (Xanthi). */
    *legs = 2, *neutral = 0, *upper_first = 0;
    switch (season) {
    case 2002:
    case 2003: *legs = 1, *neutral = 1; return 1;
    case 2019: *upper_first = 1; return 1;
    case 2018:
    case 2020: return 1;
    default: return 0;
    }
}
