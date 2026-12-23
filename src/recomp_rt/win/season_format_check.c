/* The format check of a format file (Bosman Editor slice G4): season_format_check.h. The rules are those of
 * tools/seasons/make_format_table.py check_file, the reference that tests/seasons/format_check_agree.py compares this
 * code with; a change to one is a change to both. */
#include "season_format_check.h"
#include "season_format_db.h"
#include "season_rules.h"
#include "season_nation.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define NOT_PLAYED "not played in the game"     /* make_format_table.py NOT_PLAYED */

/* FNV-1a 64 of the fields, joined by 0x1f (make_format_table.py shape_hash). */
static uint64_t fnv(uint64_t h, const char *s)
{
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) h = (h ^ *p) * 0x100000001b3ull;
    return h;
}

uint64_t season_format_shape_hash(const char *comp_file, const char *playoffs, const char *playoffs_text,
                                  const char *split, const char *split_text, const char *calendar, int held,
                                  int not_played, int unknown, int clubs_unknown)
{
    const char *texts[] = {comp_file, playoffs, playoffs_text, split, split_text, calendar};
    const int flags[] = {held, not_played, unknown, clubs_unknown};
    uint64_t h = 0xcbf29ce484222325ull;
    for (int i = 0; i < 6; i++) {
        if (i) h = (h ^ 0x1f) * 0x100000001b3ull;
        h = fnv(h, texts[i] ? texts[i] : "");
    }
    for (int i = 0; i < 4; i++) {
        h = (h ^ 0x1f) * 0x100000001b3ull;
        h = (h ^ (unsigned char)(flags[i] ? '1' : '0')) * 0x100000001b3ull;
    }
    return h;
}

static int digits(const char *s, int n)
{
    for (int i = 0; i < n; i++)
        if (s[i] < '0' || s[i] > '9') return 0;
    return 1;
}

const char *season_format_calendar(const char *id, const char *real_season)
{
    for (int i = 0; id && i < season_format_short_transition_count; i++)
        if (!strcmp(id, season_format_short_transitions[i])) return "transition";
    const char *rs = real_season ? real_season : "";
    size_t n = strlen(rs);
    if (n == 4 && digits(rs, 4)) return "calendar";
    /* \d{4}[/\u2013-]\d{2}: the en dash is 3 bytes in UTF-8 */
    if (n == 7 && digits(rs, 4) && (rs[4] == '/' || rs[4] == '-') && digits(rs + 5, 2)) return "split";
    if (n == 9 && digits(rs, 4) && !memcmp(rs + 4, "\xe2\x80\x93", 3) && digits(rs + 7, 2)) return "split";
    return "transition";
}

int season_format_text_playoff(const char *text)
{
    /* play-?offs?|play-?outs?|promoci[oó]n|barrage|test match|third division final round, without case */
    static const char *const words[] = {"playoff", "play-off", "playout", "play-out", "promocion", "promoci\xc3\xb3n",
                                        "promoci\xc3\x93n", "barrage", "test match", "third division final round"};
    if (!text || !*text) return 0;
    size_t n = strlen(text);
    char *low = malloc(n + 1);
    if (!low) return 0;
    for (size_t i = 0; i <= n; i++) low[i] = (text[i] >= 'A' && text[i] <= 'Z') ? (char)(text[i] - 'A' + 'a') : text[i];
    int hit = 0;
    for (size_t k = 0; k < sizeof words / sizeof words[0] && !hit; k++) hit = strstr(low, words[k]) != NULL;
    free(low);
    return hit;
}

/* ---- shape keys (make_format_table.py parse_key, same, same_form) ---- */

#define MAX_PIECES 24
typedef struct {
    const char *word;   /* points into Key.buf */
    int has;            /* 1: a value */
    int num;            /* the count, for a word other than form */
    const char *text;   /* the value of form, into Key.buf; no length limit, as the 1of: forms run to some 700 bytes */
} Piece;
typedef struct {
    char *buf;          /* the key's own copy, cut into words; free with key_free */
    const char *structure;
    Piece p[MAX_PIECES];
    int n;
} Key;

static int all_digits(const char *s)
{
    if (!*s) return 0;
    for (; *s; s++)
        if (*s < '0' || *s > '9') return 0;
    return 1;
}

