/* Quick result (#80, 0.8.0 slice 14): a button on the match screen, before kick off, that plays the whole match at
 * once with no commentary. Evidence: docs/research/2026-12-02-quick-result-0.8.0.md.
 *
 * The match screen input 0x71a240 plays a watched match one engine step at a time (step_live_match 0x6b55c0, which
 * calls run_match_steps 0x6b98c0 with 1). run_match_steps also plays on with -1 until a period ends: the original
 * finishes a started watched match that way itself, when its last viewer leaves the game (0x6b6b76..0x6b6ba2 in
 * 0x6b6970) and after the screens close (0x6b4894 in play_matches 0x6b4360). The button does the same on the engine
 * that is there already, and then puts the screen in the state of full time, 5 (0x71a787). The player reads the match
 * there and clicks Continue Game, and play_matches records the match as any watched one: the same result, statistics,
 * news, injuries, bans and money.
 *
 * A human manager makes the changes of his side on the tactics screen, so the engine makes none for him. The engine
 * asks HUMAN_MANAGER 0x5fd210 "is he on holiday?" at each place where it decides that. During a quick result the
 * answer is yes at the tests for substitutions, injured players, sent-off players, the place of a player who went
 * off, the choice of the replacement (0x6e38cf) and the takers of a shoot-out, and the engine does what it does for
 * a manager on holiday. The other tests keep the real answer: the style at a stoppage (0x6c5a61), the set piece takers
 * (0x6cf059) and the holiday options.
 *
 * His tactic stays. A substitution ends in reassign_positions 0x6e1aa0, which with eleven players calls
 * choose_computer_tactic 0x6e0230 (0x6e1ae8). That picks a preset, writes it to word 0 of the saved row of the club
 * (0x8967d0 at 0x6e0be9) and gives the match copy the computer's instructions (0x6ddab0). For a manager on holiday
 * with option 2, "keep my tactic", it does neither for the first team; for a second team it has no such test. So during
 * a quick result the call does nothing for a side that a human controls, and 0x6e1aa0 places the players in his
 * formation. The match also writes the captain of the saved row (0x897760): the row, without the list of players that
 * the original itself clears after some matches (0x896fe0), is as before when the match ends.
 *
 * The button is there for a match that one human watches. A network game does not have it: no run has shown that
 * it works there. While nobody clicks it, no game memory changes except the widgets of the screen. */
#include "win.h"
#include "native.h"

#include <string.h>

extern const uint32_t rt_site_speed_button;
extern const uint32_t rt_site_holiday_takers, rt_site_holiday_subs_home, rt_site_holiday_subs_away,
    rt_site_holiday_sent_off, rt_site_holiday_off_pitch, rt_site_holiday_injured, rt_site_holiday_fouls, rt_site_holiday_score;

#define WIDGET_CREATE 0x55f990u
#define WIDGET_ID 0xba966u             /* Display + this + w * 0x18c: the id of widget w */
#define WIDGET_SIZE 0x18cu
#define DISPLAYS 0xb74c4cu             /* the Display of a channel, 0x300 bytes apart */
#define CHANNEL 0xb77c7au              /* s16: the current channel */
#define SCREEN_BUSY 0xb77c84u          /* the match screen input does nothing while it is set (0x71a240) */
#define NETWORK_SESSION 0xb77c90u      /* the Network object, 0 with none */
#define SCREENS 0xb74450u              /* this of the two below */
#define PARAM_GET 0x7ff010u            /* thiscall (n): a value of the current screen */
#define PARAM_SET 0x7ff270u            /* thiscall (n, value, 0) */
#define MATCH_DAY 0xb67a50u
#define MATCH_STATS 0xb6b7c0u
#define TACTICS 0xde1d08u
#define RUN_STEPS 0x6b98c0u            /* thiscall on the engine (s8 steps, -1: to the end of a period) */
#define FILL_STATS 0x729ff0u           /* thiscall on [MATCH_STATS] (engine, record, 1) */
#define TACTIC_ROW 0x8982b0u           /* thiscall on [TACTICS] (club, second team): the row, -1 for none */
#define TEXT_BUFFER 0xde1f64u          /* the original formats texts here; a widget create copies its text */

