/* The chains of the Asian and South American club cups: the parser, the league stage and the pairing
 * (season_club_chain.h). The rows are in season_club_chain_rows.c. */
#include "season_club_chain.h"
#include "season_uefa_days.h"

#include <stdio.h>
#include <string.h>

static const char *skip(const char *p)
{
    while (*p == ' ' || *p == '\n') p++;
    return p;
}

static int number(const char **p)
{
    int n = 0;
    while (**p >= '0' && **p <= '9') n = n * 10 + *(*p)++ - '0';
    return n;
}

static int dates(const char **p, ChainDay *d, int8_t *count)
{
    *count = 0;
    while (**p >= '0' && **p <= '9') {
        if (*count >= CHAIN_DAYS) return 0;
        ChainDay *x = &d[(*count)++];
        x->day = (int8_t)number(p);
        if (*(*p)++ != '.') return 0;
        x->month = (int8_t)number(p);
        x->year = 0;
        while (**p == '+') x->year++, (*p)++;
        if (x->day < 1 || x->day > 31 || x->month < 1 || x->month > 12) return 0;
        if (**p != ',') break;
        (*p)++;
    }
    return *count > 0;
}

static int is(char kind, const char *kinds) { return kind && strchr(kinds, kind); }

static int upper(char c) { return c >= 'A' && c <= 'Z'; }

static int source(const char **p, ChainStep *s, int phase)
{
    if (s->srcs >= CHAIN_SRC) return 0;
    ChainSrc *x = &s->src[s->srcs++];
    memset(x, 0, sizeof *x);
    x->tie = -1, x->phase = (int8_t)(phase - 1);
    const char *q = *p;
    if (upper(q[0]) && upper(q[1]) && upper(q[2])) {
        x->kind = 'n';
        memcpy(x->nation, q, 3);
        *p += 3;
        x->count = (int16_t)number(p);
        return x->count > 0;
    }
    x->kind = *(*p)++;
    if (x->kind == 'f') return 1;
    if (is(x->kind, "HXQA")) {
        x->count = (int16_t)number(p);
        if (x->kind == 'A' && **p == '/') {                 /* the West's, then the East's */
            (*p)++;
            x->place = (int8_t)(x->count + 1);              /* the West's count + 1: a mark that it is given */
            x->count = (int16_t)(x->count + number(p));
        }
        return x->count > 0;
    }
    if (!is(x->kind, "wlgbt")) return 0;
    if (**p >= '0' && **p <= '9') x->phase = (int8_t)number(p);
    if (**p == '.') {
        (*p)++;
        if (x->kind == 'w' || x->kind == 'l') x->tie = (int8_t)number(p);
        else x->place = (int8_t)number(p);
    }
    if (**p == 'x') (*p)++, x->count = (int16_t)number(p);
    return x->phase >= 0 && x->phase < phase;
}

