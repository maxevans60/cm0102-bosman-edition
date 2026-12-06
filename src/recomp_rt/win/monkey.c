/* The monkey manager (speed track H5): test runs only. Without RECOMP_MONKEY every function here returns at once and
 * changes nothing.
 *
 * RECOMP_MONKEY_ONLY=<kind>,...: only these kinds of action. RECOMP_MONKEY_DEBUG=1: each click and detail at once.
 *
 * RECOMP_MONKEY=<seed>: at the first human turn of each game day (testrun.c, before the original turn 0x5cde40) the
 * human manager does RECOMP_MONKEY_ACTIONS (default 3) random actions through the game's own screens. He is on
 * holiday only for the turn itself, so the days still pass with no input, and off holiday between turns, so the
 * news of each day waits for his answer (monkey_turn_end, holiday_on). The choices come from the seed alone
 * (monkey_pick.c), and the game runs with the fixed clock and its own seed, so the same seed gives the same actions:
 * a box replays. Each action writes one line "recomp: monkey: <n> <date> <action> <detail> -> <result>".
 *
 * How an action drives a screen. At the human turn the screen stack is empty: the screen loop
 * ScreenManager::monitor 0x7fc7e0 empties it when it ends (0x7fd5eb.., docs/research/2026-10-13-screen-stack-
 * inventory.md section 3). The monkey opens a screen with the function a click on a name or menu item calls (the
 * open pushes a node, ScreenManager::open_screen 0x7fe600), builds it as one pass of the loop does
 * (screen_sweep_build_now, screen_sweep.c), and clicks a widget as the loop does: the node's input function (node
 * +8) with the widget index (0x7fcd46). A button found by its id is clicked by its widget; an id with no widget is
 * passed in the command word 0xdd6bde with the index -1, as the game's own code does (0x5133c0). The loop acts on
 * the result of the input (pop, back, rebuild); the monkey does not: a result below 0 ends the action, and after
 * the last action the monkey empties the stack as the loop's end does (exit of each node from the first, leave of
 * the current one, the display reset 0x55f7c0(1), current and rebuild 0, ScreenManager::free_all_screens 0x7fef10).
 * Random clicks take only ids 1 to 999: the menu and side bar ids are 1000 and up (Go on Holiday 0x3ef, Search
 * 0x3eb), and the inputs pass those on to menubar_handle_command 0x7615d0.
 *
 * The kinds of action (weights in the table below):
 *   squad, finances  0x4542f0 open_manager_club_screen (manager, 0, 0, view 0 or 1, 0)
 *   player           0x8702a0 staff_screens_open_staff_profile (player, 1, 1, 0, 0), any player of another club
 *   club             0x453d60 open_club_squad_screen (club, 0, 0, 0, 0), any club
 *   news             0x788010 news_screens_open_news_screen (manager, 0)
 *   tactics          0x899a50 tactics_screen_open (club, 0, 0, 0, -1, 0) when human_manager_current_controls_club
 *                    0x600c90 (club, 0, 1) says so
 *   training         0x8b5930 training_screens_open (club)
 *   jobs             0x6b0a10 open_job_information_screen ()
 *   bid, list and contract go through the player's profile 0x8702a0 and its buttons (act, case A_BID), then:
 *   bid              0x8e9350 transfer_screens_open_bid_screen_for_player (player, 0); its build 0x8e9760 makes the
 *                    draft offer; id 1 (Make Offer) pushes the confirm 0x8ef240/0x8ef9f0 with code 1, and its id 3
 *                    (Yes) calls TRANSFER_MANAGER 0x8be300 (offer, 0) (transfer_screens_handle_bid_screen_action
 *                    0x8ec420, transfer_screens_handle_bid_confirm_action 0x8ef9f0)
 *   answer           the news screen, then a click on a Respond button (id 3) of an item: the news input 0x7892b0
 *                    calls the handler that the widget holds (+0x48) with (manager, item id), for example the bid
 *                    handlers 0x8f1730 and 0x8f1830 that open the bid screen 0x8e9550. On the bid screen the monkey
 *                    clicks one of ids 1, 2, 0x1d, 0x23 and then Yes (3) on the confirm
 *   list             0x8f8120 transfer_screens_open_transfer_list_dialog (own player, 0 transfer or 1 loan), then
 *                    id 2 (Yes) of its input 0x8f8450
 *   contract         0x4dd0f0 contract_screens_offer_contract_to_staff (own player, 0, 1, 0), as the profile
 *                    screen calls it, then random clicks on the role screen 0x4ddf20 and the screens after it
 *   apply            the club screen 0x453d60 and its Apply for Job button (0x65, or the Scout Club or Invite Club
 *                    button that 0x482a40 shows in its place, then 1 or 2 random clicks), which opens
 *                    0x6b19d0 open_apply_for_job_screen (club), then id 2 of its input 0x6b1c30, which calls
 *                    MANAGER_MANAGER 0x69ca00 (club, manager). Only for a club with no manager
 *                    (database_get_club_manager 0x53ca90 is 0) that club_can_be_managed 0x544820 allows, as the
 *                    club screen's Apply button (0x482a40)
 *   swap             Tactics::swap_selection_slots 0x8973e0, thiscall [0xde1d08] (club, slot, slot, 0), two of the
 *                    first 16 slots of the first team
 *   train            TRAINING_MANAGER::set_player_schedule 0x8b2250, thiscall [0xde1f44] (own player, slot 0 to
 *                    9), as TRAINING_EDIT_SESSION::apply_changes 0x8b0b40 does
 *   menu             a side bar item from MENU_IDS, clicked on the inbox (the command word and the news input, which
 *                    passes it to menubar_handle_command 0x7615d0), then 1 to 4 random clicks
 *   history          0x469e70 open_club_history_screen (any club, 0, 0 or 1)
 *   meetings         0x46e6b0 open_past_meetings_screen (own club, any other club, 0)
 *   comp             0x498780 comp_screens_open_history_screen (a competition record with an object, 0), then 1 to
 *                    4 random clicks (the competition's own screens are a click away)
 * The screen visits also make 0 to 2 random clicks (history and meetings 1 to 3).
 *
 * Holiday: HUMAN_MANAGER::set_on_holiday 0x5fd2f0, thiscall [0xb63c98] (value, manager) takes it off. The way back
 * on writes what the setter writes but skips its News::auto_respond_all 0x7874b0 (holiday_on). */
