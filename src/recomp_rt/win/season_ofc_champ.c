/* The Oceania club competition in its real form of each edition (0.7.4 slice 28, item C30, issue 193): the
 * OceaniaClubChamp object plays the chain of its year (season_club_chain.h, file oceania_club_champ). Research, sources
 * and decisions: docs/research/2026-12-02-concacaf-ofc.md.
 *
 * The class (OceaniaClubChamp, a League, vtable 0x96e018). The constructor 0x796fd0 loads a save (League::load 0x687b10
 * at 0x79706a) or sets +0x30 = -1, +0x2c = 2 and a stage array of 8 bytes (0x79707c..0x797090), +0x45 = 0, and the rules
 * (slot 35, set_up_rules 0x7979b0). start_new_season 0x797d60 frees the table, deletes the stages 0 to +0x30, steps
 * +0x40 (0x797dbe; one year in a season game, seasons.py), clears +0x30 and +0x45 and calls slot 35. update_for_date
 * 0x797b40 makes the groups on the start date (+0xb6, +0xb8) while +0x45 is 0, then runs League::update_for_date
 * 0x6847c0, which updates the stages 0 to +0x30 (0x6848df..0x684901), and once the object's own table is complete
 * (+0xdd, League::check_complete 0x689ad0) and every stage up to +0x30 is, calls slot 10 (advance_stage 0x797df0) while
 * +0x30 is below +0x2c - 1 (0x6849d1..0x6849e0), else ends the season (honours, slot 12 0x595160, and +0x4c).
 *
 * In a season with a chain:
 *   - set_up_rules also makes the chain's stages (season_chain_set_up);
 *   - update_for_date gives the object an own table with no club from 10 days before the first match (a table with no
 *     club is complete at once, 0x689b3d..0x689b66, as the own group of ItaCup in season_cup_engine.c), then League's
 *     update plays the stages; slot 10 is the chain's, slot 12 the final's;
 *   - the clubs are picked for each phase on its draw day: the clubs of the nations of the row by league, else by
 *     reputation, never a club that a stage of the edition already holds. Every nation of the rows has enough clubs in
 *     the databases of 2001 to 2025 (checked by the nation of each club), so a place is never open; the draw of a step
 *     with fewer clubs fails the format check (season_shape_fail);
 *   - the texts and staff records with a stage number (slots 18 and 17) take the final as the class's knockout (stage 1)
 *     and no other stage; the progress codes (slot 26) are not set;
 *   - the next edition starts on its own day, 25 days before its first match. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_club_chain_game.h"
#include "season_comps.h"
#include "season_con_champ.h"
#include "season_ofc_champ.h"
#include "season_shape.h"

#include <stdio.h>
#include <string.h>

#define FILE_NAME "oceania_club_champ"
#define VTABLE 0x96e018u
#define STAGES 0xcu
#define STAGE_NOW 0x30u
#define YEAR_AT 0x40u
#define TEAMS 0x3eu
#define DRAWN 0x45u
#define TABLE 0xb1u
#define FINISHED 0xddu
#define TABLE_ROW 0x3bu
#define STAGE_LIST 0xa7u                /* Cup_Stage: 6 bytes a club */
#define CUP_STAGE_VTABLE 0x969468u
#define CONT_OCEANIA 0x9cfa18u

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

int season_ofc_champ_is(uint32_t obj) { return readable(obj) && rd32(g_mem, obj) == VTABLE; }

static const SeasonChain *chain(uint32_t obj)
{
    return season_ofc_champ_is(obj) ? season_chain_for(obj, FILE_NAME) : NULL;
}

static const SeasonChain *playing(uint32_t obj)
{
    return season_ofc_champ_is(obj) ? season_chain_playing(obj, FILE_NAME) : NULL;
}

static int listed(const uint32_t *c, int n, uint32_t club)
{
    for (int i = 0; i < n; i++)
        if (c[i] == club) return 1;
    return 0;
}