static int read_step(const char **p, ChainStep *s, int phase)
{
    memset(s, 0, sizeof *s);
    s->meetings = 2;
    const char *q = skip(*p);
    s->kind = *q++;
    if (!is(s->kind, "KGL")) return 0;
    if (*q == 'W' || *q == 'E') s->zone = *q++;
    s->all = (int16_t)number(&q);
    if (*q == '/') {
        q++;
        s->zone = 'z', s->west = s->all, s->east = (int16_t)number(&q);
        s->all = (int16_t)(s->west + s->east);
    }
    if (s->zone == 'W') s->west = s->all;
    if (s->zone == 'E') s->east = s->all;
    if (s->kind == 'L') s->zone = 'z', s->west = s->east = s->all;
    if (*q == 'x') q++, s->size = (int8_t)number(&q);
    for (q = skip(q); *q && *q != '|' && *q != '&'; q = skip(q)) {
        if (!strncmp(q, "@E:", 3)) {
            q += 3;
            if (!dates(&q, s->day_e, &s->days_e)) return 0;
        } else if (!strncmp(q, "@t", 2)) {         /* F384: the day of each tie */
            q += 2;
            if (!dates(&q, s->tday, &s->tdays)) return 0;
            int first = 0;
            for (int i = 1; i < s->tdays; i++)
                if (s->tday[i].year * 400 + s->tday[i].month * 32 + s->tday[i].day <
                    s->tday[first].year * 400 + s->tday[first].month * 32 + s->tday[first].day) first = i;
            s->day[0] = s->tday[first], s->days = 1;
        } else if (*q == '@') {
            q++;
            if (!dates(&q, s->day, &s->days)) return 0;
        } else if (*q == '<') {
            q++;
            if (!source(&q, s, phase)) return 0;
        } else if (!strncmp(q, "neu", 3)) {
            s->neutral = 1, q += 3;
        } else if (!strncmp(q, "pen", 3)) {
            s->pens = 1, q += 3;
        } else if (!strncmp(q, "nag", 3)) {
            s->no_away = 1, q += 3;
        } else if (!strncmp(q, "sz", 2)) {
            for (q += 2; *q >= '0' && *q <= '9';) {
                if (s->size_count >= CHAIN_SIZES) return 0;
                s->sizes[s->size_count++] = (int8_t)number(&q);
                if (*q == ',') q++;
            }
        } else if (!strncmp(q, "mix", 3)) {
            s->mix = 1, q += 3;
        } else if (!strncmp(q, "res", 3)) {
            s->res = 1, q += 3;
        } else if (!strncmp(q, "ownc", 4)) {
            s->own = 2, q += 4;
        } else if (!strncmp(q, "own", 3)) {
            s->own = 1, q += 3;
        } else if (*q == 'm') {
            q++, s->meetings = (int8_t)number(&q);
        } else if (*q == 'h' || *q == 'T') {
            s->rule = *q++, s->record = (int8_t)number(&q);
        } else if (is(*q, "bBdNnpsxtSDPURcYZFVve")) {
            s->rule = *q++;
        } else {
            return 0;
        }
    }
    *p = q;
    if (s->all < 1 || s->days < 1) return 0;
    if (s->kind == 'K' && s->days > 2) return 0;
    if (s->tdays && (s->kind != 'K' || s->tdays != s->all || s->zone)) return 0;
    if (s->kind != 'K' && s->size < 2) return 0;
    if (s->kind == 'L' && (s->size != 4 || s->days != 8 || (s->days_e && s->days_e != 8))) return 0;
    return !s->size_count || (s->kind == 'G' && s->size_count == s->all);
}

int season_chain_step_clubs(const ChainStep *s, int zone)
{
    if (s->kind == 'K') return 2 * (zone == 'W' ? s->west : zone == 'E' ? s->east : s->all);
    if (s->kind == 'L') return s->all * s->size * (zone ? 1 : 2);
    int n = 0;
    for (int g = 0; g < s->all; g++)
        if (!zone || (zone == 'W') == (g < s->west)) n += s->size_count ? s->sizes[g] : s->size;
    return n;
}

/* The clubs of a zone (0: all) that a source gives. */
static int source_count(const SeasonChain *c, const ChainSrc *x, int zone)
{
    if (is(x->kind, "HXQA")) return zone ? 0 : x->count;
    if (x->tie >= 0) {                  /* 0.8.3 (F420): one tie's club is of that tie's zone (a step with no zone: either) */
        if (!zone) return 1;
        for (int k = 0, t = x->tie; k < c->steps[x->phase]; k++) {
            const ChainStep *s = &c->step[x->phase][k];
            if (s->kind != 'K') continue;
            if (t < s->all) {
                char z = s->zone == 'z' ? (t < s->west ? 'W' : 'E') : s->zone;
                return !z || z == zone;
            }
            t -= s->all;
        }
        return 0;
    }
    int n = 0;
    for (int k = 0; is(x->kind, "wlgbt") && k < c->steps[x->phase]; k++) {
        const ChainStep *s = &c->step[x->phase][k];
        int parts = zone == 'W' ? s->west : zone == 'E' ? s->east : s->all;
        if ((x->kind == 'w' || x->kind == 'l') && s->kind == 'K') n += parts;
        if (x->kind == 'g' && s->kind == 'G') n += parts;
        if (x->kind == 'b' && s->kind == 'G') n += x->count * (zone ? parts > 0 : s->zone ? (s->west > 0) + (s->east > 0) : 1);
        if (x->kind == 't' && s->kind == 'L') n += x->place * (zone ? 1 : 2);
    }
    return n;
}

