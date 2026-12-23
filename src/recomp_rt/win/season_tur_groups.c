/* The Turkish Category B in three groups with the Summer 2002 database (spec
 * docs/specs/2026-10-24-summer-2002-db-spec.md, slice 5, Q16, Q19, Q29). Evidence and design:
 * docs/research/2026-10-24-summer-2002-turkish-groups.md.
 *
 * The original. TurSecondB (vtable 0x970694, record [0x9cf8e0] "Turkish 2. Division Category B") plays five
 * regional groups of 10: its own table takes the clubs of the division whose group (club +0x60) is G1
 * (create_table 0x9002c0: 10 at 0x9002d2, 10 rows at 0x9002cd), and create_group_stage 0x900780 builds slots 0 to 3
 * for G2 to G5 (keys 0x9cf8e8..0x9cf8f4 at 0x9007e1..0x900808; 10 clubs: push 0x28 at 0x900812, cmp at 0x90089d
 * and 0x900932, League_Stage of push 0xa at 0x9009e4). The constructor 0x8ff4c0 sets 11 stage slots (+0x2c 0xb) for
 * the promotion group (slot 4), five classification groups and a play-off, built by advance_stage 0x9006c0. The
 * clubs come from the five database divisions G1 to G5: TurFirst::create_table 0x8fddc0 moves them into the
 * division in the first season (club +0x60 = the old division, +0x57 = Category B; the 2001 compare 0x8fddce is
 * the start year, tools/recomp/seasons.py). TurFirst::start_new_season 0x8fe040 runs the chain 0x8fe250 (vcall
 * +0xb0), the exchange with the Lower Division 0x8fe3a0 (10 up by 0x4afbd0, the relegated rows down) and the deal
 * 0x8fe580 (all clubs of the division sorted by 0x53fe50, ten to each group).
 *
 * The data. Summer 2002 keeps the five groups of 10 in the divisions G1 to G5 (Q39: every division keeps its 3.9.68
 * club count, so the original game still loads it). Its three rows "Turkish 2. Division Category B Group A", "B" and
 * "C" (from the Xbox data, Q16) are the group tag (club +0x60) of the 52 real clubs of 2002/03
 * (tools/seasons/own_db/xbox0203/build_2002.py, step 6). The original game never reads that tag for a Turkish club:
 * its first-season merge overwrites +0x60 of the clubs of G1 to G5.
 *
 * The game. With those three rows each holding clubs at +0x60 (and the season code on; RECOMP_TURKISH_GROUPS=off is
 * the test switch), the first-season merge first puts each tagged club into G1, G2 or G3 and each untagged club of
 * G1 to G5 into the Lower Division. From then on TurSecondB plays its "three-group form", known from the clubs (no
 * club of the division in G4 or G5) at construction and from +0x2c == 2 after it:
 * - create_table takes the G1 clubs (Group A) and slots 0 and 1 the G2 and G3 clubs (Groups B and C), at most 18 a
 *   group (MAX_GROUP); slots 2 and 3 are not built and +0x2c is 2, so League::update_for_date 0x6847c0 calls no
 *   advance_stage (it calls it while +0x30 is below +0x2c - 1, 0x6849d1..0x6849e3; +0x30 is the last slot built,
 *   0x900a8e); League::load and the save keep the places (+0xbe..+0xc1: 0x6886d7, 0x689589; League_Stage 0x68c113,
 *   0x68cc27);
 * - each group: the winner up, the last two down (Q19: 2002/03, tr.wikipedia "2002-03 2. Futbol Ligi B
 *   Kategorisi"; the 2003/04 rule is the same), a double round robin on 2 (n - 1) dates for n clubs (2 n for an odd
 *   n: one club rests each round), made of the class's autumn dates (stage -1) and its spring dates (stage 4);
 * - the slots of the class that read five groups use the three-table code of the classes that have an own table and
 *   two group stages (PorSecondB, BelThird): positions 0x7d2cd0, progress 0x4241b0, and the base League honours
 *   0x684640, staff records 0x686940, news 0x48c6d0; the club array and the final positions read the three tables;
 * - the season change: the chain moves the three group winners up and Category A's relegated clubs down (the
 *   original's calls less slots 2 and 3), the exchange sends the relegated rows to the Lower Division and fills the
 *   division back to its size from the Lower Division (0x4afbd0), and the deal keeps each club in its group and
 *   gives the new clubs the places left (18, 17, 17 for 52).
 * Any other database (no such rows) runs the original.
 *
 * 0.7.4 slice 17b, item S11: with changing rules on, the division plays the real form of each season
 * (season_tur_b_plan.c; docs/research/2026-12-02-turkish-third-tier.md). How:
 * - The object is made, or starts a season, with +0x30 -1 (0x8ff52a, 0x900566). At that set_up_rules 0x900460 the row's
 *   form gives +0x2c: 2 for the zones (2002/03 to 2004/05), TUR_B_LIVE for a form with later stages, 11 for the class's
 *   own form. So +0x2c, which the save holds, tells the form that the object plays, and a save of an earlier build (11, or 2
 *   with Summer 2002) plays its form to the end of its season.
 * - A form of g groups fills its own table (G1) and slots 0 to g - 2 (G2 on). Later stages fill the slots after them.
 * - advance_stage 0x9006c0 builds the next phase when every table and stage is complete (League::update_for_date 0x6847c0
 *   calls it while +0x30 is below +0x2c - 1, 0x6849d1..0x6849e0). After the last phase it settles: the statuses of the
 *   group tables, which the chain reads, and +0x2c = +0x30 + 1, so that the season closes. The stages stay in the array.
 * - STAGES (2005/06, 2008/09, 2009/10): the promotion group and the classification groups as the class makes its own
 *   (0x900ab0: the 18 spring dates of stage 4, places, flags 3; 0x900d00: a classification group's rows take 42 bytes of the
 *   group's rows at +0xd, matches played 0 at +0x11, +0x1f and +0x2d, flags 2), then a drawn knockout of one match a tie,
 *   the final at a neutral ground (make_draw; the class's create_schedule of stage 10, 0x900054..0x9002a3: flags 3, +0x17 5, with no legs).
 * - PLAYOFF (from 2010/11): the same knockout of 8 with a draw (2010/11 to 2012/13), or the ties of each group
 *   (season_po_shapes.h) and the final.
 * - The results of the later stages reach no original handler (0x9012d0 reads fixed slots and tags): the settle reads the
 *   stages. The away goals rule of the two-leg ties is in tools/seasons/tie_rules.tsv (tur_second_b).
 * - The season change: the chain with the tables of the old form, then the exchange to the next form's count from the
 *   Lower Division, then the deal: a club of the coming season's real list goes to its real group while it has room, the
 *   others by the original's compare. At a new game in a season with a list only the clubs of the list play (L28), from any
 *   division below Category A; a real club that the database lacks leaves its group smaller.
 * - The class's readers of the five tables (0x901800, 0x901950, 0x901ac0, 0x901ba0) are done here for g tables. */
#include "win.h"
#include "season_english.h"
#include "../rt_host.h"
#include "season.h"
#include "season_names.h"
#include "season_playoffs.h"
#include "season_po_plan.h"
#include "season_po_shapes.h"
#include "season_tur_b_plan.h"
#include "season_tur_groups.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUBS 0x00ae23b4u           /* the club table (0x245 bytes a club), clubs then national teams */
#define CLUB_COUNT 0x00ae235cu
#define NATION_COUNT 0x00ae2350u    /* the last 2 x nations rows are national teams */
#define CLUB_SIZE 0x245u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u         /* club_comp pointer */
#define CLUB_LAST 0x5bu             /* club_comp pointer: last division */
#define CLUB_POSITION 0x5fu         /* last position */
#define CLUB_GROUP 0x60u            /* club_comp pointer: the group (TurFirst::create_table 0x8fddc0) */
#define COMPS 0x00ae23d0u           /* the club_comp records, 0x6b bytes each */
#define COMP_COUNT 0x00ae2378u
#define COMP_SIZE 0x6bu
#define COMP_OBJECTS 0x00adadfcu
#define COMP_SLOTS 0x00adadf8u

#define KEY_LOWER 0x009cf8ccu       /* Turkish Lower Division */
#define KEY_PRM 0x009cf8d8u         /* Turkish Premier Division */
#define KEY_A 0x009cf8dcu           /* Turkish 2. Division Category A */
#define KEY_B 0x009cf8e0u           /* Turkish 2. Division Category B */
#define KEY_G1 0x009cf8e4u          /* Turkish 2. Division Category B G1 to G5: 0x9cf8e4 + 4 k */

#define TSB_VTABLE 0x00970694u      /* TurSecondB (constructor 0x8ff4c0 at 0x8ff510) */
#define OBJ_RECORD 4u
#define OBJ_STAGES 0xcu
#define OBJ_STAGE_COUNT 0x2cu
#define OBJ_STAGE_NOW 0x30u
#define OBJ_CLUBS 0x3eu
#define OBJ_MATCHES 0xa7u
#define OBJ_TABLE 0xb1u
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u            /* 3: relegated */
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define CLASS_SLOTS 0xbu            /* +0x2c of the class (0x8ff52a) */
#define FORM_SLOTS 2u               /* +0x2c of the three-group form */
#define DATE_SIZE 0x41u             /* a date of the template (league_round_set_date 0x68a160) */

#define GROUPS 3
#define TABLES 5                        /* the group tables of any form, the class's five the most */
#define MIN_GROUP 2
#define MAX_GROUP 18                /* 2 (n - 1) dates fit in the 36 of stages -1 and 4 up to 18 clubs */
#define TIER_CLUBS 52               /* the division's size in every season: the 18, 17 and 17 of 2002/03 (Q16) */

#define F_MALLOC 0x00944e46u
#define F_FREE 0x009452cau
#define F_QSORT 0x00945333u
#define F_BY_LONGITUDE 0x0053fe50u  /* the compare of the original's deal (0x8fe60b) */
#define F_PICK 0x004afbd0u          /* cdecl (list, count, need): the best `need` clubs first (0x8fe40b) */
#define F_MOVE 0x006830b0u          /* League::move_club_to_division, thiscall (club, record, 1), ret 0xc */
#define F_RELEGATE 0x006831a0u      /* League::relegate_club_to_division, thiscall (club, record, 1), ret 0xc */
#define F_SENIOR 0x00540a50u        /* the senior side of a club, cdecl (club, &flag, 1) */
#define F_PROMOTE 0x00689c80u       /* league_promote_and_relegate (upper, lower, expire, pairwise, up, down) */
#define F_SCHEDULE 0x008ff7e0u      /* TurSecondB::create_schedule (stage, &count, &code, &flag), ret 0x10 */
#define F_POSITIONS3 0x007d2cd0u    /* PorSecondB::set_predicted_positions: own table and slots 0, 1 */
#define F_PROGRESS3 0x004241b0u     /* BelThird::set_club_progress: stages -1, 0, 1 of three groups, ret 0x14 */
#define F_HONOURS 0x00684640u       /* League::record_season_honours */
#define F_STAFF 0x00686940u         /* League::update_staff_records_for_status, ret 0x18 */
#define F_NEWS 0x0048c6d0u          /* Comp::build_fate_news_text, ret 0x28 */
#define F_NEW 0x00944cf1u           /* operator new, cdecl (size) */
#define F_LEAGUE_STAGE 0x0068b100u  /* League_Stage::League_Stage, thiscall, 22 arguments */
#define F_CUP_STAGE 0x00522e00u     /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u  /* Cup::set_up_round, thiscall (round) */
#define F_BY_STRENGTH 0x004b07d0u   /* the compare of set_predicted_positions */
#define F_STATS_ENTRY 0x004a4850u   /* Comp_Stats: the entry of a club, thiscall (club), ret 4 (0x901aca) */
#define F_SET_POSITION 0x004a2540u  /* thiscall (club, position), ret 8 */
#define OBJ_STATS 8u
#define OBJ_YEAR 0x40u
#define OBJ_POINTS_CODES 0xc2u
#define ROUND_SIZE 0x68u
#define ST_UP 0
#define ST_DOWN 3
#define ST_NONE 0xfe
#define FILE_B "tur_second_b"
#define STAGE_TYPE 0x43u                /* 1 Cup_Stage, 2 League_Stage */
#define MARGIN 2                        /* the last match at least this many days before the season change */
#define STAFF_RECORDS 0x00dd7f00u
#define F_PROMOTED_RECORD 0x00869480u   /* Staff_Records, thiscall (club, record, 100): as 0x901554..0x90155e */
#define F_RELEGATED_RECORD 0x0086a1c0u  /* Staff_Records, thiscall (club, record): as 0x90146f..0x90147a */
#define KO_GAP 4                        /* days between two rounds of the drawn knockout */

