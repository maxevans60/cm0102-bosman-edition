/* The Turkish proof (slice 1): Turkish suffixes on names in real game text, and the six Turkish letters drawn
 * from free byte slots. Off unless RECOMP_TURKISH names a text file; then the game is not the English game.
 *
 * Three hooks, each of which only calls the original when the switch is off:
 *
 * The grammar step 0x6701f0 (text, modifier before, modifier after, number, gender; returns a buffer). The
 * commentary 0x6d7b00 and report 0x6d8d10 call it for "<p1>{x}", langlib_sprintf 0x66f4e0 calls it for "word{x}"
 * in an English format and for "{x}" after a field of a translated one. A Turkish case as the modifier after
 * gives the name with its suffix.
 *
 * The byte to code step 0x5e5060 (u16 *out, const char *text). The line draw 0x5e5160 and the text width
 * 0x5e5ad0 both call it, so the slot bytes draw and measure as the Turkish letters.
 *
 * The format call 0x66f4e0 (out, format, ...). It puts the suffix on each case marker that is left in the
 * text, and it has test formats: each line of the file is "English format<TAB>Turkish format" in
 * UTF-8, "\n" as two characters; the fields are %s and %d and stay in the order of the English format. */
#include "win.h"
#include "turkish.h"
#include "turkish_text.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FORMATS_MAX 32
#define FORMAT_ROOM 512
#define NAME_ROOM 256           /* a commentary name has up to 200 bytes (0x6db2d0) */
#define RESULTS 4               /* a result stays while the next names are formed */

static int state = -1;
static struct { char english[FORMAT_ROOM]; char turkish[FORMAT_ROOM]; uint32_t guest; } formats[FORMATS_MAX];
static int nformats;

static void unescape(char *s)
{
    char *out = s;
    for (; *s; s++)
        if (s[0] == '\\' && s[1] == 'n') { *out++ = '\n'; s++; }
        else *out++ = *s;
    *out = 0;
}

static void load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "recomp: turkish: cannot read %s\n", path); return; }
    char line[2 * FORMAT_ROOM];
    while (nformats < FORMATS_MAX && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *tab = strchr(line, '\t');
        if (!tab || line[0] == '#') continue;
        *tab = 0;
        unescape(line);
        unescape(tab + 1);
        tr_from_utf8(formats[nformats].english, FORMAT_ROOM, line);
        tr_from_utf8(formats[nformats].turkish, FORMAT_ROOM, tab + 1);
        nformats++;
    }
    fclose(f);
}

int turkish_on(void)
{
    if (state < 0) {
        const char *path = getenv("RECOMP_TURKISH");
        state = path && *path;
        if (state) {
            load(path);
            fprintf(stderr, "recomp: turkish proof on, %d formats\n", nformats);
        }
    }
    return state;
}

/* Where the commentary and the report turn the result into capitals (tags <tc>, <p1c>): each call site and
 * where its frame holds the tag. The capitals of the original make i into I, so the result goes in capitals
 * already. sp is the stack pointer before the return address of the call. */
static int capitals_wanted(uint32_t site, uint32_t sp)
{
    uint32_t after = sp + 0x14, tag;    /* the frame once the five arguments are gone */
    switch (site) {
    case 0x6d7e3f: tag = cpu.esi + (uint32_t)(int16_t)cpu.edi + 3; break;
    case 0x6d7fba: tag = cpu.esi + (uint32_t)(int16_t)rd16(g_mem, after + 0x14) + 3; break;
    case 0x6d8ee0: case 0x6d8ff0: tag = cpu.esi + (uint32_t)(int16_t)rd16(g_mem, after + 0x10) + 3; break;
    case 0x6d818a: tag = rd32(g_mem, sp + 0x3c); break;
    case 0x6d91ad: tag = rd32(g_mem, sp + 0x2c); break;
    default: return 0;
    }
    uint8_t c = rd8(g_mem, tag);
    return c == 'C' || c == 'c';
}

static void log_text(const char *what, const char *s)
{
    fprintf(stderr, "recomp: turkish %s ", what);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned cp = tr_unicode(*p) ? tr_unicode(*p) : *p;
        if (cp < 0x80) fputc((int)cp, stderr);
        else fprintf(stderr, "%c%c", 0xc0 | cp >> 6, 0x80 | (cp & 0x3f));
    }
    fputc('\n', stderr);
}

