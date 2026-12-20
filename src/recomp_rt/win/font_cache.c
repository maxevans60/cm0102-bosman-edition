/* A glyph cache of its own for the zone time (fault F527, the Rules tab of the Options box).
 *
 * The four T2K fonts of the game (0xaebdf4, t2k_fonts_static_init 0x5e25d0) each keep the pictures of the
 * characters that they draw in a cache: FONT::get_cached_glyph 0x5b1ba0 looks a character up in the array at
 * state + 0x1b (state = [FONT]), with the count at state + 0x1f, and moves it to the front. A character that is
 * not there gets a 0x21-byte entry (operator new 0x944cf1, at 0x5b1c52) and a picture (0x5b1ee9), and the array
 * grows by realloc 0x945667 (0x5b1c48). At 256 entries the last entry is used again: its picture is freed (0x5b1c2e).
 *
 * In the zone time (heap.c: the Options box, the player search, the update notice) those blocks come from the
 * zone, but the cache itself stays: a character that the box drew first is in the cache after the box closes, so
 * the game does not allocate it on the heap where it would have, and the box can push the game's own entries out.
 * The Rules tab draws characters that no other tab draws, so opening it gave a different game 14 days later
 * (v0.8.6, options-rule-tab against options in smoke_run.py --options).
 *
 * The fix: in the zone time each font uses a second cache. The wrap of 0x5b1ba0 puts the second array and count
 * in the font state for the call and puts the game's back after it. The game's cache is then the same with the
 * box open or not, also its order. The second cache keeps its blocks in the zone from one zone time to the next.
 * FONT::unload 0x5b1940 (a new font file, 0x5b0b60, and the end of the program) frees the second cache of that font
 * as it frees the game's, so a new font file never shows the old pictures. Nothing changes outside the zone time.
 * RECOMP_ZONE_GLYPHS=0 (a test switch) turns this off, for the check that shows the difference.
 *
 * The second cache also holds the letters of code page 1252 that a byte does not reach, such as the s with caron
 * of "Domžale" (below), and in a Turkish game the six Turkish letters of the slot bytes. */
#include "win.h"
#include "cp1252.h"
#include "turkish.h"
#include "turkish_text.h"

#include <stdlib.h>
#include <string.h>

#define STATE_CACHE 0x1bu           /* in the font state: GlyphEntry *[] */
#define STATE_COUNT 0x1fu           /* in the font state: int, at most 256 */
#define ENTRY_PICTURE 0x14u         /* in a GlyphEntry: the picture, freed by 0x5b1940 and at 0x5b1c2e */
#define F_DELETE 0x00944c94u        /* operator delete, cdecl (block), as 0x5b1968 */
#define F_FREE 0x009452cau          /* CRT free, cdecl (block), as 0x5b1984 for the array */
#define FONTS 8                     /* the game has four; room for a state that is made again */

static struct { uint32_t state, cache, count; } second[FONTS];

void o_005b1ba0(void);              /* the original FONT::get_cached_glyph (RT_WRAP) */
void o_005b1940(void);              /* the original FONT::unload (RT_WRAP) */

static int zone_glyphs_off(void)
{
    static int off = -1;
    if (off < 0) {
        const char *v = getenv("RECOMP_ZONE_GLYPHS");
        off = v && !strcmp(v, "0");
    }
    return off;
}

static int zone_now(void) { return !rt_heap_bump && rt_heap_zone && rt_heap_zone() && !zone_glyphs_off(); }

static int find(uint32_t state, int make)
{
    int empty = -1;
    for (int i = 0; i < FONTS; i++) {
        if (second[i].state == state) return i;
        if (!second[i].state && empty < 0) empty = i;
    }
    if (!make || empty < 0) return -1;
    second[empty].state = state;
    second[empty].cache = second[empty].count = 0;
    return empty;
}

static void call1(uint32_t fn, uint32_t arg)
{
    Cpu saved = cpu;
    rt_callback(fn, 1, &arg);
    cpu = saved;
}