static Piece *piece(Key *k, const char *word)
{
    for (int i = 0; i < k->n; i++)
        if (!strcmp(k->p[i].word, word)) return &k->p[i];
    return NULL;
}

static void drop(Key *k, const char *word)
{
    for (int i = 0; i < k->n; i++)
        if (!strcmp(k->p[i].word, word)) {
            k->p[i] = k->p[--k->n];
            return;
        }
}

static void key_free(Key *k)
{
    free(k->buf);
    k->buf = NULL;
}

/* 0 when out of memory. */
static int parse_key(const char *text, Key *k)
{
    memset(k, 0, sizeof *k);
    size_t len = strlen(text);
    k->buf = malloc(len + 1);
    if (!k->buf) return 0;
    memcpy(k->buf, text, len + 1);
    k->structure = "";
    int first = 1;
    for (char *p = k->buf; *p; ) {
        while (*p == ' ') p++;
        if (!*p) break;
        char *w = p;
        char *e = strchr(p, ' ');
        if (e) {
            *e = 0;
            p = e + 1;
        } else {
            p += strlen(p);
        }
        if (first) {
            k->structure = w;
            first = 0;
            continue;
        }
        char *colon = strchr(w, ':');
        const char *val = colon ? colon + 1 : "";
        if (colon) *colon = 0;
        Piece *q = piece(k, w);             /* a word twice: the last counts, as in a dict */
        if (!q) {
            if (k->n >= MAX_PIECES) continue;
            q = &k->p[k->n++];
        }
        memset(q, 0, sizeof *q);
        q->word = w;
        q->text = "";
        if (!strcmp(w, "form")) {
            q->has = *val != 0;
            q->text = val;
        } else if (all_digits(val)) {
            q->has = 1;
            q->num = atoi(val);
        }
    }
    return 1;
}

static int is_playoff_word(const char *w)
{
    static const char *const words[] = {"ladder", "playout", "europe", "group", "final", "title", "tiebreak", "unread",
                                        "form"};
    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++)
        if (!strcmp(w, words[i])) return 1;
    return 0;
}

/* 1 when the sep list holds the item s of n bytes. */
static int in_list_n(const char *list, const char *s, size_t n, char sep)
{
    for (const char *p = list; ; ) {
        const char *e = strchr(p, sep);
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len == n && !memcmp(p, s, n)) return 1;
        if (!e) return 0;
        p = e + 1;
    }
}

static int in_list(const char *list, const char *s, char sep) { return in_list_n(list, s, strlen(s), sep); }

/* Each item of the "|" list a is in b. */
static int list_within(const char *a, const char *b)
{
    for (const char *p = a; ; ) {
        const char *e = strchr(p, '|');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (!in_list_n(b, p, len, '|')) return 0;
        if (!e) return 1;
        p = e + 1;
    }
}

static int same_form(const char *table, const char *game)
{
    if (!strncmp(table, "1of:", 4)) return in_list(table + 4, game, '|');
    return list_within(game, table) && list_within(table, game);
}

/* A copy of the form without the items that start with "q:" (drop_q 1) or that are "q:real" (drop_q 2). NULL when
 * out of memory; free it. */
static char *form_without(const char *form, int drop_q)
{
    char *out = malloc(strlen(form) + 1);
    if (!out) return NULL;
    size_t len = 0;
    out[0] = 0;
    for (const char *p = form; ; ) {
        const char *e = strchr(p, '|');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        int skip = drop_q == 1 ? !strncmp(p, "q:", 2) : (n == 6 && !strncmp(p, "q:real", 6));
        if (!skip) {
            if (len) out[len++] = '|';
            memcpy(out + len, p, n);
            len += n;
            out[len] = 0;
        }
        if (!e) break;
        p = e + 1;
    }
    return out;
}

static int same_keys(Key *t, Key *g);

int season_format_same(const char *table, const char *game)
{
    Key t = {0}, g = {0};
    int ok = parse_key(table, &t) && parse_key(game, &g) ? same_keys(&t, &g) : 0;
    key_free(&t);
    key_free(&g);
    return ok;
}

