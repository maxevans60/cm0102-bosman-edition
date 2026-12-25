/* Spain and Portugal. */
#include "win.h"
#include "season_english.h"
#include "season_divisions.h"
#include "season_esp_second.h"
#include "season_spa_groups.h"
#include "season_spa_playoffs.h"
#include "season_names.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define CLUB_NAME 0x04u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u
#define CLUB_REPUTATION 0x80u
#define LEAGUES 0xadadfcu               /* the competition objects, by competition id */
#define LEAGUE_CLUBS 0x3eu              /* s16 rows */
#define LEAGUE_TABLE 0xb1u              /* rows of 0x3b bytes: +0 the club, +0x37 the status */
#define LEAGUE_STAGES 0x0cu             /* the stage objects of a tier of groups (0x8509a3, 0x7d0343) */
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u
#define ST_TITLE 5
#define ST_UP 0
#define ST_PLAYOFF 1
#define ST_DOWN 3
#define ST_HELD 0xfeu                   /* 0x850c2a: stays where it is */
#define ST_BARRED 0xfcu
#define ST_NONE 0xffu
#define F_LINKED 0x00540a50u
#define KEY_LOWER 0x9cf764u             /* A Lower Division */

typedef struct {
    const char *name;
    uint32_t nation, top, second, third, below;     /* keys: the nation, the four tiers (record of the third) */
    int changes;                                     /* season changes seen (RECOMP_TEST_ESP_SECOND_OLD) */
} Nation;

static Nation SPAIN = {"Spain", 0x9cf488u, 0x9cf624u, 0x9cf628u, 0x9cf7b8u, KEY_LOWER, 0};
static Nation PORTUGAL = {"Portugal", 0x9cf434u, 0x9cf60cu, 0x9cf610u, 0x9cf7c0u, 0x9cf620u, 0};

/* The return addresses of the calls of 0x540a50 that the link serves. */
static const uint32_t ASK_SENIOR[] = {0x855c1cu, 0x850103u, 0x8501e3u, 0x8502a3u, 0x8504ceu, 0x7cfe61u, 0x7d15fcu,
                                      RT_RETURN_ADDR};
static const uint32_t ASK_RESERVE[] = {0x850a0eu, 0x850c82u, 0x7d03b6u, 0x7d060bu};

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int env_is(const char *name, const char *value)
{
    const char *v = getenv(name);
    return v && !strcmp(v, value);
}

static int log_on(void)
{
    static int log = -1;
    if (log < 0) log = env_is("RECOMP_ESP_SECOND_LOG", "1");
    return log;
}

static int old_changes(void)
{
    static int n = -1;
    if (n < 0) {
        const char *v = getenv("RECOMP_TEST_ESP_SECOND_OLD");
        n = v ? atoi(v) : 0;
        if (n < 0) n = 0;
    }
    return n;
}

static Nation *nation_of(uint32_t club)
{
    uint32_t nation = rd32(g_mem, club + CLUB_NATION);
    if (!readable(nation)) return NULL;
    int32_t id = (int32_t)rd32(g_mem, nation);
    if (id == (int32_t)rd32(g_mem, SPAIN.nation)) return &SPAIN;
    if (id == (int32_t)rd32(g_mem, PORTUGAL.nation)) return &PORTUGAL;
    return NULL;
}

static int rule_on(const Nation *n)
{
    static int off = -1;
    if (off < 0) off = env_is("RECOMP_ESP_SECOND", "off");
    /* RECOMP_TEST_ESP_SECOND_OLD=<k>: off from the start to the end of the k-th season change of the nation (the
     * season after it plays with the fix, as a game of an older build loaded then). */
    return !off && n && (!old_changes() || n->changes > old_changes()) && season_game_changes();
}

static const char *name_of(uint32_t club) { return season_english_field(club, CLUB_NAME); }

/* The length of a name without trailing spaces (at most 51). */
static size_t name_len(const char *s)
{
    size_t n = 0;
    while (n < 51 && s[n]) n++;
    while (n && s[n - 1] == ' ') n--;
    return n;
}