static const char *const GROUP_NAMES[GROUPS] = {
    "Turkish 2. Division Category B Group A",
    "Turkish 2. Division Category B Group B",
    "Turkish 2. Division Category B Group C",
};

/* The real groups of 2003/04 and 2004/05 (0 A, 1 B, 2 C) by the club's database name, from two public sources each
 * (docs/research/2026-10-25-turkish-b-groups-2003-2005.tsv: tr.wikipedia with RSSSF tur04, tr.wikipedia with the
 * TFF tables; the rows of clubs that the data has). A club new to the division takes its real group of the coming
 * season when that group has room. By name: the club id at +0 is not the database id in a running game (Adana
 * Demirspor, 37 in the data, held 19 in a 2004 run). */
typedef struct { int16_t season; int8_t group; const char *name; } RealGroup;
static const RealGroup REAL_GROUPS[] = {
    {2003, 0, "Fatih Karag\374mr\374k"}, {2003, 0, "Bucaspor"}, {2003, 0, "UMPAS Usakspor A.S."},
    {2003, 0, "Nazilli Belediyespor"}, {2003, 0, "Marmaris Bld. Gen\347likspor"}, {2003, 0, "Eskisehirspor"},
    {2003, 0, "Yildirim Bosnaspor"}, {2003, 0, "K\374\347\374kk\366yspor"}, {2003, 0, "G\374ng\366ren Belediyespor"},
    {2003, 0, "Bursa Merinosspor A.S."}, {2003, 0, "\307orluspor"}, {2003, 0, "Sekerspor"}, {2003, 0, "Muglaspor"},
    {2003, 0, "Ineg\366lspor"}, {2003, 0, "Aydinspor"}, {2003, 0, "Mustafa Kemalpasaspor"},
    {2003, 1, "Sariyer Spor Kul\374b\374"}, {2003, 1, "Kardemir Demir-\307elik Karab\374kspor"},
    {2003, 1, "Kartalspor"}, {2003, 1, "Orduspor"}, {2003, 1, "Yalovaspor"}, {2003, 1, "Darica Gen\347lerbirligi"},
    {2003, 1, "MKE Kirikkalespor"}, {2003, 1, "Bulancakspor"}, {2003, 1, "Ankara Demirspor"},
    {2003, 1, "Zonguldakspor"}, {2003, 1, "Ey\374pspor"}, {2003, 1, "Maltepespor"},
    {2003, 1, "\307ankiri Belediyespor"}, {2003, 1, "Anadolu \334sk\374dar 1908 Spor"}, {2003, 1, "Amasyaspor"},
    {2003, 1, "G\374m\374shane Doganspor"}, {2003, 2, "Mardinspor"}, {2003, 2, "Adiyamanspor"},
    {2003, 2, "Hatayspor"}, {2003, 2, "Gaziantep B\374y\374ksehir Belediyespor"}, {2003, 2, "Tarsus Idman Yurdu"},
    {2003, 2, "Sanliurfaspor"}, {2003, 2, "Aksarayspor"}, {2003, 2, "Kahramanmarasspor"}, {2003, 2, "Erzincanspor"},
    {2003, 2, "Sanliurfa Belediyespor"}, {2003, 2, "Cizrespor"}, {2003, 2, "Batman Petrolspor"},
    {2003, 2, "Siirt JETPAspor"}, {2003, 2, "Erzurumspor"}, {2003, 2, "Mezitlispor"}, {2003, 2, "Igdir Belediyespor"},
    {2004, 0, "UMPAS Usakspor A.S."}, {2004, 0, "Ineg\366lspor"}, {2004, 0, "G\374ng\366ren Belediyespor"},
    {2004, 0, "Muglaspor"}, {2004, 0, "Oyak Renaultspor"}, {2004, 0, "Pendikspor"}, {2004, 0, "Nazilli Belediyespor"},
    {2004, 0, "Izmirspor"}, {2004, 0, "Marmaris Bld. Gen\347likspor"}, {2004, 0, "Bucaspor"},
    {2004, 0, "Bursa Merinosspor A.S."}, {2004, 0, "Yildirim Bosnaspor"}, {2004, 0, "K\374\347\374kk\366yspor"},
    {2004, 0, "Aydinspor"}, {2004, 0, "G\366ztepe A.S."}, {2004, 0, "\307orluspor"}, {2004, 1, "Orduspor"},
    {2004, 1, "Ey\374pspor"}, {2004, 1, "MKE Kirikkalespor"}, {2004, 1, "Eskisehirspor"},
    {2004, 1, "Kardemir Demir-\307elik Karab\374kspor"}, {2004, 1, "Yalovaspor"}, {2004, 1, "Zonguldakspor"},
    {2004, 1, "\307ankiri Belediyespor"}, {2004, 1, "Darica Gen\347lerbirligi"}, {2004, 1, "Kartalspor"},
    {2004, 1, "Maltepespor"}, {2004, 1, "Anadolu \334sk\374dar 1908 Spor"}, {2004, 1, "Ankara Demirspor"},
    {2004, 1, "Bulancakspor"}, {2004, 1, "Sekerspor"}, {2004, 2, "Gaziantep B\374y\374ksehir Belediyespor"},
    {2004, 2, "Siirt JETPAspor"}, {2004, 2, "Tarsus Idman Yurdu"}, {2004, 2, "Adiyamanspor"},
    {2004, 2, "Adana Demirspor"}, {2004, 2, "Hatayspor"}, {2004, 2, "Sanliurfa Belediyespor"},
    {2004, 2, "Sanliurfaspor"}, {2004, 2, "Cizrespor"}, {2004, 2, "Erzurumspor"}, {2004, 2, "Batman Petrolspor"},
    {2004, 2, "Aksarayspor"}, {2004, 2, "Kahramanmarasspor"}, {2004, 2, "Erzincanspor"}, {2004, 2, "Karamanspor"},
};

static int real_group(int season, uint32_t club)
{
    for (size_t i = 0; i < sizeof REAL_GROUPS / sizeof REAL_GROUPS[0]; i++)
        if (REAL_GROUPS[i].season == season && !strncmp(season_english_field(club, 4u), REAL_GROUPS[i].name, 51))
            return REAL_GROUPS[i].group;
    return -1;
}

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int groups_on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_TURKISH_GROUPS") && !strcmp(getenv("RECOMP_TURKISH_GROUPS"), "off");
    return !off && season_code_on();
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t game_malloc(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(F_MALLOC, 1, a);
    if (rt_unwinding || !readable(p)) return 0;
    memset(g_mem + p, 0, size);
    return p;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (p) call_cdecl(F_FREE, 1, a);
}

static uint32_t record_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t comps = rd32(g_mem, COMPS);
    if (id < 0 || !readable(comps)) return 0;
    return comps + (uint32_t)id * COMP_SIZE;
}

static uint32_t object_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || id >= slots || !readable(table)) return 0;
    uint32_t o = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(o) ? o : 0;
}

static void vcall(uint32_t obj, uint32_t slot)
{
    if (readable(obj) && !rt_unwinding) call_this(rd32(g_mem, rd32(g_mem, obj) + slot), obj, 0, NULL);
}

/* The club rows of the table (national teams excluded). */
static int club_count(void)
{
    int n = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);
    return n > 0 ? n : 0;
}

static uint32_t club_at(int i) { return rd32(g_mem, CLUBS) + (uint32_t)i * CLUB_SIZE; }

static uint32_t group_record(int k) { return record_of(KEY_G1 + 4u * (uint32_t)k); }

/* The clubs of Category B in each of the five groups G1 to G5 (club +0x60). */
static void group_counts(int counts[5])
{
    uint32_t b = record_of(KEY_B), g[5];
    for (int k = 0; k < 5; k++) {
        g[k] = group_record(k);
        counts[k] = 0;
    }
    if (!b) return;
    for (int i = 0, n = club_count(); i < n; i++) {
        uint32_t club = club_at(i);
        if (rd32(g_mem, club + CLUB_DIVISION) != b) continue;
        uint32_t tag = rd32(g_mem, club + CLUB_GROUP);
        for (int k = 0; k < 5; k++)
            if (tag && tag == g[k]) counts[k]++;
    }
}

/* The three group rows of the data (Summer 2002), by name, or 0 (Q16: the form needs them). Read each time: the
 * loader frees and allocates the record table again for each database, so a kept pointer could name another row. */
static int group_rows(uint32_t tag[GROUPS])
{
    uint32_t comps = rd32(g_mem, COMPS), count = rd32(g_mem, COMP_COUNT);
    for (int k = 0; k < GROUPS; k++) tag[k] = 0;
    for (uint32_t i = 0; readable(comps) && i < count && i < 4096u; i++) {
        uint32_t r = comps + i * COMP_SIZE;
        for (int k = 0; k < GROUPS; k++)
            if (!tag[k] && !strncmp(season_english_field(r, 4u), GROUP_NAMES[k], 52)) tag[k] = r;
    }
    return tag[0] && tag[1] && tag[2];
}

static uint32_t scanned[GROUPS];     /* the rows of the last season_tur_groups_scan, or 0 */

void season_tur_groups_scan(void)
{
    uint32_t tag[GROUPS];
    int on = groups_on() && group_rows(tag);
    for (int k = 0; k < GROUPS; k++) scanned[k] = on ? tag[k] : 0;
}

int season_tur_groups_tagged(uint32_t club)
{
    if (!scanned[0] || !readable(club)) return 0;
    uint32_t t = rd32(g_mem, club + CLUB_GROUP);
    return t && (t == scanned[0] || t == scanned[1] || t == scanned[2]);
}

/* 1 when the clubs make three groups: none in G4 or G5, G1 to G3 each from MIN_GROUP to MAX_GROUP. */
static int clubs_form(void)
{
    int c[5];
    group_counts(c);
    if (c[3] || c[4]) return 0;
    for (int k = 0; k < GROUPS; k++)
        if (c[k] < MIN_GROUP || c[k] > MAX_GROUP) return 0;
    return 1;
}

/* 1 when the TurSecondB object plays the three-group form: the data has the three group rows, and the object has
 * its two stage slots or (at construction) the clubs make three groups. */
static int form(uint32_t obj)
{
    uint32_t tag[GROUPS];
    if (!groups_on() || !readable(obj) || rd32(g_mem, obj) != TSB_VTABLE || !group_rows(tag)) return 0;
    uint32_t slots = rd32(g_mem, obj + OBJ_STAGE_COUNT);
    if (slots == FORM_SLOTS) return 1;
    return slots == CLASS_SLOTS && clubs_form();
}

/* ---- 0.7.4 slice 17b: the form of the season (season_tur_b_plan.h) */

static int rules_on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_TURKISH_B") && !strcmp(getenv("RECOMP_TURKISH_B"), "off");
    return !off && season_code_on() && season_game_changes() && season_changing_rules();
}

/* The season of the row that an edition plays, 0 for none. */
static int row_season(int year)
{
    int s = season_rules_last_season(year, FILE_B);
    return s > 0 && season_rules_find(s, FILE_B, 0) ? s : 0;
}

