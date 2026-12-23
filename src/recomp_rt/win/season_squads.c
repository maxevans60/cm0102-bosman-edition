/* Squad registration rules in the game (issue 312): season_squad_rules.h has the rules. Season rules, as the other
 * ones: never in the base game (a 2001 start with changing rules off) or with RECOMP_SEASON_CODE=off.
 *
 * - The list of a club is made at registration points, at the end of the day (season_update_pass 0x5d5ae0): 1 July
 *   and the last day of each English transfer window for the Premier League, and each change of the UEFA marks. It
 *   is kept in the save (part bosman_squads.dat). A human manager gets a news item with the players left out.
 * - Between two points: before the summer window closes a new player may play; in a later window he takes a free
 *   place when there is one; outside the windows he waits.
 * - Every match: the eligibility check 0x8cf5e0 (thiscall [0xde1f54] (staff, fixture), 0 = can play) answers 8,
 *   "not registered", for a player with no place. It reads the list and the squad and writes nothing.
 * - A club never drops under SQUAD_MATCH_FLOOR fit players, or two fit goalkeepers: the best of those with no
 *   place then play too.
 * - The human manager chooses the Premier League list on the original's European registration screen (see "The squad
 *   screen" below), from the news item of a registration point. The game's list holds until the manager confirms.
 *   The same screen refuses a change that breaks a home-grown limit, for UEFA too.
 * - UEFA: the original's list is the mark 2 at staff +0x6d (process_euro_registration 0x85a9b0), for players of 20
 *   or more (0x5832f9). A computer club's pick 0x85aae0 is changed so that home-grown players take the places that
 *   others may not; the list made from the marks holds a human's to the same limits.
 *
 * The career of a player comes from PlayerStats::build_career_history 0x7c3e40 (this [0xb74350], staff, &count):
 * a block of 0x2b-byte rows, +0 the season's first year, +2 the club id.
 *
 * Test log: RECOMP_SQUAD_LOG=1. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_squad_rules.h"
#include "season_squads.h"
#include "save_part.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAFF_PTR 0xae23bcu
#define CLUBS_PTR 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define GAME_DAY 0xae2c90u              /* s16 day of the year, then s16 year */
#define COMP_TABLE 0xadadfcu
#define PLAYER_STATS 0xb74350u
#define INJURIES 0xb63d28u
#define INJURY 0x62c400u                /* thiscall (staff), 2 = cannot play */
#define KEY_ENGLAND 0x9cf2e4u             /* the game's key nation ids, as season_nation_table.c */
#define KEY_WALES 0x9cf510u
#define NATIONS_PTR 0xae23a8u
#define NATION_SIZE 0x122u
#define CONTRACTS 0xae1050u
#define LOAN 0x4cf6d0u                  /* thiscall (staff), the loan contract or 0 */
#define CONTRACT 0x4cf5a0u              /* thiscall (staff), the contract or 0; +0x35 its type */
#define ELIGIBILITY 0x8cf5e0u
#define TRANSFERS 0xde1f54u
#define HISTORY 0x7c3e40u
#define GAME_FREE 0x9452cau

#define S_ID 0x0u
#define S_FIRST 0x4u
#define S_SECOND 0x8u
#define S_COMMON 0xcu
#define S_NATION 0x1au
#define S_NATION2 0x1eu
#define S_BORN 0x10u                    /* s16 day of the year, s16 year */
#define S_AGE 0x18u                     /* the age byte that 0x5832f9 tests */
#define S_CLUB 0x39u
#define S_ACTIVE 0x5fu
#define S_PLAYER 0x61u
#define S_MARK 0x6du
#define P_ABILITY 0x5u
#define P_KEEPER 0xfu                   /* goalkeeper rating, 1 to 20 */
#define KEEPER_FROM 15
#define IS_HUMAN_CLUB 0x600a50u         /* cdecl (club, 0, 1, 0, 0), as season_loan_keepers.c */
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define RULES_AT 0x8acu                 /* the rules objects of the transfer manager, as season_kind_nation.c */
#define RULES_COUNT 28
#define R_WINDOWS 4u
#define R_COUNT 8u
#define R_NATION 0xau
#define R_SCOPE 0x12u
#define NEWS_STORE 0xb7431cu            /* News *, as season_change.c */
#define NEWS_ITEM_NEW 0x0077bbe0u
#define NEWS_SET_SLOT 0x00785790u
#define NEWS_SEND 0x00785d40u           /* News::send, thiscall (item, manager staff, 0), as 0x786780 calls it */
#define MANAGERS 16                     /* the last rows of the staff table; +0x5f 1: in the game (0x786825) */
#define TEXT_CLEAR 0x004afa40u
#define TEXT_APPEND 0x004ae770u
#define NEWS_ITEM_ROOM 0x100u
#define NEWS_TYPE 0x300u
#define NEWS_MAGIC 0x4e534f42u          /* "BOSN" in slot 0, as the season news of season_change.c */
#define NEWS_SQUAD 0x5153u              /* "SQ" in the high half of slot 2, where that news holds its part */
#define NEWS_NAMES 40                   /* slots 0 to 4: magic, season, mark, club, count; the players after them */
/* The item of a Premier League list with the "Respond" button. Slots 3 and 6 are the screen's: its confirm writes 1
 * and a count there (0x47ad35..0x47ad76). Slots: magic, season, mark, submitted, club, registration point, the
 * screen's, count; the players after them. */