static int new_clubs(const SeasonChain *c, ChainStep *s)
{
    int named = 0, given = 0, given_w = 0, given_e = 0, open = 0, loose_w = 0, loose_e = 0;
    for (int i = 0; i < s->srcs; i++) {
        const ChainSrc *x = &s->src[i];
        if (x->kind == 'n') named += x->count;
        else if (x->kind == 'f') open = 1;
        else {
            given += source_count(c, x, 0);
            given_w += source_count(c, x, 'W'), given_e += source_count(c, x, 'E');
            if (is(x->kind, "HXQA")) {                      /* a club of either zone: half of the places in each */
                int west = x->place ? x->place - 1 : x->count / 2;
                loose_w += west, loose_e += x->count - west;
            }
        }
    }
    if (!s->zone) {
        s->fresh = (int16_t)(open ? season_chain_step_clubs(s, 0) - given : named);
        return s->fresh >= named && given + s->fresh == season_chain_step_clubs(s, 0);
    }
    int w = season_chain_step_clubs(s, 'W') - given_w, e = season_chain_step_clubs(s, 'E') - given_e;
    if (s->zone == 'W') e = 0;
    if (s->zone == 'E') w = 0;
    if (s->zone != 'W' && s->zone != 'E') w -= loose_w, e -= loose_e;
    s->fresh_w = (int16_t)w, s->fresh_e = (int16_t)e, s->fresh = (int16_t)(w + e);
    if (!named) return w >= 0 && e >= 0;
    int sum = 0, met = w == 0;                      /* slice i1: the nations of the West fill its places, then the East's */
    for (int i = 0; i < s->srcs; i++)
        if (s->src[i].kind == 'n') sum += s->src[i].count, met |= sum == w;
    return met && sum == w + e && w >= 0 && e >= 0;
}

int season_chain_parse(const char *form, SeasonChain *c)
{
    memset(c, 0, sizeof *c);
    const char *p = form;
    int stage = 0;
    for (int ph = 0;; ph++) {
        if (ph >= CHAIN_PHASES) return 0;
        c->phases = ph + 1;
        for (int k = 0;; k++) {
            if (k >= CHAIN_STEPS) return 0;
            ChainStep *s = &c->step[ph][k];
            if (!read_step(&p, s, ph)) return 0;
            c->steps[ph] = k + 1;
            if (!s->srcs && ph) s->src[s->srcs++] = (ChainSrc){.kind = 'w', .tie = -1, .phase = (int8_t)(ph - 1)};
            s->stage = (int16_t)stage;
            s->stages = (int16_t)(s->kind == 'K' ? 1 : s->kind == 'L' ? 2 : s->all);
            stage += s->stages;
            if (*p != '&') break;
            p++;
        }
        for (int k = 0; k < c->steps[ph]; k++)
            if (!new_clubs(c, &c->step[ph][k])) return 0;
        if (!*p) break;
        if (*p++ != '|') return 0;
    }
    c->stages = stage;
    return stage <= CHAIN_STAGES && season_chain_list(c) <= CHAIN_CLUBS;
}

const SeasonChainRow *season_chain_row(const char *file, int y)
{
    const SeasonChainRow *best = NULL;
    for (int i = 0; file && i < season_chain_row_count; i++) {
        const SeasonChainRow *r = &season_chain_rows[i];
        if (!strcmp(r->file, file) && r->from <= y && (!best || r->from > best->from)) best = r;
    }
    return best && best->form ? best : NULL;
}

int season_chain_is_file(const char *file)
{
    for (int i = 0; file && i < season_chain_row_count; i++)
        if (!strcmp(season_chain_rows[i].file, file)) return 1;
    return 0;
}

const SeasonChain *season_chain(const char *file, int y)
{
    static struct { int state; SeasonChain c; } rows[CHAIN_ROWS];       /* one a row, so a pointer stays valid */
    const SeasonChainRow *r = season_chain_row(file, y);
    if (!r || r - season_chain_rows >= CHAIN_ROWS) return NULL;
    SeasonChain *c = &rows[r - season_chain_rows].c;
    int *state = &rows[r - season_chain_rows].state;
    if (!*state) {
        *state = season_chain_parse(r->form, c) ? 1 : -1;
        c->file = r->file, c->from = r->from;
        if (*state < 0) fprintf(stderr, "recomp: club chain: the row of %s %d does not read\n", r->file, r->from);
    }
    return *state > 0 ? c : NULL;
}

