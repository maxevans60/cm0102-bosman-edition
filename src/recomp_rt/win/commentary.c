/* Faster commentary (#31, #81, #245): three commentary speeds above Very Fast, "Faster" (0.8.0 slice 14),
 * "Fastest", which is twice as fast as Very Fast, and "Maximum" (data 5), twice as fast as Fastest.
 *
 * The speed is a percentage of each line's delay: Very Fast 20, Fast 55, Medium 90, Slow 125,
 * Very Slow 150. The human manager record keeps it (+0x9ad2, getter 0x5fcff0, setter 0x5fd100) and the
 * match screen build copies it into the match (byte +0x2db0, 0x719c4e). The line delay is
 * line_delay * speed / 100 (0x6d8bc7 in 0x6d7b00). The match input 0x71a240 stores the data of any item
 * with action id 0xc, so an item with data 10 needs no input code.
 * See docs/research/2026-10-15-commentary-speed-inventory.md.
 *
 * The runtime adds the items "Fastest" (data 10) and "Faster" (data 15) above Very Fast in the speed popup. The
 * original skips an extra pause after special events only at Very Fast (0x6b5686 in the commentary step 0x6b55c0),
 * so during that step the match shows 20, and during a line's delay (0x6d7b00) its own speed again.
 *
 * The speed changes how often other matches of the day step while a line waits. In the original
 * those steps take numbers from the human match, so its result depends on the speed. Since item 155
 * they take numbers from a second stream (match_numbers.c), and the speed, Faster and Fastest too, does not change it. */
#include "win.h"
#include "turkish.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const uint32_t rt_site_speed_very_fast;
extern const uint32_t rt_site_speed_copy;

#define WIDGET_CREATE 0x55f990u
#define SPEED_GET 0x5fcff0u          /* thiscall on [HUMANS], (manager or 0 for the current one) */
#define HUMANS 0xb63c98u
#define TEXT_BUFFER 0xde1f64u        /* the original formats texts here; a widget create copies its text */
#define MATCH_SPEED 0x2db0u
#define FASTEST 10
#define FASTER 15
#define MAXIMUM 5
#define VERY_FAST 20

static uint32_t match;                 /* the match of the last match screen build, 0: none */
/* smoke_run.py has_faster looks for this text in the program. The volatile pointer keeps it there: the compiler puts
 * a memcpy of the literal into the code. */
static const char *volatile faster_text = "  Faster";
static const char *volatile maximum_text = "  Maximum";

static uint8_t in_step;                /* the speed while the commentary step runs with it shown as Very Fast, else 0 */

/* The Very Fast item create: create the Fastest and Faster items first, with the same arguments except the text,
 * the data and the current-item style. The text of Faster goes through the buffer that the original formats its own
 * item texts in (0x7197ad), and not on the game's heap: one more heap block changes the save. */
void commentary_widget_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_speed_very_fast) return;
    uint32_t args[18];
    for (int i = 0; i < 18; i++) args[i] = rt_arg(i);
    static uint32_t text;
    if (!text) text = rt_alloc_str("  Fastest");
    Cpu saved = cpu;
    uint32_t zero[1] = {0};
    cpu.ecx = rd32(g_mem, HUMANS);
    int current = (int16_t)rt_callback(SPEED_GET, 1, zero);
    cpu = saved;
    /* "Maximum" (issue 245): half the delay of Fastest. Its text goes through the buffer too, for the heap. */
    char first[sizeof "  Maximum"];
    memcpy(first, g_mem + TEXT_BUFFER, sizeof first);
    memcpy(g_mem + TEXT_BUFFER, maximum_text, sizeof first);
    args[0] = current == MAXIMUM ? 0x2002 : 2;
    args[13] = TEXT_BUFFER;
    args[16] = MAXIMUM;
    rt_callback(WIDGET_CREATE, 18, args);
    cpu = saved;
    memcpy(g_mem + TEXT_BUFFER, first, sizeof first);
    args[0] = current == FASTEST ? 0x2002 : 2;
    args[13] = text;
    args[16] = FASTEST;
    rt_callback(WIDGET_CREATE, 18, args);
    cpu = saved;
    char kept[sizeof "  Faster"];
    memcpy(kept, g_mem + TEXT_BUFFER, sizeof kept);
    memcpy(g_mem + TEXT_BUFFER, faster_text, sizeof kept);
    args[0] = current == FASTER ? 0x2002 : 2;
    args[13] = TEXT_BUFFER;
    args[16] = FASTER;
    rt_callback(WIDGET_CREATE, 18, args);
    cpu = saved;
    memcpy(g_mem + TEXT_BUFFER, kept, sizeof kept);
}

void o_005fcff0(void);
void o_006b55c0(void);
void o_006d7b00(void);
uint32_t injury_pause_before(void);      /* injury_pause.c */
void injury_pause_after(uint32_t record);

/* The speed getter. At the copy in the match screen build, esi is the match. */
RT_WRAP(005fcff0, speed_get)
{
    if (rd32(g_mem, cpu.esp) == rt_site_speed_copy) match = cpu.esi;
    o_005fcff0();
}

/* RECOMP_PROBE_RND=1 (tests only): a line "probe: step n ptr p off o" each time the pointer of the game's random
 * pool changes at a commentary step. Two games that play the same match write the same lines
 * (tests/turkish/same_match_run.py). */
static void probe_random_pool(void)
{
    static int on = -1;
    static uint32_t last, n;
    if (on < 0) on = getenv("RECOMP_PROBE_RND") != NULL;
    if (!on) return;
    uint32_t cur = rd32(g_mem, 0xde1f60u);
    if (cur == last) return;
    fprintf(stderr, "probe: step %u ptr %u off %u\n", n++, cur, rd32(g_mem, 0xde1f5cu));
    last = cur;
}

/* The commentary step, thiscall (human game record). */
RT_WRAP(006b55c0, commentary_step)
{
    probe_random_pool();
    uint32_t record = injury_pause_before();
    win_game_work();                    /* a match runs: no idle sleep (user32.c, #58) */
    uint8_t speed = match ? g_mem[match + MATCH_SPEED] : 0;
    if (speed != FASTEST && speed != FASTER && speed != MAXIMUM) {
        o_006b55c0();
        injury_pause_after(record);
        return;
    }
    g_mem[match + MATCH_SPEED] = VERY_FAST;
    in_step = speed;
    o_006b55c0();
    in_step = 0;
    if (g_mem[match + MATCH_SPEED] == VERY_FAST) g_mem[match + MATCH_SPEED] = speed;
    injury_pause_after(record);
}

/* Shows a commentary line and sets its delay from the speed. */
RT_WRAP(006d7b00, commentary_line)
{
    turkish_event_enter(rt_arg(0));     /* a Turkish game draws our line and decides on the English one */
    if (!in_step || g_mem[match + MATCH_SPEED] != VERY_FAST) {
        o_006d7b00();
        turkish_event_leave();
        return;
    }
    g_mem[match + MATCH_SPEED] = in_step;
    o_006d7b00();
    g_mem[match + MATCH_SPEED] = VERY_FAST;
    turkish_event_leave();
}