static const TurBForm *form_of_year(int year)
{
    int s = rules_on() ? row_season(year) : 0;
    return s ? season_tur_b_form(s) : NULL;
}

static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + OBJ_YEAR); }

/* The stage count that the settle leaves (+0x30 + 1 after the last phase), or the zones' 2. */
static int settled_slots(const TurBForm *f)
{
    int first[TUR_B_PHASES], last[TUR_B_PHASES], n = season_tur_b_phases(f, first, last);
    return n ? last[n - 1] + 1 : f->groups - 1;
}

/* The form that the object plays now, or NULL (the class's form, or the three groups of Summer 2002). +0x2c tells it: 11
 * is the class's (or the settled count of five groups and their stages, whose tables are the class's five), 2 the zones'
 * (or Summer 2002's in a save of an earlier build). */
static const TurBForm *engine(uint32_t obj)
{
    if (!readable(obj) || rd32(g_mem, obj) != TSB_VTABLE) return NULL;
    const TurBForm *f = form_of_year(year_of(obj));
    if (!f) return NULL;
    uint32_t slots = rd32(g_mem, obj + OBJ_STAGE_COUNT);
    if (slots == CLASS_SLOTS &&
        (settled_slots(f) != (int)CLASS_SLOTS || (int16_t)rd16(g_mem, obj + OBJ_CLUBS) == 10))
        return NULL;                    /* also a save of an earlier build in 2005/06 or 2008/09: groups of 10 */
    if (slots == FORM_SLOTS && f->kind != TUR_B_ZONES) {
        /* Also the settled count of the drawn knockout (slot 1, a Cup_Stage), or of a first phase that stopped after one
         * tie. In Summer 2002's three groups slot 1 is Group C, a League_Stage. */
        uint32_t arr = rd32(g_mem, obj + OBJ_STAGES);
        uint32_t st = (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) == 1 && readable(arr) ? rd32(g_mem, arr + 4u) : 0;
        if (!readable(st) || g_mem[st + STAGE_TYPE] != 1) return NULL;
    }
    return f;
}

/* 1 while the later stages of the object's season are open. */
static int live(uint32_t obj)
{
    return engine(obj) && rd32(g_mem, obj + OBJ_STAGE_COUNT) == TUR_B_LIVE;
}

/* The group tables of the object's form, 5 for the class's. */
static int groups_now(uint32_t obj)
{
    const TurBForm *f = engine(obj);
    return f ? f->groups : form(obj) ? GROUPS : TABLES;
}

/* 1 when the object plays a form other than the class's own. */
static int other_form(uint32_t obj) { return engine(obj) || form(obj); }

/* The stage array holds at least `slots` slots (a load allocates +0x2c of them). */
static int ensure_room(uint32_t obj, int slots)
{
    uint32_t arr = rd32(g_mem, obj + OBJ_STAGES);
    uint32_t have = readable(arr) && rt_is_block(arr) ? rt_block_size(arr) : 0;
    if (have >= 4u * (uint32_t)slots) return 1;
    uint32_t grown = game_malloc(4u * (uint32_t)slots);
    if (!grown) return 0;
    if (have) memcpy(g_mem + grown, g_mem + arr, have);
    wr32(g_mem, obj + OBJ_STAGES, grown);
    if (have) game_free(arr);
    return !rt_unwinding;
}

static uint32_t stage_of(uint32_t obj, int slot)
{
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
    if (!readable(stages) || slot < 0 || (uint32_t)slot >= rd32(g_mem, obj + OBJ_STAGE_COUNT)) return 0;
    uint32_t st = rd32(g_mem, stages + 4u * (uint32_t)slot);
    return readable(st) ? st : 0;
}

/* The group tables: own, slot 0 on (0 for a slot that is not built). Returns the count. */
static int tables_of(uint32_t obj, uint32_t out[TABLES])
{
    int n = groups_now(obj);
    out[0] = obj;
    for (int k = 1; k < TABLES; k++)
        out[k] = k < n && (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) >= k - 1 ? stage_of(obj, k - 1) : 0;
    return n;
}

static int table_clubs(uint32_t t) { return t ? (int16_t)rd16(g_mem, t + OBJ_CLUBS) : 0; }

static uint32_t row_club(uint32_t t, int i)
{
    return rd32(g_mem, rd32(g_mem, t + OBJ_TABLE) + (uint32_t)i * ROW_SIZE);
}

/* The places of group k (0 the own table): one up and two down in the three groups of Summer 2002. STAGES: the class's
 * places to the promotion group (+0xbf, status 1) and none down before the classification groups. */
static void set_places(uint32_t obj, uint32_t t, int k)
{
    const TurBForm *f = engine(obj);
    int stages = f && f->kind == TUR_B_STAGES;
    g_mem[t + UP] = (uint8_t)(!f ? 1 : stages ? 0 : f->top[k]);
    g_mem[t + UP_PLAYOFF] = (uint8_t)(stages ? f->top[k] : 0);
    g_mem[t + DOWN_PLAYOFF] = 0;
    g_mem[t + DOWN] = (uint8_t)(!f ? 2 : stages ? 0 : f->down[k]);
}

static const char LETTER[TABLES] = {'A', 'B', 'C', 'D', 'E'};

/* The log of a season's groups (tests/seasons/turkish_groups_run.py reads it): one line a group with its clubs. */
static void log_groups(uint32_t obj)
{
    uint32_t t[TABLES];
    int g = tables_of(obj, t), year = (int16_t)rd16(g_mem, obj + 0x40u);
    for (int k = 0; k < g; k++) {
        fprintf(stderr, "recomp: turkish groups: %d/%02d Group %c: %d clubs:", year, (year + 1) % 100, LETTER[k],
                table_clubs(t[k]));
        for (int i = 0; i < table_clubs(t[k]); i++)
            fprintf(stderr, "%s %.51s", i ? ";" : "", win_str(row_club(t[k], i) + 4u));
        fprintf(stderr, "\n");
    }
}

/* ---- the first season: the Summer 2002 tags to G1 to G3 */

/* TurFirst::create_table 0x8fddc0 (thiscall, the wrap below): in the first season (+0x40 is the start year, the compare at
 * 0x8fddce) the original moves the clubs of G1 to G5 into Category B. Before it, with the three tag rows in the
 * data, each tagged club in G1 to G5, the Lower Division, Category B or no division goes to G1, G2 or G3. The club
 * moves of a season game keep no tagged club in another division (season_tur_groups_tagged in season_clubs.c). A
 * tagged club that is still in another division stays, its tag cleared, and untagged clubs of G1 to G5 fill its
 * place (a net, logged; turkish_groups_run.py fails when it acts); the other untagged clubs of G1 to G5 go to the
 * Lower Division (+0x60 cleared). */
/* 0.7.4 slice 17b: a new game in a season with a form. Each club of the season's list, outside the Premier Division and
 * Category A, goes to the division of its real group, and every other club of the third tier to the Lower Division (L28:
 * no club that did not play there). A season with no list (from 2027/28) keeps the clubs of the data, the first of each
 * group, up to the form's size. */
static int start_groups(int year)
{
    const TurBForm *f = form_of_year(year);
    if (!f) return 0;
    uint32_t lower = record_of(KEY_LOWER), b = record_of(KEY_B), prm = record_of(KEY_PRM), a = record_of(KEY_A), g[TABLES];
    uint32_t tag[GROUPS];
    group_rows(tag);
    for (int k = 0; k < TABLES; k++) g[k] = group_record(k);
    if (!lower || !b || !prm || !a || !g[0] || !g[4]) return 0;
    uint32_t nation = 0;
    int in[TABLES] = {0}, out = 0, n = club_count(), season = row_season(year), listed = season_tur_b_listed(season);
    for (int i = 0; i < n && !nation; i++)
        if (rd32(g_mem, club_at(i) + CLUB_DIVISION) == prm) nation = rd32(g_mem, club_at(i) + CLUB_NATION);
    for (int i = 0; i < n; i++) {
        uint32_t club = club_at(i), div = rd32(g_mem, club + CLUB_DIVISION);
        int here = div && div == b, k = -1;
        for (int j = 0; j < TABLES; j++) here |= div && div == g[j];
        for (int j = 0; j < GROUPS; j++) here |= div && div == tag[j];
        if (listed && rd32(g_mem, club + CLUB_NATION) == nation && div != prm && div != a)
            k = season_tur_b_group_of(season, season_english_field(club, 4u));
        for (int j = 0; !listed && here && k < 0 && j < f->groups; j++)
            if (in[j] < f->size[j]) k = j;
        if (k >= 0 && k < f->groups && in[k] < TUR_B_MAX_GROUP) {
            wr32(g_mem, club + CLUB_DIVISION, g[k]);
            wr32(g_mem, club + CLUB_GROUP, 0);
            in[k]++;
        } else if (here) {
            wr32(g_mem, club + CLUB_DIVISION, lower);
            wr32(g_mem, club + CLUB_GROUP, 0);
            out++;
        }
    }
    for (int k = 0; k < f->groups; k++)
        fprintf(stderr, "recomp: turkish groups: %d/%02d Group %c: %d clubs of the real %d\n", year, (year + 1) % 100,
                LETTER[k], in[k], f->size[k]);
    fprintf(stderr, "recomp: turkish groups: %d clubs of the third tier's data go to the Lower Division\n", out);
    return 1;
}

void o_008fddc0(void);
RT_WRAP(008fddc0, tur_first_table)
{
    uint32_t self = cpu.ecx;
    if ((int16_t)rd16(g_mem, self + 0x40u) == (int)rt_season_year && start_groups((int)rt_season_year)) {
        cpu.ecx = self;
        o_008fddc0();
        return;
    }
    if (!groups_on() || (int16_t)rd16(g_mem, self + 0x40u) != (int)rt_season_year) {
        o_008fddc0();
        return;
    }
    uint32_t tag[GROUPS];
    group_rows(tag);
    uint32_t lower = record_of(KEY_LOWER), b = record_of(KEY_B), g[5];
    for (int k = 0; k < 5; k++) g[k] = group_record(k);
    int tagged[GROUPS] = {0, 0, 0}, n = club_count();
    for (int i = 0; tag[0] && tag[1] && tag[2] && i < n; i++) {
        uint32_t t = rd32(g_mem, club_at(i) + CLUB_GROUP);
        for (int k = 0; k < GROUPS; k++)
            if (t == tag[k]) tagged[k]++;
    }
    int on = lower && b && g[0] && g[4];
    for (int k = 0; k < GROUPS; k++)
        if (!tag[k] || tagged[k] < MIN_GROUP) on = 0;
    if (!on) {
        o_008fddc0();
        return;
    }
    int in[GROUPS] = {0, 0, 0}, out = 0, kept = 0, filled = 0, nspare = 0;
    static int spare[4096];             /* untagged clubs of the five groups, in the order of the club table */
    for (int i = 0; i < n; i++) {
        uint32_t club = club_at(i), div = rd32(g_mem, club + CLUB_DIVISION), t = rd32(g_mem, club + CLUB_GROUP);
        int k = t == tag[0] ? 0 : t == tag[1] ? 1 : t == tag[2] ? 2 : -1;
        int in_groups = 0, in_row = -1;
        for (int j = 0; j < 5; j++)
            if (div && div == g[j]) in_groups = 1;
        for (int j = 0; j < GROUPS; j++)
            if (div && div == tag[j]) in_row = j;   /* the club moves of a season game place listed clubs there */
        if (k < 0) k = in_row;
        if (k >= 0) {
            if ((!div || div == lower || div == b || in_groups || in_row >= 0) && in[k] < MAX_GROUP) {
                wr32(g_mem, club + CLUB_DIVISION, g[k]);
                in[k]++;
            } else {
                /* A full group (MAX_GROUP) or another division. No object plays a group row, and a club left in G4
                 * or G5 would end the form (clubs_form), so such a club goes to the Lower Division. */
                if (in_row >= 0 || in_groups) wr32(g_mem, club + CLUB_DIVISION, lower);
                kept++;
            }
            wr32(g_mem, club + CLUB_GROUP, 0);
        } else if (in_groups && nspare < 4096) {
            spare[nspare++] = i;
        }
    }
    /* A group short of its tagged count (a tagged club that stays in another division) takes untagged clubs of the
     * five groups, the group with the most places left first; the others go to the Lower Division. */
    for (int s = 0; s < nspare; s++) {
        uint32_t club = club_at(spare[s]);
        int best = -1;
        for (int k = 0; k < GROUPS; k++)
            if (in[k] < tagged[k] && in[k] < MAX_GROUP && (best < 0 || tagged[k] - in[k] > tagged[best] - in[best]))
                best = k;
        wr32(g_mem, club + CLUB_DIVISION, best >= 0 ? g[best] : lower);
        wr32(g_mem, club + CLUB_GROUP, 0);
        if (best >= 0) {
            in[best]++;
            filled++;
        } else {
            out++;
        }
    }
    fprintf(stderr, "recomp: turkish groups: three groups of %d, %d and %d clubs; %d tagged clubs stay in another "
            "division, %d clubs of the five groups fill their places, %d go to the Lower Division\n", in[0], in[1],
            in[2], kept, filled, out);
    o_008fddc0();
}

