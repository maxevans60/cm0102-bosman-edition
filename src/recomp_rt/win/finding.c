/* Finding players (0.8.12): age and ability filters (issue 262), shortlist groups (195), scouting many players at
 * once (265) and news of players linked with your club (264). Addresses are of cm0102.exe 3.9.68.
 *
 * The filters. The Filters screen 0x8133a0 gets a third tab, More (page 3 of its slot 2; the original's input
 * 0x818100 switches to it like to the other two). The values live in the runtime only, for this run. They filter the
 * list of the screen, in SearchFilters::player_matches_filter 0x807450, which only the list fill 0x7af160 calls:
 * scouts and computer clubs do not use it. The fill skips the call for the default filters (0x7af3fa), so
 * tools/recomp/scout_rating.py asks rt_finding_filtering there.
 *
 * Shortlist groups. A player of the manager can have group A, B or C, set in the Action menu of his profile and shown
 * alone by the Group button of the Short List tab. A group is a scout row of player_log.h with the manager id's top
 * bit set and the group as its ability: the row goes into the save and goes away with the player, and an older
 * program never matches it.
 *
 * Scouting. "Scout Squad" on another club's screen and "Scout These" on the search screen (the players of the page)
 * ask for the same report as Scout Player of the Action menu: get_scout_request_status 0x7f8ff0, then
 * add_scout_request 0x7f9290 for a status of 0 or 1. */
#include "win.h"
#include "options.h"
#include "player_log.h"
#include "../rt.h"
#include "../rt_host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREENS 0xb74450u
#define NODE_SLOT 0x7ff010u         /* thiscall on S (slot) */
#define BUTTON 0x804030u            /* thiscall on S, 12 args: a button with its own rectangle */
#define BOX_TEXT 0x803fd0u          /* thiscall on S, 11 args: a text with its own rectangle */
#define AREA_CREATE 0x55fba0u       /* thiscall on a Display, 11 args */
#define WIDGET_CREATE 0x55f990u     /* thiscall on a Display, 18 args */
#define BACKGROUND_OFF 0x41c0d0u
#define COLOUR 0x5e4800u
#define DISPLAYS 0xb74c4cu
#define PLAYER_SLOT 0xb77c7au
#define PLAYER_MANAGER 0xb74c26u
#define WIDGETS 0xba95eu            /* Display + this: widget 0; 0x18c bytes each */
#define WIDGET_SIZE 0x18cu
#define WIDGET_COUNT 0x12e9a0u      /* Display + this: s16 */
#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define SCOUT_MANAGER 0xb74448u
#define SCOUT_STATUS 0x7f8ff0u      /* thiscall (player, club 0), ret 8 */
#define SCOUT_ADD 0x7f9290u         /* thiscall (player, club 0), ret 8 */
#define LIST_TYPE 0x80eaa0u         /* thiscall on the search session (-1), ret 4 */
#define SET_FILTERS 0x804c10u       /* thiscall on the session (filters), ret 4: empties the result cache */
#define GAME_DATE 0xae2c90u
#define PROFILE_ID 0x7d7u
#define REBUILD ((uint32_t)-11)

#define BUTTON_COLOUR 0xae317eu
#define BUTTON_TEXT 0xae3184u
#define TEXT_TITLE 0xaebdeau
#define TEXT_YELLOW 0xaebdecu
#define TEXT_LIGHT 0xae3154u
#define POPUP_COLOUR 0xae31aau

/* Ids that the original does not use. */
#define MORE_ID 0x7d80u             /* the More tab: data the step, -1 or +1, times the row */
#define GROUP_VIEW_ID 0x7d81u
#define SCOUT_PAGE_ID 0x7d82u
#define SCOUT_SQUAD_ID 0x7d83u      /* data: the club */
#define GROUP_SET_ID 0x7d84u        /* data: the group 0 to 3 */
#define GROUP_ROW 0x80000000u

enum { AGE_FROM, AGE_TO, MIN_CA, MIN_PA, VALUES };
static const int low[VALUES] = {14, 14, 10, 10}, high[VALUES] = {45, 45, 200, 200}, step[VALUES] = {1, 1, 10, 10};
/* One set for each manager slot: in a hot seat or network game each manager has their own. */
typedef struct {
    int value[VALUES], pending[VALUES];     /* 0: any */
    int group_shown;                        /* 0 all, 1 to 3 */
    int asked;                              /* 1 + the players of the last scout click, shown once on its button */
} Finding;
static Finding finding[16];

