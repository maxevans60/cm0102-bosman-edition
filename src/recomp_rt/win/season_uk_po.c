/* The play-offs of Northern Ireland, the Republic of Ireland and Wales in the game (0.7.4 slice 18; season_uk_po.h, the
 * forms and their sources season_uk_po_plan.c). The ties are knockouts of two clubs, one stage each
 * (season_finals_build, season_finals.h), so every tie is at its real ground and the save holds each one.
 *
 * The European play-offs (wel_first, nir_prm). Plain leagues: vtables 0x970f80 and 0x96dccc, advance_stage (+0x28) the
 * empty 0x5a8f60, result handler (+0x44) 0x686940, record_final_positions (+0xa4) 0x68aa30. As the European play-off
 * shape (season_europe_po.c): League::update_for_date 0x6847c0 calls advance_stage each day after the table is complete
 * while +0x30 < +0x2c - 1 (0x6849aa..0x6849e3). The shape has no form with a number of clubs that depends on the cup, so
 * these nations play their own (L7). The rules step gives EURO_SLOTS stages; once the cup final is played the entrants
 * are known and +0x2c becomes the ties of their plan. After record_final_positions 0x68aa30 the winner takes the +0x5f
 * of the best placed entrant (0x68aa6d writes it, collect_european_clubs 0x904040 sorts by it), so Uefa_Seeding gives
 * the winner the nation's last league place. A form with no prize (2021/22 in Wales) leaves the places as they are.
 *
 * The ties between the divisions (ire_first, nir_first). IreFirst (vtable 0x96bccc) and NirFirst (0x96db64) wait for the
 * upper division and build one tie of two drawn legs (advance_stage 0x635cf0 and 0x78bfd0, create_promotion_playoff_stage
 * 0x635dc0 and create_playoff_stage 0x78c0a0: the row of status 1 v the upper row of status 2). In a season of
 * uk_tie_plan these wraps build the plan's ties instead, with the clubs in the order: the upper division's play-off club,
 * then the play-off places. The last tie's winner: a club of the lower division gets row status 0 by the English handler
 * 0x576c50 (0x576d9e), as season_playoffs.c cross_result, and the upper club status 3; the chain 0x689c80 moves them. The
 * stages are made from a fresh array of the season's ties (the constructors give one slot, 0x634cb4 and 0x78b084, and
 * only when League::load 0x687b10 did not load: 0x634c95 and 0x78b065 come first; a load makes +0x2c slots, 0x688e4b);
 * start_new_season frees the stages up to +0x30 and sets +0x30 -1 before set_up_rules (0x635b6c..0x635b9d).
 *
 * The play-out of the Premier Division (ire_prm, vtable 0x96c014, a plain league as above) in 2009 and 2010: both places
 * have status 2, one match at the better one; the loser is the upper club of the tie above.
 *
 * Only in a season game with the league sizes on; the ties between the divisions and the play-out only with changing rules
 * on (with them off the chain moves pairs and the game keeps the class's tie, as season_playoffs.c tie_form).
 * RECOMP_UK_PO=off turns the kind off (tests). */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_europe_po.h"
#include "season_finals.h"
#include "season_names.h"
#include "season_playoffs.h"
#include "season_po_shapes.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_uefa.h"
#include "season_uk_po.h"
#include "season_uk_po_plan.h"
#include "season_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define F_EMPTY 0x005a8f60u
#define F_BASE_RESULT 0x00686940u
#define F_ENG_RESULT 0x00576c50u        /* EngFirst +0x44: code 1 of a stage gives the row status 0 (0x576d9e) */
#define COMP_RECORD 4u
#define COMP_STAGES 0x0cu
#define COMP_UPPER 0x1cu                /* s32: the record id of the division above */
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u
#define ST_DOWN 3
#define ST_PLAYOFF_DOWN 2
#define CUP_LIST 0xa7u                  /* 6 bytes an entry: +0 the club, +5 its fate (1 the winner) */
#define CUP_COMPLETE 0xb1u
#define CUP_CLUBS 0x3eu
#define CUP_WINNER_SLOT 0x00519a90u     /* slot 12 of a class that holds its own list (season_uefa_seeding.c) */
#define CUP_STAGE_VTABLE 0x00969468u
#define CLUB_NATION 0x53u
#define CLUB_LAST_PLACE 0x5fu
#define GAME_DATE 0x00ae2c90u
#define COMP_OBJECTS 0x00adadfcu
#define COMP_SLOTS 0x00adadf8u
#define ENTRIES 0x00b63d60u
#define ENTRY_SIZE 0x48u
#define ENTRY_COUNT 35
#define EURO_SLOTS 6                    /* the most ties of a European play-off: six clubs and the League Cup winner */
#define TABLE_MAX 64
#define CUP_WAIT 21                     /* the draw waits for the cup final while more days are left to the season change */
#define STAGE_LEAGUE 0xff

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_UK_PO") && !strcmp(getenv("RECOMP_UK_PO"), "off");
    return !off && season_sizes_on() && season_game_changes() && season_rules_count();
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + 4) : "?"; }