static int same_keys(Key *tk, Key *gk)
{
    Key t = *tk, g = *gk;       /* the pieces point into the bufs that the caller frees */
    if (!strcmp(t.structure, "cup") || !strcmp(t.structure, "comp")) {
        drop(&g, "ladder");
        drop(&g, "playout");
    } else if (strcmp(t.structure, "gap") && strcmp(t.structure, g.structure)) {
        return 0;
    }
    if (piece(&t, "unread")) {
        for (int i = t.n - 1; i >= 0; i--)
            if (is_playoff_word(t.p[i].word)) t.p[i] = t.p[--t.n];
        for (int i = g.n - 1; i >= 0; i--)
            if (is_playoff_word(g.p[i].word)) g.p[i] = g.p[--g.n];
    }
    if (t.n != g.n) return 0;
    for (int i = 0; i < t.n; i++)
        if (!piece(&g, t.p[i].word)) return 0;
    Piece *tf = piece(&t, "form"), *gf = piece(&g, "form");
    if (gf && gf->has && !strcmp(gf->text, "late:cancelled") && tf && tf->has && !strncmp(tf->text, "late:", 5))
        return 1;
    if (gf && gf->has && in_list(gf->text, "q:real", '|') && tf && tf->has && strstr(tf->text, "q:")) {
        char *a = form_without(tf->text, 1), *b = form_without(gf->text, 2);
        int ok = a && b && same_form(a, b);
        free(a);
        free(b);
        return ok;
    }
    for (int i = 0; i < t.n; i++) {
        const Piece *x = &t.p[i], *y = piece(&g, x->word);
        if (!x->has) continue;
        if (strcmp(x->word, "form")) {
            if (y->has && y->num == x->num) continue;
            return 0;
        }
        if (y->has && !strcmp(x->text, y->text)) continue;
        if (y->has && in_list(x->text, y->text, '/')) continue;
        if (y->has && same_form(x->text, y->text)) continue;
        return 0;
    }
    return 1;
}

/* ---- the checks ---- */

static int cmp_shape(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, ((const SeasonFormatShape *)b)->id);
}

static const SeasonFormatShape *shape_of_id(const char *id)
{
    return bsearch(&id, season_format_shapes, (size_t)season_format_shape_count, sizeof *season_format_shapes,
                   cmp_shape);
}

static int cap_of(const char *file)
{
    for (int i = 0; i < season_format_cap_count; i++)
        if (!strcmp(season_format_caps[i].file, file)) return season_format_caps[i].cap;
    return 0;
}

/* The key of the shape texts (by their hash) of a league row of file in season, for up and down texts that name a
 * play-off or not (reading: up + 2 * down), or NULL when no league row of the table holds those texts. */
static const char *key_of_texts(const char *file, uint64_t hash, int season, int reading)
{
    int lo = 0, hi = season_format_text_count;
    while (lo < hi) {                       /* the first entry of the file and hash */
        int mid = (lo + hi) / 2;
        const SeasonFormatTexts *t = &season_format_texts[mid];
        int c = strcmp(t->file, file);
        if (c < 0 || (c == 0 && t->hash < hash)) lo = mid + 1;
        else hi = mid;
    }
    for (int i = lo; i < season_format_text_count; i++) {
        const SeasonFormatTexts *t = &season_format_texts[i];
        if (t->hash != hash || strcmp(t->file, file)) break;
        if (t->first <= season && season <= t->last) return t->key[reading];
    }
    return NULL;
}

typedef struct {
    SeasonFormatFault fn;
    void *ctx;
    int n;
} Out;

#if defined(__GNUC__)
__attribute__((format(printf, 5, 6)))
#endif
static void fault(Out *o, int line, const char *id, const char *code, const char *fmt, ...)
{
    char text[600];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    o->n++;
    if (o->fn) o->fn(o->ctx, line, id && *id ? id : "-", code, text);
}

static int same_tier(const SeasonRule *a, const SeasonRule *b)
{
    if (a->tier >= 0 || b->tier >= 0) return a->tier == b->tier;
    if (a->tier != b->tier) return 0;
    return a->tier != SEASON_TIER_OTHER || !strcmp(a->tier_code, b->tier_code);
}

