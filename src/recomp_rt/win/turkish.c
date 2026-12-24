/* The grammar of a Turkish game: Turkish suffixes on names in real game text (turkish_lang.c makes the game
 * Turkish). Each hook only calls the original in another language.
 *
 * The grammar step 0x6701f0 (text, modifier before, modifier after, number, gender; returns a buffer). The
 * commentary 0x6d7b00 and report 0x6d8d10 call it for "<p1>{x}", langlib_sprintf 0x66f4e0 calls it for "word{x}"
 * in an English format and for "{x}" after a field of a translated one. A Turkish case as the modifier after
 * gives the name with its suffix. Every other modifier is one of English text, and works as in an English game.
 *
 * The byte to code step 0x5e5060 (u16 *out, const char *text): it only logs a marker that reaches the screen.
 * The slot bytes draw and measure as the Turkish letters in the glyph cache (font_cache.c), for the default
 * fonts.
 *
 * The format call 0x66f4e0 (out, format, ...). It puts the suffix on each case marker that is left in the
 * text. */
#include "win.h"
#include "turkish.h"
#include "season_names.h"
#include "turkish_data.h"
#include "turkish_text.h"
#include "turkish_screen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_ROOM 256           /* a commentary name has up to 200 bytes (0x6db2d0) */
#define RESULTS 4               /* a result stays while the next names are formed */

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
    uint32_t text = rt_arg(0), before = rt_arg(1), after = rt_arg(2);
    enum TrCase c = turkish_on() && text && after ? tr_case(win_str(after)) : TR_NONE;
    /* "{upper}" gives the first letter a capital. In a Turkish game the step's own toupper makes i into I. */
    int capital = turkish_on() && text && tr_wants_capital(before ? win_str(before) : "", after ? win_str(after) : "") &&
                  strlen(win_str(text)) < NAME_ROOM;
    /* The other modifiers come from English text that has no Turkish: the step knows no language 13 and would
     * drop them ("Arsenal{s}" would show without its "'s"). */
    if (c == TR_NONE && !capital) { turkish_as_english(o_006701f0); return; }

    wr8(g_mem, 0xb64804, 0);                /* the first write of 0x6701f0 (0x67021a) */
    static uint32_t results;
    static int next;
    if (!results) results = rt_alloc(RESULTS * NAME_ROOM);
    uint32_t out = results + (uint32_t)(next++ % RESULTS) * NAME_ROOM;
    char formed[NAME_ROOM];
    tr_suffix(win_str(text), c, formed, sizeof formed);           /* TR_NONE copies the text */
    if (capital) {
        tr_capital_first(formed);
    } else {
        if (capitals_wanted(rd32(g_mem, cpu.esp), cpu.esp + 4)) tr_upper(formed);
        log_text("form", formed);
    }
    memcpy(win_str(out), formed, sizeof formed);
    rt_ret_cdecl(out);
}

uint32_t turkish_screen_arg(uint32_t text, unsigned which)
{
    uint32_t room = turkish_arg_room(which);
    char out[TURKISH_ARG_ROOM];
    if (!text || !room || !turkish_screen_shown()) return 0;
    const char *s = win_str(text);
    if (tr_own_has(text, s)) {              /* a Turkish text that the game holds is no key; its nationality adjectives are */
        size_t n = strlen(s);
        if (n >= TURKISH_ARG_ROOM) return 0;
        memcpy(out, s, n + 1);
        if (!tr_demonyms(&turkish_screen_table, out, sizeof out)) return 0;
        memcpy(win_str(room), out, strlen(out) + 1);
        tr_own_note(room, out);
        return room;
    }
    tr_screen_context(text);
    int found = strlen(s) < TURKISH_ARG_ROOM &&
                tr_screen_text(&turkish_screen_table, s, out, sizeof out, turkish_person_text(text));
    tr_screen_context(0);
    if (!found && strlen(s) < TURKISH_ARG_ROOM) {
        memcpy(out, s, strlen(s) + 1);
        found = tr_demonyms(&turkish_screen_table, out, sizeof out);
    }
    if (!found) return 0;
    memcpy(win_str(room), out, strlen(out) + 1);
    tr_own_note(room, out);                 /* the box and the width call draw its pieces: not a text to look up */
    return room;
}

/* RECOMP_TURKISH_WIDTHS=<file> (tests and tools only): once, at the first drawn text, writes the width in pixels of the
 * English and of the Turkish text of every row of texts.tsv in each font, as the game measures it (the original width
 * function 0x5e5ad0). Lines: english, turkish, font, English width, Turkish width. tools/turkish/width_report.py reads it. */