static int row_count(uint32_t obj)
{
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    return readable(rd32(g_mem, obj + COMP_TABLE)) && n > 0 && n <= TABLE_MAX ? n : 0;
}

static uint32_t row_at(uint32_t obj, int i) { return rd32(g_mem, obj + COMP_TABLE) + (uint32_t)i * ROW_SIZE; }
static uint32_t row_club(uint32_t obj, int i) { return i >= 0 && i < row_count(obj) ? rd32(g_mem, row_at(obj, i)) : 0; }

static int row_of(uint32_t obj, uint32_t club)
{
    for (int i = 0; club && i < row_count(obj); i++)
        if (row_club(obj, i) == club) return i;
    return -1;
}

static int plain(uint32_t obj)
{
    uint32_t vt = readable(obj) ? rd32(g_mem, obj) : 0;
    return readable(vt) && rd32(g_mem, vt + 0x28) == F_EMPTY && rd32(g_mem, vt + 0x44) == F_BASE_RESULT;
}

static int edition(uint32_t obj) { return (int16_t)rd16(g_mem, obj + COMP_YEAR); }
static int stage_count(uint32_t obj) { return (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT); }
static int stage_now(uint32_t obj) { return (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW); }

/* A fresh empty array of n stages, none made. */
static int slots(uint32_t obj, int n)
{
    uint32_t arr = season_sizes_game_malloc(4u * (uint32_t)n);
    if (!arr) return 0;
    memset(g_mem + arr, 0, 4u * (size_t)n);
    /* The old array stays in the heap, as its stages do (season_europe_po.c): the class can read it once more. */
    wr32(g_mem, obj + COMP_STAGES, arr);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)n);
    wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
    return 1;
}

static void no_stages(uint32_t obj)
{
    wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
    wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
}

/* ---- Which leagues ---- */

enum { NONE, EURO, TIE, PLAYOUT };

/* The kind of an edition from its rules row: *season the row's start year. */
static int kind_of(uint32_t obj, int *season)
{
    if (!on() || !readable(obj)) return NONE;
    const char *file = season_change_file(obj);
    UkEuroForm f;
    FinPlan p;
    int places;
    if (!strcmp(file, "wel_first") || !strcmp(file, "nir_prm")) {
        *season = season_sizes_row_season(obj, file);
        return plain(obj) && *season >= 0 && uk_euro_form(file, *season, &f) ? EURO : NONE;
    }
    if (!season_changing_rules()) return NONE;
    if (!strcmp(file, "ire_first") || !strcmp(file, "nir_first")) {
        *season = season_sizes_row_season(obj, file);
        return uk_tie_plan(file, *season, &p, &places) ? TIE : NONE;
    }
    if (!strcmp(file, "ire_prm")) {
        *season = season_sizes_row_season(obj, file);
        return plain(obj) && uk_playout_season(file, *season) ? PLAYOUT : NONE;
    }
    return NONE;
}

/* The kind of an edition whose rules step gave it stages. */
static int live(uint32_t obj, int *season)
{
    int k = kind_of(obj, season), n = k ? stage_count(obj) : 0, places;
    FinPlan p;
    if (!k || n < 1 || !readable(rd32(g_mem, obj + COMP_STAGES))) return NONE;
    if (k == EURO) return n <= EURO_SLOTS ? EURO : NONE;
    if (k == PLAYOUT) return n == 1 && (int8_t)g_mem[obj + DOWN_PLAYOFF] == 2 ? PLAYOUT : NONE;
    /* A class tie (an edition of an older save) has one stage; every plan has two or more. */
    return uk_tie_plan(season_change_file(obj), *season, &p, &places) && n == p.n &&
           (int8_t)g_mem[obj + UP_PLAYOFF] == places ? TIE : NONE;
}

