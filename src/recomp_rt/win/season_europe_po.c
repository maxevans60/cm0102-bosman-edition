/* The European play-off shape in the game (0.7.4 slice 3; season_europe_po.h, plan season_europe_po_plan.c). */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_europe_po.h"
#include "season_best_of_three.h"
#include "season_names.h"
#include "season_ned_playoff_plan.h"
#include "season_playoffs.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_uefa.h"
#include "season_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define F_EMPTY 0x005a8f60u             /* advance_stage of a class with no stages */
#define F_BASE_RESULT 0x00686940u       /* League +0x44, base */
#define F_ENG_ROUNDS 0x00571980u        /* EngFirst +0x3c (stage, &rounds, &name, flag), thiscall: reads only the year */
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u      /* Cup::set_up_round, thiscall (round) */
#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define CUP_STAGE_VTABLE 0x00969468u    /* Cup_Stage (0x522e80) */
#define COMP_RECORDS 0x00ae23d0u        /* the competition records, 0x6b bytes each, the name at +4 */
#define GAME_DATE 0x00ae2c90u           /* s16 day of the year, +2 s16 year */
#define SEEDING 0x00de1f58u             /* the Uefa_Seeding object (this of 0x9035a0) */
#define ENTRIES 0x00b63d60u             /* the league table entries */
#define ENTRY_COUNT 35

#define COMP_RECORD 4u
#define COMP_STAGES 0x0cu
#define COMP_STAGE_COUNT 0x2cu          /* s32 */
#define COMP_STAGE_NOW 0x30u            /* s32, -1 before the first stage */
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u
#define CUP_ROUNDS 0x3cu                /* s16: the rounds of a stage */
#define CUP_LIST 0xa7u                  /* 6 bytes an entry: +0 the club, +5 its fate (1 the winner) */
#define CUP_COMPLETE 0xb1u              /* Cup::check_complete 0x521e00 */
#define ROW_SIZE 0x3bu
#define ROUND_SIZE 0x68u
#define CLUB_NAME 4u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u             /* the record of the club's division (0x68aa58) */
#define CLUB_LAST_PLACE 0x5fu           /* s8, stored by 0x68aa30 at 0x68aa6d */
#define CLUB_UEFA_COMP 0x1dbu           /* the record id of the club's UEFA competition, -1 for none (Uefa_Seeding) */
#define CLUB_UEFA_CODE 0x1dfu           /* its entry code */

#define ID_SEMI 0x82                    /* EngFirst's semi-final (0x572af3) */
#define ID_FINAL 0x96                   /* EngFirst's final (0x572b6e) */
#define LEG_GAP 3                       /* days between two legs: a free day before the next draw (season_ned_playoff.c) */
#define CUP_WAIT 21                     /* the draw waits for the cup final while more days are left to the season change */
#define MAX_FORMS 16
#define MAX_WINNERS 16

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + CLUB_NAME) : "?"; }

/* ---- The forms ---- */

static struct { const char *file; SeasonEuropeFormFn fn; } forms[MAX_FORMS];
static int form_count;

void season_europe_po_register(const char *file, SeasonEuropeFormFn fn)
{
    if (form_count < MAX_FORMS && file && fn) forms[form_count].file = file, forms[form_count++].fn = fn;
}

static int on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_EUROPE_PO") && !strcmp(getenv("RECOMP_EUROPE_PO"), "off");
    return !off && season_sizes_on() && season_game_changes() && season_rules_count();
}

static int plain(uint32_t obj)
{
    uint32_t vt = readable(obj) ? rd32(g_mem, obj) : 0;
    return readable(vt) && rd32(g_mem, vt + 0x28) == F_EMPTY && rd32(g_mem, vt + 0x44) == F_BASE_RESULT;
}

static SeasonEuropeFormFn form_fn(uint32_t obj, const char **file)
{
    const char *f = season_change_file(obj);
    for (int i = 0; f && i < form_count; i++)
        if (!strcmp(forms[i].file, f)) {
            if (file) *file = f;
            return forms[i].fn;
        }
    return NULL;
}

/* 1 and the form and row season of a league of the shape in its edition now. */
static int form_now(uint32_t obj, SeasonEuropeForm *f, int *season)
{
    const char *file = "";
    SeasonEuropeFormFn fn = on() && plain(obj) ? form_fn(obj, &file) : NULL;
    if (!fn) return 0;
    *season = season_sizes_row_season(obj, file);
    return *season >= 0 && fn(*season, f) && season_europe_po_valid(f);
}

/* 1 when the rules step gave the edition its stages (fewer when a bracket could not be made, build). */
static int live(uint32_t obj, SeasonEuropeForm *f, int *season)
{
    int32_t count = form_now(obj, f, season) ? (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) : 0;
    return count >= 1 && count <= f->brackets && readable(rd32(g_mem, obj + COMP_STAGES));
}

/* ---- The rules step ---- */

void season_europe_po_rules(uint32_t obj)
{
    const char *file = "";
    if (!on() || !plain(obj) || !form_fn(obj, &file)) return;
    SeasonEuropeForm f;
    int season = -1, has = form_now(obj, &f, &season);
    int32_t count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!has) {
        if (count > 0 && count <= SEASON_EUROPE_PO_MAX_BRACKETS) {
            for (int b = 0; readable(arr) && b < count; b++) wr32(g_mem, arr + 4u * (uint32_t)b, 0);
            wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
            wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
        }
        return;
    }
    /* A new array of every slot each edition: one that another kind made (season_playoffs_rules gives one slot) or a
     * load sized from the saved count would be too small for a later season's brackets. */
    arr = season_sizes_game_malloc(4u * SEASON_EUROPE_PO_MAX_BRACKETS);
    if (!arr) return;
    memset(g_mem + arr, 0, 4u * SEASON_EUROPE_PO_MAX_BRACKETS);
    wr32(g_mem, obj + COMP_STAGES, arr);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)f.brackets);
    wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
    season_shape_europe(obj, season, season_europe_po_clubs(&f));
}

/* ---- The brackets ---- */

