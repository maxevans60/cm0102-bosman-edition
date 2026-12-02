/* The list of real new players and its rules, without game memory (real_players_rule.h). */
#include "real_players_rule.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- The files ---- */

#define MAX_ROWS 100000

static int fault_at(RealFault *f, int line, const char *why)
{
    f->line = line;
    f->why = why;
    return -1;
}

/* The fields of the line at *at, split at tabs. Moves *at to the next line. 0 for a wrong count or no line end. */
static int fields(char **at, char **out, int n)
{
    char *p = *at, *end = strchr(p, '\n');
    if (!end) return 0;
    *end = 0;
    *at = end + 1;
    int k = 0;
    for (;;) {
        if (k == n) return 0;
        out[k++] = p;
        p = strchr(p, '\t');
        if (!p) return k == n;
        *p++ = 0;
    }
}

/* The two head lines. Returns the count of rows or -1. */
static int head(char **at, const char *name, const char *columns, RealFault *f)
{
    char *h[3], *end = NULL;
    if (!fields(at, h, 3) || strcmp(h[0], name) || strcmp(h[1], "1"))
        return fault_at(f, 1, "not a list of version 1");
    long n = strtol(h[2], &end, 10);
    if (end == h[2] || *end || n < 0 || n > MAX_ROWS) return fault_at(f, 1, "a wrong row count");
    end = strchr(*at, '\n');
    if (!end || strlen(columns) != (size_t)(end - *at) || memcmp(*at, columns, strlen(columns)))
        return fault_at(f, 2, "the columns are not those of version 1");
    *at = end + 1;
    return (int)n;
}

static int number(const char *s, int lo, int hi, int *out)
{
    int v = 0;
    if (!*s) return 0;
    for (; *s; s++) {
        if (*s < '0' || *s > '9' || v > 100000) return 0;
        v = v * 10 + (*s - '0');
    }
    *out = v;
    return v >= lo && v <= hi;
}

static int hex(const char *s, uint8_t *out, int n)
{
    for (int i = 0; i < 2 * n; i++) {
        int d = s[i] >= '0' && s[i] <= '9' ? s[i] - '0' : s[i] >= 'a' && s[i] <= 'f' ? s[i] - 'a' + 10 : -1;
        if (d < 0) return 0;
        out[i / 2] = (uint8_t)(i & 1 ? out[i / 2] << 4 | d : d);
    }
    return !s[2 * n];
}