#define NEWS_PICK 0x5350u               /* "PS" */
#define PICK_HEAD 8
#define SLOT_SUBMITTED 1u               /* slot 3: the screen's confirm wrote this */
#define SLOT_AFTER 2u                   /* slot 3: the item was sent after the list was submitted: no button */
#define REG_CHOSEN 1u                   /* the manager confirmed this list */
#define REG_OFFERED 2u                  /* the news with the button went out for this list */
#define NATION_COUNT 0xae2350u
#define C_NATION 0x53u
#define C_DIVISION 0x57u
#define C_SQUAD 0xd7u
#define SLOTS 50

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int logging(void)
{
    static int v = -1;
    if (v < 0) v = getenv("RECOMP_SQUAD_LOG") && *getenv("RECOMP_SQUAD_LOG");
    return v;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* The season whose rules hold today, by its first year; 0 when no squad rules act. */
static int rules_season(void)
{
    if (!season_code_on() || !season_game_on()) return 0;
    if (season_start_year() == SEASON_FIRST_YEAR && !season_changing_rules()) return 0;
    if (!season_changing_rules()) return season_start_year();
    int y = (int16_t)rd16(g_mem, GAME_DAY + 2) - ((int16_t)rd16(g_mem, GAME_DAY) < 181);
    return y > season_start_year() ? y : season_start_year();
}

/* The season of the date, July to June: ages and news count from it, also when the rules stay those of the start
 * year (changing rules off). */
static int date_season(void)
{
    int y = (int16_t)rd16(g_mem, GAME_DAY + 2) - ((int16_t)rd16(g_mem, GAME_DAY) < 181);
    return y > season_start_year() ? y : season_start_year();
}

/* The career of each player, kept for one season (the past does not change). */
typedef struct { uint32_t staff, club; int season; uint8_t home_grown, club_trained; } Career;
#define CAREERS 8192
static Career careers[CAREERS];

/* A club's list: the players who needed a place when it was made or who came later, and who of them has one. */
typedef struct {
    uint32_t club;                  /* club id */
    uint32_t key;                   /* the registration point of a Premier League list; a UEFA list's season */
    uint8_t europe, told, n, flags;
    uint64_t listed;
    uint32_t who[SLOTS];            /* staff ids */
} Reg;
#define REGS 1024
static Reg *regs;
static int reg_count;
static uint32_t count_cell;

static int inside_list;                 /* the check below asks the original's eligibility only */
static int league_refusal;              /* 1: the last "not registered" was for the Premier League */

/* The Premier League screen: the marks of the manager's choice, which stand at staff +0x6d only while the original's
 * screen code runs. One for each manager: each has a screen stack of his own. */
typedef struct {
    uint32_t manager, news, club;   /* the manager, the news id and the club of the open screen; 0: none */
    int n;
    uint32_t who[SLOTS];
    uint8_t mark[SLOTS], uefa[SLOTS];
} SquadScreen;
static SquadScreen picks[MANAGERS];
static SquadScreen *pick = picks;              /* that of the screen whose code runs */
static int picking;                     /* 1 while the screen code runs with the Premier League marks */
static int euro_screen;                 /* 1 while it runs for a European list */

void season_squads_reset(void)
{
    memset(careers, 0, sizeof careers);
    free(regs);
    regs = NULL;
    reg_count = 0;
    count_cell = 0;
    inside_list = 0;
    league_refusal = 0;
    memset(picks, 0, sizeof picks);
    pick = picks;
    picking = 0;
    euro_screen = 0;
}

static Reg *reg_of(uint32_t club_id, int europe)
{
    for (int i = 0; i < reg_count; i++)
        if (regs[i].club == club_id && regs[i].europe == europe) return &regs[i];
    return NULL;
}

static int reg_has(const Reg *r, uint32_t id)
{
    for (int i = 0; r && i < r->n; i++)
        if (r->who[i] == id) return i;
    return -1;
}

static uint32_t club_by_id(int32_t id)
{
    uint32_t base = rd32(g_mem, CLUBS_PTR);
    int32_t n = (int32_t)rd32(g_mem, CLUB_COUNT);
    if (!readable(base) || id < 0 || id >= n) return 0;
    uint32_t c = base + (uint32_t)id * CLUB_SIZE;
    return (int32_t)rd32(g_mem, c) == id ? c : 0;
}

/* The nations whose clubs train a home-grown player of this club: its own, and for the Premier League England and
 * Wales. */
static int in_association(uint32_t nation, uint32_t own, int europe)
{
    if (!nation) return 0;
    if (europe) return nation == own;
    uint32_t base = rd32(g_mem, NATIONS_PTR);
    return nation == base + rd32(g_mem, KEY_ENGLAND) * NATION_SIZE ||
           nation == base + rd32(g_mem, KEY_WALES) * NATION_SIZE;
}

static void career_of(uint32_t staff, uint32_t club, int europe, int season, int *home_grown, int *club_trained)
{
    Career *c = &careers[(staff / 0x6eu * 2u + (uint32_t)europe) % CAREERS];
    if (c->staff == staff && c->club == club && c->season == season * 2 + europe) {
        *home_grown = c->home_grown;
        *club_trained = c->club_trained;
        return;
    }
    int born_day = (int16_t)rd16(g_mem, staff + S_BORN), born = (int16_t)rd16(g_mem, staff + S_BORN + 2);
    uint32_t own = rd32(g_mem, club + C_NATION), stats = rd32(g_mem, PLAYER_STATS);
    SquadYouth t = {0, 0, 0};
    if (!count_cell) count_cell = rt_alloc_zero(4);
    if (count_cell && readable(stats)) {
        wr32(g_mem, count_cell, 0);
        uint32_t a[2] = {staff, count_cell};
        uint32_t rows = call_this(HISTORY, stats, 2, a);
        if (rt_unwinding) return;
        int n = (int32_t)rd32(g_mem, count_cell);
        for (int i = 0; readable(rows) && i < n && i < 500; i++) {
            uint32_t r = rows + 0x2bu * (uint32_t)i;
            uint32_t at = club_by_id((int32_t)rd32(g_mem, r + 2));
            if (!at) continue;
            squad_youth_add(&t, (int16_t)rd16(g_mem, r), born, born_day,
                            in_association(rd32(g_mem, at + C_NATION), own, europe), at == club);
        }
        if (readable(rows)) {
            Cpu saved = cpu;
            uint32_t f[1] = {rows};
            rt_callback(GAME_FREE, 1, f);
            if (rt_unwinding) return;
            cpu = saved;
        }
    }
    int national = in_association(rd32(g_mem, staff + S_NATION), own, europe) ||
                   in_association(rd32(g_mem, staff + S_NATION2), own, europe);
    *home_grown = squad_home_grown(&t, national);
    *club_trained = squad_club_trained(&t);
    *c = (Career){staff, club, season * 2 + europe, (uint8_t)*home_grown, (uint8_t)*club_trained};
}


/* 1 when the player is fit and the original's check (bans and the rest) lets him play. */
static int fit(uint32_t staff, uint32_t fixture)
{
    uint32_t a[1] = {staff}, b[2] = {staff, fixture};
    if ((call_this(INJURY, rd32(g_mem, INJURIES), 1, a) & 0xff) == 2 || rt_unwinding) return 0;
    inside_list = 1;
    int ok = (call_this(ELIGIBILITY, TRANSFERS, 2, b) & 0xff) == 0;
    inside_list = 0;
    return ok;
}

static int loaned_out(uint32_t staff, uint32_t club)
{
    uint32_t a[1] = {staff};
    return rd32(g_mem, staff + S_CLUB) == club && call_this(LOAN, rd32(g_mem, CONTRACTS), 1, a);
}

static int ability(uint32_t staff)
{
    uint32_t p = rd32(g_mem, staff + S_PLAYER);
    return readable(p) ? (int16_t)rd16(g_mem, p + P_ABILITY) : 0;
}

static int keeper(uint32_t staff)
{
    uint32_t p = rd32(g_mem, staff + S_PLAYER);
    return readable(p) && g_mem[p + P_KEEPER] >= KEEPER_FROM;
}

static int injured(uint32_t staff)
{
    uint32_t a[1] = {staff};
    return (call_this(INJURY, rd32(g_mem, INJURIES), 1, a) & 0xff) == 2;
}

/* The player of the squad slot that counts for the club: 0 for an empty slot or a player out on loan. */
static uint32_t squad_man(uint32_t club, uint32_t i)
{
    uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
    return readable(s) && readable(rd32(g_mem, s + S_PLAYER)) && !loaned_out(s, club) ? s : 0;
}

static int needs_place(uint32_t staff, int europe)
{
    if (europe) return (int8_t)g_mem[staff + S_AGE] >= 20 && g_mem[staff + S_MARK] == 2;
    return !squad_under_21((int16_t)rd16(g_mem, staff + S_BORN + 2), date_season());
}

/* The transfer windows of England, as they stand in the game. */
static int english_windows(SquadWindow *w, int room)
{
    uint32_t m = rd32(g_mem, TRANSFERS), nations = rd32(g_mem, NATIONS_PTR);
    uint32_t england = nations + rd32(g_mem, KEY_ENGLAND) * NATION_SIZE;
    int n = 0;
    for (int i = 0; readable(m) && i < RULES_COUNT; i++) {
        uint32_t r = rd32(g_mem, m + RULES_AT + 4u * (uint32_t)i);
        if (!readable(r) || rd8(g_mem, r + R_SCOPE) != 1 || rd32(g_mem, r + R_NATION) != england) continue;
        uint32_t at = rd32(g_mem, r + R_WINDOWS);
        for (int k = 0; readable(at) && k < (int8_t)rd8(g_mem, r + R_COUNT) && n < room; k++) {
            uint32_t b = at + 12u * (uint32_t)k;                /* two bounds of 6: +3 day, +4 month 0 to 11 */
            w[n++] = (SquadWindow){rd8(g_mem, b + 3), rd8(g_mem, b + 4) + 1, rd8(g_mem, b + 9),
                                   rd8(g_mem, b + 10) + 1};
        }
        break;
    }
    return n;
}

static void today(int *year, int *month, int *day)
{
    *year = (int16_t)rd16(g_mem, GAME_DAY + 2);
    squad_month_day((int16_t)rd16(g_mem, GAME_DAY), *year, month, day);
}

static int window_open(int summer)
{
    SquadWindow w[8];
    int n = english_windows(w, 8), y, m, d;
    today(&y, &m, &d);
    return squad_window_open(w, n, m, d, summer);
}

/* 1 when the list leaves the player out. A player who is new since a Premier League list may play while the summer
 * window is open. */
static int left_out(const Reg *r, uint32_t staff, int europe, int summer)
{
    if (!needs_place(staff, europe)) return 0;
    int i = reg_has(r, rd32(g_mem, staff + S_ID));
    if (i >= 0) return !(r->listed >> i & 1);
    return !europe && !summer;
}

/* 1 when a player with no place plays anyway: the club has too few fit players, or fit goalkeepers, who may play,
 * and he is among the best of the others. */
static int called_up(const Reg *r, uint32_t club, uint32_t staff, uint32_t fixture, int europe, int summer)
{
    SquadMan m[SLOTS];
    uint32_t who[SLOTS];
    int n = 0, playing = 0, keepers = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {       /* those with a place: most clubs have enough */
        uint32_t s = squad_man(club, i);
        if (!s || left_out(r, s, europe, summer)) continue;
        if (europe && (int8_t)g_mem[s + S_AGE] >= 20 && g_mem[s + S_MARK] != 2) continue;  /* the original's own */
        if (!fit(s, fixture)) continue;
        playing++;
        keepers += keeper(s);
        if (playing >= SQUAD_MATCH_FLOOR && keepers >= 2) return 0;
    }
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = squad_man(club, i);
        if (!s || !left_out(r, s, europe, summer) || !fit(s, fixture)) continue;
        who[n] = s;
        m[n] = (SquadMan){(uint32_t)n, ability(s), 0, (uint8_t)keeper(s), 0, 0};
        n++;
    }
    squad_list(m, n, n, n, n);                  /* by ability */
    for (int i = 0; i < n && keepers < 2; i++)
        if (m[i].home_grown) {                  /* here: a goalkeeper */
            if (who[m[i].id] == staff) return 1;
            m[i].listed = 0;
            keepers++;
            playing++;
        }
    for (int i = 0; i < n && playing < SQUAD_MATCH_FLOOR; i++) {
        if (!m[i].listed) continue;
        if (who[m[i].id] == staff) return 1;
        playing++;
    }
    return 0;
}