#include "win.h"
#include "monkey_pick.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_DATE 0xae2c90u
#define HUMANS 0xb63c98u            /* the human manager object: +0 records of 0xa6ef bytes */
#define HUMAN_RECORD 0xa6efu
#define ON_HOLIDAY 0x9a01u
#define STAFF_COUNT 0xae2364u       /* the 16 humans are the last staff rows */
#define STAFF_TABLE 0xae23bcu       /* 0x6e bytes a row */
#define STAFF_SIZE 0x6eu
#define CLUBS 0xae23b4u             /* 0x245 bytes a club */
#define CLUB_SIZE 0x245u
#define CLUB_COUNT 0xae235cu
#define PLAYER_MANAGER 0xb74c26u    /* per player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au
#define TACTICS 0xde1d08u
#define TRAINING 0xde1f44u
#define SCREENS 0x00b74450u
#define COMMAND 0x00dd6bdeu         /* s16: the id an input takes when no widget is clicked */

#define CHANNEL 0x382au
#define REC_FIRST 0x7dau
#define REC_NODE 0x7e2u
#define REC_REBUILD 0x7eau
#define REC_DISPLAY 0x7fcu
#define NODE_LEAVE 4u
#define NODE_INPUT 8u
#define NODE_EXIT 0xcu
#define NODE_NEXT 0x1f8u
#define WIDGETS_USED 0x12e9a0u      /* Display: s16 widget slots in use */
#define WIDGET_ID 0xba966u          /* Display + this + w * 0x18c */
#define WIDGET_DATA 0xba9a6u
#define WIDGET_SIZE 0x18cu
#define MAX_WIDGETS 1200

#define OPEN_MANAGER_CLUB 0x004542f0u
#define OPEN_CLUB 0x00453d60u
#define OPEN_PROFILE 0x008702a0u
#define OPEN_NEWS 0x00788010u
#define OPEN_TACTICS 0x00899a50u
#define GET_CONTRACT 0x004cf5a0u    /* CONTRACT_MANAGER::get_contract, thiscall [0xae1050] (staff); +4 the club id */
#define CONTRACTS 0xae1050u
#define CONTROLS_CLUB 0x00600c90u
#define OPEN_TRAINING 0x008b5930u
#define OPEN_JOBS 0x006b0a10u
#define OPEN_BID 0x008e9350u
#define OPEN_LIST 0x008f8120u
#define OPEN_CONTRACT 0x004dd0f0u
#define CLUB_MANAGER 0x0053ca90u
#define CLUB_CAN_MANAGE 0x00544820u
#define SWAP_SLOTS 0x008973e0u
#define SET_SCHEDULE 0x008b2250u
#define SET_HOLIDAY 0x005fd2f0u
#define OPEN_CLUB_HISTORY 0x00469e70u   /* open_club_history_screen (club, restore 0, players tab 0 or 1) */
#define OPEN_MEETINGS 0x0046e6b0u   /* open_past_meetings_screen (club, opposition, reserves 0): both nonzero */
#define OPEN_COMP_HISTORY 0x00498780u   /* comp_screens_open_history_screen (record, 0): record +0 is the id of
                                         * g_comp_object_table [0xadadfc] */
#define COMP_RECORDS 0xae23d0u          /* records of 0x6b bytes, [0xae2378] of them (fullplay.c) */
#define COMP_RECORD_SIZE 0x6bu
#define COMP_RECORD_COUNT 0xae2378u
#define COMP_OBJECTS 0xadadfcu
#define MATCH_DAY_FLAG 0x00b67a50u     /* nonzero on a match day (0x5fd3cb) */
#define INTEREST_REFRESH 0x006b5040u  /* MATCH_DAY::refresh_human_interest_flags, cdecl () */
#define DISPLAY_RESET 0x0055f7c0u
#define FREE_ALL 0x007fef10u

#define BID_INPUT 0x008ec420u
#define BID_CONFIRM 0x008ef9f0u
#define LIST_INPUT 0x008f8450u
#define APPLY_INPUT 0x006b1c30u
#define CHANGED_INPUT 0x008f2800u   /* transfer_screens_handle_offer_changed_action: 3 is Ok (-10) */
#define BACK_INPUT 0x008f16c0u      /* transfer_screens_handle_back_dialog_action: 1 is Ok (-9) */

enum { A_SQUAD, A_FINANCES, A_PLAYER, A_CLUB, A_NEWS, A_TACTICS, A_TRAINING, A_JOBS, A_BID, A_ANSWER, A_LIST,
       A_CONTRACT, A_APPLY, A_SWAP, A_TRAIN, A_MENU, A_HISTORY, A_MEETINGS, A_COMP, A_KINDS };
static const char *const NAMES[A_KINDS] = {"squad", "finances", "player", "club", "news", "tactics", "training",
                                           "jobs", "bid", "answer", "list", "contract", "apply", "swap", "train",
                                           "menu", "history", "meetings", "comp"};
static int WEIGHTS[A_KINDS] = {6, 3, 8, 6, 6, 4, 3, 2, 8, 10, 3, 4, 2, 6, 4, 14, 3, 2, 4};