/* ---- TurSecondB in the three-group form */

static int stage_size;              /* the clubs of the group that create_group_stage builds, 0 outside it */

static int group_size(int k)
{
    int c[5];
    group_counts(c);
    return c[k];
}

/* create_table 0x9002c0: the count store 0x9002d2 and the table's bytes 0x9002cd (tools/recomp/tur_groups.py). */
uint32_t rt_tur_table_clubs(uint32_t obj, uint32_t original)
{
    if (!other_form(obj)) {
        /* The class's own form after a form with other groups: 2006/07 kept the 20 matches of the 11 clubs of 2005/06, so its
         * own group of 10 was never complete, no later stage came and no club went up or down. 0x687453 counts it again. */
        if (rules_on()) wr16(g_mem, obj + OBJ_MATCHES, 0xffffu);
        return original;
    }
    uint32_t n = (uint32_t)group_size(0);
    /* The class never writes +0xa7 (no store in 0x8ff4c0..0x901c70); a class that changes its count resets it, as
     * GerRegional::create_table at 0x5dd815, so the new count resets it here. */
    if (n != rd16(g_mem, obj + OBJ_CLUBS)) wr16(g_mem, obj + OBJ_MATCHES, 0xffffu);
    return n;
}

uint32_t rt_tur_table_bytes(uint32_t obj, uint32_t original)
{
    return other_form(obj) ? (uint32_t)group_size(0) * ROW_SIZE : original;
}

/* create_group_stage 0x900780: the club array 0x900812, the two compares 0x90089d and 0x900932, the stage's count
 * 0x9009e4. */
uint32_t rt_tur_stage_clubs(uint32_t obj, uint32_t original)
{
    (void)obj;
    return stage_size > 0 ? (uint32_t)stage_size : original;
}

uint32_t rt_tur_stage_bytes(uint32_t obj, uint32_t original)
{
    (void)obj;
    return stage_size > 0 ? 4u * (uint32_t)stage_size : original;
}

/* create_group_stage 0x900780 (thiscall (slot), ret 4): slot 0 is Group B (G2), slot 1 Group C (G3). Slots 2 and 3
 * are not built; after a load the array holds only the saved slots (League::load 0x688e3a..0x688e5b), so a slot past
 * the block is not written. After slot 1 the stage count is 2. */
void o_00900780(void);
RT_WRAP(00900780, tur_group_stage)
{
    uint32_t self = cpu.ecx;
    int slot = (int8_t)(rt_arg(0) & 0xff);
    if (!other_form(self)) {
        o_00900780();
        return;
    }
    int g = groups_now(self);
    uint32_t stages = rd32(g_mem, self + OBJ_STAGES);
    if (slot >= g - 1 || slot < 0) {
        uint32_t room = readable(stages) && rt_is_block(stages) ? rt_block_size(stages) / 4u : FORM_SLOTS;
        if (readable(stages) && slot >= 0 && (uint32_t)slot < room) wr32(g_mem, stages + 4u * (uint32_t)slot, 0);
        rt_ret_stdcall(0, 1);
        return;
    }
    stage_size = group_size(slot + 1);
    o_00900780();
    stage_size = 0;
    if (rt_unwinding) return;
    uint32_t st = readable(stages) ? rd32(g_mem, stages + 4u * (uint32_t)slot) : 0;
    if (readable(st)) set_places(self, st, slot + 1);
    if (slot == g - 2) {
        if (!engine(self)) wr32(g_mem, self + OBJ_STAGE_COUNT, FORM_SLOTS);
        log_groups(self);
    }
}

/* set_up_rules 0x900460 (thiscall): the class sets 0 up, 2 to the promotion group (+0xbf) and 0 down
 * (0x9004a0..0x9004b4). A group of the form: the winner up, two down. */
void o_00900460(void);
static void note_shape(uint32_t self);

/* The stage count of the edition that begins (+0x30 is -1: a new object, 0x8ff52a, or start_new_season, 0x900566). */
static int groups_ok(const TurBForm *f)
{
    int c[5];
    group_counts(c);
    for (int k = 0; k < TABLES; k++)
        if (k < f->groups ? c[k] < MIN_GROUP || c[k] > TUR_B_MAX_GROUP : c[k] != 0) return 0;
    return 1;
}

static void prepare(uint32_t obj)
{
    if (!readable(obj) || rd32(g_mem, obj) != TSB_VTABLE || (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) != -1 || !rules_on())
        return;
    const TurBForm *f = form_of_year(year_of(obj));
    int ok = f && groups_ok(f);
    if (f && !ok) {
        /* The deal and the new game give each club a group of the form, so this must never act: the clubs go to the groups
         * in turn, and the log names it. */
        int c[5], n = 0;
        group_counts(c);
        fprintf(stderr, "recomp: turkish groups: FAULT: %d: groups of %d, %d, %d, %d and %d clubs do not make the season's "
                        "form\n", year_of(obj), c[0], c[1], c[2], c[3], c[4]);
        for (int i = 0, m = club_count(); i < m; i++)
            if (rd32(g_mem, club_at(i) + CLUB_DIVISION) == record_of(KEY_B))
                wr32(g_mem, club_at(i) + CLUB_GROUP, group_record(n++ % f->groups));
        ok = groups_ok(f);
    }
    int slots = !ok ? (int)CLASS_SLOTS : f->kind == TUR_B_ZONES ? (int)FORM_SLOTS : TUR_B_LIVE;
    if (!ok && rd32(g_mem, obj + OBJ_STAGE_COUNT) == FORM_SLOTS && form(obj)) return;   /* Summer 2002's three groups */
    if (!ensure_room(obj, TUR_B_LIVE)) return;
    wr32(g_mem, obj + OBJ_STAGE_COUNT, (uint32_t)slots);
}

RT_WRAP(00900460, tur_group_rules)
{
    uint32_t self = cpu.ecx;
    prepare(self);
    if (rt_unwinding) return;
    cpu.ecx = self;
    o_00900460();
    if (rt_unwinding) return;
    note_shape(self);
    if (!other_form(self)) return;
    set_places(self, self, 0);
}

/* 0.7.4 slice 17, item X09: the notes of the format-row check (season_shape.h) where the class plays the season's real
 * kind, in a season game with changing rules on. The class's form is the real one of the rows of five groups of 10 and
 * a promotion group (2001/02, 2006/07, 2007/08): first-stage groups, a promotion group and classification groups, and a
 * knockout play-off of 8 for one more place, which TurSecondB::create_play_off_stage 0x901040 makes of the promotion
 * group's rows of status 1 (at most 8, 0x901095) and the first row of each of the five classification groups (slots 5
 * to 9, 0x901115..0x9011a4): a Cup_Stage of 8 (push 8 at 0x901202) in slot 10 (+0x28 at 0x90121e). Its +0xbf of 2 is the
 * two clubs of each group that go to the promotion group (0x9004a0..0x9004b4), not a play-off, so the ladder note
 * replaces it. The three-group form plays the rows of three regional groups (2002/03 to 2004/05: the group winners go
 * up, no play-off): zones. Any other season keeps no note: the class's form is not the real one (item S11). */
static void note_shape(uint32_t self)
{
    if (!season_shape_on() || !season_changing_rules() || !readable(self) || rd32(g_mem, self) != TSB_VTABLE) return;
    int year = (int16_t)rd16(g_mem, self + 0x40), s = season_rules_last_season(year, "tur_second_b");
    const SeasonRule *r = s ? season_rules_find(s, "tur_second_b", 0) : NULL;
    const char *f = r ? r->format_text : NULL;
    if (!f) return;
    const TurBForm *e = engine(self);
    if (e && rd32(g_mem, self + OBJ_STAGE_COUNT) != CLASS_SLOTS) {
        char text[96];
        season_shape_structure(self, s, e->kind == TUR_B_ZONES ? "zones" : "groups");
        /* F463: the three regional groups of 2002/03 to 2004/05 have no play-off (the group winners go up): no ladder
         * piece, where the note said "ladder:0" and the key differed from the row's "zones". */
        if (season_tur_b_ladder(e) > 0) season_shape_ladder(self, s, season_tur_b_ladder(e));
        season_tur_b_text(e, text, sizeof text);
        season_shape_form(self, s, *text ? text : NULL);
        return;
    }
    if (form(self)) {
        if (strstr(f, "group winners promoted") && !strstr(f, "play-off")) season_shape_structure(self, s, "zones");
        return;
    }
    /* The class's five groups of 10: 2001/02, 2006/07, 2007/08. 2005/06 (51 clubs, a knockout of 16), 2008/09 (54 clubs)
     * and 2009/10 (four groups) are other forms (item S11). */
    if (!strstr(f, "promotion group") || !r->split_text || strncmp(r->split_text, "5 groups of 10", 14)) return;
    /* The object plays the class form: its 11 stage slots (+0x2c 0xb, set at 0x8ff52d before the constructor's
     * set_up_rules call at 0x8ff541; start_new_season 0x900500 keeps it), whose create_group_stage 0x900780 stops
     * (tur_second_b.cpp 695, 0x900961) unless each of the five groups holds 10 clubs. */
    if ((int32_t)rd32(g_mem, self + OBJ_STAGE_COUNT) != (int32_t)CLASS_SLOTS) return;
    season_shape_structure(self, s, "groups");
    season_shape_ladder(self, s, 8);
}

/* create_schedule 0x8ff7e0 (thiscall (stage, &count, &code, &flag), ret 0x10): stage -1 (the own table, 18 dates
 * from 13 August), slots 0 to 3 (stage 0 has 22) and the later stages (stage 4, the promotion group: 18 dates in
 * the spring). A group of n clubs of the form plays 2 (n - 1) rounds (2 n for an odd n): the dates of stage -1,
 * then those of stage 4, up to that count. The other outputs stay those of the call for the stage. */
static int in_schedule;