/* The clubs of the stages made so far. */
static int played(uint32_t obj, uint32_t *out, int max)
{
    uint32_t arr = rd32(g_mem, obj + STAGES);
    int32_t now = (int32_t)rd32(g_mem, obj + STAGE_NOW);
    int n = 0;
    for (int32_t i = 0; readable(arr) && i <= now && i < CHAIN_STAGES; i++) {
        uint32_t st = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (!readable(st)) continue;
        int cup = rd32(g_mem, st) == CUP_STAGE_VTABLE, teams = (int16_t)rd16(g_mem, st + TEAMS);
        uint32_t list = rd32(g_mem, st + (cup ? STAGE_LIST : TABLE));
        for (int t = 0; readable(list) && t < teams && n < max; t++) {
            uint32_t club = rd32(g_mem, list + (cup ? 6u : TABLE_ROW) * (uint32_t)t);
            if (readable(club) && !listed(out, n, club)) out[n++] = club;
        }
    }
    return n;
}

/* The club list of the chain for the phases that are not drawn yet (season_club_chain_game.c collect). */
int season_ofc_champ_list(uint32_t obj, const SeasonChain *c, int phase, uint32_t *out)
{
    uint32_t used[2 * CHAIN_CLUBS];
    int un = played(obj, used, CHAIN_CLUBS), n = season_chain_list(c), year = (int16_t)rd16(g_mem, obj + YEAR_AT);
    memset(out, 0, sizeof out[0] * CHAIN_CLUBS);
    for (int ph = c->phases - 1; ph >= phase; ph--)
        for (int k = c->steps[ph] - 1; k >= 0; k--) {
            const ChainStep *s = &c->step[ph][k];
            int at = season_chain_list_at(c, ph, k);
            for (int i = 0; i < s->srcs; i++) {
                if (s->src[i].kind != 'n') continue;
                uint32_t nation = season_chain_nation(s->src[i].nation);
                for (int j = 0; j < s->src[i].count && at < n; j++, at++) {
                    uint32_t club = nation ? season_club_next_of_nation(nation, used, un) : 0;
                    if (club && un < 2 * CHAIN_CLUBS) out[at] = used[un++] = club;
                    else if (ph == phase)
                        fprintf(stderr, "recomp: oceania champions %d: no club for a place of %s\n", year, s->src[i].nation);
                }
            }
        }
    return n;
}

void o_007979b0(void);
void o_00797b40(void);
void o_00797df0(void);
void o_00797a90(void);
void o_007976b0(void);
void o_007987a0(void);

/* set_up_rules, slot 35, thiscall () ret 0, returns 1 (0x797a75). */
RT_WRAP(007979b0, ofc_champ_rules)
{
    uint32_t obj = cpu.ecx;
    o_007979b0();
    if (rt_unwinding || !season_ofc_champ_is(obj) || !season_chain_on()) return;
    Cpu saved = cpu;
    const SeasonChain *c = chain(obj);
    season_chain_set_up(obj, c, 2);
    if (rt_unwinding) return;
    if (c) {
        char form[CHAIN_FORM_MAX];
        season_chain_form(c, form, sizeof form);
        season_shape_form(obj, season_chain_year(obj), form);
    }
    cpu = saved;
}