static int human(uint32_t club)
{
    Cpu saved = cpu;
    uint32_t a[5] = {club, 1, 1, 0, 0};     /* a manager on holiday counts too */
    uint32_t r = rt_callback(IS_HUMAN_CLUB, 5, a);
    if (rt_unwinding) return 0;
    cpu = saved;
    return (r & 0xff) != 0;
}

/* The news of a list, to the club's manager alone: the season, the club and the players left out, in the item's
 * slots. The item has the form of the season news (season_change.c), so 0.8.11 and older show it as one: an item of
 * an unknown kind stops them with "news..cpp 4646". */
static int tell(const Reg *r, uint32_t club)
{
    int season = date_season();
    static uint32_t item;
    if (!item) item = win_static_alloc(NEWS_ITEM_ROOM);
    uint32_t store = rd32(g_mem, NEWS_STORE), slot[PICK_HEAD + NEWS_NAMES];
    uint32_t staff = rd32(g_mem, STAFF_PTR), count = rd32(g_mem, STAFF_COUNT), manager = 0;
    for (uint32_t i = 0; readable(staff) && count >= MANAGERS && i < MANAGERS && !manager; i++) {
        uint32_t s = staff + (count - MANAGERS + i) * STAFF_SIZE;
        if (rd8(g_mem, s + S_ACTIVE) == 1 && rd32(g_mem, s + S_CLUB) == club) manager = s;
    }
    if (!readable(store) || !manager) return 0;
    int n = 0, head = r->europe ? 5 : PICK_HEAD;
    for (int i = 0; i < r->n && n < NEWS_NAMES; i++)
        if (!(r->listed >> i & 1)) slot[head + n++] = r->who[i];
    slot[0] = NEWS_MAGIC, slot[1] = (uint32_t)season;
    if (r->europe) {
        slot[2] = NEWS_SQUAD << 16 | r->europe;
        slot[3] = r->club, slot[4] = (uint32_t)n;
    } else {
        slot[2] = NEWS_PICK << 16;
        slot[3] = r->flags & REG_CHOSEN ? SLOT_AFTER : 0, slot[4] = r->club;
        slot[5] = r->key, slot[6] = 0, slot[7] = (uint32_t)n;
    }
    uint32_t a[2] = {NEWS_TYPE, 0};
    call_this(NEWS_ITEM_NEW, item, 2, a);
    for (int k = 0; k < head + n && !rt_unwinding; k++) {
        uint32_t b[2] = {(uint32_t)k, slot[k]};
        call_this(NEWS_SET_SLOT, item, 2, b);
    }
    if (rt_unwinding) return 0;
    g_mem[item + 0xde] = 4;                     /* 0x786802 */
    uint32_t c[3] = {item, manager, 0};
    call_this(NEWS_SEND, store, 3, c);
    if (logging())
        fprintf(stderr, "recomp: squads: news for club %u: %d players without a place\n", r->club, n);
    return !rt_unwinding;
}

/* Makes the club's list from its squad today. A player who had a place keeps it before a better one. */
static void make_list(uint32_t club, int europe, int season, uint32_t key)
{
    uint32_t id = rd32(g_mem, club);
    Reg *old = reg_of(id, europe);
    int club_min = 0, min = squad_uefa_minimum(season, &club_min);
    SquadMan m[SLOTS];
    uint32_t who[SLOTS];
    int n = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = squad_man(club, i);
        if (!s || !needs_place(s, europe)) continue;
        int hg = 0, trained = 0, had = reg_has(old, rd32(g_mem, s + S_ID));
        career_of(s, club, europe, season, &hg, &trained);
        who[n] = s;
        int first = europe && had >= 0 && (old->listed >> had & 1);
        m[n] = (SquadMan){(uint32_t)n, ability(s), (uint8_t)first, (uint8_t)hg, (uint8_t)(europe ? trained : 1), 0};
        n++;
    }
    for (int k = 0; k < 2 && !rt_unwinding; k++) {      /* two fit goalkeepers go in before the others */
        int best = -1;
        for (int i = 0; i < n; i++)
            if (m[i].first < 2 && keeper(who[m[i].id]) && !injured(who[m[i].id]) &&
                (best < 0 || m[i].ability > m[best].ability))
                best = i;
        if (best >= 0) m[best].first = 2;
    }
    if (rt_unwinding) return;
    squad_list(m, n, SQUAD_LIST, europe ? SQUAD_LIST - min : SQUAD_PL_NOT_HOME_GROWN,
               europe ? SQUAD_LIST - club_min : SQUAD_LIST);
    if (!old) {
        if (reg_count >= REGS) return;
        old = &regs[reg_count++];
    }
    *old = (Reg){id, key, (uint8_t)europe, 0, (uint8_t)n, 0, 0, {0}};
    int home = 0, listed = 0;
    for (int i = 0; i < n; i++) {
        old->who[i] = rd32(g_mem, who[m[i].id] + S_ID);
        if (m[i].listed) old->listed |= 1ull << i;
        listed += m[i].listed;
        home += m[i].home_grown;
    }
    if (logging())
        fprintf(stderr, "recomp: squads: %s of %.40s, season %d, point %u: %d of %d with a place, %d home-grown\n",
                europe ? "UEFA list" : "Premier League list", win_str(club + 4), season, key, listed, n, home);
}

/* A Premier League list between its points: the players who left free their places; a player who came takes one in
 * a later window, and waits outside the windows. Before the summer window closes he is left to the next point. */