/* The side bar and menu items of the menu kind: ids that menubar_handle_command 0x7615d0 turns into a screen open
 * and the result -4 (rebuild). The news input passes an id of 1000 and up to it (the command word, as a click on
 * the side bar). Left out: the items that open a confirm box at once (0x425 resign, 0x433 national resign, 0x3f0
 * back from holiday), holiday 0x3ef, retire 0x3f2, save, load, exit and the network items, and latest scores 0x418,
 * which reads the match day object [0xb67a50]. An item is clicked by its widget when the screen shows one (press). */
static const int MENU_IDS[] = {
    0x3e9,  /* news 0x788010 */
    0x3eb,  /* player search 0x808540 (-1) */
    0x3ec,  /* the manager's own profile 0x8702a0 (manager, 5, 1, 0, 0) */
    0x3f3,  /* FIFA rankings 0x49c0b0 */
    0x40c,  /* UEFA coefficients 0x49c700 */
    0x3f4, 0x3f5, 0x3f6, 0x3f7, 0x3f8, 0x3f9,   /* open_choose_friendly_teams_screen 0x5a0650 tabs 1 to 6 */
    0x3fa,  /* the Search For screen 0x5a2c30 (0) */
    0x414,  /* send message 0x7897f0 (0, 0) */
    0x415,  /* transfers 0x8f4fa0 */
    0x41e,  /* job information 0x6b0a10 */
    0x41f,  /* board confidence 0x6b2080 (club of the manager +0x39): only with a club */
    0x420,  /* board confidence of the national team (manager +0x24): only with one */
    0x429,  /* written history 0x5f2b80 (1) */
    0x42e,  /* manager stats 0x6ae1a0 */
    0x434,  /* compare players 0x870650 or 0x88c440 */
};
#define MENU_COUNT ((int)(sizeof MENU_IDS / sizeof MENU_IDS[0]))

static int debug, on = -1, per_day = 3, last_day = -1, count;
static uint64_t rng;
static char line[512];

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t record(void)
{
    int ch = (int16_t)rd16(g_mem, SCREENS + CHANNEL);
    return SCREENS + 0x300u * (uint32_t)(ch < 0 || ch > 15 ? 0 : ch);     /* + REC_*: the fields of its record */
}

static uint32_t node_now(void) { return rd32(g_mem, record() + REC_NODE); }
static uint32_t display(void) { return rd32(g_mem, record() + REC_DISPLAY); }

static uint32_t input_now(void)
{
    uint32_t n = node_now();
    return readable(n) ? rd32(g_mem, n + NODE_INPUT) : 0;
}

static int widget_count(void)
{
    uint32_t d = display();
    if (!readable(d)) return 0;
    int n = (int16_t)rd16(g_mem, d + WIDGETS_USED);
    return n < 0 ? 0 : n > MAX_WIDGETS ? MAX_WIDGETS : n;
}

static int widget_id(int w) { return (int16_t)rd16(g_mem, display() + WIDGET_ID + WIDGET_SIZE * (uint32_t)w); }

static uint32_t widget_data(int w) { return rd32(g_mem, display() + WIDGET_DATA + WIDGET_SIZE * (uint32_t)w); }

static void add(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void add(const char *fmt, ...)
{
    size_t n = strlen(line);
    if (n >= sizeof line - 1) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line + n, sizeof line - n, fmt, ap);
    va_end(ap);
    if (debug) fprintf(stderr, "recomp: monkey debug: %d +%s\n", count + 1, line + n);
}

/* Builds the current screen; 0 when there is none or the build unwound. */
static int build(void)
{
    if (!readable(node_now())) return 0;
    screen_sweep_build_now();
    return !rt_unwinding;
}

#define REC_LAST 0x7deu
#define REC_FLAGGED 0x7e6u          /* s16: nodes with the flag */
#define REC_COUNT 0x7e8u            /* s16: nodes */
#define NODE_FLAG 0x10u
#define NODE_SLOTS 0x14u            /* 60 slots {value, owned} */
#define NODE_PREV 0x1f4u
#define AFTER_POP 0x3834u           /* S + this: 1 while the loop calls an input with -1 after a pop */
#define FREE 0x00944c94u            /* the C runtime free, cdecl */

static void leave_now(void)
{
    uint32_t n = node_now(), leave = readable(n) ? rd32(g_mem, n + NODE_LEAVE) : 0;
    if (readable(leave)) call(leave, 0, NULL);
}

/* Frees a node as the loop does: its owned slot values, then the node; the node count goes down. */
static void free_node(uint32_t rec, uint32_t n)
{
    for (uint32_t i = 0; i < 60 && !rt_unwinding; i++) {
        uint32_t v = rd32(g_mem, n + NODE_SLOTS + 8 * i);
        if (v && rd32(g_mem, n + NODE_SLOTS + 8 * i + 4)) { uint32_t a[1] = {v}; call(FREE, 1, a); }
    }
    uint32_t a[1] = {n};
    call(FREE, 1, a);
    wr16(g_mem, rec + REC_COUNT, (uint16_t)((int16_t)rd16(g_mem, rec + REC_COUNT) - 1));
}

static void flagged_less(uint32_t rec, int value_zero)
{
    wr16(g_mem, rec + REC_FLAGGED, value_zero ? 0 : (uint16_t)((int16_t)rd16(g_mem, rec + REC_FLAGGED) - 1));
}

/* After a pop the loop calls the input of the new current node with -1, S+0x3834 set (0x7fd124, 0x7fd0a8..). */
static int input_after_pop(void)
{
    uint32_t input = input_now();
    if (!readable(input)) return -5;
    wr32(g_mem, SCREENS + AFTER_POP, 1);
    uint32_t a[1] = {0xffffffffu};
    int r = (int)call(input, 1, a);
    wr32(g_mem, SCREENS + AFTER_POP, 0);
    return r;
}

/* Pop, result -9 of an input (ScreenManager::monitor 0x7fc7e0 at 0x7fce46..0x7fcfa4): leave(), then free nodes
 * from the last one back until a flagged node is freed. -5 when the first node would go. */
