/* The plan of the Croatian promotion play-offs of two groups (0.7.4 slice 14). See season_cro_po.h; the sources are in
 * docs/research/2026-12-02-greece-croatia.md. */
#include "season_cro_po.h"

#include <stdio.h>
#include <string.h>

int season_cro_po_form(int season, const char *playoffs_text)
{
    if (!playoffs_text) return 0;
    if (season == 2001) return strstr(playoffs_text, "1st: promotion play-off") ? 1 : 0;
    /* 0.8.3 (issue 156, R8 decision P1-1): the rows of 2005/06 give the form of 2004/05, because the real ties were cancelled
     * by a licence (an outcome, Q272). A row with the text "none" still has form 3 (no ties). */
    if (season >= 2002 && season <= 2005 && strstr(playoffs_text, "1st of play-off group: promotion play-off")) return 2;
    if (season == 2005) return !strcmp(playoffs_text, "none") ? 3 : 0;
    return 0;
}

/* First legs of the winners' tie: 28 May 2003 at Inker Zapresic (South), 12 May 2004 at Medimurje (North), 24 May 2005 at
 * Cibalia (North). Of the tie with the 11th: 10 June 2003 at Pomorac (Prva HNL), 21 May 2004 at Medimurje (Druga HNL), 1
 * June 2005 at Medimurje (Prva HNL). 2001/02: both at the Druga HNL clubs (15 May 2002). 2005/06 plays the form of 2004/05. */
int season_cro_po_plan(int season, int form, CroPoPlan *p)
{
    memset(p, 0, sizeof *p);
    for (int i = 0; i < CRO_PO_TIES; i++) p->tie[i].legs = 2;
    if (form == 1) {
        p->together = 1, p->upper_places = 2;
        p->tie[0].a = CRO_PO_N1, p->tie[0].b = CRO_PO_A11;
        p->tie[1].a = CRO_PO_S1, p->tie[1].b = CRO_PO_A12;
        return 1;
    }
    if (form != 2) return 0;
    p->upper_places = 1;
    p->tie[0].a = CRO_PO_N1, p->tie[0].b = CRO_PO_S1, p->tie[0].host = season == 2002;
    p->tie[1].a = CRO_PO_LOSER, p->tie[1].b = CRO_PO_A11, p->tie[1].host = season != 2003;
    return 1;
}

int season_cro_po_text(int season, int form, char out[CRO_PO_TEXT])
{
    static const char *const side[] = {"N1", "S1", "L", "A11", "A12"};
    CroPoPlan p;
    out[0] = 0;
    if (!season_cro_po_plan(season, form, &p)) return 0;
    int n = 0;
    for (int i = 0; i < CRO_PO_TIES; i++)
        n += snprintf(out + n, (size_t)(CRO_PO_TEXT - n), "%s%sv%s.%d%s", i ? "," : "", side[p.tie[i].a], side[p.tie[i].b],
                      p.tie[i].legs, p.tie[i].host ? "a" : "f");
    return 1;
}