void season_uk_po_rules(uint32_t obj)
{
    if (!on() || !readable(obj)) return;
    const char *file = season_change_file(obj);
    int euro = !strcmp(file, "wel_first") || !strcmp(file, "nir_prm"), prm = !strcmp(file, "ire_prm");
    if (!euro && !prm && strcmp(file, "ire_first") && strcmp(file, "nir_first")) return;
    int season = -1, k = kind_of(obj, &season), places = 0;
    FinPlan p;
    /* set_up_rules again in the middle of an edition (the new_game pass of season_sizes.c): the stages made stay, and the
     * places that the class wrote again get the plan's. */
    uint32_t s0 = k && stage_now(obj) >= 0 ? season_po_stage_at(obj, 0) : 0;
    if (s0 && rd32(g_mem, s0) == CUP_STAGE_VTABLE && rd32(g_mem, s0 + COMP_RECORD) == rd32(g_mem, obj + COMP_RECORD) &&
        rd16(g_mem, s0 + COMP_YEAR) == rd16(g_mem, obj + COMP_YEAR)) {
        if (k == PLAYOUT) g_mem[obj + DOWN_PLAYOFF] = 2;
        if (k == TIE && uk_tie_plan(file, season, &p, &places) && stage_count(obj) == p.n)
            g_mem[obj + UP_PLAYOFF] = (uint8_t)places;
        return;
    }
    if (k == NONE) {
        /* A plain league after an edition with stages; the lower classes get their own count back from
         * season_sizes_irl_rules and season_sizes_nir_rules. */
        if ((euro || prm) && plain(obj) && stage_count(obj) > 0) no_stages(obj);
        return;
    }
    if (k == EURO) {
        if (!slots(obj, EURO_SLOTS)) return;
        season_shape_europe(obj, season, UK_EURO_MAX - 1);
        season_shape_form(obj, season, NULL);       /* euro_advance notes the form of the clubs that play */
    } else if (k == PLAYOUT) {
        if (!slots(obj, 1)) return;
        g_mem[obj + DOWN_PLAYOFF] = 2;
        uk_playout_plan(&p);
        season_shape_playout(obj, season, 2);
        season_finals_form(obj, season, &p);
    } else {
        uk_tie_plan(file, season, &p, &places);
        if (!slots(obj, p.n)) return;
        g_mem[obj + UP_PLAYOFF] = (uint8_t)places;
        season_shape_ladder(obj, season, places);
        season_finals_form(obj, season, &p);
    }
    fprintf(stderr, "recomp: uk po: %s %d (edition %d): %s\n", file, season, edition(obj),
            k == EURO ? "a European play-off" : k == PLAYOUT ? "a play-out of two" : "ties before the upper division's club");
}

/* ---- The European play-offs ---- */

/* The winner of this season's League Cup (nir_lge_cup) once its final is played, or 0. */
static uint32_t league_cup_winner(uint32_t league)
{
    uint32_t buf[256];
    for (int e = 0; e < ENTRY_COUNT; e++) {
        int n = season_change_entry_comps(e, buf, 256), mine = 0;
        for (int i = 0; i < n; i++) mine |= buf[i] == league;
        for (int i = 0; mine && i < n; i++) {
            uint32_t cup = buf[i], stage = cup;
            if (strcmp(season_change_file(cup), "nir_lge_cup") || rd16(g_mem, cup + COMP_YEAR) != rd16(g_mem, league + COMP_YEAR))
                continue;
            /* The League Cup is a Cup, or a class with its knockout in the last stage (season_uefa_cup_final_clubs). */
            int now = stage_now(cup), count = stage_count(cup);
            uint32_t arr = rd32(g_mem, cup + COMP_STAGES), vt = rd32(g_mem, cup);
            if (vt != CUP_STAGE_VTABLE && !(readable(vt) && rd32(g_mem, vt + 0x30u) == CUP_WINNER_SLOT)) {
                if (now < 0 || now != count - 1 || now > 63 || !readable(arr)) return 0;
                stage = rd32(g_mem, arr + 4u * (uint32_t)now);
                if (!readable(stage) || rd32(g_mem, stage) != CUP_STAGE_VTABLE) return 0;
            }
            uint32_t list = rd32(g_mem, stage + CUP_LIST);
            int clubs = (int16_t)rd16(g_mem, stage + CUP_CLUBS);
            if (!g_mem[stage + CUP_COMPLETE] || !readable(list)) return 0;
            for (int c = 0; c < clubs && c < 512; c++)
                if (g_mem[list + 6u * (uint32_t)c + 5] == 1) return rd32(g_mem, list + 6u * (uint32_t)c);
            return 0;
        }
    }
    return 0;
}

