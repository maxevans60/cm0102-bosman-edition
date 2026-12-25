/* The Japanese transition season of 2026 (0.7.4 slice 22, item S05; rows aus-jap-kor-214 and -241, season 2025/26).
 * */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_calendar_move.h"
#include "season_change.h"
#include "season_clubs.h"
#include "season_jap_vision.h"
#include "season_jap_vision_plan.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_subgroups.h"

#include <stdio.h>
#include <string.h>

#define F_CHAMPIONS_RECORD 0x00868c50u
#define F_FINALIST_RECORD 0x0086c000u
#define F_NEW 0x00944cf1u
#define STAFF_RECORDS 0x00dd7f00u
#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_ORDER 0xa3u
#define COMP_DATES 0xa9u
#define COMP_MATCH_FLAGS 0xabu
#define COMP_TABLE 0xb1u
#define COMP_PLACES 0xbeu               /* four bytes: up, up play-off, down play-off, down */
#define RULE_FLAGS 0xd9u
#define FLAG_CHAMPION 0x1u
#define MATCH_FLAGS 0x1u                /* +0xab in this form: penalties with no extra time */
#define SORTED_LEAGUE 0x00b679fcu
#define ORDER_GLOBAL 0x00b67a00u
#define ROW_SIZE 0x3bu
#define ROW_POINTS 0x19u
#define ROW_HOME_POINTS 0x27u
#define ROW_AWAY_POINTS 0x35u
#define ROW_STATUS 0x37u
#define ST_CHAMPION 5
#define CLUB_NAME 4u
#define CLUB_DIVISION 0x57u
#define CLUB_LAST_PLACE 0x5fu
#define FIXED_SIZE 0x10u
#define CLUB_NATION 0x53u
#define CLUB_REPUTATION 0x80u
#define REC_NATION 0x5du
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define NATION_COUNT 0xae2350u
#define KEY_J1 0x009cf65cu              /* the record id of J1 (0x665a00, season_cup_sizes_east.c JAP_J1) */
#define ROW_HEAD_TO_HEAD 5u             /* the row's list of results against each other club, or 0 */
#define HEAD_TO_HEAD_SIZE 0xeu
#define F_ADD_ROW 0x00687430u           /* League::init_table_row, thiscall (row, club, 0, 0) */
#define ROW_CLUB_COUNT 0x3au            /* the clubs of the table in each row (0x68755d) */
#define ROW_GOALS 0x15u                 /* s16 for, +2 against (the overall block +0x11, 0x687523..0x687549) */
#define LEAST_TIES 4                   /* more than the class's 3 stages of J1 */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static const char *file_of(uint32_t obj)
{
    const char *f = readable(obj) ? season_change_file(obj) : NULL;
    return f && (!strcmp(f, "jap_j1") || !strcmp(f, "jap_j2")) ? f : NULL;
}

static int is_j1(uint32_t obj)
{
    const char *f = file_of(obj);
    return f && !strcmp(f, "jap_j1");
}

static int edition(uint32_t obj) { return (int16_t)rd16(g_mem, obj + COMP_YEAR); }
static const char *club_name(uint32_t c) { return readable(c) ? season_english_field(c, CLUB_NAME) : "?"; }

/* The edition is the transition season now (its set-up and its fixtures). */
static int now(uint32_t obj)
{
    const char *f = file_of(obj);
    return f && season_sizes_on() && season_move_state_of(obj, f) == SEASON_MOVE_LONG;
}

static int edition_of_form(uint32_t obj)
{
    const char *f = file_of(obj);
    const SeasonMove *m = f ? season_move_of(f) : NULL;
    return m && season_sizes_on() && season_changing_rules() && edition(obj) == season_move_long_edition(m) &&
           season_start_year() < edition(obj);
}

/* The ties stopped (stop_ties): the form's match flags with the champion row that the form's rules took away. */
static int stopped(uint32_t obj)
{
    return edition_of_form(obj) && rd16(g_mem, obj + COMP_MATCH_FLAGS) == MATCH_FLAGS &&
           (rd16(g_mem, obj + RULE_FLAGS) & FLAG_CHAMPION);
}

