/* The five groups of the Segunda División B 2020/21 (0.7.4 item S14; season_spa_groups.h).
 *
 * Real life (rows spa-156; es.wikipedia "Segunda División B de España 2020-21"; en.wikipedia "2020-21 Segunda División
 * B"): 102 clubs, five groups of 20, 21, 21, 20 and 20, each split into two subgroups (11 and 10 in the groups of 21).
 *
 * The original (SpaSecondB) holds four groups of 20. A club of the tier has the tier's record as its division (+0x57)
 * and its group's record as its tag (+0x60, B1 to B4, [0x9cf62c..0x9cf638]). The object's own table is group 1
 * (load_group_clubs 0x856cd0: 20 at 0x856ce2, the clubs of tag B1 at 0x856e0e..0x856e42), League_Stages in slots 0 to 2
 * are groups 2 to 4 (create_group_stage 0x857210, 20 at 0x857337 and 0x8573e7, the constructor 0x68b100 of 22 arguments
 * at 0x857448..0x85749e). The stage array has nine slots (0x855fa5). Slots 3 to 8 hold the play-offs of other seasons.
 *
 * How. In the season of the five groups:
 * - Group 5 is a League_Stage in slot 3, built with slot 2. Its clubs' tag is the tier's own record ("Spanish Second
 *   Division B"), which no club has as a tag otherwise, so no record is added and the save format stays.
 * - load_group_clubs and create_group_stage are done here with each group's own count.
 * - The clubs. At a new game in 2020/21 the club moves give the real groups (the lists of spa-clubs.tsv, group 5 in the
 *   tier's record). The merge of the first season and the deal below then set the tags. At the season change into
 *   2020/21 the refill (season_divisions.c, s14_refill) makes the size and calls the deal.
 * - The size. 102, less the real clubs that the start's database lacks by name (L27: a club that did not play there is
 *   not added in their place).
 * - The deal. Each club of the real season goes to its real group while it has room. The others fill the rest by
 *   latitude (0x53fd40, the compare of the original's deal at 0x85067f), the southern ones to groups 4, 5, 3, 2, 1.
 * - The subgroups: the real ones (season_spa_groups_sub, read by season_subgroups.c).
 * - Code that knows stages 0 to 2 as groups takes stage 3 as 2: create_schedule 0x856260 (cmp al, 3 at 0x85626a),
 *   the result handler 0x857b70 (0x857b77, season_spa_playoffs.c) and the news 0x857e20 (0x857e27). set_club_progress
 *   0x858460 is done here for the group stages. The stage's name code is 0x3e9 + 3 (0x8562a1). get_club_array 0x8581a0 and
 *   set_predicted_positions 0x8582f0 (three stages at 0x858277 and 0x85843c, all with the object's count) are done here
 *   for the five tables. */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_change.h"
#include "season_playoffs.h"
#include "season_sizes.h"
#include "season_spa_groups.h"
#include "season_spa_playoffs.h"
#include "season_subgroups.h"

#include <stdio.h>
#include <string.h>

#define CLUBS 0x00ae23b4u
#define CLUB_COUNT 0x00ae235cu
#define NATION_COUNT 0x00ae2350u
#define CLUB_SIZE 0x245u
#define CLUB_NAME 4u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u
#define CLUB_GROUP 0x60u
#define COMPS 0x00ae23d0u
#define COMP_SIZE 0x6bu
#define COMP_OBJECTS 0x00adadfcu
#define COMP_SLOTS 0x00adadf8u
#define KEY_SPAIN 0x009cf488u
#define KEY_THIRD 0x009cf7b8u

