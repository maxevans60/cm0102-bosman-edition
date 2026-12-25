/* Clean sheets in a goalkeeper's statistics (0.8.0 slice 21, issue 104; option clean_sheets, off). */
#include "win.h"
#include "options.h"
#include "real_players.h"
#include "player_log.h"

#include <stdio.h>

#define STATS 0xb74350u             /* the player stats object: +4 the records, +0x30 the table by player id */
#define CON 3u                      /* field codes */
#define CS 0x12u
#define SEASON_OF 0x669950u         /* cdecl (club): the season that 0x7c5fe0 and 0x7c3e40 write, s16 */
#define IN_PROFILE 0x875959u        /* the return addresses of the calls of 0x7c2750 in 0x870700 and 0x885820 */
#define IN_HISTORY 0x886e27u

static const uint8_t columns[] = {1, 3, CS, 5, 0xc, 0xd, 0xe, 0xf, 0x11, 0xff};

uint32_t rt_keeper_columns(uint32_t original)
{
    static uint32_t at;
    if (!options_bool(OPT_CLEAN_SHEETS)) return original;
    if (!at) {
        at = win_static_alloc(sizeof columns);
        for (uint32_t i = 0; i < sizeof columns; i++) wr8(g_mem, at + i, columns[i]);
    }
    return at;
}

void rt_clean_sheet(uint32_t data, uint32_t category, uint32_t index, uint32_t entry, uint32_t against)
{
    if (!data || rd8(g_mem, data + 0xf) != 20 || !options_bool(OPT_CLEAN_SHEETS)) return;
    int whole = index <= 10 && (int8_t)rd8(g_mem, entry + 0x30) < 0 && (int8_t)rd8(g_mem, entry + 0x34) < 0;
    clean_sheet_match(rd32(g_mem, data), (int8_t)category, whole && !against);
}

/* The stats record of the running season, as 0x7c3920 finds it, or 0. */
static uint32_t record_of(uint32_t player, int category)
{
    uint32_t stats = rd32(g_mem, STATS);
    if (!stats) return 0;
    int32_t k = (int32_t)rd32(g_mem, rd32(g_mem, stats + 0x30) + player * 0x27u + 4u * (uint32_t)(category - 1));
    return k < 0 ? 0 : rd32(g_mem, stats + 4) + (uint32_t)k * 0x20u;
}

/* The season of a club's stats rows now. */
static uint32_t season_of(uint32_t club)
{
    Cpu saved = cpu;
    uint32_t season = rt_callback(SEASON_OF, 1, &club) & 0xffff;
    cpu = saved;
    return season;
}

/* Puts the count into a cell that was formatted as Con; -1 is "-". */
static void put_count(uint32_t text, int32_t count)
{
    uint8_t c = text ? rd8(g_mem, text) : 0;
    if (c < '0' || c > '9') return;
    if (count < 0) win_put_str(text, "-", 12);
    else snprintf((char *)g_mem + text, 12, "%d", (int)count);
}

/* The clean sheets of a row of the career history of 0x2b bytes: the season +0, the club +2, the record +6, the
 * category * 8 at +0x2a (0x7c3e40). */
static int32_t row_count(uint32_t staff, uint32_t row)
{
    uint32_t data = staff ? rd32(g_mem, staff + 0x61) : 0, record = row + 6, apps = rd8(g_mem, record);
    if (!apps) return 0;
    if (!data) return -1;
    uint32_t player = rd32(g_mem, data), club = rd32(g_mem, row + 2), own = rd32(g_mem, staff + 0x39);
    int category = rd8(g_mem, row + 0x2a) >> 3;
    uint32_t now = category >= 1 && category <= PLAYER_LOG_CATEGORIES ? record_of(player, category) : 0;
    CleanSheetLive live = {0, 0, -1};
    const CleanSheetLive *part = NULL;
    if (now && rd8(g_mem, now) && club == (own ? rd32(g_mem, own) : 0xffffffffu) &&
        rd16(g_mem, row) == season_of(own)) {
        live = (CleanSheetLive){rd8(g_mem, now), rd32(g_mem, now + 0x1c), clean_sheet_now(player, category, rd8(g_mem, now))};
        part = &live;
    }
    return clean_sheet_history(player, category, rd16(g_mem, row), club, apps, rd32(g_mem, record + 0x1c), part);
}

void o_007c1b20(void);
void o_007c25b0(void);
void o_007c2750(void);
void o_007c3060(void);
void o_007c5fe0(void);
void o_007c6650(void);

/* stdcall (field, text, size): the label of a column. */
RT_WRAP(007c1b20, stats_field_label)
{
    if ((rt_arg(0) & 0xff) != CS) {
        o_007c1b20();
        return;
    }
    win_put_str(rt_arg(1), "CS", rt_arg(2));
    rt_ret_stdcall(1, 3);
}