/* A league made as the transition season: the edition of the move, with the ties' stage count. */
int season_jap_vision_live(uint32_t obj)
{
    if (!edition_of_form(obj)) return 0;
    if (stopped(obj)) return 1;             /* the count is that of the ties made */
    int ties = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    return is_j1(obj) ? ties >= LEAST_TIES && ties <= JAP_VISION_CLUBS / 2
                      : ties >= 4 * JAP_VISION_GROUPS && ties <= JAP_VISION_CLUBS && ties % JAP_VISION_GROUPS == 0;
}

/* ---- The J3 clubs ---- */

/* The clubs that join n J2 clubs, at most JAP_VISION_CLUBS - n, so that the four groups are level. */
static int joiners(uint32_t obj, int n, uint32_t *out)
{
    uint32_t rec = rd32(g_mem, obj + COMP_RECORD), table = rd32(g_mem, CLUBS);
    uint32_t nation = readable(rec) ? rd32(g_mem, rec + REC_NATION) : 0;
    int count = (int)rd32(g_mem, CLUB_COUNT), last = count - 2 * (int)rd32(g_mem, NATION_COUNT), m = 0;
    int want = JAP_VISION_CLUBS - n, key[JAP_VISION_CLUBS];
    if (!readable(table) || !nation || n < 0 || want <= 0) return 0;
    uint32_t taken[JAP_VISION_REAL] = {0};          /* one record of a club: those of J1 and J2 first, then the first */
    for (int i = 0; i < last; i++) {
        uint32_t c = table + (uint32_t)i * CLUB_SIZE, in = rd32(g_mem, c + CLUB_DIVISION);
        if (rd32(g_mem, c + CLUB_NATION) != nation || !readable(in)) continue;
        int slot = in == rec || rd32(g_mem, in) == rd32(g_mem, KEY_J1) ? jap_vision_slot(club_name(c)) : -1;
        if (slot >= 0) taken[slot] = c;
    }
    for (int i = 0; i < last; i++) {
        uint32_t c = table + (uint32_t)i * CLUB_SIZE, in = rd32(g_mem, c + CLUB_DIVISION);
        if (rd32(g_mem, c + CLUB_NATION) != nation || in == rec) continue;
        if (readable(in) && rd32(g_mem, in) == rd32(g_mem, KEY_J1)) continue;
        int slot = season_clubs_reserve_name(club_name(c)) ? -1 : jap_vision_slot(club_name(c));
        if (slot < 0 || taken[slot]) continue;          /* L28: only clubs that played there */
        taken[slot] = c;
        /* Insertion by the key, level keys in the order of the club table; only the best `want` stay. */
        int k = (int16_t)rd16(g_mem, c + CLUB_REPUTATION);
        if (m == want && key[want - 1] >= k) continue;
        int j = m < want ? m++ : want - 1;
        for (; j > 0 && key[j - 1] < k; j--) out[j] = out[j - 1], key[j] = key[j - 1];
        out[j] = c;
        key[j] = k;
    }
    int odd = (n + m) % JAP_VISION_GROUPS;
    return m > odd ? m - odd : 0;
}

int season_jap_vision_rows_of(uint32_t obj, int n)
{
    uint32_t list[JAP_VISION_CLUBS];
    if (!file_of(obj) || is_j1(obj) || !now(obj) || !season_jap_vision_live(obj)) return 0;
    return n + joiners(obj, n, list);
}

int season_jap_vision_joined(uint32_t obj)
{
    if (!file_of(obj) || is_j1(obj) || !season_jap_vision_live(obj) || !readable(rd32(g_mem, obj + COMP_TABLE))) return 0;
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS), k = 0;
    for (int i = 0; i < n && i < JAP_VISION_CLUBS; i++) {
        uint32_t c = rd32(g_mem, rd32(g_mem, obj + COMP_TABLE) + (uint32_t)i * ROW_SIZE);
        k += readable(c) && rd32(g_mem, c + CLUB_DIVISION) != rd32(g_mem, obj + COMP_RECORD);
    }
    return k;
}