static void newcomers(Reg *r, uint32_t club, int season)
{
    uint32_t here[SLOTS];
    int n = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = squad_man(club, i);
        if (s && needs_place(s, 0)) here[n++] = s;
    }
    if (rt_unwinding) return;
    Reg next = *r;
    next.n = 0, next.listed = 0;
    int listed = 0, other = 0;
    for (int i = 0; i < n; i++) {                       /* those the list knows */
        int had = reg_has(r, rd32(g_mem, here[i] + S_ID));
        if (had < 0) continue;
        next.who[next.n] = r->who[had];
        if (r->listed >> had & 1) {
            int hg = 0, trained = 0;
            career_of(here[i], club, 0, season, &hg, &trained);
            next.listed |= 1ull << next.n;
            listed++;
            other += !hg;
        }
        next.n++;
    }
    int summer = window_open(1), open = window_open(0);
    for (int i = 0; i < n && !summer; i++) {
        uint32_t id = rd32(g_mem, here[i] + S_ID);
        if (reg_has(r, id) >= 0 || next.n >= SLOTS) continue;
        int hg = 0, trained = 0;
        career_of(here[i], club, 0, season, &hg, &trained);
        next.who[next.n] = id;
        if (open && listed < SQUAD_LIST && (hg || other < SQUAD_PL_NOT_HOME_GROWN)) {
            next.listed |= 1ull << next.n;
            listed++;
            other += !hg;
        } else
            next.told = 0;
        next.n++;
    }
    if (!rt_unwinding) *r = next;
}

/* 1 when the UEFA marks of the club differ from its list. */
static int marks_changed(const Reg *r, uint32_t club, int *marked)
{
    int n = 0, known = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
        if (!readable(s) || !needs_place(s, 1) || !squad_man(club, i)) continue;
        n++;
        known += reg_has(r, rd32(g_mem, s + S_ID)) >= 0;
    }
    *marked = n;
    return !r || n != known || n != r->n;
}

static void drop(uint32_t club_id, int europe)
{
    Reg *r = reg_of(club_id, europe);
    if (r) *r = regs[--reg_count];
}

static int premier_league(uint32_t club)
{
    uint32_t rec = rd32(g_mem, club + C_DIVISION), table = rd32(g_mem, COMP_TABLE);
    if (!readable(rec) || !readable(table)) return 0;
    uint32_t id = rd32(g_mem, rec);
    uint32_t obj = id < 0x10000u ? rd32(g_mem, table + 4u * id) : 0;
    return readable(obj) && !strcmp(season_change_file(obj), "eng_prm");
}

/* The end of a day. */
void season_squads_day(void)
{
    int season = rules_season();
    if (season < SQUAD_UEFA_FIRST) return;
    if (!regs && !(regs = calloc(REGS, sizeof *regs))) return;
    Cpu saved = cpu;
    SquadWindow w[8];
    int n = english_windows(w, 8), y, m, d;
    today(&y, &m, &d);
    uint32_t point = (uint32_t)squad_last_point(w, n, y, m, d);
    int32_t clubs = (int32_t)rd32(g_mem, CLUB_COUNT);
    for (int32_t c = 0; c < clubs && !rt_unwinding; c++) {
        uint32_t club = club_by_id(c);
        /* The national teams are the last rows, two a nation (club_is_national_team 0x5409b0, 0x53b900). */
        if (!club || c >= clubs - 2 * (int32_t)rd32(g_mem, NATION_COUNT)) continue;
        if (season >= SQUAD_PL_FIRST && premier_league(club)) {
            Reg *r = reg_of((uint32_t)c, 0);
            if (!r || r->key != point) make_list(club, 0, season, point);
            else newcomers(r, club, season);
        } else
            drop((uint32_t)c, 0);
        /* A UEFA list leaves a player out only when the marks are more than the places for others. */
        int min = squad_uefa_minimum(season, NULL), marked = 0;
        Reg *r = reg_of((uint32_t)c, 1);
        int changed = marks_changed(r, club, &marked);
        if (marked <= SQUAD_LIST - min) drop((uint32_t)c, 1);
        else if (changed || r->key != (uint32_t)season)        /* a new season has its own minimum */
            make_list(club, 1, season, (uint32_t)season);
        for (int e = 0; e < 2 && !rt_unwinding; e++) {
            r = reg_of((uint32_t)c, e);
            if (!r || (r->told && (e || (r->flags & (REG_OFFERED | REG_CHOSEN))))) continue;
            int out = 0;
            for (int i = 0; i < r->n; i++) out += !(r->listed >> i & 1);
            if (!out || !human(club)) continue;
            r->told = (uint8_t)tell(r, club);
            if (!e && r->told) r->flags |= REG_OFFERED;
        }
    }
    if (!rt_unwinding) cpu = saved;
}

/* ---- The news text ---- */

#define SLOT(item, k) rd32(g_mem, (item) + 5u + 4u * (uint32_t)(k))

static int is_pick(uint32_t item)
{
    return readable(item) && rd32(g_mem, item) == NEWS_TYPE && SLOT(item, 0) == NEWS_MAGIC &&
           SLOT(item, 2) >> 16 == NEWS_PICK;
}

int season_squads_is_news(uint32_t item)
{
    return is_pick(item) || (readable(item) && rd32(g_mem, item) == NEWS_TYPE && SLOT(item, 0) == NEWS_MAGIC &&
                             SLOT(item, 2) >> 16 == NEWS_SQUAD);
}

static void player_name(uint32_t id, char *out, size_t size)
{
    uint32_t base = rd32(g_mem, STAFF_PTR), s = base + id * STAFF_SIZE;
    out[0] = 0;
    if (!readable(base) || id >= rd32(g_mem, STAFF_COUNT)) return;
    uint32_t common = rd32(g_mem, s + S_COMMON), first = rd32(g_mem, s + S_FIRST), second = rd32(g_mem, s + S_SECOND);
    if (readable(common) && rd8(g_mem, common)) snprintf(out, size, "%s", win_str(common));
    else if (readable(first) && readable(second)) snprintf(out, size, "%s %s", win_str(first), win_str(second));
}

#define NEWS_TEXT 0x1000

void season_squads_news(uint32_t item, uint32_t text, int full)
{
    static uint32_t buf;
    if (!buf) buf = win_static_alloc(NEWS_TEXT);
    int chosen_item = is_pick(item), head = chosen_item ? PICK_HEAD : 5;
    int season = (int)SLOT(item, 1), europe = SLOT(item, 2) & 1, n = (int)SLOT(item, head - 1);
    uint32_t club = club_by_id((int32_t)SLOT(item, chosen_item ? 4 : 3));
    char t[NEWS_TEXT];
    int at;
    if (!full && chosen_item && SLOT(item, 3) == SLOT_SUBMITTED)
        at = snprintf(t, sizeof t, "%.40s: Premier League squad list submitted", club ? win_str(club + 4) : "");
    else if (!full)
        at = snprintf(t, sizeof t, "%.40s: players not registered for %s", club ? win_str(club + 4) : "",
                      europe ? "Europe" : "the Premier League");
    else if (chosen_item && SLOT(item, 3) == SLOT_SUBMITTED)
        at = snprintf(t, sizeof t, "You have submitted the Premier League squad list of %d/%02d. It holds until the "
                      "list is made again, when the next transfer window closes.\n", season, (season + 1) % 100);
    else {
        at = snprintf(t, sizeof t, "These players have no place in the %s squad list of %d/%02d and cannot be "
                      "picked for those matches%s:\n\n", europe ? "UEFA" : "Premier League", season,
                      (season + 1) % 100, europe ? "" : " until the list is made again, when the next transfer "
                      "window closes");
        for (int i = 0; i < n && i < NEWS_NAMES && at < (int)sizeof t - 300; i++) {
            char name[80];
            uint32_t id = SLOT(item, head + i);
            player_name(id, name, sizeof name);
            int hg = 0, trained = 0;
            if (club && !europe && id < rd32(g_mem, STAFF_COUNT)) {
                /* The rules season, so that this uses the same cache key as the lists. */
                career_of(rd32(g_mem, STAFF_PTR) + id * STAFF_SIZE, club, 0, rules_season(), &hg, &trained);
                if (rt_unwinding) return;
            }
            at += snprintf(t + at, sizeof t - (size_t)at, "%s%s\n", name, hg ? " (home-grown)" : "");
        }
        const Reg *r = chosen_item && !SLOT(item, 3) ? reg_of(SLOT(item, 4), 0) : NULL;
        if (r && !(r->flags & REG_CHOSEN) && r->key == SLOT(item, 5))   /* as open_choice: Respond is still there */
            at += snprintf(t + at, sizeof t - (size_t)at, "\nPress Respond to choose the squad yourself. The list "
                           "above holds until you submit yours.\n");
    }
    win_put_str(buf, t, NEWS_TEXT);
    Cpu saved = cpu;
    call_this(TEXT_CLEAR, text, 0, NULL);
    uint32_t a[1] = {buf};
    if (!rt_unwinding) call_this(TEXT_APPEND, text, 1, a);
    if (!rt_unwinding) cpu = saved;
    if (logging() && full) fprintf(stderr, "recomp: squads: news shown: %s\n", t);
}