static void width_dump(void)
{
    static int done;
    const char *path = getenv("RECOMP_TURKISH_WIDTHS");
    uint32_t room = turkish_arg_room(0);
    if (done || !path || !*path || !room) return;
    done = 1;
    FILE *f = fopen(path, "w");
    if (!f) return;
    int fonts[16], n = 0;
    memcpy(win_str(room), "WWWW", 5);
    turkish_probe_plain(1);
    for (int font = 0; font < 16; font++) {
        Cpu saved = cpu;
        uint32_t args[2] = {(uint32_t)font, room};
        uint32_t w = rt_callback(0x5e5ad0u, 2, args);
        cpu = saved;
        if ((int32_t)w > 0 && (int32_t)w < 400) fonts[n++] = font;
    }
    /* The width of each character (a line "#char", the byte, the font, the width in 1/100 pixel): a glyph has a fraction of
     * a pixel in its advance, so a character is measured 40 times in a row. A lone space measures 0 (the game leaves out
     * the spaces at the ends): the space is "a", 40 spaces and "a", less "aa". The sum of these gives the width of a text
     * within a pixel or two (text_width.py --check). */
    for (int k = 0; k < n; k++)
        for (int c = 32; c < 256; c++) {
            int32_t total[2] = {0, 0};
            for (int pass = 0; pass < (c == ' ' ? 2 : 1); pass++) {
                char *buf = win_str(room);
                if (c == ' ') {
                    if (pass) memcpy(buf, "aa", 3);
                    else { buf[0] = 'a'; memset(buf + 1, ' ', 40); buf[41] = 'a'; buf[42] = 0; }
                } else {
                    memset(buf, c, 40);
                    buf[40] = 0;
                }
                tr_own_note(room, buf);
                Cpu saved = cpu;
                uint32_t args[2] = {(uint32_t)fonts[k], room};
                total[pass] = (int32_t)rt_callback(0x5e5ad0u, 2, args);
                cpu = saved;
            }
            fprintf(f, "#char\t%d\t%d\t%d\n", c, fonts[k], c == ' ' ? (total[0] - total[1]) * 100 / 40 : total[0] * 100 / 40);
        }
    for (size_t i = 0; i < turkish_screen_table.exact_count; i++) {
        const char *english = turkish_screen_table.exact[i].english, *turkish = turkish_screen_table.exact[i].turkish;
        if (strlen(english) >= 1000 || strlen(turkish) >= 1000 || strchr(english, '\n') || strchr(turkish, '\n')) continue;
        for (int k = 0; k < n; k++) {
            int w[2];
            for (int which = 0; which < 2; which++) {
                const char *text = which ? turkish : english;
                memcpy(win_str(room), text, strlen(text) + 1);
                tr_own_note(room, text);
                Cpu saved = cpu;
                uint32_t args[2] = {(uint32_t)fonts[k], room};
                w[which] = (int32_t)rt_callback(0x5e5ad0u, 2, args);
                cpu = saved;
            }
            fprintf(f, "%s\t%s\t%d\t%d\t%d\n", english, turkish, fonts[k], w[0], w[1]);
        }
    }
    turkish_probe_plain(0);
    fclose(f);
}