/* JapJ2::create_table 0x665030 (thiscall, no arguments; eax 1 when the table is made). */
void o_00665030(void);
RT_WRAP(00665030, j2_create_table)
{
    uint32_t self = cpu.ecx;
    o_00665030();
    if (rt_unwinding || !cpu.eax || !file_of(self) || !now(self) || !season_jap_vision_live(self)) return;
    Cpu after = cpu;
    uint32_t list[JAP_VISION_CLUBS];
    int n = (int16_t)rd16(g_mem, self + COMP_CLUBS), m = joiners(self, n, list);
    int total = (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT);
    if (n + m != total) {
        fprintf(stderr, "recomp: jap vision: jap_j2 %d: FAULT: %d J2 and %d other clubs for %d places\n", edition(self), n,
                m, total);
        return;
    }
    uint32_t table = rd32(g_mem, self + COMP_TABLE);
    /* 0x687430 gives a row. */
    uint32_t size = (uint32_t)(total - 1) * HEAD_TO_HEAD_SIZE, longer[JAP_VISION_CLUBS] = {0};
    int ok = n <= JAP_VISION_CLUBS;
    for (int i = 0; i < n && ok; i++) {
        if (!readable(rd32(g_mem, table + (uint32_t)i * ROW_SIZE + ROW_HEAD_TO_HEAD))) continue;
        longer[i] = season_sizes_game_malloc(size);
        if (rt_unwinding) return;
        ok = longer[i] != 0;
        if (ok) memset(g_mem + longer[i], 0, size);
    }
    for (int i = 0; i < n && i < JAP_VISION_CLUBS; i++) {
        uint32_t row = table + (uint32_t)i * ROW_SIZE, drop = longer[i];
        if (ok) g_mem[row + ROW_CLUB_COUNT] = (uint8_t)total;
        if (!drop) continue;
        if (ok) {
            drop = rd32(g_mem, row + ROW_HEAD_TO_HEAD);
            wr32(g_mem, row + ROW_HEAD_TO_HEAD, longer[i]);
        }
        season_sizes_game_free(drop);
        if (rt_unwinding) return;
    }
    if (!ok) {
        fprintf(stderr, "recomp: jap vision: jap_j2 %d: FAULT: no room for the lists of %d rows\n", edition(self), total);
        cpu = after;
        return;
    }
    wr16(g_mem, self + COMP_CLUBS, (uint16_t)total);
    for (int i = 0; i < m; i++) {
        uint32_t a[4] = {(uint32_t)(n + i), list[i], 0, 0};
        call_this(F_ADD_ROW, self, 4, a);
        if (rt_unwinding) return;
        fprintf(stderr, "recomp: jap vision: jap_j2 %d: %.40s joins\n", edition(self), club_name(list[i]));
    }
    cpu = after;
}

int season_jap_vision_regions(uint32_t obj, int n, int *east, int *west)
{
    if (n < 2 * LEAST_TIES || n > JAP_VISION_CLUBS || !now(obj) || season_sizes_kept(obj)) return 0;
    if (!is_j1(obj)) {          /* two groups of J2 and J3 (create_schedule runs inside set_up_rules, before the rules step) */
        uint32_t list[JAP_VISION_CLUBS];
        int total = n + joiners(obj, n, list);
        if (total % JAP_VISION_GROUPS || total < 4 * JAP_VISION_GROUPS) return 0;
        *east = *west = total / JAP_VISION_GROUPS;
        return 1;
    }
    if (n % 2) return 0;
    *east = *west = n / 2;
    return 1;
}

/* ---- The regions of a table ---- */

typedef struct {
    uint32_t obj;
    int year, n, region[JAP_VISION_CLUBS];
    uint32_t club[JAP_VISION_CLUBS];
} Regions;

static Regions cache[2];

static uint32_t row_at(uint32_t obj, int i) { return rd32(g_mem, obj + COMP_TABLE) + (uint32_t)i * ROW_SIZE; }

