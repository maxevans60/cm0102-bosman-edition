/* Holiday until next match (#30): a left bar item that starts the original's holiday and ends it the
 * day before the next match of the player's club.
 *
 * The original holiday has no length: the "Go on holiday ?" screen has only settings, and the holiday
 * runs until the player clicks (Return from holiday). The runtime adds the item "Holiday until next
 * match" below Go on Holiday. A click shows the same confirm screen. Yes starts the holiday as usual,
 * through the setter 0x5fd2f0, and the runtime marks it. At each human turn of a marked holiday, the
 * runtime looks up the club's next unplayed fixture with the game's own search 0x5acbe0 (the one that
 * the squad screen's Next Match uses). When it is today or tomorrow, the runtime ends the holiday as
 * Return from holiday does: the setter with 0, then the saved team selection back when the setting "Use
 * current team selection when possible" is on (0x762612..0x76267b).
 * See docs/research/2026-10-15-holiday-next-match-inventory.md.
 *
 * Come back on a set date (RULE_HOLIDAY_RETURN_DATE, issue 211): with the rule option on, the "Go on holiday ?" box gets
 * a row "Come back on" with a date and the buttons No date, -7, -1, +1 and +7 days. The box is built by 0x6b2d80 and
 * takes its input in 0x6b3440 (the row's buttons are widgets of the runtime, answered in the wrap of the input, which
 * asks the box to build again, as the original's own rows do with -0xb). Yes starts the holiday as usual and keeps the
 * date. At each human turn of that holiday, on the date or at the evening turn before it, the holiday ends as a click
 * on Return from holiday ends it (holiday_end). A click on the holiday ends it at once as in the original, and the
 * date goes with it. Like the mark below, the date is runtime state: after a load the holiday goes on as in the
 * original.
 *
 * In a network game (hosting or joined) the row is not drawn and the date does nothing: a manager who left is on
 * holiday as Away, and that holiday must stay until he comes back.
 *
 * No club (issue 299, option holiday_job_offer): the item is "Holiday until a job offer". The holiday ends just
 * before the news of an offer is delivered (MANAGER_MANAGER::post_job_offer_to_human_news 0x6a4f80, its only caller
 * at 0x68fc68), so that the holiday does not answer it. The box greys every setting but Apply for manager position,
 * the only one that does something with no club.
 *
 * The job filters (rule options holiday_job_level and holiday_job_region): the holiday setting applies for every
 * vacant club through MANAGER_MANAGER::apply_for_job 0x69ca00 at 0x69c50b. A club outside the filter gets no
 * application.
 *
 * The mark is runtime state, not in the saved game: after a load the holiday goes on as in the original.
 * Days on holiday pass as on any holiday. The end changes nothing but the flag, as a click would. */
#include "win.h"
#include "rules.h"
#include "options.h"
#include "holiday_rules.h"

#include <stdio.h>
#include <string.h>

extern const uint32_t rt_site_holiday_item, rt_site_holiday_apply;

#define HUMANS 0xb63c98u            /* the human manager object: +0 records, 0xa6ef bytes each */
#define RECORD_SIZE 0xa6efu
#define ON_HOLIDAY 0x9a01u          /* record: the holiday flag */
#define SETTINGS 0x9b23u            /* record: the holiday settings, 3 = use current team selection */
#define STAFF_COUNT 0xae2364u       /* humans are the last 16 staff ids */
#define PLAYER_MANAGER 0xb74c26u    /* per player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au
#define SLICE 0xae2c88u             /* s8 slice of the day, 2 is the evening (0x5cdc39) */
#define GAME_DAY 0xae2c90u          /* s16 day of the year from 0, s16 year */
#define FIXTURES 0xae2a58u          /* the fixture store; +0x1130 s16 year, +0x112c next year block */
#define TACTICS 0xde1d08u
#define PLAYERS 0xae23bcu           /* player records, 0x6e bytes each, +0x39 club */
#define RESULT_PENDING 0xdd6be0u    /* confirm screens: code and button */
#define RESULT_BUTTON 0xdd6be4u

