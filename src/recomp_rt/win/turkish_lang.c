/* Turkish as one more language of the game: id 13, in the slot "Polish" of the name table, which no
 * language.ldb holds. Every wrap calls the original for the other ids.
 *
 * The game keeps its language in [0x9eb2dc] and the setting in game.cfg (Config::set_language 0x5d8020).
 * language.ldb has no Turkish, and no file of the game is shipped or changed:
 * - change_language 0x66eb40 loads nothing for Turkish (as for English); the lookup 0x66fbb0 gives our text
 *   for an English text, keyed by a hash of the English (tools/turkish/export_batch.py). A text without one
 *   shows in English.
 * - The commentary file is made from the player's events_eng.cfg with our G and R lines in place.
 * - The names stay English: the .lng steps (0x535930, 0x5339a0) take Turkish as English, so a Turkish game
 *   holds the same names and saves as an English one.
 * An older release with Turkish in game.cfg refuses the id (0x66ea50) and stays in English. */
#include "win.h"
#include "turkish.h"
#include "turkish_data.h"
#include "turkish_text.h"

#include <stdlib.h>
#include <string.h>

#define TURKISH 13u
#define LANGUAGE 0x009eb2dcu                    /* the language of the game, -1 before the first load */
#define LANGUAGE_NAME (0x009eb290u + 4 * TURKISH)
#define F_NEW 0x00944cf1u                       /* operator new and delete, cdecl: the caller of the lookup frees */
#define F_DELETE 0x00944c94u                    /* its strings with delete */
#define EVENTS_NAME 0x00a15c3cu                 /* "events_eng.cfg", a slot of 16 bytes */
#define LOOKUP_STRINGS 3u                       /* the result: the key, the field format, the translation, */
#define LINE_ROOM 4096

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

void o_0066eb40(void);
RT_WRAP(0066eb40, change_language)
{
    if (rt_arg(0) != TURKISH) { o_0066eb40(); return; }
    uint32_t at = cpu.esp + 4;              /* the return of the original moves the stack */
    wr32(g_mem, at, 0);
    o_0066eb40();
    wr32(g_mem, at, TURKISH);               /* the caller's argument as it was */
    if (!rt_unwinding && cpu.eax) wr32(g_mem, LANGUAGE, TURKISH);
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

/* The default leagues of the language: an id above 12 gives an error box (Setup.cpp 7689). */
void o_00827d50(void);
RT_WRAP(00827d50, default_leagues) { turkish_as_english(o_00827d50); }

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

/* lookup_translation (result, English, index or 0): 1 and the result filled, or 0. The one caller is the
 * format call 0x66f4e0, at 0x66f570, with index 0. */
void o_0066fbb0(void);
RT_WRAP(0066fbb0, lookup_translation)
{
    if (!turkish_on()) { o_0066fbb0(); return; }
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
    rt_ret_cdecl(1);
}

/* events_tur.cfg in the user folder: the player's events_eng.cfg (of the data set in use) with our lines. */
static int make_events(void)
{
    char host[2048];
    if (!win_existing_file("Data\\events_eng.cfg", host, sizeof host)) return 0;
    FILE *in = fopen(host, "rb");
    if (!in) return 0;
    int fd = win_create_file("Data\\events_tur.cfg");
    FILE *out = fd < 0 ? NULL : fdopen(fd, "wb");
    if (!out) { fclose(in); return 0; }
    char line[LINE_ROOM];
    struct TurkishLines lines = {-1, -1};
    while (fgets(line, sizeof line, in)) {
        const char *text = tr_event_line(&lines, line, turkish_events, turkish_event_count);
        if (text) fprintf(out, "%c %s\r\n", line[0], text);
        else fputs(line, out);
    }
    fclose(in);
    return !fclose(out);
}

/* match_events_read_config: an id above 12 reads the file named at 0xa15c3c, events_eng.cfg. */
void o_006d9e50(void);
RT_WRAP(006d9e50, read_events)
{
    char name[16];
    memcpy(name, win_str(EVENTS_NAME), sizeof name);
    if (turkish_on() && make_events()) memcpy(win_str(EVENTS_NAME), "events_tur.cfg", 15);
    o_006d9e50();
    memcpy(win_str(EVENTS_NAME), name, sizeof name);
}