static Finding *mine(void) { return &finding[rd16(g_mem, 0xb77c7au) & 15]; }
static uint32_t scratch;

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static uint32_t manager(void)
{
    return rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static uint32_t node_slot(uint32_t n) { return call_this(NODE_SLOT, SCREENS, 1, &n); }

static int zone_always(void) { return 1; }

/* The text of a button or menu item that this file makes. Widget create copies it. The block comes from the zone
 * (heap.c), not the game heap: a block of the game heap moved the game's later blocks, and a new game gave another
 * "staff history.tmp" than 0.8.11 once the Scout Squad button was built (Q152, F549). */
static uint32_t text(const char *s)
{
    if (!scratch) {
        int (*was)(void) = rt_heap_zone;
        rt_heap_zone = zone_always;
        scratch = rt_alloc_zero(128);
        rt_heap_zone = was;
    }
    win_put_str(scratch, s, 120);
    return scratch;
}

static uint32_t widget_link(int16_t w) { return rd16(g_mem, display() + WIDGETS + 8 + (uint32_t)w * WIDGET_SIZE); }
static uint32_t widget_data(int16_t w) { return rd32(g_mem, display() + WIDGETS + 0x48 + (uint32_t)w * WIDGET_SIZE); }

static void button(int x1, int y1, int x2, int y2, const char *s, uint32_t id, uint32_t data)
{
    uint32_t b[12] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, 0x30, rd16(g_mem, BUTTON_COLOUR), 0xc, 1,
                      rd16(g_mem, BUTTON_TEXT), text(s), id, data};
    call_this(BUTTON, SCREENS, 12, b);
}

static void label(int x1, int y1, int x2, int y2, uint32_t style, uint32_t colour, uint32_t font, uint32_t ink,
                  const char *s)
{
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, style, colour, 0xc, font, ink, text(s), 1};
    call_this(BOX_TEXT, SCREENS, 11, a);
}

/* ---- Filters ---- */

static int filtering(const int *v) { return v[AGE_FROM] || v[AGE_TO] || v[MIN_CA] || v[MIN_PA]; }

uint32_t rt_finding_filtering(void) { return filtering(mine()->value) || mine()->group_shown; }

static int group_of(uint32_t staff_id)
{
    uint32_t m = manager();
    const ScoutRating *r = m ? scout_rating_get(rd32(g_mem, m) | GROUP_ROW, staff_id) : NULL;
    return r ? r->ability : 0;
}

void o_00807450(void);

RT_WRAP(00807450, finding_match)
{
    uint32_t found = rt_arg(0);
    o_00807450();
    if (rt_unwinding || !cpu.eax || !found) return;
    uint32_t index = rd32(g_mem, found + 0xc);
    if (index >= rd32(g_mem, STAFF_COUNT)) return;
    uint32_t staff = rd32(g_mem, STAFF_TABLE) + index * STAFF_SIZE, data = rd32(g_mem, staff + 0x61);
    int age = rd8(g_mem, staff + 0x18);
    const int *value = mine()->value;
    int group_shown = mine()->group_shown;
    int pass = !(value[AGE_FROM] && age < value[AGE_FROM]) && !(value[AGE_TO] && age > value[AGE_TO]);
    if (options_bool(OPT_SHOW_ABILITY) && (value[MIN_CA] || value[MIN_PA]))
        pass = pass && data && (int16_t)rd16(g_mem, data + 5) >= value[MIN_CA] &&
               (int16_t)rd16(g_mem, data + 7) >= value[MIN_PA];
    if (pass && group_shown) {
        uint32_t list = 0xffffffffu, s = node_slot(0);
        if (!rt_unwinding && s && (call_this(LIST_TYPE, s, 1, &list) & 0xff) == 1)
            pass = group_of(rd32(g_mem, staff)) == group_shown;
    }
    if (!pass) cpu.eax = 0;
}