/* update_for_date, slot 5, thiscall (Date *today, int full) ret 8, returns a byte. */
RT_WRAP(00797b40, ofc_champ_update)
{
    uint32_t obj = cpu.ecx;
    if (season_ofc_champ_is(obj) && season_chain_on()) {
        Cpu saved = cpu;
        season_chain_start(obj, FILE_NAME);
        if (rt_unwinding) return;
        cpu = saved;
    }
    const SeasonChain *c = playing(obj);
    if (!c) {
        o_00797b40();
        return;
    }
    if (season_chain_today() < season_chain_first_day(FILE_NAME, (int16_t)rd16(g_mem, obj + YEAR_AT)) - 10) {
        rt_ret_stdcall(0, 2);                                   /* as 0x797bd1 */
        return;
    }
    /* start_new_season clears +0x45 and keeps the block of a table with no club (the free of 0x687970 leaves at
     * 0x68799a for fewer than one club), and a load gives such a table no block. */
    if (!readable(rd32(g_mem, obj + TABLE))) {
        Cpu saved = cpu;
        uint32_t a[1] = {TABLE_ROW};
        uint32_t t = rt_callback(0x944e46u, 1, a);
        if (rt_unwinding) return;
        cpu = saved;
        if (!readable(t)) return;
        memset(g_mem + t, 0, TABLE_ROW);
        wr32(g_mem, obj + TABLE, t);
        wr16(g_mem, obj + TEAMS, 0);
    }
    if (!rd32(g_mem, obj + DRAWN)) {
        wr32(g_mem, obj + DRAWN, 1);
        wr32(g_mem, obj + FINISHED, 0);                         /* +0xdd, set by check_complete (0x689c06) */
    }
    rt_jump(0x6847c0u);
}

/* advance_stage, slot 10, thiscall () ret 0. */
RT_WRAP(00797df0, ofc_champ_advance)
{
    const SeasonChain *c = playing(cpu.ecx);
    if (!c) {
        o_00797df0();
        return;
    }
    season_chain_advance(cpu.ecx, c);
    if (!rt_unwinding) rt_ret_cdecl(0);
}

uint32_t season_ofc_champ_final(uint32_t obj)
{
    const SeasonChain *c = playing(obj);
    return c ? season_chain_last(obj, c) : 0;
}

/* A chain whose draw failed ends with the stages it made (season_club_chain_game.c failed), and slot 1, which 0x595160
 * jumps through, is empty or a step of the chain. An edition of the class in a game with chains (an older save) has its
 * clubs in the object's own table (+0x3e; the table of a chain edition has none) and its knockout in slot 1 (0x798050,
 * called at 0x797e72). */
int season_ofc_champ_no_winner(uint32_t obj)
{
    if (!chain(obj) || season_ofc_champ_final(obj)) return 0;
    uint32_t arr = rd32(g_mem, obj + STAGES), st = 0;
    if ((int16_t)rd16(g_mem, obj + TEAMS) > 0 && readable(arr) && (int32_t)rd32(g_mem, obj + STAGE_NOW) >= 1)
        st = rd32(g_mem, arr + 4);
    return !readable(st) || rd32(g_mem, st) != CUP_STAGE_VTABLE;
}

/* update_staff_records_for_status, slot 17, thiscall (club, outcome, stage, ...) ret 0x18: the final is stage 1. */
RT_WRAP(00797a90, ofc_champ_staff)
{
    const SeasonChain *c = playing(cpu.ecx);
    if (c && (int)(rt_arg(2) & 0xffu) != c->stages - 1) {
        rt_ret_stdcall(0, 6);
        return;
    }
    if (c) wr32(g_mem, cpu.esp + 12u, (rt_arg(2) & ~0xffu) | 1u);
    o_00797a90();
}

/* build_fate_news_text, slot 18, thiscall (club, fate, stage, ...) ret 0x28. */
RT_WRAP(007976b0, ofc_champ_fate)
{
    const SeasonChain *c = playing(cpu.ecx);
    if (c && (int)(rt_arg(2) & 0xffu) != c->stages - 1) {
        rt_jump(0x48c6d0u);
        return;
    }
    if (c) wr32(g_mem, cpu.esp + 12u, (rt_arg(2) & ~0xffu) | 1u);
    o_007976b0();
}

/* set_club_progress, slot 26, thiscall (club, stage, current, best, worst) ret 0x14. */
RT_WRAP(007987a0, ofc_champ_progress)
{
    if (playing(cpu.ecx)) {
        rt_ret_stdcall(0, 5);
        return;
    }
    o_007987a0();
}
