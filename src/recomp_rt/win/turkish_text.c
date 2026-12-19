/* Turkish text rules: suffixes with vowel harmony, casing and the six byte slots (turkish_text.h). */
#include "turkish_text.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The six slots, and the code points that they draw as. */
static const struct { unsigned char byte; unsigned short code; } SLOTS[6] = {
    {0x81, 0x11e}, {0x8d, 0x11f}, {0x8f, 0x130}, {0x90, 0x131}, {0x9d, 0x15e}, {0xa4, 0x15f},
};
#define CAP_G 0x81
#define LOW_G 0x8d
#define CAP_DOTTED_I 0x8f
#define DOTLESS_I 0x90
#define CAP_S 0x9d
#define LOW_S 0xa4

unsigned short tr_unicode(unsigned char b)
{
    for (int i = 0; i < 6; i++)
        if (SLOTS[i].byte == b) return SLOTS[i].code;
    return 0;
}

void tr_from_utf8(char *out, size_t room, const char *in)
{
    /* The 1252 bytes 0x80 to 0x9f that have a character (cp1252.h holds the same table for names). */
    static const unsigned short high[32] = {0x20ac, 0, 0x201a, 0x192, 0x201e, 0x2026, 0x2020, 0x2021, 0x2c6, 0x2030,
        0x160, 0x2039, 0x152, 0, 0x17d, 0, 0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x2dc, 0x2122,
        0x161, 0x203a, 0x153, 0, 0x17e, 0x178};
    const unsigned char *p = (const unsigned char *)in;
    size_t n = 0;
    while (*p && n + 1 < room) {
        unsigned cp = *p++;
        int more = cp >= 0xf0 ? 3 : cp >= 0xe0 ? 2 : cp >= 0xc0 ? 1 : 0;
        if (more) cp &= 0x3fu >> more;
        while (more-- && (*p & 0xc0) == 0x80) cp = cp << 6 | (*p++ & 0x3f);
        int b = cp < 0x80 || (cp >= 0xa0 && cp < 0x100) ? (int)cp : '?';
        for (int i = 0; i < 6; i++)
            if (SLOTS[i].code == cp) b = SLOTS[i].byte;
        for (int i = 0; i < 32; i++)
            if (high[i] && high[i] == cp) b = 0x80 + i;
        out[n++] = (char)b;
    }
    if (room) out[n] = 0;
}

enum TrCase tr_case(const char *marker)
{
    static const char *const names[] = {"gen", "acc", "dat", "loc", "abl", "ins"};
    for (int i = 0; i < 6; i++)
        if (!strcmp(marker, names[i])) return (enum TrCase)(TR_GEN + i);
    return TR_NONE;
}

static int is_slot(unsigned char c) { return tr_unicode(c) != 0; }

/* Lower case by the sound: capital I is dotless only in a word with a Turkish letter ("Inter" is not Turkish). */
static unsigned char lower(unsigned char c, int turkish)
{
    if (c == 'I') return turkish ? DOTLESS_I : 'i';
    if (c >= 'A' && c <= 'Z') return (unsigned char)(c + 32);
    if (c == CAP_DOTTED_I) return 'i';
    if (c == CAP_G) return LOW_G;
    if (c == CAP_S) return LOW_S;
    if (c >= 0xc0 && c <= 0xde && c != 0xd7) return (unsigned char)(c + 32);
    return c;
}

/* The Turkish vowel that a lower case letter sounds as, 0 for a consonant. */
static unsigned char vowel(unsigned char c)
{
    switch (c) {
    case 'a': case 'e': case 'i': case 'o': case 'u': case 0xf6: case 0xfc: case DOTLESS_I: return c;
    case 0xe0: case 0xe1: case 0xe2: case 0xe3: return 'a';
    case 0xe4: case 0xe6: case 0xe8: case 0xe9: case 0xea: case 0xeb: return 'e';
    case 0xec: case 0xed: case 0xee: case 0xef: return 'i';
    case 0xe5: case 0xf2: case 0xf3: case 0xf4: case 0xf5: return 'o';
    case 0xf8: return 0xf6;
    case 0xf9: case 0xfa: case 0xfb: return 'u';
    default: return 0;
    }
}

/* Names whose sound differs from their letters: the last word in lower case, and a spelling that sounds right.
 * Only the harmony and the buffer letters read it; the name stays as written. */
static const char *const RESPELL[][2] = {
    {"arsenal", "arsenel"}, {"bolton", "bolt\x90n"}, {"united", "yunayt\x90" "d"}, {"nice", "nis"},
    {"rennes", "ren"}, {"bordeaux", "bordo"}, {"chelsea", "\xe7" "elsi"}, {"newcastle", "nyukas\x90l"},
    {"lille", "lil"}, {"havre", "avr"},
    {"kemal", "kemel"}, {"celal", "celel"}, {"bilal", "bilel"},
};