/* 'b' or 'c' when the last word of a name is B or C, with *base the length of the name before " B"; else 0. */
static char reserve_kind(uint32_t club, size_t *base)
{
    const char *s = name_of(club);
    size_t n = name_len(s);
    if (n < 3 || s[n - 2] != ' ') return 0;
    char k = (char)tolower((unsigned char)s[n - 1]);
    if (k != 'b' && k != 'c') return 0;
    *base = n - 2;
    return k;
}

/* The Spanish and Portuguese clubs by name (lower case), sorted: built at the first look-up after index_reset (each
 * season change, each exchange of the pool, the club moves of a new game) or when the club table moves. */
typedef struct {
    char name[52];
    const Nation *n;
    uint32_t club;
} Named;

static Named *index_rows;
static int index_count = -1;
static uint32_t index_table;

static void index_reset(void) { index_count = -1; }

static void lower_copy(char *out, const char *in, size_t len)
{
    for (size_t i = 0; i < len; i++) out[i] = (char)tolower((unsigned char)in[i]);
    out[len] = 0;
}

static int by_name(const void *a, const void *b) { return strcmp(((const Named *)a)->name, ((const Named *)b)->name); }

static void index_build(void)
{
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT);
    if (index_count >= 0 && table == index_table) return;
    free(index_rows);
    index_rows = NULL;
    index_count = 0;
    index_table = table;
    if (!readable(table) || count <= 0) return;
    index_rows = malloc(sizeof *index_rows * (size_t)count);
    for (int i = 0; index_rows && i < count; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE;
        const Nation *n = nation_of(club);
        if (!n) continue;
        Named *e = &index_rows[index_count++];
        lower_copy(e->name, name_of(club), name_len(name_of(club)));
        e->n = n;
        e->club = club;
    }
    qsort(index_rows, (size_t)index_count, sizeof *index_rows, by_name);
}

/* The club of the nation n named name[0..len) followed by suffix (NULL: none, else " B" or " C"), or 0. Names
 * compare whole and without case. */
static uint32_t find_named(const Nation *n, const char *name, size_t len, const char *suffix)
{
    char want[64];
    size_t extra = suffix ? strlen(suffix) : 0;
    if (len + extra > 51) return 0;
    lower_copy(want, name, len);
    if (suffix) lower_copy(want + len, suffix, extra);
    index_build();
    int lo = 0, hi = index_count;
    while (lo < hi) {                                   /* the first row not below want */
        int mid = (lo + hi) / 2;
        if (strcmp(index_rows[mid].name, want) < 0) lo = mid + 1;
        else hi = mid;
    }
    for (int i = lo; i < index_count && !strcmp(index_rows[i].name, want); i++)
        if (index_rows[i].n == n) return index_rows[i].club;
    return 0;
}

/* Reserve sides whose name does not hold their club's name, with the club above each, in the order looked
 * for. */
static const struct { const char *club, *above[2]; } NAMED[] = {
    {"CF Peralada-Girona B", {"Girona FC", NULL}},              /* March 2018, Second Division B3 */
    {"C.D. Numancia B", {"C.D. Numancia de Soria", NULL}},      /* 3.9.68 and 2005 to 2013, Lower Division */
    {"C.Polideportivo Ejido B", {"Polideportivo Ejido", NULL}},
    {"UCAM Murcia B", {"UCAM Murcia CF", NULL}},
    {"Real Sociedad C", {"Real Sociedad C.F. B", NULL}},        /* March 2020 on, Lower Division */
    {"Sevilla FC C", {"Sevilla C.F. B", NULL}},
    {"UD Las Palmas C", {"U.D. Las Palmas B", "UD Las Palmas B"}},
};

static uint32_t find_whole(const Nation *n, const char *name) { return find_named(n, name, strlen(name), NULL); }