static Regions *regions_of(uint32_t obj, int fresh)
{
    Regions *g = &cache[is_j1(obj) ? 0 : 1];
    if (!fresh && g->obj == obj && g->year == edition(obj)) return g;
    g->obj = 0;
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    if (n < 2 || n > JAP_VISION_CLUBS || n % 2 || !readable(rd32(g_mem, obj + COMP_TABLE))) return NULL;
    const char *name[JAP_VISION_CLUBS];
    unsigned id[JAP_VISION_CLUBS];
    for (int i = 0; i < n; i++) {
        uint32_t c = rd32(g_mem, row_at(obj, i));
        if (!readable(c)) return NULL;
        g->club[i] = c;
        name[i] = club_name(c);
        id[i] = rd32(g_mem, c);
    }
    if (!(is_j1(obj) ? jap_vision_regions(n, name, id, g->region) : jap_vision_groups(n, name, id, g->region))) return NULL;
    g->obj = obj;
    g->year = edition(obj);
    g->n = n;
    return g;
}

static int region_of(const Regions *g, uint32_t club)
{
    for (int i = 0; i < g->n; i++)
        if (g->club[i] == club) return g->region[i];
    return -1;
}

static void order_body(void)
{
    uint32_t a = rt_arg(0), b = rt_arg(1), obj = rd32(g_mem, SORTED_LEAGUE);
    int r = 0;
    for (int k = 0; k < 2; k++)
        if (obj && cache[k].obj == obj && readable(a) && readable(b)) {
            int x = region_of(&cache[k], rd32(g_mem, a)), y = region_of(&cache[k], rd32(g_mem, b));
            if (x >= 0 && y >= 0) r = x - y;
        }
    rt_ret_cdecl((uint32_t)r);
}

static uint32_t order_addr;

static void set_order(uint32_t obj)
{
    if (!order_addr) order_addr = rt_host_fn("jap_vision_order", order_body);
    if (regions_of(obj, 1)) wr32(g_mem, obj + COMP_ORDER, order_addr);
}

int season_jap_vision_sort_order(uint32_t obj)
{
    if (!order_addr || !readable(obj) || rd32(g_mem, obj + COMP_ORDER) != order_addr) return 0;
    wr32(g_mem, ORDER_GLOBAL, order_addr);
    return 1;
}

void season_jap_vision_loaded(uint32_t obj)
{
    if (season_jap_vision_live(obj)) set_order(obj);
}

/* ---- The rules ---- */

void season_jap_vision_reset(uint32_t obj)
{
    const char *f = file_of(obj);
    if (!f || is_j1(obj) || !season_sizes_on() || now(obj) ||
        ((rd16(g_mem, obj + RULE_FLAGS) & FLAG_CHAMPION) &&         /* not a season that stopped its ties either (stop_ties) */
         !(order_addr && rd32(g_mem, obj + COMP_ORDER) == order_addr)))
        return;
    wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
    wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
    wr32(g_mem, obj + COMP_ORDER, 0);
    wr16(g_mem, obj + RULE_FLAGS, (uint16_t)(rd16(g_mem, obj + RULE_FLAGS) | FLAG_CHAMPION));
    fprintf(stderr, "recomp: jap vision: %s %d: one table again\n", f, edition(obj));
}