static int pop(void)
{
    uint32_t rec = record();
    leave_now();
    if (rt_unwinding) return -100;
    uint32_t last = rd32(g_mem, rec + REC_LAST);
    int found = 0;
    while (readable(last) && !found && !rt_unwinding) {
        found = rd32(g_mem, last + NODE_FLAG) != 0;
        if (found) flagged_less(rec, 0);
        uint32_t prev = rd32(g_mem, last + NODE_PREV);
        if (!prev) { flagged_less(rec, 1); return -5; }
        wr32(g_mem, rec + REC_NODE, prev);
        wr32(g_mem, rec + REC_LAST, prev);
        wr32(g_mem, prev + NODE_NEXT, 0);
        free_node(rec, last);
        last = rd32(g_mem, rec + REC_LAST);
    }
    return rt_unwinding ? -100 : input_after_pop();
}

/* Pop the chain, result -10 (0x7fcfc9..0x7fd15f): leave(), then from the last node back the first flagged node whose
 * previous node is missing or not flagged; it and all after it are freed. -5 when that is the first node. */
static int pop_chain(void)
{
    uint32_t rec = record();
    leave_now();
    if (rt_unwinding) return -100;
    uint32_t n = rd32(g_mem, rec + REC_LAST);
    while (readable(n)) {
        uint32_t prev = rd32(g_mem, n + NODE_PREV);
        if (rd32(g_mem, n + NODE_FLAG) && !(prev && rd32(g_mem, prev + NODE_FLAG))) break;
        n = prev;
    }
    if (readable(n)) {
        if (n == rd32(g_mem, rec + REC_FIRST)) { flagged_less(rec, 1); return -5; }
        uint32_t prev = rd32(g_mem, n + NODE_PREV);
        wr32(g_mem, rec + REC_LAST, prev);
        wr32(g_mem, prev + NODE_NEXT, 0);
        while (readable(n) && !rt_unwinding) {
            if (rd32(g_mem, n + NODE_FLAG)) flagged_less(rec, 0);
            uint32_t next = rd32(g_mem, n + NODE_NEXT);
            free_node(rec, n);
            n = next;
        }
        wr32(g_mem, rec + REC_NODE, prev);
    }
    return rt_unwinding ? -100 : input_after_pop();
}

/* Acts on the result of an input as the loop does for the results a screen of a day gives: a pop or a pop of the
 * chain frees nodes and calls the input of the screen below; a rebuild (-4, -11) or a normal result builds the
 * current screen; back (-2) and forward (-3) move the current node after leave(); the others (-5 and below: the
 * continue and the end of the loop) end the flow. 1 while the flow can go on. */
static int flow_over;               /* the flow reached a result that ends the loop's day (continue): no more clicks */

static int act_on(int r)
{
    for (int depth = 0; depth < 8 && !rt_unwinding; depth++) {
        if (r == -9) r = pop();
        else if (r == -10) r = pop_chain();
        else if (r == -2 || r == -3) {
            uint32_t n = node_now(), to = readable(n) ? rd32(g_mem, n + (r == -2 ? NODE_PREV : NODE_NEXT)) : 0;
            if (!readable(to) || (r == -2 && rd32(g_mem, n + NODE_FLAG))) return 1;
            leave_now();
            wr32(g_mem, record() + REC_NODE, to);
            return build();
        } else if (r == -1) {
            uint32_t first = rd32(g_mem, record() + REC_FIRST);
            if (!readable(first)) { flow_over = 1; return 0; }
            leave_now();
            wr32(g_mem, record() + REC_NODE, first);
            return build();
        } else if (r >= 0 || r == -4 || r == -11) return build();
        else { flow_over = 1; return 0; }
        if (r != -9 && r != -10 && r >= -100) add("/%d", r);
    }
    return 0;
}

/* Clicks widget w (or, with w -1, passes id in the command word) on the current screen, and acts on the result as
 * the screen loop does (act_on). The result of the input, or 1 when nothing ran. */
static int click(int w, int id)
{
    uint32_t input = input_now();
    if (!readable(input)) return 1;
    add(" click %#x", id);
    if (debug) fprintf(stderr, "recomp: monkey debug: click widget %d id %#x on input %#x\n", w, id, input);
    if (w < 0) wr16(g_mem, COMMAND, (uint16_t)id);
    uint32_t a[1] = {w < 0 ? 0xffffffffu : (uint32_t)w};
    int r = (int)call(input, 1, a);
    wr16(g_mem, COMMAND, 0);
    if (rt_unwinding) return -100;
    if (r < 0) add("=%d", r);
    act_on(r);
    return r;
}

/* Clicks the button with this id: a widget that has it when there is one, else the command word. */
static int press(int id)
{
    int n = widget_count(), found = -1, seen = 0;
    for (int w = 0; w < n; w++)
        if (widget_id(w) == id && monkey_below(&rng, ++seen) == 0) found = w;
    return click(found, id);
}

/* One of these ids that the current screen shows, at random; 0 when none. */
static int shown_id(const int *ids, int n)
{
    int shown[16], k = 0, count_w = widget_count();
    for (int i = 0; i < n && k < 16; i++)
        for (int w = 0; w < count_w; w++)
            if (widget_id(w) == ids[i]) { shown[k++] = ids[i]; break; }
    return k ? shown[monkey_below(&rng, k)] : 0;
}

/* Up to `clicks` clicks on random widgets with an id from 1 to 999. */
static void random_clicks(int clicks)
{
    for (int c = 0; c < clicks && !rt_unwinding; c++) {
        int n = widget_count(), ws[MAX_WIDGETS], k = 0;
        for (int w = 0; w < n; w++) {
            int id = widget_id(w);
            if (id >= 1 && id <= 999) ws[k++] = w;
        }
        if (!k || flow_over) return;
        int w = ws[monkey_below(&rng, k)];
        click(w, widget_id(w));
    }
}