#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define F_LEAGUE_STAGE 0x0068b100u      /* League_Stage::League_Stage, thiscall, 22 arguments */
#define F_ADD_CLUB 0x00687430u          /* League: a club of a table row, thiscall (row, club, 0, 0) */
#define F_QSORT 0x00945333u             /* qsort, cdecl (base, count, width, compare) */
#define F_BY_LATITUDE 0x0053fd40u
#define F_BY_STRENGTH 0x004b07d0u       /* the compare of set_predicted_positions (0x8583ff) */
#define F_STATS_ENTRY 0x004a4850u       /* Comp_Stats: the entry of a club, thiscall (club), ret 4 */
#define F_SET_POSITION 0x004a2540u      /* thiscall (club, position), ret 8 (0x85842a) */

#define OBJ_RECORD 4u
#define OBJ_STATS 8u
#define OBJ_STAGES 0xcu
#define OBJ_STAGE_NOW 0x30u
#define OBJ_CLUBS 0x3eu
#define OBJ_YEAR 0x40u
#define OBJ_TABLE 0xb1u
#define ROW_SIZE 0x3bu
#define STAGE_TYPE 0x43u
#define MIN_GROUP 12
#define TIER_MAX 120

static const uint32_t GROUP_KEY[SPA_GROUPS] = {0x009cf62cu, 0x009cf630u, 0x009cf634u, 0x009cf638u, KEY_THIRD};

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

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

static uint32_t record_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t comps = rd32(g_mem, COMPS);
    return id < 0 || !readable(comps) ? 0 : comps + (uint32_t)id * COMP_SIZE;
}

static uint32_t third_object(void)
{
    int32_t id = (int32_t)rd32(g_mem, KEY_THIRD), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || id >= slots || !readable(table)) return 0;
    uint32_t o = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(o) ? o : 0;
}

static int third(uint32_t obj)
{
    return readable(obj) && readable(rd32(g_mem, obj + OBJ_RECORD)) &&
           (int32_t)rd32(g_mem, rd32(g_mem, obj + OBJ_RECORD)) == (int32_t)rd32(g_mem, KEY_THIRD);
}

static int club_rows(void)
{
    if (!readable(rd32(g_mem, CLUBS))) return 0;
    return (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);      /* less the national teams */
}

static uint32_t club_at(int i) { return rd32(g_mem, CLUBS) + (uint32_t)i * CLUB_SIZE; }

/* ---- The real clubs ---- */

static int named(const char *names, const char *name)
{
    size_t len = strlen(name);
    while (len && name[len - 1] == ' ') len--;
    for (const char *p = names; p;) {
        const char *bar = strchr(p, '|');
        size_t n = bar ? (size_t)(bar - p) : strlen(p);
        if (n == len && !memcmp(p, name, n)) return 1;
        p = bar ? bar + 1 : NULL;
    }
    return 0;
}

int season_spa_groups_real_of(uint32_t club)
{
    uint32_t nation = readable(club) ? rd32(g_mem, club + CLUB_NATION) : 0;
    if (!readable(nation) || (int32_t)rd32(g_mem, nation) != (int32_t)rd32(g_mem, KEY_SPAIN)) return -1;
    const char *name = season_english_field(club, CLUB_NAME);
    for (int r = 0; r < SPA_GROUPS_REAL; r++)
        if (named(season_spa_groups_real[r].names, name)) return r;
    return -1;
}

int season_spa_groups_present(void)
{
    char seen[SPA_GROUPS_REAL] = {0};
    int n = 0, count = club_rows();
    for (int i = 0; i < count; i++) {
        int r = season_spa_groups_real_of(club_at(i));
        if (r >= 0 && !seen[r]) seen[r] = 1, n++;
    }
    return n;
}

int season_spa_groups_sub(uint32_t club)
{
    int r = season_spa_groups_real_of(club);
    return r < 0 ? -1 : season_spa_groups_real[r].sub;
}

/* ---- The season ---- */

static int season_now(uint32_t obj)
{
    return third(obj) && season_spa_po_s14(season_playoffs_season_now(obj, "spa_second_b"));
}