static void form_none(uint32_t obj, int season, const char *why)
{
    season_shape_europe(obj, season, 0);
    season_shape_form(obj, season, NULL);
    no_stages(obj);
    fprintf(stderr, "recomp: uk po: %s %d: no European play-off: %s\n", season_change_file(obj), season, why);
}

/* The clubs and the plan for a number of league places. ticket: the row of the League Cup winner that takes part, or -1.
 * Returns the clubs (seed order, the table's). */
static int euro_plan(uint32_t obj, const UkEuroForm *f, int places, int cup_row, int lc_row, uint32_t club[], FinPlan *p)
{
    int row[UK_EURO_MAX + 1], n = uk_euro_pick(f, places, cup_row, row_count(obj), row), ticket = -1;
    if (n < 2) return 0;
    int bye = uk_euro_bye(f, places, row, n);
    /* The League Cup winner: one of the places, or a club below them (it then joins at the end). A club with a European
     * place has no ticket: the places are played as without it (no rule found, an inference). */
    if (f->ticket && lc_row >= 0 && lc_row != cup_row) {
        for (int i = 0; i < n; i++)
            if (row[i] == lc_row) ticket = i;
        if (ticket < 0 && lc_row > row[n - 1]) row[n] = lc_row, ticket = n++;
    }
    if (!uk_euro_plan(n, bye, ticket, p)) return 0;
    for (int i = 0; i < n; i++) club[i] = row_club(obj, row[i]);
    return n;
}

/* 1 when the stages made so far hold the clubs of the plan. */
static int euro_matches(uint32_t obj, const FinPlan *p, const uint32_t *club, int n, int made)
{
    int win[FIN_TIES_MAX], lose[FIN_TIES_MAX];
    if (p->n != stage_count(obj)) return 0;
    for (int t = 0; t < made; t++) {
        int s[2];
        if (!season_finals_results(obj, p, t, 0, club, n, win, lose)) return 0;
        uint32_t st = season_po_stage_at(obj, t), list = st ? rd32(g_mem, st + CUP_LIST) : 0;
        if (!readable(list) || !fin_tie_list(p, t, win, lose, s)) {
            /* Only a tie whose sides are ties of the same batch cannot be read yet, and no batch holds one. */
            return 0;
        }
        uint32_t a = rd32(g_mem, list), b = rd32(g_mem, list + 6);
        if (!((a == club[s[0]] && b == club[s[1]]) || (a == club[s[1]] && b == club[s[0]]))) return 0;
    }
    return 1;
}