#define SET_HOLIDAY 0x5fd2f0u       /* thiscall HUMANS (value, manager or 0), ret 8 */
#define SAVED_SELECTION 0x5fed50u   /* thiscall HUMANS (manager): record + 0x9b28, 8 bytes per slot */
#define SELECTION_CLEAR 0x896fe0u   /* thiscall TACTICS (club, 0, 0, 0) */
#define SELECTION_SET 0x896a90u     /* thiscall TACTICS (club, slot, player, 0) */
#define FIXTURE_SEARCH 0x5acbe0u    /* thiscall FIXTURES, 9 args, returns the count; team flag 1 = first team */
#define LIST_FREE 0x68d040u         /* thiscall on the list: frees its nodes */
#define CONFIRM_PUSH 0x6b2d60u      /* pushes the "Go on holiday ?" screen */
#define MESSAGE_BOX 0x5e8290u       /* cdecl (title, text, 0) */
#define SIDE_BAR_DISPLAY 0xb74c4cu  /* per player slot: the display; widget ids at + 0xba966 + w * 0x18c */

#define DISPLAYS 0xb74c4cu          /* the Display of a player slot, 0x300 bytes apart */
#define WIDGETS 0xba95eu            /* Display + this: widget 0; 0x18c bytes each; +8 the id, +0x48 the data */
#define WIDGET_SIZE 0x18cu
#define SCREENS 0xb74450u           /* the screen stack S */
#define AREA_CREATE 0x55fba0u       /* thiscall on a Display, 11 args */
#define CELL_BUTTON 0x8040a0u       /* thiscall on S, 11 args */
#define CELL_LABEL 0x804100u        /* thiscall on S, 9 args */
#define COLOUR 0x5e4800u            /* cdecl (0, green, 0, 0): an RGB565 colour */
#define TEXT_YELLOW 0xaebdecu       /* u16 colours of the Game Settings box */
#define TEXT_LIGHT 0xae3154u
#define RETURN_ID 0x7d3du           /* the buttons of the date row. The original uses no such id. The runtime's other screens use
                                     * 0x7d3a to 0x7d3c (options_screen.c) and 0x7d3d (database.c): none is on this box */
#define REBUILD 0xfffffff5u         /* -0xb: build the box again */
#define HOLIDAY_ID 0x3ef            /* Go on Holiday */
#define NEXT_MATCH_ID 0x4b7         /* the new item; the original uses no such id */
#define SEARCH_DAYS 60
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u
#define COMP_REPUTATION 0x69u       /* s16, 0 to 20 (club_comp.dat) */
#define NATION_REGION 0x76u         /* 1 to 14, the groups of the scout drop-down (get_region_name 0x616f20) */
#define SETTING_ROW_ID 3            /* the lines of "Go on holiday ?" (0x6b3440) */
#define APPLY_LINE 4                /* the fifth line: Apply for manager position (setting 1) */
enum { UNTIL_MATCH = 1, UNTIL_OFFER };