int season_jap_vision_rules(uint32_t obj)
{
    const char *f = file_of(obj);
    if (!f) return 0;
    if (order_addr && rd32(g_mem, obj + COMP_ORDER) == order_addr && !season_jap_vision_live(obj))
        wr32(g_mem, obj + COMP_ORDER, 0);
    if (!now(obj)) return 0;
    int n = season_sizes_count(obj), season = season_sizes_row_season(obj, f), j1 = is_j1(obj);
    uint32_t join[JAP_VISION_CLUBS];
    if (!j1 && n >= 2 * LEAST_TIES && n <= JAP_VISION_CLUBS) n += joiners(obj, n, join);
    int ties = j1 ? n / 2 : n;          /* J2 and J3: 2 k first ties and 2 k second ties of 4 k clubs */
    if (n < (j1 ? 2 * LEAST_TIES : 4 * JAP_VISION_GROUPS) || n > JAP_VISION_CLUBS || n % (j1 ? 2 : JAP_VISION_GROUPS) ||
        season_sizes_kept(obj)) {
        fprintf(stderr, "recomp: jap vision: %s %d: FAULT: %d clubs, one table\n", f, edition(obj), n);
        return 0;
    }
    uint32_t arr = season_sizes_game_malloc(4u * (uint32_t)ties);
    if (!arr) return 0;
    for (int i = 0; i < ties; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    uint32_t old = rd32(g_mem, obj + COMP_STAGES);
    wr32(g_mem, obj + COMP_STAGES, arr);
    if (is_j1(obj) && readable(old)) season_sizes_game_free(old);   /* 0x66374c's malloc, as season_jap_title.c */
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)ties);
    wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
    wr16(g_mem, obj + RULE_FLAGS, (uint16_t)(rd16(g_mem, obj + RULE_FLAGS) & ~(FLAG_CHAMPION | 0x8u)));
    wr16(g_mem, obj + COMP_MATCH_FLAGS, MATCH_FLAGS);
    wr32(g_mem, obj + COMP_PLACES, 0);
    season_shape_structure(obj, season, "zones");
    season_shape_title(obj, season, n);
    if (!j1) {
        char form[64];
        season_shape_form(obj, season, jap_vision_form(n / JAP_VISION_GROUPS, form, sizeof form));
    }
    fprintf(stderr, "recomp: jap vision: %s %d: row %d, %d groups of %d, %d ties of %s\n", f, edition(obj), season,
            j1 ? 2 : JAP_VISION_GROUPS, n / (j1 ? 2 : JAP_VISION_GROUPS), ties, j1 ? "two legs" : "one match");
    return 1;
}

/* ---- The fixtures ---- */

static int list_on;

int season_jap_vision_drop_fixture(uint32_t fx)
{
    return list_on && readable(fx) && rd32(g_mem, fx + 0xcu) == rd32(g_mem, fx + 0x10u);
}

void season_jap_vision_fixtures_end(void) { list_on = 0; }

uint32_t season_jap_vision_fixtures(uint32_t league)
{
    if (!file_of(league) || !now(league) || !season_jap_vision_live(league)) return 0;
    Regions *g = regions_of(league, 1);
    static SubgroupsPlan p;
    static JapVisionRounds q;
    int j1 = is_j1(league), rounds = 0;
    if (g) rounds = j1 ? season_subgroups_plan1(g->n, g->region, 2, &p) : jap_vision_rounds(g->n, g->region, &q);
    int dates =(int16_t)rd16(g_mem, league + COMP_DATES);
    if (!rounds || rounds != dates) {
        fprintf(stderr, "recomp: jap vision: %s %d: FAULT: %d dates for %d rounds\n", file_of(league), edition(league), dates,
                rounds);
        return 0;
    }
    int per = g->n / 2;
    uint32_t sz[1] = {4u + FIXED_SIZE * (uint32_t)(rounds * per)};
    Cpu saved = cpu;
    uint32_t block = rt_callback(F_NEW, 1, sz);
    if (rt_unwinding) return 0;
    cpu = saved;
    if (!readable(block)) return 0;
    memset(g_mem + block, 0, sz[0]);
    wr32(g_mem, block, (uint32_t)(rounds * per));
    uint32_t list = block + 4, rest = rd32(g_mem, g->club[0]);
    for (int r = 0; r < rounds; r++)
        for (int k = 0; k < per; k++) {
            uint32_t e = list + FIXED_SIZE * (uint32_t)(r * per + k);
            int play = k < (j1 ? p.count[r] : q.count[r]);
            int h = !play ? 0 : j1 ? p.home[r][k] : q.home[r][k], a = !play ? 0 : j1 ? p.away[r][k] : q.away[r][k];
            wr16(g_mem, e + 2, (uint16_t)edition(league));
            wr32(g_mem, e + 8, play ? rd32(g_mem, g->club[h]) : rest);
            wr32(g_mem, e + 0xc, play ? rd32(g_mem, g->club[a]) : rest);
        }
    set_order(league);
    list_on = 1;
    fprintf(stderr, "recomp: jap vision: %s %d: %d rounds of %d matches\n", file_of(league), edition(league), rounds, per);
    static const char *const REGIONS[] = {"East", "West"}, *const GROUPS[] = {"East A", "East B", "West A", "West B"};
    for (int i = 0; i < g->n; i++)
        fprintf(stderr, "recomp: jap vision: %s %d: %s %.40s\n", file_of(league), edition(league),
                (j1 ? REGIONS : GROUPS)[g->region[i]], club_name(g->club[i]));
    return list;
}