/* The club above a B or C side by name (its first team, or the C side's B side), or 0. */
static uint32_t named_above(const Nation *n, uint32_t club)
{
    size_t base;
    const char *s = name_of(club);
    for (size_t i = 0; i < sizeof NAMED / sizeof *NAMED; i++) {
        if (strlen(NAMED[i].club) != name_len(s) || strncasecmp(s, NAMED[i].club, name_len(s))) continue;
        for (int j = 0; j < 2 && NAMED[i].above[j]; j++) {
            uint32_t up = find_whole(n, NAMED[i].above[j]);
            if (up) return up;
        }
        return 0;
    }
    char k = reserve_kind(club, &base);
    if (!k) return 0;
    if (k == 'c') {
        uint32_t b = find_named(n, s, base, " B");
        if (b) return b;
    }
    return find_named(n, s, base, NULL);
}

/* The club below a club by name (a first team's B side, or its C side with none; a B side's C side), or 0. */
static uint32_t named_below(const Nation *n, uint32_t club)
{
    size_t base;
    const char *s = name_of(club);
    for (size_t i = 0; i < sizeof NAMED / sizeof *NAMED; i++)
        for (int j = 0; j < 2 && NAMED[i].above[j]; j++)
            if (strlen(NAMED[i].above[j]) == name_len(s) && !strncasecmp(s, NAMED[i].above[j], name_len(s))) {
                uint32_t down = find_whole(n, NAMED[i].club);
                if (down) return down;
            }
    char k = reserve_kind(club, &base);
    if (k == 'c') return 0;
    if (k == 'b') return find_named(n, s, base, " C");
    size_t len = name_len(s);
    uint32_t b = find_named(n, s, len, " B");
    return b ? b : find_named(n, s, len, " C");
}

static int listed(uint32_t ret, const uint32_t *list, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (list[i] == ret) return 1;
    return 0;
}

static int quiet;                      /* the calls of above_of log no link */

static void log_link(const char *role, uint32_t club, uint32_t link, uint32_t ret)
{
    if (log_on() && !quiet)
        fprintf(stderr, "recomp: esp second: %.51s: %s %.51s (call at 0x%x)\n", name_of(club), role, name_of(link),
                ret);
}

/* club_get_linked_b_team 0x540a50, cdecl (club, int *out, need_league). */
void o_00540a50(void);
RT_WRAP(00540a50, esp_second_link)
{
    uint32_t ret = rd32(g_mem, cpu.esp), club = rd32(g_mem, cpu.esp + 4), out = rd32(g_mem, cpu.esp + 8);
    int senior = listed(ret, ASK_SENIOR, sizeof ASK_SENIOR / sizeof *ASK_SENIOR);
    int reserve = !senior && listed(ret, ASK_RESERVE, sizeof ASK_RESERVE / sizeof *ASK_RESERVE);
    o_00540a50();
    if (rt_unwinding || (!senior && !reserve) || !readable(club)) return;
    Nation *n = nation_of(club);
    if (!rule_on(n)) return;
    uint32_t r = cpu.eax, link = 0;
    if (senior && !r) {
        link = named_above(n, club);
        if (link) log_link("plays below", club, link, ret);
    } else if (reserve) {
        size_t base;
        if (reserve_kind(club, &base) == 'b') link = named_below(n, club);   /* a B side's C side, even when paired */
        else if (!r) link = named_below(n, club);
        if (link) log_link("plays above", club, link, ret);
    }
    if (!link) return;
    if (readable(out)) wr32(g_mem, out, reserve ? 1u : 0u);
    cpu.eax = link;
}

/* The clubs above a reserve side (B or C by name, or a B side of the key pairs): up to two (a C side's B side and
 * first team). */
