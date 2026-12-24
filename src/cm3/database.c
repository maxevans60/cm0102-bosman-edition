#include "database.h"
#include "key_index.h"
#include "langlib.h"
#include "progress_box.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char *os_find_file_ci(const char *dir, const char *name);

/*
 * The loader of Database.cpp and the readers of Db_files.cpp. See
 * database.h. The id pass and the staff pass are in database_links.c.
 */

/* The load makes 47 calls of the progress box, steps 0 to 46. */
#define DB_PROGRESS_TOTAL 46
/* Staff and player rows that the load allocates but does not count. */
#define DB_SPARE_ROWS 0x52d
#define DB_RESERVE_STAFF 23000    /* 0x59d8 */
#define DB_RESERVE_COMPS 127      /* 0x7f */
#define DB_MANAGER_ROWS 16

s32 g_db_index_header[2];
db_index_entry_t g_db_index[DB_INDEX_ENTRIES];
s32 g_db_shared;

club_t *g_clubs;
s32 g_club_count;
club_t *g_nat_clubs;
s32 g_nat_club_count;
colour_t *g_colours;
s32 g_colour_count;
continent_t *g_continents;
s32 g_continent_count;
nation_t *g_nations;
s32 g_nation_count;
stadium_t *g_stadiums;
s32 g_stadium_count;
staff_t *g_staff;
s32 g_staff_count;
official_t *g_officials;
s32 g_official_count;
non_player_t *g_non_players;
s32 g_non_player_count;
player_t *g_players;
s32 g_player_count;
staff_comp_t *g_staff_comps;
s32 g_staff_comp_count;
club_comp_t *g_club_comps;
s32 g_club_comp_count;
club_comp_t *g_nation_comps;
s32 g_nation_comp_count;
db_name_t *g_first_names;
s32 g_first_name_count;
db_name_t *g_second_names;
s32 g_second_name_count;
db_name_t *g_common_names;
s32 g_common_name_count;
staff_history_t *g_staff_histories;
s32 g_staff_history_count;
staff_comp_history_t *g_staff_comp_histories;
s32 g_staff_comp_history_count;
comp_history_t *g_comp_histories;
s32 g_comp_history_count;
comp_history_t *g_nation_comp_histories;
s32 g_nation_comp_history_count;
city_t *g_cities;
s32 g_city_count;
preferences_t *g_preferences;
s32 g_preference_count;

/* The 157-byte staff records of the file (DAT_00ae2404, count DAT_00ae2400). */
static u8 *g_staff_file;
static s32 g_staff_file_count;

/*
 * Which pointer fields hold pointers: none before the id pass, the
 * continent and the rivals of each nation after database_load_nations, all
 * after the id pass.
 */
enum { LINKS_NONE, LINKS_NATIONS, LINKS_ALL };
static s32 g_links;

/* Record layouts */

/*
 * One field of a record: its offset and size in the file, its offset in
 * the struct, and for a pointer field the table it points into and the
 * number of pointers.
 */
typedef struct {
    u16 file;
    u16 size;
    u16 native;
    s8 target;       /* -1: bytes */
    u8 count;
    u8 nation_link;  /* linked by database_load_nations */
    u8 type;         /* enum db_type, for the schema file */
    const char *name; /* the name of the struct member, for the schema file */
} db_field_t;

/* The type of a member, from its C type. An array has the type of its
   elements, but for char, which is text. */
#define DB_TYPE_OF(x)                                                              \
    _Generic((x), char *: DB_TYPE_TEXT, signed char: DB_TYPE_S8,                    \
             unsigned char: DB_TYPE_U8, unsigned char *: DB_TYPE_U8,              \
             short: DB_TYPE_S16, short *: DB_TYPE_S16,                            \
             unsigned short: DB_TYPE_U16, int: DB_TYPE_S32, unsigned int: DB_TYPE_U32, \
             double: DB_TYPE_F64, double *: DB_TYPE_F64, cm_date_t: DB_TYPE_DATE)