/* Answers the dialogs that the bid, transfer list and job flows push, as a person would: up to four steps. */
static void follow(void)
{
    static const int BID_IDS[] = {1, 2, 0x1d, 0x23};
    for (int step = 0; step < 4 && !rt_unwinding && !flow_over; step++) {
        uint32_t input = input_now();
        int r;
        if (input == BID_INPUT) {
            int id = shown_id(BID_IDS, 4);
            if (!id) return;
            r = press(id);
        } else if (input == BID_CONFIRM) {
            r = press(monkey_below(&rng, 5) ? 3 : 2);      /* Yes, now and then No */
        } else if (input == LIST_INPUT || input == APPLY_INPUT) {
            r = press(2);
        } else if (input == CHANGED_INPUT) {
            r = press(3);
        } else if (input == BACK_INPUT) {
            r = press(1);
        } else return;
        (void)r;
    }
}

/* Empties the screen stack of the channel as the end of the screen loop does (0x7fd5eb..). */
static void close_all(void)
{
    uint32_t rec = record(), cur = rd32(g_mem, rec + REC_NODE);
    if (readable(cur)) {
        for (uint32_t n = rd32(g_mem, rec + REC_FIRST); readable(n) && !rt_unwinding; n = rd32(g_mem, n + NODE_NEXT)) {
            wr32(g_mem, rec + REC_NODE, n);
            uint32_t ex = rd32(g_mem, n + NODE_EXIT);
            if (readable(ex)) call(ex, 0, NULL);
        }
        if (rt_unwinding) return;
        wr32(g_mem, rec + REC_NODE, cur);
        uint32_t leave = rd32(g_mem, cur + NODE_LEAVE);
        if (readable(leave)) call(leave, 0, NULL);
        if (rt_unwinding) return;
        uint32_t one[1] = {1};
        call_this(DISPLAY_RESET, display(), 1, one);
        if (rt_unwinding) return;
        wr32(g_mem, rec + REC_NODE, 0);
    }
    wr32(g_mem, rec + REC_REBUILD, 0);
    call_this(FREE_ALL, SCREENS, 0, NULL);
}

static uint32_t staff_row(int id) { return rd32(g_mem, STAFF_TABLE) + (uint32_t)id * STAFF_SIZE; }

static int is_player(uint32_t s) { return readable(rd32(g_mem, s + 0x61)); }

/* A player of a club other than `not_club`, at random; 0 when none was found in 64 tries. */
static uint32_t any_player(uint32_t not_club)
{
    int n = (int)rd32(g_mem, STAFF_COUNT) - 16;
    for (int t = 0; t < 64 && n > 0; t++) {
        uint32_t s = staff_row(monkey_below(&rng, n)), c = rd32(g_mem, s + 0x39);
        if (is_player(s) && readable(c) && c != not_club) return s;
    }
    return 0;
}

static uint32_t own_player(uint32_t club)
{
    uint32_t list[50];
    int k = 0;
    for (uint32_t i = 0; i < 50; i++) {
        uint32_t s = rd32(g_mem, club + 0xd7u + 4u * i);
        if (readable(s) && is_player(s) && rd32(g_mem, s + 0x39) == club) list[k++] = s;
    }
    return k ? list[monkey_below(&rng, k)] : 0;
}

static uint32_t any_club(void)
{
    int n = (int)rd32(g_mem, CLUB_COUNT);
    return n > 0 ? rd32(g_mem, CLUBS) + (uint32_t)monkey_below(&rng, n) * CLUB_SIZE : 0;
}

/* A club the manager may apply to: no manager, and the game lets a human manage it. 0 when none in 200 tries. */
static uint32_t vacancy(uint32_t not_club)
{
    for (int t = 0; t < 200; t++) {
        uint32_t c = any_club(), a[1] = {c};
        if (!c || c == not_club) continue;
        if (call(CLUB_MANAGER, 1, a) || rt_unwinding) continue;
        if (call(CLUB_CAN_MANAGE, 1, a) && !rt_unwinding) return c;
    }
    return 0;
}

/* The club of the staff member's contract (CONTRACT_MANAGER::get_contract 0x4cf5a0), for the log. */
static void add_contract(uint32_t s)
{
    uint32_t a[1] = {s}, k = call_this(GET_CONTRACT, rd32(g_mem, CONTRACTS), 1, a);
    if (rt_unwinding) return;
    if (readable(k)) add(" contract club %d", (int)rd32(g_mem, k + 4));
    else add(" no contract");
}

static int staff_id(uint32_t s) { return s ? (int)rd32(g_mem, s) : -1; }
static int club_id(uint32_t c) { return c ? (int)rd32(g_mem, c) : -1; }