uint32_t season_spa_groups_stage(uint32_t obj)
{
    if (!obj) obj = third_object();
    if (!season_now(obj) || (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) < SPA_GROUPS_SLOT) return 0;
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
    uint32_t st = readable(stages) ? rd32(g_mem, stages + 4u * SPA_GROUPS_SLOT) : 0;
    /* A save of an earlier build in 2020/21: the class's play-off groups of four can be in slot 3. */
    if (!readable(st) || g_mem[st + STAGE_TYPE] != 2 || (int16_t)rd16(g_mem, st + OBJ_CLUBS) < MIN_GROUP) return 0;
    return season_subgroups_live(st) ? st : 0;
}

int season_spa_groups_class_size(const char *division, int season)
{
    static const struct { const char *name; int clubs; } size[SPA_GROUPS] = {
        {"Spanish Second Division B1", 20}, {"Spanish Second Division B2", 21}, {"Spanish Second Division B3", 21},
        {"Spanish Second Division B4", 20}, {"Spanish Second Division B", 20},
    };
    for (int k = 0; division && k < SPA_GROUPS; k++)
        if (!strcmp(division, size[k].name)) return season_spa_po_s14(season) ? size[k].clubs : -1;
    return -1;
}

/* ---- The clubs and the groups ---- */

/* The clubs of the tier with a group's tag, at most max, in the order of the club table. */
static int tagged(int group, uint32_t *out, int max)
{
    uint32_t rec = record_of(KEY_THIRD), tag = record_of(GROUP_KEY[group]);
    int n = 0, count = club_rows();
    for (int i = 0; rec && tag && i < count && n < max; i++) {
        uint32_t club = club_at(i);
        if (rd32(g_mem, club + CLUB_DIVISION) == rec && rd32(g_mem, club + CLUB_GROUP) == tag) out[n++] = club;
    }
    return n;
}

int season_spa_groups_deal(void)
{
    uint32_t rec = record_of(KEY_THIRD), club[TIER_MAX];
    int n = 0, count = club_rows(), to[TIER_MAX];
    for (int i = 0; rec && i < count && n < TIER_MAX; i++)
        if (rd32(g_mem, club_at(i) + CLUB_DIVISION) == rec) club[n++] = club_at(i);
    if (n < SPA_GROUPS) return n;
    /* The sizes: as even as they can be, the larger groups first 2 and 3 (21 clubs in real life). */
    static const int larger[SPA_GROUPS] = {1, 2, 0, 3, 4}, south[SPA_GROUPS] = {3, 4, 2, 1, 0};
    int room[SPA_GROUPS], real = 0, left = 0;
    for (int g = 0; g < SPA_GROUPS; g++) room[g] = n / SPA_GROUPS;
    for (int k = 0; k < n % SPA_GROUPS; k++) room[larger[k]]++;
    uint32_t rest = season_sizes_game_malloc(4u * TIER_MAX);
    if (!rest) return n;
    for (int i = 0; i < n; i++) {
        int r = season_spa_groups_real_of(club[i]);
        to[i] = r >= 0 && room[season_spa_groups_real[r].group] > 0 ? season_spa_groups_real[r].group : -1;
        if (to[i] < 0) {
            wr32(g_mem, rest + 4u * (uint32_t)left++, club[i]);
            continue;
        }
        room[to[i]]--;
        real++;
        wr32(g_mem, club[i] + CLUB_GROUP, record_of(GROUP_KEY[to[i]]));
    }
    if (left > 1) {
        uint32_t q[4] = {rest, (uint32_t)left, 4u, F_BY_LATITUDE};
        call_cdecl(F_QSORT, 4, q);
        if (rt_unwinding) return n;
    }
    for (int i = 0, k = 0; i < left; i++) {
        while (k < SPA_GROUPS - 1 && !room[south[k]]) k++;
        wr32(g_mem, rd32(g_mem, rest + 4u * (uint32_t)i) + CLUB_GROUP, record_of(GROUP_KEY[south[k]]));
        room[south[k]]--;
    }
    season_sizes_game_free(rest);
    int size[SPA_GROUPS];
    for (int g = 0; g < SPA_GROUPS; g++) {
        uint32_t c[TIER_MAX];
        size[g] = tagged(g, c, TIER_MAX);
    }
    fprintf(stderr, "recomp: spa groups: %d clubs dealt, groups of %d, %d, %d, %d and %d, %d in the group of the real "
                    "season\n", n, size[0], size[1], size[2], size[3], size[4], real);
    return n;
}

