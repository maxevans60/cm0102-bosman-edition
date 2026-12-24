/* The Turkish names in a Turkish game (data/turkish: people/<database>.tsv and places.tsv). Only shown text changes. No
 * staff record, name row, club or stadium record changes, so the season rules find their clubs by the stored
 * name and a save holds the same names as an English game.
 *
 * A person is changed by record, never by name: the two name formatters of the game get a copy of the record
 * with the Turkish name rows. A person of another nation with the same name keeps it.
 * - database_format_staff_name 0x53dba0 (staff, buffer, size, style).
 * - database_format_name_from_ids 0x53e140 (first, second, common id, buffer, size, style, staff index).
 *
 * Clubs and stadiums are changed only as they are drawn (turkish.c): the game reads its own formatted texts
 * back, so a text keeps the stored name, and its suffix follows the Turkish spelling (tr_sound_words).
 *
 * RECOMP_TURKISH_NAMES=0 takes all of it away, for the test that compares a Turkish game with and without. */
#include "win.h"
#include "turkish.h"
#include "turkish_data.h"
#include "season_names.h"
#include "seasons_db.h"

#include <stdlib.h>
#include <string.h>

#define NATIONS 0x00ae23a8u             /* the nation table, records of 290 bytes */
#define NATION_BYTES 0x122u
#define NATION_TURKEY 0x009cf4dcu       /* the row of Turkey in it */
#define STAFF_COUNT 0x00ae2364u
#define STAFF_TABLE 0x00ae23bcu
#define STAFF_BYTES 0x6eu
#define FIRST_NAMES 0x00ae23f0u
#define NAME_ROW 60u
#define FORMAT_STRINGS 0x0053e2e0u      /* (first, second, common, buffer, size, style) */
#define COPIES 8                        /* a copy stays while the next names are formatted */
#define COPY_BYTES (STAFF_BYTES + 3 * NAME_ROW)

static uint32_t copies, drawn, arg_rooms;

/* The buffers that the name formatters filled lately (a drawn text that is one of them is a person's name). */
#define RECENT 64
static uint32_t recent[RECENT];
static unsigned recent_next;
static void note_name_buffer(uint32_t buffer)
{
    if (buffer) recent[recent_next++ % RECENT] = buffer;
}
int turkish_person_text(uint32_t text)
{
    for (unsigned i = 0; i < RECENT; i++) if (recent[i] == text) return 1;
    return 0;
}

static int probe_plain;
void turkish_probe_plain(int on) { probe_plain = on; }

int turkish_screen_shown(void)
{
    static int off = -1;
    if (probe_plain) return 0;
    if (off < 0) {
        const char *test = getenv("RECOMP_TURKISH_SCREEN");
        off = test && *test == '0';
    }
    return !off && turkish_on();
}

/* The position words that the runtime's own screens build (the Best XI, the saved teams, the tactic list): the words
 * of the game's language.ldb in Turkish (data/turkish/text.tsv), as game bytes: Sağ is S and the slot of ğ. */
const char *turkish_position(const char *english)
{
    static const struct { const char *english, *turkish; } words[] = {
        {"GK", "KL"}, {"SW", "L"}, {"D", "D"}, {"DM", "DOS"}, {"M", "OS"}, {"AM", "OOS"}, {"F", "FV"},
        {"L", "Sl"}, {"C", "M"}, {"R", "S\x8d"}};
    if (!turkish_screen_shown()) return english;
    for (unsigned i = 0; i < sizeof words / sizeof *words; i++)
        if (!strcmp(words[i].english, english)) return words[i].turkish;
    return english;
}

/* A word of a runtime screen that the screen table holds (Inj, Int, Out of the pick list), in a Turkish game its Turkish. */
const char *turkish_word(const char *english)
{
    static char out[4][128];
    static unsigned next;
    if (!turkish_screen_shown()) return english;
    char *to = out[next++ % 4];
    return tr_screen_text(&turkish_screen_table, english, to, sizeof out[0], 0) ? to : english;
}