/* The page More: the box of the original (its place and size of the other pages), our own rows. */
static void more_page(void)
{
    uint32_t cover[11] = {0, 0, 799, 599, 1, 0, 1, 0, 2, 0, 0xffffffffu};
    call_this(AREA_CREATE, display(), 11, cover);
    uint32_t off = 0;
    call_this(BACKGROUND_OFF, 0, 1, &off);    /* cdecl (0) */
    uint32_t c[4] = {0, 0x38, 0, 0};
    Cpu saved = cpu;
    uint32_t box = rt_callback(COLOUR, 4, c) & 0xffff;
    cpu = saved;
    uint32_t frame[11] = {107, 50, 781, 549, 1, 0, 1, 0, 0x30, box, 0xffffffffu};
    call_this(AREA_CREATE, display(), 11, frame);
    uint32_t light = rd16(g_mem, TEXT_LIGHT), yellow = rd16(g_mem, TEXT_YELLOW);
    label(117, 60, 771, 105, 0x30, rd16(g_mem, TEXT_TITLE), 4, rd16(g_mem, BUTTON_TEXT), "Filters: More");
    button(117, 115, 240, 135, "General", 1, 1);
    button(244, 115, 367, 135, "Attributes", 1, 2);
    label(371, 115, 467, 135, 0x221, yellow, 2, yellow, "More");
    button(646, 115, 771, 135, "Clear", 2, 0);

    static const char *const name[VALUES] = {"Age from", "Age to", "Ability at least", "Potential at least"};
    int rows = options_bool(OPT_SHOW_ABILITY) ? VALUES : 2;
    for (int i = 0; i < rows; i++) {
        int y = 180 + i * 40;
        char t[16] = "Any";
        if (mine()->pending[i]) snprintf(t, sizeof t, "%d", mine()->pending[i]);
        label(160, y, 360, y + 24, 1, 0, 2, light, name[i]);
        button(380, y, 420, y + 24, "-", MORE_ID, (uint32_t)(i * 2));
        label(430, y, 510, y + 24, 0x221, yellow, 2, yellow, t);
        button(520, y, 560, y + 24, "+", MORE_ID, (uint32_t)(i * 2 + 1));
    }
    if (rows == 2)
        label(160, 280, 720, 304, 1, 0, 1, light, "Turn on Ability in Bosman Edition Options to filter by ability.");
    button(117, 505, 640, 535, "Cancel", 8, 0);
    button(646, 505, 771, 535, "Ok", 9, 0);
}

void o_008133a0(void);
void o_00818100(void);
void o_00813210(void);

RT_WRAP(00813210, finding_filters_open)
{
    memcpy(mine()->pending, mine()->value, sizeof mine()->value);
    o_00813210();
}

RT_WRAP(008133a0, finding_filters_build)
{
    if (node_slot(2) == 3) {
        more_page();
        rt_ret_cdecl(0);
        return;
    }
    o_008133a0();
    if (rt_unwinding) return;
    uint32_t eax = cpu.eax;
    button(371, 115, 467, 135, filtering(mine()->pending) ? "More *" : "More", 1, 3);
    cpu.eax = eax;
}

RT_WRAP(00818100, finding_filters_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0) {
        uint32_t id = widget_link(w), data = widget_data(w);
        if (id == MORE_ID && data < 2 * VALUES) {
            int *pending = mine()->pending, i = (int)data / 2, v = pending[i], up = (int)data & 1;
            if (!v) v = up ? (i == AGE_TO ? 21 : i == AGE_FROM ? 16 : 100) : 0;
            else v += up ? step[i] : -step[i];
            pending[i] = v < low[i] ? 0 : v > high[i] ? high[i] : v;
            rt_ret_cdecl(REBUILD);
            return;
        }
        if (id == 2) {
            memset(mine()->pending, 0, sizeof mine()->pending);
            /* On More, do not let the original clear: it would clear the Attributes filters. */
            if (node_slot(2) == 3) {
                rt_ret_cdecl(REBUILD);
                return;
            }
        }
        if (id == 9) memcpy(mine()->value, mine()->pending, sizeof mine()->value);
    }
    o_00818100();
}

/* ---- The search screen ---- */

/* 1 when the manager can ask his scouts: he has a club. The original's get_scout_request_status 0x7f8ff0 stops with
 * the box "scout_manager.cpp 1643" (0x7f9064) for a manager with none: before Take Control of a new game, or after he
 * left his job. */
static int has_scouts(uint32_t m) { return m && rd32(g_mem, m + 0x39); }

