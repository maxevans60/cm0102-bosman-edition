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

int tr_screen_text(const struct TurkishScreenTable *t, const char *in, char *out, size_t room, int person)
{
    if (!*in) return 0;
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
    return 0;
}