/* ---- The save ---- */

#define PART_NAME "bosman_squads.dat"
#define PART_VERSION 1u
#define HEAD 12u
#define ROW (20u + 4u * SLOTS)

int season_squads_needed(void) { return reg_count > 0; }

static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

int season_squads_write(const char *host)
{
    uint32_t length = HEAD + ROW * (uint32_t)reg_count;
    uint8_t *data = calloc(1, length);
    if (!data) return 1;
    put32(data, PART_VERSION);
    put32(data + 4, length);
    put32(data + 8, (uint32_t)reg_count);
    for (int i = 0; i < reg_count; i++) {
        uint8_t *p = data + HEAD + ROW * (uint32_t)i;
        const Reg *r = &regs[i];
        put32(p, r->club);
        put32(p + 4, r->key);
        put32(p + 8, (uint32_t)r->europe | (uint32_t)r->told << 8 | (uint32_t)r->n << 16 | (uint32_t)r->flags << 24);
        put32(p + 12, (uint32_t)r->listed);
        put32(p + 16, (uint32_t)(r->listed >> 32));
        for (int k = 0; k < r->n; k++) put32(p + 20 + 4 * k, r->who[k]);
    }
    int bad = save_part_add(host, PART_NAME, data, length);
    free(data);
    return bad;
}

int season_squads_read(const char *host)
{
    uint8_t *data = NULL;
    uint32_t size = 0;
    season_squads_reset();
    int result = save_part_read(host, PART_NAME, HEAD, HEAD + ROW * REGS, &data, &size);
    if (result != 1) return result;
    uint32_t n = get32(data + 8);
    if (get32(data) != PART_VERSION || n > REGS || get32(data + 4) != HEAD + ROW * n || size < HEAD + ROW * n ||
        !(regs = calloc(REGS, sizeof *regs))) {
        free(data);
        return -1;
    }
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *p = data + HEAD + ROW * i;
        uint32_t w = get32(p + 8);
        Reg *r = &regs[i];
        *r = (Reg){get32(p), get32(p + 4), (uint8_t)w, (uint8_t)(w >> 8), (uint8_t)(w >> 16), (uint8_t)(w >> 24), 0, {0}};
        if (r->n > SLOTS) r->n = SLOTS;
        r->listed = (uint64_t)get32(p + 12) | (uint64_t)get32(p + 16) << 32;
        for (int k = 0; k < r->n; k++) r->who[k] = get32(p + 20 + 4 * k);
    }
    reg_count = (int)n;
    free(data);
    return 1;
}

static int in_squad(uint32_t club, uint32_t staff)
{
    for (uint32_t i = 0; readable(club) && i < SLOTS; i++)
        if (rd32(g_mem, club + C_SQUAD + 4 * i) == staff) return 1;
    return 0;
}

/* 0 no squad rules, 1 Premier League match, 2 UEFA match of the season. */
static int match_kind(uint32_t fixture, int season)
{
    uint32_t rec = rd32(g_mem, fixture + 0x14);
    if (!readable(rec)) return 0;
    uint32_t id = rd32(g_mem, rec);
    if (season >= SQUAD_UEFA_FIRST &&
        (id == rd32(g_mem, 0x9cf6f8u) || id == rd32(g_mem, 0x9cf6f0u) || id == rd32(g_mem, 0x9cf6e8u)))
        return 2;
    uint32_t table = rd32(g_mem, COMP_TABLE);
    if (season < SQUAD_PL_FIRST || id >= 0x10000u || !readable(table)) return 0;
    uint32_t obj = rd32(g_mem, table + 4u * id);
    return readable(obj) && !strcmp(season_change_file(obj), "eng_prm");
}

void o_008cf5e0(void);

RT_WRAP(008cf5e0, squad_eligibility)
{
    uint32_t staff = rd32(g_mem, cpu.esp + 4u), fixture = rd32(g_mem, cpu.esp + 8u);
    o_008cf5e0();
    if (!rt_unwinding && !inside_list && (cpu.eax & 0xff) == 8) league_refusal = 0;     /* the original's UEFA */
    if (rt_unwinding || inside_list || (cpu.eax & 0xff) || !readable(staff) || !readable(fixture)) return;
    int season = rules_season();
    if (season < SQUAD_UEFA_FIRST) return;
    int kind = match_kind(fixture, season);
    if (!kind) return;
    uint32_t club = rd32(g_mem, fixture + 0x1c);
    Cpu saved = cpu;
    /* A player on loan is in both squads: he plays for the club that has him. */
    if (!in_squad(club, staff) || loaned_out(staff, club)) club = rd32(g_mem, fixture + 0x20);
    if (rt_unwinding || !in_squad(club, staff)) return;
    int europe = kind == 2, summer = !europe && window_open(1), out = 0;
    const Reg *r = reg_of(rd32(g_mem, club), europe);
    if (r && left_out(r, staff, europe, summer))
        out = !called_up(r, club, staff, fixture, europe, summer);
    if (rt_unwinding) return;
    cpu = saved;
    if (out) {
        cpu.eax = (cpu.eax & 0xffffff00u) | 8u;
        league_refusal = !europe;
    }
}

/* The texts of code 8 name European competitions (0x726c3a, 0x726d3f): for the Premier League they name it. They
 * go through the translating sprintf 0x66f4e0, cdecl (out, format, ...). */
#define TEXT_ONE 0xa1743cu
#define TEXT_MANY 0xa1773cu

static const char *screen_text(uint32_t format, uint32_t staff);

/* Called by the one wrap of 0x66f4e0 (turkish.c format_text) before the original runs. */
void season_squads_format_text(void)
{
    uint32_t format = rd32(g_mem, cpu.esp + 8u);
    if (picking || euro_screen) {
        static uint32_t buf;
        const char *s = screen_text(format, cpu.edi);
        if (s) {
            if (!buf) buf = win_static_alloc(128);
            win_put_str(buf, s, 128);
            wr32(g_mem, cpu.esp + 8u, buf);
        }
    }
    if (league_refusal && (format == TEXT_ONE || format == TEXT_MANY)) {
        static uint32_t one, many;
        uint32_t *ours = format == TEXT_ONE ? &one : &many;
        if (!*ours) {
            *ours = win_static_alloc(128);
            win_put_str(*ours, format == TEXT_ONE
                        ? "<%s - player> has no place in the Premier League squad."
                        : "<%s - players list> have no place in the Premier League squad.", 128);
        }
        wr32(g_mem, cpu.esp + 8u, *ours);
    }
}

/* A computer club's UEFA list: the players it picked keep their places as far as the home-grown limits allow, and
 * home-grown players of its squad take the places left. */