static int born(const char *s, RealPlayer *r)
{
    /* The first day of each month, as the game's table 0x9b8448 (a year without 29 February). */
    static const int start[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    static const int length[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    char y[5], m[3], d[3];
    int month, day;
    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return 0;
    snprintf(y, sizeof y, "%.4s", s);
    snprintf(m, sizeof m, "%.2s", s + 5);
    snprintf(d, sizeof d, "%.2s", s + 8);
    if (!number(y, 1900, 2100, &r->born_year) || !number(m, 1, 12, &month) || !number(d, 1, length[month - 1], &day))
        return 0;
    r->born_day = start[month - 1] + day - 1;
    return 1;
}

static int name_fits(const char *s) { return strlen(s) < REAL_NAME; }

int real_players_parse(char *text, RealPlayer **rows, RealFault *f)
{
    char *at = text, *c[17];
    int n = head(&at, "#bosman-real-players",
                 "id\tentry\tfirst\tsecond\tcommon\tborn\tnation\tnation2\tclub\tclub_nation\tentry_ca\tpa\tattr_ca\t"
                 "max_ca\tpositions\tattributes\tmental", f);
    if (n < 0) return -1;
    RealPlayer *out = calloc((size_t)n + 1, sizeof *out);
    if (!out) return fault_at(f, 0, "no memory");
    const char *why = NULL;
    int i = 0;
    for (; i < n && !why; i++) {
        RealPlayer *r = &out[i];
        int id, max_ca;
        if (!fields(&at, c, 17)) { why = "a wrong number of columns"; break; }
        for (int k = 2; k <= 9; k++)
            if (!name_fits(c[k])) why = "a name of more than 50 bytes";
        if (!number(c[0], i, i, &id) || !number(c[1], 2002, 3000, &r->entry)) why = "a wrong number or season";
        if (!born(c[5], r)) why = "a wrong birth date";
        if (!number(c[10], 1, 200, &r->entry_ca) || !number(c[11], 1, 200, &r->pa) ||
            !number(c[12], 1, 200, &r->attr_ca) || !number(c[13], 1, 200, &max_ca))
            why = "a wrong ability";
        if (!hex(c[14], r->positions, REAL_POSITIONS) || !hex(c[15], r->attributes, REAL_ATTRIBUTES) ||
            !hex(c[16], r->mental, REAL_MENTAL))
            why = "wrong bytes";
        if (!*c[3] && !*c[4]) why = "no name";
        r->key = real_player_key(c[2], c[3], c[4], c[5]);
        r->first = c[2], r->second = c[3], r->common = c[4], r->nation = c[6], r->nation2 = c[7];
        r->club = c[8], r->club_nation = c[9];
        if (why) break;
    }
    if (!why && *at) why = "more rows than line 1 says", i = n;
    if (why) {
        free(out);
        return fault_at(f, i + 3, why);
    }
    *rows = out;
    return n;
}

int real_clubs_parse(char *text, RealClub **rows, RealFault *f)
{
    char *at = text, *c[3];
    int n = head(&at, "#bosman-real-player-clubs", "club\tclub_nation\tother_names", f);
    if (n < 0) return -1;
    RealClub *out = calloc((size_t)n + 1, sizeof *out);
    if (!out) return fault_at(f, 0, "no memory");
    for (int i = 0; i < n; i++) {
        if (!fields(&at, c, 3)) {
            free(out);
            return fault_at(f, i + 3, "a wrong number of columns");
        }
        out[i] = (RealClub){c[0], c[1], c[2]};
    }
    *rows = out;
    return n;
}

int real_nations_parse(char *text, RealNation **rows, RealFault *f)
{
    char *at = text, *c[2];
    int n = head(&at, "#bosman-real-player-nations", "nation\tother_name", f);
    if (n < 0) return -1;
    RealNation *out = calloc((size_t)n + 1, sizeof *out);
    if (!out) return fault_at(f, 0, "no memory");
    for (int i = 0; i < n; i++) {
        if (!fields(&at, c, 2)) {
            free(out);
            return fault_at(f, i + 3, "a wrong number of columns");
        }
        out[i] = (RealNation){c[0], c[1]};
    }
    *rows = out;
    return n;
}

/* ---- Names, dates and clubs ---- */

uint64_t real_player_key(const char *first, const char *second, const char *common, const char *born_text)
{
    const char *part[4] = {first, second, common, born_text};
    uint64_t h = 0xcbf29ce484222325ull;
    for (int k = 0; k < 4; k++) {
        for (const unsigned char *p = (const unsigned char *)part[k]; *p; p++) h = (h ^ *p) * 0x100000001b3ull;
        h = (h ^ '\t') * 0x100000001b3ull;
    }
    return h;
}

static int fold(unsigned char c)
{
    static const char high[] =      /* 0xc0 to 0xff of code page 1252, without accents */
        "aaaaaaaceeeeiiiidnooooo*ouuuuypsaaaaaaaceeeeiiiidnooooo*ouuuuypy";
    if (c >= 0xc0) return high[c - 0xc0];
    if (c == 0x8a || c == 0x9a) return 's';
    if (c == 0x8e || c == 0x9e) return 'z';
    if (c == 0x9f) return 'y';
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static int same_span(const char *a, size_t n, const char *b)
{
    if (strlen(b) != n) return 0;
    for (size_t i = 0; i < n; i++)
        if (fold((unsigned char)a[i]) != fold((unsigned char)b[i])) return 0;
    return 1;
}

int real_same_name(const char *a, const char *b) { return same_span(a, strlen(a), b); }

int real_season(int year, int day) { return day >= 181 ? year : year - 1; }

int real_due(const RealPlayer *r, int start, int season)
{
    return r->entry > start && season >= r->entry && season <= r->entry + REAL_LATE;
}

int real_before(const RealPlayer *list, int a, int b)
{
    return list[b].pa > list[a].pa || (list[b].pa == list[a].pa && b < a);
}

int real_same_person(const RealPlayer *r, const char *first, const char *second, const char *common, int year, int day)
{
    if (year != r->born_year) return 0;
    if (abs(day - r->born_day) > 1 && day != 0 && r->born_day != 0) return 0;
    if (*r->common && real_same_name(r->common, common)) return 1;
    return *r->second && real_same_name(r->second, second) && real_same_name(r->first, first);
}

int real_club_match(const RealPlayer *r, const RealClub *clubs, int n, const RealNation *nations, int nn,
                    const char *name, const char *nation)
{
    if (!*r->club) return 0;
    int same = real_same_name(r->club_nation, nation);
    for (int i = 0; i < nn && !same; i++)
        same = !strcmp(nations[i].nation, r->club_nation) && real_same_name(nations[i].other, nation);
    if (!same) return 0;
    if (real_same_name(r->club, name)) return 3;
    for (int i = 0; i < n; i++) {
        if (strcmp(clubs[i].club, r->club) || strcmp(clubs[i].nation, r->club_nation)) continue;
        for (const char *p = clubs[i].others; *p;) {
            size_t len = strcspn(p, "|");
            if (len && same_span(p, len, name)) return 2;
            p += len + (p[len] == '|');
        }
    }
    return 0;
}

int real_club_better(int a_division, int a_reputation, int b_division, int b_reputation, int ca)
{
    if (a_division != b_division) return b_division;
    return abs(b_reputation - ca * 50) < abs(a_reputation - ca * 50);
}

/* ---- The bytes as the load makes them ---- */

/* The order of the attribute vector of 0x53a610: 0 to 8 positions, 9 to 11 sides (right, left, central), 12 and 13
 * the feet, 14 to 31 the attributes that the load converts (its counts at 0x53a610: 12 + 2 and 32), then the others. */
enum { GK, SW, D, DM, M, AM, ATT, WB, FREE, RIGHT, LEFT, CENTRAL, FOOT_L, FOOT_R, CONVERT, CONVERT_END = 32, BYTE_2E = 39, VECTOR = 54 };
static const uint8_t place[VECTOR] = {
    0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x1a, 0x17, 0x18, 0x19, 0x30, 0x3b,
    0x1e, 0x23, 0x24, 0x26, 0x27, 0x2a, 0x2b, 0x31, 0x32, 0x33, 0x35, 0x37, 0x38, 0x39, 0x3a, 0x3e, 0x41, 0x43,
    0x28, 0x22, 0x29, 0x40, 0x3d, 0x3c, 0x36, 0x2e, 0x2f, 0x25, 0x1f, 0x20, 0x21, 0x1b, 0x1c, 0x1d, 0x2c, 0x2d, 0x42, 0x3f,
    0x44, 0x34,
};
/* The marks of 0x53a610: 1 an attribute of goalkeepers only, 2 of the others only. */
static const uint8_t mark[VECTOR] = {
    [15] = 2, [17] = 2, [18] = 2, [19] = 1, [20] = 2, [21] = 2, [22] = 2, [23] = 2, [25] = 2, [26] = 2, [29] = 2,
    [31] = 2, [32] = 2, [33] = 2, [35] = 2, [45] = 2, [51] = 2, [52] = 2,
};

static int unknown(int v) { return v < 1 || v > 20; }
static int max_of(int a, int b) { return a > b ? a : b; }

/* 0x536f0b to 0x5374f0. */
static void make_positions(int *v, int (*rnd)(int))
{
    if (v[GK] > 15 && v[GK] < 20) {
        v[GK] = 20;
        v[SW] = v[D] = v[DM] = v[M] = v[AM] = v[ATT] = v[RIGHT] = v[LEFT] = v[CENTRAL] = 1;
    }
    int best = -1, done = 0;
    for (int i = GK; i <= WB; i++) {
        done |= v[i] == 20;
        if (v[i] > 5 && v[i] < 20 && (best < 0 || v[i] > v[best])) best = i;
    }
    if (!done && best >= 0) v[best] = 20;       /* the parser's check: every row of the list has a position above 5 */
    if (v[GK] != 20) {
        int pick = 1;                           /* the draws of 0x5373ac to 0x53743e */
        if (v[SW] > 14) {
            v[CENTRAL] = 20;
        } else if (v[WB] > 14 && v[RIGHT] < 15 && v[LEFT] < 15) {
            if (rnd(10) < 3) v[LEFT] = 20;
            else v[RIGHT] = 20, pick = 0;
        }
        while (pick && v[RIGHT] < 20 && v[LEFT] < 20 && v[CENTRAL] < 20) {
            if (rnd(11) < 4 || rnd(v[CENTRAL]) > 5) v[CENTRAL] = 20;
            if (rnd(11) > 8 || rnd(v[LEFT]) > 5) v[LEFT] = 20;
            if (rnd(11) <= 3 || rnd(v[RIGHT]) > 5) v[RIGHT] = 20;
        }
        if (v[AM] > 14 && v[M] < 15 && v[CENTRAL] < 15) v[M] = v[AM];
    }
    v[M] = max_of(v[M], v[AM] / 2);
    v[D] = max_of(v[D], v[SW] / 2);
    if (v[ATT] > 14 && v[CENTRAL] < 15) {
        int m = rnd(11) + 10;
        v[AM] = max_of(v[AM], rnd(7) + 14);
        v[M] = max_of(v[M], m);
    }
}

static int weak_foot(int (*rnd)(int)) { return rnd(rnd(20)) + 1; }

/* 0x537510 to 0x537640. */
static void make_feet(int *v, int (*rnd)(int))
{
    int *l = &v[FOOT_L], *r = &v[FOOT_R];
    if (*l != 20 && *r != 20) {
        if (unknown(*l) && unknown(*r)) {
            if (v[RIGHT] < v[LEFT]) *l = 20;
            else *r = 20;
        } else if (unknown(*l)) {
            *l = 20;
        } else if (unknown(*r) || *r > *l) {
            *r = 20;
        } else {
            *l = 20;
        }
    }
    if (unknown(*r)) *r = weak_foot(rnd);
    if (unknown(*l)) *l = weak_foot(rnd);
}

/* The unknown attributes, 0x537af0 to 0x537b90. The load first looks for a similar player among 250 persons of the
 * database and takes his bytes. In a running game no person has database bytes, so this is its way with none. */
static void make_unknown(int *v, int ca, int (*rnd)(int))
{
    for (int i = FOOT_L; i < VECTOR; i++) {
        if (!unknown(v[i])) continue;
        int a = rnd(7) + ca / 10 - 3;
        v[i] = a < 1 ? rnd(8) + 1 : a > 20 ? 20 : a;
        if (mark[i] && mark[i] == (v[GK] < 15 ? 1 : 2)) v[i] = rnd(5) + 1;
    }
}

/* 0x535ea4 to 0x5361e0: the mental bytes of a staff, then the change for the zone of his nation (0x5360cd). */
static void make_mental(const uint8_t *in, int zone, uint8_t *out, int (*rnd)(int))
{
    int v[REAL_MENTAL];
    for (int i = 0; i < REAL_MENTAL; i++) {
        v[i] = (int8_t)in[i];
        if (!unknown(v[i])) continue;
        if (i == 7) {                           /* temperament +0x5d */
            v[i] = rnd(11);
            v[i] = (v[i] + rnd(11) + 10) / 2;
        } else {
            int a = rnd(20) + 1, b = rnd(20) + 1;
            int lower = i == 0 || i == 3 || i == 6;         /* adaptability, loyalty, sportsmanship */
            v[i] = lower ? (a < b ? a : b) : (a + b) / 2;
        }
    }
    int *sport = &v[6], *temper = &v[7];
    switch (zone) {                             /* the original's cases run on */
    case 4:
    case 12:
        *sport -= rnd(15);
        *temper -= rnd(15);
        /* fall through */
    case 11:
        *sport += rnd(8);
        *temper += rnd(8);
        /* fall through */
    case 13:
        *sport -= rnd(5);
        *temper -= rnd(5);
        break;
    case 6:
    case 8:
        *sport -= rnd(10);
        break;
    }
    for (int i = 6; i < 8; i++) v[i] = v[i] < 1 ? 1 : v[i] > 20 ? 20 : v[i];
    for (int i = 0; i < REAL_MENTAL; i++) out[i] = (uint8_t)v[i];
}

void real_player_make(const RealPlayer *r, int zone, uint8_t *player, uint8_t *mental, int (*rnd)(int))
{
    uint8_t row[REAL_PLAYER_SIZE];
    int v[VECTOR];
    memcpy(row + 0x0f, r->positions, REAL_POSITIONS);
    memcpy(row + 0x1b, r->attributes, REAL_ATTRIBUTES);
    for (int i = 0; i < VECTOR; i++) v[i] = (int8_t)row[place[i]];
    make_mental(r->mental, zone, mental, rnd);
    make_positions(v, rnd);
    make_feet(v, rnd);
    make_unknown(v, r->attr_ca, rnd);
    if (v[GK] == 20 && v[BYTE_2E] < 8) v[BYTE_2E] = rnd(6) + 5;     /* player +0x2e, 0x537bb0 to 0x537bd0 */
    for (int i = CONVERT; i < CONVERT_END; i++) {           /* the last loop of 0x535a80, from 0x5389b0 */
        int a = v[i] * 10 - r->attr_ca;
        v[i] = (a > 200 ? 200 : a < -200 ? -200 : a) / 2;
    }
    for (int i = 0; i < VECTOR; i++) player[place[i]] = (uint8_t)v[i];
}

/* ---- The save part ---- */

#define PART_VERSION 1u
#define HEAD 16u

static uint32_t get32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void put32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i));
}