void o_006701f0(void);
RT_WRAP(006701f0, grammar_modifier)
{
    uint32_t text = rt_arg(0), after = rt_arg(2);
    enum TrCase c = turkish_on() && text && after ? tr_case(win_str(after)) : TR_NONE;
    if (c == TR_NONE) { o_006701f0(); return; }

    wr8(g_mem, 0xb64804, 0);                /* the first write of 0x6701f0 (0x67021a) */
    static uint32_t results;
    static int next;
    if (!results) results = rt_alloc(RESULTS * NAME_ROOM);
    uint32_t out = results + (uint32_t)(next++ % RESULTS) * NAME_ROOM;
    char formed[NAME_ROOM];
    tr_suffix(win_str(text), c, formed, sizeof formed);
    if (capitals_wanted(rd32(g_mem, cpu.esp), cpu.esp + 4)) tr_upper(formed);
    log_text("form", formed);
    memcpy(win_str(out), formed, sizeof formed);
    rt_ret_cdecl(out);
}

void o_005e5060(void);
RT_WRAP(005e5060, text_codes)
{
    uint32_t out = rt_arg(0), text = rt_arg(1);
    /* A brace on the screen is a marker that nothing took: the tests look for this line. The width step 0x5e5ad0
     * also reads raw commentary templates (the call returns to 0x5e5aec), so only the other calls count. */
    if (turkish_on() && rd32(g_mem, cpu.esp) != 0x5e5aec && text && strchr(win_str(text), '{'))
        log_text("brace", win_str(text));
    o_005e5060();
    if (rt_unwinding || !turkish_on()) return;
    for (uint16_t code; (code = rd16(g_mem, out)) != 0; out += 2)
        if (code < 0x100 && tr_unicode((unsigned char)code)) wr16(g_mem, out, tr_unicode((unsigned char)code));
}

/* In an English game 0x66f4e0 takes one argument for each '{' and '[' of the format (0x66f7fe) before the
 * first field: the number and gender that the grammar of the format reads. */
static uint32_t marker_count(const char *s)
{
    uint32_t n = 0;
    for (; *s; s++) n += *s == '{' || *s == '[';
    return n;
}

/* The fields of a format that holds only %s and %d, one argument each; %% takes none. */
static uint32_t field_count(const char *s)
{
    uint32_t n = 0;
    for (; *s; s++)
        if (*s == '%' && s[1]) { n += s[1] != '%'; s++; }
    return n;
}

void o_0066f4e0(void);
static void format_call(void)
{
    const char *english = win_str(rt_arg(1));
    int i = 0;
    while (i < nformats && strcmp(english, formats[i].english)) i++;
    if (i >= nformats) { o_0066f4e0(); return; }

    /* The Turkish format has its own markers, so the call gets its own argument list: one 0 for each of
     * them, then the fields of the caller. It lies below the caller's stack; the caller pops its own. */
    if (!formats[i].guest) formats[i].guest = rt_alloc_str(formats[i].turkish);
    uint32_t entry = cpu.esp, skip = marker_count(formats[i].english), own = marker_count(formats[i].turkish);
    uint32_t fields = field_count(formats[i].english);
    uint32_t frame = entry - 4 * (3 + own + fields);
    wr32(g_mem, frame, rd32(g_mem, entry));
    wr32(g_mem, frame + 4, rd32(g_mem, entry + 4));
    wr32(g_mem, frame + 8, formats[i].guest);
    for (uint32_t k = 0; k < own; k++) wr32(g_mem, frame + 12 + 4 * k, 0);
    for (uint32_t k = 0; k < fields; k++)
        wr32(g_mem, frame + 12 + 4 * (own + k), rd32(g_mem, entry + 12 + 4 * (skip + k)));
    cpu.esp = frame;
    o_0066f4e0();
    if (!rt_unwinding) cpu.esp = entry + 4;
}

RT_WRAP(0066f4e0, format_text)
{
    if (!turkish_on()) { o_0066f4e0(); return; }
    uint32_t out = rt_arg(0);
    format_call();
    /* A translated layout takes a marker after a field only if the English format of the field has one
     * (0x66f6ef to 0x66f705). The others are still in the text here. */
    if (!rt_unwinding && out) tr_fill_markers(win_str(out));
}