static void fill_home_grown(uint32_t club, int season)
{
    int club_min = 0, min = squad_uefa_minimum(season, &club_min);
    SquadMan m[SLOTS];
    uint32_t who[SLOTS];
    int n = 0, marked = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
        if (!readable(s) || !readable(rd32(g_mem, s + S_PLAYER)) || (int8_t)g_mem[s + S_AGE] < 20) continue;
        int mark = g_mem[s + S_MARK], hg = 0, trained = 0;
        if (mark != 2) {                        /* as 0x85aae0 leaves players out (0x85ab71..0x85aba5) */
            uint32_t a[1] = {s};
            uint32_t deal = call_this(CONTRACT, rd32(g_mem, CONTRACTS), 1, a);
            if ((mark & 0x18) || (readable(deal) && (g_mem[deal + 0x35] & 0x3f) == 5) || loaned_out(s, club))
                continue;
        }
        career_of(s, club, 1, season, &hg, &trained);
        who[n] = s;
        m[n] = (SquadMan){(uint32_t)n, ability(s), mark == 2, (uint8_t)hg, (uint8_t)trained, 0};
        marked += mark == 2;
        n++;
    }
    for (int k = 0; k < 2 && !rt_unwinding; k++) {      /* two fit goalkeepers keep their places */
        int best = -1;
        for (int i = 0; i < n; i++)
            if (m[i].first < 2 && keeper(who[m[i].id]) && !injured(who[m[i].id]) &&
                (best < 0 || m[i].ability > m[best].ability))
                best = i;
        if (best >= 0) m[best].first = 2;
    }
    if (rt_unwinding) return;
    squad_list(m, n, marked, SQUAD_LIST - min, SQUAD_LIST - club_min);
    int changed = 0;
    for (int i = 0; i < n; i++) {
        uint32_t s = who[m[i].id];
        if ((g_mem[s + S_MARK] == 2) == m[i].listed) continue;
        g_mem[s + S_MARK] = m[i].listed ? 2 : 0;
        changed++;
    }
    if (logging())
        fprintf(stderr, "recomp: squads: UEFA pick of %.40s, season %d: %d registered, %d places changed\n",
                win_str(club + 4), season, marked, changed);
}

uint32_t rt_squad_picking(void) { return (uint32_t)picking; }

static int hand_counts(int8_t mark) { return mark == 1 || mark == 2; }

/* The Auto button of the Premier League screen: the game's list, as at a registration point. */
static void auto_league(void)
{
    uint32_t club = club_by_id((int32_t)pick->club);
    SquadMan m[SLOTS];
    uint32_t who[SLOTS];
    int n = 0, season = rules_season();
    for (int i = 0; club && i < pick->n && !rt_unwinding; i++) {
        uint32_t s = pick->who[i];
        if (g_mem[s + S_MARK] == 8) continue;
        int hg = 0, trained = 0;
        career_of(s, club, 0, season, &hg, &trained);
        who[n] = s;
        m[n] = (SquadMan){(uint32_t)n, ability(s), 0, (uint8_t)hg, 1, 0};
        n++;
    }
    for (int k = 0; k < 2 && !rt_unwinding; k++) {
        int best = -1;
        for (int i = 0; i < n; i++)
            if (m[i].first < 2 && keeper(who[m[i].id]) && !injured(who[m[i].id]) &&
                (best < 0 || m[i].ability > m[best].ability))
                best = i;
        if (best >= 0) m[best].first = 2;
    }
    if (rt_unwinding) return;
    squad_list(m, n, SQUAD_LIST, SQUAD_PL_NOT_HOME_GROWN, SQUAD_LIST);
    for (int i = 0; i < n; i++) g_mem[who[m[i].id] + S_MARK] = m[i].listed ? 1 : 0;
}

/* The Auto button of a European screen: the players in stay, the best of the others fill the places the limits allow. */
static void auto_europe(uint32_t club, int season)
{
    int club_min = 0, min = squad_uefa_minimum(season, &club_min);
    SquadMan m[SLOTS];
    uint32_t who[SLOTS];
    int n = 0, in = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
        if (!readable(s) || !readable(rd32(g_mem, s + S_PLAYER)) || (int8_t)g_mem[s + S_AGE] < 20) continue;
        int mark = g_mem[s + S_MARK], hg = 0, trained = 0, has = hand_counts((int8_t)mark);
        if (!has) {
            uint32_t a[1] = {s};
            uint32_t deal = call_this(CONTRACT, rd32(g_mem, CONTRACTS), 1, a);
            if (mark || (readable(deal) && (g_mem[deal + 0x35] & 0x3f) == 5) || loaned_out(s, club)) continue;
        }
        career_of(s, club, 1, season, &hg, &trained);
        who[n] = s;
        m[n] = (SquadMan){(uint32_t)n, ability(s), has ? 3 : 0, (uint8_t)hg, (uint8_t)trained, 0};
        in += has;
        n++;
    }
    for (int k = 0; k < 2 && !rt_unwinding; k++) {
        int best = -1;
        for (int i = 0; i < n; i++)
            if (m[i].first < 2 && keeper(who[m[i].id]) && !injured(who[m[i].id]) &&
                (best < 0 || m[i].ability > m[best].ability))
                best = i;
        if (best >= 0) m[best].first = 2;
    }
    if (rt_unwinding) return;
    squad_list(m, n, SQUAD_LIST, SQUAD_LIST - min, SQUAD_LIST - club_min);
    for (int i = 0; i < n; i++)
        if (m[i].listed && !g_mem[who[m[i].id] + S_MARK]) g_mem[who[m[i].id] + S_MARK] = 1;
    if (logging()) fprintf(stderr, "recomp: squads: screen Auto, Europe, %d in before\n", in);
}

/* SQUAD_MANAGER::select_euro_registered_players 0x85aae0, thiscall (club, stage, flag), ret 0xc. */
void o_0085aae0(void);

RT_WRAP(0085aae0, squad_euro_pick)
{
    uint32_t club = rd32(g_mem, cpu.esp + 4u), stage = rd32(g_mem, cpu.esp + 8u) & 0xff;
    uint32_t flag = rd32(g_mem, cpu.esp + 12u);
    int season = rules_season();
    /* The screen's Auto button (flag 1): the original's pick has no home-grown test. */
    if (picking || (flag && stage != 3 && season >= SQUAD_UEFA_FIRST && readable(club))) {
        Cpu before = cpu;
        if (picking) auto_league();
        else auto_europe(club, season);
        if (!rt_unwinding) {
            cpu = before;
            rt_ret_stdcall(0, 3);
        }
        return;
    }
    o_0085aae0();
    /* The winter registration changes two places at most (0x85acec): it stays the original's. */
    if (rt_unwinding || flag || stage == 3 || season < SQUAD_UEFA_FIRST || !readable(club)) return;
    Cpu saved = cpu;
    fill_home_grown(club, season);
    if (!rt_unwinding) cpu = saved;
}

/* ---- The squad screen ----
 *
 * The original's European registration screen: open 0x4752b0 (cdecl manager, news id), build 0x475520, handler
 * 0x47a9e0, leave 0x47c070. It keeps its choice at staff +0x6d: 0 out, 1 added, 2 registered, 4 to be removed, 8 or
 * 0x10 not eligible. A row click changes 0 and 1, or 2 and 4 (0x47bbb8). A button is drawn on a player who is out only
 * while slot 0xd + slot 0xe - slot 0xf is under slot 0xc (0x478f72). Confirm (code 0x17) turns 1 into 2 and 4 into 0
 * (0x47ae1c).
 *
 * For the Premier League the same screen runs with slot 2 = 2, stage 2, a limit of 25, and marks of our own: in 1
 * (a mark 2 cannot be taken out again before stage 3), out 4, no place needed 8. They go in before each call of the
 * screen's code and the UEFA marks come back after it. Slots 0xd and 0xf are both 1: the count stays the players in,
 * and a slot 0xd other than 0 keeps Submit from "Incomplete" (0x47be79) for a small squad. */