void o_008ff7e0(void);
RT_WRAP(008ff7e0, tur_group_schedule)
{
    uint32_t self = cpu.ecx, count_at = rt_arg(1);
    int stage = (int8_t)(rt_arg(0) & 0xff);
    if (in_schedule || stage < -1 || !other_form(self) || stage >= groups_now(self) - 1) {
        o_008ff7e0();
        return;
    }
    o_008ff7e0();
    if (rt_unwinding) return;
    uint32_t first = cpu.eax, saved_eax = cpu.eax;
    int n = group_size(stage + 1);
    int need = season_tur_b_rounds(n);
    const TurBForm *f = engine(self);
    /* The first stage of STAGES plays in the autumn: 18 dates, or stage 0's 22 (the same weeks with midweek dates) for a
     * group of 11 or 12. The others play on to the spring, from stage 0's 22 for a group of 19 or 20 (38 rounds). */
    int stages_kind = f && f->kind == TUR_B_STAGES, long_autumn = need > 36 || (stages_kind && need > 18);
    uint32_t scratch = game_malloc(16);
    if (!scratch || !readable(count_at)) {
        cpu.eax = saved_eax;
        return;
    }
    in_schedule = 1;
    uint32_t a[4] = {long_autumn ? 0u : 0xffffffffu, scratch, scratch + 4u, scratch + 8u};
    uint32_t autumn = call_this(F_SCHEDULE, self, 4, a);
    int na = rt_unwinding ? 0 : (int16_t)rd16(g_mem, scratch);
    uint32_t b[4] = {4u, scratch, scratch + 4u, scratch + 8u};
    uint32_t spring = rt_unwinding ? 0 : call_this(F_SCHEDULE, self, 4, b);
    int nb = rt_unwinding ? 0 : (int16_t)rd16(g_mem, scratch);
    in_schedule = 0;
    if (rt_unwinding) return;
    if (stages_kind) nb = 0;
    uint32_t dates = need >= 2 && readable(autumn) && readable(spring) && na + nb >= need
                         ? game_malloc((uint32_t)need * DATE_SIZE) : 0;
    if (dates) {
        for (int i = 0; i < need; i++) {
            uint32_t from = i < na ? autumn + (uint32_t)i * DATE_SIZE : spring + (uint32_t)(i - na) * DATE_SIZE;
            memcpy(g_mem + dates + (uint32_t)i * DATE_SIZE, g_mem + from, DATE_SIZE);
        }
        game_free(first);
        wr16(g_mem, count_at, (uint16_t)need);
    } else {
        fprintf(stderr, "recomp: turkish groups: no dates for %d clubs (stage %d: %d and %d), the class's kept\n", n,
                stage, na, nb);
    }
    game_free(autumn);
    game_free(spring);
    game_free(scratch);
    if (rt_unwinding) return;
    cpu.eax = dates ? dates : saved_eax;
}

/* set_predicted_positions 0x901950 (thiscall): the class reads slots 0 to 3 (five tables of 10). Another form: each table
 * sorted by strength, its club i (0 the best) gets position g i + 1 of g tables (as the class with 5, and PorSecondB's
 * 0x7d2cd0 with 3, which the three groups of Summer 2002 use). */
void o_00901950(void);
RT_WRAP(00901950, tur_group_positions)
{
    uint32_t self = cpu.ecx, t[TABLES], stats;
    if (!other_form(self)) {
        o_00901950();
        return;
    }
    if (!engine(self)) {
        call_this(F_POSITIONS3, self, 0, NULL);
        if (rt_unwinding) return;
        rt_ret_stdcall(0, 0);
        return;
    }
    int g = tables_of(self, t);
    stats = rd32(g_mem, self + OBJ_STATS);
    uint32_t list = readable(stats) ? game_malloc(4u * TUR_B_MAX_GROUP) : 0;
    for (int k = 0; list && k < g && !rt_unwinding; k++) {
        int n = table_clubs(t[k]);
        if (n > TUR_B_MAX_GROUP) n = TUR_B_MAX_GROUP;
        for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, row_club(t[k], i));
        uint32_t q[4] = {list, (uint32_t)n, 4u, F_BY_STRENGTH};
        if (n > 1) call_cdecl(F_QSORT, 4, q);
        for (int i = 0; i < n && !rt_unwinding; i++) {
            uint32_t a[2] = {rd32(g_mem, list + 4u * (uint32_t)i), (uint32_t)(g * i + 1)};
            call_this(F_SET_POSITION, stats, 2, a);
        }
    }
    if (rt_unwinding) return;
    game_free(list);
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

/* get_club_array 0x901800 (thiscall (&clubs, &count), ret 8): the class gives 50 clubs of five tables. Another form: the
 * clubs of its tables in that order. */
void o_00901800(void);
RT_WRAP(00901800, tur_group_club_array)
{
    uint32_t self = cpu.ecx, out = rt_arg(0), count_at = rt_arg(1);
    if (!other_form(self)) {
        o_00901800();
        return;
    }
    uint32_t t[TABLES];
    int g = tables_of(self, t), total = 0;
    for (int k = 0; k < g; k++) total += table_clubs(t[k]);
    uint32_t list = game_malloc(4u * (uint32_t)(total > 0 ? total : 1));
    if (rt_unwinding) return;
    int n = 0;
    for (int k = 0; list && k < g; k++)
        for (int i = 0; i < table_clubs(t[k]); i++) wr32(g_mem, list + 4u * (uint32_t)n++, row_club(t[k], i));
    if (readable(out)) wr32(g_mem, out, list);
    if (readable(count_at)) wr16(g_mem, count_at, (uint16_t)(list ? n : 0));
    rt_ret_stdcall(list, 2);
}

/* record_final_positions 0x901ba0 (thiscall): as League's 0x68aa30 for each group table: a club of the division takes it as
 * its last division (+0x5b) and its place in its group (+0x5f). */
void o_00901ba0(void);
RT_WRAP(00901ba0, tur_group_final)
{
    uint32_t self = cpu.ecx;
    if (!other_form(self)) {
        o_00901ba0();
        return;
    }
    uint32_t t[TABLES], rec = rd32(g_mem, self + OBJ_RECORD);
    int g = tables_of(self, t);
    for (int k = 0; k < g; k++)
        for (int i = 0; i < table_clubs(t[k]); i++) {
            uint32_t club = row_club(t[k], i);
            if (rd32(g_mem, club + CLUB_DIVISION) != rec) continue;
            wr32(g_mem, club + CLUB_LAST, rec);
            g_mem[club + CLUB_POSITION] = (uint8_t)(i + 1);
        }
    rt_ret_stdcall(0, 0);
}

/* record_season_honours 0x901c60 (thiscall, a jump to slot 4's +0x30: the promotion group's table). Another form with a
 * promotion group: that group's +0x30, in the slot after the group tables. With none: League's 0x684640, as PorSecondB
 * (its North zone, the own table, is the record's table). */
void o_00901c60(void);
RT_WRAP(00901c60, tur_group_honours)
{
    uint32_t self = cpu.ecx;
    if (!other_form(self)) {
        o_00901c60();
        return;
    }
    const TurBForm *f = engine(self);
    uint32_t promo = f && f->kind == TUR_B_STAGES && (int32_t)rd32(g_mem, self + OBJ_STAGE_NOW) >= f->groups - 1
                         ? stage_of(self, f->groups - 1) : 0;
    if (promo) call_this(rd32(g_mem, rd32(g_mem, promo) + 0x30u), promo, 0, NULL);
    else call_this(F_HONOURS, self, 0, NULL);
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

static void forward(uint32_t fn, int nargs)
{
    uint32_t self = cpu.ecx, a[10];
    for (int i = 0; i < nargs; i++) a[i] = rt_arg(i);
    uint32_t r = call_this(fn, self, nargs, a);
    if (rt_unwinding) return;
    rt_ret_stdcall(r, nargs);
}

/* update_staff_records_for_status 0x9012d0 (thiscall (club, status, stage, ...), ret 0x18): the class marks the qualifiers
 * of the group stages (0x9012e2..0x901307, event 0x458) and reads fixed slots and tags for the later ones. A form with
 * no promotion group: League's for the groups. The later stages of any other form: nothing (the settle reads them). */
void o_009012d0(void);
RT_WRAP(009012d0, tur_group_staff)
{
    uint32_t self = cpu.ecx;
    if (!other_form(self)) {
        o_009012d0();
        return;
    }
    const TurBForm *f = engine(self);
    int stage = (int8_t)(rt_arg(2) & 0xff);
    if (f && stage >= f->groups - 1 && rd32(g_mem, self + OBJ_STAGE_COUNT) != CLASS_SLOTS) {
        rt_ret_stdcall(0, 6);
        return;
    }
    if (f && f->kind == TUR_B_STAGES) {
        o_009012d0();
        return;
    }
    forward(F_STAFF, 6);
}

/* build_fate_news_text 0x9015f0 (ret 0x28): the promotion group and play-off texts of the class's stages. Another form:
 * Comp's. The group stages of a form with a promotion group keep the class's (below stage 4, 0x9017c2). */
void o_009015f0(void);
RT_WRAP(009015f0, tur_group_news)
{
    uint32_t self = cpu.ecx;
    const TurBForm *f = engine(self);
    if (!other_form(self) || (f && f->kind == TUR_B_STAGES && (int8_t)(rt_arg(2) & 0xff) < f->groups - 1)) {
        cpu.ecx = self;
        o_009015f0();
        return;
    }
    forward(F_NEWS, 10);
}

/* set_club_progress 0x901ac0 (thiscall (club, stage, three places), ret 0x14): the class's five groups (places p become
 * 5 p - 4, 0x901ad9..0x901af8) and its later stages. Another form of g groups: g p - (g - 1) for the group stages, the
 * places as they are for the later stages. Summer 2002's three groups: BelThird's (codes x 3 in stages -1 to 1). */
void o_00901ac0(void);
RT_WRAP(00901ac0, tur_group_progress)
{
    uint32_t self = cpu.ecx;
    if (!other_form(self)) {
        o_00901ac0();
        return;
    }
    const TurBForm *f = engine(self);
    if (!f) {
        forward(F_PROGRESS3, 5);
        return;
    }
    uint32_t club[1] = {rt_arg(0)}, stats = rd32(g_mem, self + OBJ_STATS);
    int stage = (int8_t)(rt_arg(1) & 0xffu), v[3];
    for (int i = 0; i < 3; i++) v[i] = (int)(rt_arg(2 + i) & 0xffu);
    uint32_t entry = readable(stats) ? call_this(F_STATS_ENTRY, stats, 1, club) : 0;
    if (rt_unwinding) return;
    for (int i = 0; i < 3 && readable(entry); i++)
        g_mem[entry + 0x73u + (uint32_t)i] =
            (uint8_t)(stage < f->groups - 1 && v[i] > 0 ? f->groups * v[i] - (f->groups - 1) : v[i]);
    rt_ret_stdcall(entry, 5);
}

/* ---- the later stages (0.7.4 slice 17b) */

static int fits(uint32_t obj, int days)
{
    int left = season_po_days_to_change(obj);
    return left >= 0 && days + MARGIN <= left;
}

static uint32_t at_slot(uint32_t obj, int slot)
{
    return slot >= 0 && slot <= (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) ? stage_of(obj, slot) : 0;
}

/* A table's clubs in place order (at most TUR_B_MAX_GROUP). */
static int order_of(uint32_t t, uint32_t *club) { return t ? season_po_order(t, club, TUR_B_MAX_GROUP) : 0; }

/* The dates of the second stage for n clubs: the last rounds of the 18 spring dates of stage 4 (14 January to 20 May,
 * 0x8ffc26..0x8ffdd4). *code is the stage's name code. */
static uint32_t spring_dates(uint32_t obj, int n, int stage, int *code)
{
    int need = season_tur_b_rounds(n);
    uint32_t scratch = game_malloc(16);
    if (!scratch) return 0;
    in_schedule = 1;
    uint32_t a[4] = {4u, scratch, scratch + 4u, scratch + 8u};
    uint32_t all = call_this(F_SCHEDULE, obj, 4, a);
    int have = rt_unwinding ? 0 : (int16_t)rd16(g_mem, scratch);
    uint32_t b[4] = {(uint32_t)stage, scratch, scratch + 4u, scratch + 8u};
    uint32_t own = rt_unwinding || stage == 4 ? 0 : call_this(F_SCHEDULE, obj, 4, b);
    in_schedule = 0;
    if (rt_unwinding) return 0;
    *code = (int16_t)rd16(g_mem, scratch + 4u);
    game_free(own);
    uint32_t dates = readable(all) && need >= 2 && have >= need ? game_malloc((uint32_t)need * DATE_SIZE) : 0;
    if (dates) memcpy(g_mem + dates, g_mem + all + (uint32_t)(have - need) * DATE_SIZE, (size_t)need * DATE_SIZE);
    game_free(all);
    game_free(scratch);
    return rt_unwinding ? 0 : dates;
}

/* A promotion group (places up and play-off, flags 3) or a classification group (one first place, the last `down` down,
 * flags 2) in a slot, as the class makes them (0x900bd5..0x900cd1, 0x900e28..0x900ed5). from is the table whose record the
 * clubs keep (0: none). class_stage gives the name code of the class's stage. */
static int make_group(uint32_t obj, int slot, const uint32_t *club, int n, int up, int po, int down, uint32_t from,
                      int class_stage)
{
    int code = 0, promo = !from;
    uint32_t dates = spring_dates(obj, n, class_stage, &code);
    uint32_t list = dates ? game_malloc(4u * (uint32_t)n) : 0, places = list ? game_malloc(4) : 0, sz[1] = {0xee};
    uint32_t st = places ? call_cdecl(F_NEW, 1, sz) : 0;
    if (rt_unwinding) return 0;
    if (readable(st)) {
        for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, club[i]);
        g_mem[places] = (uint8_t)up;
        g_mem[places + 1] = (uint8_t)po;
        g_mem[places + 2] = 0;
        g_mem[places + 3] = (uint8_t)down;
        uint32_t a[22] = {obj, (uint32_t)n, list, 2, rd32(g_mem, obj + OBJ_RECORD), dates, (uint32_t)season_tur_b_rounds(n),
                          g_mem[obj + OBJ_POINTS_CODES], g_mem[obj + OBJ_POINTS_CODES + 1u],
                          g_mem[obj + OBJ_POINTS_CODES + 2u], obj + OBJ_POINTS_CODES + 3u, places,
                          (uint32_t)(int16_t)year_of(obj), (uint32_t)slot, (uint32_t)code, 0x14, 1, 0, promo ? 3u : 2u,
                          0xffffffffu, 0, 2};
        st = call_this(F_LEAGUE_STAGE, st, 22, a);
    }
    if (rt_unwinding) return 0;
    game_free(dates);
    game_free(list);
    game_free(places);
    if (rt_unwinding || !readable(st)) return 0;
    for (int i = 0; from && i < table_clubs(st); i++) {
        uint32_t row = rd32(g_mem, st + OBJ_TABLE) + (uint32_t)i * ROW_SIZE;
        int at = season_po_row_of(from, rd32(g_mem, row));
        if (at < 0) continue;
        uint32_t old = rd32(g_mem, from + OBJ_TABLE) + (uint32_t)at * ROW_SIZE;
        memcpy(g_mem + row + 0xd, g_mem + old + 0xd, 42);
        g_mem[row + 0x11u] = g_mem[row + 0x1fu] = g_mem[row + 0x2du] = 0;
    }
    wr32(g_mem, rd32(g_mem, obj + OBJ_STAGES) + 4u * (uint32_t)slot, st);
    wr32(g_mem, obj + OBJ_STAGE_NOW, (uint32_t)slot);       /* only now: the save reads stages[0..+0x30] */
    return 1;
}

