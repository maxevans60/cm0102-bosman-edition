/* The plan of the European play-off shape (season_europe_po.h): which clubs play and in which order. Pure C, no game
 * memory, so the ctest season_europe_po links it alone (tests/seasons/test_season_europe_po.c). */
#include "season_europe_po.h"

#include <string.h>

static int is_table(const SeasonEuropeBracket *k) { return k->from[0].what == SEASON_EUROPE_TABLE; }

/* 1 when a source of bracket b names an earlier bracket of the right size, or a table place. */
static int source_ok(const SeasonEuropeForm *f, int b, const SeasonEuropeFrom *s)
{
    if (s->what == SEASON_EUROPE_PLACE) return s->n >= 1 && s->n <= SEASON_EUROPE_PO_MAX_ROWS;
    if (s->what < SEASON_EUROPE_WINNER || s->what > SEASON_EUROPE_SEMI_LOSERS || s->n < 0 || s->n >= b) return 0;
    return s->what != SEASON_EUROPE_SEMI_LOSERS || f->b[s->n].clubs == 4;
}

int season_europe_po_valid(const SeasonEuropeForm *f)
{
    if (!f || f->brackets < 1 || f->brackets > SEASON_EUROPE_PO_MAX_BRACKETS || f->first < 0) return 0;
    if (f->real_rank < 0 || f->real_rank > SEASON_EUROPE_PO_MAX_RANK || (f->real_rank && !f->first)) return 0;
    int tables = season_europe_po_tables(f);
    if (tables < 1) return 0;
    if (f->prizes < 0 || f->prizes > SEASON_EUROPE_PO_MAX_PRIZES || (f->prizes && !f->first)) return 0;
    if (f->ticket_prize < 0 || (f->ticket_prize && f->ticket_prize + 1 >= f->prizes) || f->intertoto < 0 || f->intertoto > 2)
        return 0;
    for (int k = 0; k < f->prizes; k++) {
        const SeasonEuropeFrom *s = &f->prize[k];
        int b = s->what == SEASON_EUROPE_LOSERS ? s->n / 8 : s->n;
        if (s->what != SEASON_EUROPE_WINNER && s->what != SEASON_EUROPE_FINALIST && s->what != SEASON_EUROPE_LOSERS)
            return 0;
        if (s->n < 0 || b >= f->brackets || (s->what == SEASON_EUROPE_LOSERS && s->n % 8 >= f->b[b].clubs - 1)) return 0;
    }
    for (int b = 0; b < f->brackets; b++) {
        const SeasonEuropeBracket *k = &f->b[b];
        if (k->clubs != 2 && k->clubs != 4) return 0;
        if (k->clubs == 4 && k->legs != 1 && k->legs != 2) return 0;
        if (k->final_legs != 1 && k->final_legs != 2) return 0;
        if (b < tables) {
            if (k->from[1].what != SEASON_EUROPE_TABLE) return 0;
            continue;
        }
        if (k->clubs != 2 || !source_ok(f, b, &k->from[0])) return 0;
        if (k->from[0].what == SEASON_EUROPE_SEMI_LOSERS) {
            if (k->from[1].what != SEASON_EUROPE_TABLE) return 0;
        } else if (k->from[1].what == SEASON_EUROPE_SEMI_LOSERS || !source_ok(f, b, &k->from[1])) {
            return 0;
        }
    }
    return 1;
}

int season_europe_po_tables(const SeasonEuropeForm *f)
{
    int n = 0;
    while (f && n < f->brackets && n < SEASON_EUROPE_PO_MAX_BRACKETS && is_table(&f->b[n])) n++;
    for (int b = n; f && b < f->brackets && b < SEASON_EUROPE_PO_MAX_BRACKETS; b++)
        if (is_table(&f->b[b])) return 0;               /* a table bracket after a later one */
    return n;
}

int season_europe_po_clubs(const SeasonEuropeForm *f)
{
    int n = 0;
    for (int b = 0; f && b < f->brackets && b < SEASON_EUROPE_PO_MAX_BRACKETS; b++) {
        const SeasonEuropeBracket *k = &f->b[b];
        if (is_table(k)) n += k->clubs;
        else n += (k->from[0].what == SEASON_EUROPE_PLACE) + (k->from[1].what == SEASON_EUROPE_PLACE);
    }
    return n;
}