static int euro_state(uint32_t obj, int season, uint32_t club[], int *n, FinPlan *p, int *wait)
{
    const char *file = season_change_file(obj);
    UkEuroForm f;
    uint32_t cup = 0, ru = 0;
    int seeding = -1, made = stage_now(obj) + 1;
    uint32_t nation = readable(row_club(obj, 0)) ? rd32(g_mem, row_club(obj, 0) + CLUB_NATION) : 0;
    *wait = 0;
    if (!readable(nation) || !uk_euro_form(file, season, &f)) return 0;
    int final = season_uefa_cup_final_clubs(nation, &cup, &ru);
    if (rt_unwinding) return 0;
    if (made == 0 && final == 0 && season_po_days_to_change(obj) > CUP_WAIT) {
        *wait = 1;
        return 0;
    }
    int places = season_uefa_league_places(nation, &seeding);
    if (rt_unwinding) return 0;
    int cup_row = row_of(obj, cup), direct = f.prize ? places - 1 : places;
    /* A cup winner with a league place: to 2014/15 the runner-up takes the cup place, when it has none (as
     * season_europe_po.c build); else the next club of the table has one more. */
    if (cup_row >= 0 && cup_row < direct && season_uefa_cup_runner_up_takes(seeding)) {
        int ru_row = row_of(obj, ru);
        if (ru && (ru_row < 0 || ru_row >= direct)) cup_row = ru_row;
    }
    int lc_row = f.ticket ? row_of(obj, league_cup_winner(obj)) : -1;
    *n = places >= 0 ? euro_plan(obj, &f, places, cup_row, lc_row, club, p) : 0;
    if (made == 0) {
        if (*n)
            fprintf(stderr, "recomp: uk po: %s %d: league places %d, seeding %d, cup place %d %.40s, League Cup %d\n", file,
                    season, places, seeding, cup_row + 1, club_name(row_club(obj, cup_row)), lc_row + 1);
        return *n > 0;
    }
    /* Later batches: the plan that the stages made show, whatever the ranks and the cup say now (a cup final that was
     * played after the draw). Today's values first, then every other. */
    for (int t = 0; t < 2; t++)
        for (int c = -2; c < f.last; c++)
            for (int k = -1; k <= 5; k++) {
                if (t && lc_row < 0) continue;
                *n = euro_plan(obj, &f, k < 0 ? places : k, c == -2 ? cup_row : c, t ? -1 : lc_row, club, p);
                if (*n && euro_matches(obj, p, club, *n, made)) return 1;
                if (rt_unwinding) return 0;
            }
    *n = 0;
    return 0;
}

static void euro_advance(uint32_t obj, int season)
{
    uint32_t club[UK_EURO_MAX + 1];
    FinPlan p;
    int n = 0, wait = 0, next = stage_now(obj) + 1, win[FIN_TIES_MAX], lose[FIN_TIES_MAX];
    if (!euro_state(obj, season, club, &n, &p, &wait)) {
        if (rt_unwinding || wait) return;
        if (next == 0) form_none(obj, season, "no places or clubs");
        else {
            /* The stages made so far stand and the season closes after them. */
            wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)next);
            fprintf(stderr, "recomp: uk po: %s %d: the plan of the ties made is not known\n", season_change_file(obj), season);
        }
        return;
    }
    if (next == 0) {
        wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)p.n);
        season_shape_europe(obj, season, n);
        season_finals_form(obj, season, &p);        /* the form that the season plays */
    }
    if (next >= p.n) return;
    if (!season_finals_results(obj, &p, next, 0, club, n, win, lose)) return;
    if (season_finals_build(obj, &p, next, 0, club, n, win, lose, SEASON_PO_NAME_PLAYOFF, "uk po") < 0 && !rt_unwinding) {
        wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)(stage_now(obj) + 1));
        if (stage_now(obj) < 0) form_none(obj, season, "a tie was not made");
    }
}

/* ---- The ties between the divisions ---- */

static uint32_t league_above(uint32_t obj)
{
    int32_t id = (int32_t)rd32(g_mem, obj + COMP_UPPER), n = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t objects = rd32(g_mem, COMP_OBJECTS);
    uint32_t up = id >= 0 && id < n && readable(objects) ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    return readable(up) ? up : 0;
}

/* The upper division's club of the tie: the loser of its play-out, else its row of status 2 (0x635ed4..0x635ef4). -1
 * while it is not known, -2 when there is none. */
static int upper_row(uint32_t up)
{
    int season;
    if (live(up, &season) == PLAYOUT) {
        uint32_t w, l;
        if (!season_po_stage_done(season_po_stage_at(up, 0))) return -1;
        return season_po_knockout_winners(season_po_stage_at(up, 0), &w, &l) ? row_of(up, l) : -2;
    }
    /* The last one: with the play-out not made both its places have the status, and the worse one plays the tie. */
    for (int i = row_count(up) - 1; i >= 0; i--)
        if (g_mem[row_at(up, i) + ROW_STATUS] == ST_PLAYOFF_DOWN) return i;
    return -2;
}

/* 1 when the upper division's places are final, as IreFirst::advance_stage asks (0x635d6f..0x635da0): its check_complete
 * (0, 1), then update_positions_and_status. */
static int upper_done(uint32_t up)
{
    uint32_t a[2] = {0, 1};
    if (!(call_this(rd32(g_mem, rd32(g_mem, up) + 0x10), up, 2, a) & 0xff) || rt_unwinding) return 0;
    return 1;
}