#define SCREENS 0xb74450u
#define SCREEN_PUSH 0x007fe600u
#define SCREEN_GET 0x007ff010u
#define SCREEN_SET 0x007ff270u
#define NEWS_FIND 0x00786b70u           /* News::find, thiscall (manager, id, out item) */
#define INPUT_SEEN 0xb77c84u            /* the handler reads a box answer only then (0x47ab19) */
#define CONFIRM_CODE 0xdd6be0u
#define CONFIRM_BUTTON 0xdd6be4u
#define SUBMIT_CODE 0x17u
#define OUR_CODE 0x7cu                  /* the box of a refused change; the original's codes are below 0x40 */
#define CONFIRM_PUSH 0x591840u          /* cdecl (title, heading, text, 1, colour, colour, code) */
#define GAME_TITLE 0x839570u
#define HEADING_COLOUR 0x839590u
#define SPRINTF 0x66f4e0u
#define RESPOND_TEXT 0xa69488u
#define BACK_RESULT 0xfffffff7u
#define REDRAW_RESULT 0xfffffff5u

static uint32_t call_c(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t screen_slot(uint32_t n)
{
    uint32_t a[1] = {n};
    return call_this(SCREEN_GET, SCREENS, 1, a);
}

static void screen_set(uint32_t n, uint32_t value)
{
    uint32_t a[3] = {n, value, 0};
    call_this(SCREEN_SET, SCREENS, 3, a);
}

static uint32_t manager_club(uint32_t manager)
{
    uint32_t club = readable(manager) ? rd32(g_mem, manager + S_CLUB) : 0;
    return readable(club) ? club : 0;
}

/* The list an item offers a choice of, when the choice is still open. */
static Reg *open_choice(uint32_t item, uint32_t manager)
{
    uint32_t club = manager_club(manager);
    if (!is_pick(item) || !club || SLOT(item, 3) || rules_season() < SQUAD_PL_FIRST || !premier_league(club) ||
        SLOT(item, 4) != rd32(g_mem, club))
        return NULL;
    Reg *r = reg_of(rd32(g_mem, club), 0);
    return r && !(r->flags & REG_CHOSEN) && r->key == SLOT(item, 5) ? r : NULL;
}

int season_squads_button(uint32_t item, uint32_t manager, uint32_t label, uint32_t handler)
{
    if (!open_choice(item, manager) || !readable(label) || !readable(handler)) return 0;
    uint32_t a[2] = {label, RESPOND_TEXT};
    call_c(SPRINTF, 2, a);
    wr32(g_mem, handler, 0x4752b0u);
    return 1;
}

/* Opens the screen on the club's Premier League list. */
static void open_league(uint32_t manager, uint32_t news, const Reg *r)
{
    uint32_t club = manager_club(manager);
    pick = NULL;
    for (int i = 0; i < MANAGERS; i++)
        if (picks[i].manager == manager) { pick = &picks[i]; break; }
        else if (!pick && !picks[i].manager) pick = &picks[i];
    if (!pick) pick = picks;
    memset(pick, 0, sizeof *pick);
    int seniors = 0, in = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
        if (!readable(s) || !readable(rd32(g_mem, s + S_PLAYER))) continue;
        uint8_t mark = 8;
        if (squad_man(club, i) && needs_place(s, 0)) {
            int had = reg_has(r, rd32(g_mem, s + S_ID));
            mark = had >= 0 && (r->listed >> had & 1) ? 1 : 4;
            seniors++;
            in += mark == 1;
        }
        pick->who[pick->n] = s;
        pick->mark[pick->n++] = mark;
    }
    if (rt_unwinding) return;
    pick->manager = manager;
    pick->news = news;
    pick->club = rd32(g_mem, club);
    uint32_t push[5] = {0x475520u, 0x47a9e0u, 1, 0x47c070u, 0};
    if (!call_this(SCREEN_PUSH, SCREENS, 5, push)) return;
    /* As 0x4752b0 fills them (0x4753c6..0x4754f9); 0xb the stage, 0xc the limit, 0xd to 0xf the count. */
    const uint32_t value[19] = {manager, news, 2, 0, 0x41, 8, 6, 0, 0, 0xffffffffu, 0xffffffffu, 2, SQUAD_LIST,
                                1, (uint32_t)in, 1, 0, 0, 0};
    for (uint32_t i = 0; i < 19 && !rt_unwinding; i++) screen_set(i, value[i]);
    if (logging())
        fprintf(stderr, "recomp: squads: screen of %.40s: %d need a place, %d in\n", win_str(club + 4), seniors, in);
}

void o_004752b0(void);

RT_WRAP(004752b0, squad_screen_open)
{
    uint32_t manager = rd32(g_mem, cpu.esp + 4u), news = rd32(g_mem, cpu.esp + 8u);
    if (rules_season() < SQUAD_PL_FIRST) {      /* no Premier League choice yet: the original alone */
        o_004752b0();
        return;
    }
    uint32_t store = rd32(g_mem, NEWS_STORE);
    static uint32_t item;
    if (!item) item = win_static_alloc(NEWS_ITEM_ROOM);
    Cpu saved = cpu;
    uint32_t a[2] = {0, 0}, f[3] = {manager, news, item};
    call_this(NEWS_ITEM_NEW, item, 2, a);
    int found = readable(store) && call_this(NEWS_FIND, store, 3, f);
    const Reg *r = found && !rt_unwinding ? open_choice(item, manager) : NULL;
    if (!r) {
        if (rt_unwinding) return;
        cpu = saved;
        o_004752b0();
        return;
    }
    open_league(manager, news, r);
    if (!rt_unwinding) {
        cpu = saved;
        cpu.esp += 4;                   /* cdecl */
    }
}

/* 1 when the screen on top is the Premier League one, 2 when a European one that the limits act on. */
static int screen_kind(void)
{
    if (screen_slot(2) != 2 || rt_unwinding) return 0;
    uint32_t news = screen_slot(1), manager = screen_slot(0), club = manager_club(manager);
    for (int i = 0; i < MANAGERS && club && !rt_unwinding; i++)
        if (picks[i].manager == manager && picks[i].news == news && picks[i].club == rd32(g_mem, club)) {
            pick = &picks[i];
            return 1;
        }
    return rules_season() >= SQUAD_UEFA_FIRST ? 2 : 0;
}

static void marks_in(void)
{
    for (int i = 0; i < pick->n; i++) {
        pick->uefa[i] = g_mem[pick->who[i] + S_MARK];
        g_mem[pick->who[i] + S_MARK] = pick->mark[i];
    }
    picking = 1;
}

/* The marks are kept as 1 in and 4 out: the screen draws "Out" for 4 and a click makes 2, which it cannot take out
 * again. After a confirm they stay as the screen left them, 2 in and 0 out. */
static void marks_out(int submitted)
{
    for (int i = 0; i < pick->n; i++) {
        uint8_t m = g_mem[pick->who[i] + S_MARK];
        pick->mark[i] = submitted ? m : m == 2 ? 1 : !m ? 4 : m;
        g_mem[pick->who[i] + S_MARK] = pick->uefa[i];
    }
    picking = 0;
}

/* The squad as the screen counts it now. */
static SquadCount screen_count(uint32_t club, int europe, const uint32_t *who, const uint8_t *mark, int n)
{
    SquadCount c = {0, 0, 0};
    int season = rules_season();
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (!hand_counts((int8_t)mark[i])) continue;
        int hg = 0, trained = 0;
        career_of(who[i], club, europe, season, &hg, &trained);
        c.in++;
        c.other += !hg;
        c.not_club += !trained;
    }
    return c;
}

/* The players of the screen's club with their marks as they stand. */
static int screen_men(uint32_t club, uint32_t *who, uint8_t *mark)
{
    int n = 0;
    for (uint32_t i = 0; i < SLOTS; i++) {
        uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
        if (!readable(s) || !readable(rd32(g_mem, s + S_PLAYER))) continue;
        who[n] = s;
        mark[n++] = g_mem[s + S_MARK];
    }
    return n;
}

