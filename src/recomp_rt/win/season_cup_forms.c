/* The pure part of the new cups' forms (season_cup_forms.h, 0.7.4 slice 26). */
#include "season_cup_forms.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int season_cup_form_is(const char *file)
{
    for (int i = 0; file && i < season_cup_form_row_count; i++)
        if (!strcmp(season_cup_form_rows[i].file, file)) return 1;
    return 0;
}

const CupFormRow *season_cup_form_row(const char *file, int edition)
{
    const CupFormRow *best = NULL;
    for (int i = 0; file && i < season_cup_form_row_count; i++) {
        const CupFormRow *r = &season_cup_form_rows[i];
        if (strcmp(r->file, file) || r->from > edition) continue;
        if (!best || r->from > best->from) best = r;
    }
    return best;
}

int season_cup_form_fresh(const CupFormSrc *s) { return strchr("DOURTSNFH", s->kind) != NULL; }

/* ---- The parser ---- */

static int fail(char *err, size_t n, const char *what, const char *word)
{
    if (err && n) snprintf(err, n, "%s: %s", what, word);
    return 0;
}

static int parse_days(const char *w, CupFormStep *s)
{
    while (*w) {
        char *end;
        long d = strtol(w, &end, 10);
        if (*end != '.' || d < 1 || d > 31 || s->days >= CUP_FORM_DAYS) return 0;
        long m = strtol(end + 1, &end, 10);
        if (m < 1 || m > 12) return 0;
        int y = 0;
        while (*end == '+' || *end == '-') y += *end++ == '+' ? 1 : -1;
        s->day[s->days].day = (int8_t)d;
        s->day[s->days].month = (int8_t)(m - 1);
        s->day[s->days++].year = (int8_t)y;
        if (!*end) return 1;
        if (*end != ',') return 0;
        w = end + 1;
    }
    return 0;
}

/* The end of a source: "n" (D O T), ".4" (F) and ":d" (F S N). */
static int parse_tail(const char *end, CupFormSrc *x)
{
    if (strchr("DOT", x->kind) && *end == 'n') x->now = 1, end++;
    if (x->kind == 'F' && *end == '.') {
        if (end[1] < '1' || end[1] > '4') return 0;
        x->level = (int8_t)(end[1] - '0'), end += 2;
    }
    if (strchr("FSN", x->kind) && *end == ':') {
        if (end[1] < 'a' || end[1] > 'z') return 0;
        x->label = end[1], end += 2;
    }
    return !*end;
}

static int parse_src(const char *w, int step, CupFormSrc *x)
{
    memset(x, 0, sizeof *x);
    x->kind = *w++;
    x->group = -1;
    char *end = NULL;
    switch (x->kind) {
    case 'w':
    case 'l':
        x->step = (int8_t)(*w ? strtol(w, &end, 10) - 1 : step - 1);
        return x->step >= 0 && x->step < step && (!end || !*end);
    case 'g':
    case 'b':
        x->step = (int8_t)(strtol(w, &end, 10) - 1);
        if (*end != '.' || x->step < 0 || x->step >= step) return 0;
        x->from = (int16_t)strtol(end + 1, &end, 10);
        if (x->from < 1) return 0;
        if (x->kind == 'b') {
            if (*end != 'x') return 0;
            x->count = (int16_t)strtol(end + 1, &end, 10);
            return x->count > 0 && !*end;
        }
        if (*end == '.') x->group = (int8_t)(strtol(end + 1, &end, 10) - 1);
        return !*end;
    case 'D':
    case 'O':
    case 'U':
    case 'R':
    case 'T':
        x->step = (int8_t)strtol(w, &end, 10);
        if (x->step < 1 || x->step > 3) return 0;
        if (*end != '.') return parse_tail(end, x);
        x->from = (int16_t)strtol(end + 1, &end, 10);
        if (*end != '-') return 0;
        x->to = (int16_t)strtol(end + 1, &end, 10);
        return x->from >= 1 && x->to >= x->from && parse_tail(end, x);
    case 'S':
    case 'N':
        while (*w >= 'A' && *w <= 'Z') {
            if (w[1] < 'A' || w[1] > 'Z' || w[2] != '.' || x->state_count >= CUP_FORM_STATES) return 0;
            x->states[x->state_count][0] = w[0];
            x->states[x->state_count++][1] = w[1];
            w += 3;
        }
        x->count = (int16_t)strtol(w, &end, 10);
        return x->count > 0 && x->state_count > 0 && parse_tail(end, x);
    case 'F':
        x->count = (int16_t)strtol(w, &end, 10);
        return x->count > 0 && parse_tail(end, x);
    case 'H':
        return !*w;
    case 'C':
        if (!*w || strlen(w) >= sizeof x->file) return 0;
        snprintf(x->file, sizeof x->file, "%s", w);
        return 1;
    }
    return 0;
}