static int above_of(uint32_t club, uint32_t up[2])
{
    size_t base;
    if (!reserve_kind(club, &base)) return 0;
    int k = 0;
    Cpu saved = cpu;
    quiet++;
    uint32_t a[3] = {club, 0, 0};
    uint32_t first = rt_callback(F_LINKED, 3, a);
    if (!rt_unwinding && readable(first)) {
        up[k++] = first;
        if (reserve_kind(first, &base)) {               /* a C side: its B side, then the B side's first team */
            uint32_t b[3] = {first, 0, 0};
            uint32_t top = rt_callback(F_LINKED, 3, b);
            if (!rt_unwinding && readable(top)) up[k++] = top;
        }
    }
    quiet--;
    if (rt_unwinding) return 0;
    cpu = saved;
    return k;
}

/* The tier of a division of a nation. */
static int tier_of(const Nation *n, uint32_t div)
{
    if (!readable(div)) return 5;
    int32_t id = (int32_t)rd32(g_mem, div);
    if (id == (int32_t)rd32(g_mem, n->top)) return 1;
    if (id == (int32_t)rd32(g_mem, n->second)) return 2;
    if (id == (int32_t)rd32(g_mem, n->third)) return 3;
    return 4;
}

/* The division of a club: as the club moves of a new game plan it while they run (season_esp_barred; 0 for a club
 * that they take out of its division), else its own. */
static uint32_t (*planned_div)(uint32_t club);

static uint32_t div_of(uint32_t club)
{
    return planned_div ? planned_div(club) : rd32(g_mem, club + CLUB_DIVISION);
}

/* The lowest tier (1 to 4) of the clubs above a reserve side that play in a division, or 5 for none: a reserve side
 * plays below each of them (a C side below its B side and its first team). */
static int above_tier(const Nation *n, uint32_t club)
{
    uint32_t up[2];
    int k = above_of(club, up), low = 0;
    for (int i = 0; i < k; i++) {
        int t = tier_of(n, div_of(up[i]));
        if (t <= 4 && t > low) low = t;
    }
    return low ? low : 5;
}

/* 1 when a reserve side plays in the division of a club above it, or above that club, within the top three tiers. */
static int too_high(const Nation *n, uint32_t club)
{
    int t = tier_of(n, rd32(g_mem, club + CLUB_DIVISION)), a = above_tier(n, club);
    return t <= 3 && a <= 4 && a >= t;
}

int season_esp_barred(uint32_t club, uint32_t div, uint32_t (*planned)(uint32_t club))
{
    if (!readable(club) || !readable(div)) return 0;
    Nation *n = nation_of(club);
    if (!rule_on(n)) return 0;
    int t = tier_of(n, div);
    if (t > 3) return 0;
    planned_div = planned;
    int a = above_tier(n, club);
    planned_div = NULL;
    return a <= 4 && a >= t;
}

void season_esp_second_moves(void) { index_reset(); }

/* The league object of a key (0 when none). */
static uint32_t league_of(uint32_t key)
{
    uint32_t leagues = rd32(g_mem, LEAGUES);
    int32_t id = (int32_t)rd32(g_mem, key);
    if (!readable(leagues) || id < 0 || id > 0xffff) return 0;
    uint32_t league = rd32(g_mem, leagues + 4u * (uint32_t)id);
    return readable(league) ? league : 0;
}

static uint32_t table_of(uint32_t league, int *n)
{
    *n = 0;
    if (!readable(league)) return 0;
    uint32_t table = rd32(g_mem, league + LEAGUE_TABLE);
    int rows = (int16_t)rd16(g_mem, league + LEAGUE_CLUBS);
    if (!readable(table) || rows <= 0 || rows > 64) return 0;
    *n = rows;
    return table;
}

/* The tables of the third tier: its object and its stage objects (the groups, as 0x8509a3..0x8509ca). */
static int third_tables(const Nation *n, uint32_t *out, int max)
{
    uint32_t obj = league_of(n->third);
    int k = 0, rows;
    if (!obj) return 0;
    if (table_of(obj, &rows)) out[k++] = obj;
    uint32_t stages = rd32(g_mem, obj + LEAGUE_STAGES);
    int series = season_divisions_por_layout(obj);      /* Portugal: 3 to 8 real series (0.7.4 slice 12c) */
    for (int i = 0; readable(stages) && i < (series ? series - 1 : 4) && k < max; i++) {
        uint32_t st = rd32(g_mem, stages + 4u * (uint32_t)i);
        /* Groups only: Spain's play-off of 0.7.4 slice 11 puts Cup_Stages in slots 1 to 3 (season_spa_playoffs.h). */
        if (season_spa_po_is_group(st) && table_of(st, &rows)) out[k++] = st;
    }
    return k;
}

