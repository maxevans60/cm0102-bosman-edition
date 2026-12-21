/* The pure parts of "Report a bad line" (turkish_report_text.h). */
#include "turkish_report_text.h"
#include "seasons_zip.h"
#include "turkish_text.h"

#include <stdlib.h>
#include <string.h>

#define PART_GAP 64             /* a field holds a name with its suffix, or a number */
#define PARTS 24
#define FIXED_LEAST 4

static unsigned char fold_byte(unsigned char c)
{
    c = tr_plain(c);
    if (c >= 'A' && c <= 'Z') return (unsigned char)(c + 32);
    if (c >= 0xc0 && c <= 0xde && c != 0xd7) return (unsigned char)(c + 32);
    return c;
}

void tr_report_fold(const char *in, char *out, size_t room)
{
    size_t used = 0;
    int space = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && used + 1 < room; p++) {
        unsigned char c = (*p == '\n' || *p == '\r' || *p == '\t') ? ' ' : *p;
        if (c == ' ' && space) continue;
        space = c == ' ';
        out[used++] = (char)fold_byte(c);
    }
    if (room) out[used] = 0;
}

/* The length of the changing piece at p (a field, a tag or a marker), else 0. */
static size_t field_length(const char *p)
{
    if (*p == '<' || *p == '{' || *p == '[') {
        const char *end = strchr(p + 1, *p == '<' ? '>' : *p == '{' ? '}' : ']');
        if (end) return (size_t)(end - p) + 1;
    }
    if (*p == '%') {
        size_t n = strspn(p + 1, "-0123456789.l");
        if (p[1 + n] && strchr("sducif", p[1 + n])) return n + 2;
    }
    return 0;
}

/* A letter or a figure; a byte of 0x80 or more is a letter of 1252. */
static int in_word(unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c >= 0x80; }

/* The parts from i on, the first of them at from or at most PART_GAP bytes after it. With ends_word the last
 * part must not stop in the middle of a word ("kupa" is not in "kupas\x90"). */
static int follows(char *const *parts, int count, int i, const char *from, int ends_word)
{
    if (i == count) return !ends_word || !in_word((unsigned char)*from);
    size_t m = strlen(parts[i]);
    for (const char *at = from; *at && at - from <= PART_GAP; at++)
        if (!strncmp(at, parts[i], m) && follows(parts, count, i + 1, at + m, ends_word)) return 1;
    return 0;
}

int tr_report_shows(const char *template_text, const char *screen)
{
    static char pool[8192];
    char raw[4096];
    char *parts[PARTS];
    int count = 0, fixed = 0, begins_fixed = 0, ends_fixed = 0;
    size_t used = 0, n = 0;
    for (const char *p = template_text;; ) {
        size_t skip = *p ? field_length(p) : 0;
        if (*p && !skip) {
            if (n + 1 < sizeof raw) raw[n++] = *p;
            p++;
            continue;
        }
        raw[n] = 0;
        if (n && count < PARTS && used + n + 1 < sizeof pool) {
            tr_report_fold(raw, pool + used, sizeof pool - used);
            char *part = pool + used;
            used += strlen(part) + 1;
            while (*part == ' ') part++;
            size_t m = strlen(part);
            while (m && part[m - 1] == ' ') part[--m] = 0;
            if (m) {
                if (!count) begins_fixed = p == template_text + n;
                ends_fixed = !*p;
                parts[count++] = part, fixed += (int)m;
            }
        }
        n = 0;
        if (!*p) break;
        p += skip;
    }
    if (fixed < FIXED_LEAST) return 0;
    for (const char *at = strstr(screen, parts[0]); at; at = strstr(at + 1, parts[0])) {
        if (begins_fixed && at > screen && in_word((unsigned char)at[-1]) && in_word((unsigned char)*at)) continue;
        if (follows(parts, count, 1, at + strlen(parts[0]), ends_fixed)) return fixed;
    }
    return 0;
}