/* The code of a substitute: SB1 in English, Y1 in Turkish (as the tactics list of the original draws it). */
const char *turkish_bench_format(void) { return turkish_screen_shown() ? "Y%d" : "SB%d"; }

int turkish_names_shown(void)
{
    static int off = -1;
    if (off < 0) {
        const char *test = getenv("RECOMP_TURKISH_NAMES");
        off = test && *test == '0';
    }
    return !off && turkish_on();
}

static int zone_always(void) { return 1; }

/* A block of the zone: a block of the game heap would move the blocks that follow and change later days. */
void turkish_names_start(void)
{
    if (turkish_names_shown()) {
        tr_upper_words(turkish_upper_words, turkish_upper_word_count);
        tr_sound_words(turkish_sound_words, turkish_sound_word_count);
    }
    tr_screen_file_source(season_names_file_of_text);
    tr_screen_loaded_source(season_names_file_loaded);
    tr_screen_season_source(season_names_shown_season);   /* the name of a competition depends on the season */
    if (copies) return;
    int (*before)(void) = rt_heap_zone;
    rt_heap_zone = zone_always;
    copies = rt_alloc(COPIES * COPY_BYTES);
    drawn = rt_alloc(TURKISH_DRAWN_ROOM);
    arg_rooms = rt_alloc(TURKISH_ARG_ROOMS * TURKISH_ARG_ROOM);
    rt_heap_zone = before;
}

uint32_t turkish_drawn_room(void) { return drawn; }
uint32_t turkish_arg_room(unsigned which) { return arg_rooms && which < TURKISH_ARG_ROOMS ? arg_rooms + which * TURKISH_ARG_ROOM : 0; }

/* The people table of the database that this game plays: the data set folder is identified by its files (a folder
 * of another name is the same database), the game's own Data is 3.9.68. A database that the game does not know
 * (an edited one, a custom one) takes the table of 3.9.68: a person is found by names and birth date, so a table
 * of another database finds only the people who are the same in both. */
static const struct TurkishPeople *people_table(void)
{
    static char folder[1100];
    static const struct TurkishPeople *table;
    static int known;
    const char *dir = win_data_set_dir();
    if (known && !strcmp(folder, dir)) return table;
    snprintf(folder, sizeof folder, "%s", dir);
    const SeasonKnownDb *db = dir[0] ? seasons_db_identify(dir) : NULL;
    table = tr_people_table(turkish_people_tables, turkish_people_table_count, db ? db->name : "3.9.68");
    if (!table) table = tr_people_table(turkish_people_tables, turkish_people_table_count, "3.9.68");
    known = 1;
    return table;
}

/* The shift of the dates of birth that this game holds (season_dates.c moves the years of a new game in memory, and
 * a save holds the moved data with no record of it): the stored years of the people table plus a shift. Found from the
 * Turkish people of the staff table, each of whom has one row of that table with his names and day, and kept for the
 * data that it was found in: the key is the table, the count and the dates of birth of a sample of rows. */
static int game_shift(const struct TurkishPeople *table)
{
    static int shift;
    static uint32_t key[4];
    static const struct TurkishPeople *key_table;
    uint32_t count = rd32(g_mem, STAFF_COUNT), base = rd32(g_mem, STAFF_TABLE), sample = 0;
    for (uint32_t i = 0; i < count; i += 211) sample = sample * 31 + rd32(g_mem, base + i * STAFF_BYTES + 0x10);
    if (key_table == table && key[0] == base && key[1] == count && key[2] == sample) return shift;
    key_table = table; key[0] = base; key[1] = count; key[2] = sample;
    unsigned votes[TR_SHIFT_MAX + 1] = {0};
    uint32_t turkey = rd32(g_mem, NATIONS) + NATION_BYTES * rd32(g_mem, NATION_TURKEY);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t staff = base + i * STAFF_BYTES;
        if (rd32(g_mem, staff + 0x1a) != turkey) continue;
        uint32_t rows[3];
        const char *stored[3];
        int ok = 1;
        for (int k = 0; k < 3; k++) {
            rows[k] = rd32(g_mem, staff + 4 + 4 * (uint32_t)k);
            stored[k] = rows[k] ? win_str(rows[k]) : "";
            if (!rows[k]) ok = 0;
        }
        if (ok) tr_person_vote(table, stored[0], stored[1], stored[2], rd16(g_mem, staff + 0x10), rd16(g_mem, staff + 0x12), votes);
    }
    shift = tr_shift_of_votes(votes);
    return shift;
}