/* The bracket number of a stage object of this edition, or -1. */
static int bracket_of(uint32_t obj, uint32_t stage, int brackets)
{
    if (!readable(stage) || rd32(g_mem, stage) != CUP_STAGE_VTABLE ||
        rd32(g_mem, stage + COMP_RECORD) != rd32(g_mem, obj + COMP_RECORD) ||
        rd16(g_mem, stage + COMP_YEAR) != rd16(g_mem, obj + COMP_YEAR))
        return -1;
    /* A load gives the array only +0x2c slots when the constructor left none (0x688e44..0x688e5b). */
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    int32_t count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    for (int b = 0; readable(arr) && b < brackets && b < count; b++)
        if (rd32(g_mem, arr + 4u * (uint32_t)b) == stage) return b;
    return -1;
}

static int row_count(uint32_t obj)
{
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    return n > 0 && n <= SEASON_EUROPE_PO_MAX_ROWS ? n : 0;
}

static uint32_t row_club(uint32_t obj, int i)
{
    uint32_t table = rd32(g_mem, obj + COMP_TABLE);
    return readable(table) && i >= 0 && i < row_count(obj) ? rd32(g_mem, table + (uint32_t)i * ROW_SIZE) : 0;
}

static int row_of(uint32_t obj, uint32_t club)
{
    for (int i = 0; club && i < row_count(obj); i++)
        if (row_club(obj, i) == club) return i;
    return -1;
}

/* The round table of a bracket from EngFirst's (two rounds: a two-leg semi-final and a one-match final). */
static uint32_t round_table(uint32_t obj, const SeasonEuropeBracket *k, int *rounds, int best_of_three)
{
    uint32_t outs = season_sizes_game_malloc(8);
    if (!outs) return 0;
    uint32_t ra[4] = {0, outs, outs + 4, 0};
    uint32_t eng = call_this(F_ENG_ROUNDS, obj, 4, ra);
    int eng_rounds = (int16_t)rd16(g_mem, outs);
    season_sizes_game_free(outs);
    if (rt_unwinding) return 0;
    *rounds = k->clubs == 4 ? 2 : 1;
    uint32_t table = readable(eng) && eng_rounds == 2 ? season_sizes_game_malloc((uint32_t)*rounds * ROUND_SIZE) : 0;
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, obj + COMP_YEAR);
    uint32_t semi = eng, final = eng + ROUND_SIZE;
    for (int r = 0; table && r < *rounds; r++) {
        int last = r == *rounds - 1, legs = last ? k->final_legs : k->legs;
        uint32_t t = table + (uint32_t)r * ROUND_SIZE;
        memcpy(g_mem + t, g_mem + (legs == 2 ? semi : final), ROUND_SIZE);
        wr16(g_mem, t + 0x07, last ? ID_FINAL : ID_SEMI);
        wr16(g_mem, t + 0x09, (uint16_t)r);
        wr16(g_mem, t + 0x18, (uint16_t)(last ? 2 : 4));
        wr16(g_mem, t + 0x1a, (uint16_t)(last ? 1 : 2));
        wr16(g_mem, t + 0x1c, (uint16_t)(r == 0 ? k->clubs : 0));
        wr16(g_mem, t + 0x1e, 0);
        /* Fixed pairs in both rounds. */
        wr16(g_mem, t + 0x0d, rd16(g_mem, t + 0x0d) | 0x200u);
        g_mem[t + 0x0b] &= (uint8_t)~0x09u;
        if (legs == 2) {
            g_mem[t + 0x21] = 2;
            g_mem[t + 0x22] = LEG_GAP;
        }
        if (legs == 2 && best_of_three) {
            wr16(g_mem, t + 0x0f, SEASON_BEST3_DECIDING);
            wr16(g_mem, t + 0x11, SEASON_BEST3_THIRD);
        }
    }
    season_sizes_game_free(eng);
    if (!table || rt_unwinding) return rt_unwinding ? 0 : table;
    /* From today: the first round drawn tomorrow and played two days later; the final drawn the day after the last
     * semi-final match and played three days later; all at the clubs' grounds (venue 0). */
    int match0 = 3, after = match0 + (k->clubs == 4 && k->legs == 2 ? LEG_GAP : 0);
    season_playoffs_round_dates(table, 0, 1, match0, *rounds == 1 ? 2u : 1u, 0, year);
    if (*rounds == 2 && !rt_unwinding) season_playoffs_round_dates(table, 1, after + 1, after + 4, 2u, 0, year);
    return rt_unwinding ? 0 : table;
}

/* One bracket's Cup_Stage in slot b; clubs[] best placed first. */
static uint32_t build_bracket(uint32_t obj, int b, const SeasonEuropeBracket *k, const uint32_t clubs[], int best_of_three)
{
    int rounds = 0, order[SEASON_EUROPE_PO_MAX_CLUBS];
    uint32_t table = round_table(obj, k, &rounds, best_of_three);
    uint32_t list = table ? season_sizes_game_malloc(4u * (uint32_t)k->clubs) : 0;
    if (!list) {
        season_sizes_game_free(table);
        return 0;
    }
    season_europe_po_order(k->clubs, k->clubs == 2 ? k->final_legs : k->legs, order);
    for (int i = 0; i < k->clubs; i++) wr32(g_mem, list + 4u * (uint32_t)i, clubs[order[i]]);
    uint32_t size[1] = {0xb2};
    uint32_t stage = call_cdecl(F_NEW, 1, size);
    if (rt_unwinding || !readable(stage)) {
        season_sizes_game_free(list);
        season_sizes_game_free(table);
        return 0;
    }
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, obj + COMP_YEAR);
    uint32_t args[15] = {obj, (uint32_t)k->clubs, list, (uint32_t)rounds, rd32(g_mem, obj + COMP_RECORD), table, year,
                         (uint32_t)b, 1, 0xa0, 0x14, 0, 0, 0, 0};       /* as season_playoffs.c build_stage */
    call_this(F_CUP_STAGE, stage, 15, args);
    if (rt_unwinding) return 0;
    wr32(g_mem, rd32(g_mem, obj + COMP_STAGES) + 4u * (uint32_t)b, stage);
    season_sizes_game_free(list);
    season_sizes_game_free(table);
    uint32_t r0[1] = {0};
    call_this(F_SET_UP_ROUND, stage, 1, r0);
    return rt_unwinding ? 0 : stage;
}