/* ---- The results ---- */

void season_jap_vision_result(uint32_t league, uint32_t match)
{
    if (!season_jap_vision_live(league) || !readable(match) || g_mem[match + 0x42] != 0xff) return;
    if (g_mem[match + 0x43] != g_mem[match + 0x44] || g_mem[match + 0x49] == g_mem[match + 0x4a]) return;
    for (int side = 0; side < 2; side++) {
        int at = season_po_row_of(league, rd32(g_mem, match + (side ? 0x20u : 0x1cu)));
        if (at < 0) continue;
        uint32_t row = row_at(league, at), pts = row + (side ? ROW_AWAY_POINTS : ROW_HOME_POINTS);
        wr16(g_mem, pts, (uint16_t)(rd16(g_mem, pts) + 1));
        wr16(g_mem, row + ROW_POINTS, (uint16_t)(rd16(g_mem, row + ROW_POINTS) + 1));
    }
}

/* ---- The ties ---- */

/* The regional record of a club: the table's (the ties do not add to it). */
static void record_of(uint32_t obj, uint32_t club, int rec[3])
{
    int at = season_po_row_of(obj, club);
    uint32_t row = row_at(obj, at < 0 ? 0 : at);
    int gf = (int16_t)rd16(g_mem, row + ROW_GOALS), ga = (int16_t)rd16(g_mem, row + ROW_GOALS + 2);
    rec[0] = (int16_t)rd16(g_mem, row + ROW_POINTS);
    rec[1] = gf - ga;
    rec[2] = gf;
}

/* The two best regional records of the whole table (level records: the upper row). 0 with fewer than two clubs. */
static int best_two(uint32_t obj, uint32_t *win, uint32_t *second)
{
    uint32_t table = rd32(g_mem, obj + COMP_TABLE);
    int n = readable(table) ? (int16_t)rd16(g_mem, obj + COMP_CLUBS) : 0, top[2][3];
    *win = *second = 0;
    for (int i = 0; i < n && i < JAP_VISION_CLUBS; i++) {
        uint32_t c = rd32(g_mem, row_at(obj, i));
        int rec[3];
        if (!readable(c)) continue;
        record_of(obj, c, rec);
        if (!*win || jap_vision_better(top[0], rec)) {
            *second = *win;
            memcpy(top[1], top[0], sizeof rec);
            *win = c;
            memcpy(top[0], rec, sizeof rec);
        } else if (!*second || jap_vision_better(top[1], rec)) {
            *second = c;
            memcpy(top[1], rec, sizeof rec);
        }
    }
    return *win && *second;
}

/* The champion's status and record. */
static void champion(uint32_t obj, uint32_t club)
{
    int at = is_j1(obj) ? season_po_row_of(obj, club) : -1;
    if (at >= 0) g_mem[row_at(obj, at) + ROW_STATUS] = ST_CHAMPION;
    uint32_t a[2] = {club, rd32(g_mem, obj + COMP_RECORD)};
    call_this(F_CHAMPIONS_RECORD, rd32(g_mem, STAFF_RECORDS), 2, a);
}

