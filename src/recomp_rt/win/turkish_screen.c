/* The Turkish screen texts (turkish_screen.h). */
#include "turkish_screen.h"

#include <stdio.h>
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
                if (known && !(known->ambiguous & 1)) { piece = known->turkish; length = strlen(piece); }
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
static const char *(*file_source)(unsigned addr);
static unsigned context_addr;

void tr_screen_season_source(int (*season)(void)) { season_source = season; }
void tr_screen_file_source(const char *(*file)(unsigned addr)) { file_source = file; }
void tr_screen_context(unsigned addr) { context_addr = addr; }

static int (*loaded_source)(const char *file);

void tr_screen_loaded_source(int (*loaded)(const char *file)) { loaded_source = loaded; }

/* The era row of a text in the season of the game, or NULL. A row with a file key is for a text that two
 * competitions share: it needs the file of the record that holds the drawn text, or else exactly one of the
 * files with a row for the text in this season that the game holds. */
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
    const char *file = NULL;
    int file_asked = 0, held = 0;
    const struct TurkishEra *only = NULL;
    const struct TurkishEra *any = NULL;                /* the row for every competition (a neutral text of a shared name) */
    for (size_t i = lo; i < t->era_count && !strcmp(t->eras[i].english, in); i++) {
        const struct TurkishEra *e = &t->eras[i];
        if (season < e->first || season > e->last) continue;
        if (!e->file || !*e->file) { if (!any) any = e; continue; }
        if (!file_asked) { file = file_source && context_addr ? file_source(context_addr) : NULL; file_asked = 1; }
        if (file && !strcmp(file, e->file)) return e;
        if (loaded_source && loaded_source(e->file)) { held++; only = e; }
    }
    /* A name that two nations share ("Premier Division") has a row for each file and a neutral row without file: a
     * competition whose file is not known gets the neutral one, never the text of another nation. */
    if (any) return any;
    return !file && held == 1 ? only : NULL;
}