/* The days from today to the update day of the league's entry (+0x15 of its league table entry, the day of the season
 * change, compared at 0x5d5bc8), or -1 when it has none. */
static int days_to_change(uint32_t obj)
{
    uint32_t buf[256];
    for (int e = 0; e < ENTRY_COUNT; e++) {
        int n = season_change_entry_comps(e, buf, 256);
        for (int i = 0; i < n; i++) {
            if (buf[i] != obj) continue;
            int upd = (int16_t)rd16(g_mem, ENTRIES + 0x48u * (uint32_t)e + 0x15u), today = (int16_t)rd16(g_mem, GAME_DATE);
            if (upd < 0 || upd > 366) return -1;
            /* Past the update day within the wait of season_playoffs_hold: the change is due now. */
            if (today >= upd && today - upd <= SEASON_PLAYOFFS_WAIT_DAYS) return 0;
            int y = (int16_t)rd16(g_mem, GAME_DATE + 2), len = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0 ? 366 : 365;
            return upd >= today ? upd - today : upd + len - today;
        }
    }
    return -1;
}

/* The draw waits for this season's cup final while more than CUP_WAIT days are left to the season change. 1 when it
 * goes on; *cup and *runner_up get the final's clubs (0 when not known). */
static int cup_ready(uint32_t obj, uint32_t nation, uint32_t *cup, uint32_t *runner_up, int *final)
{
    *final = season_uefa_cup_final_clubs(nation, cup, runner_up);
    if (rt_unwinding) return 0;
    return *final != 0 || days_to_change(obj) <= CUP_WAIT;
}

/* No play-off this season: the season closes with the table (0x6849d1). */
static void none(uint32_t obj, const char *why)
{
    wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
    wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
    fprintf(stderr, "recomp: europe po: %s %d: no play-off: %s\n", season_change_file(obj),
            (int16_t)rd16(g_mem, obj + COMP_YEAR), why);
}

/* Makes bracket b and moves +0x30 to it. 0 when it was not made: the brackets made so far play and the season closes
 * after them (out of memory). */
static int made(uint32_t obj, const SeasonEuropeForm *f, int season, int b, const uint32_t clubs[])
{
    const SeasonEuropeBracket *k = &f->b[b];
    if (!build_bracket(obj, b, k, clubs, f->best_of_three)) {
        if (rt_unwinding) return 0;
        wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)b);
        if (b == 0) none(obj, "the stage was not made");
        return 0;
    }
    wr32(g_mem, obj + COMP_STAGE_NOW, (uint32_t)b);
    fprintf(stderr, "recomp: europe po: %s %d: bracket %d drawn on day %d of %d: %d legs, final %d legs%s:",
            season_change_file(obj), season, b, (int16_t)rd16(g_mem, GAME_DATE), (int16_t)rd16(g_mem, GAME_DATE + 2),
            k->clubs == 4 ? k->legs : 0, k->final_legs, k->no_prize ? ", no prize" : "");
    for (int i = 0; i < k->clubs; i++)
        fprintf(stderr, " %d %.40s%s", row_of(obj, clubs[i]) + 1, club_name(clubs[i]), i + 1 < k->clubs ? "," : "\n");
    return 1;
}

static void build(uint32_t obj, const SeasonEuropeForm *f, int season)
{
    int n = row_count(obj);
    uint32_t nation = readable(row_club(obj, 0)) ? rd32(g_mem, row_club(obj, 0) + CLUB_NATION) : 0;
    if (!n || !readable(nation)) {
        none(obj, "no table");
        return;
    }
    /* This season's cup winner from the final itself: the history row that the seeding reads later still holds last
     * season's winner now (season_uefa_cup_final_clubs). */
    uint32_t cup = 0, ru = 0;
    int final = 0;
    if (!cup_ready(obj, nation, &cup, &ru, &final) || rt_unwinding) return;
    int cup_row = row_of(obj, cup), direct = -1, places = -1, seeding = -1;
    if (f->first == 0) {
        places = season_uefa_league_places(nation, &seeding);
        if (rt_unwinding) return;
        direct = places - 1;
        /* The club that takes the cup place when the cup winner holds a league place. */
        if (cup_row >= 0 && cup_row < direct && season_uefa_cup_runner_up_takes(seeding)) {
            int ru_row = row_of(obj, ru);
            if (ru && (ru_row < 0 || ru_row >= direct)) cup_row = ru_row;
        }
    }
    int first = season_europe_po_first_row(f, direct, cup_row, n), rows[SEASON_EUROPE_PO_MAX_BRACKETS][SEASON_EUROPE_PO_MAX_CLUBS];
    if (first < 0 || !season_europe_po_pick(f, first, cup_row, n, rows)) {
        char why[96];
        snprintf(why, sizeof why, "%d league places, first row %d of %d", places, first, n);
        none(obj, why);
        return;
    }
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    int tables = season_europe_po_tables(f);
    for (int b = 0; b < f->brackets; b++) wr32(g_mem, arr + 4u * (uint32_t)b, 0);     /* no pointer of last season */
    for (int b = 0; b < tables; b++) {
        uint32_t clubs[SEASON_EUROPE_PO_MAX_CLUBS];
        for (int i = 0; i < f->b[b].clubs; i++) clubs[i] = row_club(obj, rows[b][i]);
        if (!made(obj, f, season, b, clubs)) return;
        fprintf(stderr, "recomp: europe po: %s %d: bracket %d: league places %d, seeding %d, cup place %d %.40s (%s)\n",
                season_change_file(obj), season, b, places, seeding, cup_row + 1, club_name(row_club(obj, cup_row)),
                final > 0 ? (cup_row < 0 ? "cup place of another division" : "cup place") : final < 0 ? "no cup"
                                                                                         : "cup final not played");
    }
}