/* Small ASCII letters and "/" between the parts, for the search of a folder. */
static void path_form(const char *in, char *out, size_t room)
{
    size_t i = 0;
    for (; in[i] && i + 1 < room; i++) {
        char c = in[i] == '\\' ? '/' : in[i];
        out[i] = c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
    }
    out[i] = 0;
}

int tr_report_has_path(const char *text, const char *const *folders, size_t count)
{
    static char shown[4096];
    if (strchr(text, '\\')) return 1;       /* no text of the game's own screens has one */
    path_form(text, shown, sizeof shown);
    if (strstr(shown, "/users/") || strstr(shown, "/home/")) return 1;
    const char *cut = strstr(shown, "...");
    if (cut && strchr(cut, '/')) return 1;
    for (const char *p = strstr(shown, ":/"); p; p = strstr(p + 1, ":/"))
        if (p > shown && p[-1] >= 'a' && p[-1] <= 'z' && (p - 1 == shown || p[-2] < 'a' || p[-2] > 'z')) return 1;
    for (size_t i = 0; i < count; i++) {
        char game[1100], folder[1100];
        tr_from_utf8(game, sizeof game, folders[i]);
        path_form(game, folder, sizeof folder);
        size_t n = strlen(folder);
        while (n > 1 && folder[n - 1] == '/') folder[--n] = 0;
        if (n > 3 && strstr(shown, folder)) return 1;
    }
    return 0;
}

static void big_endian(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24), p[1] = (uint8_t)(v >> 16), p[2] = (uint8_t)(v >> 8), p[3] = (uint8_t)v;
}

static int chunk(FILE *f, const char *type, const uint8_t *data, size_t n)
{
    uint8_t word[4];
    big_endian(word, (uint32_t)n);
    if (fwrite(word, 1, 4, f) != 4 || fwrite(type, 1, 4, f) != 4) return 1;
    if (n && fwrite(data, 1, n, f) != n) return 1;
    big_endian(word, seasons_crc32(seasons_crc32(0, type, 4), data, n));
    return fwrite(word, 1, 4, f) != 4;
}

int tr_report_png(FILE *f, const uint8_t *rgb, int width, int height, int pitch)
{
    if (width <= 0 || height <= 0) return 1;
    size_t line = (size_t)width * 3 + 1, raw = line * (size_t)height;    /* one filter byte before each row */
    size_t blocks = (raw + 0xfffe) / 0xffff, size = 2 + raw + 5 * blocks + 4;
    uint8_t *lines = malloc(raw), *data = malloc(size);
    int bad = !lines || !data;
    if (!bad) {
        for (int y = 0; y < height; y++) {
            lines[(size_t)y * line] = 0;
            memcpy(lines + (size_t)y * line + 1, rgb + (size_t)y * (size_t)pitch, line - 1);
        }
        uint8_t *out = data;
        *out++ = 0x78, *out++ = 0x01;                           /* zlib, stored blocks */
        for (size_t at = 0; at < raw; at += 0xffff) {
            size_t n = raw - at < 0xffff ? raw - at : 0xffff;
            *out++ = at + n == raw;
            *out++ = (uint8_t)n, *out++ = (uint8_t)(n >> 8);
            *out++ = (uint8_t)~n, *out++ = (uint8_t)(~n >> 8);
            memcpy(out, lines + at, n);
            out += n;
        }
        uint32_t a = 1, b = 0;                                  /* Adler-32 of the rows */
        for (size_t i = 0; i < raw; i++) a = (a + lines[i]) % 65521, b = (b + a) % 65521;
        big_endian(out, b << 16 | a);
        uint8_t head[13] = {0};
        big_endian(head, (uint32_t)width);
        big_endian(head + 4, (uint32_t)height);
        head[8] = 8, head[9] = 2;                               /* 8 bits, red green blue */
        bad = fwrite("\x89PNG\r\n\x1a\n", 1, 8, f) != 8 || chunk(f, "IHDR", head, sizeof head) ||
              chunk(f, "IDAT", data, size) || chunk(f, "IEND", data, 0);
    }
    free(lines);
    free(data);
    return bad;
}