int season_chain_list_at(const SeasonChain *c, int phase, int step)
{
    int n = 0;
    for (int ph = 0; ph < c->phases; ph++)
        for (int k = 0; k < c->steps[ph]; k++) {
            if (ph == phase && k == step) return n;
            n += c->step[ph][k].fresh;
        }
    return n;
}

int season_chain_list(const SeasonChain *c) { return season_chain_list_at(c, c->phases, 0); }

void season_chain_form(const SeasonChain *c, char *out, size_t n)
{
    size_t at = 0;
    if (n) out[0] = 0;                  /* CHAIN_FORM_MAX holds every row (ctest) */
#define ADD(...) (at += at < n ? (size_t)snprintf(out + at, n - at, __VA_ARGS__) : 0)
    for (int ph = 0; ph < c->phases; ph++)
        for (int k = 0; k < c->steps[ph]; k++) {
            const ChainStep *s = &c->step[ph][k];
            ADD("%s%c", k ? "&" : ph ? "|" : "", s->kind);
            if (s->zone == 'W' || s->zone == 'E') ADD("%c", s->zone);
            if (s->zone == 'z' && s->kind != 'L') ADD("%d/%d", s->west, s->east);
            else ADD("%d", s->all);
            int level = season_chain_step_level(c, ph, s);
            if (s->kind == 'K')
                ADD("x%d%s%s%s", s->days, level & 2 ? "e" : "", s->days == 2 && !(level & 4) ? "a" : "", s->neutral ? "c" : "");
            else ADD("x%dm%d", s->size, s->kind == 'L' ? 1 : s->meetings);
            for (int i = 0; i < s->size_count; i++) ADD("%c%d", i ? ',' : 'z', s->sizes[i]);
            if (s->rule) ADD("%c", s->rule);
            if (s->rule == 'h' || s->rule == 'T') ADD("%d", s->record);
            ADD("%s%s%s", s->mix ? "^" : "", s->res ? "#" : "", s->own == 2 ? "==" : s->own ? "=" : "");
            for (int i = 0; i < s->srcs; i++)
                if (s->src[i].kind == 'A' && s->src[i].place)
                    ADD("A%d/%d", s->src[i].place - 1, s->src[i].count - s->src[i].place + 1);
                else if (is(s->src[i].kind, "HXQA")) ADD("%c%d", s->src[i].kind, s->src[i].count);
                else if (s->src[i].kind == 'l' && s->src[i].tie >= 0) ADD("l%d.%d", s->src[i].phase, s->src[i].tie);
                else if (s->src[i].kind == 'l') ADD("l");
                else if (is(s->src[i].kind, "gt")) ADD("%c%d", s->src[i].kind, s->src[i].place);
                else if (s->src[i].kind == 'n') ADD("%s%d", s->src[i].nation, s->src[i].count);
                else if (s->src[i].kind == 'f') ADD("f");
                else if (s->src[i].kind == 'w') {
                    /* the winners of the phase before need no mark when they are the only source */
                    if (s->src[i].tie >= 0) ADD("w%d.%d", s->src[i].phase, s->src[i].tie);
                    else if (s->srcs > 1 || s->src[i].phase != ph - 1) ADD("w%d", s->src[i].phase);
                } else if (s->src[i].kind == 'b') ADD("b%d,%d", s->src[i].place, s->src[i].count);
        }
#undef ADD
}

int season_chain_step_level(const SeasonChain *c, int phase, const ChainStep *s)
{
    int level = season_chain_level(c->file, c->from, s->days, phase == c->phases - 1 && s->all == 1);
    if (s->pens) level &= ~2;
    if (s->no_away && s->days == 2) level |= 4;
    return level;
}

int season_chain_mark_free(uint32_t mark, uint32_t own, uint32_t lib, uint32_t sud, uint32_t qual)
{
    return mark == own || (mark != lib && mark != sud && mark != qual);
}

int season_chain_empty_places(const char *file)
{
    return file && (!strcmp(file, "asia_club_champ") || !strcmp(file, "new_acl_two") ||
                    !strcmp(file, "new_sudamericana") || !strcmp(file, "new_liber_qual"));
}

