/* See season_swe_groups_plan.h. */
#include "season_swe_groups_plan.h"

#include <stdio.h>
#include <string.h>

int season_swe_groups_plan(const char *split, int clubs, int up, int down, SweGroupsPlan *out)
{
    int groups = 0, size = 0;
    if (!split || sscanf(split, "%d groups of %d", &groups, &size) != 2) return 0;
    if (groups != 2 || size < 2 || clubs != groups * size || up < 0 || down < 0) return 0;
    out->clubs = clubs;
    out->size = size;
    out->rounds = 2 * (size - 1);
    out->up = (up + 1) / 2;
    out->down = (down + 1) / 2;
    return 1;
}

void season_swe_groups_playoffs(const char *text, int *up, int *down)
{
    *up = text && strstr(text, "Runners-up play the Superettan 13th and 14th") != NULL;
    *down = !text ? SWE_PO_NO_DOWN
          : strstr(text, "of each group plays a relegation play-off") ? SWE_PO_LOWER
          : strstr(text, "of the two groups play each other in a relegation play-off") ? SWE_PO_EACH_OTHER
          : SWE_PO_NO_DOWN;
}

/* The real years. */
int season_swe_po_group13(int season)
{
    if (season == 2005) return 1;
    if (season == 2010) return 0;
    return season % 2 == 0;             /* the odd real years: Sodra */
}

int season_swe_po_text(int season, const char *text, char out[SWE_PO_TEXT])
{
    int up, down, n = 0, sodra = season_swe_po_group13(season), place = 0;
    season_swe_groups_playoffs(text, &up, &down);
    out[0] = 0;
    if (up) n = snprintf(out, SWE_PO_TEXT, "%c2vA13.2,%c2vA14.2", sodra ? 'S' : 'N', sodra ? 'N' : 'S');
    /* The place: "; 11th of each group plays", "; the 13th of the two groups play". */
    const char *at = down == SWE_PO_LOWER ? strstr(text, "th of each group")
                   : down == SWE_PO_EACH_OTHER ? strstr(text, "th of the two groups") : NULL;
    if (!at || at - text < 2 || sscanf(at - 2, "%d", &place) != 1) return n > 0;
    if (down == SWE_PO_LOWER)
        snprintf(out + n, (size_t)(SWE_PO_TEXT - n), "%sD2vN%d.2,D2vS%d.2", n ? "," : "", place, place);
    else
        snprintf(out + n, (size_t)(SWE_PO_TEXT - n), "%sS%dvN%d.2", n ? "," : "", place, place);
    return 1;
}

void season_swe_groups_deal(const int *north, int n, int size, int *group)
{
    int order[SWE_GROUPS_MAX_CLUBS];
    if (n > SWE_GROUPS_MAX_CLUBS) n = SWE_GROUPS_MAX_CLUBS;
    for (int i = 0; i < n; i++) order[i] = i;
    /* An insertion sort keeps clubs of an equal score in their order. */
    for (int i = 1; i < n; i++) {
        int club = order[i], k = i;
        for (; k > 0 && north[order[k - 1]] < north[club]; k--) order[k] = order[k - 1];
        order[k] = club;
    }
    for (int i = 0; i < n; i++) group[order[i]] = i < size ? 0 : 1;
}