static void tie_none(uint32_t obj, int season, const char *why)
{
    season_shape_ladder(obj, season, 0);
    season_shape_form(obj, season, NULL);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)(stage_now(obj) + 1));
    fprintf(stderr, "recomp: uk po: %s %d: no ties: %s\n", season_change_file(obj), season, why);
}

/* The clubs of the ties: seed 0 the upper club, then the play-off places (the reserve sides barred from the upper
 * division left out, season_playoffs_rows). -1: wait. */
static int tie_clubs(uint32_t obj, uint32_t up, int places, uint32_t club[])
{
    int rows[4];
    int u = upper_row(up);
    if (u == -1) return -1;
    if (u < 0 || season_playoffs_rows(obj, (int8_t)g_mem[obj + UP], rows, places) < places) return 0;
    if (rt_unwinding) return 0;
    club[0] = row_club(up, u);
    for (int i = 0; i < places; i++) club[i + 1] = row_club(obj, rows[i]);
    return places + 1;
}

int season_uk_po_tie_advance(uint32_t obj)
{
    int season, places = 0;
    FinPlan p;
    if (live(obj, &season) != TIE) return 0;
    uint32_t up = league_above(obj), club[5];
    int next = stage_now(obj) + 1, win[FIN_TIES_MAX], lose[FIN_TIES_MAX];
    uk_tie_plan(season_change_file(obj), season, &p, &places);
    if (next >= p.n) return 1;
    if (!up) {
        tie_none(obj, season, "no division above");
        return 1;
    }
    if (next == 0) {
        if (!upper_done(up)) return 1;
        call_this(rd32(g_mem, rd32(g_mem, up) + 0x94), up, 0, NULL);       /* as 0x635d9a and 0x78c07a */
        if (rt_unwinding) return 1;
    }
    int n = tie_clubs(obj, up, places, club);
    if (rt_unwinding || n < 0) return 1;
    if (!n || !season_finals_results(obj, &p, next, 0, club, n, win, lose)) {
        if (!rt_unwinding) tie_none(obj, season, "its clubs are not known");
        return 1;
    }
    if (season_finals_build(obj, &p, next, 0, club, n, win, lose, SEASON_PO_NAME_PLAYOFF, "uk po") < 0 && !rt_unwinding)
        tie_none(obj, season, "a tie was not made");
    return 1;
}

int season_uk_po_tie_result(uint32_t obj, uint32_t club, int code, int stage)
{
    int season, places = 0;
    FinPlan p;
    if (stage == STAGE_LEAGUE || live(obj, &season) != TIE) return 0;
    uk_tie_plan(season_change_file(obj), season, &p, &places);
    if (stage != p.n - 1) return 1;
    uint32_t up = league_above(obj);
    int u = up ? upper_row(up) : -2;
    if (code == 1 && u >= 0 && readable(club)) {
        int lower_won = row_of(obj, club) >= 0;
        if (lower_won) g_mem[row_at(up, u) + ROW_STATUS] = ST_DOWN;
        fprintf(stderr, "recomp: uk po: %s %d: %.40s win the last tie%s%.40s\n", season_change_file(obj), season,
                club_name(club), lower_won ? " and go up for " : ", the upper division's club ",
                club_name(row_club(up, u)));
    }
    return 2;
}

/* NirFirst's advance_stage 0x78bfd0 (thiscall, no argument) and result handler 0x78c300 (ret 0x18). IreFirst's are
 * wrapped in season_playoffs.c. */
void o_0078bfd0(void);
RT_WRAP(0078bfd0, nir_first_advance)
{
    if (season_uk_po_tie_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(0);
        return;
    }
    o_0078bfd0();
}

void o_0078c300(void);
RT_WRAP(0078c300, nir_first_result)
{
    int r = season_uk_po_tie_result(cpu.ecx, rd32(g_mem, cpu.esp + 4), (int8_t)g_mem[cpu.esp + 8], g_mem[cpu.esp + 0xc]);
    if (rt_unwinding) return;
    if (r == 1) {
        rt_ret_stdcall(0, 6);
        return;
    }
    if (r == 2) {
        rt_jump(F_ENG_RESULT);
        return;
    }
    o_0078c300();
}

/* ---- The plain leagues ---- */