int season_chain_nation_places(const SeasonChain *c, int n, int *at, const char **code, int max)
{
    int m = 0;
    for (int ph = c ? c->phases - 1 : -1; ph >= 0; ph--)
        for (int k = c->steps[ph] - 1; k >= 0; k--) {
            const ChainStep *s = &c->step[ph][k];
            int p = season_chain_list_at(c, ph, k);
            for (int i = 0; i < s->srcs; i++) {
                const ChainSrc *x = &s->src[i];
                if (x->kind != 'n') continue;
                for (int j = 0; j < x->count && p < n; j++, p++) {
                    if (m >= max) return m;
                    at[m] = p, code[m++] = x->nation;
                }
            }
        }
    return m;
}

int season_chain_fill_gaps(uint32_t *out, const int *at, const char *const *code, int places, ChainNextClub next,
                           void *ctx, uint32_t *used, int *un, int max)
{
    int filled = 0;
    for (int k = 0; k < places && *un < max; k++) {
        if (out[at[k]]) continue;
        uint32_t club = next(code[k], used, *un, ctx);
        if (!club) continue;
        out[at[k]] = used[(*un)++] = club;
        filled++;
    }
    return filled;
}

int season_chain_seat(int tie)
{
    static const int8_t seat[8] = {0, 4, -1, 3, 1, -1, -1, 2};
    return tie >= 0 && tie < 8 ? seat[tie] : -1;
}

void season_chain_record_add(ChainRecord *r, int goals, int against, int away_match)
{
    r->points += goals > against ? 3 : goals == against;
    r->diff += goals - against;
    r->goals += goals;
    if (away_match) r->away += goals;
}

int season_chain_record_cmp(const ChainRecord *a, const ChainRecord *b)
{
    if (a->points != b->points) return a->points > b->points ? 1 : -1;
    if (a->diff != b->diff) return a->diff > b->diff ? 1 : -1;
    if (a->goals != b->goals) return a->goals > b->goals ? 1 : -1;
    return a->away != b->away ? (a->away > b->away ? 1 : -1) : 0;
}

long season_chain_abs(const ChainDay *d, int y)
{
    int yy = y + d->year, day = d->day;
    if (d->month == 2 && day == 29 && !((yy % 4 == 0 && yy % 100) || yy % 400 == 0)) day = 28;
    return season_abs_day(yy, d->month, day);
}

/* ---- The league stage ---- */

int season_chain_league(int columns, ChainRandom rnd, void *ctx, int8_t home[8][8], int8_t away[8][8])
{
    int order[8];
    if (columns != 3 && columns != 4) return 0;
    for (int i = 0; i < 8; i++) order[i] = i;
    for (int i = 7; i > 0; i--) {
        int j = rnd(i + 1, ctx);
        if (j < 0) return 0;
        int t = order[i];
        order[i] = order[j], order[j] = t;
    }
    for (int d = 0; d < 8; d++) {
        int x = order[d], at = 0;
        if (columns == 4) {
            /* A and C against B and D: a Latin square of 8; A hosts B, B hosts C, C hosts D and D hosts A. */
            for (int r = 0; r < 8; r++) {
                int col = (r + x) % 8, a = r < 4 ? r : 8 + r - 4, b = col < 4 ? 4 + col : 12 + col - 4;
                int a_home = (a / 4 + 1) % 4 == b / 4;
                home[d][at] = (int8_t)(a_home ? a : b), away[d][at++] = (int8_t)(a_home ? b : a);
            }
            continue;
        }
        /* Columns in pairs of clubs: pair i of A meets pair j of B, the other pair of A pair k of C, and the other
         * pairs of B and C meet. The 8 days are the 8 choices of i, j and k. A hosts B, C hosts A, B hosts C. */
        int i = x & 1, j = x >> 1 & 1, k = x >> 2 & 1;
        for (int q = 0; q < 2; q++) {
            home[d][at] = (int8_t)(2 * i + q), away[d][at++] = (int8_t)(4 + 2 * j + (q ^ k));
            home[d][at] = (int8_t)(8 + 2 * k + (q ^ j)), away[d][at++] = (int8_t)(2 * (1 - i) + q);
            home[d][at] = (int8_t)(4 + 2 * (1 - j) + q), away[d][at++] = (int8_t)(8 + 2 * (1 - k) + (q ^ i));
        }
    }
    return 2 * columns;
}