static int up_status(int s) { return s == ST_TITLE || s == ST_UP || s == ST_PLAYOFF; }

/* The first row of a table with status from, the best placed first, gets status to (not a row in skip). Returns 1
 * when one did. */
static int first_row(uint32_t league, uint8_t from, uint8_t to, const char *skip)
{
    int rows;
    uint32_t table = table_of(league, &rows);
    for (int i = 0; i < rows; i++) {
        uint32_t row = table + (uint32_t)i * ROW_SIZE;
        if (g_mem[row + ROW_STATUS] != from || (skip && skip[i])) continue;
        g_mem[row + ROW_STATUS] = to;
        if (log_on())
            fprintf(stderr, "recomp: esp second: %.51s takes status %d in place of a reserve side\n",
                    name_of(rd32(g_mem, row)), to == ST_NONE ? -1 : to);
        return 1;
    }
    return 0;
}

/* The status of a club's row in a table, or -1 when it has none there. */
static int row_status(uint32_t table, int rows, uint32_t club)
{
    for (int i = 0; i < rows; i++)
        if (rd32(g_mem, table + (uint32_t)i * ROW_SIZE) == club) return g_mem[table + (uint32_t)i * ROW_SIZE + ROW_STATUS];
    return -1;
}

/* 1 when a reserve side of a table of the second. */
static int may_not_go_up(const Nation *n, uint32_t club, int tier)
{
    if (!readable(club)) return 0;
    if (tier == 2) return above_tier(n, club) <= 4;
    uint32_t up[2];
    int k = above_of(club, up), top_rows;
    uint32_t top = table_of(league_of(n->top), &top_rows);
    for (int i = 0; i < k; i++) {
        int t = tier_of(n, rd32(g_mem, up[i] + CLUB_DIVISION));
        if ((t >= 2 && t <= 4) || (t == 1 && row_status(top, top_rows, up[i]) == ST_DOWN)) return 1;
    }
    return 0;
}

/* Before the original: a reserve side that may not go up and holds the title, promotion or the play-off gets 0xfc,
 * and its place goes to the best placed row of 0xff that is no such side, as the original hands on a place
 * (0x850e8e). */
static void shift_up(const Nation *n, uint32_t league, int tier)
{
    int rows;
    uint32_t table = table_of(league, &rows);
    char barred[64] = {0};
    for (int i = 0; i < rows; i++) barred[i] = may_not_go_up(n, rd32(g_mem, table + (uint32_t)i * ROW_SIZE), tier);
    for (int i = 0; i < rows; i++) {
        uint32_t row = table + (uint32_t)i * ROW_SIZE;
        uint8_t s = g_mem[row + ROW_STATUS];
        if (!barred[i] || s == ST_DOWN) continue;
        g_mem[row + ROW_STATUS] = ST_BARRED;
        if (up_status(s)) {
            if (log_on())
                fprintf(stderr, "recomp: esp second: %.51s held status %d of tier %d\n", name_of(rd32(g_mem, row)), s,
                        tier);
            first_row(league, ST_NONE, s, barred);
        }
    }
}

/* After the original. */
/* 1 when a reserve side of the table (tier) shares the tier with a club above it, or plays above it, and that club
 * does not go up out of this table at this change (a club above that goes up leaves it below). */