int season_europe_po_first_row(const SeasonEuropeForm *f, int direct, int cup_row, int rows)
{
    if (!f || rows <= 0) return -1;
    if (f->first > 0) return f->first - 1 < rows ? f->first - 1 : -1;
    if (direct < 0) return -1;
    /* The direct league places go to the best placed clubs in turn; the club that takes the cup place takes none. */
    int row = 0;
    for (int placed = 0; placed < direct && row < rows; row++)
        if (row != cup_row) placed++;
    return row < rows ? row : -1;
}

int season_europe_po_pick(const SeasonEuropeForm *f, int first, int cup_row, int rows,
                          int out[SEASON_EUROPE_PO_MAX_BRACKETS][SEASON_EUROPE_PO_MAX_CLUBS])
{
    if (!season_europe_po_valid(f) || first < 0 || rows > SEASON_EUROPE_PO_MAX_ROWS) return 0;
    int row = first, tables = season_europe_po_tables(f);
    for (int b = 0; b < tables; b++)
        for (int k = 0; k < f->b[b].clubs; k++) {
            if (f->skip_cup_winner && !f->b[b].cup_plays && row == cup_row) row++;
            if (row >= rows) return 0;
            out[b][k] = row++;
        }
    return 1;
}

void season_europe_po_order(int clubs, int legs, int order[SEASON_EUROPE_PO_MAX_CLUBS])
{
    static const int two_legs[4] = {3, 0, 2, 1}, one_match[4] = {0, 3, 1, 2};
    static const int final_two[2] = {1, 0}, final_one[2] = {0, 1};
    const int *o = clubs == 2 ? (legs == 2 ? final_two : final_one) : (legs == 2 ? two_legs : one_match);
    for (int i = 0; i < clubs && i < SEASON_EUROPE_PO_MAX_CLUBS; i++) order[i] = o[i];
}

int season_europe_po_final_first(int legs, int row_a, int row_b)
{
    return legs == 2 ? row_a > row_b : row_a < row_b;
}

int season_europe_po_fair_play_move(const int *comp, const int *code, int n, int uefa, int *to)
{
    int from = -1;
    for (int i = 0; i < n && from < 0; i++)
        if (comp[i] == uefa && code[i] == 2) from = i;
    for (int i = from + 1; from >= 0 && i < n; i++)
        if (comp[i] == -1) {
            *to = i;
            return from;
        }
    return -1;
}

int season_europe_po_prize_order(const SeasonEuropeForm *f, int outside, int out[SEASON_EUROPE_PO_MAX_PRIZES])
{
    int t = f->ticket_prize;
    for (int k = 0; k < f->prizes; k++) out[k] = k;
    if (outside && t > 0 && t + 1 < f->prizes) out[t] = t + 1, out[t + 1] = t;
    return f->prizes;
}

int season_europe_po_seeding_season(int year, int start, int changing)
{
    return changing ? year - 1 : year > start ? start : -1;
}

void season_europe_po_prize_places(int first, int n, const int *order, int m, int *places)
{
    int next = first;
    for (int p = 1; p <= n; p++) places[p] = p < first ? p : 0;
    for (int k = 0; k < m; k++)
        if (order[k] >= first && order[k] <= n && !places[order[k]]) places[order[k]] = next++;
    for (int p = first; p <= n; p++)
        if (!places[p]) places[p] = next++;
}

int season_europe_po_move_entry(uint8_t *a, int size, int n, int from, int to)
{
    enum { MAX_ENTRY = 64 };
    uint8_t keep[MAX_ENTRY];
    if (!a || size < 1 || size > MAX_ENTRY || from < 0 || from >= n || to < 0 || to >= n) return 0;
    memcpy(keep, a + (size_t)from * (size_t)size, (size_t)size);
    if (from < to)
        memmove(a + (size_t)from * (size_t)size, a + (size_t)(from + 1) * (size_t)size, (size_t)(to - from) * (size_t)size);
    else if (from > to)
        memmove(a + (size_t)(to + 1) * (size_t)size, a + (size_t)to * (size_t)size, (size_t)(from - to) * (size_t)size);
    memcpy(a + (size_t)to * (size_t)size, keep, (size_t)size);
    return 1;
}
