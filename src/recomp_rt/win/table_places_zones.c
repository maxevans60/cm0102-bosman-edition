/* The zones and lines of a league table (issue 230, table_places.h). Reads no game memory. */
#include "table_places.h"

int table_places_zone(const TablePlaces *p, int i)
{
    if (i < 0 || i >= p->clubs) return TABLE_ZONE_NONE;
    if (p->down > 0 && i >= p->clubs - p->down) return TABLE_ZONE_DOWN;
    if (p->po_down > 0 && i >= p->clubs - p->down - p->po_down) return TABLE_ZONE_PO_DOWN;
    if (p->top) {
        int cl = p->cl > 0 ? p->cl : 0, el = p->el > 0 ? p->el : 0, ecl = p->ecl > 0 ? p->ecl : 0;
        if (i < cl) return TABLE_ZONE_CL;
        if (i < cl + el) return TABLE_ZONE_EL;
        if (i < cl + el + ecl) return TABLE_ZONE_ECL;
        return TABLE_ZONE_NONE;
    }
    if (p->up > 0 && i < p->up) return TABLE_ZONE_UP;
    if (p->po_up > 0 && i < (p->up > 0 ? p->up : 0) + p->po_up) return TABLE_ZONE_PO_UP;
    return TABLE_ZONE_NONE;
}

/* 0x491e82..0x491f18: +0xbe (dl), then +0xbf, +0xc0 and +0xc1, each a signed byte; the first test that holds draws
 * the line. */
int table_places_original_line(const TablePlaces *p, int i)
{
    if (p->up == 0 && p->champion_line && i == 1) return 1;
    if (p->up > 0 && i == p->up) return 1;
    if (p->po_up > 0 && i == p->po_up + p->up) return 1;
    if (p->po_down > 0 && i == p->clubs - p->po_down - p->down) return 1;
    if (p->down > 0 && i == p->clubs - p->down) return 1;
    return 0;
}

int table_places_new_line(const TablePlaces *p, int i)
{
    if (!p->top || i <= 0 || i >= p->clubs || table_places_original_line(p, i)) return 0;
    int cl = p->cl > 0 ? p->cl : 0, el = p->el > 0 ? p->el : 0, ecl = p->ecl > 0 ? p->ecl : 0;
    return (cl && i == cl) || (el && i == cl + el) || (ecl && i == cl + el + ecl);
}
