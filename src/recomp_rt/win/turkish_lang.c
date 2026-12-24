/* Turkish as one more language of the game: id 13, in the slot "Polish" of the name table, which no
 * language.ldb holds. Every wrap calls the original for the other ids.
 *
 * The game keeps its language in [0x9eb2dc] and the setting in game.cfg (Config::set_language 0x5d8020).
 * language.ldb has no Turkish, and no file of the game is shipped or changed:
 * - change_language 0x66eb40 loads nothing for Turkish (as for English); the lookup 0x66fbb0 gives our text
 *   for an English text, keyed by a hash of the English (tools/turkish/export_batch.py). A text without one
 *   shows in English.
 * - The commentary reads the player's events_eng.cfg as in an English game: the engine decides on the English lines and
 *   our line is put in for the draw only (turkish_events.c).
 * - The names stay English: the .lng steps (0x535930, 0x5339a0) take Turkish as English, so a Turkish game
 *   holds the same names and saves as an English one. Turkish spellings show only on the screen
 *   (turkish_names_game.c).
 * An older release with Turkish in game.cfg refuses the id (0x66ea50) and stays in English. */
#include "win.h"
#include "../host.h"
#include "turkish.h"
#include "turkish_screen.h"
#include "turkish_data.h"
#include "turkish_text.h"

#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TURKISH 13u
#define LANGUAGE 0x009eb2dcu                    /* the language of the game, -1 before the first load */
#define LANGUAGE_NAME (0x009eb290u + 4 * TURKISH)
#define F_NEW 0x00944cf1u                       /* operator new and delete, cdecl: the caller of the lookup frees */
#define F_DELETE 0x00944c94u                    /* its strings with delete */
#define LETTERS 0x00aa2154u                     /* 3 bytes for each character code */
#define LOOKUP_STRINGS 3u                       /* the result: the key, the field format, the translation, */
#define LINE_ROOM 4096
#define NATIONS 0x00ae23a8u                     /* the nation table, records of 290 bytes */
#define NATION_BYTES 0x122u
#define NATION_ENGLAND 0x009cf2e4u              /* the row of a nation in that table */
#define NATION_TURKEY 0x009cf4dcu
#define NEW_MANAGER_RESET 0x00820ed0u           /* the return of the record reset in 0x820d40 */
#define ORDINAL_TEXT 0x00de2734u                /* the static buffer of utils_format_ordinal */

int turkish_on(void) { return rd32(g_mem, LANGUAGE) == TURKISH; }

static int zone_always(void) { return 1; }

void o_0066ea50(void);
RT_WRAP(0066ea50, language_is_available)
{
    /* The one more row of Game Settings moves the blocks of that screen, so later days differ from a build without
     * Turkish for a player who opens it (Q152). The same-save runs against such a build take the row away. */
    const char *row = getenv("RECOMP_TURKISH_ROW");
    if (rt_arg(0) != TURKISH || (row && *row == '0')) { o_0066ea50(); return; }
    static uint32_t name;
    if (!name) {
        /* The game asks for every language in an English game too. A block of its own heap would move the blocks
         * that follow and change later days (Q152), so the name goes into a block of the zone. */
        int (*before)(void) = rt_heap_zone;
        rt_heap_zone = zone_always;
        name = rt_alloc_str("T\xfcrk\xe7" "e");
        rt_heap_zone = before;
    }
    wr32(g_mem, LANGUAGE_NAME, name);
    rt_ret_cdecl(1);
}

/* The six letters in the game's letter table (letter without the mark, capital, small letter): the case helpers
 * 0x90c2d0 and 0x90c2f0 and the name compare 0x90c1d0 read it. Another language gets the game's own rows back. */
static void letter_table(int turkish)
{
    static unsigned char own[6][3];
    static int on;
    unsigned char bytes[6], rows[6][3];
    if (turkish == on) return;
    tr_letter_rows(bytes, rows);
    for (int i = 0; i < 6; i++) {
        uint32_t at = LETTERS + 3u * bytes[i];
        if (turkish) memcpy(own[i], g_mem + at, 3);
        memcpy(g_mem + at, turkish ? rows[i] : own[i], 3);
    }
    fnt_turkish_letters(turkish);
    on = turkish;
}

/* The name compare of the game (a, b, case sensitive, letters to compare or 0). The sorts of the screens call it;
 * in a Turkish game they sort in Turkish alphabet order. Only those callers: a search by name and the match engine
 * keep the game's compare, which holds two names equal as before. */