static void refuse_box(const char *text)
{
    static uint32_t heading, body;
    if (!heading) {
        heading = win_static_alloc(64);
        body = win_static_alloc(256);
        win_put_str(heading, "Home-grown players", 64);
    }
    win_put_str(body, text, 256);
    uint32_t one[1] = {1}, zero[1] = {0};
    uint32_t a[7] = {call_c(GAME_TITLE, 0, NULL), heading, body, 1, call_c(HEADING_COLOUR, 1, one),
                     call_c(HEADING_COLOUR, 1, zero), OUR_CODE};
    call_c(CONFIRM_PUSH, 7, a);
    if (logging()) fprintf(stderr, "recomp: squads: screen refused: %s\n", text);
}

/* After the handler: a click that breaks a limit is taken back. Auto and Clear change many marks: Auto keeps the
 * limits itself. */
static void check_change(int kind, uint32_t club, const uint32_t *who, const uint8_t *before, int n, uint32_t added,
                         uint32_t removed)
{
    uint32_t now_who[SLOTS];
    uint8_t now[SLOTS];
    int m = screen_men(club, now_who, now), changed = 0;
    if (m != n) return;
    for (int i = 0; i < n; i++) {
        if (now_who[i] != who[i]) return;
        changed += now[i] != before[i];
    }
    if (changed != 1) return;
    int europe = kind == 2, season = rules_season(), club_min = 0;
    int min = europe ? squad_uefa_minimum(season, &club_min) : 0;
    SquadCount was = screen_count(club, europe, who, before, n), is = screen_count(club, europe, who, now, n);
    int max_other = europe ? SQUAD_LIST - min : SQUAD_PL_NOT_HOME_GROWN;
    int max_club = europe ? SQUAD_LIST - club_min : SQUAD_LIST;
    if (rt_unwinding || !squad_over_limit(was, is, SQUAD_LIST, max_other, max_club)) return;
    for (int i = 0; i < n; i++) g_mem[who[i] + S_MARK] = before[i];
    screen_set(0xe, added);
    screen_set(0xf, removed);
    char t[256];
    if (is.other > max_other && is.other > was.other)
        snprintf(t, sizeof t, "The squad can have at most %d players who are not home-grown.", max_other);
    else if (is.not_club > max_club && is.not_club > was.not_club)
        snprintf(t, sizeof t, "The squad can have at most %d players who are not club-trained.", max_club);
    else
        snprintf(t, sizeof t, "The squad can have at most %d players.", SQUAD_LIST);
    refuse_box(t);
}

/* The Premier League's Clear: the original takes the added out and puts the removed back (0x47b2d4), so here it
 * moves both ways at once. All go out. */
static void clear_league(const uint32_t *who, const uint8_t *before, int n)
{
    int back = 0, gone = 0;
    for (int i = 0; i < n; i++) {
        uint8_t now = g_mem[who[i] + S_MARK];
        back += before[i] == 4 && now == 2;
        gone += before[i] == 1 && now == 0;
    }
    if (back < 2 && !(back && gone)) return;
    for (int i = 0; i < n; i++)
        if (hand_counts((int8_t)g_mem[who[i] + S_MARK])) g_mem[who[i] + S_MARK] = 4;
}

/* The manager confirmed: the list is the marks. */
static void commit_league(void)
{
    Reg *r = reg_of(pick->club, 0);
    uint32_t club = club_by_id((int32_t)pick->club);
    if (!r || !club) return;
    for (int i = 0; i < pick->n; i++)
        if (pick->mark[i] == 1) return;         /* the confirm failed for lack of memory (0x47ad8c) */
    r->n = 0, r->listed = 0;
    int listed = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = squad_man(club, i);
        if (!s || !needs_place(s, 0)) continue;
        for (int k = 0; k < pick->n; k++) {
            if (pick->who[k] != s) continue;
            r->who[r->n] = rd32(g_mem, s + S_ID);
            if (pick->mark[k] == 2) r->listed |= 1ull << r->n, listed++;
            r->n++;
            break;
        }
    }
    r->flags |= REG_CHOSEN;
    r->told = 1;
    if (logging()) fprintf(stderr, "recomp: squads: the manager's list of %.40s: %d of %d\n", win_str(club + 4), listed, r->n);
}

void o_00475520(void);
void o_0047a9e0(void);

RT_WRAP(00475520, squad_screen_build)
{
    Cpu saved = cpu;
    int kind = screen_kind();
    if (rt_unwinding) return;
    cpu = saved;
    if (kind == 1) marks_in();
    euro_screen = kind == 2;
    o_00475520();
    euro_screen = 0;
    if (kind == 1) marks_out(0);
}

RT_WRAP(0047a9e0, squad_screen_event)
{
    Cpu saved = cpu;
    int kind = screen_kind();
    if (rt_unwinding) return;
    if (!kind) {
        cpu = saved;
        o_0047a9e0();
        return;
    }
    if (rd32(g_mem, CONFIRM_CODE) == OUR_CODE && rd32(g_mem, INPUT_SEEN)) {
        wr32(g_mem, CONFIRM_CODE, 0);
        wr32(g_mem, CONFIRM_BUTTON, 0);
    }
    int submit = rd32(g_mem, INPUT_SEEN) && rd32(g_mem, CONFIRM_CODE) == SUBMIT_CODE &&
                 rd32(g_mem, CONFIRM_BUTTON) == 2;
    uint32_t club = manager_club(screen_slot(0)), added = screen_slot(0xe), removed = screen_slot(0xf);
    uint32_t who[SLOTS];
    uint8_t before[SLOTS];
    if (kind == 1) marks_in();
    int n = club ? screen_men(club, who, before) : 0;
    euro_screen = kind == 2;
    cpu = saved;
    o_0047a9e0();
    Cpu after = cpu;
    euro_screen = 0;
    if (!rt_unwinding && kind == 1 && after.eax == REDRAW_RESULT) clear_league(who, before, n);
    if (!rt_unwinding && club && after.eax == REDRAW_RESULT) check_change(kind, club, who, before, n, added, removed);
    if (kind != 1) {
        if (!rt_unwinding) cpu = after;
        return;
    }
    if (!rt_unwinding && after.eax == REDRAW_RESULT) {      /* the counts from the marks: Clear and Auto move many */
        int one = 0;
        for (int i = 0; i < pick->n; i++) one += hand_counts((int8_t)g_mem[pick->who[i] + S_MARK]);
        screen_set(0xd, 1);
        screen_set(0xe, (uint32_t)one);
        screen_set(0xf, 1);
    }
    marks_out(submit);
    if (!rt_unwinding && submit && after.eax == BACK_RESULT) commit_league();
    if (!rt_unwinding) cpu = after;
}

/* The words of the screen: "In HG" on a home-grown player who is in; for the Premier League "HG" on one who is out,
 * and its name where the original says Europe. A European Out stays, as it marks a player to be removed (0x478f4b). */
static const char *screen_text(uint32_t format, uint32_t staff)
{
    uint32_t club = picking ? club_by_id((int32_t)pick->club) : 0;
    if (!picking) {
        Cpu saved = cpu;
        uint32_t m = screen_slot(0);
        club = manager_club(m);
        if (rt_unwinding) return NULL;
        cpu = saved;
    }
    if (format == 0x9910f8u || (format == 0x9910c8u && picking)) { /* In, Out: the row's player is in edi (0x478e88) */
        int hg = 0, trained = 0;
        if (club && readable(staff) && readable(rd32(g_mem, staff + S_PLAYER)))
            career_of(staff, club, !picking, rules_season(), &hg, &trained);
        if (!hg) return NULL;
        return format == 0x9910f8u ? "In HG" : "HG";     /* the button cuts "Out HG" */
    }
    if (!picking) return NULL;
    switch (format) {
    case 0x9911d8u: return "{}<%s - club>{} Premier League Squad";
    case 0x99123cu: return "Submit Premier League Squad";
    case 0x991218u: return "Submit the current Premier League squad ?";
    case 0x991124u: return "PL";
    case 0x98e994u:
        return readable(staff) && squad_under_21((int16_t)rd16(g_mem, staff + S_BORN + 2), date_season()) ? "U21" : NULL;
    default: return NULL;
    }
}