/* The clubs of a stage with a fate: 1 the winner, 2 the final's loser, 0 the others (the losing semi-finalists). */
static int fate_clubs(uint32_t obj, const SeasonEuropeForm *f, int b, int fate, uint32_t out[2])
{
    uint32_t stage = rd32(g_mem, rd32(g_mem, obj + COMP_STAGES) + 4u * (uint32_t)b);
    uint32_t list = readable(stage) ? rd32(g_mem, stage + CUP_LIST) : 0;
    int n = 0;
    if (bracket_of(obj, stage, f->brackets) != b || !g_mem[stage + CUP_COMPLETE] || !readable(list)) return 0;
    for (int i = 0; i < f->b[b].clubs && n < 2; i++) {
        int v = g_mem[list + 6u * (uint32_t)i + 5];
        if (fate ? v == fate : v != 1 && v != 2) out[n++] = rd32(g_mem, list + 6u * (uint32_t)i);
    }
    return n;
}

/* The next later bracket, once the brackets before it are complete. */
static void build_later(uint32_t obj, const SeasonEuropeForm *f, int season, int b)
{
    const SeasonEuropeBracket *k = &f->b[b];
    uint32_t clubs[2] = {0, 0};
    int n = 0;
    for (int s = 0; s < 2 && n < 2; s++) {
        const SeasonEuropeFrom *from = &k->from[s];
        uint32_t got[2] = {0, 0};
        int g = from->what == SEASON_EUROPE_PLACE ? (got[0] = row_club(obj, from->n - 1)) != 0
              : from->what == SEASON_EUROPE_WINNER ? fate_clubs(obj, f, from->n, 1, got)
              : from->what == SEASON_EUROPE_FINALIST ? fate_clubs(obj, f, from->n, 2, got)
              : from->what == SEASON_EUROPE_SEMI_LOSERS ? fate_clubs(obj, f, from->n, 0, got) : 0;
        for (int i = 0; i < g && n < 2; i++) clubs[n++] = got[i];
    }
    if (n != 2 || !readable(clubs[0]) || !readable(clubs[1]) || clubs[0] == clubs[1]) {
        /* A source with no club (a stage lost) or the same club twice: the brackets made so far stand. */
        wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)b);
        fprintf(stderr, "recomp: europe po: %s %d: bracket %d not made: its clubs are not known\n",
                season_change_file(obj), season, b);
        return;
    }
    int r0 = row_of(obj, clubs[0]), r1 = row_of(obj, clubs[1]);
    if (r1 >= 0 && (r0 < 0 || r1 < r0)) {               /* best placed first */
        uint32_t x = clubs[0];
        clubs[0] = clubs[1], clubs[1] = x;
    }
    made(obj, f, season, b, clubs);
}

int season_europe_po_advance(uint32_t obj)
{
    SeasonEuropeForm f;
    int season;
    if (!live(obj, &f, &season)) return 0;
    int now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW), count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    if (now < 0) build(obj, &f, season);
    else if (now + 1 < count) build_later(obj, &f, season, now + 1);
    return 1;
}

int season_europe_po_result(uint32_t obj, int stage, uint32_t club, int code)
{
    SeasonEuropeForm f;
    int season;
    if (stage < 0 || stage >= SEASON_EUROPE_PO_MAX_BRACKETS || !live(obj, &f, &season) || stage >= f.brackets ||
        stage > (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) ||
        bracket_of(obj, rd32(g_mem, rd32(g_mem, obj + COMP_STAGES) + 4u * (uint32_t)stage), f.brackets) != stage)
        return 0;
    if (code == 1)
        fprintf(stderr, "recomp: europe po: %s %d: bracket %d won by %.40s (place %d) on day %d of %d\n",
                season_change_file(obj), season, stage, club_name(club), row_of(obj, club) + 1,
                (int16_t)rd16(g_mem, GAME_DATE), (int16_t)rd16(g_mem, GAME_DATE + 2));
    return 1;
}

/* ---- The final's home side ---- */

#define CUP_TIES 0xadu                  /* the ties of round r at [+0xad] + 4r, 0x35 bytes a tie (0x51c443..0x51c449) */
#define TIE_BUILT 0x34u                 /* 1 once the round is drawn (0x51c44c) */

/* Before Cup. */
static int final_of(uint32_t cup, int round, uint32_t *league, SeasonEuropeForm *f, int *season)
{
    uint32_t rec = readable(cup) ? rd32(g_mem, cup + COMP_RECORD) : 0, objects = rd32(g_mem, 0x00adadfcu);
    if (round != 1 || !on() || !readable(rec) || !readable(objects) || rd32(g_mem, cup) != CUP_STAGE_VTABLE) return -1;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, 0x00adadf8u);
    uint32_t obj = id >= 0 && id < slots ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    *league = obj;
    return readable(obj) && live(obj, f, season) ? bracket_of(obj, cup, f->brackets) : -1;
}

int season_europe_po_best_of_three(uint32_t cup)
{
    uint32_t rec = readable(cup) ? rd32(g_mem, cup + COMP_RECORD) : 0, objects = rd32(g_mem, 0x00adadfcu);
    if (!on() || !readable(rec) || !readable(objects) || rd32(g_mem, cup) != CUP_STAGE_VTABLE) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, 0x00adadf8u);
    uint32_t obj = id >= 0 && id < slots ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    SeasonEuropeForm f;
    int season;
    return readable(obj) && live(obj, &f, &season) && f.best_of_three && bracket_of(obj, cup, f.brackets) >= 0;
}

static uint32_t final_tie(uint32_t cup)
{
    uint32_t ties = rd32(g_mem, cup + CUP_TIES);
    uint32_t tie = readable(ties) && (int16_t)rd16(g_mem, cup + CUP_ROUNDS) == 2 ? rd32(g_mem, ties + 4u) : 0;
    return readable(tie) && !g_mem[tie + TIE_BUILT] ? tie : 0;
}