static int screen_sort(uint32_t from)
{
    static const uint32_t ranges[][2] = {
        {0x418340, 0x4183f0},       /* award short list by name */
        {0x485470, 0x4877c0},       /* squad views */
        {0x4c06c0, 0x4c0800},       /* fixtures by round and home name */
        {0x53ff60, 0x540400},       /* surname, club short name and full name */
        {0x545e00, 0x545f00},       /* region names */
        {0x5f1100, 0x5f1200},       /* hall of fame */
        {0x5f3410, 0x5f3500},       /* history titles */
        {0x6b36f0, 0x6b3c00},       /* manager statistics */
        {0x6b6510, 0x6b6600},       /* match day */
        {0x765b90, 0x765c00},       /* continents */
        {0x79b040, 0x79b580},       /* officials */
        {0x8189f0, 0x81b0e0},       /* search results */
        {0x839530, 0x839600},       /* nations by nationality */
        {0x88bc50, 0x88bd00},       /* staff screen rows */
        {0x8bb190, 0x8bba10},       /* training lists */
    };
    for (size_t i = 0; i < sizeof ranges / sizeof ranges[0]; i++)
        if (from >= ranges[i][0] && from < ranges[i][1]) return 1;
    return 0;
}

void o_0090c1d0(void);
RT_WRAP(0090c1d0, compare_names)
{
    uint32_t a = rt_arg(0), b = rt_arg(1);
    if (!turkish_on() || !a || !b || !screen_sort(rd32(g_mem, cpu.esp))) { o_0090c1d0(); return; }
    static unsigned char base[256];
    for (int c = 0; c < 256; c++) base[c] = rd8(g_mem, LETTERS + 3u * (uint32_t)c);
    rt_ret_cdecl((uint32_t)tr_compare(win_str(a), win_str(b), rt_arg(2) != 0, rt_arg(3), base));
}

/* The Game Settings box (0x823950) adds a button for each language (0x55f990, return 0x823f38). The button of
 * Turkish would move the blocks of the game heap, so it takes its blocks from the zone. */
void turkish_row_call(void (*fn)(void))
{
    if (rd32(g_mem, cpu.esp) != 0x823f38u || cpu.ebp != TURKISH) { fn(); return; }
    int (*before)(void) = rt_heap_zone;
    rt_heap_zone = zone_always;
    fn();
    rt_heap_zone = before;
}

void o_0066eb40(void);
RT_WRAP(0066eb40, change_language)
{
    if (rt_arg(0) != TURKISH) {
        o_0066eb40();
        if (!rt_unwinding && cpu.eax) letter_table(0);
        return;
    }
    uint32_t at = cpu.esp + 4;              /* the return of the original moves the stack */
    wr32(g_mem, at, 0);
    o_0066eb40();
    wr32(g_mem, at, TURKISH);               /* the caller's argument as it was */
    if (!rt_unwinding && cpu.eax) {
        wr32(g_mem, LANGUAGE, TURKISH);
        tr_session_start();
        turkish_names_start();
        letter_table(1);
    }
}

/* A first start on a Turkish keyboard has no call of 0x66eb40 with Turkish: 0x66e790 only gets the number written
 * (start_language). The fonts load after game.cfg is read, so the language is settled when the first one loads. */
void turkish_font_loaded(void)
{
    if (!turkish_on()) return;
    tr_session_start();
    turkish_names_start();
    letter_table(1);
}

/* .lng: Turkish reads the English names. Called from season_comps.c, which wraps 0x5339a0. */
void turkish_names_call(void (*fn)(void))
{
    uint32_t at = cpu.esp + 4;
    if (rd32(g_mem, at) != TURKISH) { fn(); return; }
    wr32(g_mem, at, 0);
    fn();
    wr32(g_mem, at, TURKISH);
}

void o_00535930(void);
RT_WRAP(00535930, language_file_exists) { turkish_names_call(o_00535930); }

/* A call that knows no Turkish: in a Turkish game it runs as in an English one. */
void turkish_as_english(void (*fn)(void))
{
    if (!turkish_on()) { fn(); return; }
    wr32(g_mem, LANGUAGE, 0);
    fn();
    wr32(g_mem, LANGUAGE, TURKISH);
}

/* The default leagues of the language: an id above 12 gives an error box (Setup.cpp 7689). A Turkish game
 * takes the English way with Turkey's nation in the place of England's. */