/* The match days that a group stage needs. */
static int days_of(const CupFormStep *s)
{
    int rr = s->size % 2 ? s->size : s->size - 1;
    if (s->kind == 'C') return s->size * s->meetings;
    if (s->kind == 'Z') return rr * s->meetings + (s->size % 2 ? 0 : 1);
    return rr * s->meetings;
}

static int parse_first(const char *w, CupFormStep *s, char *err, size_t n)
{
    char *end;
    s->kind = *w;
    if (!strchr("KGCZS", *w)) return fail(err, n, "kind", w);
    if (*w == 'K') {
        s->clubs = (int16_t)strtol(w + 1, &end, 10);
        if (*end || s->clubs < 2 || s->clubs % 2 || s->clubs > CUP_FORM_ROUND) return fail(err, n, "clubs", w);
        s->stages = 1;
        return 1;
    }
    s->groups = (int8_t)strtol(w + 1, &end, 10);
    if (*end != 'x') return fail(err, n, "groups", w);
    s->size = (int8_t)strtol(end + 1, &end, 10);
    if (*end || s->groups < 1 || s->groups > CUP_FORM_GROUPS || s->size < 2) return fail(err, n, "size", w);
    s->clubs = (int16_t)(s->groups * s->size);
    if (s->kind == 'G' ? s->size > CUP_FORM_GROUP_CLUBS : s->clubs > CUP_FORM_TABLE_CLUBS) return fail(err, n, "size", w);
    if (s->kind == 'C' && s->groups % 2) return fail(err, n, "an odd count of groups", w);
    if (s->kind == 'Z' && s->groups != 2) return fail(err, n, "groups", w);
    if (s->kind == 'S' && s->groups != 1) return fail(err, n, "groups", w);
    s->stages = s->kind == 'G' ? s->groups : 1;
    return 1;
}

static int parse_word(const char *w, int i, CupFormStep *s)
{
    if (*w == '@') return parse_days(w + 1, s);
    if (*w == '<') return s->srcs < CUP_FORM_SRC && parse_src(w + 1, i, &s->src[s->srcs]) && ++s->srcs;
    if (*w == 'n') {
        char *end;
        long c = strtol(w + 1, &end, 10);
        if (*end || c < 2 || c > s->clubs) return 0;
        s->real = (int16_t)c;
        return 1;
    }
    if (*w == 'c') {
        char *end;
        s->code = (int16_t)strtol(w + 1, &end, 10);
        return !*end && s->code > 0;
    }
    if (!strcmp(w, "win")) s->title = 1;
    else if (!strcmp(w, "m1") || !strcmp(w, "m2")) s->meetings = (int8_t)(w[1] - '0');
    else if (!strcmp(w, "P")) s->level = CUP_LEVEL_P;
    else if (!strcmp(w, "E")) s->level = CUP_LEVEL_E;
    else if (!strcmp(w, "A")) s->level = CUP_LEVEL_A;
    else if (!strcmp(w, "AE")) s->level = CUP_LEVEL_AE;
    else if (!strcmp(w, "B")) s->level = CUP_LEVEL_B;
    else if (*w == 'p' && w[1] && strchr("sdorwqtfgnamzyv", w[1]) && !w[2]) s->pair = w[1];
    else if (!strcmp(w, "hn") || !strcmp(w, "hs") || !strcmp(w, "ha") || !strcmp(w, "hl") || !strcmp(w, "hf"))
        s->home = w[1];
    else return 0;
    return 1;
}