static uint32_t item_args[18];
static uint32_t item_display;
static int pending;                 /* the confirm of the new item is open */
static int marked[16];              /* UNTIL_MATCH or UNTIL_OFFER: how this human's holiday ends by itself */
static int box_line = -1;           /* the setting line that the box builds next, when its lines are greyed */
static int return_pick[16];         /* the date chosen on the open box (0: none) */
static int return_day[16];          /* the serial day on which the holiday of this human ends (0: none), RULE_HOLIDAY_RETURN_DATE */

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t current_manager(void)
{
    return rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

/* The index 0..15 of a human manager, or -1. */
static int human_slot(uint32_t manager)
{
    if (!manager) manager = current_manager();
    if (!manager) return -1;
    int slot = (int)rd32(g_mem, manager) - (int)rd32(g_mem, STAFF_COUNT) + 16;
    return slot >= 0 && slot < 16 ? slot : -1;
}

static uint32_t record(int slot) { return rd32(g_mem, rd32(g_mem, HUMANS)) + (uint32_t)slot * RECORD_SIZE; }

static int days_in(int year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0 ? 366 : 365; }

/* Days from 1.1.2000 to day (from 0) of year. */
static int serial(int day, int year)
{
    int n = day;
    for (int y = 2000; y < year; y++) n += days_in(y);
    return n;
}

/* The next unplayed fixture of the club from today on, as a serial day, or -1. The search ends at the
 * last year the fixture store holds, so it never makes a new year block (0x5abf10). */
static int next_fixture(uint32_t club)
{
    int day = (int16_t)rd16(g_mem, GAME_DAY), year = (int16_t)rd16(g_mem, GAME_DAY + 2);
    int end_day = day + SEARCH_DAYS, end_year = year;
    while (end_day >= days_in(end_year)) end_day -= days_in(end_year++);
    int last = -1;
    uint32_t store = rd32(g_mem, FIXTURES);
    for (uint32_t b = store, n = 0; b && n < 100; b = rd32(g_mem, b + 0x112c), n++)
        if ((int16_t)rd16(g_mem, b + 0x1130) > last) last = (int16_t)rd16(g_mem, b + 0x1130);
    if (last < year) return -1;
    if (end_year > last) { end_year = last; end_day = days_in(last) - 1; }
    uint32_t list = rt_alloc_zero(16);
    uint32_t args[9] = {(uint32_t)day, (uint32_t)year, (uint32_t)end_day, (uint32_t)end_year, rd32(g_mem, club),
                        list, 0xffffffffu, 0xfffffffeu, 1};
    call_this(FIXTURE_SEARCH, store, 9, args);
    int found = -1;
    for (uint32_t node = rd32(g_mem, list + 2), n = 0; node && n < 1000; node = rd32(g_mem, node + 6), n++) {
        uint32_t f = rd32(g_mem, node);
        if (f && (int8_t)g_mem[f + 0x43] == -1) {
            found = serial((int16_t)rd16(g_mem, f + 0x2a), (int16_t)rd16(g_mem, f + 0x28));
            break;
        }
    }
    call_this(LIST_FREE, list, 0, NULL);
    rt_free(list);
    return found;
}

static uint32_t club_of(uint32_t manager)
{
    uint32_t club = rd32(g_mem, manager + 0x39);
    return club ? club : rd32(g_mem, manager + 0x24);
}

/* 1 when the item and the box are those of a manager with no club. */
static int jobless(uint32_t manager)
{
    return manager && options_bool(OPT_HOLIDAY_JOB_OFFER) && !club_of(manager);
}

/* The Go on Holiday item: keep its arguments, before the wrap scales them. */
int holiday_widget_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_holiday_item) return 0;
    for (int i = 0; i < 18; i++) item_args[i] = rt_arg(i);
    item_display = cpu.ecx;
    return 1;
}

/* After Go on Holiday: the same item below it, with the new text and id. Greyed when it is greyed. */
void holiday_widget_after(void)
{
    static uint32_t match_text, offer_text;
    if (!match_text) match_text = rt_alloc_str("Holiday until next match");
    uint32_t text = match_text;
    if (jobless(current_manager())) {       /* allocated only here: with the option off the heap stays as before */
        if (!offer_text) offer_text = rt_alloc_str("Holiday until a job offer");
        text = offer_text;
    }
    uint32_t args[18];
    memcpy(args, item_args, sizeof args);
    args[13] = text;
    if (args[15] == HOLIDAY_ID) args[15] = NEXT_MATCH_ID;
    uint32_t eax = cpu.eax;
    call_this(0x55f990u, item_display, 18, args);
    cpu.eax = eax;
}

static void message(const char *text)
{
    Cpu saved = cpu;
    uint32_t args[3] = {rt_alloc_str("Holiday until next match"), rt_alloc_str(text), 0};
    rt_callback(MESSAGE_BOX, 3, args);
    cpu = saved;
    rt_free(args[0]);
    rt_free(args[1]);
}

void o_007615d0(void);
void o_005fd2f0(void);