void o_00827d50(void);
RT_WRAP(00827d50, default_leagues)
{
    const char *keep = getenv("RECOMP_TURKISH_NATION");     /* test switch: "0" keeps England, so a new game of each language plays equal */
    if (!turkish_on()) { o_00827d50(); return; }
    if (keep && !strcmp(keep, "0")) { turkish_as_english(o_00827d50); return; }
    uint32_t england = rd32(g_mem, NATION_ENGLAND);
    wr32(g_mem, NATION_ENGLAND, rd32(g_mem, NATION_TURKEY));
    turkish_as_english(o_00827d50);
    wr32(g_mem, NATION_ENGLAND, england);
}

/* A new manager (0x820d40) gets the nationality of the language, England for an id above 12. Its record reset
 * comes right after the choice, so Turkey goes in there. manager is the record that the caller fills. */
void turkish_new_manager(uint32_t return_to, uint32_t manager)
{
    if (return_to != NEW_MANAGER_RESET || !turkish_on()) return;
    wr32(g_mem, manager + 0x1a, rd32(g_mem, NATIONS) + NATION_BYTES * rd32(g_mem, NATION_TURKEY));
}

/* A date and an ordinal. utils_format_ordinal (number, style): style 1 is the day of a date. A Turkish date
 * takes the plain number, any other place "3.". */
void o_0090c310(void);
RT_WRAP(0090c310, ordinal)
{
    uint32_t number = rt_arg(0);
    if (!turkish_on() || !number) { o_0090c310(); return; }
    snprintf(win_str(ORDINAL_TEXT), 12, (rt_arg(1) & 0xffu) == 1 ? "%u" : "%u.", (unsigned)number);
    rt_ret_cdecl(ORDINAL_TEXT);
}

/* The two short dates of Date.cpp (out, ...), thiscall on {day of the year, year}: "14.7.01" becomes
 * "14.07.2001". */
static void short_date(void (*original)(void))
{
    if (!turkish_on()) { original(); return; }
    uint32_t out = rt_arg(0), room = rt_arg(1);                 /* the size of the caller's buffer */
    int year = (int)rd16(g_mem, cpu.ecx + 2);
    original();
    /* A printed page has a column of 8 characters for a date, so there the year keeps its two figures. */
    if (!rt_unwinding && out && cpu.eax) tr_long_date(win_str(out), room, year, print_writer_runs() ? 2 : 4);
}

void o_0054a650(void);
RT_WRAP(0054a650, date_short) { short_date(o_0054a650); }
void o_0054a950(void);
RT_WRAP(0054a950, date_short_day) { short_date(o_0054a950); }

/* 1 if the player types on a Turkish keyboard. RECOMP_KEYBOARD=tr (or any other value) answers for the tests. */
static int turkish_keyboard(void)
{
    const char *test = getenv("RECOMP_KEYBOARD");
    if (test) return !strcmp(test, "tr");
    int primary = host_keyboard_primary();
    if (primary) return primary == 0x1f;
    return tr_turkish_keys((uint32_t)SDL_GetKeyFromScancode(SDL_SCANCODE_E),
                           (uint32_t)SDL_GetKeyFromScancode(SDL_SCANCODE_R),
                           (uint32_t)SDL_GetKeyFromScancode(SDL_SCANCODE_I));
}

/* The start language of the keyboard layout (0x66e790); it has no Turkish. game.cfg, read later, wins. */
void o_0066e790(void);
RT_WRAP(0066e790, start_language)
{
    o_0066e790();
    if (!rt_unwinding && turkish_keyboard()) wr32(g_mem, LANGUAGE, TURKISH);
}

static uint32_t game_call(uint32_t fn, uint32_t arg)
{
    Cpu saved = cpu;
    uint32_t result = rt_callback(fn, 1, &arg);
    cpu = saved;
    return result;
}

static void set_string(uint32_t slot, const char *s)
{
    uint32_t old = rd32(g_mem, slot), n = (uint32_t)strlen(s) + 1;
    if (old) game_call(F_DELETE, old);
    uint32_t p = game_call(F_NEW, n);
    memcpy(win_str(p), s, n);
    wr32(g_mem, slot, p);
}

static int by_key(const void *key, const void *row)
{
    uint64_t a = *(const uint64_t *)key, b = ((const struct TurkishText *)row)->key;
    return a < b ? -1 : a > b;
}

static unsigned lookup_hits;
unsigned turkish_lookup_hits(void) { return lookup_hits; }