static int parse_step(char *text, int i, CupFormStep *s, char *err, size_t n)
{
    memset(s, 0, sizeof *s);
    s->meetings = 1;
    for (char *w = strtok(text, " "); w; w = strtok(NULL, " ")) {
        if (!s->kind) {
            if (!parse_first(w, s, err, n)) return 0;
        } else if (!parse_word(w, i, s)) {
            return fail(err, n, "word", w);
        }
    }
    if (!s->kind) return fail(err, n, "step", "empty");
    if (!s->real) s->real = s->clubs;
    if (!s->days) return fail(err, n, "step", "no dates");
    if (s->kind == 'K' && s->days > 2) return fail(err, n, "step", "more than two legs");
    if (s->kind != 'K' && s->days < days_of(s)) return fail(err, n, "step", "too few match days");
    if (!s->srcs) {
        if (i == 0) return fail(err, n, "step", "no source");
        s->src[0].kind = 'w';
        s->src[0].step = (int8_t)(i - 1);
        s->src[0].group = -1;
        s->srcs = 1;
    }
    return 1;
}

int season_cup_form_parse(const char *text, CupForm *out, char *err, size_t n)
{
    static char buf[4096];
    memset(out, 0, sizeof *out);
    if (!text || strlen(text) >= sizeof buf) return fail(err, n, "form", "length");
    snprintf(buf, sizeof buf, "%s", text);
    char *at = buf;
    while (at) {
        char *bar = strchr(at, '|');
        if (bar) *bar = 0;
        if (out->steps >= CUP_FORM_STEPS) return fail(err, n, "form", "steps");
        CupFormStep *s = &out->step[out->steps];
        if (!parse_step(at, out->steps, s, err, n)) return 0;
        s->stage = (int8_t)out->stages;
        out->stages += s->stages;
        out->steps++;
        at = bar ? bar + 1 : NULL;
    }
    if (out->stages > CUP_FORM_STAGES) return fail(err, n, "form", "stages");
    const CupFormStep *last = &out->step[out->steps - 1];
    if (last->kind == 'K' ? last->clubs != 2 : last->groups != 1) return fail(err, n, "form", "no final");
    return 1;
}

const CupForm *season_cup_form_at(const char *file, int edition, int late)
{
    static CupForm *forms[256][2];
    const CupFormRow *r = season_cup_form_row(file, edition);
    if (!r || !r->form) return NULL;
    int i = (int)(r - season_cup_form_rows);
    late = late && r->late;
    if (i >= 256) return NULL;
    if (!forms[i][late]) {
        char err[120] = "";
        CupForm *f = malloc(sizeof *f);
        if (!f) return NULL;
        if (!season_cup_form_parse(late ? r->late : r->form, f, err, sizeof err)) {
            fprintf(stderr, "recomp: cup forms: %s %d: %s\n", r->file, r->from, err);
            free(f);
            return NULL;
        }
        forms[i][late] = f;
    }
    return forms[i][late];
}

const CupForm *season_cup_form(const char *file, int edition) { return season_cup_form_at(file, edition, 0); }

/* ---- The real clubs by name ---- */

char season_cup_form_nation(const char *file)
{
    static const struct { const char *prefix; char nation; } t[] = {
        {"new_arg_", 'A'}, {"new_aus_", 'U'}, {"new_bra_", 'B'}, {"new_fin_", 'F'}};
    for (size_t i = 0; file && i < sizeof t / sizeof t[0]; i++)
        if (!strncmp(file, t[i].prefix, strlen(t[i].prefix))) return t[i].nation;
    return 0;
}

int season_cup_form_club(char nation, const char *name)
{
    size_t n = name ? strlen(name) : 0;
    for (int i = 0; n && i < season_cup_form_club_count; i++) {
        if (season_cup_form_clubs[i].nation != nation) continue;
        for (const char *p = season_cup_form_clubs[i].names; p; p = strchr(p, ';')) {
            p += *p == ';';
            if (!strncmp(p, name, n) && (!p[n] || p[n] == ';')) return i;
        }
    }
    return -1;
}

int season_cup_form_names(const char *file, int edition, char label, int club)
{
    for (int i = 0; club >= 0 && i < season_cup_form_entry_count; i++) {
        const CupFormEntry *e = &season_cup_form_entries[i];
        if (e->edition != edition || (label && e->label != label) || strcmp(e->file, file)) continue;
        for (int k = 0; k < e->count; k++)
            if (e->clubs[k] == club) return 1;
    }
    return 0;
}

int season_cup_form_named(const char *file, int edition, char label, int *out, int max)
{
    int n = 0;
    for (int i = 0; i < season_cup_form_entry_count; i++) {
        const CupFormEntry *e = &season_cup_form_entries[i];
        if (e->edition != edition || (label && e->label != label) || strcmp(e->file, file)) continue;
        for (int k = 0; k < e->count && n < max; k++) {
            int in = 0;
            for (int j = 0; j < n && !in; j++) in = out[j] == e->clubs[k];
            if (!in) out[n++] = e->clubs[k];
        }
    }
    return n;
}