/* No further ties: the season closes on its table. */
static void stop_ties(uint32_t obj)
{
    if (stopped(obj)) return;
    uint32_t win, second;
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)((int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) + 1));
    wr16(g_mem, obj + RULE_FLAGS, (uint16_t)(rd16(g_mem, obj + RULE_FLAGS) | FLAG_CHAMPION));
    if (!best_two(obj, &win, &second)) return;
    champion(obj, win);
    if (!rt_unwinding)
        fprintf(stderr, "recomp: jap vision: %s %d: no final; %.40s, the best regional record, is the champion\n",
                file_of(obj), edition(obj), club_name(win));
}

/* The tie of two clubs at a stage (the stages go up by one). 0 when it was not made. */
static int make_tie(uint32_t obj, int stage, const uint32_t two[2], int legs, int place)
{
    if (!season_po_knockout_make(obj, stage, two, 2, 1, legs, SEASON_PO_NAME_CHAMPIONSHIP)) {
        if (!rt_unwinding) {
            fprintf(stderr, "recomp: jap vision: %s %d: FAULT: tie %d not made\n", file_of(obj), edition(obj), stage);
            stop_ties(obj);
        }
        return 0;
    }
    fprintf(stderr, "recomp: jap vision: %s %d: places from %d: %.40s v %.40s, %d leg%s, %d days to the season change\n",
            file_of(obj), edition(obj), place, club_name(two[0]), club_name(two[1]), legs, legs == 2 ? "s" : "",
            season_po_days_to_change(obj));
    return 1;
}

/* The clubs by group and place: the East before the West, A before B. 0 when the table does not hold level groups. */
static int group_order(uint32_t obj, uint32_t *club, int groups)
{
    int n = season_po_order(obj, club, JAP_VISION_CLUBS);
    if (rt_unwinding) return 0;
    Regions *g = regions_of(obj, 1);
    int ok = g && n && n % groups == 0;
    for (int i = 0; ok && i < n; i++) ok = region_of(g, club[i]) == i / (n / groups);
    if (ok) return n;
    fprintf(stderr, "recomp: jap vision: %s %d: FAULT: the table does not hold %d groups\n", file_of(obj), edition(obj),
            groups);
    return 0;
}

/* J2 and J3: 2 k first ties, then 2 k second ties. advance_stage comes only when the table and every stage made are
 * complete (0x6849a2..0x6849e0). */
static int advance_groups(uint32_t obj, int last)
{
    int n = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT), k = n / JAP_VISION_GROUPS;
    if (last < 0) {
        uint32_t club[JAP_VISION_CLUBS];
        if (group_order(obj, club, JAP_VISION_GROUPS) != n) {
            if (!rt_unwinding) stop_ties(obj);
            return 1;
        }
        for (int r = 0; r < k; r++)
            for (int side = 0; side < 2; side++) {          /* East A v East B, West A v West B */
                uint32_t two[2] = {club[2 * side * k + r], club[(2 * side + 1) * k + r]};
                if (!make_tie(obj, jap_vision_first(r, side), two, 1, 4 * r + 1)) return 1;
            }
        return 1;
    }
    if (last != 2 * k - 1) return 1;
    for (int stage = 2 * k; stage < n; stage++) {
        int rank, losers, rec[2][3];
        jap_vision_second_of(k, stage, &rank, &losers);
        uint32_t two[2];
        for (int side = 0; side < 2; side++) {
            uint32_t win, second;
            if (!season_po_knockout_winners(season_po_stage_at(obj, jap_vision_first(rank, side)), &win, &second)) {
                fprintf(stderr, "recomp: jap vision: %s %d: FAULT: no winner of tie %d\n", file_of(obj), edition(obj),
                        jap_vision_first(rank, side));
                stop_ties(obj);
                return 1;
            }
            two[side] = losers ? second : win;
            record_of(obj, two[side], rec[side]);
        }
        if (jap_vision_better(rec[0], rec[1])) {
            uint32_t t = two[0];
            two[0] = two[1];
            two[1] = t;
        }
        if (!make_tie(obj, stage, two, 1, 4 * rank + 1 + 2 * losers)) return 1;
    }
    return 1;
}