static int stays_too_high(const Nation *n, uint32_t table, int rows, uint32_t club, int tier)
{
    if (tier_of(n, rd32(g_mem, club + CLUB_DIVISION)) != tier) return 0;
    uint32_t up[2];
    int k = above_of(club, up);
    for (int i = 0; i < k; i++) {
        int t = tier_of(n, rd32(g_mem, up[i] + CLUB_DIVISION));
        if (t > 4 || t < tier) continue;
        int s = row_status(table, rows, up[i]);
        if (s == ST_TITLE || s == ST_UP) continue;
        return 1;
    }
    return 0;
}

static void old_save_down(const Nation *n, uint32_t league, int tier)
{
    int rows;
    uint32_t table = table_of(league, &rows);
    char stay_skip[64] = {0}, up_skip[64] = {0}, high[64] = {0};
    for (int i = 0; i < rows; i++) {
        uint32_t club = rd32(g_mem, table + (uint32_t)i * ROW_SIZE);
        int a = readable(club) ? above_tier(n, club) : 5;
        stay_skip[i] = a <= 4;
        up_skip[i] = a <= 4 && a >= tier - 1;
        high[i] = readable(club) && stays_too_high(n, table, rows, club, tier);
    }
    int down = 0;
    for (int i = 0; i < rows; i++) {
        uint32_t row = table + (uint32_t)i * ROW_SIZE, club = rd32(g_mem, row);
        uint8_t s = g_mem[row + ROW_STATUS];
        if (!high[i] || s == ST_DOWN) continue;
        g_mem[row + ROW_STATUS] = ST_DOWN;
        down++;
        if (log_on())
            fprintf(stderr, "recomp: esp second: %.51s goes down from %.51s (a club above it plays there or "
                    "higher)\n", name_of(club), win_str(rd32(g_mem, club + CLUB_DIVISION) + 4));
        if (tier > 1 && up_status(s)) first_row(league, ST_NONE, s, up_skip);
    }
    for (int k = 0; k < down && tier < 3; k++)          /* the best placed club of status 3 stays up */
        if (!first_row(league, ST_DOWN, tier == 1 ? ST_NONE : ST_HELD, stay_skip) && log_on())
            fprintf(stderr, "recomp: esp second: no club of status 3 stays up for a reserve side in tier %d\n", tier);
}

/* The reserve sides of the top three tiers, and those too high. */
static void census(const Nation *n, const char *when)
{
    if (!log_on()) return;
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT), per[4] = {0}, high = 0;
    for (int i = 0; readable(table) && i < count; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE;
        size_t base;
        if (nation_of(club) != n || !reserve_kind(club, &base)) continue;
        int t = tier_of(n, rd32(g_mem, club + CLUB_DIVISION));
        if (t > 3) continue;
        per[t]++;
        if (too_high(n, club)) {
            high++;
            fprintf(stderr, "recomp: esp second: %s: %.51s is too high in %.51s\n", n->name, name_of(club),
                    win_str(rd32(g_mem, club + CLUB_DIVISION) + 4));
        }
    }
    fprintf(stderr, "recomp: esp second: census %s %s: reserve sides tier 1 %d, tier 2 %d, tier 3 %d; too high %d\n",
            n->name, when, per[1], per[2], per[3], high);
}

/* RECOMP_TEST_ESP_SECOND_PUT: each named club changes places with the club of a row of its own table, at the first
 * season change of its nation, or at the k-th with "<club>:<row>@<k>". */