/* A drawn knockout of n clubs (8 or 16), one match a tie, extra time and penalties. The records are those of the
 * class's knockout (0x900112..0x90029d), with the dates from today. Only the final is at a neutral ground: the neutral
 * venue is the nation's national stadium (Stadium::set_fixture_venue 0x85c260, flag 4, with no check that it is free),
 * so the 8 ties of a first round at that venue were one stadium's 8 matches of one day. resolve_same_day_clash 0x5ae380
 * spread them over days 143 to 148 of 2006, past the draw of the next round on day 146. That draw waited for its
 * winners (Cup::draw_round 0x51c4e9) and kept the later rounds after it, so the rounds went a week on and the final
 * came on day 171, after the Turkish update day 170. The season change started 2006/07 with the final still in the
 * fixtures, and its result stopped at the box "league..cpp 3214" (F550; fan-out leg 2005 of the 0.8.12 release check).
 * The rounds before the final are at the home ground of the first club drawn in each tie. */
static int make_draw(uint32_t obj, int slot, const uint32_t *club, int n)
{
    int rounds = n == 16 ? 4 : n == 8 ? 3 : 0;
    if (!rounds || !fits(obj, KO_GAP * rounds)) return 0;
    static const uint16_t code[4] = {10, 120, 130, 150};        /* First Round, quarter-finals, semi-finals, final */
    uint32_t year = (uint32_t)(int16_t)year_of(obj);
    uint32_t table = game_malloc(ROUND_SIZE * (uint32_t)rounds), list = table ? game_malloc(4u * (uint32_t)n) : 0;
    if (!list) return 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t x = table + ROUND_SIZE * (uint32_t)r;
        wr16(g_mem, x + 7u, code[4 - rounds + r]);
        wr16(g_mem, x + 9u, (uint16_t)r);
        wr16(g_mem, x + 0xdu, 3);
        g_mem[x + 0x17u] = 5;
        wr16(g_mem, x + 0x18u, (uint16_t)(n >> r));
        wr16(g_mem, x + 0x1au, (uint16_t)(n >> (r + 1)));
        wr16(g_mem, x + 0x1cu, (uint16_t)(r ? 0 : n));
        season_playoffs_round_dates(table, r, KO_GAP * r + 1, KO_GAP * (r + 1), 1,
                                    r == rounds - 1 ? SEASON_PO_VENUE_NEUTRAL : SEASON_PO_VENUE_HOME, year);
        if (rt_unwinding) return 0;
    }
    for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, club[i]);
    uint32_t sz[1] = {0xb2}, st = call_cdecl(F_NEW, 1, sz);
    if (!rt_unwinding && readable(st)) {
        uint32_t a[15] = {obj, (uint32_t)n, list, (uint32_t)rounds, rd32(g_mem, obj + OBJ_RECORD), table, year,
                          (uint32_t)slot, 1, SEASON_PO_NAME_PLAYOFF, 0x14, 0, 0, 0, 0};
        call_this(F_CUP_STAGE, st, 15, a);
    }
    if (rt_unwinding) return 0;
    game_free(list);
    game_free(table);
    if (rt_unwinding || !readable(st)) return 0;
    wr32(g_mem, rd32(g_mem, obj + OBJ_STAGES) + 4u * (uint32_t)slot, st);
    uint32_t r0[1] = {0};
    call_this(F_SET_UP_ROUND, st, 1, r0);
    if (rt_unwinding) return 0;
    wr32(g_mem, obj + OBJ_STAGE_NOW, (uint32_t)slot);
    fprintf(stderr, "recomp: turkish groups: %d: knockout of %d drawn, one match a tie, the final at a neutral ground:",
            year_of(obj), n);
    for (int i = 0; i < n; i++) fprintf(stderr, "%s %.40s", i ? "," : "", win_str(club[i] + 4u));
    fprintf(stderr, "\n");
    return 1;
}

/* STAGES: the promotion group and the classification groups. */
static int build_groups(uint32_t obj, const TurBForm *f, int slot)
{
    uint32_t t[TABLES], promo[2 * TABLES + 2], c[TABLES][TUR_B_MAX_GROUP];
    int g = tables_of(obj, t), np = 0, n[TABLES];
    for (int k = 0; k < g; k++) {
        n[k] = order_of(t[k], c[k]);
        if (rt_unwinding || n[k] < f->top[k] + 2 || season_tur_b_rounds(n[k] - f->top[k]) > 18) return 0;
        for (int i = 0; i < f->top[k] && np < (int)(sizeof promo / sizeof promo[0]); i++) promo[np++] = c[k][i];
    }
    if (season_tur_b_rounds(np) > 18 || !make_group(obj, slot, promo, np, f->promo_up, f->promo_po, 0, 0, 4)) return 0;
    for (int k = 0; k < g; k++)
        if (!make_group(obj, slot + 1 + k, c[k] + f->top[k], n[k] - f->top[k], 0, f->class_po, f->down[k], t[k], 5 + k))
            return 0;
    fprintf(stderr, "recomp: turkish groups: %d: promotion group of %d and %d classification groups\n", year_of(obj), np, g);
    return 1;
}

/* STAGES: the clubs of the knockout (the promotion group's play-off places, then the first of each classification group). */
static int stages_clubs(uint32_t obj, const TurBForm *f, uint32_t *out)
{
    uint32_t c[TUR_B_MAX_GROUP];
    int base = f->groups - 1, k = 0;
    for (int i = 0; i <= f->groups; i++) {
        int n = order_of(at_slot(obj, base + i), c), from = i ? 0 : f->promo_up, to = i ? f->class_po : from + f->promo_po;
        if (rt_unwinding || n < to) return 0;
        for (int p = from; p < to && k < 16; p++) out[k++] = c[p];
    }
    return k;
}

/* PLAYOFF: the slot of tie j of group g. */
static int tie_slot(const TurBForm *f, int g, int j)
{
    int first[TUR_B_PHASES], last[TUR_B_PHASES], idx[8], n = season_tur_b_phases(f, first, last);
    int p = f->ties[j].phase, k = season_tur_b_phase_ties(f, p, idx);
    for (int i = 0; i < k && p < n; i++)
        if (idx[i] == j) return first[p] + g * k + i;
    return -1;
}

static uint32_t side_club(uint32_t obj, const TurBForm *f, int g, const uint32_t *order, int n, int side)
{
    if (side < 16) return side >= 1 && side <= n ? order[side - 1] : 0;
    uint32_t win = 0, second = 0;
    season_po_knockout_winners(at_slot(obj, tie_slot(f, g, side - 16)), &win, &second);
    return win;
}

static int place_in(const uint32_t *order, int n, uint32_t club)
{
    for (int i = 0; i < n; i++)
        if (order[i] == club) return i;
    return n;
}

static int make_tie(uint32_t obj, int slot, uint32_t home, uint32_t away, int legs, int neutral)
{
    uint32_t club[2] = {home, away};
    if (!readable(home) || !readable(away) || !fits(obj, season_po_knockout_days(2, 1, legs))) return 0;
    uint32_t st = season_po_knockout_make_at(obj, slot, club, 2, 1, legs, SEASON_PO_NAME_PLAYOFF,
                                             neutral ? SEASON_PO_VENUE_NEUTRAL : SEASON_PO_VENUE_HOME);
    if (!st || rt_unwinding) return 0;
    fprintf(stderr, "recomp: turkish groups: %d: play-off %.40s v %.40s, %d leg%s%s\n", year_of(obj), win_str(home + 4u),
            win_str(away + 4u), legs, legs == 2 ? "s" : "", neutral ? " at a neutral ground" : "");
    return 1;
}

/* The winner of a group's last tie. */
static uint32_t group_winner(uint32_t obj, const TurBForm *f, int g)
{
    uint32_t win = 0, second = 0;
    if (f->nties) season_po_knockout_winners(at_slot(obj, tie_slot(f, g, f->nties - 1)), &win, &second);
    return win;
}