/* Runs one action of this kind; 0 when it found nothing to act on. */
static int act(int kind, uint32_t manager, uint32_t club)
{
    uint32_t s, c;
    flow_over = 0;
    if (kind != A_NEWS && kind != A_ANSWER && kind != A_SWAP && kind != A_TRAIN) {
        /* A person reaches each screen from another one: the inbox is the screen under the flow, so a pop of the
         * flow's chain comes back to it (as the turn's own news screen 0x788010 is under the screens a person opens). */
        uint32_t a[2] = {manager, 0};
        call(OPEN_NEWS, 2, a);
        if (rt_unwinding || !build()) return 0;
    }
    switch (kind) {
    case A_SQUAD: case A_FINANCES: {
        /* A manager with no club has no club screens: open_manager_club_screen 0x4542f0 pushes the screen with his
         * club, and its build 0x454900 stops at club_screens..cpp 1046 for 0 (0x4549ec). */
        if (!club) return 0;
        uint32_t a[5] = {manager, 0, 0, kind == A_FINANCES, 0};
        call(OPEN_MANAGER_CLUB, 5, a);
        break;
    }
    case A_PLAYER:
        if (!(s = any_player(club))) return 0;
        add(" staff %d", staff_id(s));
        { uint32_t a[5] = {s, 1, 1, 0, 0}; call(OPEN_PROFILE, 5, a); }
        break;
    case A_CLUB:
        if (!(c = any_club())) return 0;
        add(" club %d", club_id(c));
        { uint32_t a[5] = {c, 0, 0, 0, 0}; call(OPEN_CLUB, 5, a); }
        break;
    case A_NEWS: case A_ANSWER: {
        uint32_t a[2] = {manager, 0};
        call(OPEN_NEWS, 2, a);
        if (kind == A_NEWS || rt_unwinding || !build()) break;
        /* The inbox lists the items (id 2, the item in the widget's data: news_screens_news_input 0x7892b0 at
         * 0x789467); a click shows one, and an item that wants an answer shows Respond (id 3). */
        int k = 0, ws[MAX_WIDGETS];
        for (int tries = 0; tries < 6 && !rt_unwinding; tries++) {
            int n = widget_count(), items[MAX_WIDGETS], m = 0;
            k = 0;
            for (int w = 0; w < n; w++) {
                if (widget_id(w) == 3 && readable(widget_data(w))) ws[k++] = w;
                else if (widget_id(w) == 2) items[m++] = w;
            }
            if (k || !m) break;
            int w = items[monkey_below(&rng, m)];
            if (click(w, 2) < 0 && !(input_now() && widget_count())) break;
        }
        add(" respond %d", k);
        if (!k || rt_unwinding) return 0;
        int w = ws[monkey_below(&rng, k)];
        add(" handler %#x", widget_data(w));
        click(w, 3);
        follow();
        return 1;
    }
    case A_TACTICS: {
        if (!club) return 0;
        uint32_t a[3] = {club, 0, 1};
        if (!call(CONTROLS_CLUB, 3, a) || rt_unwinding) return 0;
        uint32_t b[6] = {club, 0, 0, 0, 0xffffffffu, 0};
        call(OPEN_TACTICS, 6, b);
        break;
    }
    case A_TRAINING:
        if (!club) return 0;
        { uint32_t a[1] = {club}; call(OPEN_TRAINING, 1, a); }
        break;
    case A_JOBS:
        call(OPEN_JOBS, 0, NULL);
        break;
    case A_BID: case A_LIST: case A_CONTRACT: {
        /* Through the player's profile, as a person does: the action is an item of the profile's Action menu
         * (built by staff_screens_build_profile_screen 0x870700 with ScreenManager::add_button_item 0x804030, handled
         * by staff_screens_handle_profile_action 0x888260), so the monkey can only do what the menu offers. The ids
         * read from the built screen: another club's player 0x10 Approach To Buy and 0x16 Approach To Loan; an own
         * player 0x5 Set Transfer Status (then the transfer and loan list items 7, 8, 0x19, 0x1a that it shows) and 0x6
         * Offer New Contract (0xc on the contract tab). */
        static const int BID_BUTTONS[] = {0x10, 0x16}, LIST_BUTTONS[] = {0x5}, CONTRACT_BUTTONS[] = {6, 0xc},
                         LIST_ITEMS[] = {7, 8, 0x19, 0x1a};
        if (!club || !(s = kind == A_BID ? any_player(club) : own_player(club))) return 0;
        add(" staff %d of club %d", staff_id(s), club_id(rd32(g_mem, s + 0x39)));
        add_contract(s);
        { uint32_t a[5] = {s, 1, 1, 0, 0}; call(OPEN_PROFILE, 5, a); }
        if (rt_unwinding || !build()) return 1;
        int id = kind == A_BID ? shown_id(BID_BUTTONS, 2) : kind == A_LIST ? shown_id(LIST_BUTTONS, 1)
                                                                           : shown_id(CONTRACT_BUTTONS, 2);
        if (!id) {
            add(" no button");
            if (debug) {
                int n = widget_count();
                fprintf(stderr, "recomp: monkey debug: ids on input %#x:", input_now());
                for (int w = 0; w < n; w++)
                    if (widget_id(w) > 0 && widget_id(w) < 0x3e8)
                        fprintf(stderr, " %#x=%.24s", widget_id(w),
                                win_str(display() + 0xba95eu + WIDGET_SIZE * (uint32_t)w + 0x80));
                fprintf(stderr, "\n");
            }
            return 0;
        }
        press(id);
        if (kind == A_LIST && !flow_over) {
            int item = shown_id(LIST_ITEMS, 4);
            if (!item) { add(" no item"); return 1; }
            press(item);
        }
        if (kind == A_CONTRACT) random_clicks(1 + monkey_below(&rng, 3));
        else {
            uint32_t before = input_now();
            follow();
            if (input_now() == before && !flow_over) random_clicks(1 + monkey_below(&rng, 2));   /* the loan screens */
        }
        return 1;
    }
    case A_APPLY:
        if (!(c = vacancy(club))) return 0;
        add(" club %d", club_id(c));
        /* Through the club screen, as a person does: its build 0x454900 shows Apply for Job (id 0x65) by
         * add_club_screen_action_button 0x482a40, and handle_club_screen_action 0x482d10 opens 0x6b19d0. */
        { uint32_t a[5] = {c, 0, 0, 0, 0}; call(OPEN_CLUB, 5, a); }
        if (rt_unwinding || !build()) return 1;
        /* The screen shows one action button (0x482a40): Scout Club (0x6a) comes before Apply for Job when a scout
         * is free and the club is not scouted, and Invite Club (0x66 to 0x69) when a friendly or tournament is
         * being arranged. The monkey clicks the one it shows. */
        { static const int ACTION_BUTTONS[] = {0x65, 0x6a, 0x66, 0x67, 0x68, 0x69};
          int id = shown_id(ACTION_BUTTONS, 6);
          if (!id) { add(" no button"); return 0; }
          add(" button %#x", id);
          press(id);
          if (id != 0x65 && !flow_over) random_clicks(1 + monkey_below(&rng, 2)); }
        follow();
        return 1;
    case A_SWAP: {
        if (!club) return 0;
        int x = monkey_below(&rng, 16), y = monkey_below(&rng, 16);
        if (x == y) y = (y + 1) % 16;
        add(" club %d slots %d %d", club_id(club), x, y);
        uint32_t a[4] = {club, (uint32_t)x, (uint32_t)y, 0};
        uint32_t r = call_this(SWAP_SLOTS, rd32(g_mem, TACTICS), 4, a);
        add(" = %u", r);
        return 1;
    }
    case A_MENU: {
        /* A side bar item from the inbox, as a person clicks it: the news input passes the id to
         * menubar_handle_command 0x7615d0 (0x7615d0 reads the command word 0xdd6bde when the widget is -1). */
        int id = MENU_IDS[monkey_below(&rng, MENU_COUNT)];
        if (id == 0x41f && !club) return 0;
        if (id == 0x420 && !readable(rd32(g_mem, manager + 0x24))) return 0;
        /* 0x3f4, 0x3f5, 0x3f6 and 0x3f9 pass the continent in the data of the clicked widget (0x761681: the widget's
         * +0xba9a6, 0 for the command word) to open_choose_friendly_teams_screen 0x5a0650, which stops at
         * find_screens..cpp 122 for 0: only a widget of the menu bar (menubar_build 0x75db00) can open them. */
        int needs_widget = id == 0x3f4 || id == 0x3f5 || id == 0x3f6 || id == 0x3f9;
        if (needs_widget && !shown_id(&id, 1)) { add(" item %#x not shown", id); return 0; }
        add(" item %#x", id);
        press(id);
        if (rt_unwinding || flow_over || !readable(node_now())) return 1;
        random_clicks(1 + monkey_below(&rng, 4));
        return 1;
    }
    case A_HISTORY:
        if (!(c = any_club())) return 0;
        add(" club %d", club_id(c));
        { uint32_t a[3] = {c, 0, (uint32_t)monkey_below(&rng, 2)}; call(OPEN_CLUB_HISTORY, 3, a); }
        break;
    case A_MEETINGS:
        if (!club || !(c = any_club()) || c == club) return 0;
        add(" club %d", club_id(c));
        { uint32_t a[3] = {club, c, 0}; call(OPEN_MEETINGS, 3, a); }
        break;
    case A_COMP: {
        int n = (int)rd32(g_mem, COMP_RECORD_COUNT);
        uint32_t rec = 0;
        for (int t = 0; t < 32 && n > 0 && !rec; t++) {
            uint32_t r = rd32(g_mem, COMP_RECORDS) + (uint32_t)monkey_below(&rng, n) * COMP_RECORD_SIZE;
            int id = (int)rd32(g_mem, r);
            if (id >= 0 && id < n && readable(rd32(g_mem, rd32(g_mem, COMP_OBJECTS) + 4u * (uint32_t)id))) rec = r;
        }
        if (!rec) return 0;
        add(" comp %d", (int)rd32(g_mem, rec));
        { uint32_t a[2] = {rec, 0}; call(OPEN_COMP_HISTORY, 2, a); }
        if (rt_unwinding || !build()) return 1;
        random_clicks(1 + monkey_below(&rng, 4));
        return 1;
    }
    case A_TRAIN: {
        if (!club || !(s = own_player(club))) return 0;
        int slot = monkey_below(&rng, 10);
        add(" staff %d schedule %d", staff_id(s), slot);
        uint32_t a[2] = {s, (uint32_t)slot};
        call_this(SET_SCHEDULE, rd32(g_mem, TRAINING), 2, a);
        return 1;
    }
    default:
        return 0;
    }
    if (rt_unwinding || !build()) return 1;
    random_clicks(kind == A_HISTORY || kind == A_MEETINGS ? 1 + monkey_below(&rng, 3) : monkey_below(&rng, 3));
    return 1;
}