/* One call with the second cache of the state in place of the game's. */
static void second_cache_call(uint32_t state, int i)
{
    uint32_t game_cache = rd32(g_mem, state + STATE_CACHE), game_count = rd32(g_mem, state + STATE_COUNT);
    wr32(g_mem, state + STATE_CACHE, second[i].cache);
    wr32(g_mem, state + STATE_COUNT, second[i].count);
    o_005b1ba0();
    second[i].cache = rd32(g_mem, state + STATE_CACHE);
    second[i].count = rd32(g_mem, state + STATE_COUNT);
    wr32(g_mem, state + STATE_CACHE, game_cache);
    wr32(g_mem, state + STATE_COUNT, game_count);
}

static int zone_always(void) { return 1; }

/* FONT::get_cached_glyph, thiscall (FONT *, style flags, size, character), returns the GlyphEntry. */
RT_WRAP(005b1ba0, font_get_cached_glyph)
{
    uint32_t self = cpu.ecx, entry = cpu.esp;
    uint32_t ret = rd32(g_mem, entry), style = rt_arg(0), size = rt_arg(1), character = rt_arg(2);
    uint32_t state = self ? rd32(g_mem, self) : 0;
    uint32_t code = character & 0xffffu;
    /* In a Turkish game the game's cache takes the plain letter of a Turkish letter, and the letter itself goes
     * into the second cache below. Each new character in the game's cache takes a block of its heap, so a club or
     * player shown in Turkish spelling would else move later blocks and change later days (Q152). */
    uint32_t plain = code < 0x100 && turkish_on() ? tr_plain((unsigned char)code) : code;
    if (plain != code) wr32(g_mem, entry + 12, plain);
    int i = state && zone_now() ? find(state, 1) : -1;
    if (i < 0) o_005b1ba0();
    else second_cache_call(state, i);
    if (plain != code && rd32(g_mem, entry + 12) == plain) wr32(g_mem, entry + 12, character);

    /* The letters of the bytes 0x80 to 0x9f (0x80, the euro sign, draws without this). The game's text holds
     * them as bytes, and the fonts have them only at their Unicode code points: a byte gives the empty box. The
     * call above keeps that box in the game's cache, so the game's heap is the same as with the box on the screen
     * (with a letter's picture in its place, the same save played another day). The letter is a second glyph, in
     * the second cache with its blocks in the zone, and the caller gets that one. A Turkish game takes the six
     * Turkish letters the same way; its slot bytes go before 1252. */
    uint32_t letter = cp1252_glyph_code((unsigned short)code);
    if (code < 0x100 && tr_unicode((unsigned char)code) && turkish_on()) letter = tr_unicode((unsigned char)code);
    if (rt_unwinding || !state || (letter == code && plain == code) || code == 0x80) return;
    i = find(state, 1);
    if (i < 0) return;
    wr32(g_mem, entry, ret);
    wr32(g_mem, entry + 4, style);
    wr32(g_mem, entry + 8, size);
    wr32(g_mem, entry + 12, letter);
    cpu.esp = entry;
    cpu.ecx = self;
    int (*before)(void) = rt_heap_zone;
    rt_heap_zone = zone_always;
    second_cache_call(state, i);
    rt_heap_zone = before;
}

/* FONT::unload, thiscall (FONT *): frees the game's cache, then the second cache of the same state. */
RT_WRAP(005b1940, font_unload)
{
    uint32_t state = cpu.ecx ? rd32(g_mem, cpu.ecx) : 0;
    o_005b1940();
    int i = state ? find(state, 0) : -1;
    if (i < 0) return;
    for (uint32_t k = 0; k < second[i].count; k++) {
        uint32_t entry = rd32(g_mem, second[i].cache + k * 4);
        uint32_t picture = rd32(g_mem, entry + ENTRY_PICTURE);
        if (picture) call1(F_DELETE, picture);
        call1(F_DELETE, entry);
    }
    if (second[i].cache) call1(F_FREE, second[i].cache);
    second[i].state = second[i].cache = second[i].count = 0;
}