/* The wrap of 0x51c410. */
int season_europe_po_round_waits(uint32_t cup, int round)
{
    SeasonEuropeForm f;
    uint32_t obj;
    int season, b = final_of(cup, round, &obj, &f, &season);
    uint32_t tie = b >= 0 ? final_tie(cup) : 0, table = b >= 0 ? rd32(g_mem, cup + 0xa3u) : 0;
    if (!tie || !readable(table) || ((int16_t)rd16(g_mem, tie) >= 0 && (int16_t)rd16(g_mem, tie + 2) >= 0)) return 0;
    int year = (int16_t)rd16(g_mem, cup + COMP_YEAR);
    for (uint32_t at = table + ROUND_SIZE; at <= table + ROUND_SIZE + 3u; at += 3u) {       /* the draw, the match */
        int day = (int16_t)rd16(g_mem, at), off = (int8_t)g_mem[at + 2];
        ned_po_day_on(year, &day, &off);
        wr16(g_mem, at, (uint16_t)day);
        g_mem[at + 2] = (uint8_t)off;
    }
    fprintf(stderr, "recomp: europe po: %s %d: bracket %d: a semi-final is open on day %d: the draw of the final is a day "
                    "on\n", season_change_file(obj), season, b, (int16_t)rd16(g_mem, GAME_DATE));
    return 1;
}

int season_europe_po_draw_round(uint32_t cup, int round)
{
    SeasonEuropeForm f;
    uint32_t obj;
    int season, b = final_of(cup, round, &obj, &f, &season);
    if (b < 0) return 0;
    uint32_t list = rd32(g_mem, cup + CUP_LIST), tie = final_tie(cup);
    if (!tie || !readable(list)) return 1;
    int row[2];
    for (uint32_t k = 0; k < 2; k++) {
        int slot = (int16_t)rd16(g_mem, tie + 2u * k);
        row[k] = slot >= 0 && slot < f.b[b].clubs ? row_of(obj, rd32(g_mem, list + 6u * (uint32_t)slot)) : -1;
        if (row[k] < 0) return 1;                       /* a winner to come */
    }
    if (!season_europe_po_final_first(f.b[b].final_legs, row[0], row[1])) {
        static const uint32_t at[3] = {0x00u, 0x0au, 0x0eu};
        for (int k = 0; k < 3; k++) {
            uint16_t x = rd16(g_mem, tie + at[k]);
            wr16(g_mem, tie + at[k], rd16(g_mem, tie + at[k] + 2u));
            wr16(g_mem, tie + at[k] + 2u, x);
        }
        int x = row[0];
        row[0] = row[1], row[1] = x;
    }
    fprintf(stderr, "recomp: europe po: %s %d: bracket %d: final of %d legs, place %d at home first to place %d\n",
            season_change_file(obj), season, b, f.b[b].final_legs, row[0] + 1, row[1] + 1);
    return 1;
}

/* ---- The places ---- */

/* The winners of the editions that ended, for the test line after the seeding only (no decision reads them, so a game
 * loaded in between plays the same and only misses the line). */
static struct { uint32_t club, league; int year; char file[24]; } winners[MAX_WINNERS];
static int winner_count;

static void remember(uint32_t club, uint32_t league, int year, const char *file)
{
    for (int i = 0; i < winner_count; i++)
        if (winners[i].club == club && winners[i].year == year) return;
    if (winner_count == MAX_WINNERS) winner_count = 0;
    winners[winner_count].club = club;
    winners[winner_count].league = league;
    winners[winner_count].year = year;
    snprintf(winners[winner_count++].file, sizeof winners[0].file, "%s", file);
}

/* A test line: the European competition (record id, -1 for none) and entry code of the league's clubs of places 1 to
 * PLACES_SHOWN for Europe (club +0x5f), in that order. */
#define PLACES_SHOWN 12
static void log_places(uint32_t league, const char *file, int year)
{
    fprintf(stderr, "recomp: europe po: %s %d: places for Europe:", file, year);
    for (int p = 1; p <= PLACES_SHOWN; p++)
        for (int i = 0; i < row_count(league); i++) {
            uint32_t club = row_club(league, i);
            if (!readable(club) || (int8_t)g_mem[club + CLUB_LAST_PLACE] != p) continue;
            fprintf(stderr, " %d %.20s %d/%d;", p, club_name(club), (int32_t)rd32(g_mem, club + CLUB_UEFA_COMP),
                    (int8_t)g_mem[club + CLUB_UEFA_CODE]);
        }
    fputc('\n', stderr);
}

/* The best place for Europe (club +0x5f) among clubs, after the swaps of the brackets before. */
static void best_of(uint32_t obj, const uint32_t *clubs, int n, uint32_t *best, int *best_place)
{
    for (int i = 0; i < n; i++) {
        if (!readable(clubs[i]) || row_of(obj, clubs[i]) < 0) continue;
        int place = (int8_t)g_mem[clubs[i] + CLUB_LAST_PLACE];
        if (place < *best_place) *best = clubs[i], *best_place = place;
    }
}

/* 1 while Uefa_Seeding::update_season runs (the wrap below). It holds only for that call, so no save carries it. */
static int in_seeding;

/* 1 when the seeding that this edition's places are for has run already. */
int season_europe_po_seeded_already(uint32_t obj)
{
    uint32_t self = rd32(g_mem, SEEDING);
    int year = (int16_t)rd16(g_mem, GAME_DATE + 2);
    return !in_seeding && readable(self) && (int16_t)rd16(g_mem, self + 0x439) >= year &&
           (int16_t)rd16(g_mem, obj + COMP_YEAR) < year;
}

int season_europe_po_seeded(uint32_t obj) { return season_europe_po_seeded_already(obj); }

void season_europe_po_remember(uint32_t club, uint32_t league, int year, const char *file)
{
    remember(club, league, year, file);
}