#define RAW(T, off, f)                                                             \
    {off, sizeof(((T *)0)->f), offsetof(T, f), -1, 1, 0, DB_TYPE_OF(((T *)0)->f), #f}
#define PTRS(T, off, f, table)                                                     \
    {off, sizeof(((T *)0)->f) / sizeof(void *) * 4, offsetof(T, f), table,         \
     sizeof(((T *)0)->f) / sizeof(void *), 0, DB_TYPE_LINK, #f}
#define PTR_EARLY(T, off, f, table)                                                \
    {off, sizeof(((T *)0)->f) / sizeof(void *) * 4, offsetof(T, f), table,         \
     sizeof(((T *)0)->f) / sizeof(void *), 1, DB_TYPE_LINK, #f}

static const db_field_t continent_fields[] = {
    RAW(continent_t, 0x00, id), RAW(continent_t, 0x04, name), RAW(continent_t, 0x1e, unknown_1e),
    RAW(continent_t, 0x1f, code), RAW(continent_t, 0x23, adjective),
    RAW(continent_t, 0x3d, long_name), RAW(continent_t, 0xa2, unknown_a2),
    RAW(continent_t, 0xa3, short_code), RAW(continent_t, 0xbd, unknown_bd),
    RAW(continent_t, 0xbe, unknown_be),
};

static const db_field_t nation_fields[] = {
    RAW(nation_t, 0x000, id), RAW(nation_t, 0x004, name), RAW(nation_t, 0x037, unknown_037),
    RAW(nation_t, 0x038, second_name), RAW(nation_t, 0x052, unknown_052),
    RAW(nation_t, 0x053, code), RAW(nation_t, 0x057, nationality),
    PTR_EARLY(nation_t, 0x071, continent, DB_CONTINENT), RAW(nation_t, 0x075, unknown_075),
    PTRS(nation_t, 0x07a, city, DB_CITY), RAW(nation_t, 0x07e, unknown_07e),
    PTRS(nation_t, 0x080, stadium, DB_STADIUM), RAW(nation_t, 0x084, unknown_084),
    RAW(nation_t, 0x08e, unknown_08e), PTRS(nation_t, 0x090, colours, DB_COLOUR),
    RAW(nation_t, 0x0a8, unknown_0a8), PTR_EARLY(nation_t, 0x110, rivals, DB_NATION),
    RAW(nation_t, 0x11c, league_flags), RAW(nation_t, 0x11d, unknown_11d),
};

static const db_field_t club_fields[] = {
    RAW(club_t, 0x000, id), RAW(club_t, 0x004, name), RAW(club_t, 0x037, unknown_037),
    RAW(club_t, 0x038, short_name), RAW(club_t, 0x052, unknown_052),
    PTRS(club_t, 0x053, nation, DB_NATION), PTRS(club_t, 0x057, division, DB_CLUB_COMP),
    PTRS(club_t, 0x05b, last_division, DB_CLUB_COMP), RAW(club_t, 0x05f, unknown_05f),
    PTRS(club_t, 0x060, comp_060, DB_CLUB_COMP), RAW(club_t, 0x064, unknown_064),
    PTRS(club_t, 0x069, stadium, DB_STADIUM), RAW(club_t, 0x06d, unknown_06d),
    PTRS(club_t, 0x06e, stadium_06e, DB_STADIUM), RAW(club_t, 0x072, unknown_072),
    RAW(club_t, 0x073, unknown_073), RAW(club_t, 0x077, unknown_077),
    RAW(club_t, 0x07b, unknown_07b), RAW(club_t, 0x07f, unknown_07f),
    RAW(club_t, 0x080, reputation), RAW(club_t, 0x082, unknown_082),
    PTRS(club_t, 0x083, colours, DB_COLOUR), PTRS(club_t, 0x09b, staff_09b, DB_STAFF),
    PTRS(club_t, 0x0b3, clubs_0b3, DB_CLUB), PTRS(club_t, 0x0bf, chairman, DB_STAFF),
    PTRS(club_t, 0x0c3, directors, DB_STAFF), PTRS(club_t, 0x0cf, manager, DB_STAFF),
    PTRS(club_t, 0x0d3, assistant, DB_STAFF), PTRS(club_t, 0x0d7, squad, DB_STAFF),
    PTRS(club_t, 0x19f, coaches, DB_STAFF), PTRS(club_t, 0x1b3, scouts, DB_STAFF),
    PTRS(club_t, 0x1cf, physios, DB_STAFF), RAW(club_t, 0x1db, unknown_1db),
    RAW(club_t, 0x1df, unknown_1df), PTRS(club_t, 0x1e0, team, DB_STAFF),
    RAW(club_t, 0x230, unknown_230), RAW(club_t, 0x244, in_league),
};

static const db_field_t colour_fields[] = {
    RAW(colour_t, 0x00, id), RAW(colour_t, 0x04, name), RAW(colour_t, 0x37, unknown_37),
};

static const db_field_t stadium_fields[] = {
    RAW(stadium_t, 0x00, id), RAW(stadium_t, 0x04, name), RAW(stadium_t, 0x37, unknown_37),
    PTRS(stadium_t, 0x38, city, DB_CITY), RAW(stadium_t, 0x3c, unknown_3c),
    PTRS(stadium_t, 0x48, stadium_48, DB_STADIUM), RAW(stadium_t, 0x4c, unknown_4c),
};

static const db_field_t staff_fields[] = {
    RAW(staff_t, 0x00, id), PTRS(staff_t, 0x04, first_name, DB_FIRST_NAME),
    PTRS(staff_t, 0x08, second_name, DB_SECOND_NAME),
    PTRS(staff_t, 0x0c, common_name, DB_COMMON_NAME), RAW(staff_t, 0x10, born),
    RAW(staff_t, 0x18, age), PTRS(staff_t, 0x1a, nation, DB_NATION),
    PTRS(staff_t, 0x1e, nation2, DB_NATION), RAW(staff_t, 0x22, b22), RAW(staff_t, 0x23, b23),
    PTRS(staff_t, 0x24, national_club, DB_CLUB), RAW(staff_t, 0x28, national_job),
    RAW(staff_t, 0x29, d29), RAW(staff_t, 0x31, d31), PTRS(staff_t, 0x39, club, DB_CLUB),
    RAW(staff_t, 0x3d, club_job), RAW(staff_t, 0x3e, date_joined), RAW(staff_t, 0x46, contract_end),
    RAW(staff_t, 0x4e, wage), RAW(staff_t, 0x52, value), RAW(staff_t, 0x56, adaptability),
    RAW(staff_t, 0x57, ambition), RAW(staff_t, 0x58, determination), RAW(staff_t, 0x59, loyalty),
    RAW(staff_t, 0x5a, pressure), RAW(staff_t, 0x5b, professionalism),
    RAW(staff_t, 0x5c, sportsmanship), RAW(staff_t, 0x5d, temperament),
    RAW(staff_t, 0x5e, b5e), RAW(staff_t, 0x5f, b5f), RAW(staff_t, 0x60, b60),
    PTRS(staff_t, 0x61, player, DB_PLAYER), PTRS(staff_t, 0x65, prefs, DB_PREFERENCES),
    PTRS(staff_t, 0x69, non_player, DB_NON_PLAYER), RAW(staff_t, 0x6d, b6d),
};

static const db_field_t official_fields[] = {
    RAW(official_t, 0x00, id), PTRS(official_t, 0x04, first_name, DB_FIRST_NAME),
    PTRS(official_t, 0x08, second_name, DB_SECOND_NAME), RAW(official_t, 0x0c, unknown_0c),
    PTRS(official_t, 0x16, nation, DB_NATION), PTRS(official_t, 0x1a, city, DB_CITY),
    RAW(official_t, 0x1e, unknown_1e),
};

static const db_field_t non_player_fields[] = {
    RAW(non_player_t, 0x00, id), 
    RAW(non_player_t, 0x04, current_ability), RAW(non_player_t, 0x06, potential_ability), RAW(non_player_t, 0x08, home_reputation), RAW(non_player_t, 0x0a, current_reputation), RAW(non_player_t, 0x0c, world_reputation),
    RAW(non_player_t, 0x0e, unknown_0e), PTRS(non_player_t, 0x23, staff, DB_STAFF),
    RAW(non_player_t, 0x43, unknown_43),
};

static const db_field_t player_fields[] = {
    RAW(player_t, 0x00, id), RAW(player_t, 0x04, unknown_04), RAW(player_t, 0x05, current_ability),
    RAW(player_t, 0x07, potential_ability), RAW(player_t, 0x09, home_reputation),
    RAW(player_t, 0x0b, current_reputation), RAW(player_t, 0x0d, world_reputation),
    RAW(player_t, 0x0f, goalkeeper), RAW(player_t, 0x10, sweeper), RAW(player_t, 0x11, defender),
    RAW(player_t, 0x12, defensive_midfielder), RAW(player_t, 0x13, midfielder),
    RAW(player_t, 0x14, attacking_midfielder), RAW(player_t, 0x15, attacker),
    RAW(player_t, 0x16, wing_back), RAW(player_t, 0x17, right_side),
    RAW(player_t, 0x18, left_side), RAW(player_t, 0x19, centre), RAW(player_t, 0x1a, free_role),
    RAW(player_t, 0x1b, acceleration), RAW(player_t, 0x1c, aggression),
    RAW(player_t, 0x1d, agility), RAW(player_t, 0x1e, anticipation), RAW(player_t, 0x1f, balance),
    RAW(player_t, 0x20, bravery), RAW(player_t, 0x21, consistency), RAW(player_t, 0x22, corners),
    RAW(player_t, 0x23, crossing), RAW(player_t, 0x24, decisions), RAW(player_t, 0x25, dirtiness),
    RAW(player_t, 0x26, dribbling), RAW(player_t, 0x27, finishing), RAW(player_t, 0x28, flair),
    RAW(player_t, 0x29, free_kicks), RAW(player_t, 0x2a, handling), RAW(player_t, 0x2b, heading),
    RAW(player_t, 0x2c, important_matches), RAW(player_t, 0x2d, injury_proneness),
    RAW(player_t, 0x2e, jumping), RAW(player_t, 0x2f, leadership), RAW(player_t, 0x30, left_foot),
    RAW(player_t, 0x31, long_shots), RAW(player_t, 0x32, marking), RAW(player_t, 0x33, movement),
    RAW(player_t, 0x34, natural_fitness), RAW(player_t, 0x35, one_on_ones),
    RAW(player_t, 0x36, pace), RAW(player_t, 0x37, passing), RAW(player_t, 0x38, penalties),
    RAW(player_t, 0x39, positioning), RAW(player_t, 0x3a, reflexes),
    RAW(player_t, 0x3b, right_foot), RAW(player_t, 0x3c, stamina), RAW(player_t, 0x3d, strength),
    RAW(player_t, 0x3e, tackling), RAW(player_t, 0x3f, teamwork), RAW(player_t, 0x40, technique),
    RAW(player_t, 0x41, throw_ins), RAW(player_t, 0x42, versatility), RAW(player_t, 0x43, vision),
    RAW(player_t, 0x44, work_rate), RAW(player_t, 0x45, unknown_45),
};

static const db_field_t staff_comp_fields[] = {
    RAW(staff_comp_t, 0x00, id), RAW(staff_comp_t, 0x04, name), RAW(staff_comp_t, 0x37, unknown_37),
    PTRS(staff_comp_t, 0x53, continent, DB_CONTINENT), PTRS(staff_comp_t, 0x57, nation, DB_NATION),
    PTRS(staff_comp_t, 0x5b, colours, DB_COLOUR), RAW(staff_comp_t, 0x63, unknown_63),
};

static const db_field_t club_comp_fields[] = {
    RAW(club_comp_t, 0x00, id), RAW(club_comp_t, 0x04, name), RAW(club_comp_t, 0x37, unknown_37),
    RAW(club_comp_t, 0x38, short_name), RAW(club_comp_t, 0x52, unknown_52),
    RAW(club_comp_t, 0x53, b53), RAW(club_comp_t, 0x54, unknown_54), RAW(club_comp_t, 0x57, b57),
    RAW(club_comp_t, 0x58, b58), PTRS(club_comp_t, 0x59, continent, DB_CONTINENT),
    PTRS(club_comp_t, 0x5d, nation, DB_NATION), PTRS(club_comp_t, 0x61, colours, DB_COLOUR),
    RAW(club_comp_t, 0x69, level),
};

static const db_field_t name_fields[] = {
    RAW(db_name_t, 0x00, name), RAW(db_name_t, 0x33, id), RAW(db_name_t, 0x37, nation_id),
    RAW(db_name_t, 0x3b, count),
};

static const db_field_t staff_history_fields[] = {
    RAW(staff_history_t, 0x00, id), PTRS(staff_history_t, 0x04, staff, DB_STAFF),
    RAW(staff_history_t, 0x08, unknown_08), PTRS(staff_history_t, 0x0a, club, DB_CLUB),
    RAW(staff_history_t, 0x0e, unknown_0e),
};

static const db_field_t staff_comp_history_fields[] = {
    RAW(staff_comp_history_t, 0x00, id), RAW(staff_comp_history_t, 0x04, unknown_04),
};

static const db_field_t comp_history_fields[] = {
    RAW(comp_history_t, 0x00, id), PTRS(comp_history_t, 0x04, comp, DB_CLUB_COMP),
    RAW(comp_history_t, 0x08, unknown_08), PTRS(comp_history_t, 0x0a, clubs, DB_CLUB),
};

static const db_field_t city_fields[] = {
    RAW(city_t, 0x00, id), RAW(city_t, 0x04, name), RAW(city_t, 0x1e, unknown_1e),
    PTRS(city_t, 0x1f, nation, DB_NATION), RAW(city_t, 0x23, unknown_23),
};

static const db_field_t preferences_fields[] = {
    RAW(preferences_t, 0x00, id), PTRS(preferences_t, 0x04, clubs, DB_CLUB),
    PTRS(preferences_t, 0x1c, staff, DB_STAFF),
};

/*
 * The 157-byte staff record of the file, for the schema file only.
 * convert_staff (0x52caa1) reads it: 0x00..0x60 as the 110-byte record,
 * twelve ids at 0x61 that go to the preferences row of the staff row, the
 * player at 0x91 and the non-player at 0x99. It does not read 0x95.
 */
#define FILE_PTRS(off, n, name, table) {off, (n) * 4, 0, table, n, 0, DB_TYPE_LINK, name}
#define FILE_BYTES(off, n, name) {off, n, 0, -1, 1, 0, DB_TYPE_U8, name}
static const db_field_t staff_file_fields[] = {
    RAW(staff_t, 0x00, id), PTRS(staff_t, 0x04, first_name, DB_FIRST_NAME),
    PTRS(staff_t, 0x08, second_name, DB_SECOND_NAME),
    PTRS(staff_t, 0x0c, common_name, DB_COMMON_NAME), RAW(staff_t, 0x10, born),
    RAW(staff_t, 0x18, age), PTRS(staff_t, 0x1a, nation, DB_NATION),
    PTRS(staff_t, 0x1e, nation2, DB_NATION), RAW(staff_t, 0x22, b22), RAW(staff_t, 0x23, b23),
    PTRS(staff_t, 0x24, national_club, DB_CLUB), RAW(staff_t, 0x28, national_job),
    RAW(staff_t, 0x29, d29), RAW(staff_t, 0x31, d31), PTRS(staff_t, 0x39, club, DB_CLUB),
    RAW(staff_t, 0x3d, club_job), RAW(staff_t, 0x3e, date_joined), RAW(staff_t, 0x46, contract_end),
    RAW(staff_t, 0x4e, wage), RAW(staff_t, 0x52, value), RAW(staff_t, 0x56, adaptability),
    RAW(staff_t, 0x57, ambition), RAW(staff_t, 0x58, determination), RAW(staff_t, 0x59, loyalty),
    RAW(staff_t, 0x5a, pressure), RAW(staff_t, 0x5b, professionalism),
    RAW(staff_t, 0x5c, sportsmanship), RAW(staff_t, 0x5d, temperament),
    RAW(staff_t, 0x5e, b5e), RAW(staff_t, 0x5f, b5f), RAW(staff_t, 0x60, b60),
    FILE_PTRS(0x61, 6, "preferences_clubs", DB_CLUB),
    FILE_PTRS(0x79, 6, "preferences_staff", DB_STAFF),
    PTRS(staff_t, 0x91, player, DB_PLAYER), FILE_BYTES(0x95, 4, "unknown_95"),
    PTRS(staff_t, 0x99, non_player, DB_NON_PLAYER),
};

/*
 * Save part records (Bosman Editor slice 3). No database file and no
 * struct of the hand port holds them, so a field gives its offset in the
 * part only. docs/research/2026-12-09-save-parts.md cites each field to the
 * code of cm0102.exe 3.9.68 that reads or writes it.
 */
#define PART(off, n, type, name) {off, n, 0, -1, 1, 0, type, name}
#define PART_LINKS(off, n, name, table) {off, (n) * 4, 0, table, n, 0, DB_TYPE_LINK, name}

/* One of the four money blocks of a finance record (0x50 bytes): this month
   +0x70, last month +0x20, this season +0x110, last season +0xc0. The
   income and cost functions add each amount to this month and this season;
   the finance screen (0x463949..0x466cec) shows each row of all four. */
#define FINANCE_BLOCK(o, p)                                                        \
    PART(o + 0x00, 8, DB_TYPE_S64, p "players_bought"),     /* 0x599890 */         \
    PART(o + 0x08, 8, DB_TYPE_S64, p "players_sold"),       /* 0x599800 */         \
    PART(o + 0x10, 4, DB_TYPE_S32, p "other_costs"),        /* 0x5999e0 */         \
    PART(o + 0x14, 4, DB_TYPE_S32, p "interest_paid"),      /* 0x59c606 */         \
    PART(o + 0x18, 4, DB_TYPE_S32, p "league_fines"),       /* 0x599850 */         \
    PART(o + 0x1c, 4, DB_TYPE_S32, p "ground_maintenance"), /* 0x59c40b */         \
    PART(o + 0x20, 4, DB_TYPE_S32, p "wages"),              /* 0x599920 */         \
    PART(o + 0x24, 4, DB_TYPE_S32, p "dividends"),          /* 0x59dcf2 */         \
    PART(o + 0x28, 4, DB_TYPE_S32, p "bonuses"),            /* 0x599960 */         \
    PART(o + 0x2c, 4, DB_TYPE_S32, p "signing_on_fees"),    /* 0x5998e0 */         \
    PART(o + 0x30, 4, DB_TYPE_S32, p "gate_receipts"),      /* 0x59ada4 */         \
    PART(o + 0x34, 4, DB_TYPE_S32, p "other_income"),       /* 0x59c801 */         \
    PART(o + 0x38, 4, DB_TYPE_S32, p "prize_money"),        /* 0x5999a0 */         \
    PART(o + 0x3c, 4, DB_TYPE_S32, p "season_tickets"),     /* 0x599d69 */         \
    PART(o + 0x40, 4, DB_TYPE_S32, p "interest_received"),  /* 0x59c543 */         \
    PART(o + 0x44, 4, DB_TYPE_S32, p "investments"),        /* 0x59c893 */         \
    PART(o + 0x48, 4, DB_TYPE_S32, p "tv_revenue"),         /* 0x5987c0 */         \
    PART(o + 0x4c, 4, DB_TYPE_S32, p "merchandising")       /* 0x599dc6 */

/* finance.dat: one record per club row (load 0x59b2a0, save 0x59b3b0). */
static const db_field_t finance_fields[] = {
    PART(0x000, 8, DB_TYPE_S64, "balance"),                 /* 0x5961d0, 0x5987e1 */
    PART_LINKS(0x008, 1, "club", DB_CLUB),                  /* 0x59625a */
    PART(0x00c, 4, DB_TYPE_S32, "weekly_wage_bill"),        /* 0x598370 */
    PART(0x010, 4, DB_TYPE_S32, "highest_wage"),            /* 0x598426 */
    PART(0x014, 4, DB_TYPE_S32, "max_wage_floor"),          /* 0x598340, 0x596ba7 */
    PART(0x018, 4, DB_TYPE_S32, "season_tickets_sold"),     /* 0x599b65 */
    PART(0x01c, 4, DB_TYPE_U32, "unknown_1c"),              /* 0x596274, 0x596787 set 0 */
    FINANCE_BLOCK(0x020, "last_month_"),
    FINANCE_BLOCK(0x070, "this_month_"),
    FINANCE_BLOCK(0x0c0, "last_season_"),
    FINANCE_BLOCK(0x110, "this_season_"),
    PART(0x160, 4, DB_TYPE_F32, "season_ticket_ratio"),     /* 0x599c4b */
    PART(0x164, 1, DB_TYPE_S8, "season_ticket_sale_step"),  /* 0x599b70 */
    PART(0x165, 1, DB_TYPE_U8, "crisis_state"),             /* 0x59ed70 */
    PART(0x166, 1, DB_TYPE_S8, "finance_pressure"),         /* 0x59f16c */
};

/* contract.dat (CONTRACT_MANAGER load 0x4db5c0, save 0x4dc3a0). The
   staff contract: constructor 0x85e410, copy 0x4cc810. type_and_flags:
   bits 0-5 the type (1 rolling, 2 normal, 3 expired, 4 free, 5 trial,
   6 loan), bit 6 reserves (0x4cbe6a), bit 7 part-time (0x85f758).
   transfer_status: 1 transfer listed (0x5444f2), 2 loan listed (0x5445e1),
   8 listed at his request (0x544651). squad_status_and_fluency: high
   nibble the squad status (0x867f6f), low nibble the fluency (0x85ea33). */
#define CONTRACT_FIELDS                                                            \
    PART_LINKS(0x00, 1, "staff", DB_STAFF),                 /* 0x4dbbde, 0x4cf5a0 */ \
    PART_LINKS(0x04, 1, "club", DB_CLUB),                   /* 0x4cf644 */           \
    PART(0x08, 4, DB_TYPE_S32, "signing_on_fee"),           /* 0x4e0c42 */           \
    PART(0x0c, 4, DB_TYPE_S32, "wage"),                     /* 0x4d0c59 */           \
    PART(0x10, 4, DB_TYPE_S32, "goal_bonus"),               /* 0x85f7d0 */           \
    PART(0x14, 4, DB_TYPE_S32, "assist_bonus"),             /* 0x85f7d0 */           \
    PART(0x18, 4, DB_TYPE_S32, "clean_sheet_bonus"),        /* 0x85f7d0 */           \
    PART(0x1c, 1, DB_TYPE_U8, "clause_non_promotion"),      /* 0x867a11 */           \
    PART(0x1d, 1, DB_TYPE_U8, "clause_minimum_fee"),        /* 0x867a24, 0x85f7a0 */ \
    PART(0x1e, 1, DB_TYPE_U8, "clause_non_playing"),        /* 0x867a37 */           \
    PART(0x1f, 1, DB_TYPE_U8, "clause_relegation"),         /* 0x867a4a */           \
    PART(0x20, 1, DB_TYPE_U8, "clause_manager_job"),        /* 0x867a5d */           \
    PART(0x21, 4, DB_TYPE_S32, "release_clause_fee"),       /* 0x85ef11 */           \
    PART(0x25, 8, DB_TYPE_DATE, "start_date"),              /* 0x85ebf6 */           \
    PART(0x2d, 8, DB_TYPE_DATE, "end_date"),                /* 0x85ec8d */           \
    PART(0x35, 1, DB_TYPE_U8, "type_and_flags"),            /* 0x85ebb0, 0x85e685 */ \
    PART(0x36, 4, DB_TYPE_S32, "unknown_36"),               /* 0x85e4de */           \
    PART(0x3a, 1, DB_TYPE_S8, "unknown_3a"),                /* 0x4c7904 */           \
    PART(0x3b, 2, DB_TYPE_U16, "unknown_3b"),               /* 0x85e454 */           \
    PART(0x3d, 1, DB_TYPE_S8, "unknown_3d"),                /* 0x4caac5 */           \
    PART(0x3e, 1, DB_TYPE_U8, "unknown_3e"),                /* 0x4cab95 */           \
    PART(0x3f, 1, DB_TYPE_U8, "unknown_3f"),                /* 0x4caba0 */           \
    PART(0x40, 4, DB_TYPE_U32, "event_flags"),              /* 0x8676f0 */           \
    PART(0x44, 1, DB_TYPE_S8, "happiness"),                 /* 0x4cb1c5 */           \
    PART(0x45, 4, DB_TYPE_U32, "grievance_flags"),          /* 0x8674e0, 0x4cb16f */ \
    PART(0x49, 1, DB_TYPE_U8, "leaving_on_free"),           /* 0x4c8a4d */           \
    PART(0x4a, 4, DB_TYPE_S32, "unknown_4a"),               /* 0x85e44e */           \
    PART(0x4e, 1, DB_TYPE_U8, "transfer_status"),           /* 0x5444f2 */           \
    PART(0x4f, 1, DB_TYPE_U8, "squad_status_and_fluency")   /* 0x867f6f, 0x85ea33 */

static const db_field_t contract_fields[] = {CONTRACT_FIELDS};

static const db_field_t squad_status_offer_fields[] = {   /* add_talks_record 0x4c9f60 */
    PART_LINKS(0x00, 1, "player", DB_STAFF),                /* 0x4ca11e */
    PART_LINKS(0x04, 1, "club", DB_CLUB),                   /* 0x4ca135 */
    PART_LINKS(0x08, 1, "manager", DB_STAFF),               /* 0x4ca191 */
    PART(0x0c, 8, DB_TYPE_DATE, "date"),                    /* 0x4ca154 */
    PART(0x14, 1, DB_TYPE_S8, "promised_squad_status"),     /* 0x4ca179, 0x4dd267 */
};

static const db_field_t decision_date_fields[] = {
    PART_LINKS(0x00, 1, "staff", DB_STAFF),                 /* 0x4cda22 */
    PART(0x04, 8, DB_TYPE_DATE, "date"),                    /* 0x4dc91b */
    PART(0x0c, 1, DB_TYPE_S8, "time_slice"),                /* 0x4dc954 */
    PART(0x0d, 1, DB_TYPE_U8, "type"),                      /* 0x4cda41, 0x4cd8b6 */
};

/* A contract offer: a staff contract (bytes 0x00-0x4f, load 0x4dbdc8) and
   the offer (add_contract_offer 0x4cc6f0). */
static const db_field_t contract_offer_fields[] = {
    CONTRACT_FIELDS,
    PART(0x50, 1, DB_TYPE_U8, "state"),                     /* 0x4cc707, 0x4cca55 */
    PART(0x51, 8, DB_TYPE_DATE, "offer_date"),              /* 0x4cc71e */
    PART(0x59, 4, DB_TYPE_S32, "transfer_slot"),            /* 0x4cc738, 0x8c61e0 */
    PART(0x5d, 4, DB_TYPE_S32, "unknown_5d"),               /* 0x4cc73b */
    PART(0x61, 1, DB_TYPE_U8, "job"),                       /* 0x4cc73e */
    PART(0x62, 1, DB_TYPE_U8, "unknown_62"),                /* 0x4cc757 0 for a loan, 0x4cc975 1 */
    PART(0x63, 4, DB_TYPE_S32, "unknown_63"),               /* 0x4ccac3 */
    PART(0x67, 4, DB_TYPE_S32, "unknown_67"),               /* 0x4ccace */
    PART(0x6b, 4, DB_TYPE_S32, "unknown_6b"),               /* 0x4ccacb */
};

/* scout_manager.dat (SCOUT_MANAGER load 0x7f7bb0, save 0x7f8020). A search
   (PLAYER_SEARCH) is written field by field (0x7b2360, read 0x7b17e0): this
   head, its results, the tail, and the club table when assigned_club is a
   row. The memory object (0x2b0 bytes) has two pointers more and two pairs
   in another order. */
static const db_field_t player_search_fields[] = {
    PART_LINKS(0x000, 1, "manager", DB_STAFF),              /* 0x7b23b2, 0x7ae570 */
    PART(0x004, 1, DB_TYPE_U8, "slot"),                     /* 0x7ae640 */
    PART(0x005, 4, DB_TYPE_U32, "magic"),                   /* 0x7ae422, 0x7b2d7b */
    PART(0x009, 1, DB_TYPE_U8, "file_version"),             /* 0x7ae42e, 0x7b2dc7 */
    PART(0x00a, 1, DB_TYPE_U8, "list_type"),                /* 0x7ae6e0, 0x7f6a23 */
    PART(0x00b, 101, DB_TYPE_TEXT, "title"),                /* 0x7f6a2f, 0x7aead2 */
    PART(0x070, 201, DB_TYPE_TEXT, "owner_name"),           /* 0x7ae780 */
    PART(0x139, 51, DB_TYPE_TEXT, "lock_password"),         /* 0x7ae7d0, 0x80f046 */
    PART(0x16c, 4, DB_TYPE_U32, "game_seed"),               /* 0x7ae442 */
    PART_LINKS(0x170, 1, "scout_first_name", DB_FIRST_NAME),   /* 0x7ae8c5 */
    PART_LINKS(0x174, 1, "scout_second_name", DB_SECOND_NAME), /* 0x7ae8be */
    PART_LINKS(0x178, 1, "scout_common_name", DB_COMMON_NAME), /* 0x7ae8b1 */
    PART_LINKS(0x17c, 1, "scout", DB_STAFF),                /* 0x7ae8a7, 0x7af030 */
    PART(0x180, 8, DB_TYPE_DATE, "scout_born"),             /* 0x7ae8b7 */
    PART_LINKS(0x188, 1, "assigned_club", DB_CLUB),         /* 0x7af050, 0x7b3d50 */
    PART_LINKS(0x18c, 1, "assigned_nation", DB_NATION),     /* 0x7af09e */
    PART(0x190, 1, DB_TYPE_S8, "assigned_region"),          /* 0x7af0ad */
    PART(0x191, 4, DB_TYPE_S32, "assigned_comp"),           /* 0x7af0bc */
    PART(0x195, 4, DB_TYPE_S32, "youth_search"),            /* 0x7af0cb */
    PART(0x199, 4, DB_TYPE_S32, "next_opposition"),         /* 0x7af0da */
    PART(0x19d, 4, DB_TYPE_S32, "unknown_19d"),             /* 0x7ae48b, 0x7b0328 */
    PART(0x1a1, 8, DB_TYPE_DATE, "unknown_1a1"),            /* 0x7aeb11, 0x7b5e11 */
    PART(0x1a9, 8, DB_TYPE_DATE, "assignment_start"),       /* 0x7b5de2 */
    PART(0x1b1, 1, DB_TYPE_U8, "unknown_1b1"),              /* 0x7aeb1c, 0x7b5bbb */
    PART(0x1b2, 8, DB_TYPE_DATE, "unknown_1b2"),            /* 0x7aec54 */
    PART(0x1ba, 8, DB_TYPE_DATE, "unknown_1ba"),            /* 0x7aec87 */
    PART(0x1c2, 40, DB_TYPE_S32, "unknown_1c2"),            /* 0x7b01f2 */
    PART(0x1ea, 4, DB_TYPE_S32, "results_capacity"),        /* 0x7b28bd, 0x7af939 */
    PART(0x1ee, 4, DB_TYPE_S32, "results_count"),           /* 0x7b2909 */
};

/* One result of a search, also the entry of a .pls file (0x7b3046). */
static const db_field_t search_result_fields[] = {
    PART_LINKS(0x00, 1, "first_name", DB_FIRST_NAME),       /* 0x7e49d7, 0x53ea21 */
    PART_LINKS(0x04, 1, "second_name", DB_SECOND_NAME),     /* 0x7e49e8 */
    PART_LINKS(0x08, 1, "common_name", DB_COMMON_NAME),     /* 0x7e49fa */
    PART_LINKS(0x0c, 1, "staff", DB_STAFF),                 /* 0x7e4a0c, 0x7bce50 */
    PART(0x10, 8, DB_TYPE_DATE, "born"),                    /* 0x7e4a0e */
    PART(0x18, 8, DB_TYPE_DATE, "date_added"),              /* 0x7af7ed */
    PART(0x20, 1, DB_TYPE_U8, "flags"),                     /* 0x7af709, 0x7b11d1 */
    PART(0x21, 4, DB_TYPE_S32, "current_rating"),           /* 0x7bce80 */
    PART(0x25, 4, DB_TYPE_S32, "potential_rating"),         /* 0x7bceb0 */
    PART(0x29, 1, DB_TYPE_U8, "unknown_29"),                /* 0x7af5d5 */
    PART(0x2a, 1, DB_TYPE_U8, "unknown_2a"),                /* 0x7af5db */
    PART(0x2b, 1, DB_TYPE_U8, "unknown_2b"),                /* 0x7af5e1 */
    PART(0x2c, 1, DB_TYPE_U8, "note_rating"),               /* 0x7af82a, 0x7afa07 */
};

static const db_field_t player_search_tail_fields[] = {
    PART(0x00, 0x99, DB_TYPE_U8, "filters"),                /* 0x7b29a9, 0x806450 */
    PART(0x99, 0x11, DB_TYPE_U8, "unknown_99"),             /* 0x7b29f5 */
    PART(0xaa, 4, DB_TYPE_S32, "results_cache_dirty"),      /* 0x7b2a40, 0x7afa4b */
    PART(0xae, 4, DB_TYPE_S32, "locked"),                   /* 0x7b2a8c, 0x7b3638 */
    PART(0xb2, 4, DB_TYPE_S32, "unknown_b2"),               /* 0x7b2ad5 */
};

/* The club table of a search with an assigned club (write 0x7b2b69, read
   0x7b22b1): a word, then 50 slots (find_or_claim_player_slot 0x7bd71b). */
static const db_field_t scout_club_table_fields[] = {
    PART(0x00, 4, DB_TYPE_U32, "unknown_0"),
};

static const db_field_t scout_club_slot_fields[] = {
    PART_LINKS(0x000, 1, "staff", DB_STAFF),                /* 0x7bd729, -1 free */
    PART(0x004, 0x19e, DB_TYPE_U8, "unknown_4"),            /* 0x7bd830 */
};

static const db_field_t scout_request_fields[] = {         /* add_scout_request 0x7f94c0 */
    PART_LINKS(0x00, 1, "club", DB_CLUB),
    PART_LINKS(0x04, 1, "player", DB_STAFF),                /* 0x7f94ad */
    PART(0x08, 8, DB_TYPE_DATE, "last_report"),             /* 0x7f94d9, 0x7f9668 */
    PART(0x10, 1, DB_TYPE_U8, "report_count"),              /* 0x7f966d */
};

static const db_field_t selected_lists_fields[] = {
    PART(0x00, 16, DB_TYPE_U8, "selected_list"),            /* 0x7f7f71, 0x7f81c5 */
};

/*
 * Editor slice GE4: injury.dat, discipline.dat and transfer.dat. Their
 * counts are not all stored in the part (make_schema.c, walked_parts), so
 * these records are read by the walk of each part. docs/research/
 * 2026-12-23-injuries-bans-transfers.md cites each field.
 */

/* injury.dat (Injury::load 0x62ab00, save 0x62b2d0): one fitness record per
   staff row (reset_player 0x62bfa0 writes each field). */
static const db_field_t fitness_fields[] = {
    PART(0x00, 8, DB_TYPE_DATE, "last_update"),             /* 0x62c035, 0x62c680 */
    PART(0x08, 2, DB_TYPE_S16, "fitness"),                  /* 0x62c045, 0 to 10000 */
    PART(0x0a, 2, DB_TYPE_S16, "match_condition"),          /* 0x62c049, 0x62bd10 */
    PART(0x0c, 2, DB_TYPE_S16, "fatigue"),                  /* 0x62c04d, 0x62bd10 */
    PART(0x0e, 4, DB_TYPE_S32, "current_injury"),           /* 0x62c053, 0x62e700, 0x62ed70 */
    PART(0x12, 1, DB_TYPE_S8, "recurring_injury_type"),     /* 0x62c056, 0x62ed30 */
    PART(0x13, 1, DB_TYPE_S8, "recurring_injury_level"),    /* 0x62ece0, 0x62e500 */
    PART(0x14, 4, DB_TYPE_S32, "history_head"),             /* 0x62c059, 0x62e700 */
    PART(0x18, 4, DB_TYPE_S32, "history_tail"),             /* 0x62c05c */
    PART(0x1c, 1, DB_TYPE_U8, "light_training_news_sent"),  /* 0x62d250, 0x62e010 */
    PART(0x1d, 1, DB_TYPE_S8, "last_injury_type"),          /* 0x62c05f, 0x62d250 */
    PART(0x1e, 1, DB_TYPE_S8, "training_load"),             /* 0x62cf70, 0x62c660 */
};

/* An injury (Injury::add_injury 0x62d250). type -1: a free slot
   (end_player_injury 0x62e700). No staff field: fitness.current_injury
   names the entry. */
static const db_field_t injury_fields[] = {
    PART(0x00, 1, DB_TYPE_S8, "type"),                      /* 0x62d250, 0x62e700, 0x631550 */
    PART(0x01, 0x1f, DB_TYPE_U8, "match"),                  /* 0x7e4750 from 0x62d8a5 */
    PART(0x20, 8, DB_TYPE_DATE, "start_date"),              /* 0x62d8bf */
    PART(0x28, 2, DB_TYPE_S16, "days_to_fitness"),          /* 0x62c680, 0x62c400 */
    PART(0x2a, 2, DB_TYPE_S16, "days_to_training"),         /* 0x62c400 */
    PART(0x2c, 2, DB_TYPE_S16, "countdown_fitness"),        /* 0x62b7b0 */
    PART(0x2e, 2, DB_TYPE_S16, "countdown_training"),       /* 0x62b7b0 */
};

static const db_field_t injury_news_fields[] = {           /* 0x62e010 */
    PART(0x00, 8, DB_TYPE_DATE, "light_training_date"),
    PART(0x08, 8, DB_TYPE_DATE, "full_training_date"),      /* 0x632040 */
    PART_LINKS(0x10, 1, "staff", DB_STAFF),
    PART(0x14, 1, DB_TYPE_S8, "force"),
    PART(0x15, 1, DB_TYPE_S8, "injury_type"),
};

static const db_field_t illness_outbreak_fields[] = {      /* add_illness_outbreak 0x62e820 */
    PART(0x00, 8, DB_TYPE_DATE, "date"),
    PART(0x08, 1, DB_TYPE_S8, "illness"),
    PART_LINKS(0x09, 1, "club", DB_CLUB),
    PART(0x0d, 4, DB_TYPE_S32, "fixture"),
};

static const db_field_t match_injury_fields[] = {          /* record_match_injury 0x62be00 */
    PART_LINKS(0x00, 1, "staff", DB_STAFF),
    PART(0x04, 1, DB_TYPE_S8, "category"),
    PART(0x05, 1, DB_TYPE_S8, "severity"),
};

/* discipline.dat (Discipline::load 0x555860, save 0x555dd0): one record
   per staff row. A slot per kind of ruling body: the body id (0xff none)
   and the entry in that body (set_slot 0x55cb20). */
static const db_field_t discipline_player_fields[] = {
    PART(0x00, 1, DB_TYPE_U8, "league_body"),
    PART(0x01, 4, DB_TYPE_S32, "league_entry"),
    PART(0x05, 1, DB_TYPE_U8, "cup_body"),
    PART(0x06, 4, DB_TYPE_S32, "cup_entry"),
    PART(0x0a, 1, DB_TYPE_U8, "continental_body"),
    PART(0x0b, 4, DB_TYPE_S32, "continental_entry"),
    PART(0x0f, 1, DB_TYPE_U8, "international_body"),
    PART(0x10, 4, DB_TYPE_S32, "international_entry"),
    PART(0x14, 4, DB_TYPE_S32, "history_head"),             /* 0x556f56 */
    PART(0x18, 4, DB_TYPE_S32, "history_tail"),
    PART(0x1c, 1, DB_TYPE_S8, "held_count"),                /* 0x5563f0, 0x5567d0 */
};

/* A player's entry in one ruling body (RulingBody::load 0x7e78a0). */
static const db_field_t ruling_body_entry_fields[] = {
    PART_LINKS(0x00, 1, "staff", DB_STAFF),                 /* 0x7e82e0, -1 a hole */
    PART(0x04, 1, DB_TYPE_U8, "yellow_cards"),              /* 0x7dd010 */
    PART(0x05, 1, DB_TYPE_U8, "red_cards"),                 /* 0x7dd010 */
    PART(0x06, 2, DB_TYPE_S16, "ban"),                      /* 0x7e8510, 0x7e8590 */
    PART(0x08, 2, DB_TYPE_S16, "points"),                   /* 0x7e7fb7 */
    PART(0x0a, 3, DB_TYPE_U8, "unknown_a"),
    PART(0x0d, 1, DB_TYPE_U8, "flags"),                     /* 0x7e7fb1 */
};

/* A ban dated to start later (RulingBody::daily_update 0x7e7d50). */
static const db_field_t pending_ban_fields[] = {
    PART(0x00, 0x14, DB_TYPE_U8, "ban"),                    /* a ban record */
    PART(0x14, 8, DB_TYPE_DATE, "start_date"),
    PART_LINKS(0x1c, 1, "staff", DB_STAFF),
    PART(0x20, 0x4f, DB_TYPE_U8, "fixture"),                /* 0x7e78a0 rebuilds pointers */
    PART(0x6f, 1, DB_TYPE_U8, "flag"),
};

/* A ban (add_ban 0x556940, release_ban 0x556d00). matches -1 and days -1:
   a free slot. bodies: the body id per kind, 0xff none. */
static const db_field_t ban_fields[] = {
    PART(0x00, 1, DB_TYPE_S8, "matches"),                   /* 0x556f30, 0x556e75 */
    PART(0x01, 1, DB_TYPE_U8, "served"),                    /* 0x556f2d */
    PART(0x02, 2, DB_TYPE_S16, "days"),                     /* 0x556f91, 0x556e78 */
    PART(0x04, 8, DB_TYPE_DATE, "start_date"),              /* 0x556efe */
    PART(0x0c, 4, DB_TYPE_U8, "bodies"),                    /* 0x556940 */
    PART(0x10, 1, DB_TYPE_U8, "reason"),                    /* get_reason_text 0x55d0a0 */
    PART(0x11, 2, DB_TYPE_S16, "reason_count"),             /* 0x55d0a0 */
    PART(0x13, 1, DB_TYPE_U8, "flags"),                     /* 0x556c70 */
};

static const db_field_t nation_ban_fields[] = {            /* 0x556d00, sorted by 0x55e5f0 */
    PART_LINKS(0x00, 1, "staff", DB_STAFF),
    PART_LINKS(0x04, 1, "nation", DB_NATION),
};

static const db_field_t held_ban_fields[] = {              /* 0x5563f0, 0x556570 */
    PART_LINKS(0x00, 1, "staff", DB_STAFF),
    PART(0x04, 1, DB_TYPE_U8, "kind"),
    PART(0x05, 1, DB_TYPE_U8, "body"),
    PART(0x06, 4, DB_TYPE_S32, "entry"),
};

/* transfer.dat (TRANSFER_MANAGER load 0x8bc020, save 0x8bd4b0). An offer
   (TRANSFER_OFFER load 0x8e5790, save 0x8e5b30). The selling club is the
   club of the player's contract; wage and length are in the contract
   offer of contract.dat whose transfer_slot is index. */
static const db_field_t transfer_offer_fields[] = {
    PART(0x00, 4, DB_TYPE_U32, "rival_list"),               /* a pointer in memory */
    PART(0x04, 4, DB_TYPE_U32, "exchange_list"),            /* a pointer in memory */
    PART_LINKS(0x08, 1, "buying_club", DB_CLUB),            /* 0x8e5e8b */
    PART_LINKS(0x0c, 1, "player", DB_STAFF),                /* 0x8e5e91 */
    PART(0x10, 1, DB_TYPE_U8, "unknown_10"),                /* 0x8c63a0, 0x8df9b0 */
    PART(0x11, 1, DB_TYPE_U8, "shortlist_category"),        /* 0x8e5ebb */
    PART(0x12, 8, DB_TYPE_DATE, "process_date"),            /* schedule_offer 0x8c62ec */
    PART(0x1a, 1, DB_TYPE_S8, "time_slot"),                 /* 0x8c6301 */
    PART(0x1b, 4, DB_TYPE_S32, "fee"),                      /* 0x8e5f0b, 0x8ca8a0 */
    PART(0x1f, 1, DB_TYPE_U8, "loan"),                      /* 0x8e5ed6, 0x8d0f60 */
    PART(0x20, 4, DB_TYPE_S32, "index"),                    /* 0x8e5fb1 */
    PART(0x24, 4, DB_TYPE_S32, "serial"),                   /* 0x8be300 */
    PART(0x28, 4, DB_TYPE_S32, "negotiation"),              /* 0x8d0f60 */
    PART(0x2c, 1, DB_TYPE_U8, "state"),                     /* 0x8c63a0, 0x8cb9a0 */
    PART(0x2d, 1, DB_TYPE_U8, "public"),                    /* 0x8cb9a0 */
    PART(0x2e, 1, DB_TYPE_U8, "stage"),                     /* 0x8c63a0 */
    PART(0x2f, 1, DB_TYPE_U8, "unknown_2f"),                /* 0x8c34e0 */
    PART(0x30, 1, DB_TYPE_U8, "completion"),                /* 0x8cee70, 0x8bf060 */
    PART(0x31, 4, DB_TYPE_U32, "flags"),                    /* 0x8e5eda */
    PART(0x35, 4, DB_TYPE_S32, "first_team_money"),         /* 0x8ca8a0 */
    PART(0x39, 1, DB_TYPE_S8, "first_team_apps"),
    PART(0x3a, 4, DB_TYPE_S32, "international_money"),
    PART(0x3e, 1, DB_TYPE_S8, "international_caps"),
    PART(0x3f, 1, DB_TYPE_S8, "next_sale_percent"),
    PART(0x40, 1, DB_TYPE_S8, "instalment_months"),
};

static const db_field_t offer_index_fields[] = {
    PART(0x00, 4, DB_TYPE_S32, "offer"),                    /* an offer's index */
};

static const db_field_t exchange_player_fields[] = {       /* 0x8cb9a0, 0x8d0f60 */
    PART_LINKS(0x00, 1, "staff", DB_STAFF),
    PART(0x04, 1, DB_TYPE_U8, "unknown_4"),                 /* 0x8c44e0, 0x8df9b0 */
    PART(0x05, 2, DB_TYPE_U8, "unknown_5"),
};

/* The day ring of schedule_offer 0x8c6342: its day, base date and slot. */
static const db_field_t schedule_state_fields[] = {
    PART(0x00, 1, DB_TYPE_U8, "ring_day"),                  /* 0x8bc6ac */
    PART(0x01, 8, DB_TYPE_DATE, "base_date"),               /* 0x8bc73b */
    PART(0x09, 1, DB_TYPE_U8, "time_slot"),                 /* 0x8bc791 */
};

/* The short lists of the clubs (Shortlist_Manager load 0x83a9d0). */
static const db_field_t shortlist_pair_fields[] = {
    PART(0x00, 8, DB_TYPE_U8, "unknown_0"),
};

static const db_field_t shortlist_counts_fields[] = {
    PART(0x00, 4, DB_TYPE_S32, "count_0"),  PART(0x04, 4, DB_TYPE_S32, "count_1"),
    PART(0x08, 4, DB_TYPE_S32, "count_2"),  PART(0x0c, 4, DB_TYPE_S32, "count_3"),
    PART(0x10, 4, DB_TYPE_S32, "count_4"),  PART(0x14, 4, DB_TYPE_S32, "count_5"),
    PART(0x18, 4, DB_TYPE_S32, "count_6"),  PART(0x1c, 4, DB_TYPE_S32, "count_7"),
    PART(0x20, 4, DB_TYPE_S32, "count_8"),  PART(0x24, 4, DB_TYPE_S32, "count_9"),
    PART(0x28, 4, DB_TYPE_S32, "count_10"), PART(0x2c, 4, DB_TYPE_S32, "count_11"),
    PART(0x30, 4, DB_TYPE_S32, "count_12"), PART(0x34, 4, DB_TYPE_S32, "count_13"),
    PART(0x38, 4, DB_TYPE_S32, "count_14"), PART(0x3c, 4, DB_TYPE_S32, "count_15"),
    PART(0x40, 4, DB_TYPE_S32, "capacity"),
};

static const db_field_t shortlist_item_fields[] = {
    PART(0x00, 12, DB_TYPE_U8, "unknown_0"),
};

static const db_field_t shortlist_club_fields[] = {
    PART(0x00, 4, DB_TYPE_U32, "table"),                    /* not 0: a table follows */
    PART(0x04, 1, DB_TYPE_U8, "unknown_4"),
    PART(0x05, 2, DB_TYPE_S16, "unknown_5"),                /* raised to club +0x80 */
    PART(0x07, 2, DB_TYPE_U8, "unknown_7"),
};

static const db_field_t shortlist_table_fields[] = {       /* 40 slots of 0x25 bytes */
    PART(0x000, 0x5c8, DB_TYPE_U8, "slots"),
};

/* A transfer made (free_transfer_staff 0x8c1af0). type: 3 released on a
   free, 5 terminated. */
static const db_field_t past_transfer_fields[] = {
    PART_LINKS(0x00, 1, "staff", DB_STAFF),
    PART_LINKS(0x04, 1, "first_name", DB_FIRST_NAME),
    PART_LINKS(0x08, 1, "second_name", DB_SECOND_NAME),
    PART_LINKS(0x0c, 1, "common_name", DB_COMMON_NAME),
    PART_LINKS(0x10, 1, "buying_club", DB_CLUB),
    PART_LINKS(0x14, 1, "selling_club", DB_CLUB),
    PART(0x18, 4, DB_TYPE_S32, "fee"),
    PART(0x1c, 1, DB_TYPE_U8, "type"),
    PART(0x1d, 8, DB_TYPE_DATE, "date"),
};

/* An agreed future transfer (add_future_transfer 0x8cb9a0): the move date
   and the offer, sorted by date. */
static const db_field_t future_transfer_fields[] = {
    PART(0x00, 8, DB_TYPE_DATE, "date"),                    /* process_due_future_transfers 0x8cbbe0 */
    PART(0x08, 4, DB_TYPE_S32, "offer"),                    /* 0x8cbf70 */
};

/* One per staff row. flags: 0x01 open offer, 0x02 first team appearance
   money, 0x04 international appearance money, 0x08 next sale, 0x10 agreed
   future transfer, 0x20 work permit, 0x40 agreed contract offer. */
static const db_field_t transfer_staff_info_fields[] = {
    PART(0x00, 1, DB_TYPE_U8, "flags"),                     /* 0x8cb9a0, 0x8cbf70 */
    PART(0x01, 1, DB_TYPE_U8, "offers"),                    /* remove_offer 0x8d0f60 */
    PART(0x02, 1, DB_TYPE_U8, "exchange_offers"),           /* 0x8d0f60 */
    PART(0x03, 5, DB_TYPE_U8, "unknown_3"),
};

static const db_field_t instalment_fields[] = {
    PART(0x00, 13, DB_TYPE_U8, "unknown_0"),
};

static const db_field_t next_sale_clause_fields[] = {      /* 0x8cb4f0 */
    PART(0x00, 9, DB_TYPE_U8, "unknown_0"),
    PART_LINKS(0x09, 1, "staff", DB_STAFF),
};

static const db_field_t appearance_clause_fields[] = {     /* 0x8cb590, 0x8cb630 */
    PART_LINKS(0x00, 1, "staff", DB_STAFF),
    PART(0x04, 9, DB_TYPE_U8, "unknown_4"),
};

static const db_field_t club_transfer_info_fields[] = {
    PART(0x00, 16, DB_TYPE_U8, "unknown_0"),
};

static const db_field_t free_release_fields[] = {          /* queue_free_transfer 0x8c16b0 */
    PART_LINKS(0x00, 1, "staff", DB_STAFF),
    PART(0x04, 1, DB_TYPE_U8, "flag"),
    PART(0x05, 4, DB_TYPE_S32, "compensation"),             /* -1: worked out */
};

static const db_field_t work_permit_fields[] = {           /* 0x8c7260, 0x8c7e20, sorted by staff */
    PART_LINKS(0x00, 1, "staff", DB_STAFF),
    PART(0x04, 6, DB_TYPE_U8, "unknown_4"),
    PART_LINKS(0x0a, 1, "nation", DB_NATION),
};

/* The save part records, by form (enum db_save_form). */
#define SAVE_LAYOUT(form, size, fields) {form, size, fields, sizeof(fields) / sizeof(fields[0])}
static const struct {
    s32 form;
    s32 size;
    const db_field_t *fields;
    s32 field_count;
} save_layouts[] = {
    SAVE_LAYOUT(DB_FORM_FINANCE, 0x167, finance_fields),
    SAVE_LAYOUT(DB_FORM_CONTRACT, 0x50, contract_fields),
    SAVE_LAYOUT(DB_FORM_SQUAD_STATUS_OFFER, 0x15, squad_status_offer_fields),
    SAVE_LAYOUT(DB_FORM_DECISION_DATE, 0x0e, decision_date_fields),
    SAVE_LAYOUT(DB_FORM_CONTRACT_OFFER, 0x6f, contract_offer_fields),
    SAVE_LAYOUT(DB_FORM_PLAYER_SEARCH, 0x1f2, player_search_fields),
    SAVE_LAYOUT(DB_FORM_SEARCH_RESULT, 0x2d, search_result_fields),
    SAVE_LAYOUT(DB_FORM_PLAYER_SEARCH_TAIL, 0xb6, player_search_tail_fields),
    SAVE_LAYOUT(DB_FORM_SCOUT_CLUB_TABLE, 4, scout_club_table_fields),
    SAVE_LAYOUT(DB_FORM_SCOUT_CLUB_SLOT, 0x1a2, scout_club_slot_fields),
    SAVE_LAYOUT(DB_FORM_SCOUT_REQUEST, 0x11, scout_request_fields),
    SAVE_LAYOUT(DB_FORM_SELECTED_LISTS, 16, selected_lists_fields),
    SAVE_LAYOUT(DB_FORM_FITNESS, 0x1f, fitness_fields),
    SAVE_LAYOUT(DB_FORM_INJURY, 0x30, injury_fields),
    SAVE_LAYOUT(DB_FORM_INJURY_NEWS, 0x16, injury_news_fields),
    SAVE_LAYOUT(DB_FORM_ILLNESS_OUTBREAK, 0x11, illness_outbreak_fields),
    SAVE_LAYOUT(DB_FORM_MATCH_INJURY, 6, match_injury_fields),
    SAVE_LAYOUT(DB_FORM_DISCIPLINE_PLAYER, 0x1d, discipline_player_fields),
    SAVE_LAYOUT(DB_FORM_RULING_BODY_ENTRY, 0x0e, ruling_body_entry_fields),
    SAVE_LAYOUT(DB_FORM_PENDING_BAN, 0x70, pending_ban_fields),
    SAVE_LAYOUT(DB_FORM_BAN, 0x14, ban_fields),
    SAVE_LAYOUT(DB_FORM_NATION_BAN, 8, nation_ban_fields),
    SAVE_LAYOUT(DB_FORM_HELD_BAN, 10, held_ban_fields),
    SAVE_LAYOUT(DB_FORM_TRANSFER_OFFER, 0x41, transfer_offer_fields),
    SAVE_LAYOUT(DB_FORM_OFFER_INDEX, 4, offer_index_fields),
    SAVE_LAYOUT(DB_FORM_EXCHANGE_PLAYER, 7, exchange_player_fields),
    SAVE_LAYOUT(DB_FORM_SCHEDULE_STATE, 10, schedule_state_fields),
    SAVE_LAYOUT(DB_FORM_SHORTLIST_PAIR, 8, shortlist_pair_fields),
    SAVE_LAYOUT(DB_FORM_SHORTLIST_COUNTS, 0x44, shortlist_counts_fields),
    SAVE_LAYOUT(DB_FORM_SHORTLIST_ITEM, 12, shortlist_item_fields),
    SAVE_LAYOUT(DB_FORM_SHORTLIST_CLUB, 9, shortlist_club_fields),
    SAVE_LAYOUT(DB_FORM_SHORTLIST_TABLE, 0x5c8, shortlist_table_fields),
    SAVE_LAYOUT(DB_FORM_PAST_TRANSFER, 0x25, past_transfer_fields),
    SAVE_LAYOUT(DB_FORM_FUTURE_TRANSFER, 0x0c, future_transfer_fields),
    SAVE_LAYOUT(DB_FORM_TRANSFER_STAFF_INFO, 8, transfer_staff_info_fields),
    SAVE_LAYOUT(DB_FORM_INSTALMENT, 13, instalment_fields),
    SAVE_LAYOUT(DB_FORM_NEXT_SALE_CLAUSE, 13, next_sale_clause_fields),
    SAVE_LAYOUT(DB_FORM_APPEARANCE_CLAUSE, 13, appearance_clause_fields),
    SAVE_LAYOUT(DB_FORM_CLUB_TRANSFER_INFO, 16, club_transfer_info_fields),
    SAVE_LAYOUT(DB_FORM_FREE_RELEASE, 9, free_release_fields),
    SAVE_LAYOUT(DB_FORM_WORK_PERMIT, 14, work_permit_fields),
};

/* A table: its layout and its two globals. */
typedef struct {
    s32 size;              /* record size of the original */
    size_t native;         /* sizeof the struct */
    const db_field_t *fields;
    s32 field_count;
    void **base;
    s32 *count;
} db_layout_t;

#define LAYOUT(size, T, fields, base, count) \
    {size, sizeof(T), fields, sizeof(fields) / sizeof(fields[0]), (void **)&base, &count}

static const db_layout_t layouts[DB_TABLE_IDS] = {
    [DB_CLUB] = LAYOUT(DB_CLUB_SIZE, club_t, club_fields, g_clubs, g_club_count),
    [DB_NAT_CLUB] = LAYOUT(DB_CLUB_SIZE, club_t, club_fields, g_nat_clubs, g_nat_club_count),
    [DB_COLOUR] = LAYOUT(DB_COLOUR_SIZE, colour_t, colour_fields, g_colours, g_colour_count),
    [DB_CONTINENT] = LAYOUT(DB_CONTINENT_SIZE, continent_t, continent_fields, g_continents,
                            g_continent_count),
    [DB_NATION] = LAYOUT(DB_NATION_SIZE, nation_t, nation_fields, g_nations, g_nation_count),
    [DB_STADIUM] = LAYOUT(DB_STADIUM_SIZE, stadium_t, stadium_fields, g_stadiums, g_stadium_count),
    [DB_STAFF] = LAYOUT(DB_STAFF_SIZE, staff_t, staff_fields, g_staff, g_staff_count),
    [DB_OFFICIAL] = LAYOUT(DB_OFFICIAL_SIZE, official_t, official_fields, g_officials,
                           g_official_count),
    [DB_NON_PLAYER] = LAYOUT(DB_NON_PLAYER_SIZE, non_player_t, non_player_fields, g_non_players,
                             g_non_player_count),
    [DB_PLAYER] = LAYOUT(DB_PLAYER_SIZE, player_t, player_fields, g_players, g_player_count),
    [DB_STAFF_COMP] = LAYOUT(DB_STAFF_COMP_SIZE, staff_comp_t, staff_comp_fields, g_staff_comps,
                             g_staff_comp_count),
    [DB_CLUB_COMP] = LAYOUT(DB_CLUB_COMP_SIZE, club_comp_t, club_comp_fields, g_club_comps,
                            g_club_comp_count),
    [DB_FIRST_NAME] = LAYOUT(DB_NAME_SIZE, db_name_t, name_fields, g_first_names,
                             g_first_name_count),
    [DB_SECOND_NAME] = LAYOUT(DB_NAME_SIZE, db_name_t, name_fields, g_second_names,
                              g_second_name_count),
    [DB_COMMON_NAME] = LAYOUT(DB_NAME_SIZE, db_name_t, name_fields, g_common_names,
                              g_common_name_count),
    [DB_NATION_COMP] = LAYOUT(DB_CLUB_COMP_SIZE, club_comp_t, club_comp_fields, g_nation_comps,
                              g_nation_comp_count),
    [DB_STAFF_HISTORY] = LAYOUT(DB_STAFF_HISTORY_SIZE, staff_history_t, staff_history_fields,
                                g_staff_histories, g_staff_history_count),
    [DB_STAFF_COMP_HISTORY] = LAYOUT(DB_STAFF_COMP_HISTORY_SIZE, staff_comp_history_t,
                                     staff_comp_history_fields, g_staff_comp_histories,
                                     g_staff_comp_history_count),
    [DB_COMP_HISTORY] = LAYOUT(DB_COMP_HISTORY_SIZE, comp_history_t, comp_history_fields,
                               g_comp_histories, g_comp_history_count),
    [DB_NATION_COMP_HISTORY] = LAYOUT(DB_COMP_HISTORY_SIZE, comp_history_t, comp_history_fields,
                                      g_nation_comp_histories, g_nation_comp_history_count),
    [DB_CITY] = LAYOUT(DB_CITY_SIZE, city_t, city_fields, g_cities, g_city_count),
    [DB_PREFERENCES] = LAYOUT(DB_PREFERENCES_SIZE, preferences_t, preferences_fields,
                              g_preferences, g_preference_count),
};

static s32 get_s32(const u8 *p)
{
    return (s32)((u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24);
}

static void put_s32(u8 *p, s32 value)
{
    for (s32 i = 0; i < 4; i++) p[i] = (u8)((u32)value >> (8 * i));
}

/* One record from the bytes of the file. Each pointer field gets its id. */
static void record_from_bytes(const db_layout_t *layout, void *record, const u8 *bytes)
{
    for (s32 i = 0; i < layout->field_count; i++) {
        const db_field_t *f = &layout->fields[i];
        u8 *native = (u8 *)record + f->native;

        if (f->target < 0) {
            memcpy(native, bytes + f->file, f->size);
            continue;
        }
        for (s32 k = 0; k < f->count; k++) {
            ((void **)native)[k] = DB_FROM_ID(get_s32(bytes + f->file + 4 * k));
        }
    }
}

/* The row of a pointer in a table, or -1. The staff and player tables have
   1,325 rows past their count. */
static s32 row_in(const void *p, s32 table)
{
    const db_layout_t *t = &layouts[table];
    uintptr_t base = (uintptr_t)*t->base;
    uintptr_t at = (uintptr_t)p;
    s32 rows = *t->count + (table == DB_STAFF || table == DB_PLAYER ? DB_SPARE_ROWS : 0);

    if (base && at >= base && at < base + (uintptr_t)rows * t->native &&
        (at - base) % t->native == 0) {
        return (s32)((at - base) / t->native);
    }
    return -1;
}

/*
 * The row of a pointer in the table that a field points into, and -1 for
 * NULL. A pointer into another table, as the staff pass makes for a missing
 * first or second name, gives 0x80000000 | table << 24 | row. A pointer
 * field that still holds an id after the id pass gives 0x40000000 | id, so
 * that an id is never taken for the row of the same number.
 */
static s32 pointer_row(const void *p, s32 target)
{
    s32 row;

    if (!p) return -1;
    row = row_in(p, target);
    if (row >= 0) return row;
    for (s32 table = 0; table < DB_TABLE_IDS; table++) {
        if (table == DB_NAT_CLUB || table == DB_NATION_COMP || table == DB_NATION_COMP_HISTORY ||
            !layouts[table].fields) {
            continue;
        }
        row = row_in(p, table);
        if (row >= 0) return (s32)(0x80000000u | (u32)table << 24 | (u32)row);
    }
    return (s32)(0x40000000u | (u32)DB_ID(p));
}

static void record_to_bytes(const db_layout_t *layout, const void *record, u8 *bytes)
{
    for (s32 i = 0; i < layout->field_count; i++) {
        const db_field_t *f = &layout->fields[i];
        const u8 *native = (const u8 *)record + f->native;
        bool linked = g_links == LINKS_ALL || (g_links == LINKS_NATIONS && f->nation_link);

        if (f->target < 0) {
            memcpy(bytes + f->file, native, f->size);
            continue;
        }
        for (s32 k = 0; k < f->count; k++) {
            const void *p = ((void *const *)native)[k];
            put_s32(bytes + f->file + 4 * k, linked ? pointer_row(p, f->target) : DB_ID(p));
        }
    }
}

s32 database_table_info(s32 table, s32 *rows, s32 *record_size, db_link_t *links, s32 max)
{
    const db_layout_t *layout;
    s32 n = 0;

    if (table < 0 || table >= DB_TABLE_IDS || !layouts[table].fields) return -1;
    layout = &layouts[table];
    *rows = *layout->base ? *layout->count : 0;
    *record_size = layout->size;
    for (s32 i = 0; i < layout->field_count; i++) {
        const db_field_t *f = &layout->fields[i];
        if (f->target < 0) continue;
        if (n < max) {
            links[n].offset = f->file;
            links[n].count = f->count;
            links[n].target = f->target;
        }
        n++;
    }
    return n;
}

s32 database_check_layouts(void)
{
    s32 bad = 0;

    for (s32 table = 0; table < DB_TABLE_IDS; table++) {
        const db_layout_t *layout = &layouts[table];
        s32 end = 0;

        if (!layout->fields) continue;
        for (s32 i = 0; i < layout->field_count; i++) {
            const db_field_t *f = &layout->fields[i];
            size_t native = f->target < 0 ? f->size : f->count * sizeof(void *);

            if (f->file != end || f->native + native > layout->native) break;
            end += f->size;
        }
        if (end != layout->size) bad++;
    }
    return bad;
}

static s32 type_size(s32 type)
{
    switch (type) {
    case DB_TYPE_S8: case DB_TYPE_U8: case DB_TYPE_TEXT: return 1;
    case DB_TYPE_S16: case DB_TYPE_U16: return 2;
    case DB_TYPE_F64: case DB_TYPE_DATE: case DB_TYPE_S64: return 8;
    default: return 4;
    }
}

static u32 reader_formats(s32 table);

u32 database_schema_formats(s32 table)
{
    if (table == DB_STAFF) return 1u << 1;                    /* read_staff_file */
    if (table < 0 || table >= DB_PREFERENCES || table == DB_STAFF_B) return 0;
    return reader_formats(table);
}

s32 database_schema_fields(s32 form, db_schema_field_t *out, s32 max, s32 *record_size)
{
    const db_field_t *fields;
    s32 n;

    if (form == DB_FORM_STAFF_FILE) {
        fields = staff_file_fields;
        n = (s32)(sizeof(staff_file_fields) / sizeof(staff_file_fields[0]));
        *record_size = DB_STAFF_FILE_SIZE;
    } else if (form >= DB_FORM_SAVE_FIRST) {
        fields = NULL;
        n = 0;
        for (size_t i = 0; i < sizeof(save_layouts) / sizeof(save_layouts[0]); i++) {
            if (save_layouts[i].form == form) {
                fields = save_layouts[i].fields;
                n = save_layouts[i].field_count;
                *record_size = save_layouts[i].size;
            }
        }
        if (!fields) return -1;
    } else if (form >= 0 && form < DB_TABLE_IDS && layouts[form].fields) {
        fields = layouts[form].fields;
        n = layouts[form].field_count;
        *record_size = layouts[form].size;
    } else {
        return -1;
    }
    for (s32 i = 0; i < n && i < max; i++) {
        const db_field_t *f = &fields[i];
        db_schema_field_t *o = &out[i];

        o->name = f->name;
        o->offset = f->file;
        o->size = f->size;
        o->type = f->type;
        o->target = f->target;
        o->native = f->native;
        o->count = f->target >= 0 ? f->count
                   : f->type == DB_TYPE_TEXT ? 1 : f->size / type_size(f->type);
    }
    return n;
}

void database_record_bytes(s32 table, s32 row, u8 *out)
{
    const db_layout_t *layout = &layouts[table];

    record_to_bytes(layout, (const u8 *)*layout->base + (size_t)row * layout->native, out);
}

void database_nation_bytes(const nation_t *n, u8 out[DB_NATION_SIZE])
{
    record_to_bytes(&layouts[DB_NATION], n, out);
}

void database_continent_bytes(const continent_t *c, u8 out[DB_CONTINENT_SIZE])
{
    record_to_bytes(&layouts[DB_CONTINENT], c, out);
}

/* Files */

/* FUN_0054d580. Opens a file of the data folder, of any case. */
static FILE *open_data_file(const char *data_dir, const char *name)
{
    char *path = os_find_file_ci(data_dir, name);
    FILE *f;

    if (!path) return NULL;
    f = fopen(path, "rb");
    free(path);
    return f;
}

/*
 * Step 5 of FUN_00528540 (0x528734..0x528834): two ints, then 22 entries of
 * 0x43 bytes in one read. One more byte follows in a newer index. The
 * shipped file has none, and the byte then stays 0. When it is not 0 the
 * original reads a language block (0x528848..0x52896f), which the port does
 * not have, so the port fails.
 */
static bool read_index(const char *data_dir)
{
    u8 raw[DB_INDEX_ENTRIES * 0x43];
    u8 header[8];
    u8 extra = 0;
    FILE *f = open_data_file(data_dir, "index.dat");
    bool ok;

    if (!f) return false;
    ok = fread(header, 1, sizeof(header), f) == sizeof(header) &&
         fread(raw, 1, sizeof(raw), f) == sizeof(raw);
    if (ok && fread(&extra, 1, 1, f) == 1 && extra != 0) ok = false;
    fclose(f);
    if (!ok) return false;
    g_db_index_header[0] = get_s32(header);
    g_db_index_header[1] = get_s32(header + 4);
    for (s32 i = 0; i < DB_INDEX_ENTRIES; i++) {
        const u8 *e = raw + i * 0x43;
        db_index_entry_t *entry = &g_db_index[i];

        memcpy(entry->name, e, sizeof(entry->name));
        entry->name[sizeof(entry->name) - 1] = '\0';
        entry->table = get_s32(e + 0x33);
        entry->count = get_s32(e + 0x37);
        entry->offset = get_s32(e + 0x3b);
        entry->format = get_s32(e + 0x3f);
    }
    return true;
}

/* Readers */

/*
 * The formats that each reader of Db_files.cpp reads with a plain fread,
 * as a bit mask (bit 1: format 1, bit 2: format 2). The original converts
 * format 1 of the club, player, non-player and club comp tables
 * (FUN_0054dc90, FUN_0054f150, FUN_0054e9a0, FUN_0054ffd0), which the
 * shipped data does not have. The port fails there, and for any other
 * format, where the original shows an error box and ends.
 */
static u32 reader_formats(s32 table)
{
    switch (table) {
    case DB_CLUB: case DB_NAT_CLUB:                      /* FUN_0054db50 */
    case DB_NATION:                                      /* FUN_0054d740 */
    case DB_NON_PLAYER:                                  /* FUN_0054e880 */
    case DB_PLAYER:                                      /* FUN_0054f030 */
    case DB_STAFF_COMP:                                  /* FUN_00550380 */
    case DB_CLUB_COMP: case DB_NATION_COMP:              /* FUN_0054feb0 */
        return 1u << 2;
    case DB_CITY:                                        /* FUN_0054d8a0 */
        return 1u << 1 | 1u << 2;
    default:                                             /* format 1 only */
        return 1u << 1;
    }
}

/*
 * One reader: fread of `count` records into the table from the row `first`
 * of its layout. Returns false for a format it does not read or a short
 * read. The club reader FUN_0054db50 then gives a club with reputation 0
 * the reputation 1 (0x54dc35).
 */
static bool read_records(FILE *f, s32 table, s32 count, s32 format, void *rows)
{
    const db_layout_t *layout = &layouts[table];
    u8 *raw;
    size_t got;

    if (format < 1 || format > 2 || !(reader_formats(table) >> format & 1)) return false;
    if (count <= 0) return count == 0;
    raw = malloc((size_t)count * (size_t)layout->size);
    if (!raw) return false;
    got = fread(raw, (size_t)layout->size, (size_t)count, f);
    for (size_t i = 0; i < got; i++) {
        record_from_bytes(layout, (u8 *)rows + i * layout->native, raw + i * layout->size);
    }
    free(raw);
    if (got != (size_t)count) return false;
    if (table == DB_CLUB || table == DB_NAT_CLUB) {
        for (s32 i = 0; i < count; i++) {
            club_t *c = &((club_t *)rows)[i];
            if (c->reputation == 0) c->reputation = 1;
        }
    }
    return true;
}

/* The 157-byte staff reader FUN_0054e780: format 1 only. */
static bool read_staff_file(FILE *f, s32 count, s32 format)
{
    if (format != 1) return false;
    return fread(g_staff_file, DB_STAFF_FILE_SIZE, (size_t)count, f) == (size_t)count;
}

/* FUN_00528080 */
void database_free(void)
{
    free(g_continents);
    free(g_staff_histories);
    free(g_staff_comp_histories);
    free(g_comp_histories);
    free(g_preferences);
    free(g_staff_file);
    free(g_staff);
    free(g_players);
    free(g_non_players);
    free(g_officials);
    free(g_clubs);
    free(g_first_names);
    free(g_second_names);
    free(g_common_names);
    free(g_cities);
    free(g_staff_comps);
    free(g_club_comps);
    free(g_colours);
    free(g_nations);
    free(g_stadiums);
    g_clubs = g_nat_clubs = NULL;
    g_colours = NULL;
    g_continents = NULL;
    g_nations = NULL;
    g_stadiums = NULL;
    g_staff = NULL;
    g_officials = NULL;
    g_non_players = NULL;
    g_players = NULL;
    g_staff_comps = NULL;
    g_club_comps = g_nation_comps = NULL;
    g_first_names = g_second_names = g_common_names = NULL;
    g_staff_histories = NULL;
    g_staff_comp_histories = NULL;
    g_comp_histories = g_nation_comp_histories = NULL;
    g_cities = NULL;
    g_preferences = NULL;
    g_staff_file = NULL;
    g_club_count = g_nat_club_count = g_colour_count = g_continent_count = 0;
    g_nation_count = g_stadium_count = g_staff_count = g_official_count = 0;
    g_non_player_count = g_player_count = g_staff_comp_count = g_club_comp_count = 0;
    g_nation_comp_count = g_first_name_count = g_second_name_count = 0;
    g_common_name_count = g_staff_history_count = g_staff_comp_history_count = 0;
    g_comp_history_count = g_nation_comp_history_count = g_city_count = 0;
    g_preference_count = g_staff_file_count = 0;
    g_links = LINKS_NONE;
}

/* The nation and continent load of the league tests */

static const db_index_entry_t *find_entry(s32 table)
{
    for (s32 i = 0; i < DB_INDEX_ENTRIES; i++) {
        if (g_db_index[i].table == table) return &g_db_index[i];
    }
    return NULL;
}

static bool read_one_table(const char *data_dir, const db_index_entry_t *entry, s32 table)
{
    const db_layout_t *layout = &layouts[table];
    FILE *f;
    bool ok;

    if (!entry || entry->count < 0) return false;
    *layout->base = calloc((size_t)entry->count + 1, layout->native);
    if (!*layout->base) return false;
    *layout->count = entry->count;
    f = open_data_file(data_dir, entry->name);
    if (!f) return false;
    ok = fseek(f, entry->offset, SEEK_SET) == 0 &&
         read_records(f, table, entry->count, entry->format, *layout->base);
    fclose(f);
    return ok;
}

/*
 * The nation part of FUN_005315a0 (0x531f6a..0x5321ac) for the continent
 * and the rivals: a negative id gives NULL, any other id the record of that
 * row. The original does not check the upper end. The port gives NULL there.
 */
static void link_nations(void)
{
    for (s32 i = 0; i < g_nation_count; i++) {
        nation_t *n = &g_nations[i];
        s32 id = DB_ID(n->continent);

        n->continent = id < 0 || id >= g_continent_count ? NULL : &g_continents[id];
        for (s32 k = 0; k < 3; k++) {
            id = DB_ID(n->rivals[k]);
            n->rivals[k] = id < 0 || id >= g_nation_count ? NULL : &g_nations[id];
        }
    }
    g_links = LINKS_NATIONS;
}

bool database_load_nations(const char *data_dir)
{
    database_free();
    if (!read_index(data_dir) ||
        !read_one_table(data_dir, find_entry(DB_CONTINENT), DB_CONTINENT) ||
        !read_one_table(data_dir, find_entry(DB_NATION), DB_NATION)) {
        database_free();
        return false;
    }
    link_nations();
    return true;
}

/* The loader */

static void progress(s32 step)
{
    char text[0x100];

    text_format(text, sizeof(text), "Loading database");
    screen_stack_progress(&g_screen_stack, text, step, DB_PROGRESS_TOTAL, -1);
}

/* calloc of n rows of a table. The original does not clear the memory. */
static void *table_alloc(s32 rows, size_t size)
{
    return calloc(rows > 0 ? (size_t)rows : 1, size);
}

/*
 * The sizing loop of the shared branch (0x52990e..0x529cc0, jump table
 * 0x52d9d8): one progress step per entry. The counts add up, so that the
 * club and nat-club entries make one table, and so on. `tail` rows go to
 * the end of the staff, non-player and name tables: the manager rows.
 */
static bool size_tables(s32 tail, s32 *step)
{
    for (s32 i = 0; i < DB_INDEX_ENTRIES; i++) {
        const db_index_entry_t *e = &g_db_index[i];
        s32 n = e->count;

        progress((*step)++);
        switch (e->table) {
        case DB_CLUB: g_club_count += n; break;
        case DB_NAT_CLUB: g_nat_club_count += n; g_club_count += n; break;
        case DB_COLOUR: g_colour_count += n; break;
        case DB_CONTINENT: g_continent_count += n; break;
        case DB_NATION: g_nation_count = n; break;
        case DB_STADIUM: g_stadium_count = n; break;
        case DB_STAFF:                                         /* 0x529b31 */
            g_staff_count = n + tail + DB_RESERVE_STAFF + DB_SPARE_ROWS;
            if (e->format == 1) {
                g_staff_file_count = n;
                g_staff_file = malloc((size_t)(n > 0 ? n : 1) * DB_STAFF_FILE_SIZE);
                if (!g_staff_file) return false;
            }
            break;
        case DB_OFFICIAL: g_official_count += n; break;
        case DB_NON_PLAYER: g_non_player_count = n + tail + DB_RESERVE_STAFF; break;
        case DB_PLAYER: g_player_count = n + DB_SPARE_ROWS; break;
        case DB_STAFF_COMP: g_staff_comp_count += n; break;
        case DB_CLUB_COMP: g_club_comp_count += n + DB_RESERVE_COMPS; break;
        case DB_FIRST_NAME: g_first_name_count += n + tail; break;
        case DB_SECOND_NAME: g_second_name_count += n + tail; break;
        case DB_COMMON_NAME: g_common_name_count += n + tail; break;
        case DB_NATION_COMP: g_club_comp_count += n; g_nation_comp_count += n; break;
        case DB_STAFF_HISTORY: g_staff_history_count = n; break;
        case DB_STAFF_COMP_HISTORY: g_staff_comp_history_count += n; break;
        case DB_COMP_HISTORY: g_comp_history_count += n; break;
        case DB_NATION_COMP_HISTORY:
            g_comp_history_count += n;
            g_nation_comp_history_count += n;
            break;
        case DB_CITY: g_city_count += n; break;
        case DB_PREFERENCES:                                   /* never in index.dat */
            g_preference_count = n + tail;
            g_preferences = table_alloc(g_preference_count, sizeof(preferences_t));
            if (!g_preferences) return false;
            break;
        default: break;
        }
    }
    return true;
}

/* 0x529cc6..0x52a05a: the tables and the bases inside the shared arrays. */
static bool allocate_tables(void)
{
    g_staff_histories = table_alloc(g_staff_history_count, sizeof(staff_history_t));
    g_continents = table_alloc(g_continent_count, sizeof(continent_t));
    g_clubs = table_alloc(g_club_count, sizeof(club_t));
    g_staff = table_alloc(g_staff_count, sizeof(staff_t));
    g_players = table_alloc(g_player_count, sizeof(player_t));
    g_non_players = table_alloc(g_non_player_count, sizeof(non_player_t));
    g_staff_comp_histories = table_alloc(g_staff_comp_history_count, sizeof(staff_comp_history_t));
    g_comp_histories = table_alloc(g_comp_history_count, sizeof(comp_history_t));
    g_officials = table_alloc(g_official_count, sizeof(official_t));
    /* The original carves these from the block of the continents. */
    g_first_names = table_alloc(g_first_name_count, sizeof(db_name_t));
    g_second_names = table_alloc(g_second_name_count, sizeof(db_name_t));
    g_common_names = table_alloc(g_common_name_count, sizeof(db_name_t));
    g_cities = table_alloc(g_city_count, sizeof(city_t));
    g_staff_comps = table_alloc(g_staff_comp_count, sizeof(staff_comp_t));
    g_club_comps = table_alloc(g_club_comp_count, sizeof(club_comp_t));
    g_colours = table_alloc(g_colour_count, sizeof(colour_t));
    g_nations = table_alloc(g_nation_count, sizeof(nation_t));
    g_stadiums = table_alloc(g_stadium_count, sizeof(stadium_t));
    if (!g_staff_histories || !g_continents || !g_clubs || !g_staff || !g_players ||
        !g_non_players || !g_staff_comp_histories || !g_comp_histories || !g_officials ||
        !g_first_names || !g_second_names || !g_common_names || !g_cities || !g_staff_comps ||
        !g_club_comps || !g_colours || !g_nations || !g_stadiums) {
        return false;
    }
    g_nation_comps = g_club_comps + (g_club_comp_count - g_nation_comp_count - DB_RESERVE_COMPS);
    g_nation_comp_histories = g_comp_histories + (g_comp_history_count - g_nation_comp_history_count);
    g_nat_clubs = g_clubs + (g_club_count - g_nat_club_count);
    g_staff_count -= DB_SPARE_ROWS;                            /* 0x52a04b */
    g_player_count -= DB_SPARE_ROWS;
    return true;
}

/* 0x52a068: the last 127 rows of the club comp array. */
static void reserve_comps(void)
{
    for (s32 i = 1; i <= DB_RESERVE_COMPS; i++) {
        s32 row = g_club_comp_count - i;
        club_comp_t *r = &g_club_comps[row];

        r->id = row;
        r->name[0] = '\0';
        r->short_name[0] = '\0';
        r->b53 = 0;
        r->b57 = 0;
        r->b58 = 0;
        r->continent = DB_FROM_ID(-1);
        r->nation = DB_FROM_ID(-1);
        r->colours[0] = DB_FROM_ID(-1);
        r->colours[1] = DB_FROM_ID(-1);
        r->level = 0;
    }
}

/* The fields that a reserve row and a manager row share. */
static void blank_staff(staff_t *s, s32 row)
{
    s->id = row;
    date_default(&s->born);
    s->age = 1971;
    s->nation = DB_FROM_ID(-1);
    s->nation2 = DB_FROM_ID(-1);
    s->b22 = 0;
    s->b23 = 0;
    s->national_club = DB_FROM_ID(-1);
    s->national_job = 0;
    date_default(&s->d29);
    date_default(&s->d31);
    s->club = DB_FROM_ID(-1);
    s->club_job = 0;
    date_default(&s->date_joined);
    date_default(&s->contract_end);
    s->wage = 0;
    s->value = 0;
    s->adaptability = 0;
    s->ambition = 0;
    s->determination = 0;
    s->loyalty = 0;
    s->pressure = 0;
    s->professionalism = 0;
    s->sportsmanship = 0;
    s->temperament = 0;
    s->b5e = 0;
    s->b60 = 0;
    s->player = DB_FROM_ID(-1);
    s->b6d = 0;
}

static void blank_non_player(non_player_t *np, s32 row)
{
    np->id = row;
    np->current_ability = np->potential_ability = 0;
    np->home_reputation = np->current_reputation = np->world_reputation = 0;
    memset(np->unknown_0e, 0, sizeof(np->unknown_0e));
    for (s32 k = 0; k < 8; k++) np->staff[k] = DB_FROM_ID(-1);
    np->unknown_43 = 0;
}

static void blank_name(db_name_t *n, s32 row)
{
    n->name[0] = '\0';
    n->id = row;
    n->nation_id = -1;
    n->count = 1;
}

/*
 * 0x52a1c2: 23,000 reserve staff rows before the manager rows, each with
 * its own non-player row. Then 0x52a9d3: the `tail` manager rows at the
 * very end, with their own name rows and non-player rows.
 */
static void reserve_staff(s32 tail)
{
    for (s32 i = 1; i <= DB_RESERVE_STAFF; i++) {
        staff_t *s = &g_staff[g_staff_count - i - tail];
        s32 np = g_non_player_count - i - tail;

        blank_staff(s, g_staff_count - i - tail);
        s->first_name = DB_FROM_ID(-1);
        s->second_name = DB_FROM_ID(-1);
        s->common_name = DB_FROM_ID(0);
        s->b5f = 6;
        s->prefs = DB_FROM_ID(-1);
        s->non_player = DB_FROM_ID(np);
        blank_non_player(&g_non_players[np], np);
    }
}

static void manager_rows(s32 tail)
{
    for (s32 i = 1; i <= tail; i++) {
        staff_t *s = &g_staff[g_staff_count - i];
        s32 np = g_non_player_count - i;

        blank_staff(s, g_staff_count - i);
        s->first_name = DB_FROM_ID(g_first_name_count - i);
        s->second_name = DB_FROM_ID(g_second_name_count - i);
        s->common_name = DB_FROM_ID(g_common_name_count - i);
        s->b5f = 0;
        s->prefs = DB_FROM_ID(g_preference_count - i);   /* the count is still 0 */
        s->non_player = DB_FROM_ID(np);
        blank_name(&g_first_names[g_first_name_count - i], g_first_name_count - i);
        blank_name(&g_second_names[g_second_name_count - i], g_second_name_count - i);
        blank_name(&g_common_names[g_common_name_count - i], g_common_name_count - i);
        blank_non_player(&g_non_players[np], np);
        if (g_preferences) {                                   /* 0x52b249 */
            preferences_t *p = &g_preferences[g_preference_count - i];
            p->id = g_preference_count - i;
            for (s32 k = 0; k < 6; k++) {
                p->clubs[k] = DB_FROM_ID(-1);
                p->staff[k] = DB_FROM_ID(-1);
            }
        }
    }
}

/* The rows of a table where a read starts. */
static void *table_rows(s32 table)
{
    return *layouts[table].base;
}

/*
 * The read loop (0x52b37c, jump table 0x52da34): one progress step per
 * entry, then open the file, seek and call the reader. A table that the
 * sizing gave no memory is skipped. A missing file fails the load, but for
 * the staff history and the staff comp history, whose tables are then
 * freed and counted 0.
 */
static bool read_tables(const char *data_dir, s32 *step)
{
    for (s32 i = 0; i < DB_INDEX_ENTRIES; i++) {
        const db_index_entry_t *e = &g_db_index[i];
        s32 table = e->table;
        FILE *f;
        bool ok;

        progress((*step)++);
        if (table < 0 || table >= DB_PREFERENCES || table == DB_STAFF_B) continue;
        if (table == DB_STAFF ? !g_staff_file && !g_staff : !table_rows(table)) continue;
        f = open_data_file(data_dir, e->name);
        if (!f) {
            if (table == DB_STAFF_HISTORY) {                   /* 0x52c58b */
                free(g_staff_histories);
                g_staff_histories = NULL;
                g_staff_history_count = 0;
                continue;
            }
            if (table == DB_STAFF_COMP_HISTORY) {              /* 0x52bce4 */
                free(g_staff_comp_histories);
                g_staff_comp_histories = NULL;
                g_staff_comp_history_count = 0;
                continue;
            }
            return false;
        }
        fseek(f, e->offset, SEEK_SET);
        if (table == DB_STAFF) {
            /* The 110-byte reader FUN_0054e630 for a staff entry of another
               format is not ported. */
            ok = g_staff_file && read_staff_file(f, e->count, e->format);
        } else {
            ok = read_records(f, table, e->count, e->format, table_rows(table));
        }
        /* 0x52bbd4: a second read of nation comps into the reserve rows when
           the first int of index.dat is above 0. */
        if (ok && table == DB_NATION_COMP && g_db_index_header[0] > 0) {
            ok = read_records(f, DB_CLUB_COMP, g_db_index_header[0], e->format,
                              &g_club_comps[g_club_comp_count - DB_RESERVE_COMPS]);
        }
        fclose(f);
        if (!ok) return false;
    }
    return true;
}

/* One 157-byte staff record of the file (one pass of the loop at 0x52caa1):
   the staff row and its preferences row. */
void database_staff_from_file(const u8 *src, staff_t *dst, preferences_t *p, s32 row)
{
    dst->id = get_s32(src);
    dst->first_name = DB_FROM_ID(get_s32(src + 0x04));
    dst->second_name = DB_FROM_ID(get_s32(src + 0x08));
    dst->common_name = DB_FROM_ID(get_s32(src + 0x0c));
    memcpy(&dst->born, src + 0x10, sizeof(dst->born));
    memcpy(&dst->age, src + 0x18, sizeof(dst->age));
    dst->nation = DB_FROM_ID(get_s32(src + 0x1a));
    dst->nation2 = DB_FROM_ID(get_s32(src + 0x1e));
    dst->b22 = src[0x22];
    dst->b23 = src[0x23];
    dst->club = DB_FROM_ID(get_s32(src + 0x39));
    dst->club_job = (s8)src[0x3d];
    memcpy(&dst->date_joined, src + 0x3e, sizeof(dst->date_joined));
    memcpy(&dst->contract_end, src + 0x46, sizeof(dst->contract_end));
    dst->national_club = DB_FROM_ID(get_s32(src + 0x24));
    dst->national_job = (s8)src[0x28];
    memcpy(&dst->d29, src + 0x29, sizeof(dst->d29));
    memcpy(&dst->d31, src + 0x31, sizeof(dst->d31));
    dst->wage = get_s32(src + 0x4e);
    dst->value = get_s32(src + 0x52);
    dst->adaptability = src[0x56];
    dst->ambition = src[0x57];
    dst->determination = src[0x58];
    dst->loyalty = src[0x59];
    dst->pressure = src[0x5a];
    dst->professionalism = src[0x5b];
    dst->sportsmanship = src[0x5c];
    dst->temperament = src[0x5d];
    dst->b5e = src[0x5e];
    dst->b5f = src[0x5f];
    dst->player = DB_FROM_ID(get_s32(src + 0x91));
    dst->prefs = DB_FROM_ID(row);
    dst->non_player = DB_FROM_ID(get_s32(src + 0x99));
    dst->b60 = src[0x60];
    p->id = row;
    for (s32 k = 0; k < 6; k++) {
        p->clubs[k] = DB_FROM_ID(get_s32(src + 0x61 + 4 * k));
        p->staff[k] = DB_FROM_ID(get_s32(src + 0x79 + 4 * k));
    }
}

/*
 * 0x52caa1: the 157-byte staff records become 110-byte records, and their
 * twelve ints at 0x61 become the preferences table, one row per staff row,
 * with `tail` blank rows at the end.
 */
static bool convert_staff(void)
{
    if (!g_staff_file) return true;
    g_preference_count = g_staff_file_count + g_db_index_header[1];
    free(g_preferences);
    g_preferences = table_alloc(g_preference_count, sizeof(preferences_t));
    if (!g_preferences) return false;
    for (s32 i = 0; i < g_staff_file_count; i++) {
        database_staff_from_file(g_staff_file + (size_t)i * DB_STAFF_FILE_SIZE, &g_staff[i],
                                 &g_preferences[i], i);
    }
    for (s32 i = 1; i <= g_db_index_header[1]; i++) {           /* 0x52d037 */
        preferences_t *p = &g_preferences[g_preference_count - i];

        p->id = g_preference_count - i;
        for (s32 k = 0; k < 6; k++) {
            p->clubs[k] = DB_FROM_ID(-1);
            p->staff[k] = DB_FROM_ID(-1);
        }
    }
    free(g_staff_file);
    g_staff_file = NULL;
    g_staff_file_count = 0;
    return true;
}

/*
 * FUN_00528540(dir, 1, 0) up to the call of the id pass (0x52d1aa). Left
 * out: the copy of the .lng files to CM3_TEMP and the language check
 * FUN_00535930 (0x52861f..0x5286fc), the language block of a newer index,
 * the non-shared sizing of a saved game (0x5289c7) and the read from a
 * stream.
 */
bool database_read(const char *data_dir)
{
    s32 step = 0, tail;

    database_free();                                           /* FUN_00528080 */
    progress(step++);                                          /* 0x5285d4 */
    if (!read_index(data_dir)) return false;
    tail = DB_MANAGER_ROWS - g_db_index_header[1];             /* 0x52898d */
    progress(step++);                                          /* 0x5289a9 */
    g_db_shared = 1;
    if (!size_tables(tail, &step) || !allocate_tables()) {
        database_free();
        return false;
    }
    reserve_comps();
    reserve_staff(tail);
    manager_rows(tail);
    if (!read_tables(data_dir, &step)) {
        database_free();
        return false;
    }
    progress(step);                                            /* 0x52c671 */
    g_db_index_header[0] = DB_RESERVE_COMPS;                   /* 0x52c687 */
    g_db_index_header[1] += tail;
    if (!convert_staff()) {
        database_free();
        return false;
    }
    return true;
}

/*
 * FUN_00524d50. The id pass, the staff pass and the national clubs are in
 * database_links.c, the key ids in key_index.c. The delete of duff.out
 * (0x52d205) is left out.
 */
bool database_load(const char *data_dir)
{
    if (!database_read(data_dir)) return false;
    database_resolve();                                        /* FUN_005315a0 */
    database_staff_pass();                                     /* 0x52d20a */
    database_national_clubs();                                 /* 0x52d82c */
    key_index_set();                                           /* FUN_00601a40 */
    return true;
}

/* Called by the id pass of database_links.c. */
void database_links_done(void)
{
    g_links = LINKS_ALL;
}