int season_spa_groups_load(uint32_t obj)
{
    if (!season_now(obj)) return 0;
    uint32_t rec = record_of(KEY_THIRD), club[TIER_MAX], other[TIER_MAX];
    if (!rec) return 0;
    if ((int16_t)rd16(g_mem, obj + OBJ_YEAR) == season_start_year()) {
        /* The merge of the first season (0x856cea..0x856d56): the clubs of the four group divisions join the tier's
         * record, which the club moves gave the clubs of group 5. The deal gives the tags. */
        int count = club_rows();
        for (int i = 0; i < count; i++) {
            uint32_t c = club_at(i), div = rd32(g_mem, c + CLUB_DIVISION);
            for (int g = 0; div && g < SPA_GROUPS - 1; g++)
                if (div == record_of(GROUP_KEY[g])) {
                    wr32(g_mem, c + CLUB_DIVISION, rec);
                    break;
                }
        }
        season_spa_groups_deal();
        if (rt_unwinding) return 1;
    }
    int n = tagged(0, club, TIER_MAX);
    for (int g = 0; g < SPA_GROUPS; g++) {
        int k = g ? tagged(g, other, TIER_MAX) : n;
        if (k >= MIN_GROUP && k <= SUBGROUPS_CLUBS_MAX) continue;
        fprintf(stderr, "recomp: spa groups: FAULT: group %d has %d clubs\n", g + 1, k);
        return 0;
    }
    uint32_t table = season_sizes_game_malloc((uint32_t)n * ROW_SIZE);
    if (!table) return 0;
    memset(g_mem + table, 0, (size_t)n * ROW_SIZE);
    wr16(g_mem, obj + OBJ_CLUBS, (uint16_t)n);
    wr32(g_mem, obj + OBJ_TABLE, table);
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t a[4] = {(uint32_t)i, club[i], 0, 0};
        call_this(F_ADD_CLUB, obj, 4, a);
    }
    return 1;
}

static int building;                    /* build_one's call of create_schedule */

/* The League_Stage of group slot + 2, as 0x857210 makes it (its arguments at 0x857448..0x85749c). */
static int build_one(uint32_t obj, int slot)
{
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES), club[TIER_MAX];
    int n = tagged(slot + 1, club, TIER_MAX);
    if (!readable(stages) || n < MIN_GROUP || n > SUBGROUPS_CLUBS_MAX) return 0;
    if (rt_is_block(stages) && rt_block_size(stages) < 4u * (SPA_GROUPS_SLOT + 1)) return 0;
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)n), out = season_sizes_game_malloc(8);
    if (!list || !out) return 0;                /* no memory: the game stops */
    for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, club[i]);
    wr32(g_mem, out, 0);
    wr32(g_mem, out + 4, 0);
    uint32_t s[4] = {(uint32_t)slot, out, out + 4, 0};
    building = 1;
    uint32_t tmpl = call_this(rd32(g_mem, rd32(g_mem, obj) + 0x3cu), obj, 4, s);       /* create_schedule */
    building = 0;
    if (rt_unwinding || !readable(tmpl)) return 0;
    uint32_t size[1] = {0xee}, st = call_cdecl(F_NEW, 1, size);
    if (rt_unwinding || !readable(st)) return 0;
    uint32_t a[22] = {obj, (uint32_t)n, list, 2, rd32(g_mem, obj + OBJ_RECORD), tmpl, rd16(g_mem, out),
                      g_mem[obj + 0xc2u], g_mem[obj + 0xc3u], g_mem[obj + 0xc4u], obj + 0xc5u, obj + 0xbeu,
                      rd16(g_mem, obj + OBJ_YEAR), (uint32_t)slot, rd16(g_mem, out + 4), g_mem[obj + 0x51u], 1, 0,
                      rd16(g_mem, obj + 0xd9u), 0xffffffffu, 0, 2};
    call_this(F_LEAGUE_STAGE, st, 22, a);
    if (rt_unwinding) return 0;
    wr32(g_mem, stages + 4u * (uint32_t)slot, st);
    wr32(g_mem, obj + OBJ_STAGE_NOW, (uint32_t)slot);
    season_sizes_game_free(list);
    season_sizes_game_free(out);
    season_sizes_game_free(tmpl);
    season_spa_po_rules(obj, slot);
    return 1;
}