/* The club of a prize, or 0 (its bracket is not complete). */
static uint32_t prize_club(uint32_t obj, const SeasonEuropeForm *f, const SeasonEuropeFrom *s)
{
    uint32_t got[2] = {0, 0}, lost[SEASON_EUROPE_PO_MAX_CLUBS];
    if (s->what == SEASON_EUROPE_WINNER) return fate_clubs(obj, f, s->n, 1, got) ? got[0] : 0;
    if (s->what == SEASON_EUROPE_FINALIST) return fate_clubs(obj, f, s->n, 2, got) ? got[0] : 0;
    /* The k-th best placed loser of the bracket. */
    int b = s->n / 8, k = s->n % 8, n = 0, m = fate_clubs(obj, f, b, 2, got);
    for (int i = 0; i < m && n < SEASON_EUROPE_PO_MAX_CLUBS; i++) lost[n++] = got[i];
    m = fate_clubs(obj, f, b, 0, got);
    for (int i = 0; i < m && n < SEASON_EUROPE_PO_MAX_CLUBS; i++) lost[n++] = got[i];
    for (int i = 0; i < n; i++) {
        int better = 0;
        for (int j = 0; j < n; j++) better += row_of(obj, lost[j]) < row_of(obj, lost[i]);
        if (better == k) return lost[i];
    }
    return 0;
}

/* 1 when the cup's UEFA Cup place goes to a club outside the prizes before the last: the cup winner, or the runner-up
 * when the winner is in the Champions League (the champion, or the first prize), as 0x904889..0x904914. */
static int ticket_outside(uint32_t obj, const SeasonEuropeForm *f, const uint32_t *club)
{
    uint32_t w = 0, ru = 0, champion = row_club(obj, 0), nation = readable(champion) ? rd32(g_mem, champion + CLUB_NATION) : 0;
    if (!readable(nation) || season_uefa_cup_final_clubs(nation, &w, &ru) <= 0 || rt_unwinding) return 0;
    uint32_t t = w == champion || w == club[0] ? ru : w;
    if (!readable(t) || t == champion || t == club[0]) return 0;
    for (int k = 1; k <= f->ticket_prize; k++)
        if (club[k] == t) return 0;
    return 1;
}

/* The places of a form with prizes: the prize clubs take the final places from the form's first on, in the order of
 * the form, and the other clubs of the table follow in the order that they had (season_europe_po_prize_places). */
static void prize_places(uint32_t obj, const SeasonEuropeForm *f, int season)
{
    int n = row_count(obj), order[SEASON_EUROPE_PO_MAX_PRIZES], places[SEASON_EUROPE_PO_MAX_ROWS + 1], m = 0;
    int by[SEASON_EUROPE_PO_MAX_PRIZES];
    uint32_t clubs[SEASON_EUROPE_PO_MAX_PRIZES];
    if (n < f->first || n > SEASON_EUROPE_PO_MAX_ROWS) return;
    for (int i = 0; i < n; i++)
        if (!readable(row_club(obj, i))) return;
    for (int k = 0; k < f->prizes; k++) clubs[k] = prize_club(obj, f, &f->prize[k]);
    int outside = f->ticket_prize > 0 && ticket_outside(obj, f, clubs);
    if (rt_unwinding) return;
    season_europe_po_prize_order(f, outside, by);
    for (int k = 0; k < f->prizes; k++) {
        uint32_t club = clubs[by[k]];
        int row = readable(club) ? row_of(obj, club) : -1;
        if (row < 0) continue;
        order[m++] = row + 1;
        remember(club, obj, (int16_t)rd16(g_mem, obj + COMP_YEAR), season_change_file(obj));
    }
    season_europe_po_prize_places(f->first, n, order, m, places);
    uint32_t rec = rd32(g_mem, obj + COMP_RECORD);
    for (int i = 0; i < n; i++)             /* only a club of the division still, as the original (0x68aa58) */
        if (rd32(g_mem, row_club(obj, i) + CLUB_DIVISION) == rec)
            g_mem[row_club(obj, i) + CLUB_LAST_PLACE] = (uint8_t)places[i + 1];
    fprintf(stderr, "recomp: europe po: %s %d: the clubs of places", season_change_file(obj), season);
    for (int k = 0; k < m; k++) fprintf(stderr, " %d", order[k]);
    fprintf(stderr, " take the places for Europe from %d on%s\n", f->first, outside ? " (the cup's place is outside)" : "");
}

void season_europe_po_final_places(uint32_t obj)
{
    SeasonEuropeForm f;
    int season;
    if (!live(obj, &f, &season) || season_europe_po_seeded_already(obj)) return;
    if (f.prizes) {
        prize_places(obj, &f, season);
        return;
    }
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    int now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW), tables = season_europe_po_tables(&f);
    for (int b = 0; b <= now && b < f.brackets; b++) {
        uint32_t stage = rd32(g_mem, arr + 4u * (uint32_t)b), list = readable(stage) ? rd32(g_mem, stage + CUP_LIST) : 0;
        if (f.b[b].no_prize || bracket_of(obj, stage, f.brackets) != b || !g_mem[stage + CUP_COMPLETE] ||
            !readable(list))
            continue;
        /* The prize: the best place for Europe now among the bracket's entrants. */
        uint32_t win = 0, best = 0, clubs[SEASON_EUROPE_PO_MAX_CLUBS];
        int best_place = 0x7f;
        for (int i = 0; i < f.b[b].clubs; i++) {
            clubs[i] = rd32(g_mem, list + 6u * (uint32_t)i);
            if (g_mem[list + 6u * (uint32_t)i + 5] == 1) win = clubs[i];
        }
        best_of(obj, clubs, f.b[b].clubs, &best, &best_place);
        for (int s = 0; b >= tables && s < 2; s++) {
            const SeasonEuropeFrom *from = &f.b[b].from[s];
            uint32_t got[2] = {0, 0}, all[SEASON_EUROPE_PO_MAX_CLUBS];
            if (from->what == SEASON_EUROPE_FINALIST && fate_clubs(obj, &f, from->n, 0, got) > 0)
                best_of(obj, got, 2, &best, &best_place);
            if (from->what == SEASON_EUROPE_WINNER && f.b[from->n].no_prize) {
                uint32_t src = rd32(g_mem, arr + 4u * (uint32_t)from->n);
                uint32_t sl = bracket_of(obj, src, f.brackets) == from->n && g_mem[src + CUP_COMPLETE] ? rd32(g_mem, src + CUP_LIST)
                                                                                                         : 0;
                for (int i = 0; readable(sl) && i < f.b[from->n].clubs; i++) all[i] = rd32(g_mem, sl + 6u * (uint32_t)i);
                if (readable(sl)) best_of(obj, all, f.b[from->n].clubs, &best, &best_place);
            }
        }
        if (!readable(win) || !readable(best)) continue;
        remember(win, obj, (int16_t)rd16(g_mem, obj + COMP_YEAR), season_change_file(obj));
        if (win == best) {
            fprintf(stderr, "recomp: europe po: %s %d: bracket %d: %.40s keeps its place %d\n", season_change_file(obj),
                    season, b, club_name(win), (int8_t)g_mem[win + CLUB_LAST_PLACE]);
            continue;
        }
        uint8_t keep = g_mem[win + CLUB_LAST_PLACE];
        g_mem[win + CLUB_LAST_PLACE] = g_mem[best + CLUB_LAST_PLACE];
        g_mem[best + CLUB_LAST_PLACE] = keep;
        fprintf(stderr, "recomp: europe po: %s %d: bracket %d: %.40s takes place %d for Europe, %.40s place %d\n",
                season_change_file(obj), season, b, club_name(win), (int8_t)g_mem[win + CLUB_LAST_PLACE],
                club_name(best), (int8_t)g_mem[best + CLUB_LAST_PLACE]);
    }
}