static void test_put(const Nation *n)
{
    const char *v = getenv("RECOMP_TEST_ESP_SECOND_PUT");
    if (!v) return;
    char buf[512];
    snprintf(buf, sizeof buf, "%s", v);
    char *save = NULL;
    for (char *item = strtok_r(buf, ",", &save); item; item = strtok_r(NULL, ",", &save)) {
        char *at = strrchr(item, '@');
        int when = 1;
        if (at) {
            *at = 0;
            when = atoi(at + 1);
        }
        char *colon = strrchr(item, ':');
        if (!colon || when != n->changes) continue;
        *colon = 0;
        int want = atoi(colon + 1) - 1;
        uint32_t club = find_named(n, item, strlen(item), NULL);
        if (!club) continue;
        uint32_t leagues[10] = {league_of(n->top), league_of(n->second)};
        int nl = 2 + third_tables(n, leagues + 2, 8);
        for (int l = 0; l < nl; l++) {
            int rows;
            uint32_t t = table_of(leagues[l], &rows);
            for (int i = 0; i < rows && want >= 0 && want < rows; i++) {
                if (rd32(g_mem, t + (uint32_t)i * ROW_SIZE) != club) continue;
                uint32_t a = t + (uint32_t)i * ROW_SIZE, b = t + (uint32_t)want * ROW_SIZE;
                wr32(g_mem, a, rd32(g_mem, b));
                wr32(g_mem, b, club);
                fprintf(stderr, "recomp: esp second: test: %.51s takes row %d (status %d) from %.51s\n", item, want + 1,
                        g_mem[b + ROW_STATUS], name_of(rd32(g_mem, a)));
                break;
            }
        }
    }
}

/* The fifth group of 2020/21 (0.7.4 S14), which 0x850970 does not know: its two rules of the third tier. */
static void fifth_group(const Nation *n, uint32_t self, uint32_t stage)
{
    int rows, top_rows, second_rows;
    uint32_t table = table_of(stage, &rows), top = table_of(league_of(n->top), &top_rows);
    uint32_t second = table_of(league_of(n->second), &second_rows);
    for (int i = 0; i < rows && !rt_unwinding; i++) {
        uint32_t row = table + (uint32_t)i * ROW_SIZE, club = rd32(g_mem, row), up[2];
        int k = readable(club) ? above_of(club, up) : 0, s = g_mem[row + ROW_STATUS];
        for (int j = 0; j < k && s != ST_DOWN; j++) {
            int t = tier_of(n, rd32(g_mem, up[j] + CLUB_DIVISION));
            int down = t == 1 ? row_status(top, top_rows, up[j]) == ST_DOWN
                     : t == 2 && row_status(second, second_rows, up[j]) == ST_DOWN;
            if (t != 2 && !(t == 1 && down)) continue;
            s = t == 2 && down ? ST_DOWN : ST_HELD;
            int was_up = g_mem[row + ROW_STATUS] == ST_UP;
            g_mem[row + ROW_STATUS] = (uint8_t)s;
            if (was_up) first_row(stage, ST_NONE, ST_UP, NULL);
            if (s == ST_DOWN) {
                Cpu saved = cpu;
                uint32_t a[4] = {rd32(g_mem, self + 4u), club, up[j], 1};
                cpu.ecx = league_of(n->third);
                rt_callback(0x0048ece0u, 4, a);
                if (!rt_unwinding) cpu = saved;
            }
        }
    }
}

/* SpaFirst::resolve_b_team_clashes 0x850970 and PorPrm::apply_b_team_promotion_limits 0x7d0320: thiscall, no
 * arguments, ret 0. */
static void season_change(Nation *n, void (*original)(void))
{
    uint32_t self = cpu.ecx;
    n->changes++;
    index_reset();
    test_put(n);
    int on = rule_on(n);
    if (on) {
        census(n, "before");
        shift_up(n, league_of(n->second), 2);
        uint32_t groups[8];
        int ng = third_tables(n, groups, 8);
        for (int i = 0; i < ng; i++) shift_up(n, groups[i], 3);
    }
    /* 0x850970 reads slots 0 to 2 of the third tier as group tables (0x8509a3..0x8509ca). */
    uint32_t hidden[2] = {0, 0}, five = n == &SPAIN ? season_spa_groups_stage(0) : 0;
    if (n == &SPAIN) season_spa_po_hide(0, hidden);
    season_spa_groups_tags(five, 0);            /* a tag that 0x850970 does not know: it passes a club with none */
    cpu.ecx = self;
    original();
    season_spa_groups_tags(five, 1);
    if (five && !rt_unwinding) fifth_group(n, self, five);
    if (n == &SPAIN) season_spa_po_show(0, hidden);    /* also while unwinding: the slots stay live */
    if (rt_unwinding || !on) return;
    old_save_down(n, self, 1);
    old_save_down(n, league_of(n->second), 2);
    uint32_t groups[8];
    int ng = third_tables(n, groups, 8);
    for (int i = 0; i < ng; i++) old_save_down(n, groups[i], 3);
}