/* thiscall (player data, category, field, text, ...), ret 0x20: a cell of the running season. */
RT_WRAP(007c25b0, stats_cell)
{
    if ((rt_arg(2) & 0xff) != CS) {
        o_007c25b0();
        return;
    }
    uint32_t data = rt_arg(0), text = rt_arg(3);
    int category = (int8_t)rt_arg(1);
    wr32(g_mem, cpu.esp + 4 + 4 * 2, CON);
    o_007c25b0();
    if (rt_unwinding || !data) return;
    uint32_t now = category >= 1 && category <= PLAYER_LOG_CATEGORIES ? record_of(rd32(g_mem, data), category) : 0;
    put_count(text, now ? clean_sheet_now(rd32(g_mem, data), category, rd8(g_mem, now)) : 0);
}

/* thiscall (record, field, text, ...), ret 0x1c: a row of the career history. The staff record is in the frame. */
RT_WRAP(007c2750, stats_record)
{
    if ((rt_arg(1) & 0xff) != CS) {
        o_007c2750();
        return;
    }
    uint32_t ret = rd32(g_mem, cpu.esp), frame = cpu.esp + 0x20, record = rt_arg(0), text = rt_arg(2);
    uint32_t staff = ret == IN_PROFILE ? rd32(g_mem, frame + 0x20) : ret == IN_HISTORY ? rd32(g_mem, frame + 0x1c) : 0;
    int32_t count = row_count(staff, record - 6);
    wr32(g_mem, cpu.esp + 4 + 4 * 1, CON);
    o_007c2750();
    if (!rt_unwinding) put_count(text, count);
}

/* thiscall (totals, field, text, ...), ret 0x1c: the total of the history. */
RT_WRAP(007c3060, stats_totals)
{
    if ((rt_arg(1) & 0xff) != CS) {
        o_007c3060();
        return;
    }
    uint32_t frame = cpu.esp + 0x20, staff = rd32(g_mem, frame + 0x1c), table = rd32(g_mem, frame + 0x54);
    uint32_t text = rt_arg(2);
    int32_t rows = (int32_t)rd32(g_mem, frame + 0x20), count = 0;
    for (int32_t i = 0; i < rows && count >= 0; i += 6) {
        int32_t n = row_count(staff, table + (uint32_t)(i + 5) * 0x2bu);
        count = n < 0 ? -1 : count + n;
    }
    wr32(g_mem, cpu.esp + 4 + 4 * 1, CON);
    o_007c3060();
    if (!rt_unwinding) put_count(text, count);
}

/* PlayerStats::archive_player_stats, thiscall (staff, ...), ret 0x18: the records of the running season go to the
 * history, and so do our counts. */
RT_WRAP(007c5fe0, stats_archive)
{
    uint32_t staff = rt_arg(0), data = staff ? rd32(g_mem, staff + 0x61) : 0;
    uint32_t player = data ? rd32(g_mem, data) : 0, club = 0, season = 0;
    uint32_t apps[PLAYER_LOG_CATEGORIES + 1], minutes[PLAYER_LOG_CATEGORIES + 1];
    int any = 0, has[PLAYER_LOG_CATEGORIES + 1] = {0};
    for (int c = 1; data && c <= PLAYER_LOG_CATEGORIES; c++) {
        uint32_t r = clean_sheet_counted(player, c) ? record_of(player, c) : 0;
        if (!r) continue;
        any = has[c] = 1;
        apps[c] = rd8(g_mem, r);
        minutes[c] = rd32(g_mem, r + 0x1c);
    }
    if (any) {
        club = rd32(g_mem, staff + 0x39);
        season = season_of(club);
        club = club ? rd32(g_mem, club) : 0xffffffffu;
    }
    o_007c5fe0();
    if (rt_unwinding) return;
    for (int c = 1; any && c <= PLAYER_LOG_CATEGORIES; c++)
        if (has[c]) clean_sheet_archive(player, c, season, club, apps[c], minutes[c]);
}

/* PlayerStats::reset_player, thiscall (staff), ret 4: the records of a player go, for his retirement 0x7a59e0 and for
 * the new player who takes his place 0x7abac0. */
RT_WRAP(007c6650, stats_reset)
{
    uint32_t staff = rt_arg(0), data = staff ? rd32(g_mem, staff + 0x61) : 0;
    if (staff) real_players_forget(rd32(g_mem, staff));
    if (data && player_log_needed()) player_log_forget(rd32(g_mem, data), rd32(g_mem, staff));
    o_007c6650();
}