/* Texts that the game formats and then keeps in a save or compares later stay English in memory (the list is
 * tr_keep_english, turkish_text.c). They show in Turkish when they are drawn (data/turkish/texts.tsv). */
/* lookup_translation (result, English, index or 0): 1 and the result filled, or 0. The one caller is the
 * format call 0x66f4e0, at 0x66f570, with index 0. */
void o_0066fbb0(void);
RT_WRAP(0066fbb0, lookup_translation)
{
    if (!turkish_on()) { o_0066fbb0(); return; }
    if (tr_keep_english(win_str(rt_arg(1)))) { rt_ret_cdecl(0); return; }
    uint32_t result = rt_arg(0), english = rt_arg(1);
    char key[LINE_ROOM];
    tr_lookup_key(win_str(english), key, sizeof key);
    uint64_t hash = tr_hash(key);
    const struct TurkishText *t = bsearch(&hash, turkish_texts, turkish_text_count, sizeof *turkish_texts, by_key);
    if (!t) { rt_ret_cdecl(0); return; }
    /* The second string is the field format, not the English text, and each number names the field of one 0x08
     * of the translation (0x66f6e9 to 0x66f742). */
    char format[LINE_ROOM], text[LINE_ROOM];
    int real[TR_FIELDS], numbers[TR_FIELDS];
    int fields = tr_field_format(win_str(english), format, sizeof format, real);
    if (!tr_place_fields(t->text, real, fields, text, sizeof text, numbers)) { rt_ret_cdecl(0); return; }
    set_string(result, key);
    set_string(result + 4, format);
    set_string(result + 8, text);
    for (uint32_t i = 0; i < TR_FIELDS; i++)
        wr32(g_mem, result + 4 * (LOOKUP_STRINGS + i), (uint32_t)numbers[i]);
    lookup_hits++;
    tr_own_note(rd32(g_mem, result + 8), text);          /* the text, as the game holds it: drawn through 0x5e5060 */
    rt_ret_cdecl(1);
}


/* A save of 0.8.14 holds Turkish texts that the game keeps (turkish_text.c KEPT): after a load they become English
 * again. Runs in every language, since an English game can load such a save. */
void turkish_save_repair(void)
{
    uint32_t top = rt_heap_top();
    if (top <= RT_HEAP_BASE || top - RT_HEAP_BASE > 0x40000000u) return;
    size_t n = tr_repair_english(g_mem + RT_HEAP_BASE, top - RT_HEAP_BASE);
    if (n) fprintf(stderr, "cm0102_recomp: %zu Turkish texts of the save are English again.\n", n);
}

/* The day function 0x697c40 (frame 0x2c0 bytes, sub esp at 0x697c5b) reads the byte [esp+0x2b] at 0x6984ad ("movsx eax,
 * byte ptr [esp+0x2b]") and at 0x6987d6, 0x698d09, 0x698e97, 0x6996fd, 0x6997c8. Two places set it: 0x697f25 ("mov byte
 * ptr [esp+0x2b], bl") and 0x6989d0 ("mov byte ptr [esp+0x2b], al", the byte at +0x3e of an object). The loop over the
 * clubs ends at 0x69ab64 ("jl 0x697c95", the club count at [0xae235c], 0x245 bytes a club): the byte is not set again
 * for each club. A club on a path that sets nothing reads the value of an earlier club of the same call, and the first
 * club reads what an earlier call left on the stack. That decides whether the game calls the random function with
 * 2000 at 0x6984c9. A Turkish game leaves other bytes than an English game (longer texts, the lookup path), so the
 * two languages played other days (found with tests/turkish/lang_diverge.py, 0.8.16).
 * Since 0.8.16 the stack under the frame is cleared once before every call, in every language: the first read is 0, and
 * the later clubs read the value of an earlier club, the same in both languages. New games, and possibly loaded saves,
 * can play differently from 0.8.15. RECOMP_CLEAR_DAY_STACK=0 keeps the old behaviour (the same-save check against a
 * build before 0.8.16 needs it). */
void o_00697c40(void);
RT_WRAP(00697c40, day_stack)
{
    static int on = -1;
    if (on < 0) { const char *e = getenv("RECOMP_CLEAR_DAY_STACK"); on = !(e && !strcmp(e, "0")); }
    if (on && cpu.esp > 0x400) memset(g_mem + cpu.esp - 0x300, 0, 0x2fc);
    o_00697c40();
}