int season_chain_circle(int n, ChainRandom rnd, void *ctx, int8_t home[8][8], int8_t away[8][8], int *days, int *most)
{
    int order[16], m = n + n % 2, rounds = m - 1 < 8 ? m - 1 : 8, a_day = n / 2;
    if (n < 2 || n > 15) return 0;
    for (int i = 0; i < 16; i++) order[i] = i < n ? i : -1;         /* -1 the free place of an odd count */
    for (int i = n - 1; i > 0; i--) {
        int j = rnd(i + 1, ctx);
        if (j < 0) return 0;
        int t = order[i];
        order[i] = order[j], order[j] = t;
    }
    for (int d = 0; d < rounds; d++) {
        int at = 0;
        for (int i = 0; i < m / 2; i++) {               /* the circle: place m - 1 stays, the others turn */
            int x = i == 0 ? m - 1 : (d + i) % (m - 1), y = i == 0 ? d : (d + m - 1 - i) % (m - 1);
            int a = order[x], b = order[y];
            if (a < 0 || b < 0) continue;
            int first = i == 0 ? d % 2 : i % 2;
            home[d][at] = (int8_t)(first ? a : b), away[d][at++] = (int8_t)(first ? b : a);
        }
    }
    *days = rounds;
    *most = n % 2 ? rounds - 1 : rounds;                /* an odd count: a free day for a club on each match day */
    return a_day;
}

/* ---- The pairing ---- */

typedef struct {
    char rule;
    int zones, n, strict;
    const int *nation, *group, *count;
    const char *zone, *seeded;
    int *partner, steps;
    ChainRandom rnd;
    void *ctx;
} Pairing;

static int may_meet(const Pairing *p, int a, int b)
{
    if (p->rule == 'x' ? p->zone[a] == p->zone[b] : p->zones && p->zone[a] != p->zone[b]) return 0;
    if (p->rule == 's' && p->seeded[a] == p->seeded[b]) return 0;
    if (is(p->rule, "SDRY") && (a < p->n / 2) == (b < p->n / 2)) return 0;
    if (!p->strict) return 1;
    if (is(p->rule, "nSD") && p->nation[a] == p->nation[b]) return 0;
    if (p->rule == 'p' && p->nation[a] == p->nation[b] && p->count[a] == 2) return 0;
    if (p->rule == 'N' && p->nation[a] != p->nation[b]) return 0;
    return !((p->rule == 's' || p->rule == 'n') && p->group[a] >= 0 && p->group[a] == p->group[b]);
}

static int match_rest(Pairing *p)
{
    if (++p->steps > 200000) return 0;
    int best = -1, best_c = 1000;                   /* the club with the fewest free partners first */
    for (int a = 0; a < p->n; a++) {
        if (p->partner[a] >= 0) continue;
        int c = 0;
        for (int b = 0; b < p->n; b++) c += b != a && p->partner[b] < 0 && may_meet(p, a, b);
        if (c < best_c) best = a, best_c = c;
    }
    if (best < 0) return 1;
    int cand[CHAIN_CLUBS], c = 0;
    for (int b = 0; b < p->n; b++)
        if (b != best && p->partner[b] < 0 && may_meet(p, best, b)) cand[c++] = b;
    while (c > 0) {
        int i = p->rnd(c, p->ctx);
        if (i < 0) return 0;
        int b = cand[i];
        cand[i] = cand[--c];
        p->partner[best] = b, p->partner[b] = best;
        if (match_rest(p)) return 1;
        p->partner[best] = p->partner[b] = -1;
    }
    return 0;
}