/* Uefa_Seeding::update_season, thiscall (flag) ret 4 (the flag at [esp+0x10] after its pushes, 0x9035ae): after a
 * call that ran the seeding (this+0x439 took a new year), the European place of each winner (a test line). */
void o_009035a0(void);
RT_WRAP(009035a0, europe_po_seeding)
{
    uint32_t self = cpu.ecx;
    /* Issue 283. */
    if (rt_arg(0) && rd16(g_mem, 0xae2c90u) == 0x64 && season_uefa_intertoto_not_held()) {
        /* The test line counts the human clubs that the original would ask (the loop of 0x903634..0x90369c). */
        int asked = 0;
        uint32_t comps = rd32(g_mem, 0xadadfcu), cup = readable(comps) ? rd32(g_mem, comps + 4u * rd32(g_mem, 0x9cf5bcu)) : 0;
        uint32_t uic = readable(comps) ? rd32(g_mem, comps + 4u * rd32(g_mem, 0x9cf6f8u)) : 0;
        if (uic && readable(cup)) {
            uint32_t rows = rd32(g_mem, cup + 0xb1u);
            int n = (int16_t)rd16(g_mem, cup + 0x3eu);
            for (int i = 0; readable(rows) && i < n && i < 64; i++) {
                uint32_t a1[1] = {rd32(g_mem, rows + 0x3bu * (uint32_t)i)};
                if (call_this(0x007875e0u, rd32(g_mem, 0xb7431cu), 1, a1)) asked++;
                if (rt_unwinding) return;
            }
        }
        fprintf(stderr, "recomp: uefa: season %d, no Intertoto Cup: no invitation (the original asks %d human clubs)\n",
                (int16_t)rd16(g_mem, 0xae2c92u), asked);
        call_this(0x009058e0u, self, 0, NULL);
        if (rt_unwinding) return;
        rt_ret_stdcall(0, 1);
        return;
    }
    int before = readable(self) ? (int16_t)rd16(g_mem, self + 0x439) : 0;
    in_seeding = 1;
    o_009035a0();
    in_seeding = 0;
    if (rt_unwinding || !winner_count || !readable(self) || (int16_t)rd16(g_mem, self + 0x439) == before) return;
    uint32_t recs = rd32(g_mem, COMP_RECORDS);
    for (int i = 0; i < winner_count; i++) {
        uint32_t club = winners[i].club;
        int32_t id = (int32_t)rd32(g_mem, club + CLUB_UEFA_COMP);
        fprintf(stderr, "recomp: europe po: %s %d: winner %.40s: %s%.50s, entry code %d\n", winners[i].file,
                winners[i].year, club_name(club), id < 0 ? "no European place" : "",
                id >= 0 && readable(recs) ? win_str(recs + 0x6bu * (uint32_t)id + 4) : "", (int8_t)g_mem[club + CLUB_UEFA_CODE]);
        int seen = 0;
        for (int j = 0; j < i; j++) seen |= winners[j].league == winners[i].league;
        if (!seen && readable(winners[i].league)) log_places(winners[i].league, winners[i].file, winners[i].year);
    }
    winner_count = 0;
}

/* ---- The real rank (item 306) ---- */

#define NATIONAL_TEAM 0x0053b3d0u       /* national_team, cdecl (nation record): the nation's senior side */
#define SEED_ENTRY 0x12u                /* Uefa_Seeding's nation entries at this+0: +4 the nation record (0x903b7e) */
#define SEED_COUNT 0x438u               /* s8, the entries */
#define CLUB_RANK 0x1dfu                /* the national team's rank, written by roll_coefficients at 0x903ca3 */

/* The nation (league table entry +0) of the entry that holds a league of this file, or 0. */
static uint32_t nation_of_file(const char *file)
{
    uint32_t buf[256];
    for (int e = 0; e < ENTRY_COUNT; e++) {
        int n = season_change_entry_comps(e, buf, 256);
        for (int i = 0; i < n; i++) {
            const char *f = season_change_file(buf[i]);
            if (f && !strcmp(f, file)) return rd32(g_mem, ENTRIES + 0x48u * (uint32_t)e);
        }
    }
    return 0;
}

/* The season and the form that a seeding with the original's counts follows, or -1 (no real rank). */
static int seeding_form(int k, int year, SeasonEuropeForm *f)
{
    int season = season_europe_po_seeding_season(year, season_start_year(), season_changing_rules());
    return season >= 0 && forms[k].fn(season, f) && season_europe_po_valid(f) && f->real_rank ? season : -1;
}