int season_cup_form_together(const char *file, int a, int b)
{
    int n = 0;
    for (int i = 0; a >= 0 && b >= 0 && i < season_cup_form_entry_count; i++) {
        const CupFormEntry *e = &season_cup_form_entries[i];
        int in = 0;
        if (strcmp(e->file, file)) continue;
        for (int k = 0; k < e->count; k++) in |= e->clubs[k] == a ? 1 : e->clubs[k] == b ? 2 : 0;
        n += in == 3;
    }
    return n;
}

void season_cup_form_step_key(const CupFormStep *s, char *out, size_t n)
{
    static const char *const levels[] = {"E", "P", "A", "AE", "B"};
    char pair[2] = {s->pair, 0}, real[8] = "";
    if (s->real != s->clubs) snprintf(real, sizeof real, "n%d", s->real);
    if (s->kind == 'K') snprintf(out, n, "K%d%sl%d%s%s", s->clubs, real, s->days, levels[(int)s->level], pair);
    else snprintf(out, n, "%c%dx%d%sm%d", s->kind, s->groups, s->size, real, s->meetings);
}

int season_cup_form_plan(const CupForm *f, const int *fresh, CupFormPlan *out)
{
    int won[CUP_FORM_STEPS] = {0};
    out->stages = 0;
    for (int i = 0; i < f->steps; i++) {
        const CupFormStep *s = &f->step[i];
        int n = fresh[i];
        for (int x = 0; x < s->srcs; x++) {
            const CupFormSrc *src = &s->src[x];
            if (src->kind == 'w') n += won[src->step];
            if (src->kind == 'l') n += out->slot[src->step] < 0 ? 0 : season_cup_form_ties(f->step[src->step].clubs, out->clubs[src->step]);
            if (src->kind == 'g') n += src->group >= 0 ? 1 : f->step[src->step].groups;
            if (src->kind == 'b') n += src->count;
            if (src->kind == 'C') n++;
        }
        if (n > s->real) n = s->real;
        out->clubs[i] = n;
        out->slot[i] = out->stages;
        if (s->kind == 'K' && n <= s->clubs / 2) {
            out->slot[i] = -1;
            won[i] = n;
            continue;
        }
        won[i] = s->kind == 'K' ? n - season_cup_form_ties(s->clubs, n) : 0;
        out->stages += s->stages;
    }
    return out->stages;
}

int season_cup_form_can_play(const CupForm *f, const int *fresh, int n)
{
    CupFormPlan plan;
    season_cup_form_plan(f, fresh, &plan);
    for (int i = 0; i < f->steps; i++) {
        const CupFormStep *s = &f->step[i];
        int c = plan.clubs[i];
        if (s->kind == 'G' ? c < 2 * s->groups || 2 * c < s->real : s->kind != 'K' && c < s->real) return 0;
    }
    if (f->steps < 1 || plan.slot[f->steps - 1] < 0) return 0;
    return n >= 4 || f->step[0].src[0].kind == 'C';
}

int season_cup_form_region(const CupFormStep *s, CupFormSrc *out)
{
    memset(out, 0, sizeof *out);
    out->kind = 'S';
    for (int x = 0; x < s->srcs; x++) {
        const CupFormSrc *src = &s->src[x];
        if (src->kind != 'S') continue;
        for (int i = 0; i < src->state_count; i++) {
            int in = 0;
            for (int j = 0; j < out->state_count && !in; j++) in = !strcmp(out->states[j], src->states[i]);
            if (in || out->state_count >= CUP_FORM_STATES) continue;
            memcpy(out->states[out->state_count++], src->states[i], 3);
        }
    }
    return out->state_count > 1 ? out->state_count : 0;
}

int season_cup_form_stage_year(long first, int edition)
{
    int y, m, d;
    season_cup_form_date(first, &y, &m, &d);
    return y < edition ? y : edition;
}