int season_jap_vision_advance(uint32_t obj)
{
    if (!season_jap_vision_live(obj)) return 0;
    if (stopped(obj)) return 1;
    int ties = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT), last = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST);
    if (!is_j1(obj)) return advance_groups(obj, last);
    if (last >= 0) return 1;
    uint32_t club[JAP_VISION_CLUBS];
    if (group_order(obj, club, 2) != 2 * ties) {
        if (!rt_unwinding) stop_ties(obj);
        return 1;
    }
    for (int s = 0; s < ties; s++) {
        int t[2], rank = jap_vision_rank(ties, s);
        jap_vision_tie(ties, rank, 2, t);
        uint32_t two[2] = {club[t[0]], club[t[1]]};
        if (!make_tie(obj, s, two, 2, 2 * rank + 1)) return 1;
    }
    return 1;
}

/* The final is the last stage, and a season that stopped its ties has none. */
static int final_stage(uint32_t obj, int stage)
{
    return !stopped(obj) && stage == (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) - 1;
}

int season_jap_vision_status(uint32_t obj, int stage, int code, uint32_t club)
{
    if (stage < 0 || stage == 0xff || !season_jap_vision_live(obj)) return 0;
    if (!final_stage(obj, stage) || !readable(club)) return 1;
    if (code == 1) {
        champion(obj, club);
        if (!rt_unwinding)
            fprintf(stderr, "recomp: jap vision: %s %d: %.40s win the final\n", file_of(obj), edition(obj), club_name(club));
    } else if (code == 2) {
        uint32_t a[5] = {club, rd32(g_mem, obj + COMP_RECORD), 0, 0x96, 0x50};
        call_this(F_FINALIST_RECORD, rd32(g_mem, STAFF_RECORDS), 5, a);
    }
    return 1;
}

int season_jap_vision_news(uint32_t obj, int stage)
{
    if (stage < 0 || !season_jap_vision_live(obj)) return -1;
    return final_stage(obj, stage) ? 2 : 3;
}

static uint32_t final_of(uint32_t obj, uint32_t *win, uint32_t *second)
{
    *win = *second = 0;
    if (!season_jap_vision_live(obj) || stopped(obj)) return 0;
    uint32_t st = season_po_stage_at(obj, (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) - 1);
    return st && season_po_knockout_winners(st, win, second) ? st : 0;
}

int season_jap_vision_honours(uint32_t obj)
{
    uint32_t w, s, st = final_of(obj, &w, &s);
    if (!st) return 0;
    call_this(rd32(g_mem, rd32(g_mem, st) + 0x30), st, 0, NULL);
    return 1;
}

int season_jap_vision_rows(uint32_t obj, uint32_t *saved, int max)
{
    uint32_t w, s;
    if (stopped(obj)) return best_two(obj, &w, &s) ? season_po_rows_swap(obj, w, s, saved, max) : 0;
    if (is_j1(obj) || !final_of(obj, &w, &s)) return 0;
    return season_po_rows_swap(obj, w, s, saved, max);
}

void season_jap_vision_places(uint32_t obj)
{
    if (!season_jap_vision_live(obj)) return;
    if (stopped(obj)) {                     /* the champion and the runner-up of the honours, then the table */
        uint32_t w, s;
        if (best_two(obj, &w, &s)) season_po_final_places(obj, w, s);
        return;
    }
    int ties = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    uint32_t rec = rd32(g_mem, obj + COMP_RECORD);
    int j1 = is_j1(obj);
    for (int stage = j1 ? 0 : ties / 2; stage < ties; stage++) {
        uint32_t two[2];
        if (!season_po_knockout_winners(season_po_stage_at(obj, stage), &two[0], &two[1])) continue;
        int place = 2 * jap_vision_rank(ties, stage) + 1;
        if (!j1) {
            int rank, losers;
            jap_vision_second_of(ties / JAP_VISION_GROUPS, stage, &rank, &losers);
            place = 4 * rank + 1 + 2 * losers;
        }
        for (int k = 0; k < 2; k++)
            if (readable(two[k]) && rd32(g_mem, two[k] + CLUB_DIVISION) == rec)
                g_mem[two[k] + CLUB_LAST_PLACE] = (uint8_t)(place + k);
    }
}