/* After roll_coefficients 0x903b50. */
static void real_ranks(uint32_t self)
{
    int year = (int16_t)rd16(g_mem, GAME_DATE + 2), count = readable(self) ? (int8_t)g_mem[self + SEED_COUNT] : 0;
    const SeasonUefa *r = season_uefa_row(year);
    if (!on() || count < 2 || (r && season_uefa_access_places(r->season, 'c', 1))) return;
    for (int k = 0; k < form_count && !rt_unwinding; k++) {
        SeasonEuropeForm f;
        int from = -1, season = seeding_form(k, year, &f), to = season < 0 ? -1 : f.real_rank - 1;
        uint32_t nation = to >= 0 ? nation_of_file(forms[k].file) : 0;
        for (int i = 0; readable(nation) && i < count; i++)
            if (rd32(g_mem, self + SEED_ENTRY * (uint32_t)i + 4u) == nation) from = i;
        if (from < 0 || to >= count) continue;
        if (from != to) {
            season_europe_po_move_entry(g_mem + self, (int)SEED_ENTRY, count, from, to);
            for (int i = from < to ? from : to; i <= (from < to ? to : from) && !rt_unwinding; i++) {
                uint32_t a[1] = {rd32(g_mem, self + SEED_ENTRY * (uint32_t)i + 4u)};
                uint32_t side = call_cdecl(NATIONAL_TEAM, 1, a);
                if (!rt_unwinding && readable(side)) g_mem[side + CLUB_RANK] = (uint8_t)i;
            }
        }
        fprintf(stderr, "recomp: europe po: %s %d: the seeding of %d ranks the nation %d (the coefficients gave %d)\n",
                forms[k].file, season, year, to + 1, from + 1);
    }
}

void o_00903b50(void);
RT_WRAP(00903b50, europe_po_roll)
{
    uint32_t self = cpu.ecx;
    o_00903b50();
    if (!rt_unwinding) real_ranks(self);
}

/* set_place_counts 0x903cc0 (thiscall, ret): a form's real Intertoto places in entry +0xe, which
 * assign_intertoto_places reads (0x904f24, 0x904ff0). */
#define SEED_INTERTOTO 0xeu
void o_00903cc0(void);
RT_WRAP(00903cc0, europe_po_place_counts)
{
    uint32_t self = cpu.ecx;
    o_00903cc0();
    if (rt_unwinding || !on() || !readable(self)) return;
    int year = (int16_t)rd16(g_mem, GAME_DATE + 2), count = (int8_t)g_mem[self + SEED_COUNT];
    const SeasonUefa *r = season_uefa_row(year);
    if (r && season_uefa_access_places(r->season, 'c', 1)) return;
    for (int k = 0; k < form_count; k++) {
        SeasonEuropeForm f;
        if (seeding_form(k, year, &f) < 0 || !f.intertoto) continue;
        uint32_t nation = nation_of_file(forms[k].file);
        for (int i = 0; readable(nation) && i < count; i++)
            if (rd32(g_mem, self + SEED_ENTRY * (uint32_t)i + 4u) == nation)
                g_mem[self + SEED_ENTRY * (uint32_t)i + SEED_INTERTOTO] = (uint8_t)f.intertoto;
    }
}

/* Item 306: a nation of a form with a real Intertoto place that the original draws for a fair play place. */
#define UEFA_CUP_ID 0x009cf6f0u
void season_europe_po_fair_play(uint32_t self, uint32_t records, int count)
{
    if (!on() || !readable(self) || !readable(records)) return;
    int year = (int16_t)rd16(g_mem, GAME_DATE + 2);
    const SeasonUefa *r = season_uefa_row(year);
    if (r && season_uefa_access_places(r->season, 'c', 1)) return;
    int32_t uefa = (int32_t)rd32(g_mem, UEFA_CUP_ID);
    for (int k = 0; k < form_count; k++) {
        SeasonEuropeForm f;
        if (seeding_form(k, year, &f) < 0 || !f.intertoto) continue;
        uint32_t nation = nation_of_file(forms[k].file), club[SEASON_EUROPE_PO_MAX_ROWS];
        int comp[SEASON_EUROPE_PO_MAX_ROWS], code[SEASON_EUROPE_PO_MAX_ROWS], n = 0, to = -1;
        for (int i = 0; readable(nation) && i < count && n < SEASON_EUROPE_PO_MAX_ROWS; i++) {
            uint32_t at = records + 12u * (uint32_t)i, c = rd32(g_mem, at);
            if (!readable(c) || rd32(g_mem, at + 4) != rd32(g_mem, nation)) continue;
            comp[n] = (int32_t)rd32(g_mem, c + CLUB_UEFA_COMP);
            code[n] = (int8_t)g_mem[c + CLUB_UEFA_CODE];
            club[n++] = c;
        }
        int from = season_europe_po_fair_play_move(comp, code, n, uefa, &to);
        if (from < 0) continue;
        wr32(g_mem, club[to] + CLUB_UEFA_COMP, (uint32_t)uefa);
        g_mem[club[to] + CLUB_UEFA_CODE] = (uint8_t)code[from];
        wr32(g_mem, club[from] + CLUB_UEFA_COMP, 0xffffffffu);
        fprintf(stderr, "recomp: europe po: %s: the seeding of %d draws a fair play place: %.40s takes it, %.40s keeps the "
                        "Intertoto place\n", forms[k].file, year, club_name(club[to]), club_name(club[from]));
    }
}

/* ---- The season change ---- */

static int table_done(uint32_t obj)
{
    uint32_t a[2] = {0, 0};
    return (call_this(rd32(g_mem, rd32(g_mem, obj) + 0x10), obj, 2, a) & 0xff) && !rt_unwinding;   /* check_complete */
}

int season_europe_po_holds(uint32_t obj)
{
    SeasonEuropeForm f;
    int season;
    return live(obj, &f, &season) && ((int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) >= 0 || table_done(obj));
}

int season_europe_po_unfinished(int e, int year, const char **file)
{
    uint32_t buf[256];
    int n = season_change_entry_comps(e, buf, 256), seen = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t obj = buf[i];
        if ((int16_t)rd16(g_mem, obj + COMP_YEAR) >= year || !season_europe_po_holds(obj)) continue;
        seen = 1;
        uint32_t a[2] = {1, 1};
        if ((int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) < 0 ||
            !(call_this(rd32(g_mem, rd32(g_mem, obj) + 0x10), obj, 2, a) & 0xff)) {
            *file = season_change_file(obj);
            return 2;
        }
    }
    return seen;
}