void o_00850970(void);
RT_WRAP(00850970, esp_second_spain) { season_change(&SPAIN, o_00850970); }
void o_007d0320(void);
RT_WRAP(007d0320, esp_second_portugal)
{
    season_divisions_por_swap(1);
    season_change(&PORTUGAL, o_007d0320);
    season_divisions_por_swap(0);
}

/* RECOMP_TEST_ESP_SECOND_REP=1 (tests only): before the pool of 0x7cff70 each Portuguese B or C side of the Third
 * Division and A Lower Division gets the highest reputation (club +0x80), so that the original would take it first.
 * */
static void test_rep(void)
{
    if (!env_is("RECOMP_TEST_ESP_SECOND_REP", "1")) return;
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT);
    for (int i = 0; readable(table) && i < count; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE, div = rd32(g_mem, club + CLUB_DIVISION);
        size_t base;
        if (!readable(div) || nation_of(club) != &PORTUGAL || !reserve_kind(club, &base)) continue;
        int32_t id = (int32_t)rd32(g_mem, div);
        if (id == (int32_t)rd32(g_mem, PORTUGAL.below) || id == (int32_t)rd32(g_mem, KEY_LOWER))
            wr16(g_mem, club + CLUB_REPUTATION, 10000);
    }
}

int season_esp_second_barred(uint32_t club)
{
    if (!rule_on(&PORTUGAL) || nation_of(club) != &PORTUGAL) return 0;
    int a = above_tier(&PORTUGAL, club);
    return a == 3 || a == 4;
}

/* The B and C sides that leave the pool of 0x7cff70 for the call, with their divisions. */
static uint32_t *hidden_club, *hidden_div;
static int nhidden;

void season_esp_second_pool(uint32_t nation_key, int phase)
{
    if (nation_key != PORTUGAL.nation) return;
    if (phase == 0) {
        nhidden = 0;
        index_reset();
        test_rep();
        if (!rule_on(&PORTUGAL)) return;
        uint32_t table = rd32(g_mem, CLUBS);
        int count = (int)rd32(g_mem, CLUB_COUNT);
        hidden_club = malloc(sizeof *hidden_club * (size_t)(count > 0 ? count : 1));
        hidden_div = malloc(sizeof *hidden_div * (size_t)(count > 0 ? count : 1));
        for (int i = 0; hidden_club && hidden_div && readable(table) && i < count; i++) {
            uint32_t club = table + (uint32_t)i * CLUB_SIZE, div = rd32(g_mem, club + CLUB_DIVISION);
            if (!readable(div) || nation_of(club) != &PORTUGAL) continue;
            int32_t id = (int32_t)rd32(g_mem, div);
            if (id != (int32_t)rd32(g_mem, PORTUGAL.below) && id != (int32_t)rd32(g_mem, KEY_LOWER)) continue;
            int a = above_tier(&PORTUGAL, club);         /* a club above it in the Second Division B or lower */
            if (a < 3 || a > 4) continue;
            hidden_club[nhidden] = club;
            hidden_div[nhidden++] = div;
            wr32(g_mem, club + CLUB_DIVISION, 0);
            if (log_on())
                fprintf(stderr, "recomp: esp second: %.51s stays out of the Second Division B pool (a club above "
                        "it plays there)\n", name_of(club));
        }
        return;
    }
    for (int i = 0; i < nhidden; i++) wr32(g_mem, hidden_club[i] + CLUB_DIVISION, hidden_div[i]);
    nhidden = 0;
    free(hidden_club);
    free(hidden_div);
    hidden_club = hidden_div = NULL;
    if (!rt_unwinding) census(&PORTUGAL, "after the exchange");
}