/* How the number at the end of a word is said: its last spoken word. */
static const char *number_word(const char *digits, size_t n)
{
    static const char *const ones[10] = {("s\x90" "f\x90r"), "bir", "iki", "\xfc\xe7", "d\xf6rt", "be\xa4",
                                         "alt\x90", "yedi", "sekiz", "dokuz"};
    static const char *const tens[10] = {"", "on", "yirmi", "otuz", "k\x90rk", "elli", "altm\x90\xa4",
                                         "yetmi\xa4", "seksen", "doksan"};
    size_t zeros = 0;
    while (zeros < n && digits[n - 1 - zeros] == '0') zeros++;
    if (zeros == n) return ones[0];
    char last = digits[n - 1 - zeros];
    if (!zeros) return ones[last - '0'];
    if (digits[0] == '0') return ones[0];
    if (zeros == 1) return tens[last - '0'];
    if (zeros == 2) return "y\xfcz";
    return zeros < 6 ? "bin" : zeros < 9 ? "milyon" : "milyar";
}

static const char *ordinal_word(const char *digits, size_t n)
{
    static const char *const ones[10] = {"", "birinci", "ikinci", "\xfc\xe7\xfcnc\xfc", "d\xf6rd\xfcnc\xfc",
        "be\xa4inci", "alt\x90nc\x90", "yedinci", "sekizinci", "dokuzuncu"};
    static const char *const tens[10] = {"", "onuncu", "yirminci", "otuzuncu", "k\x90rk\x90nc\x90", "ellinci",
        "altm\x90\xa4\x90nc\x90", "yetmi\xa4inci", "sekseninci", "doksan\x90nc\x90"};
    if (digits[n - 1] != '0') return ones[digits[n - 1] - '0'];
    if (n > 1 && digits[n - 2] != '0') return tens[digits[n - 2] - '0'];
    return n > 2 && digits[n - 3] != '0' ? "y\xfcz\xfcnc\xfc" : "bininci";
}

/* What ends a word in front of a name. */
#define BEFORE_NAME " \n\t\"([/"

/* The last word of the name as it sounds, in lower case Turkish letters. */
static void sound(const char *name, char *out, size_t room)
{
    size_t end = strlen(name);
    while (end && strchr(" )]\"'", name[end - 1])) end--;
    size_t start = end;
    while (start && !strchr(BEFORE_NAME, name[start - 1])) start--;
    const char *word = name + start;
    size_t n = end - start;
    out[0] = 0;
    if (!n) return;

    size_t digits = n;
    int ordinal = word[n - 1] == '.';
    if (ordinal) digits--;
    /* The figure at the end, without the separators of its groups of three ("14,500,000"). */
    char figure[24];
    size_t first = digits, at = sizeof figure, group = 0;
    while (first && at) {
        char c = word[first - 1];
        if (c >= '0' && c <= '9') { figure[--at] = c; group++; }
        else if (!((c == ',' || c == '.') && group == 3 && first > 1 && word[first - 2] >= '0' && word[first - 2] <= '9'))
            break;
        else group = 0;
        first--;
    }
    if (at < sizeof figure) {
        snprintf(out, room, "%s", ordinal ? ordinal_word(figure + at, sizeof figure - at)
                                          : number_word(figure + at, sizeof figure - at));
        return;
    }

    int turkish = 0, vowels = 0;
    for (size_t i = 0; i < n; i++) turkish |= is_slot((unsigned char)word[i]);
    size_t k = 0;
    for (size_t i = 0; i < n && k + 1 < room; i++) {
        unsigned char c = lower((unsigned char)word[i], turkish);
        out[k++] = (char)c;
        vowels += vowel(c) != 0;
    }
    out[k] = 0;
    /* A y with no other vowel is the vowel of the name ("Lyn"). */
    if (!vowels)
        for (size_t i = 0; i < k; i++)
            if (out[i] == 'y') { out[i] = 'i'; vowels = 1; }
    for (size_t i = 0; i < sizeof RESPELL / sizeof RESPELL[0]; i++)
        if (!strcmp(out, RESPELL[i][0])) { snprintf(out, room, "%s", RESPELL[i][1]); return; }
    /* A final y after a consonant sounds as i ("City", "Derby"). */
    if (k > 1 && out[k - 1] == 'y' && !vowel((unsigned char)out[k - 2])) out[k - 1] = 'i';
    /* Letters without a vowel are read one by one, and every such letter name ends in e: "PSV" ends "ve". */
    else if (!vowels && k + 1 < room) { out[k] = 'e'; out[k + 1] = 0; }
}