/* The match day entry. */
#define E_ENGINE 0x57u
#define E_LIVE 0x5bu
#define E_RECORD 0x5fu
#define E_STATE 0x67u                  /* s8: the result of run_match_steps; 2 played, 8 abandoned */
/* The MATCH_MAN of a side, engine + 0x9032 + side * 0xd0. */
#define MATCH_MAN 0x9032u
#define MATCH_MAN_SIZE 0xd0u
#define M_SECOND 0x19u                 /* u8: 1 for a second team */
#define M_MANAGER 0x1bu
#define M_CLUB 0x2fu
#define STAFF_COUNT 0xae2364u
/* A saved tactic row: word 0 the preset, 20 players at +2, the rest from +0x52 (captain, set pieces). */
#define ROW_SIZE 0x91u
#define ROW_REST 0x52u
/* The live block. */
#define L_PAUSED 0xc5u                 /* u32 per channel */
#define L_VIEWERS 0x105u               /* u8 counts */
#define L_PAUSES 0x108u

#define QUICK_ID 0x7d51
#define BEFORE_KICK_OFF 2              /* the states of the match screen, its param 1 (0x725a70) */
#define FULL_TIME 5
#define REBUILD 0xfffffff5u            /* -11: the screen builds again */

static int running;                    /* 1 while a quick result plays */

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (rt_unwinding) return r;
    cpu = saved;
    return r;
}

static uint32_t param(uint32_t n)
{
    uint32_t a[1] = {n};
    return call_this(PARAM_GET, SCREENS, 1, a);
}

static uint32_t channel(void) { return (uint32_t)(int32_t)(int16_t)rd16(g_mem, CHANNEL); }

/* The entry of the current match screen when a quick result can play it, else 0. */
static uint32_t quick_entry(void)
{
    if (rd32(g_mem, NETWORK_SESSION) || (int8_t)param(1) != BEFORE_KICK_OFF) return 0;
    uint32_t entry = param(0);
    if (!entry || !rd32(g_mem, entry + E_ENGINE) || !rd32(g_mem, entry + E_LIVE)) return 0;
    return g_mem[rd32(g_mem, entry + E_LIVE) + L_VIEWERS] == 1 ? entry : 0;
}

/* The Commentary Speed button create (0x719775, row 5 of the left bar): create Quick Result first, in row 6, with
 * the arguments of the Kick Off button (0x719586). */
void quick_result_widget_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_speed_button || !quick_entry()) return;
    uint32_t args[18];
    for (int i = 0; i < 18; i++) args[i] = rt_arg(i);
    static const char label[] = "Quick\nResult";
    char kept[sizeof label];
    memcpy(kept, g_mem + TEXT_BUFFER, sizeof kept);
    memcpy(g_mem + TEXT_BUFFER, label, sizeof label);
    args[0] = 2;
    args[6] = 6;
    args[15] = QUICK_ID;
    Cpu saved = cpu;
    rt_callback(WIDGET_CREATE, 18, args);
    cpu = saved;
    memcpy(g_mem + TEXT_BUFFER, kept, sizeof kept);
}

void o_005fd210(void);

/* HUMAN_MANAGER, is the manager on holiday, thiscall (manager). */
RT_WRAP(005fd210, is_on_holiday)
{
    uint32_t site = rd32(g_mem, cpu.esp);
    if (running && (site == rt_site_holiday_takers || site == rt_site_holiday_subs_home ||
                    site == rt_site_holiday_subs_away || site == rt_site_holiday_sent_off ||
                    site == rt_site_holiday_off_pitch || site == rt_site_holiday_injured || site == rt_site_holiday_fouls ||
                    site == rt_site_holiday_score)) {
        cpu.eax = 1;
        cpu.esp += 8;
        return;
    }
    NATIVE_OR(005fd210);
}

/* 1 when a human controls the side of the MATCH_MAN: its manager is a human's staff record, as the engine tests it
 * (0x6c57c6..0x6c57d3). 0x6db500 puts the assistant there for a side that the human does not control. */
static int human_side(uint32_t man)
{
    uint32_t manager = rd32(g_mem, man + M_MANAGER);
    if (!manager) return 0;
    int32_t id = (int32_t)rd32(g_mem, manager), staff = (int32_t)rd32(g_mem, STAFF_COUNT);
    return id >= staff - 0x10 && id < staff && g_mem[manager + 0x5f];
}

