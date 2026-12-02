/* More amounts in the bid list (0.8.0 slice 30, issue 217; docs/research/2026-12-02-screen-extras-0.8.0.md).
 *
 * The bid screen 0x8e9760 puts the same ten amounts in the popups of the fee and of the two appearance fees, in
 * the loop 0x8ec2b8..0x8ec343: esi is the index, 0x43f720 turns pounds into the player's currency and back, and the
 * item (id 6, 0x11 or 0x16) has the amount as its data. The input 0x8ec420 stores that data, so an added item
 * needs no change there. The runtime adds its amounts with the same calls, after the original's item that comes
 * before them. No heap block: the number and the pounds use the end of the text buffer.
 *
 * 20 items of 21 pixels can fit neither below nor above their button. 0x403760 then gives a negative y, which
 * the area check 0x403b73 refuses. The popup of such a button goes beside it, from the top of the screen at the
 * lowest, as the original does for the popup of a popup item. No popup of the original has a negative y there. */
#include "win.h"
#include "bid_list.h"
#include "inflation.h"

extern const uint32_t rt_site_bid_amount;

#define DISPLAYS 0xb74c4cu       /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au    /* s16: the player slot that has the turn */
#define WIDGET_CREATE 0x55f990u  /* thiscall on a Display, 18 args */
#define TO_CURRENCY 0x43f720u    /* thiscall on the number: (index, pounds array, count) */
#define ROUNDED 0x43f460u        /* thiscall on the number: (5), an s64 in edx:eax */
#define CASH_TEXT 0x441c10u      /* cdecl (buffer, 2000, low, high, 5) */
#define TEXT 0xde1f64u           /* the game's text buffer, 2000 bytes; its end is free (foreign.c, columns.c) */
#define SCRATCH (TEXT + 1960u)
#define POPUP_COLOUR 0xae31aau
#define ITEM_HIGHLIGHT 0xaebdecu
#define ITEM_TEXT 0xaebdeau

/* Adds one amount and gives it. Not above `last` (two sums at the cap of the fees with inflation): no item. */
static uint32_t item(int32_t pounds, uint32_t id, uint32_t popup, uint32_t last)
{
    uint8_t old[8];
    memcpy(old, g_mem + SCRATCH, sizeof old);
    wr32(g_mem, SCRATCH + 4, (uint32_t)pounds);
    Cpu saved = cpu;
    uint32_t a[3] = {0, SCRATCH + 4, 1}, five[1] = {5};
    cpu.ecx = SCRATCH;
    rt_callback(TO_CURRENCY, 3, a);
    /* The wrap of 0x43f720 knows the original's call by its return address, so this one scales here. */
    uint32_t amount = infl_list_amount(rd32(g_mem, SCRATCH));
    if (!bid_shown(amount, last)) {
        cpu = saved;
        memcpy(g_mem + SCRATCH, old, sizeof old);
        return last;
    }
    wr32(g_mem, SCRATCH, amount);
    cpu.ecx = SCRATCH;
    uint64_t rounded = rt_callback64(ROUNDED, 1, five);     /* rt_callback gives edx back as it was before the call */
    uint32_t t[5] = {TEXT, 2000, (uint32_t)rounded, (uint32_t)(rounded >> 32), 5};
    cpu = saved;
    rt_callback(CASH_TEXT, 5, t);
    cpu = saved;
    memcpy(g_mem + SCRATCH, old, sizeof old);
    uint32_t w[18] = {2, 0, 0, 0, 0, 0, 0, 0x10, rd16(g_mem, POPUP_COLOUR), rd16(g_mem, ITEM_HIGHLIGHT), 1, 1,
                      rd16(g_mem, ITEM_TEXT), TEXT, 0, id, amount, popup};
    cpu.ecx = rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
    rt_callback(WIDGET_CREATE, 18, w);
    cpu = saved;
    return amount;
}

/* The widget create wrap (display.c): before the original for the item 0x8ec339, gives 1 and keeps the item's id,
 * popup and index; after it, adds the amounts that follow. */
static struct { uint32_t id, popup; int index; } next;

int bid_list_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_bid_amount) return 0;
    next.id = rt_arg(15), next.popup = rt_arg(17), next.index = (int16_t)cpu.esi;
    return 1;
}

void bid_list_after(void)
{
    if (rt_unwinding) return;
    uint32_t id = next.id, popup = next.popup;
    int index = next.index;
    uint32_t last = 0;
    for (int i = 0; i < BID_EXTRA; i++)
        if (bid_extra[i].after == index) last = item(bid_extra[i].pounds, id, popup, last);
}

void o_00403760(void);

/* The popup place 0x403760, thiscall on an area (x out, y out), ret 8. An area: +0 x1, +8 x2, +0x208 the widgets,
 * +0x20e s16 the button. */
RT_WRAP(00403760, popup_place)
{
    uint32_t area = cpu.ecx, x = rt_arg(0), y = rt_arg(1);
    o_00403760();
    if (rt_unwinding || (int32_t)rd32(g_mem, y) >= 0) return;
    int16_t button = (int16_t)rd16(g_mem, area + 0x20e);
    if (button < 0) return;
    uint32_t w = rd32(g_mem, area + 0x208) + (uint32_t)button * 0x18cu;
    int width = (int32_t)rd32(g_mem, area + 8) - (int32_t)rd32(g_mem, area);
    int to = popup_beside((int32_t)rd32(g_mem, w + 0x10), (int32_t)rd32(g_mem, w + 0x18), width, (int)rt_screen_w);
    if (to < 0) return;
    wr32(g_mem, x, (uint32_t)to);
    wr32(g_mem, y, 0);
}