/* The side bar input, cdecl (s16 widget). */
RT_WRAP(007615d0, side_bar_input)
{
    if (rd32(g_mem, RESULT_PENDING) == 8 && rd32(g_mem, RESULT_BUTTON) == 1) {   /* No */
        pending = 0;
        int hs = human_slot(0);
        if (hs >= 0) return_pick[hs] = 0;
    }
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0 && w < 1200) {
        uint32_t display = rd32(g_mem, SIDE_BAR_DISPLAY + (uint32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
        int id = (int16_t)rd16(g_mem, display + 0xba966u + (uint32_t)w * 0x18cu);
        if (id == HOLIDAY_ID) { pending = 0; int hs = human_slot(0); if (hs >= 0) return_pick[hs] = 0; }
        if (id == NEXT_MATCH_ID) {
            int hs = human_slot(0);
            if (hs >= 0) return_pick[hs] = 0;
            uint32_t manager = current_manager();
            uint32_t club = manager ? club_of(manager) : 0;
            if (!jobless(manager) && (!club || next_fixture(club) < 0)) {
                message("Your club has no match in the next 60 days.");
            } else {
                pending = jobless(manager) ? UNTIL_OFFER : UNTIL_MATCH;
                Cpu saved = cpu;
                rt_callback(CONFIRM_PUSH, 0, NULL);
                cpu = saved;
            }
            rt_ret_cdecl((uint32_t)-4);
            return;
        }
    }
    o_007615d0();
}

/* The holiday setter, thiscall (value, manager or 0). */
RT_WRAP(005fd2f0, holiday_set)
{
    uint32_t value = rt_arg(0);
    int slot = human_slot(rt_arg(1));
    o_005fd2f0();
    if (slot < 0) return;
    if (value && return_pick[slot]) {
        if (rule_on(RULE_HOLIDAY_RETURN_DATE)) {
            return_day[slot] = return_pick[slot];
            fprintf(stderr, "recomp: holiday with a return date for human %d (day %d)\n", slot, return_day[slot]);
        }
        return_pick[slot] = 0;
    }
    if (value && pending) {
        marked[slot] = pending;
        fprintf(stderr, "recomp: holiday until %s for human %d\n", pending == UNTIL_OFFER ? "a job offer" : "next match",
                slot);
        pending = 0;
    } else if (!value) marked[slot] = 0;
    if (!value) return_day[slot] = 0;
}


/* ---- The date row of "Go on holiday ?" ---- */

static uint32_t ui_scratch;

static uint32_t ui_text(const char *s)
{
    if (!ui_scratch) ui_scratch = rt_alloc_zero(0x240);
    win_put_str(ui_scratch, s, 0x200);
    return ui_scratch;
}

static uint32_t ui_call(uint32_t self, uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

/* The date of a serial day (days from 1.1.2000) as "d.m.yy", as the game shows it. */
static void date_text(int ser, char *out, size_t room)
{
    static const int month[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int year = 2000;
    while (ser >= days_in(year)) ser -= days_in(year++);
    int m = 0;
    for (; m < 11; m++) {
        int len = month[m] + (m == 1 && days_in(year) == 366);
        if (ser < len) break;
        ser -= len;
    }
    snprintf(out, room, "%d.%d.%02d", ser + 1, m + 1, year % 100);
}

static const int steps[5] = {0, -7, -1, 1, 7};
static const char *const step_text[5] = {"No date", "-7", "-1", "+1", "+7"};

void o_006b2d80(void);

/* The build of "Go on holiday ?": the original's build, then the date row under the settings. */
RT_WRAP(006b2d80, holiday_box_build)
{
    box_line = jobless(current_manager()) ? 0 : -1;
    o_006b2d80();
    box_line = -1;
    if (!rule_on(RULE_HOLIDAY_RETURN_DATE) || net_session_hosting() || net_session_joined()) return;
    int slot = human_slot(0);
    if (slot < 0) return;
    Cpu saved = cpu;
    uint32_t display = rd32(g_mem, DISPLAYS + (uint32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
    static const uint8_t weights[7] = {26, 18, 11, 9, 9, 9, 9};
    if (!ui_scratch) ui_scratch = rt_alloc_zero(0x240);
    memcpy(g_mem + ui_scratch + 0x200, weights, sizeof weights);
    uint32_t a[11] = {150, 482, 700, 506, 7, ui_scratch + 0x200, 1, 0, 1, 0, 0xffffffffu};
    int area = (int16_t)ui_call(display, AREA_CREATE, 11, a);
    uint32_t cg[4] = {0, 0xc0, 0, 0};
    uint32_t green = rt_callback(COLOUR, 4, cg) & 0xffff;
    uint32_t light = rd16(g_mem, TEXT_LIGHT), yellow = rd16(g_mem, TEXT_YELLOW);
    char date[24];
    if (return_pick[slot]) date_text(return_pick[slot], date, sizeof date);
    else snprintf(date, sizeof date, "None");
    uint32_t l1[9] = {(uint32_t)area, 0, 0, 1, 0, 1, 3, light, ui_text("Come back on")};
    ui_call(SCREENS, CELL_LABEL, 9, l1);
    uint32_t l2[9] = {(uint32_t)area, 1, 0, 0x221, yellow, 0xc, 2, yellow, ui_text(date)};
    ui_call(SCREENS, CELL_LABEL, 9, l2);
    for (int i = 0; i < 5; i++) {
        uint32_t b[11] = {(uint32_t)area, (uint32_t)(i + 2), 0, 1, 0, 0xc, 2, green, ui_text(step_text[i]), RETURN_ID,
                          (uint32_t)i};
        ui_call(SCREENS, CELL_BUTTON, 11, b);
    }
    cpu = saved;
}

void o_006b3440(void);

/* The input of "Go on holiday ?", cdecl (s16 widget): a button of the date row changes the date and builds the box
 * again. */
RT_WRAP(006b3440, holiday_box_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0 && w < 1200 && jobless(current_manager())) {     /* a greyed line takes no click */
        uint32_t display = rd32(g_mem, DISPLAYS + (uint32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
        uint32_t at = display + WIDGETS + (uint32_t)w * WIDGET_SIZE;
        if ((int16_t)rd16(g_mem, at + 8) == SETTING_ROW_ID && rd32(g_mem, at + 0x48) != APPLY_LINE) {
            rt_ret_cdecl(REBUILD);
            return;
        }
    }
    if (w >= 0 && w < 1200 && rule_on(RULE_HOLIDAY_RETURN_DATE) && !net_session_hosting() && !net_session_joined()) {
        uint32_t display = rd32(g_mem, DISPLAYS + (uint32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
        uint32_t at = display + WIDGETS + (uint32_t)w * WIDGET_SIZE;
        int slot = human_slot(0);
        if (slot >= 0 && (int16_t)rd16(g_mem, at + 8) == (int16_t)RETURN_ID) {
            int today = serial((int16_t)rd16(g_mem, GAME_DAY), (int16_t)rd16(g_mem, GAME_DAY + 2));
            uint32_t k = rd32(g_mem, at + 0x48) % 5u;
            if (k == 0) return_pick[slot] = 0;
            else {
                int day = (return_pick[slot] ? return_pick[slot] : today) + steps[k];
                int first = today + 1 + ((int8_t)g_mem[SLICE] == 2);   /* from the evening, the holiday must cover a day */
                return_pick[slot] = day < first ? first : day;
            }
            rt_ret_cdecl(REBUILD);
            return;
        }
    }
    o_006b3440();
}

/* The end of a holiday as Return from holiday ends it: the setter with 0, then the saved team selection back when
 * the setting "Use current team selection when possible" is on (0x762612..0x76267b). */
void holiday_end(uint32_t manager)
{
    int slot = human_slot(manager);
    if (slot < 0) return;
    uint32_t rec = record(slot);
    uint32_t humans = rd32(g_mem, HUMANS);
    uint32_t off[2] = {0, manager};
    call_this(SET_HOLIDAY, humans, 2, off);                 /* clears marked[slot] and return_day[slot] */
    uint32_t team = rd32(g_mem, manager + 0x39);
    if (!team || !g_mem[rec + SETTINGS + 3]) return;
    uint32_t a1[1] = {manager};
    uint32_t saved = call_this(SAVED_SELECTION, humans, 1, a1);
    uint32_t tactics = rd32(g_mem, TACTICS);
    uint32_t clear[4] = {team, 0, 0, 0};
    call_this(SELECTION_CLEAR, tactics, 4, clear);
    for (uint32_t s = 0; s < 16; s++) {
        int32_t index = (int32_t)rd32(g_mem, saved + s * 8);
        if (index <= -1) continue;
        uint32_t player = rd32(g_mem, PLAYERS) + (uint32_t)index * 0x6eu;
        if (rd32(g_mem, player + 0x39) != team) continue;
        uint32_t set[4] = {team, s, player, 0};
        call_this(SELECTION_SET, tactics, 4, set);
    }
}

void holiday_next_turn(void)
{
    uint32_t manager = current_manager();
    int slot = human_slot(manager);
    if (slot < 0) return;
    uint32_t rec = record(slot);
    if (!rd32(g_mem, rec + ON_HOLIDAY)) { marked[slot] = 0; return_day[slot] = 0; return; }
    int today = serial((int16_t)rd16(g_mem, GAME_DAY), (int16_t)rd16(g_mem, GAME_DAY + 2));
    /* A set return date: back on that day. The evening turn of the day before already counts, so that nothing of
     * the day is played by the assistant (the date moves after the evening turn, 0x5cdc39). */
    if (return_day[slot] && rule_on(RULE_HOLIDAY_RETURN_DATE) && !net_session_hosting() && !net_session_joined()) {   /* an Away manager stays on holiday */
        int evening = (int8_t)g_mem[SLICE] == 2;
        if (today >= return_day[slot] || (evening && today + 1 >= return_day[slot])) {
            fprintf(stderr, "recomp: holiday ends on the return date (human %d, today %d, date %d)\n", slot,
                    today, return_day[slot]);
            holiday_end(manager);
            return;
        }
    }
    if (!marked[slot]) return;
    uint32_t club = club_of(manager);
    if (marked[slot] == UNTIL_OFFER) {      /* a club without an offer, such as a network appointment */
        if (club) holiday_end(manager);
        return;
    }
    int next = club ? next_fixture(club) : -1;
    if (next < 0 || next > today + 1) return;
    holiday_end(manager);
    fprintf(stderr, "recomp: holiday ends before the next match (human %d, today %d, match %d)\n", slot, today, next);
}

/* The text of a setting line of the box, thiscall on a Display (area, x, width, text, font, colour). */
void holiday_box_text_before(void)
{
    if (box_line < 0) return;
    if (box_line++ == APPLY_LINE) return;
    Cpu saved = cpu;
    uint32_t c[4] = {0x48, 0x48, 0x48, 0};     /* darker than a setting that is off */
    uint32_t grey = rt_callback(COLOUR, 4, c) & 0xffff;
    cpu = saved;
    wr32(g_mem, cpu.esp + 4 + 5 * 4, grey);
}

/* MANAGER_MANAGER::post_job_offer_to_human_news, thiscall (club, manager): the offer of a job. */
void o_006a4f80(void);
RT_WRAP(006a4f80, job_offer_to_human)
{
    uint32_t manager = rt_arg(1);
    int slot = manager ? human_slot(manager) : -1;
    if (slot >= 0 && marked[slot] == UNTIL_OFFER && rd32(g_mem, record(slot) + ON_HOLIDAY)) {
        Cpu saved = cpu;
        holiday_end(manager);
        cpu = saved;
        fprintf(stderr, "recomp: holiday ends on a job offer (human %d)\n", slot);
    }
    o_006a4f80();
}

static int region_wanted(int word, int region)
{
    /* The words of holiday_job_region after off, as region numbers; 0 is all of Europe. */
    static const int8_t regions[14] = {14, 5, 13, 6, 11, 0, 12, 9, 4, 1, 8, 7, 2, 10};
    if (word < 1 || word > 14) return 1;
    int want = regions[word - 1];
    if (want) return region == want;
    return region == 5 || region == 6 || region == 11 || region == 13 || region == 14;
}

/* MANAGER_MANAGER::apply_for_job, thiscall (club, manager). */
void o_0069ca00(void);
RT_WRAP(0069ca00, apply_for_job)
{
    int level = rule_value(RULE_HOLIDAY_JOB_LEVEL), where = rule_value(RULE_HOLIDAY_JOB_REGION);
    if ((level || where) && rd32(g_mem, cpu.esp) == rt_site_holiday_apply) {
        uint32_t club = rt_arg(0), division = rd32(g_mem, club + CLUB_DIVISION), nation = rd32(g_mem, club + CLUB_NATION);
        int reputation = division ? (int16_t)rd16(g_mem, division + COMP_REPUTATION) : 0;
        int region = nation ? g_mem[nation + NATION_REGION] : 0;
        static const int least[4] = {0, 8, 12, 16};
        int take = reputation >= least[level & 3] && region_wanted(where, region);
        static int logged;
        if (logged < 40) {
            logged++;
            fprintf(stderr, "recomp: holiday application %s: league reputation %d, region %d\n",
                    take ? "sent" : "left out", reputation, region);
        }
        if (!take) {
            rt_ret_stdcall(0, 2);
            return;
        }
    }
    o_0069ca00();
}