void tr_suffix(const char *name, enum TrCase c, char *out, size_t room)
{
    if (!room) return;
    char said[64];
    sound(name, said, sizeof said);
    size_t n = strlen(said);
    if (c == TR_NONE || !n) { snprintf(out, room, "%s", name); return; }

    unsigned char last = (unsigned char)said[n - 1], v = 0;
    for (size_t i = n; i && !v; i--) v = vowel((unsigned char)said[i - 1]);
    if (!v) v = 'e';
    int back = v == 'a' || v == 'o' || v == 'u' || v == DOTLESS_I;
    char two = back ? 'a' : 'e';
    char four = (char)(v == 'a' || v == DOTLESS_I ? DOTLESS_I : v == 'e' || v == 'i' ? 'i'
                       : v == 'o' || v == 'u' ? 'u' : 0xfc);
    int open = vowel(last) != 0;
    /* After f s t k \xe7 \xa4 h p the d of a suffix is said t; c, q and x at the end of a foreign name sound so too. */
    int hard = strchr("fstkhpcqx\xe7\xa4", (char)last) != NULL;
    char suffix[8];
    int k = 0;
    switch (c) {
    case TR_GEN:
        if (open) suffix[k++] = 'n';
        suffix[k++] = four; suffix[k++] = 'n';
        break;
    case TR_ACC:
        if (open) suffix[k++] = 'y';
        suffix[k++] = four;
        break;
    case TR_DAT:
        if (open) suffix[k++] = 'y';
        suffix[k++] = two;
        break;
    case TR_LOC: case TR_ABL:
        suffix[k++] = hard ? 't' : 'd';
        suffix[k++] = two;
        if (c == TR_ABL) suffix[k++] = 'n';
        break;
    default:
        if (open) suffix[k++] = 'y';
        suffix[k++] = 'l'; suffix[k++] = two;
        break;
    }
    suffix[k] = 0;
    snprintf(out, room, "%s'%s", name, suffix);
}

static unsigned char upper_byte(unsigned char c, int turkish)
{
    if (c == 'i') return turkish ? CAP_DOTTED_I : 'I';
    if (c >= 'a' && c <= 'z') return (unsigned char)(c - 32);
    if (c == DOTLESS_I) return 'I';
    if (c == LOW_G) return CAP_G;
    if (c == LOW_S) return CAP_S;
    if (c >= 0xe0 && c <= 0xfe && c != 0xf7) return (unsigned char)(c - 32);
    return c;
}

void tr_upper(char *s)
{
    char *mark = strrchr(s, '\'');
    int turkish = 0;
    for (char *p = s; *p && p != mark; p++) turkish |= is_slot((unsigned char)*p);
    for (char *p = s; *p; p++)
        *p = (char)upper_byte((unsigned char)*p, turkish || (mark && p > mark));
}

int tr_wants_capital(const char *before, const char *after)
{
    return !strcmp(before, "upper") || !strcmp(after, "upper");
}

void tr_capital_first(char *s)
{
    *s = (char)upper_byte((unsigned char)*s, 1);
}

int tr_turkish_keys(uint32_t e, uint32_t r, uint32_t i)
{
    return i == 0x131 || (e == 0x11f && r == 0x131);
}

void tr_long_date(char *s, size_t room, int year)
{
    for (char *p = s; *p; p++) {
        if (!isdigit((unsigned char)*p) || (p > s && isdigit((unsigned char)p[-1]))) continue;
        int day, month, yy, used = 0;
        if (sscanf(p, "%2d.%2d.%2d%n", &day, &month, &yy, &used) != 3 || !used) continue;
        if (isdigit((unsigned char)p[used]) || yy != year % 100) continue;
        char date[16];
        size_t add = (size_t)snprintf(date, sizeof date, "%02d.%02d.%04d", day, month, year);
        size_t rest = strlen(p + used) + 1;
        if ((size_t)(p - s) + add + rest > room) return;
        memmove(p + add, p + used, rest);
        memcpy(p, date, add);
        return;
    }
}