int season_spa_groups_build(uint32_t obj, int slot)
{
    if (!season_now(obj) || slot < 0 || slot > 2) return 0;
    int ok = build_one(obj, slot);
    if (ok && slot == 2) ok = build_one(obj, SPA_GROUPS_SLOT);
    if (!ok && !rt_unwinding) fprintf(stderr, "recomp: spa groups: FAULT: the stage of slot %d was not made\n", slot);
    return 1;
}

/* The five tables. */
static int tables(uint32_t obj, uint32_t t[SPA_GROUPS])
{
    if (!season_spa_groups_stage(obj)) return 0;
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
    t[0] = obj;
    for (int i = 0; i < SPA_GROUPS - 1; i++) {
        t[i + 1] = rd32(g_mem, stages + 4u * (uint32_t)i);
        if (!season_spa_po_is_group(t[i + 1])) return 0;
    }
    return 1;
}

static uint32_t row_club(uint32_t t, int i)
{
    return rd32(g_mem, rd32(g_mem, t + OBJ_TABLE) + (uint32_t)i * ROW_SIZE);
}

int season_spa_groups_clubs(uint32_t obj, uint32_t array_at, uint32_t count_at)
{
    uint32_t t[SPA_GROUPS];
    if (!tables(obj, t)) return 0;
    int n = 0, k = 0;
    for (int g = 0; g < SPA_GROUPS; g++) n += (int16_t)rd16(g_mem, t[g] + OBJ_CLUBS);
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)n);
    for (int g = 0; list && g < SPA_GROUPS; g++)
        for (int i = 0; i < (int16_t)rd16(g_mem, t[g] + OBJ_CLUBS); i++)
            wr32(g_mem, list + 4u * (uint32_t)k++, row_club(t[g], i));
    wr32(g_mem, array_at, list);
    wr16(g_mem, count_at, (uint16_t)k);
    return 1;
}

void season_spa_groups_tags(uint32_t stage, int show)
{
    uint32_t rec = record_of(KEY_THIRD);
    if (!stage || !rec) return;
    for (int i = 0; i < (int16_t)rd16(g_mem, stage + OBJ_CLUBS); i++) {
        uint32_t club = row_club(stage, i), tag = rd32(g_mem, club + CLUB_GROUP);
        if (show && !tag) wr32(g_mem, club + CLUB_GROUP, rec);
        if (!show && tag == rec) wr32(g_mem, club + CLUB_GROUP, 0);
    }
}

/* ---- The class's code ---- */

/* SpaSecondB::set_predicted_positions 0x8582f0 (thiscall, ret): each table sorted by strength, its club i (0 the best)
 * gets position 5 i + 1 (the original 4 i + 1, 0x858418..0x858425). */