static int screen_text(const struct TurkishScreenTable *t, const char *in, char *out, size_t room, int person)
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
    if (e && !((e->ambiguous & 1) && person)) {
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

/* A menu entry is the text with spaces before it (an indent) or after it. The text between them gets the Turkish. */
int tr_screen_text(const struct TurkishScreenTable *t, const char *in, char *out, size_t room, int person)
{
    if (screen_text(t, in, out, room, person)) return 1;
    size_t lead = strspn(in, " "), length = strlen(in), end = length;
    while (end > lead && in[end - 1] == ' ') end--;
    if ((lead == 0 && end == length) || end == lead || end - lead >= 256) return 0;
    char core[256], turkish[512];
    memcpy(core, in + lead, end - lead); core[end - lead] = 0;
    if (!screen_text(t, core, turkish, sizeof turkish, person)) return 0;
    size_t n = strlen(turkish), tail = length - end;
    if (lead + n + tail >= room) return 0;
    memset(out, ' ', lead);
    memcpy(out + lead, turkish, n);
    memset(out + lead + n, ' ', tail);
    out[lead + n + tail] = 0;
    return 1;
}

#define OWN_ROWS 128
#define OWN_ROOM 1024
static struct { unsigned addr; size_t length; char text[OWN_ROOM]; } own[OWN_ROWS];
static unsigned own_next;

void tr_own_note(unsigned addr, const char *text)
{
    size_t length = strlen(text);
    if (!addr || length >= OWN_ROOM) return;
    unsigned at = own_next % OWN_ROWS;
    for (unsigned i = 0; i < OWN_ROWS; i++)
        if (own[i].addr == addr) { at = i; break; }          /* the same place again: the new text replaces it */
    if (at == own_next % OWN_ROWS) own_next++;
    own[at].addr = addr;
    own[at].length = length;
    memcpy(own[at].text, text, length + 1);
}

int tr_own_has(unsigned addr, const char *current)
{
    for (unsigned i = 0; i < OWN_ROWS; i++) {
        if (!own[i].addr || addr < own[i].addr || addr > own[i].addr + own[i].length) continue;
        if (!strcmp(current, own[i].text + (addr - own[i].addr))) return 1;
    }
    return 0;
}

/* A nationality adjective inside a text that the game made (flag 4 of the row): "Nigerian (19 caps/2 goals)" in the
 * profile line of a player. Each such word of the text, between two characters that are no letters, becomes its
 * Turkish. An adjective that is also a person's name is left. Returns 1 when the text changed. */
/* A letter of a word for tr_demonyms: an ASCII letter, a hyphen or a letter of 1252 ("S\xe3o Paulo", "Ga\xfacho"), so a word
 * with an accent is one word and no row of the table matches a part of it (0.8.16). */
static int demonym_letter(unsigned char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || (c >= 0xc0 && c != 0xd7 && c != 0xf7);
}

/* The text after a continent word is a club type of the Turkish templates ("[1] Kulüpleri", "[1] Lig Kulüpleri",
 * "[1] Lig Dışı Kulüpler"): a space and, within 20 bytes, the word Kulüp. */
static int club_type_follows(const char *rest)
{
    const char *k = strstr(rest, "Kul\xfcp");
    return rest[0] == ' ' && k && k - rest <= 20;
}

int tr_demonyms(const struct TurkishScreenTable *t, char *text, size_t room)
{
    char out[1100], word[48];
    size_t at = 0;
    int changed = 0;
    for (const char *p = text; *p;) {
        size_t n = 0;
        while (demonym_letter((unsigned char)p[n])) n++;
        if (!n) {
            if (at + 1 >= sizeof out) return 0;
            out[at++] = *p++;
            continue;
        }
        /* The longest run of words ("American Samoan", "Antigua & Barbudan") that is a row of the table. */
        const struct TurkishScreen *e = NULL;
        size_t used = n;
        /* A continent adjective ("European") that starts a longer row ("European Championship") takes the whole row:
         * "Avrupa Championship" is no Turkish (0.8.16). */
        int continent = 0;
        if (n < sizeof word) {
            memcpy(word, p, n);
            word[n] = 0;
            const struct TurkishScreen *first = exact_of(t, word);
            continent = first && (first->ambiguous & 32) && !(first->ambiguous & 1) && p[n] == ' ';
        }
        for (size_t end = n;;) {
            size_t more = end;
            while (p[more] == ' ' || p[more] == '&') more++;
            size_t w = 0;
            while (demonym_letter((unsigned char)p[more + w])) w++;
            if (!w || more == end || more + w >= sizeof word) break;
            end = more + w;
            if (end >= sizeof word) break;
            memcpy(word, p, end);
            word[end] = 0;
            const struct TurkishScreen *m = exact_of(t, word);
            if (m && ((m->ambiguous & 28) || continent)) { e = m; used = end; }
        }
        if (!e && n < sizeof word) {
            memcpy(word, p, n);
            word[n] = 0;
            e = exact_of(t, word);
        }
        /* A continent word is Turkish only in a club type phrase ("Büyük European Kulüpleri") or as the start of a whole row
         * ("European Championship"). Elsewhere it is part of a name ("African Wanderers", "European Footballer of the
         * Year") that 0.8.15 kept in English (0.8.16). */
        if (e && (e->ambiguous & 32) && !club_type_follows(p + used)) { e = NULL; used = n; }
        const char *piece = p;
        size_t length = used;
        if (e) {
            memcpy(word, p, used);
            word[used] = 0;
            if (e && (e->ambiguous & 16)) {     /* a place name with an adjective of its own, after the age */
                static const struct { const char *english, *form; } places[] = {
                    {"Central African Republic", "Orta Afrikal\x90"}, {"Chinese Taipei", "Tayvanl\x90"},
                    {"Dominican Republic", "Dominikli"}};
                if (p - text >= 3 && !strncmp(p - 3, "). ", 3))
                    for (size_t i = 0; i < sizeof places / sizeof *places; i++)
                        if (!strcmp(places[i].english, word)) { piece = places[i].form; length = strlen(piece); changed = 1; }
            } else if (e && (e->ambiguous & 8)) {      /* a nation name as adjective: only after the age, "(Yas: 24). Pakistan" */
                static char suffixed[96];
                size_t k = strlen(e->turkish);
                int vowel = 0;
                for (size_t i = k; i-- > 0;) {
                    unsigned char c = (unsigned char)e->turkish[i];
                    if (strchr("aA\x90", c)) { vowel = 'a'; break; }
                    if (strchr("eEiI\x8f", c)) { vowel = 'i'; break; }
                    if (strchr("oOuU", c)) { vowel = 'u'; break; }
                    if (c == 0xf6 || c == 0xfc || c == 0xd6 || c == 0xdc) { vowel = 'o'; break; }
                }
                if (p - text >= 3 && !strncmp(p - 3, "). ", 3) && vowel && k + 3 < sizeof suffixed) {
                    snprintf(suffixed, sizeof suffixed, "%s%s", e->turkish,
                             vowel == 'a' ? "l\x90" : vowel == 'i' ? "li" : vowel == 'u' ? "lu" : "l\xfc");
                    piece = suffixed; length = strlen(piece); changed = 1;
                }
            } else if (e && (e->ambiguous & 4) && (!(e->ambiguous & 1) || (p - text >= 3 && !strncmp(p - 3, "). ", 3)))) {
                /* An adjective that is also a person's name ("English") is left, but not in the profile line: after
                 * the age it is the nationality ("(Yas: 51). English." of Steve Harper, 0.8.14). */
                piece = e->turkish; length = strlen(piece); changed = 1;
            } else if (continent && used > n && !(e->ambiguous & 28)) {     /* "European Championship" */
                piece = e->turkish; length = strlen(piece); changed = 1;
            }
        }
        if (at + length >= sizeof out) return 0;
        memcpy(out + at, piece, length);
        at += length;
        p += used;
    }
    out[at] = 0;
    if (!changed || at >= room) return 0;
    memcpy(text, out, at + 1);
    return 1;
}