int real_closed_add(RealClosed *c, uint64_t key)
{
    if (c->count == c->room) {
        uint32_t room = c->room ? c->room * 2 : 256;
        uint64_t *keys = realloc(c->keys, room * sizeof *keys);
        if (!keys) return 0;
        c->keys = keys;
        c->room = room;
    }
    c->keys[c->count++] = key;
    return 1;
}

int real_closed_has(const RealClosed *c, uint64_t key)
{
    for (uint32_t i = 0; i < c->count; i++)
        if (c->keys[i] == key) return 1;
    return 0;
}

void real_closed_free(RealClosed *c)
{
    free(c->keys);
    free(c->tail);
    memset(c, 0, sizeof *c);
}

uint32_t real_closed_size(const RealClosed *c) { return HEAD + 8 * c->count + c->tail_size; }

void real_closed_write(const RealClosed *c, uint8_t *out)
{
    put32(out, c->version > PART_VERSION ? c->version : PART_VERSION);
    put32(out + 4, real_closed_size(c));
    put32(out + 8, c->count);
    put32(out + 12, 0);
    for (uint32_t i = 0; i < c->count; i++) {
        put32(out + HEAD + 8 * i, (uint32_t)c->keys[i]);
        put32(out + HEAD + 8 * i + 4, (uint32_t)(c->keys[i] >> 32));
    }
    if (c->tail_size) memcpy(out + HEAD + 8 * c->count, c->tail, c->tail_size);
}

int real_closed_read(RealClosed *c, const uint8_t *data, uint32_t size)
{
    memset(c, 0, sizeof *c);
    if (size < HEAD) return -1;
    uint32_t version = get32(data), length = get32(data + 4), count = get32(data + 8);
    if (version < 1 || length < HEAD || length > size || count > (length - HEAD) / 8) return -1;
    for (uint32_t i = 0; i < count; i++) {
        uint64_t key = get32(data + HEAD + 8 * i) | (uint64_t)get32(data + HEAD + 8 * i + 4) << 32;
        if (!real_closed_add(c, key)) goto bad;
    }
    c->tail_size = length - HEAD - 8 * count;
    if (c->tail_size) {
        c->tail = malloc(c->tail_size);
        if (!c->tail) goto bad;
        memcpy(c->tail, data + HEAD + 8 * count, c->tail_size);
    }
    c->version = version;
    return 1;
bad:
    real_closed_free(c);
    return -1;
}