int season_chain_pairs(char rule, int zones, int legs, int n, const int *nation, const char *zone, const int *group,
                       int strict, ChainRandom rnd, void *ctx, int *out)
{
    int partner[CHAIN_CLUBS], k = 0;
    if (n < 2 || n > CHAIN_CLUBS || n % 2) return 0;
    if (rule == 'T') {                              /* a fixed bracket: the winners of tie 1 and the last tie meet */
        for (int i = 0; i < n / 2; i++) out[2 * i] = i, out[2 * i + 1] = n - 1 - i;
        return 1;
    }
    if (rule == 'V' || rule == 'v' || rule == 'e') {        /* the bracket of seeds: seed i + 1 against seed n - i */
        int o[CHAIN_CLUBS];
        for (int i = 0; i < n; i++) o[i] = i;
        for (int part = 0; part < (rule == 'e' ? 1 : 2); part++) {
            int lo = part * (n / 2), hi = rule == 'e' ? n : lo + n / 2;
            for (int i = hi - 1; i > lo; i--) {
                int j = rnd(i - lo + 1, ctx);
                if (j < 0) return 0;
                int t = o[i];
                o[i] = o[lo + j], o[lo + j] = t;
            }
        }
        for (int i = 0; i < n / 2; i++) {
            int a = o[i], b = o[n / 2 + i], first = i % 2;      /* V: the first half has the even seeds, tie 2 seed 2 */
            if (rule == 'v' && (first = rnd(2, ctx)) < 0) return 0;
            int high = first ? a : b, low = first ? b : a;
            out[2 * i] = legs == 2 ? low : high, out[2 * i + 1] = legs == 2 ? high : low;
        }
        return 1;
    }
    if (rule == 'b' || rule == 'B' || rule == 'h' || rule == 'c') {
        for (int i = 0; i < n; i++) out[i] = rule == 'B' ? i ^ 1 : i;
        return 1;
    }
    if (rule == 't' && n && !zone[0]) {             /* no zones: the first source against the last */
        for (int i = 0; i < n / 2; i++)
            out[k++] = legs == 2 ? n - 1 - i : i, out[k++] = legs == 2 ? i : n - 1 - i;
        return 1;
    }
    if (rule == 'd' || rule == 'Z') {                              /* first against last; the first at home in the deciding leg */
        for (int i = 0; i < n / 2; i++)
            out[k++] = legs == 2 ? n - 1 - i : i, out[k++] = legs == 2 ? i : n - 1 - i;
        return 1;
    }
    if (rule == 't') {                              /* by zone: first against last in the order of the sources */
        for (int z = 0; z < 2; z++) {
            int idx[CHAIN_CLUBS], m = 0;
            for (int i = 0; i < n; i++)
                if (zone[i] == (z ? 'E' : 'W')) idx[m++] = i;
            if (m % 2) return 0;
            for (int i = 0; i < m / 2; i++) {
                int hi = idx[i], lo = idx[m - 1 - i];
                out[k++] = legs == 2 ? lo : hi, out[k++] = legs == 2 ? hi : lo;
            }
        }
        return k == n;
    }
    for (int i = 0; i < n; i++) partner[i] = -1;
    /* Rule s: the first half of the sources, with zones the first half of each zone. */
    char seeded[CHAIN_CLUBS];
    for (int i = 0; i < n; i++) {
        int place = 0, all = 0;
        for (int j = 0; j < n; j++)
            if (!zones || zone[j] == zone[i]) all++, place += j < i;
        seeded[i] = (char)(place < all / 2);
    }
    int count[CHAIN_CLUBS];                         /* rule p: the clubs of each club's nation in the step */
    for (int i = 0; i < n; i++) {
        count[i] = 0;
        for (int j = 0; j < n; j++) count[i] += nation[j] == nation[i];
    }
    Pairing p = {rule, zones, n, strict, nation, group, count, zone, seeded, partner, 0, rnd, ctx};
    if (!match_rest(&p)) return 0;
    for (int a = 0; a < n; a++) {
        int b = partner[a];
        if (b < a) continue;                        /* a is first in the sources: the seeded club of rule s */
        int home = a, away = b;
        if (rule == 's' || rule == 'S' || rule == 'R' || rule == 'Y') {
            if (legs == 2) home = b, away = a;
        } else {
            int i = rnd(2, ctx);
            if (i < 0) return 0;
            if (i == 1) home = b, away = a;
        }
        out[k++] = home, out[k++] = away;
    }
    return k == n;
}

/* ---- The dates of the Copa Libertadores ---- */

int season_liber_dates(int y, ChainDay group[6], ChainDay ko[4][2])
{
    const SeasonLiberDates *best = NULL;
    for (int i = 0; i < season_liber_row_count; i++)
        if (season_liber_rows[i].year <= y && (!best || season_liber_rows[i].year > best->year)) best = &season_liber_rows[i];
    if (!best) return 0;
    const char *p = best->days;
    ChainDay d[CHAIN_DAYS];
    int8_t n;
    if (!dates(&p, d, &n) || n != 6) return 0;
    memcpy(group, d, 6 * sizeof d[0]);
    for (int r = 0; r < 4; r++) {
        if (*p++ != ' ' || !dates(&p, d, &n) || n > 2) return 0;
        ko[r][0] = d[0], ko[r][1] = d[1];
        if (n == 1) ko[r][1].day = 0;
    }
    return *p == 0;
}
