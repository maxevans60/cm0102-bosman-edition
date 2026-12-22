/* The Turkish screen texts (turkish_screen.h). */
#include "turkish_screen.h"

#include <stdlib.h>
#include <string.h>

enum { MAX_MARKS = 8 };

/* The length of the format mark at s ("%" then flags, width, precision and a letter), or 0. */
static size_t mark_length(const char *s)
{
    if (*s != '%') return 0;
    size_t n = 1;
    if (s[n] == '%') return 2;
    while (s[n] == '-' || s[n] == '+' || s[n] == ' ' || s[n] == '0' || s[n] == '#') n++;
    while (s[n] >= '0' && s[n] <= '9') n++;
    if (s[n] == '.') { n++; while (s[n] >= '0' && s[n] <= '9') n++; }
    return (s[n] >= 'a' && s[n] <= 'z') ? n + 1 : 0;
}

static int by_english(const void *key, const void *item)
{
    return strcmp((const char *)key, ((const struct TurkishScreen *)item)->english);
}

static const struct TurkishScreen *exact_of(const struct TurkishScreenTable *t, const char *text)
{
    return bsearch(text, t->exact, t->exact_count, sizeof *t->exact, by_english);
}

struct Capture { const char *at; size_t length; };

/* Matches text against the format from its start. A number mark takes an optional sign and digits, %c one
 * character, any other mark (%s) as little text as lets the rest match. */
static int match(const char *fmt, const char *text, struct Capture *caps, int n)
{
    for (;;) {
        if (!*fmt) return !*text;
        size_t m = mark_length(fmt);
        if (!m) {
            if (*fmt != *text) return 0;
            fmt++; text++;
            continue;
        }
        if (fmt[1] == '%') {
            if (*text != '%') return 0;
            fmt += 2; text++;
            continue;
        }
        if (n >= MAX_MARKS) return 0;
        char kind = fmt[m - 1];
        caps[n].at = text;
        if (kind == 'd' || kind == 'i' || kind == 'u') {
            const char *p = text;
            if (*p == '-' || *p == '+') p++;
            const char *digits = p;
            while (*p >= '0' && *p <= '9') p++;
            if (p == digits) return 0;
            caps[n].length = (size_t)(p - text);
            fmt += m; text = p; n++;
            continue;
        }
        if (kind == 'c') {
            if (!*text) return 0;
            caps[n].length = 1;
            fmt += m; text++; n++;
            continue;
        }
        const char *rest = fmt + m;
        for (size_t len = 0;; len++) {
            caps[n].length = len;
            if (match(rest, text + len, caps, n + 1)) return 1;
            if (!text[len]) return 0;
        }
    }
}

/* The Turkish format with its marks filled from the captures. */
static int fill(const struct TurkishScreenTable *t, const char *turkish, const struct Capture *caps, char *out,
                size_t room)
{
    size_t at = 0;
    int n = 0;
    for (const char *p = turkish; *p;) {
        size_t m = mark_length(p);
        const char *piece = p;
        size_t length = 1;
        char swap[256];
        if (m && p[1] == '%') { piece = "%"; length = 1; p += 2; }
        else if (m) {
            piece = caps[n].at; length = caps[n].length;
            if (p[m - 1] == 's' && length < sizeof swap) {
                memcpy(swap, piece, length); swap[length] = 0;
                const struct TurkishScreen *known = exact_of(t, swap);
                if (known && !known->ambiguous) { piece = known->turkish; length = strlen(piece); }
            }
            n++; p += m;
        } else p++;
        if (at + length >= room) return 0;
        memcpy(out + at, piece, length);
        at += length;
    }
    out[at] = 0;
    return 1;
}

/* The tail of a lobby game row (lobby_rows.c row_text): "  N online", ", N ms", ", N away", ", password", " (N)". The
 * name and the date before it stay as they are. Each piece is a format of the table, so its Turkish is the table's. */
static size_t digits(const char *p) { size_t n = 0; while (p[n] >= '0' && p[n] <= '9') n++; return n; }