static int build_phase(uint32_t obj, const TurBForm *f, int phase, int phases, const int *first)
{
    uint32_t t[TABLES], club[16], c[2][TUR_B_MAX_GROUP];
    int n[2], k = 0;
    if (f->kind == TUR_B_STAGES) {
        if (phase == 0) return build_groups(obj, f, first[0]);
        k = stages_clubs(obj, f, club);
        return k == season_tur_b_ladder(f) && make_draw(obj, first[phase], club, k);
    }
    tables_of(obj, t);
    for (int g = 0; g < 2; g++) {
        n[g] = order_of(t[g], c[g]);
        if (rt_unwinding || n[g] < 6) return 0;
    }
    if (f->draw) {
        for (int p = 1; p < 5; p++)
            for (int g = 0; g < 2; g++) club[k++] = c[g][p];
        return make_draw(obj, first[phase], club, k);
    }
    if (f->final && phase == phases - 1)
        return make_tie(obj, first[phase], group_winner(obj, f, 0), group_winner(obj, f, 1), 1, 1);
    int idx[8], ties = season_tur_b_phase_ties(f, phase, idx);
    for (int g = 0; g < 2; g++)
        for (int i = 0; i < ties; i++) {
            const TurBTie *x = &f->ties[idx[i]];
            uint32_t home = side_club(obj, f, g, c[g], n[g], x->home), away = side_club(obj, f, g, c[g], n[g], x->away);
            if (x->lower_first && place_in(c[g], n[g], home) < place_in(c[g], n[g], away)) {
                uint32_t y = home;
                home = away;
                away = y;
            }
            /* Several ties of one phase share a day: at the one neutral venue (make_draw) they would spread past
             * the season change, so each is at the ground of its home side. */
            int neutral = x->neutral && ties * f->groups == 1;
            if (!make_tie(obj, first[phase] + g * ties + i, home, away, x->legs, neutral)) return 0;
        }
    return 1;
}

static void set_status(uint32_t obj, uint32_t club, int status)
{
    uint32_t t[TABLES];
    int g = tables_of(obj, t);
    for (int k = 0; readable(club) && k < g; k++) {
        int at = t[k] ? season_po_row_of(t[k], club) : -1;
        if (at < 0) continue;
        g_mem[rd32(g_mem, t[k] + OBJ_TABLE) + (uint32_t)at * ROW_SIZE + ROW_STATUS] = (uint8_t)status;
        fprintf(stderr, "recomp: turkish groups: %d: %.40s goes %s\n", year_of(obj), win_str(club + 4u),
                status == ST_UP ? "up" : "down");
        /* The records that the class's handler gives for the later stages (0x901551, 0x90146f). The direct places of two
         * groups get theirs from the base handler, as they go up by their group's table. */
        uint32_t a[3] = {club, rd32(g_mem, obj + OBJ_RECORD), 0x64};
        call_this(status == ST_UP ? F_PROMOTED_RECORD : F_RELEGATED_RECORD, rd32(g_mem, STAFF_RECORDS),
                  status == ST_UP ? 3 : 2, a);
        if (rt_unwinding) return;
    }
}

/* The season's end: the statuses of the group tables (0 up, 3 down), which the chain 0x8fe250 and the exchange 0x8fe3a0
 * read. Where a stage was not played the nearest form: the next place goes up. */
static void settle(uint32_t obj, const TurBForm *f, int phases, const int *last, const char *why)
{
    uint32_t t[TABLES], c[TUR_B_MAX_GROUP], d[TUR_B_MAX_GROUP], up[4] = {0, 0, 0, 0}, win = 0, second = 0;
    int g = tables_of(obj, t), base = f->groups - 1, now = (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW), nup = 0;
    int complete = phases > 0 && now >= last[phases - 1];
    fprintf(stderr, "recomp: turkish groups: %d: settled (%s)\n", year_of(obj), why);
    if (f->kind == TUR_B_STAGES) {
        for (int k = 0; k < g; k++)
            for (int i = 0; t[k] && i < table_clubs(t[k]); i++)
                g_mem[rd32(g_mem, t[k] + OBJ_TABLE) + (uint32_t)i * ROW_SIZE + ROW_STATUS] = ST_NONE;
        int played = now >= last[0], n = played ? order_of(at_slot(obj, base), c) : 0;
        if (complete) season_po_knockout_winners(at_slot(obj, last[1]), &win, &second);
        for (int i = 0; i < f->promo_up && i < n; i++) up[nup++] = c[i];
        if (!win && n > f->promo_up) win = c[f->promo_up];
        if (win) up[nup++] = win;
        for (int k = 0; k < g && !rt_unwinding; k++) {
            /* With no second stage: the first of three groups up, the last of each down. */
            n = played ? order_of(at_slot(obj, base + 1 + k), d) : order_of(t[k], d);
            if (!played && n && nup < f->promo_up + 1) up[nup++] = d[0];
            for (int i = n - f->down[k]; i < n; i++)
                if (i >= 0) set_status(obj, d[i], ST_DOWN);
        }
    } else {
        if ((f->draw || f->final) && complete) season_po_knockout_winners(at_slot(obj, last[phases - 1]), &win, &second);
        if (win) up[nup++] = win;
        for (int k = 0; k < 2 && !f->draw && !f->final && complete; k++) {
            win = group_winner(obj, f, k);
            if (win) up[nup++] = win;
        }
        int want = f->draw || f->final ? 1 : 2;
        if (!nup) {
            int a = order_of(t[0], c), b = order_of(t[1], d);
            /* One place: the 2nd with more points. Two: the 2nd of each group. */
            if (!rt_unwinding && a >= 2 && b >= 2) {
                if (want == 2) up[nup++] = c[1], up[nup++] = d[1];
                else up[nup++] = season_po_points(t[1], d[1]) > season_po_points(t[0], c[1]) ? d[1] : c[1];
            }
        }
    }
    for (int i = 0; i < nup && !rt_unwinding; i++) set_status(obj, up[i], ST_UP);
    if (!complete) {
        int s = row_season(year_of(obj));
        season_shape_ladder(obj, s, 0);             /* the format-row check sees the nearest form */
        season_shape_form(obj, s, NULL);
    }
    wr32(g_mem, obj + OBJ_STAGE_COUNT, (uint32_t)(now + 1));
}

static void advance(uint32_t obj, const TurBForm *f)
{
    int first[TUR_B_PHASES], last[TUR_B_PHASES], phases = season_tur_b_phases(f, first, last);
    int now = (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW), k = now == f->groups - 2 ? 0 : -1;
    for (int j = 0; j < phases; j++)
        if (now == last[j]) k = j + 1;
    if (k < 0 || k >= phases) {
        settle(obj, f, phases, last, k < 0 ? "a phase is not complete" : "the later stages are complete");
        return;
    }
    if (!ensure_room(obj, TUR_B_LIVE)) return;
    if (!build_phase(obj, f, k, phases, first) && !rt_unwinding)
        settle(obj, f, phases, last, "no time or no clubs for the next stage");
}

/* advance_stage 0x9006c0 (thiscall). Not reached in the zones and in Summer 2002's three groups (create_group_stage stores
 * the slot in +0x30 at 0x900a8e, so +0x30 is +0x2c - 1); a call builds nothing. */