uint32_t turkish_person_record(uint32_t staff)
{
    static unsigned next;
    if (!staff || !copies || !turkish_names_shown()) return staff;
    if (rd32(g_mem, staff + 0x1a) != rd32(g_mem, NATIONS) + NATION_BYTES * rd32(g_mem, NATION_TURKEY)) return staff;
    uint32_t rows[3];
    const char *stored[3];
    for (int i = 0; i < 3; i++) {
        rows[i] = rd32(g_mem, staff + 4 + 4 * (uint32_t)i);
        stored[i] = rows[i] ? win_str(rows[i]) : "";
    }
    struct TurkishPerson who;
    const struct TurkishPeople *table = people_table();
    if (!tr_person_shifted(table, stored[0], stored[1], stored[2], rd16(g_mem, staff + 0x10), rd16(g_mem, staff + 0x12),
                           game_shift(table), &who))
        return staff;
    const char *shown[3] = {who.new_first, who.new_second, who.new_common};
    uint32_t copy = copies + (next++ % COPIES) * COPY_BYTES;
    memcpy(g_mem + copy, g_mem + staff, STAFF_BYTES);
    for (int i = 0; i < 3; i++) {
        if (!rows[i]) continue;
        uint32_t row = copy + STAFF_BYTES + (uint32_t)i * NAME_ROW;
        memcpy(g_mem + row, g_mem + rows[i], NAME_ROW);
        memcpy(g_mem + row, shown[i], strlen(shown[i]) + 1);    /* the same length as the stored name */
        wr32(g_mem, copy + 4 + 4 * (uint32_t)i, row);
    }
    return copy;
}

void o_0053dba0(void);
RT_WRAP(0053dba0, format_staff_name)
{
    uint32_t staff = rt_arg(0), shown = turkish_person_record(staff);
    note_name_buffer(rt_arg(1));
    if (shown == staff) { o_0053dba0(); return; }
    uint32_t at = cpu.esp + 4;              /* the return of the original moves the stack */
    wr32(g_mem, at, shown);
    o_0053dba0();
    if (rd32(g_mem, at) == shown) wr32(g_mem, at, staff);    /* a slot that the original reused stays */
}

void o_0053e140(void);
RT_WRAP(0053e140, format_name_from_ids)
{
    uint32_t ids[3], args[6];
    for (int i = 0; i < 3; i++) ids[i] = rt_arg(i);
    for (int i = 3; i < 6; i++) args[i] = rt_arg(i);
    int index = (int)rt_arg(6);
    note_name_buffer(args[3]);
    o_0053e140();
    /* A size under 0x69 is the error box of the original, which was shown already. */
    if (rt_unwinding || !args[3] || (int16_t)args[4] < 0x69 || index < 0 || (uint32_t)index >= rd32(g_mem, STAFF_COUNT) || !turkish_names_shown()) return;
    uint32_t staff = rd32(g_mem, STAFF_TABLE) + (uint32_t)index * STAFF_BYTES;
    /* The ids may be those of another person than the index, as the original allows for. */
    for (int i = 0; i < 3; i++) {
        uint32_t row = rd32(g_mem, staff + 4 + 4 * (uint32_t)i);
        if (row && row != rd32(g_mem, FIRST_NAMES + 4 * (uint32_t)i) + ids[i] * NAME_ROW) return;
    }
    uint32_t shown = turkish_person_record(staff);
    if (shown == staff) return;
    for (int i = 0; i < 3; i++) args[i] = rd32(g_mem, shown + 4 + 4 * (uint32_t)i);
    Cpu saved = cpu;
    rt_callback(FORMAT_STRINGS, 6, args);
    cpu = saved;
}