void o_008582f0(void);
RT_WRAP(008582f0, spa_groups_positions)
{
    uint32_t obj = cpu.ecx, t[SPA_GROUPS], stats = rd32(g_mem, obj + OBJ_STATS);
    if (!readable(stats) || !tables(obj, t)) {
        cpu.ecx = obj;
        o_008582f0();
        return;
    }
    uint32_t list = season_sizes_game_malloc(4u * SUBGROUPS_CLUBS_MAX);
    for (int g = 0; list && g < SPA_GROUPS && !rt_unwinding; g++) {
        int n = (int16_t)rd16(g_mem, t[g] + OBJ_CLUBS);
        if (n > SUBGROUPS_CLUBS_MAX) n = SUBGROUPS_CLUBS_MAX;
        for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, row_club(t[g], i));
        uint32_t q[4] = {list, (uint32_t)n, 4u, F_BY_STRENGTH};
        call_cdecl(F_QSORT, 4, q);
        for (int i = 0; i < n && !rt_unwinding; i++) {
            uint32_t a[2] = {rd32(g_mem, list + 4u * (uint32_t)i), (uint32_t)(SPA_GROUPS * i + 1)};
            call_this(F_SET_POSITION, stats, 2, a);
        }
    }
    if (rt_unwinding) return;
    season_sizes_game_free(list);
    rt_ret_cdecl(0);
}

/* 1 for the stage number of the fifth group in its season. */
static int fifth(uint32_t obj, uint32_t stage_arg)
{
    return (int8_t)(stage_arg & 0xffu) == SPA_GROUPS_SLOT && season_now(obj);
}

/* SpaSecondB::create_schedule 0x856260 (thiscall (stage, &count, &code, &flag), ret 0x10): the fifth group's schedule is
 * the groups' with the next name code. Only for build_one: a save of an earlier build plays the class's play-off group of
 * stage 3 in 2020/21 (0x857570), and the load calls no create_schedule. */
void o_00856260(void);
RT_WRAP(00856260, spa_groups_schedule)
{
    uint32_t code_at = rt_arg(2);
    int five = building && fifth(cpu.ecx, rt_arg(0));
    if (five) wr32(g_mem, cpu.esp + 4u, 2);
    o_00856260();
    if (!rt_unwinding && five && readable(code_at)) wr16(g_mem, code_at, (uint16_t)(rd16(g_mem, code_at) + 1u));
}

/* SpaSecondB::build_fate_news_text 0x857e20 (the stage is its third argument). */
void o_00857e20(void);
RT_WRAP(00857e20, spa_groups_news)
{
    if (fifth(cpu.ecx, rt_arg(2)) && season_spa_groups_stage(cpu.ecx)) wr32(g_mem, cpu.esp + 0xcu, 2);
    o_00857e20();
}

/* SpaSecondB::set_club_progress 0x858460, thiscall (club, stage, three places), ret 0x14: a group's places p become
 * 4 p - 3 of the 80 in the club's stats (+0x73 the place, +0x74 the best, 1 for 1 to 4, +0x75 the worst, 4 for 1 to 4,
 * 0x858476..0x8584b8). Of five groups 5 p - 4, the scale of the predicted positions. */
void o_00858460(void);
RT_WRAP(00858460, spa_groups_progress)
{
    uint32_t obj = cpu.ecx, club[1] = {rt_arg(0)};
    int stage = (int8_t)(rt_arg(1) & 0xffu), place = rt_arg(2) & 0xff, best = rt_arg(3) & 0xff, worst = rt_arg(4) & 0xff;
    if (stage > SPA_GROUPS_SLOT || !season_spa_groups_stage(obj)) {
        cpu.ecx = obj;
        o_00858460();
        return;
    }
    uint32_t entry = call_this(F_STATS_ENTRY, rd32(g_mem, obj + OBJ_STATS), 1, club);
    if (rt_unwinding) return;
    if (best >= 1 && best <= 4) best = 1;
    if (worst >= 1 && worst <= 4) worst = 4;
    if (readable(entry)) {
        g_mem[entry + 0x73u] = (uint8_t)(SPA_GROUPS * place - (SPA_GROUPS - 1));
        g_mem[entry + 0x74u] = (uint8_t)(SPA_GROUPS * best - (SPA_GROUPS - 1));
        g_mem[entry + 0x75u] = (uint8_t)(SPA_GROUPS * worst - (SPA_GROUPS - 1));
    }
    rt_ret_stdcall(entry, 5);
}