static void playout_advance(uint32_t obj, int season)
{
    if (stage_now(obj) >= 0) return;
    int n = row_count(obj), first = n - (int8_t)g_mem[obj + DOWN] - 2, none[FIN_TIES_MAX];
    uint32_t club[2] = {row_club(obj, first), row_club(obj, first + 1)};
    FinPlan p;
    uk_playout_plan(&p);
    for (int t = 0; t < FIN_TIES_MAX; t++) none[t] = -1;
    if (!readable(club[0]) || !readable(club[1]) ||
        season_finals_build(obj, &p, 0, 0, club, 2, none, none, SEASON_PO_NAME_PLAYOFF, "uk po") < 0) {
        if (rt_unwinding) return;
        season_shape_playout(obj, season, 0);
        season_shape_form(obj, season, NULL);
        no_stages(obj);
        fprintf(stderr, "recomp: uk po: ire_prm %d: no play-out\n", season);
    }
}

int season_uk_po_advance(uint32_t obj)
{
    int season, k = live(obj, &season);
    if (k == EURO) euro_advance(obj, season);
    else if (k == PLAYOUT) playout_advance(obj, season);
    else return 0;
    return 1;
}

int season_uk_po_result(uint32_t obj, uint32_t club, int code, int stage)
{
    int season, k = stage == STAGE_LEAGUE ? NONE : live(obj, &season);
    if ((k != EURO && k != PLAYOUT) || stage > stage_now(obj)) return 0;
    if (code == 1)
        fprintf(stderr, "recomp: uk po: %s %d: tie %d won by %.40s (place %d) on day %d of %d\n", season_change_file(obj),
                season, stage + 1, club_name(club), row_of(obj, club) + 1, (int16_t)rd16(g_mem, GAME_DATE),
                (int16_t)rd16(g_mem, GAME_DATE + 2));
    return 1;
}

void season_uk_po_final_places(uint32_t obj)
{
    int season, n = 0, wait = 0;
    if (live(obj, &season) != EURO || stage_now(obj) < 0 || stage_now(obj) != stage_count(obj) - 1 ||
        season_europe_po_seeded(obj))
        return;
    UkEuroForm f;
    FinPlan p;
    uint32_t club[UK_EURO_MAX + 1], win, second;
    if (!uk_euro_form(season_change_file(obj), season, &f) || !f.prize ||
        !season_po_knockout_winners(season_po_stage_at(obj, stage_now(obj)), &win, &second) ||
        !euro_state(obj, season, club, &n, &p, &wait) || rt_unwinding)
        return;
    /* The winner takes the best place for Europe (club +0x5f) among the clubs of the play-off. */
    uint32_t best = 0;
    int place = 0x7f;
    for (int i = 0; i < n; i++)
        if (readable(club[i]) && (int8_t)g_mem[club[i] + CLUB_LAST_PLACE] < place)
            best = club[i], place = (int8_t)g_mem[club[i] + CLUB_LAST_PLACE];
    if (!best || row_of(obj, win) < 0) return;
    season_europe_po_remember(win, obj, edition(obj), season_change_file(obj));
    if (win != best) {
        g_mem[best + CLUB_LAST_PLACE] = g_mem[win + CLUB_LAST_PLACE];
        g_mem[win + CLUB_LAST_PLACE] = (uint8_t)place;
    }
    fprintf(stderr, "recomp: uk po: %s %d: %.40s takes place %d for Europe\n", season_change_file(obj), season,
            club_name(win), place);
}

/* ---- The season change ---- */

int season_uk_po_holds(uint32_t obj)
{
    int season, k = live(obj, &season);
    if (!k) return 0;
    uint32_t a[2] = {0, 0};
    return stage_now(obj) >= 0 || ((call_this(rd32(g_mem, rd32(g_mem, obj) + 0x10), obj, 2, a) & 0xff) && !rt_unwinding);
}

int season_uk_po_unfinished(int e, int year, const char **file)
{
    uint32_t buf[256];
    int n = season_change_entry_comps(e, buf, 256), seen = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t obj = buf[i], a[2] = {1, 1};
        if (!readable(obj) || edition(obj) >= year || !season_uk_po_holds(obj)) continue;
        seen = 1;
        if (stage_now(obj) < 0 || !(call_this(rd32(g_mem, rd32(g_mem, obj) + 0x10), obj, 2, a) & 0xff)) {
            *file = season_change_file(obj);
            return 2;
        }
    }
    return seen;
}