void tr_fill_markers(char *s)
{
    for (char *p = s; (p = strchr(p, '{')) != NULL;) {
        if (!strncmp(p, "{upper}", 7)) {
            memmove(p, p + 7, strlen(p + 7) + 1);
            char *word = p;
            while (*word == '{' && word[1] == '}') word += 2;    /* "{upper}{}word" */
            if (!isalpha((unsigned char)*word) && (unsigned char)*word < 0x80) {
                word = p;
                while (word > s && !strchr(BEFORE_NAME, word[-1])) word--;
            }
            tr_capital_first(word);
            continue;
        }
        char marker[4] = "";
        if (strlen(p) >= 5 && p[4] == '}') memcpy(marker, p + 1, 3);
        enum TrCase c = tr_case(marker);
        if (c == TR_NONE) { p++; continue; }

        /* The suffix rules read the last word only, and its end. */
        char *start = p;
        while (start > s && !strchr(BEFORE_NAME, start[-1])) start--;
        if (p - start > 63) start = p - 63;
        char word[64], formed[72];
        size_t n = (size_t)(p - start);
        memcpy(word, start, n);
        word[n] = 0;
        int named = 0;      /* a letter or a digit: punctuation alone is an empty field */
        for (size_t i = 0; i < n; i++)
            named |= (unsigned char)word[i] >= 0x80 || isalnum((unsigned char)word[i]);
        tr_suffix(word, named ? c : TR_NONE, formed, sizeof formed);
        size_t add = strlen(formed) - n;
        memmove(p + add, p + 5, strlen(p + 5) + 1);
        memcpy(p, formed + n, add);
        p += add;
    }
}

void tr_lookup_key(const char *english, char *out, size_t room)
{
    size_t n = 0;
    for (const char *s = english; *s && n + 1 < room; s++) {
        if (*s == '{' || *s == '}' || *s == ' ') continue;
        if (s[0] == '\\' && s[1] == 'n') { out[n++] = '\n'; s++; }
        else if (s[0] == '\\' && s[1] == '"') { out[n++] = '"'; s++; }
        else out[n++] = *s;
    }
    if (room) out[n] = 0;
}

/* 1 if the conversion at `at` is inside a <...> mark that says COMMENT. */
static int in_comment(const char *english, const char *at)
{
    const char *open = at;
    while (open > english && *open != '<' && open[-1] != '>') open--;
    if (*open != '<') return 0;
    const char *close = strchr(at, '>'), *word = strstr(open, "COMMENT");
    return close && word && word < close;
}

int tr_field_format(const char *english, char *out, size_t room, int real[TR_FIELDS])
{
    int count = 0, fields = 0;
    size_t n = 0;
    for (const char *s = english; *s && count < 2 * TR_FIELDS; s++) {
        if (*s != '%') continue;
        if (s[1] == '%') { s++; continue; }
        const char *e = s + 1 + strspn(s + 1, "-+ #0");
        e += strspn(e, "0123456789");
        if (*e == '.') e += 1 + strspn(e + 1, "0123456789");
        if (*e == 'l') e++;
        if (!((*e >= 'a' && *e <= 'z') || (*e >= 'A' && *e <= 'Z'))) continue;
        size_t len = (size_t)(e - s) + 1;
        if (n + len + 2 > room) break;
        memcpy(out + n, s, len);
        n += len;
        out[n++] = '~';
        if (fields < TR_FIELDS && !in_comment(english, s)) real[fields++] = count;
        count++;
        s = e;
    }
    if (room) out[n] = 0;
    return fields;
}

int tr_place_fields(const char *text, const int *real, int fields, char *out, size_t room, int numbers[TR_FIELDS])
{
    int marks = 0;
    size_t n = 0;
    for (int i = 0; i < TR_FIELDS; i++) numbers[i] = -1;
    while (*text && n + 1 < room) {
        char *end;
        long field;
        if (text[0] == '[' && text[1] >= '1' && text[1] <= '9' && (field = strtol(text + 1, &end, 10), *end == ']')) {
            if (field > fields || marks >= TR_FIELDS) return 0;
            numbers[marks++] = real[field - 1];
            out[n++] = 8;
            text = end + 1;
        } else {
            out[n++] = *text++;
        }
    }
    if (room) out[n] = 0;
    return 1;
}

uint64_t tr_hash(const char *s)
{
    uint64_t h = 0xcbf29ce484222325u;
    for (; *s; s++) h = (h ^ (unsigned char)*s) * 0x100000001b3u;
    return h;
}

const char *tr_event_line(struct TurkishLines *at, const char *line, const struct TurkishEvent *events, size_t count)
{
    if (line[0] == '=') { at->event = atoi(line + 1); at->block = -1; return NULL; }
    if (line[0] == '>') { at->block++; return NULL; }
    if ((line[0] != 'G' && line[0] != 'R') || line[1] != ' ') return NULL;
    size_t low = 0, high = count;
    while (low < high) {
        size_t mid = (low + high) / 2;
        const struct TurkishEvent *e = &events[mid];
        int d = e->event != at->event ? e->event - at->event : e->block != at->block ? e->block - at->block
                                                             : e->kind - line[0];
        if (!d) return e->text;
        if (d < 0) low = mid + 1;
        else high = mid;
    }
    return NULL;
}