void o_006e0230(void);

/* MATCH_MAN::choose_computer_tactic, thiscall (players, count, flags, s8 mode), ret 0x10: al 1 for a new tactic. */
RT_WRAP(006e0230, choose_computer_tactic)
{
    if (running && human_side(cpu.ecx)) {
        cpu.eax = 0;
        cpu.esp += 4 + 0x10;
        return;
    }
    o_006e0230();
}

/* The saved tactic row of the side when a human controls it, else 0. */
static uint32_t saved_row(uint32_t man)
{
    uint32_t tactics = rd32(g_mem, TACTICS), club = rd32(g_mem, man + M_CLUB);
    if (!tactics || !club || !human_side(man)) return 0;
    uint32_t a[2] = {club, g_mem[man + M_SECOND]};
    uint32_t row = call_this(TACTIC_ROW, tactics, 2, a);
    return rt_unwinding || row == 0xffffffffu ? 0 : rd32(g_mem, tactics + 0x601) + row * ROW_SIZE;
}

/* Plays the match of the entry to its end. */
static void play(uint32_t entry)
{
    uint32_t live = rd32(g_mem, entry + E_LIVE), day = rd32(g_mem, MATCH_DAY);
    /* Kick Off: no pause, and the match runs (0x71ad0f..0x71ad54, which sets state 4; this goes to 5). */
    uint32_t paused = live + L_PAUSED + channel() * 4;
    if (rd32(g_mem, paused)) {
        wr32(g_mem, paused, 0);
        g_mem[live + L_PAUSES]--;
    }
    g_mem[entry + E_STATE] = 1;
    uint32_t engine = rd32(g_mem, entry + E_ENGINE), row[2];
    uint8_t was[2][ROW_SIZE];
    for (int i = 0; i < 2; i++) {
        row[i] = saved_row(engine + MATCH_MAN + (uint32_t)i * MATCH_MAN_SIZE);
        if (rt_unwinding) return;
        if (row[i]) memcpy(was[i], g_mem + row[i], ROW_SIZE);
    }
    uint8_t state;
    running = 1;
    do {
        uint32_t steps[1] = {0xffffffffu};
        win_game_work();
        state = (uint8_t)call_this(RUN_STEPS, engine, 1, steps);
        if (rt_unwinding) {
            running = 0;
            return;
        }
        g_mem[entry + E_STATE] = state;
    } while (state != 2 && state != 8);
    running = 0;
    for (int i = 0; i < 2; i++)
        if (row[i]) {
            memcpy(g_mem + row[i], was[i], 2);
            memcpy(g_mem + row[i] + ROW_REST, was[i] + ROW_REST, ROW_SIZE - ROW_REST);
        }
    wr32(g_mem, day + 0x25, rd32(g_mem, day + 0x25) + 1);   /* the count of matches played */
    /* The record that the panels of the screen show, as after a live step (0x6b5904..0x6b591c). */
    uint32_t fill[3] = {engine, rd32(g_mem, entry + E_RECORD), 1};
    call_this(FILL_STATS, rd32(g_mem, MATCH_STATS), 3, fill);
    if (rt_unwinding) return;
    g_mem[live] = 0x40;                                     /* played (0x6b57e9); no line waits */
    wr32(g_mem, day + 0x34, entry);                         /* the match furthest on (0x6b596e) */
    uint32_t end[3] = {1, FULL_TIME, 0};
    call_this(PARAM_SET, SCREENS, 3, end);
}

void o_0071a240(void);

/* The match screen input, cdecl (s16 widget). */
RT_WRAP(0071a240, match_screen_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0 && !rd32(g_mem, SCREEN_BUSY)) {
        uint32_t display = rd32(g_mem, DISPLAYS + channel() * 0x300u);
        if (rd32(g_mem, display + WIDGET_ID + (uint32_t)w * WIDGET_SIZE) == QUICK_ID) {
            uint32_t entry = quick_entry();
            if (rt_unwinding) return;
            if (entry) play(entry);
            if (rt_unwinding) return;
            cpu.eax = REBUILD;
            cpu.esp += 4;
            return;
        }
    }
    o_0071a240();
}