void o_009006c0(void);
RT_WRAP(009006c0, tur_group_advance)
{
    uint32_t self = cpu.ecx;
    if (!other_form(self) || (engine(self) && rd32(g_mem, self + OBJ_STAGE_COUNT) == CLASS_SLOTS)) {
        o_009006c0();
        return;
    }
    if (live(self)) advance(self, engine(self));
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

/* ---- the season change (TurFirst) */

static uint32_t form_object(void)
{
    uint32_t obj = object_of(KEY_B);
    if (!obj || rd32(g_mem, obj) != TSB_VTABLE) return 0;
    return engine(obj) || (form(obj) && rd32(g_mem, obj + OBJ_STAGE_COUNT) == FORM_SLOTS) ? obj : 0;
}

/* The object when the exchange and the deal are done here: this season or the next plays another form than the class's. */
static uint32_t change_object(void)
{
    uint32_t obj = object_of(KEY_B);
    if (!obj || rd32(g_mem, obj) != TSB_VTABLE) return 0;
    return form_object() || form_of_year(year_of(obj) + 1) ? obj : 0;
}

int season_tur_groups_single(uint32_t upper, uint32_t lower)
{
    uint32_t obj = object_of(KEY_B), t[TABLES];
    if (!obj || upper != object_of(KEY_A) || !engine(obj)) return 0;
    int g = tables_of(obj, t);
    for (int k = 0; k < g; k++)
        if (t[k] && t[k] == lower) return 1;
    return 0;
}

/* The clubs of the division in the next edition: the next form's, the class's 50, or Summer 2002's 52. */
static int next_total(uint32_t obj)
{
    if (!rules_on()) return TIER_CLUBS;
    int s = row_season(year_of(obj) + 1);
    return season_tur_b_total(s ? s : year_of(obj) + 1);
}

/* TurFirst::process_promotion_relegation_chain 0x8fe250 (thiscall (arg), ret 4): the positions of the three
 * leagues, the Premier Division with Category A, then Category A with Category B's own table and slots 0 to 3
 * (0x8fe2e0..0x8fe38c, read with no test). The form: the same less slots 2 and 3. */
void o_008fe250(void);
RT_WRAP(008fe250, tur_chain)
{
    uint32_t self = cpu.ecx, obj = form_object();
    if (!obj) {
        o_008fe250();
        return;
    }
    uint32_t prm = object_of(KEY_PRM), a = object_of(KEY_A), t[TABLES];
    vcall(self, 0xa4);
    vcall(a, 0xa4);
    vcall(obj, 0xa4);
    int g = tables_of(obj, t);
    uint32_t p[6] = {prm, a, 1, 1, 0xffffffffu, 0xffffffffu};
    if (prm && a && !rt_unwinding) call_this(F_PROMOTE, self, 6, p);
    uint32_t a_rec = a ? rd32(g_mem, a + OBJ_RECORD) : 0, b_rec = rd32(g_mem, obj + OBJ_RECORD), down[8];
    int ndown = 0;
    for (int i = 0; a && i < table_clubs(a) && ndown < 8; i++) {
        uint32_t row = rd32(g_mem, a + OBJ_TABLE) + (uint32_t)i * ROW_SIZE;
        if (g_mem[row + ROW_STATUS] == 3) down[ndown++] = rd32(g_mem, row);
    }
    /* The clubs of the three tables with their place, read before 0x689c80 (which marks each moved row with 0xff,
     * 0x689df4, 0x689dff); after it a club whose division is Category A has gone up. */
    uint32_t was_club[TABLES * TUR_B_MAX_GROUP];
    int was_group[TABLES * TUR_B_MAX_GROUP], was_place[TABLES * TUR_B_MAX_GROUP], nwas = 0;
    for (int k = 0; k < g; k++)
        for (int i = 0; i < table_clubs(t[k]) && nwas < TABLES * TUR_B_MAX_GROUP; i++) {
            was_club[nwas] = row_club(t[k], i);
            was_group[nwas] = k;
            was_place[nwas++] = i + 1;
        }
    for (int k = 0; k < g; k++) {
        uint32_t q[6] = {a, t[k], 1, 0, 0xffffffffu, 0xffffffffu};
        if (a && t[k] && !rt_unwinding) call_this(F_PROMOTE, self, 6, q);
    }
    if (rt_unwinding) return;
    int year = (int16_t)rd16(g_mem, obj + 0x40u);
    for (int u = 0; u < nwas; u++)
        if (a_rec && rd32(g_mem, was_club[u] + CLUB_DIVISION) == a_rec)
            fprintf(stderr, "recomp: turkish groups: %d/%02d Group %c place %d up: %.51s (Category A)\n", year,
                    (year + 1) % 100, LETTER[was_group[u]], was_place[u], win_str(was_club[u] + 4u));
    for (int i = 0; i < ndown; i++)
        fprintf(stderr, "recomp: turkish groups: %d/%02d Category A down: %.51s (%s)\n", year, (year + 1) % 100,
                win_str(down[i] + 4u), rd32(g_mem, down[i] + CLUB_DIVISION) == b_rec ? "Category B" : "not moved");
    rt_ret_stdcall(0, 1);
}

static int division_clubs(uint32_t rec)
{
    int n = 0;
    for (int i = 0, c = club_count(); rec && i < c; i++)
        if (rd32(g_mem, club_at(i) + CLUB_DIVISION) == rec) n++;
    return n;
}

/* tur_first_promote_lower_clubs_to_third_tier 0x8fe3a0 (thiscall): 10 clubs of the Lower Division (club +0x53 set)
 * up by 0x4afbd0, then the relegated rows of the five tables down with +0x60 cleared. The form: the pool of the Lower
 * Division first, as the original (0x8fe3a6..0x8fe474: every club, before any club goes down), so no club that goes
 * down here comes back up; then the relegated rows of the three tables down (+0x60 cleared); at more clubs than the
 * size of the season played (the sum of the three tables), the lowest places go down too, the groups in turn; then
 * the pool fills the division to that size. */
void o_008fe3a0(void);
RT_WRAP(008fe3a0, tur_exchange)
{
    uint32_t self = cpu.ecx, obj = change_object();
    if (!obj) {
        o_008fe3a0();
        return;
    }
    uint32_t b = rd32(g_mem, obj + OBJ_RECORD), lower = record_of(KEY_LOWER), t[TABLES];
    int g = tables_of(obj, t), want = next_total(obj), most = 0, down = 0, cut = 0, up = 0, spare = 0;
    for (int k = 0; k < g; k++)
        if (table_clubs(t[k]) > most) most = table_clubs(t[k]);
    if (!readable(b) || !lower) {
        rt_ret_stdcall(0, 0);
        return;
    }
    int npool = 0, c = club_count();
    uint32_t pool = game_malloc(4u * (uint32_t)(c + 1));            /* every club, then a scratch word */
    if (!pool && !rt_unwinding) fprintf(stderr, "recomp: turkish groups: no memory for the pool: no club comes up\n");
    for (int i = 0; pool && i < c; i++) {
        uint32_t club = club_at(i);
        if (rd32(g_mem, club + CLUB_DIVISION) == lower && rd32(g_mem, club + CLUB_NATION))
            wr32(g_mem, pool + 4u * (uint32_t)npool++, club);
    }
    /* A Lower Division too small for the free places: the Turkish clubs with no division join the pool (as Q523's
     * pools of the new tiers), so the division keeps its size; a reserve side whose senior side plays in the division
     * stays out, as there (season_divisions.c group_pool_club, after 0x8504c9..0x8504ec). */
    uint32_t nation = table_clubs(t[0]) ? rd32(g_mem, row_club(t[0], 0) + CLUB_NATION) : 0;
    int relegated = 0;
    for (int k = 0; k < g; k++)
        for (int i = 0; i < table_clubs(t[k]); i++) {
            uint32_t row = rd32(g_mem, t[k] + OBJ_TABLE) + (uint32_t)i * ROW_SIZE;
            if (g_mem[row + ROW_STATUS] == 3 && rd32(g_mem, rd32(g_mem, row) + CLUB_DIVISION) == b) relegated++;
        }
    int free_places = want - (division_clubs(b) - relegated);     /* the places left after the relegation */
    for (int i = 0; pool && nation && npool < free_places && i < c; i++) {
        uint32_t club = club_at(i);
        if (rd32(g_mem, club + CLUB_DIVISION) || rd32(g_mem, club + CLUB_NATION) != nation) continue;
        uint32_t flag_at = pool + 4u * (uint32_t)c;
        wr32(g_mem, flag_at, 0);
        uint32_t a[3] = {club, flag_at, 1};
        uint32_t senior = call_cdecl(F_SENIOR, 3, a);
        if (rt_unwinding) return;
        if (senior && !rd32(g_mem, flag_at) && rd32(g_mem, senior + CLUB_DIVISION) == b) continue;
        wr32(g_mem, pool + 4u * (uint32_t)npool++, club);
        spare++;
    }
    for (int k = 0; k < g && !rt_unwinding; k++)
        for (int i = 0; i < table_clubs(t[k]) && !rt_unwinding; i++) {
            uint32_t row = rd32(g_mem, t[k] + OBJ_TABLE) + (uint32_t)i * ROW_SIZE, club = rd32(g_mem, row);
            if (g_mem[row + ROW_STATUS] != 3 || rd32(g_mem, club + CLUB_DIVISION) != b) continue;
            uint32_t m[3] = {club, lower, 1};
            call_this(F_RELEGATE, self, 3, m);
            wr32(g_mem, club + CLUB_GROUP, 0);
            down++;
            fprintf(stderr, "recomp: turkish groups: %d/%02d Group %c place %d down: %.51s (%s)\n",
                    (int16_t)rd16(g_mem, obj + 0x40u), ((int16_t)rd16(g_mem, obj + 0x40u) + 1) % 100, LETTER[k], i + 1,
                    win_str(club + 4u), rd32(g_mem, club + CLUB_DIVISION) == lower ? "Lower Division" : "not moved");
        }
    for (int i = most - 1; i >= 0 && division_clubs(b) > want && !rt_unwinding; i--)
        for (int k = 0; k < g && division_clubs(b) > want && !rt_unwinding; k++) {
            if (i >= table_clubs(t[k])) continue;
            uint32_t club = row_club(t[k], i);
            if (rd32(g_mem, club + CLUB_DIVISION) != b) continue;
            uint32_t m[3] = {club, lower, 1};
            call_this(F_RELEGATE, self, 3, m);
            wr32(g_mem, club + CLUB_GROUP, 0);
            cut++;
        }
    int need = want - division_clubs(b);
    if (need > npool) need = npool;
    if (need > 0 && !rt_unwinding) {
        uint32_t a[3] = {pool, (uint32_t)npool, (uint32_t)need};
        call_cdecl(F_PICK, 3, a);
        for (int i = 0; i < need && !rt_unwinding; i++) {
            uint32_t m[3] = {rd32(g_mem, pool + 4u * (uint32_t)i), b, 1};
            call_this(F_MOVE, self, 3, m);
            up++;
        }
    }
    game_free(pool);
    if (rt_unwinding) return;
    fprintf(stderr, "recomp: turkish groups: %d relegated, %d cut, %d up from the Lower Division of %d (%d with no "
            "division), %d clubs\n", down, cut, up, npool, spare, division_clubs(b));
    if (division_clubs(b) != want)
        fprintf(stderr, "recomp: turkish groups: the division holds %d clubs, not %d: too few clubs to fill it\n",
                division_clubs(b), want);
    rt_ret_stdcall(0, 0);
}

/* tur_first_assign_third_tier_groups 0x8fe580 (thiscall): up to 50 clubs of the division sorted by 0x53fe50, ten to
 * each of G1 to G5 (the sort is not regional: a 2003/04 run of this deal mixed Igdir, Istanbul and Bursa in one
 * group). The form keeps the real 2002/03 regions: the sizes are three parts (18, 17, 17 for 52; the first groups
 * one more when the count does not divide); a club whose group (+0x60) is G1, G2 or G3 keeps it while the group has
 * room, in the order of the club table (a club back from Category A keeps its old group too); a new club with a
 * real group of the coming season (REAL_GROUPS, 2003/04 and 2004/05) takes it while it has room; the other clubs,
 * sorted by 0x53fe50 as the original, take the places left, Group A first. */
/* 0.7.4 slice 17b: the sizes of the next edition's groups for n clubs: the form's, less one at a time from the last of
 * the largest groups when clubs lack, more to the first of the smallest when there are too many. */
static int next_sizes(uint32_t obj, int n, int size[TABLES])
{
    const TurBForm *f = form_of_year(year_of(obj) + 1);
    int g = f ? f->groups : rules_on() ? TABLES : GROUPS, sum = 0;
    for (int k = 0; k < TABLES; k++) size[k] = 0;
    for (int k = 0; k < g; k++) {
        size[k] = f ? f->size[k] : rules_on() ? 10 : n / GROUPS + (k < n % GROUPS);
        sum += size[k];
    }
    for (; sum > n && sum > 0; sum--) {
        int at = 0;
        for (int k = 0; k < g; k++)
            if (size[k] >= size[at]) at = k;
        size[at]--;
    }
    for (; sum < n; sum++) {
        int at = 0;
        for (int k = 0; k < g; k++)
            if (size[k] < size[at]) at = k;
        size[at]++;
    }
    return g;
}

void o_008fe580(void);
RT_WRAP(008fe580, tur_deal)
{
    uint32_t obj = change_object();
    if (!obj) {
        o_008fe580();
        return;
    }
    uint32_t b = rd32(g_mem, obj + OBJ_RECORD), g[TABLES], list = game_malloc(4u * 128u);
    if (!list && !rt_unwinding) fprintf(stderr, "recomp: turkish groups: no memory for the deal: no club changes group\n");
    for (int k = 0; k < TABLES; k++) g[k] = group_record(k);
    int n = 0;
    for (int i = 0, c = club_count(); list && i < c && n < 128; i++)
        if (rd32(g_mem, club_at(i) + CLUB_DIVISION) == b) wr32(g_mem, list + 4u * (uint32_t)n++, club_at(i));
    int size[TABLES], have[TABLES] = {0}, rest = n, kept = 0, real = 0;
    int ng = next_sizes(obj, n, size), season = year_of(obj) + 1, by_rows = rules_on();
    /* With the rows: the real group of the coming season first, then a club of three groups keeps its group in the next
     * three. Summer 2002 with changing rules off: a club keeps its group first (as 0.7.0), then the real group. */
    int keeps = ng == GROUPS && groups_now(obj) == GROUPS;
    for (int pass = 0; list && pass < 2; pass++) {
        int keep_pass = pass == (by_rows ? 1 : 0), left = 0;
        for (int i = 0; i < rest; i++) {
            uint32_t club = rd32(g_mem, list + 4u * (uint32_t)i), tag = rd32(g_mem, club + CLUB_GROUP);
            int k = -1;
            if (keep_pass) {
                for (int j = 0; keeps && j < ng; j++)
                    if (tag && tag == g[j]) k = j;
            } else {
                k = by_rows ? season_tur_b_group_of(row_season(season), season_english_field(club, 4u)) : real_group(season, club);
                if (!by_rows)
                    fprintf(stderr, "recomp: turkish groups: %d/%02d new: %.51s: real group %c%s\n", season,
                            (season + 1) % 100, win_str(club + 4u), k >= 0 ? LETTER[k] : '-',
                            k >= 0 && have[k] >= size[k] ? ", full" : "");
            }
            if (k >= 0 && k < ng && have[k] < size[k]) {
                wr32(g_mem, club + CLUB_GROUP, g[k]);
                have[k]++;
                if (keep_pass) kept++;
                else real++;
            } else {
                wr32(g_mem, list + 4u * (uint32_t)left++, club);
            }
        }
        rest = left;
    }
    if (list && rest > 1 && !rt_unwinding) {
        uint32_t q[4] = {list, (uint32_t)rest, 4u, F_BY_LONGITUDE};
        call_cdecl(F_QSORT, 4, q);
    }
    for (int i = 0, k = 0; list && i < rest && !rt_unwinding; i++) {
        while (k < ng - 1 && have[k] >= size[k]) k++;
        wr32(g_mem, rd32(g_mem, list + 4u * (uint32_t)i) + CLUB_GROUP, g[k]);
        have[k]++;
    }
    game_free(list);
    if (rt_unwinding) return;
    /* The line of 0.7.0 for three groups (tests/seasons/turkish_groups_run.py reads it). */
    if (ng == GROUPS)
        fprintf(stderr, "recomp: turkish groups: deal of %d clubs: %d keep their group, %d new in their real group, %d "
                "more; %d, %d and %d\n", n, kept, real, rest, have[0], have[1], have[2]);
    else
        fprintf(stderr, "recomp: turkish groups: deal of %d clubs: %d in their real group, %d more; %d groups of %d, %d, "
                "%d, %d and %d\n", n, real, rest, ng, have[0], have[1], have[2], have[3], have[4]);
    for (int k = 0; k < ng; k++)
        if (size[k] < MIN_GROUP || size[k] > TUR_B_MAX_GROUP)
            fprintf(stderr, "recomp: turkish groups: %d clubs make a group of %d\n", n, size[k]);
    rt_ret_stdcall(0, 0);
}