/* The length of the piece at p ("  N online", ", N ms", ", N away" or ", password"), or 0. */
static size_t lobby_piece(const char *p)
{
    size_t d;
    if (p[0] == ' ' && p[1] == ' ' && (d = digits(p + 2)) && !strncmp(p + 2 + d, " online", 7)) return 2 + d + 7;
    if (p[0] == ',' && p[1] == ' ' && (d = digits(p + 2))) {
        if (!strncmp(p + 2 + d, " ms", 3)) return 2 + d + 3;
        if (!strncmp(p + 2 + d, " away", 5)) return 2 + d + 5;
    }
    if (!strncmp(p, ", password", 10)) return 10;
    return 0;
}

static int lobby_row(const struct TurkishScreenTable *t, const char *in, char *out, size_t room)
{
    for (const char *start = strstr(in, "  "); start; start = strstr(start + 1, "  ")) {
        if (!lobby_piece(start) || strncmp(start + 2 + digits(start + 2), " online", 7)) continue;
        size_t at = (size_t)(start - in);
        if (at >= room) return 0;
        memcpy(out, in, at);
        const char *p = start;
        int changed = 0;
        /* The month before the tail: " 3 Jul". Its row is the three letters. */
        if (at >= 6 && in[at - 4] == ' ' && in[at - 5] >= '0' && in[at - 5] <= '9') {
            char month[4], turkish[16];
            memcpy(month, in + at - 3, 3); month[3] = 0;
            if (tr_screen_text(t, month, turkish, sizeof turkish, 0) && strlen(turkish) == 3) {
                memcpy(out + at - 3, turkish, 3);
                changed = 1;
            }
        }
        for (size_t n; (n = lobby_piece(p)) != 0; p += n) {
            char piece[64], turkish[96];
            if (n >= sizeof piece) return 0;
            memcpy(piece, p, n); piece[n] = 0;
            if (tr_screen_text(t, piece, turkish, sizeof turkish, 0)) changed = 1;
            else memcpy(turkish, piece, n + 1);         /* ", N ms" is the same in Turkish: no row */
            if (at + strlen(turkish) >= room) return 0;
            memcpy(out + at, turkish, strlen(turkish)); at += strlen(turkish);
        }
        if (*p && !(p[0] == ' ' && p[1] == '(' && digits(p + 2) && p[2 + digits(p + 2)] == ')' && !p[3 + digits(p + 2)])) return 0;
        if (!changed) return 0;
        size_t rest = strlen(p);
        if (at + rest >= room) return 0;
        memcpy(out + at, p, rest + 1);
        return 1;
    }
    return 0;
}

static int (*season_source)(void);

void tr_screen_season_source(int (*season)(void)) { season_source = season; }

/* The era row of a text in the season of the game, or NULL. */
static const struct TurkishEra *era_of(const struct TurkishScreenTable *t, const char *in)
{
    if (!season_source || !t->era_count) return NULL;
    size_t lo = 0, hi = t->era_count;
    while (lo < hi) {                                   /* the first row of the text */
        size_t mid = (lo + hi) / 2;
        if (strcmp(t->eras[mid].english, in) < 0) lo = mid + 1; else hi = mid;
    }
    if (lo == t->era_count || strcmp(t->eras[lo].english, in)) return NULL;
    int season = season_source();
    for (size_t i = lo; i < t->era_count && !strcmp(t->eras[i].english, in); i++)
        if (season >= t->eras[i].first && season <= t->eras[i].last) return &t->eras[i];
    return NULL;
}

int tr_screen_text(const struct TurkishScreenTable *t, const char *in, char *out, size_t room, int person)
{
    if (!*in) return 0;
    const struct TurkishEra *era = era_of(t, in);
    if (era) {
        size_t n = strlen(era->turkish);
        if (n >= room) return 0;
        memcpy(out, era->turkish, n + 1);
        return 1;
    }
    const struct TurkishScreen *e = exact_of(t, in);
    if (e && !(e->ambiguous && person)) {
        size_t n = strlen(e->turkish);
        if (n >= room) return 0;
        memcpy(out, e->turkish, n + 1);
        return 1;
    }
    if (e) return 0;
    for (size_t i = 0; i < t->format_count; i++) {
        const char *fmt = t->formats[i].english;
        if (*fmt != '%' && *fmt != *in) continue;
        struct Capture caps[MAX_MARKS];
        if (match(fmt, in, caps, 0)) return fill(t, t->formats[i].turkish, caps, out, room);
    }
    return lobby_row(t, in, out, room);
}