void o_005e5060(void);
RT_WRAP(005e5060, text_codes)
{
    uint32_t text = rt_arg(1);
    if (turkish_on() && rd32(g_mem, cpu.esp) != 0x5e5aec) width_dump();
    /* A brace on the screen is a marker that nothing took: the tests look for this line. The width step 0x5e5ad0
     * also reads raw commentary templates (the call returns to 0x5e5aec), so only the other calls count. */
    if (turkish_on() && rd32(g_mem, cpu.esp) != 0x5e5aec && text && strchr(win_str(text), '{'))
        log_text("brace", win_str(text));
    /* A text of the C code, a competition or a nation, and a club or stadium name, is drawn and measured in its
     * Turkish spelling. The caller's text stays. */
    static char shown[TURKISH_DRAWN_ROOM], texts[TURKISH_DRAWN_ROOM];
    /* The report key holds the texts on the screen. The width step is left out, as above. */
    int on_screen = turkish_on() && text && rd32(g_mem, cpu.esp) != 0x5e5aec;
    size_t length = turkish_on() && text && turkish_drawn_room() ? strlen(win_str(text)) : TURKISH_DRAWN_ROOM;
    int changed = 0;
    /* A Turkish text that the game holds (a text of the language lookup, a box text) is no key of a table. */
    int own = length < TURKISH_DRAWN_ROOM && tr_own_has(text, win_str(text));
    if (own && turkish_screen_shown() && length < TURKISH_DRAWN_ROOM) {
        memcpy(shown, win_str(text), length + 1);
        if (tr_demonyms(&turkish_screen_table, shown, sizeof shown)) changed = 1;
        /* A competition name that the format call took as a field stays in its stored English with the Turkish
         * suffix ("Olympic Games'n\x90"); a club keeps its name (0.8.16). The text holds names of people, so only the
         * competition rows look at it (a surname Holland is no nation). */
        if (turkish_names_shown() &&
            tr_places_names(shown, sizeof shown, turkish_places, turkish_place_count, turkish_competitions, turkish_competition_count))
            changed = 1;
    }
    if (length < TURKISH_DRAWN_ROOM && !own) {
        memcpy(shown, win_str(text), length + 1);
        tr_screen_context(text);
        if (turkish_screen_shown() && tr_screen_text(&turkish_screen_table, shown, texts, sizeof texts,
                                                     turkish_person_text(text))) {
            memcpy(shown, texts, strlen(texts) + 1);
            changed = 1;
        } else if (turkish_screen_shown() && tr_demonyms(&turkish_screen_table, shown, sizeof shown)) changed = 1;
        tr_screen_context(0);
        /* A nation, continent or competition name has another length in Turkish ("Turkey", "Friendly"). A club or
         * stadium name keeps its nation word ("FK Austria Vienna" is no "FK Avusturya Vienna"). */
        if (turkish_names_shown() && !turkish_person_text(text) &&     /* the name of a person ("Chris Holland") is no nation */
            tr_places_names(shown, sizeof shown, turkish_places, turkish_place_count, turkish_nations, turkish_nation_count))
            changed = 1;
        static int draw_log = -1;
        if (draw_log < 0) draw_log = getenv("RECOMP_TURKISH_DRAWLOG") != NULL;    /* every drawn text, for the screen checks */
        if (draw_log && length > 2) {
            log_text(changed ? "shown" : "plain", changed ? shown : win_str(text));
            const char *file = season_names_file_of_text(text);
            if (file) log_text(file, win_str(text));          /* the text lies in the record of that competition */
        }
    }
    if (on_screen) turkish_report_drawn(changed ? shown : win_str(text));
    int placed = changed;
    if (!placed) { o_005e5060(); return; }
    uint32_t drawn = turkish_drawn_room();
    memcpy(win_str(drawn), shown, strlen(shown) + 1);
    tr_own_note(drawn, shown);              /* the width step may take it again: it is Turkish already */
    uint32_t at = cpu.esp + 8;
    wr32(g_mem, at, drawn);
    o_005e5060();
    /* The original keeps the length in this slot; a later read of the stack must find what it left (Q152). */
    if (rd32(g_mem, at) == drawn) wr32(g_mem, at, text);
}

void o_0066f4e0(void);
void season_squads_format_text(void);      /* season_squads.c: the squad screen texts, before the original */
RT_WRAP(0066f4e0, format_text)
{
    season_squads_format_text();
    if (!turkish_on()) { o_0066f4e0(); return; }
    uint32_t out = rt_arg(0);
    unsigned hits = turkish_lookup_hits();
    o_0066f4e0();
    /* A translated layout takes a marker after a field only if the English format of the field has one
     * (0x66f6ef to 0x66f705). The others are still in the text here. */
    if (!rt_unwinding && out) tr_fill_markers(win_str(out));
    if (!rt_unwinding && out && turkish_lookup_hits() != hits) tr_own_note(out, win_str(out));    /* a Turkish text */
}

/* The Turkish of a text for a message box of the host (SDL takes UTF-8), else the English text as it is. The text stays
 * valid until three more calls. */
const char *turkish_box_text(const char *english)
{
    static char out[4][2048];
    static unsigned next;
    char game[1024];
    if (!turkish_screen_shown() || !tr_screen_text(&turkish_screen_table, english, game, sizeof game, 0)) return english;
    char *to = out[next++ % 4];
    size_t at = 0;
    for (const unsigned char *p = (const unsigned char *)game; *p && at < sizeof out[0] - 3; p++) {
        unsigned cp = tr_unicode(*p) ? tr_unicode(*p) : *p;
        if (cp < 0x80) to[at++] = (char)cp;
        else {
            to[at++] = (char)(0xc0 | cp >> 6);
            to[at++] = (char)(0x80 | (cp & 0x3f));
        }
    }
    to[at] = 0;
    return to;
}