/* Called after the search screen's build (playersearch.c). */
void finding_search_screen(void)
{
    uint32_t eax = cpu.eax, session = node_slot(0), current = 0xffffffffu;
    if (rt_unwinding || !session) return;
    uint32_t type = call_this(LIST_TYPE, session, 1, &current) & 0xff;
    if (type == 3) return;               /* list types: 1 shortlist, 2 player search, 3 staff search, 4 a scout */
    static const char *const groups[4] = {"Group: All", "Group: A", "Group: B", "Group: C"};
    Finding *f = mine();
    if (type == 1) button(362, 124, 440, 144, groups[f->group_shown], GROUP_VIEW_ID, 0);
    else f->group_shown = 0;
    char t[32] = "Scout These";
    if (f->asked) snprintf(t, sizeof t, "Asked: %d", f->asked - 1);
    f->asked = 0;
    if (has_scouts(manager())) button(444, 124, 526, 144, t, SCOUT_PAGE_ID, 0);
    cpu.eax = eax;
}

/* One report request, as Scout Player. 1 when added. */
static int scout(uint32_t staff)
{
    uint32_t m = manager(), a[2] = {staff, 0};
    if (!staff || !m || !rd32(g_mem, staff + 0x61) || rd32(g_mem, staff) >= rd32(g_mem, STAFF_COUNT)) return 0;
    if (rd32(g_mem, staff + 0x39) && rd32(g_mem, staff + 0x39) == rd32(g_mem, m + 0x39)) return 0;
    uint32_t status = call_this(SCOUT_STATUS, rd32(g_mem, SCOUT_MANAGER), 2, a) & 0xff;
    if (rt_unwinding || status > 1) return 0;
    call_this(SCOUT_ADD, rd32(g_mem, SCOUT_MANAGER), 2, a);
    return 1;
}

void o_0080eb00(void);

RT_WRAP(0080eb00, finding_search_input)
{
    int16_t w = (int16_t)rt_arg(0);
    uint32_t id = w >= 0 ? widget_link(w) : 0;
    if (id == GROUP_VIEW_ID) {
        uint32_t session = node_slot(0);
        mine()->group_shown = (mine()->group_shown + 1) % 4;
        uint32_t filters = session + (uint32_t)rd8(g_mem, session) * 0x2b0u + 0x1fbu;
        call_this(SET_FILTERS, session, 1, &filters);
        rt_ret_cdecl(REBUILD);
        return;
    }
    if (id == SCOUT_PAGE_ID) {
        uint32_t d = display(), done[64];
        int n = (int16_t)rd16(g_mem, d + WIDGET_COUNT), seen = 0;
        int asked = 0;
        for (int i = 0; i < n && !rt_unwinding; i++) {
            if (widget_link((int16_t)i) != PROFILE_ID) continue;
            uint32_t staff = widget_data((int16_t)i);
            int again = 0;
            for (int k = 0; k < seen; k++) again |= done[k] == staff;
            if (again || seen >= 64) continue;
            done[seen++] = staff;
            asked += scout(staff);
        }
        mine()->asked = asked + 1;
        rt_ret_cdecl(REBUILD);
        return;
    }
    o_0080eb00();
}

/* ---- The club screen ---- */

void o_00482a40(void);
void o_00482d10(void);

/* The builder of the button of a club screen, cdecl (club, x, y). */
RT_WRAP(00482a40, finding_club_button)
{
    uint32_t club = rt_arg(0), m = manager();
    o_00482a40();
    if (rt_unwinding || !club || !has_scouts(m) || club == rd32(g_mem, m + 0x39)) return;
    uint32_t eax = cpu.eax;
    char t[32] = "Scout Squad";
    if (mine()->asked) snprintf(t, sizeof t, "Asked: %d", mine()->asked - 1);
    mine()->asked = 0;
    button(686, 42, 785, 64, t, SCOUT_SQUAD_ID, club);
    cpu.eax = eax;
}

RT_WRAP(00482d10, finding_club_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0 && widget_link(w) == SCOUT_SQUAD_ID) {
        uint32_t club = widget_data(w);
        int n = 0;
        for (uint32_t i = 0; club && i < 50 && !rt_unwinding; i++) n += scout(rd32(g_mem, club + 0xd7u + 4 * i));
        mine()->asked = n + 1;
        rt_ret_cdecl(REBUILD);
        return;
    }
    o_00482d10();
}

/* ---- Shortlist groups in the Action menu of a profile ---- */

void o_00870700(void);
void o_00888260(void);