static int monkey_on(void)
{
    if (on < 0) {
        const char *v = getenv("RECOMP_MONKEY");
        on = v && *v;
        if (on) {
            rng = strtoull(v, NULL, 0);
            const char *a = getenv("RECOMP_MONKEY_ACTIONS");
            if (a && *a) per_day = atoi(a);
            debug = getenv("RECOMP_MONKEY_DEBUG") != NULL;
            /* RECOMP_MONKEY_ONLY=<kind>,<kind>...: only these kinds, with their weights (to replay one flow). */
            const char *only = getenv("RECOMP_MONKEY_ONLY");
            if (only && *only)
                for (int k = 0; k < A_KINDS; k++) {
                    const char *p = strstr(only, NAMES[k]);
                    size_t n = strlen(NAMES[k]);
                    int hit = 0;
                    for (; p; p = strstr(p + 1, NAMES[k]))
                        if ((p == only || p[-1] == ',') && (p[n] == 0 || p[n] == ',')) hit = 1;
                    if (!hit) WEIGHTS[k] = 0;
                }
            fprintf(stderr, "recomp: monkey: seed %llu, %d actions a day\n", (unsigned long long)rng, per_day);
        }
    }
    return on;
}

/* The manager of the player slot that has the turn, and his human record; 0 when there is none. */
static uint32_t human(uint32_t *rec)
{
    uint32_t manager = rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
    if (!readable(manager)) return 0;
    int slot = (int)rd32(g_mem, manager) - (int)rd32(g_mem, STAFF_COUNT) + 16;
    if (slot < 0 || slot > 15) return 0;
    *rec = rd32(g_mem, rd32(g_mem, HUMANS)) + (uint32_t)slot * HUMAN_RECORD;
    return manager;
}