int season_cup_form_leave_out(uint8_t *list, int count, int step, const uint32_t *out, int n)
{
    int kept = 0;
    for (int i = 0; i < count; i++) {
        uint8_t *e = list + 6 * i;
        uint32_t club = (uint32_t)e[0] | (uint32_t)e[1] << 8 | (uint32_t)e[2] << 16 | (uint32_t)e[3] << 24;
        int gone = 0;
        for (int k = 0; k < n && !gone && (e[4] & 31) == step + 1; k++) gone = out[k] == club;
        if (gone) continue;
        if (kept != i) memmove(list + 6 * kept, e, 6);
        kept++;
    }
    return kept;
}

int season_cup_form_ties(int want, int have)
{
    if (have < 2) return 0;
    if (have >= want) return want / 2;
    int ties = have - want / 2;
    return ties < 1 ? 1 : ties;
}

/* ---- Match lists ---- */

int season_cup_form_group_of(char kind, int groups, int i) { return kind == 'S' ? 0 : i % groups; }

static int add(CupFormList *l, int d, int h, int a)
{
    if (d >= CUP_FORM_DAYS || l->matches[d] >= CUP_FORM_TABLE_CLUBS / 2) return 0;
    l->home[d][l->matches[d]] = (int8_t)h;
    l->away[d][l->matches[d]++] = (int8_t)a;
    return 1;
}

/* A round robin of n clubs (the circle), from day `first`; with an odd n the club that rests each day goes to rest[].
 * Returns its days. */
static int round_robin(CupFormList *l, const int *id, int n, int first, int flip, int *rest)
{
    int m = n + n % 2, ok = 1;
    for (int d = 0; d < m - 1; d++) {
        if (rest) rest[d] = -1;
        for (int k = 0; k < m / 2; k++) {
            int a = k == 0 ? m - 1 : (d + k) % (m - 1);
            int b = k == 0 ? d : (d + m - 1 - k) % (m - 1);
            if (a >= n) {
                if (rest) rest[d] = id[b];
                continue;
            }
            int home = ((k == 0 ? d : k) + flip) % 2;
            ok &= home ? add(l, first + d, id[a], id[b]) : add(l, first + d, id[b], id[a]);
        }
    }
    return ok ? m - 1 : 0;
}

int season_cup_form_list(char kind, int n, int groups, int meetings, CupFormList *out)
{
    static int id[CUP_FORM_GROUPS][CUP_FORM_TABLE_CLUBS];
    int count[CUP_FORM_GROUPS] = {0};
    memset(out, 0, sizeof *out);
    if (n < 2 || n > CUP_FORM_TABLE_CLUBS || groups < 1 || groups > CUP_FORM_GROUPS) return 0;
    for (int i = 0; i < n; i++) {
        int g = season_cup_form_group_of(kind, groups, i);
        id[g][count[g]++] = i;
    }
    if (kind == 'S') {
        for (int m = 0; m < meetings; m++) {
            int d = round_robin(out, id[0], n, out->days, m, NULL);
            if (!d) return 0;
            out->days += d;
        }
        return out->days;
    }
    if (kind == 'C') {
        for (int g = 0; g + 1 < groups; g += 2) {
            /* The two groups as the sides of a bipartite plan: day d pairs place k with place k + d. A side of fewer
             * clubs rests one. The home side turns with the day, so a club is at home on about half of its days. */
            int side = count[g] > count[g + 1] ? count[g] : count[g + 1];
            for (int d = 0; d < side * meetings; d++) {
                for (int k = 0; k < side; k++) {
                    int j = (k + d) % side;
                    if (k >= count[g] || j >= count[g + 1]) continue;
                    int home = (d % side + d / side) % 2;
                    if (!(home ? add(out, d, id[g][k], id[g + 1][j]) : add(out, d, id[g + 1][j], id[g][k]))) return 0;
                }
                if (d + 1 > out->days) out->days = d + 1;
            }
        }
        return out->days;
    }
    if (kind == 'Z') {
        /* Two groups of one size. With an odd size the two clubs that rest on a day meet each other, so each club plays
         * one match against the other group (13 clubs: 13 days). With an even size the groups meet on one more day. */
        int r0[CUP_FORM_DAYS], r1[CUP_FORM_DAYS], ok = 1;
        if (groups != 2 || count[0] != count[1]) return 0;
        for (int m = 0; m < meetings; m++) {
            int d = round_robin(out, id[0], count[0], out->days, m, r0);
            if (!d || round_robin(out, id[1], count[1], out->days, m, r1) != d) return 0;
            for (int k = 0; m == 0 && count[0] % 2 && k < d; k++)
                ok &= k % 2 ? add(out, out->days + k, r0[k], r1[k]) : add(out, out->days + k, r1[k], r0[k]);
            out->days += d;
        }
        if (count[0] % 2 == 0) {
            for (int k = 0; k < count[0]; k++)
                ok &= k % 2 ? add(out, out->days, id[0][k], id[1][k]) : add(out, out->days, id[1][k], id[0][k]);
            out->days++;
        }
        return ok ? out->days : 0;
    }
    return 0;
}