RT_WRAP(00870700, finding_profile)
{
    uint32_t staff = node_slot(0);
    o_00870700();
    if (rt_unwinding || !staff || !rd32(g_mem, staff + 0x61) || !manager()) return;
    if (rd32(g_mem, staff) >= rd32(g_mem, STAFF_COUNT)) return;     /* a virtual player's id is not lasting */
    uint32_t d = display(), eax = cpu.eax;
    int n = (int16_t)rd16(g_mem, d + WIDGET_COUNT), popup = -1;
    for (int i = 0; i < n && popup < 0; i++) {
        uint32_t id = widget_link((int16_t)i);
        if (id == 0xa || id == 0xb || id == 0x29 || id == 0x2c)
            popup = (int16_t)rd16(g_mem, d + WIDGETS + 0x7au + (uint32_t)i * WIDGET_SIZE);
    }
    if (popup < 0) return;
    int now = group_of(rd32(g_mem, staff));
    static const char *const item[4] = {"Shortlist: no group", "Shortlist group A", "Shortlist group B",
                                        "Shortlist group C"};
    for (int g = 0; g < 4; g++) {
        if (g == now) continue;
        uint32_t a[18] = {2, 0, 0, 0, 0, 0, 0, 0x10, rd16(g_mem, POPUP_COLOUR), rd16(g_mem, TEXT_YELLOW), 1, 1,
                          rd16(g_mem, TEXT_TITLE), text(item[g]), 0, GROUP_SET_ID, (uint32_t)g, (uint32_t)popup};
        call_this(WIDGET_CREATE, d, 18, a);
    }
    cpu.eax = eax;
}

RT_WRAP(00888260, finding_profile_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0 && widget_link(w) == GROUP_SET_ID) {
        uint32_t staff = node_slot(0), m = manager();
        if (staff && m) {
            ScoutRating r = {rd32(g_mem, m) | GROUP_ROW, rd32(g_mem, staff), rd16(g_mem, GAME_DATE),
                             rd16(g_mem, GAME_DATE + 2), (uint8_t)(widget_data(w) & 3), 0};
            scout_rating_set(&r);
        }
        rt_ret_cdecl(REBUILD);
        return;
    }
    o_00888260();
}

/* Test switch RECOMP_TEST_SHORTLIST_GROUP (tests/smoke/shortlist_group_run.py): at the first human turn the runtime
 * prints the group of the first player of the staff table. With =set it first gives him group B, as the Action menu
 * does (finding_profile_input). Only the environment switches it on. */
void finding_group_test_turn(void)
{
    static int done;
    const char *v = getenv("RECOMP_TEST_SHORTLIST_GROUP");
    uint32_t m = manager();
    if (done || !v || !*v || !m) return;
    done = 1;
    uint32_t n = rd32(g_mem, STAFF_COUNT), table = rd32(g_mem, STAFF_TABLE), staff = 0;
    for (uint32_t i = 0; i < n && !staff; i++)
        if (rd32(g_mem, table + i * STAFF_SIZE + 0x61)) staff = table + i * STAFF_SIZE;
    if (!staff) return;
    if (!strcmp(v, "set")) {
        ScoutRating r = {rd32(g_mem, m) | GROUP_ROW, rd32(g_mem, staff), rd16(g_mem, GAME_DATE),
                         rd16(g_mem, GAME_DATE + 2), 2, 0};
        scout_rating_set(&r);
    }
    fprintf(stderr, "recomp: shortlist group test: staff %u has group %d\n", rd32(g_mem, staff),
            group_of(rd32(g_mem, staff)));
}

/* ---- News: players linked with your club (option hide_linked_news) ---- */

#define TYPE_LINKED 0xfbcu          /* "<player> linked with <club>", Media 0x754a30 and 0x755860 */

void o_00785d40(void);

/* News::deliver_to_manager, thiscall (item, manager, flag), ret 0xc. Slot n of an item is at +5 + 4n: slot 4 the
 * player's club, slot 15 the count of the linked clubs, slots 16 and on their ids. */
RT_WRAP(00785d40, finding_news)
{
    uint32_t item = rt_arg(0), m = rt_arg(1), club = m ? rd32(g_mem, m + 0x39) : 0;
    if (options_bool(OPT_HIDE_LINKED_NEWS) && item && club && rd32(g_mem, item) == TYPE_LINKED &&
        rd32(g_mem, item + 0x15) != rd32(g_mem, club)) {
        uint32_t n = rd32(g_mem, item + 0x41);
        for (uint32_t i = 0; i < n && i < 32; i++)
            if (rd32(g_mem, item + 0x45 + 4 * i) == rd32(g_mem, club)) {
                fprintf(stderr, "recomp: news: linked player story left out\n");
                rt_ret_stdcall(1, 3);
                return;
            }
    }
    o_00785d40();
}