/* Holiday on for the turn, as HUMAN_MANAGER::set_on_holiday 0x5fd2f0 does with 1 (0x5fd3a6..0x5fd3c4: the flag,
 * the count of humans on holiday at +0xc of the object, MATCH_DAY::refresh_human_interest_flags 0x6b5040 on a match
 * day [0xb67a50]) but without its News::auto_respond_all 0x7874b0: the news that came since the last turn waits
 * for the monkey, as it waits for a person who plays day by day. */
static void holiday_on(uint32_t rec)
{
    uint32_t humans = rd32(g_mem, HUMANS);
    if (rd32(g_mem, rec + ON_HOLIDAY)) return;
    wr32(g_mem, humans + 0xc, rd32(g_mem, humans + 0xc) + 1);
    wr32(g_mem, rec + ON_HOLIDAY, 1);
    if (rd32(g_mem, MATCH_DAY_FLAG)) call(INTEREST_REFRESH, 0, NULL);
}

/* Holiday off with the game's setter (value 0 answers nothing). */
static void holiday_off(uint32_t manager, uint32_t rec)
{
    if (!rd32(g_mem, rec + ON_HOLIDAY)) return;
    uint32_t a[2] = {0, manager};
    call_this(SET_HOLIDAY, rd32(g_mem, HUMANS), 2, a);
}

/* A note when the squad of the manager's club holds players with no contract (CONTRACT_MANAGER::get_contract 0x4cf5a0
 * gives 0): their profile and list dialogs read the club of the contract (transfer_screens_build_transfer_list_dialog
 * 0x8f8170 passes it to database_get_club_kit_colours 0x53b640, which stops at Database..cpp 13328 for club 0). One
 * line each time the list changes. It only reads. */
static void note_contracts(uint32_t club)
{
    static char last[256];
    char now[256] = "";
    int k = 0;
    for (uint32_t i = 0; club && i < 50; i++) {
        uint32_t s = rd32(g_mem, club + 0xd7u + 4u * i), a[1] = {s};
        if (!readable(s) || !is_player(s)) continue;
        if (readable(call_this(GET_CONTRACT, rd32(g_mem, CONTRACTS), 1, a)) || rt_unwinding) continue;
        size_t n = strlen(now);
        if (n < sizeof now - 16) snprintf(now + n, sizeof now - n, " %d", staff_id(s));
        k++;
    }
    if (!strcmp(now, last)) return;
    strcpy(last, now);
    int y = 0, m = 0, d = 0;
    win_game_date(&y, &m, &d);
    fprintf(stderr, "recomp: monkey note: %02d.%02d.%04d club %d: %d squad players with no contract:%s\n", d, m, y,
            club_id(club), k, now);
}

/* The actions of one game day. */
static void act_day(uint32_t manager)
{
    int y = 0, m = 0, d = 0;
    win_game_date(&y, &m, &d);
    uint32_t own = rd32(g_mem, manager + 0x39);
    note_contracts(readable(own) ? own : 0);
    for (int i = 0; i < per_day && !rt_unwinding; i++) {
        uint32_t club = rd32(g_mem, manager + 0x39);
        if (!readable(club)) club = 0;
        int kind = monkey_choose(&rng, WEIGHTS, A_KINDS);
        line[0] = 0;
        fprintf(stderr, "recomp: monkey: %d start %s\n", count + 1, NAMES[kind]);
        int done = act(kind, manager, club);
        if (!rt_unwinding) close_all();
        fprintf(stderr, "recomp: monkey: %d %02d.%02d.%04d %s%s -> %s\n", ++count, d, m, y, NAMES[kind], line,
                rt_unwinding ? "unwound" : done ? "done" : "nothing to act on");
    }
}

/* After each human turn (testrun.c): holiday off, so that the news of the day's work waits for the monkey
 * (News::deliver_to_manager 0x785d40 answers an item at once for a manager on holiday, 0x785d40 via
 * HUMAN_MANAGER::is_on_holiday 0x5fd210 and NewsItem::auto_respond 0x784100). */
void monkey_turn_end(void)
{
    uint32_t rec = 0, manager;
    if (!monkey_on() || rt_unwinding || !(manager = human(&rec))) return;
    holiday_off(manager, rec);
}

void monkey_turn(void)
{
    if (!monkey_on()) return;
    uint32_t rec = 0, manager = human(&rec);
    if (!manager) return;
    int day = (int16_t)rd16(g_mem, GAME_DATE), year = (int16_t)rd16(g_mem, GAME_DATE + 2);
    if (year * 366 + day != last_day && !readable(node_now())) {
        last_day = year * 366 + day;
        holiday_off(manager, rec);
        if (rt_unwinding) return;
        act_day(manager);
        if (rt_unwinding) return;
    }
    holiday_on(rec);
}

void o_006b42a0(void);
void o_006b4360(void);

/* The match day of a manager off holiday shows the day's fixtures and waits for a click: MATCH_DAY::
 * show_match_day_screen 0x6b42a0 (open_day_fixtures_screen 0x717cc0, then the screen loop 0x7fc7e0), called by
 * game_main_day_loop 0x5cccd0, and MATCH_DAY::play_matches 0x6b4360 (the screen loop at 0x6b433e, 0x6b481a and
 * 0x6b49c7). The monkey goes on holiday for both, as the soaks are, and the next turn's end takes him off again
 * (monkey_turn_end). */
static void holiday_for_matches(void)
{
    uint32_t rec = 0;
    if (monkey_on() && human(&rec)) holiday_on(rec);
}

RT_WRAP(006b42a0, monkey_match_day_screen)
{
    holiday_for_matches();
    o_006b42a0();
}

RT_WRAP(006b4360, monkey_play_matches)
{
    holiday_for_matches();
    o_006b4360();
}