static int count_of(int v) { return v > 0 ? v : 0; }

/* The checks of one file of row r (line of the file), the nth row of its competition in its season. */
static void check_file_of_row(Out *o, const SeasonRule *r, int line, const char *file, int files, int nth)
{
    int s = season_rules_structure_season(file, r->season);
    const SeasonRule *t = season_rules_table_row(file, s, nth);
    if (!t) return;
    if (!same_tier(r, t))
        fault(o, line, r->id, "tier", "tier %s, but the game plays %s at tier %s", r->tier_code, file, t->tier_code);
    const SeasonFormatShape *tf = shape_of_id(t->id);
    if (files > 1 || !tf) return;
    int clubs = r->clubs, cap = cap_of(file);
    const char *plural = clubs == 1 ? "" : "s";
    if (clubs >= 0 && clubs < 2) fault(o, line, r->id, "size", "%d club%s: a league needs 2 or more", clubs, plural);
    if (clubs >= 0 && cap && clubs > cap)
        fault(o, line, r->id, "cap", "%d club%s, more than the %d that %s holds", clubs, plural, cap, file);
    /* The shape key of the row (make_format_table.py file_row_shape): not_held and not_played first, else that of the
     * table's league row of the file with the same shape texts. */
    int held = !(r->clubs == SEASON_RULE_NOT_HELD || !strcmp(r->format, "not_held"));
    int not_played = r->notes && strstr(r->notes, NOT_PLAYED) != NULL;
    uint64_t h = season_format_shape_hash(file, r->playoffs, r->playoffs_text, r->split, r->split_text,
                                          season_format_calendar(r->id, r->real_season),
                                          held, not_played,
                                          !strcmp(r->playoffs, "unknown") ||
                                              (r->up == SEASON_RULE_UNKNOWN && r->down == SEASON_RULE_UNKNOWN),
                                          r->clubs == SEASON_RULE_UNKNOWN);
    int reading = season_format_text_playoff(r->up_text) + 2 * season_format_text_playoff(r->down_text);
    const char *key = !held ? "not_held" : not_played ? "not_played" : key_of_texts(file, h, r->season, reading);
    if (!key)
        fault(o, line, r->id, "text", "the play-off, split and season texts of %s are those of no row of the rules "
              "table: the game does not know the shape they ask for", file);
    else if (!season_format_same(key, tf->key))
        fault(o, line, r->id, "shape", "its shape %s is not the shape %s that the game plays from %d (row %s)", key,
              tf->key, t->season, t->id);
    if (clubs < 0) return;
    int direct = count_of(r->up) + count_of(r->down);
    if (direct > clubs || tf->up_last > clubs || (tf->exact && direct + tf->up_n + tf->down_n > clubs))
        fault(o, line, r->id, "places", "%d club%s cannot hold the promotion and relegation places of %s", clubs, plural,
              file);
    if (tf->zones && clubs != tf->zones)
        fault(o, line, r->id, "zones", "%d club%s, but %s plays zones of %d", clubs, plural, file, tf->zones);
    if (tf->split && clubs > tf->split)
        fault(o, line, r->id, "split", "%d club%s, but the split of %s holds %d", clubs, plural, file, tf->split);
}

/* ---- created competitions (version 3, G6-2) ---- */