/* ---- Days (the civil calendar) ---- */

#define TO_2000 730425L         /* 1 March 0000 to 1 January 2000 */

long season_cup_form_abs(const CupFormDay *d, int edition)
{
    int y = edition + d->year, m = d->month + 1;
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d->day - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - TO_2000;
}

void season_cup_form_date(long abs, int *year, int *month, int *day)
{
    long z = abs + TO_2000, era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    int m = (int)(mp < 10 ? mp + 3 : mp - 9);
    *day = (int)(doy - (153 * mp + 2) / 5 + 1);
    *month = m - 1;
    *year = (int)(yoe + era * 400) + (m <= 2);
}

char season_cup_form_aus_zone(const char *federation, const char *name)
{
    static const struct { const char *code; char zone; } fed[] = {
        {"NSW", 'E'}, {"NNSW", 'E'}, {"ACT", 'E'}, {"QLD", 'N'}, {"NT", 'N'}, {"VIC", 'S'}, {"TAS", 'S'}, {"SA", 'W'},
        {"WA", 'W'}};
    static const struct { const char *prefix; char zone; } club[] = {
        {"Central Coast Mariners", 'E'}, {"Macarthur", 'E'}, {"Sydney FC", 'E'}, {"Western Sydney", 'E'},
        {"Newcastle Jets", 'E'}, {"Brisbane Roar", 'N'}, {"Melbourne City", 'S'}, {"Wellington Phoenix", 'S'},
        {"Western United", 'S'}, {"Auckland FC", 'S'}, {"Adelaide United", 'W'}, {"Melbourne Victory", 'W'},
        {"Perth Glory", 'W'}};
    for (size_t i = 0; name && i < sizeof club / sizeof club[0]; i++)
        if (!strncmp(name, club[i].prefix, strlen(club[i].prefix))) return club[i].zone;
    for (size_t i = 0; federation && i < sizeof fed / sizeof fed[0]; i++)
        if (!strcmp(federation, fed[i].code)) return fed[i].zone;
    return 0;
}

int season_cup_form_aus_nz(const char *name)
{
    return name && (!strncmp(name, "Wellington Phoenix", 18) || !strncmp(name, "Auckland FC", 11));
}

#define KIND_MAX 8
int season_cup_form_kind_pairs(char rule, int n, const int *kind, int (*rnd)(int, void *), void *ctx, int *out)
{
    int list[KIND_MAX][CUP_FORM_CLUBS], count[KIND_MAX] = {0}, rest[CUP_FORM_CLUBS], left = 0, at = 0;
    if (n % 2 || n > CUP_FORM_CLUBS) return 0;
    for (int i = 0; i < n; i++) {
        int k = kind[i] < 0 || kind[i] >= KIND_MAX ? KIND_MAX - 1 : kind[i];
        list[k][count[k]++] = i;
    }
    for (int k = 0; k < KIND_MAX; k++)                 /* a drawn order in each kind */
        for (int i = count[k] - 1; i > 0; i--) {
            int j = rnd(i + 1, ctx), t = list[k][i];
            list[k][i] = list[k][j], list[k][j] = t;
        }
    if (rule == 'a') {
        while (count[0] && count[2]) out[at++] = list[0][--count[0]], out[at++] = list[2][--count[2]];
        while (count[0]) list[1][count[1]++] = list[0][--count[0]];
    }
    for (int k = 0; k < KIND_MAX; k++) {
        while (count[k] >= 2) out[at++] = list[k][--count[k]], out[at++] = list[k][--count[k]];
        if (count[k]) rest[left++] = list[k][--count[k]];
    }
    for (int i = left - 1; i > 0; i--) {
        int j = rnd(i + 1, ctx), t = rest[i];
        rest[i] = rest[j], rest[j] = t;
    }
    for (int i = 0; i < left; i++) out[at++] = rest[i];
    return at == n;
}
