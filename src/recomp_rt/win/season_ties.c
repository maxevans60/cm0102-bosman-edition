/* The tie rules of a cup round by season (0.7.4 slice 7, issues 223 and 224, decision L11; season_tie_rules.h). */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_nl.h"
#include "season_rules.h"
#include "season_tie_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_TABLE 0xadadfcu            /* Comp **, one slot per competition record id */
#define COMP_SLOTS 0xadadf8u            /* the slot count of COMP_TABLE (season_divisions.c) */
#define CUP_STAGE_VTABLE 0x00969468u    /* Cup_Stage, set at 0x522e80 */
#define COMP_RECORD 0x04u               /* the competition record */
#define COMP_YEAR 0x40u                 /* s16 */
#define CUP_ROUNDS 0x3cu                /* s16: the round count */
#define CUP_ROUND_TABLE 0xa3u           /* the round records */
#define ROUND_SIZE 0x68u
#define ROUND_CODE 0x07u                /* s16: 150 the final, 130 the semi-finals */
#define FINAL_CODE 150
#define ROUND_FIRST 0x0du
#define ROUND_DECIDING 0x0fu
#define ROUND_SECOND 0x11u
#define ROUND_REPLAYS 0x20u
#define ROUND_LEGS 0x21u

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int logging(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_SEASON_TIES_LOG") && *getenv("RECOMP_SEASON_TIES_LOG");
    return on;
}

static int active(void)
{
    /* No rules table: nothing is known, and the base game stays the original (L2), as season_comps_def_held. */
    return season_code_on() && !season_tie_rules_off() && season_rules_count() &&
           (season_start_year() != SEASON_FIRST_YEAR || season_changing_rules());
}

uint32_t season_ties_competition(uint32_t obj, const char **file)
{
    *file = "?";
    if (!readable(obj)) return 0;
    if (rd32(g_mem, obj) != CUP_STAGE_VTABLE) {
        *file = season_change_file(obj);
        return strcmp(*file, "?") ? obj : 0;
    }
    /* A knockout stage: season_change_file gives the class "cup_stage". */
    uint32_t rec = rd32(g_mem, obj + COMP_RECORD), table = rd32(g_mem, COMP_TABLE);
    int32_t slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    if (!readable(rec) || !readable(table) || slots <= 0) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec);
    if (id < 0 || id >= slots) return 0;
    uint32_t parent = rd32(g_mem, table + 4u * (uint32_t)id);
    if (!readable(parent) || parent == obj || rd32(g_mem, parent) == CUP_STAGE_VTABLE ||
        rd32(g_mem, parent + COMP_RECORD) != rec)
        return 0;
    *file = season_change_file(parent);
    return strcmp(*file, "?") ? parent : 0;
}

static const char *golden_word(int g)
{
    return g == SEASON_TIE_NONE ? "none" : g == SEASON_TIE_SILVER ? "silver goal, played as full extra time" :
           g == SEASON_TIE_GOLDEN ? "golden" : g == SEASON_TIE_SET ? "golden, set" : "kept";
}

void season_ties_round(uint32_t cup, int round)
{
    if (!active() || !readable(cup)) return;
    int rounds = (int16_t)rd16(g_mem, cup + CUP_ROUNDS);
    uint32_t table = rd32(g_mem, cup + CUP_ROUND_TABLE);
    if (round < 0 || round >= rounds || rounds > 64 || !readable(table)) return;
    const char *file;
    uint32_t comp = season_ties_competition(cup, &file);
    if (!comp) return;
    if (season_gold_cup_of(comp)) file = "gold_cup";  /* one class with the Copa America, its own tie rules */
    int season = season_rule_year((int16_t)rd16(g_mem, comp + COMP_YEAR));
    int golden = season_tie_golden(file, season), away = season_tie_away(file, season);
    int no_et = season_tie_single_no_et(file, season);
    uint32_t r = table + ROUND_SIZE * (uint32_t)round;
    int last = (int16_t)rd16(g_mem, r + ROUND_CODE) == FINAL_CODE && g_mem[r + ROUND_LEGS] == 2
                   ? season_tie_final(file, season) : SEASON_TIE_FINAL_AS_ROUNDS;
    if (golden == SEASON_TIE_KEEP && last == SEASON_TIE_FINAL_AS_ROUNDS && away == SEASON_TIE_KEEP && !no_et) return;
    uint16_t first = (uint16_t)rd16(g_mem, r + ROUND_FIRST), deciding = (uint16_t)rd16(g_mem, r + ROUND_DECIDING);
    uint16_t second = (uint16_t)rd16(g_mem, r + ROUND_SECOND);
    uint16_t f = first, d = deciding, s = second;
    int legs = g_mem[r + ROUND_LEGS];
    /* +0x11 is read only for a second replay (+0x20 above 1, 0x51aa26) or the play-off after a level two-leg tie
     * whose deciding match has no penalties (0x51ac80, 0x51ae44). */
    int second_used = g_mem[r + ROUND_REPLAYS] > 1 || (legs == 2 && !(deciding & 0x1u));
    season_tie_final_rule(last, &away, &d);         /* a final of two legs (M8) */
    int changed = season_tie_round(golden, away, legs, second_used, &f, &d, &s) || d != deciding;
    /* Penalties after 90 minutes: the extra time bit goes, the penalties bit stays (0x51c1c9). */
    if (no_et && legs == 1 && (f & SEASON_TIE_FLAG_EXTRA_TIME)) f &= (uint16_t)~SEASON_TIE_FLAG_EXTRA_TIME, changed = 1;
    if (!changed) {
        /* Test log, RECOMP_SEASON_TIES_LOG=1: a round whose words already hold the rules, once per round and season. */
        static struct { uint32_t r; int season; } seen[512];
        static int nseen;
        int known = 0;
        for (int i = 0; i < nseen && !known; i++) known = seen[i].r == r && seen[i].season == season;
        if (!known && logging() && nseen < (int)(sizeof seen / sizeof seen[0])) {
            seen[nseen].r = r;
            seen[nseen++].season = season;
            fprintf(stderr, "recomp: ties: %s %d/%02d round %d (code %d, %d leg%s): flags %04x %04x %04x kept\n", file,
                    season, (season + 1) % 100, round, (int16_t)rd16(g_mem, r + ROUND_CODE), legs, legs == 2 ? "s" : "",
                    first, deciding, second);
        }
        return;
    }
    wr16(g_mem, r + ROUND_FIRST, f);
    wr16(g_mem, r + ROUND_DECIDING, d);
    wr16(g_mem, r + ROUND_SECOND, s);
    fprintf(stderr, "recomp: ties: %s %d/%02d round %d (code %d, %d leg%s): flags %04x %04x %04x -> %04x %04x %04x "
            "(golden goal %s, away goals %s)\n", file, season, (season + 1) % 100, round,
            (int16_t)rd16(g_mem, r + ROUND_CODE), legs, legs == 2 ? "s" : "", first, deciding, second, f, d, s,
            golden_word(golden), away == SEASON_TIE_AWAY_NO ? "off" : away == SEASON_TIE_AWAY_YES ? "on" : "kept");
}