/* 1 when comp_file is one key user_ and 1 to SEASON_USER_KEY_MAX lower-case letters, digits or _. */
static int user_key_ok(const char *comp_file)
{
    size_t n = strlen(SEASON_USER_PREFIX), len = strlen(comp_file);
    if (strncmp(comp_file, SEASON_USER_PREFIX, n) || len <= n || len > n + SEASON_USER_KEY_MAX) return 0;
    for (const char *p = comp_file + n; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_')) return 0;
    return 1;
}

typedef struct {
    const SeasonRule *r;
    int line;
    int ok;              /* a good key */
    int to;              /* the last season of the row: the season before the next row of its key, else the last */
    int first;           /* the first row of its key (an index of this list) */
    int place;           /* its key's record in the database (G6-2 record check), -1 for none */
} UserRow;

static int is_league(const SeasonRule *r) { return r->tier >= 0; }

static int same_text(const char *a, const char *b) { return !strcmp(a ? a : "", b ? b : ""); }

/* The checks of the rows of created competitions that count (codes user, size, cap; with a database also name and
 * record). make_format_table.py check_user is the reference. */
static void check_user(Out *o, const SeasonFormatDb *db)
{
    int n = season_rules_formats_file_rows(), m = 0;
    UserRow *u = calloc((size_t)n + 1, sizeof *u);
    if (!u) {
        fault(o, 0, "-", "file", "no memory");
        return;
    }
    for (int i = 0; i < n; i++) {
        int line, counts;
        const SeasonRule *r = season_rules_formats_file_row(i, &line, &counts);
        if (!r || !counts || !season_rules_user_file(r->comp_file)) continue;
        u[m].r = r;
        u[m].line = line;
        u[m].ok = user_key_ok(r->comp_file);
        u[m].place = -1;
        m++;
    }
    for (int k = 0; k < m; k++) {
        u[k].to = SEASON_RULE_LAST;
        u[k].first = k;
        for (int j = 0; j < m; j++) {
            if (!u[j].ok || !u[k].ok || strcmp(u[j].r->comp_file, u[k].r->comp_file)) continue;
            if (u[j].r->season > u[k].r->season && u[j].r->season - 1 < u[k].to) u[k].to = u[j].r->season - 1;
            if (j < u[k].first) u[k].first = j;
        }
    }
    int keys = 0;
    for (int k = 0; k < m; k++) {
        const SeasonRule *r = u[k].r;
        int line = u[k].line;
        if (!u[k].ok) {
            fault(o, line, r->id, "user", "comp_file %s: a created competition is named by one key, user_ and 1 to %d "
                  "lower-case letters, digits or _", r->comp_file, SEASON_USER_KEY_MAX);
            continue;
        }
        const UserRow *f = &u[u[k].first];
        if (u[k].first == k && ++keys > SEASON_USER_MAX) {
            fault(o, line, r->id, "user", "%s: a file holds at most %d created competitions", r->comp_file,
                  SEASON_USER_MAX);
            continue;
        }
        if (season_rules_nation_top_tier(r->nation, SEASON_RULE_FIRST, SEASON_RULE_LAST) < 0)
            fault(o, line, r->id, "user", "the rules table holds no nation rules and league of the nation %s", r->nation);
        else if (is_league(r)) {
            int top = season_rules_nation_top_tier(r->nation, r->season, u[k].to);
            if (r->tier <= top)
                fault(o, line, r->id, "user", "tier %d: a created league plays below every league of %s, which plays "
                      "a league at tier %d in a season of this row", r->tier, r->nation, top);
        }
        if (!is_league(r) && r->tier != SEASON_TIER_CUP)
            fault(o, line, r->id, "user", "tier %s: a created competition is a cup (tier cup) or a league (a number)",
                  r->tier_code);
        else if (f != &u[k] && is_league(f->r) != is_league(r) &&
                 (is_league(f->r) || f->r->tier == SEASON_TIER_CUP))
            fault(o, line, r->id, "user", "%s is a %s in its first row: a created competition stays a cup or a league",
                  r->comp_file, is_league(f->r) ? "league" : "cup");
        for (int j = 0; j < k; j++)
            if (u[j].ok && u[j].r->season == r->season && !strcmp(u[j].r->comp_file, r->comp_file)) {
                fault(o, line, r->id, "user", "%s has two rows in %d", r->comp_file, r->season);
                break;
            }
        if (!*r->record)
            fault(o, line, r->id, "user", "a created competition names its record in the database (column record)");
        else if (f != &u[k] && !same_text(f->r->record, r->record))
            fault(o, line, r->id, "user", "record %s, but the first row of %s names %s: every row of a created "
                  "competition names one record", r->record, r->comp_file, f->r->record);
        if (is_league(r)) {
            int plain = (r->up == 0 || r->up == SEASON_RULE_NA) && (r->down == 0 || r->down == SEASON_RULE_NA) &&
                        (!strcmp(r->playoffs, "na") || !strcmp(r->playoffs, "none")) &&
                        (!strcmp(r->split, "na") || !strcmp(r->split, "none"));
            if (!plain)
                fault(o, line, r->id, "user", "a created league has no promotion, relegation, play-off or split: up and "
                      "down 0 or na, playoffs and split na or none");
            if (r->clubs >= 0 && r->clubs < 2)
                fault(o, line, r->id, "size", "%d club%s: a league needs 2 or more", r->clubs, r->clubs == 1 ? "" : "s");
            else if (r->clubs > SEASON_USER_LEAGUE_CAP)
                fault(o, line, r->id, "cap", "%d clubs, more than the %d that a created league holds", r->clubs,
                      SEASON_USER_LEAGUE_CAP);
            else if (r->clubs < 0 && r->clubs != SEASON_RULE_NOT_HELD)
                fault(o, line, r->id, "user", "clubs %s: a created league gives its clubs as a number, or not_held",
                      r->clubs == SEASON_RULE_NA ? "na" : r->clubs == SEASON_RULE_UNKNOWN ? "unknown" : "a code");
            for (int j = 0; j < k; j++) {
                const SeasonRule *q = u[j].r;
                if (!u[j].ok || !strcmp(q->comp_file, r->comp_file) || !is_league(q) || q->tier != r->tier ||
                    strcmp(q->nation, r->nation) || q->season > u[k].to || r->season > u[j].to)
                    continue;
                fault(o, line, r->id, "user", "tier %d: the created league %s of %s plays at that tier in a season of "
                      "this row", r->tier, q->comp_file, r->nation);
                break;
            }
        }
        if (!db) continue;
        /* The checks that need the database: once for each key, at its first row that counts, and the clubs of each
         * league row. */
        char rec[SEASON_FORMAT_DB_NAME], nat[SEASON_FORMAT_DB_NAME];
        int rec_ok = *r->record && season_format_cp1252(r->record, rec, sizeof rec);
        if (u[k].first == k) {
            if (rec_ok && season_format_db_refused(db, rec))
                fault(o, line, r->id, "name", "record %s: the game finds a competition of its own by that name",
                      r->record);
            int nation = season_format_cp1252(r->nation, nat, sizeof nat) ? season_format_db_nation(db, nat) : -1;
            int found = 0, place = -1;
            for (int i = 0; rec_ok && nation >= 0 && i < db->nrecords; i++)
                if (db->records[i].nation == nation && !strcmp(db->records[i].name, rec)) {
                    found++;
                    if (place < 0) place = db->records[i].place;
                }
            if (*r->record && !found)
                fault(o, line, r->id, "record", "the database holds no competition record %s of %s", r->record,
                      r->nation);
            else if (found > 1)
                fault(o, line, r->id, "record", "the database holds %d competition records %s of %s", found, r->record,
                      r->nation);
            else if (found) {
                u[k].place = place;
                for (int j = 0; j < k; j++)
                    if (u[j].first == j && u[j].place == place) {
                        fault(o, line, r->id, "record", "record %s of %s is the record of %s too", r->record, r->nation,
                              u[j].r->comp_file);
                        u[k].place = -1;
                        break;
                    }
            }
            if (u[k].place >= 0 && is_league(r)) {
                int total = db->club_comps + db->nrecords;
                for (int c = 0; c < db->nclubs; c++)
                    if (db->club_division[c] == u[k].place && db->club_tag[c] >= 0 && db->club_tag[c] < total &&
                        db->club_tag[c] != u[k].place) {
                        fault(o, line, r->id, "record", "the club %s of %s is also in the division of record %d (club "
                              "+0x60): a created league takes clubs of no other division", db->club_names[c],
                              r->record, db->club_tag[c]);
                        break;
                    }
            }
        } else {
            u[k].place = f->place;
        }
        if (u[k].place >= 0 && is_league(r) && is_league(f->r) && r->clubs >= 0) {
            int have = 0;
            for (int c = 0; c < db->nclubs; c++) have += db->club_division[c] == u[k].place;
            if (have < r->clubs)
                fault(o, line, r->id, "record", "%d clubs, but the database holds %d club%s of record %s", r->clubs,
                      have, have == 1 ? "" : "s", r->record);
        }
    }
    free(u);
}

int season_format_check_applied(const SeasonFormatDb *db, SeasonFormatFault fn, void *ctx)
{
    Out o = {fn, ctx, 0};
    int n = season_rules_formats_file_rows();
    for (int i = 0; i < n; i++) {
        int line, counts;
        const SeasonRule *r = season_rules_formats_file_row(i, &line, &counts);
        if (!r || !counts || !strcmp(r->comp_file, "new") || season_rules_user_file(r->comp_file)) continue;
        /* A nation row (version 2, G5): the reader checked its values; the game holds foreign player rules for the
         * nations of season_nation_table.c only (the rules objects of TRANSFER_MANAGER, season_kind_nation.c). */
        if (!strcmp(r->comp_file, "na")) {
            if (!season_nation_find(r->nation)) {
                fault(&o, line, r->id, "nation", "the game holds no foreign player rules for the nation %s", r->nation);
                continue;
            }
            /* A match squad number changes only a limit of the kind that the game's own rule of the nation sets
             * (season_nation_squad_kind), so the check refuses a number that the game never uses for the nation: a
             * foreign limit where the rule holds none, a non-EU limit where the rule holds no limit at all. For a nation
             * with a foreign limit, squad_non_eu counts in the seasons whose squad_foreign is none, in the table or the
             * file (season_nation_squad_record); the check does not fold the seasons, so it takes the number. */
            int kind = season_nation_squad_kind(r->nation);
            if (r->squad_foreign >= 0 && kind != SEASON_NATION_KIND_FOREIGN)
                fault(&o, line, r->id, "kind", "squad_foreign %d: the game's match squad rule of %s holds no foreign player "
                      "limit", r->squad_foreign, r->nation);
            if (r->squad_non_eu >= 0 && !kind)
                fault(&o, line, r->id, "kind", "squad_non_eu %d: the game's match squad rule of %s holds no limit",
                      r->squad_non_eu, r->nation);
            continue;
        }
        /* The rows of a competition and season are its stages, in order: the nth is checked against the nth row of
         * the table's season (the Irish season of 2002 and its transition row). */
        int nth = 0;
        for (int j = 0; j < i; j++) {
            int cj;
            const SeasonRule *q = season_rules_formats_file_row(j, NULL, &cj);
            nth += q && cj && q->season == r->season && !strcmp(q->comp_file, r->comp_file);
        }
        int files = 1;
        for (const char *p = r->comp_file; *p; p++) files += *p == ';';
        for (const char *p = r->comp_file; *p; ) {
            const char *e = strchr(p, ';');
            size_t len = e ? (size_t)(e - p) : strlen(p);
            char file[128];
            if (len && len < sizeof file) {
                memcpy(file, p, len);
                file[len] = 0;
                check_file_of_row(&o, r, line, file, files, nth);
            }
            if (!e) break;
            p = e + 1;
        }
    }
    check_user(&o, db);
    return o.n;
}

int season_format_check(const char *text, size_t len, int year, const SeasonFormatDb *db, SeasonFormatFault fn,
                        void *ctx)
{
    char why[300];
    if (season_rules_formats_apply(text, len, year, 1, why, sizeof why) < 0) {
        int line = 0;
        const char *reason = why;
        if (!strncmp(why, "line ", 5)) {
            line = atoi(why + 5);
            const char *c = strstr(why, ": ");
            if (c) reason = c + 2;
        }
        Out o = {fn, ctx, 0};
        fault(&o, line, "-", "file", "%s", reason);
        return 1;
    }
    int n = season_format_check_applied(db, fn, ctx);
    season_rules_formats_clear();
    return n;
}

static void report_line(void *ctx, int line, const char *id, const char *code, const char *text)
{
    FILE *out = ctx;
    fprintf(out, "fault\t%d\t%s\t%s\t", line, id, code);
    for (const char *p = text; *p; p++) fputc(*p == '\t' || *p == '\n' || *p == '\r' ? ' ' : *p, out);
    fputc('\n', out);
}

int season_format_report(FILE *out, const char *text, size_t len, int year, const SeasonFormatDb *db)
{
    fprintf(out, "#bosman-format-check\t1\n");
    int n = season_format_check(text, len, year, db, report_line, out);
    fprintf(out, "result\t%s\t%d\n", n ? "refused" : "pass", n);
    fflush(out);
    return n;
}
