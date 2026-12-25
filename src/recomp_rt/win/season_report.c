/* The rules report and the season jump. */
#include "win.h"
#include "season_comps.h"
#include "season.h"
#include "season_rules.h"
#include "season_cups.h"
#include "season_cup_engine.h"
#include "season_bra_third.h"
#include "season_club_chain_game.h"
#include "season_comps.h"
#include "season_uefa.h"
#include "season_den_playoffs.h"
#include "season_split.h"
#include "season_jap_vision.h"
#include "season_shape.h"
#include "season_sizes_arg.h"
#include "season_comps.h"
#include "fullplay.h"
#include "../host.h"
#include "../rt_host.h"
#include "season_report_part.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MATCH_ENGINE_ON 0xa5a390u   /* u8, 1 in the exe data */
#define COMP_TABLE 0xadadfcu        /* Comp ** */
#define COMP_SLOTS 0xadadf8u        /* s32 */
#define ENTRIES 0xb63d60u           /* league table entries */
#define ENTRY_SIZE 0x48u
#define ENTRY_COUNT 35u
#define MAX_COMPS 4096

static int jump_to = -1;            /* -1: off */
static int started;                 /* the first human turn has run */
static FILE *report;
static int last_start = -1;         /* the last season with a start report */
static int last_end = -1;           /* the last season with an end report */
static int stop_at_start;           /* RECOMP_RULES_REPORT_STOP=start: end after the first start report */

static const SeasonCompClass *class_of(uint32_t vtable)
{
    int lo = 0, hi = season_comp_class_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (season_comp_classes[mid].vtable == vtable) return &season_comp_classes[mid];
        if (season_comp_classes[mid].vtable < vtable) lo = mid + 1;
        else hi = mid - 1;
    }
    return season_comps_class(vtable);     /* slice 28: a vtable copy of a new competition (season_comps.h) */
}

/* A pointer of the game that can be read: inside the 32-bit space and not near 0. */
static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static void write_cup_rounds(FILE *f, int season, const char *phase, const char *slot, const char *file,
                             uint32_t obj);

/* ---- RECOMP_DATA_SWEEP (slice 30a) ---- */

static int sweep_on;
static int sweep_objects, sweep_tables, sweep_rounds, sweep_faults;

static void sweep_fault(FILE *f, int season, const char *phase, const char *file, uint32_t obj, const char *what)
{
    uint32_t rec = rd32(g_mem, obj + 4);
    char name[64] = "?";
    if (readable(rec)) {
        snprintf(name, sizeof name, "%.51s", win_str(rec + 4));
        for (char *p = name; *p; p++)
            if (*p == '\t' || *p == '\n' || *p == '\r') *p = ' ';
    }
    fprintf(f, "sweep\t%d\t%s\t%s\t%s\t%s\n", season, phase, file, name, what);
    sweep_faults++;
}

/* The rounds of one round table: cup (0x68 bytes, two dates) or league (0x41 bytes, one date). */
static void sweep_rounds_of(FILE *f, int season, const char *phase, const char *file, uint32_t owner, uint32_t holder,
                            int cup)
{
    int base = (int16_t)rd16(g_mem, holder + 0x40);
    int n = cup ? (int16_t)rd16(g_mem, holder + 0x3c) : (int16_t)rd16(g_mem, holder + 0xa9);
    uint32_t table = rd32(g_mem, holder + (cup ? 0xa3u : 0xbau)), size = cup ? 0x68u : 0x41u;
    if (base < 1990 || base >= 2999 || n < 1 || n > 128 || !readable(table) || !readable(table + size * (uint32_t)n))
        return;
    sweep_tables++;
    for (int i = 0; i < n; i++) {
        uint32_t r = table + size * (uint32_t)i;
        int day[2] = {(int16_t)rd16(g_mem, r), cup ? (int16_t)rd16(g_mem, r + 3) : 0};
        int off[2] = {cup ? (int8_t)g_mem[r + 2] : (int16_t)rd16(g_mem, r + 2), cup ? (int8_t)g_mem[r + 5] : 0};
        for (int k = 0; k < (cup ? 2 : 1); k++) {
            int year = base + off[k];
            sweep_rounds++;
            if (day[k] < 0 || day[k] > 365 || year < base - 1 || year > base + 2) {
                char what[160];
                snprintf(what, sizeof what, "date: %s round %d of %d, %s day %d of %d (edition %d)",
                         holder == owner ? "own" : "stage", i, n, k ? "match" : (cup ? "draw" : "match"), day[k],
                         year, base);
                sweep_fault(f, season, phase, file, owner, what);
            }
        }
    }
}

static void sweep_comp(FILE *f, int season, const char *phase, const char *file, const SeasonCompClass *c,
                       uint32_t obj)
{
    sweep_objects++;
    if (c && (c->kind == SEASON_KIND_CUP || c->kind == SEASON_KIND_LEAGUE))
        sweep_rounds_of(f, season, phase, file, obj, obj, c->kind == SEASON_KIND_CUP);
    /* Only the built stages, slots 0 to +0x30, as the game reads them. */
    uint32_t stages = rd32(g_mem, obj + 0xc);
    int32_t slots = (int32_t)rd32(g_mem, obj + 0x2c), built = (int32_t)rd32(g_mem, obj + 0x30) + 1;
    if (built < slots) slots = built;
    for (int32_t i = 0; readable(stages) && i < slots && i < 64; i++) {
        uint32_t st = rd32(g_mem, stages + 4u * (uint32_t)i);
        if (!readable(st) || st == obj) continue;
        if (g_mem[st + 0x43] == 1) sweep_rounds_of(f, season, phase, file, obj, st, 1);       /* a Cup_Stage */
        else if (g_mem[st + 0x43] == 2) sweep_rounds_of(f, season, phase, file, obj, st, 0);  /* a League_Stage */
    }
    if (!c || c->kind != SEASON_KIND_LEAGUE || rd32(g_mem, obj + 0x45) != 1) return;
    /* The Club World Championship in Form K (one knockout stage) or Form G (8 stages) of slice 26: its parent League
     * holds no club by design, club count +0x3e 0 and one zeroed row (season_kind_club_world.c, part b). */
    if (rd32(g_mem, obj) == 0x97119cu && (int32_t)rd32(g_mem, obj + 0x2c) != 3) return;
    const SeasonRule *r = season_rules_find(season, file, 0);
    if (!r || r->clubs <= 0) return;
    int n = (int16_t)rd16(g_mem, obj + 0x3e);
    uint32_t table = rd32(g_mem, obj + 0xb1);
    int empty = n <= 0 || !readable(table) ? -1 : 0;
    for (int i = 0; !empty && i < n && i < 128; i++)
        if (!readable(rd32(g_mem, table + 0x3bu * (uint32_t)i))) empty = i + 1;
    if (empty) {
        char what[160];
        if (empty < 0) snprintf(what, sizeof what, "empty: no club in the table, the rules give %d", r->clubs);
        else snprintf(what, sizeof what, "empty: row %d of %d has no club, the rules give %d", empty, n, r->clubs);
        sweep_fault(f, season, phase, file, obj, what);
    }
}

static void write_comp(FILE *f, int season, const char *phase, const char *slot, uint32_t obj)
{
    uint32_t vt = rd32(g_mem, obj), rec = rd32(g_mem, obj + 4);
    const SeasonCompClass *c = class_of(vt);
    /* Slice 21c: a new competition with its def's vtable copy reports the class of the copy and the def's file. */
    SeasonCompClass copy;
    if (!c && season_comps_base_vtable(vt) && class_of(season_comps_base_vtable(vt))) {
        copy = *class_of(season_comps_base_vtable(vt));
        copy.file = season_comps_file_of(obj);
        c = &copy;
    }
    char name[64] = "?";
    int id = -1;
    if (readable(rec)) {
        id = (int)rd32(g_mem, rec);
        snprintf(name, sizeof name, "%.51s", win_str(rec + 4));
        for (char *p = name; *p; p++)
            if (*p == '\t' || *p == '\n' || *p == '\r') *p = ' ';
    }
    int league = c && c->kind == SEASON_KIND_LEAGUE;
    char rules[128] = "-\t-\t-\t-\t-\t-\t-\t-";
    if (league) {
        int up = (int8_t)g_mem[obj + 0xbe], po_up = (int8_t)g_mem[obj + 0xbf], po_down = (int8_t)g_mem[obj + 0xc0];
        int down = (int8_t)g_mem[obj + 0xc1];
        season_arg_report_places(obj, &up, &po_up, &po_down, &down);
        season_den_report_places(obj, &down);
        snprintf(rules, sizeof rules, "%d\t%d\t%d\t%d\t%d\t0x%x\t%d\t%d", (int16_t)rd16(g_mem, obj + 0xa7),
                 up, po_up, po_down, down, rd16(g_mem, obj + 0xd9),
                 (int32_t)rd32(g_mem, obj + 0x1c),
                 (int32_t)rd32(g_mem, obj + 0x20));
    }
    /* Slice 23: a UEFA cup of the access list counts its clubs, not its entry slots (season_uefa_qual.c). */
    int clubs = season_uefa_report_clubs(obj);
    /* A League cup of the cup engine keeps no club in its own group (season_cup_engine.c): the engine's clubs. */
    if (clubs < 0) clubs = season_cup_engine_report_clubs(obj);
    if (clubs < 0) clubs = season_bra_third_report_clubs(obj);    /* the Série C's groups (season_bra_third.c) */
    if (clubs < 0) clubs = (int16_t)rd16(g_mem, obj + 0x3e) - season_jap_vision_joined(obj);    /* X22 */
    /* Slice 24: a new competition of an original class has the file of its def (season_comps.h). */
    const char *file = season_comps_file(obj);
    if (!file) file = c ? c->file : "?";
    /* A League object that plays a club chain (the OFC Champions League, season_club_chain_game.c) keeps its clubs in
     * the chain's stages and none in its own table: the places of the chain's club list. */
    if (clubs == 0 && league) {
        const SeasonChain *chain = season_chain_playing(obj, file);
        if (chain) clubs = season_chain_list(chain);
    }
    fprintf(f, "comp\t%d\t%s\t%s\t%d\t%s\t%s\t%s\t0x%x\t%d\t%d\t%d\t%d\t%d\t%s\t%s\n", season, phase, slot, id,
            file, c ? c->cls : "?",
            c ? (league ? "league" : c->kind == SEASON_KIND_CUP ? "cup" : "comp") : "?", vt,
            (int16_t)rd16(g_mem, obj + 0x40), clubs, league ? season_split_meetings(obj) : (int16_t)rd16(g_mem, obj + 0x3c),
            g_mem[obj + 0x4a], g_mem[obj + 0x49], rules, name);
    if (c && c->kind == SEASON_KIND_CUP) write_cup_rounds(f, season, phase, slot, file, obj);
    /* 0.7.4 slice 1: the format line, the shape key that the game built (season_shape.h). */
    if (c) {
        char key[1000];
        season_shape_key(obj, file, c->kind, season, key, sizeof key);
        fprintf(f, "format\t%d\t%s\t%s\t%s\t%d\t%s\n", season, phase, slot, file, (int16_t)rd16(g_mem, obj + 0x40),
                key);
        if (*phase == 'e')
            fprintf(stderr, "recomp: format %d/%02d %s (%s): %s\n", season, (season + 1) % 100, file, name, key);
        /* F379. */
        for (int s = season - 2; s <= season + 1; s++) {
            if (!season_shape_has(obj, s)) continue;
            season_shape_key(obj, file, c->kind, s, key, sizeof key);
            fprintf(f, "formatnote\t%d\t%s\t%s\t%s\t%d\t%s\n", season, phase, slot, file, s, key);
        }
    }
    if (sweep_on) sweep_comp(f, season, phase, file, c, obj);
}

/* A cup line (slice 21): the rounds of a cup as the original's round table holds them (cup+0x3c rounds, table at
 * cup+0xa3, 0x68 bytes a round; the research notes). */
static void write_cup_rounds(FILE *f, int season, const char *phase, const char *slot, const char *file, uint32_t obj)
{
    int n = (int16_t)rd16(g_mem, obj + 0x3c);
    uint32_t table = rd32(g_mem, obj + 0xa3);
    if (n < 1 || n > 32 || !readable(table) || !readable(table + 0x68u * (uint32_t)n)) return;
    fprintf(f, "cup\t%d\t%s\t%s\t%s\t%d\t", season, phase, slot, file, n);
    for (int i = 0; i < n; i++) {
        uint32_t r = table + 0x68u * (uint32_t)i;
        fprintf(f, "%s%d:%d:%x:%x", i ? " " : "", g_mem[r + 0x21], g_mem[r + 0x20], rd16(g_mem, r + 0x0d),
                rd16(g_mem, r + 0x0f));
    }
    fprintf(f, "\t0x%x\n", obj);                  /* the object, for a test that follows one cup */
}

/* The clubs of each division at a season start. */
static void write_clubs(int season, const char *phase)
{
    uint32_t table = rd32(g_mem, 0xae23b4u);
    int32_t count = (int32_t)rd32(g_mem, 0xae235cu);
    for (int32_t i = 0; readable(table) && i < count && i < 1000000; i++) {
        uint32_t club = table + (uint32_t)i * 0x245u, div = rd32(g_mem, club + 0x57);
        if (!readable(div)) continue;
        char name[64];
        snprintf(name, sizeof name, "%.51s", win_str(club + 4));
        for (char *p = name; *p; p++)
            if (*p == '\t' || *p == '\n' || *p == '\r') *p = ' ';
        fprintf(report, "club\t%d\t%s\t%d\t%d\t%s\n", season, phase, (int)rd32(g_mem, div), (int)rd32(g_mem, club),
                name);
    }
}

/* Each competition object of the report in report order, with its slot. */
void season_report_each_object(void (*fn)(uint32_t obj, const char *slot, void *ctx), void *ctx)
{
    static uint32_t seen[MAX_COMPS];
    int nseen = 0;
    uint32_t table = rd32(g_mem, COMP_TABLE);
    int32_t slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    char slot[32];
    for (int32_t i = 0; readable(table) && i < slots && i < MAX_COMPS; i++) {
        uint32_t obj = rd32(g_mem, table + 4u * (uint32_t)i);
        if (!readable(obj)) continue;
        if (nseen < MAX_COMPS) seen[nseen++] = obj;
        snprintf(slot, sizeof slot, "t%d", i);
        fn(obj, slot, ctx);
    }
    for (uint32_t e = 0; e < ENTRY_COUNT; e++) {
        uint32_t entry = ENTRIES + e * ENTRY_SIZE;
        int32_t n = (int32_t)rd32(g_mem, entry + 0xc);
        uint32_t arr = rd32(g_mem, entry + 0x10);
        for (int32_t k = 0; readable(arr) && k < n && k < 256; k++) {
            uint32_t obj = rd32(g_mem, arr + 4u * (uint32_t)k);
            if (!readable(obj)) continue;
            int dup = 0;
            for (int s = 0; s < nseen && !dup; s++) dup = seen[s] == obj;
            if (dup) continue;
            if (nseen < MAX_COMPS) seen[nseen++] = obj;
            snprintf(slot, sizeof slot, "e%u.%d", e, k);
            fn(obj, slot, ctx);
        }
    }
}

typedef struct { int season; const char *phase; } WriteAt;

static void write_one(uint32_t obj, const char *slot, void *ctx)
{
    const WriteAt *at = ctx;
    write_comp(report, at->season, at->phase, slot, obj);
}

static void write_season(int season, const char *phase)
{
    int y = 0, m = 0, d = 0;
    win_game_date(&y, &m, &d);
    fprintf(report, "season\t%d\t%s\t%04d-%02d-%02d\t%d\t%s\n", season, phase, y, m, d, season_start_year(),
            season_changing_rules() ? "on" : "off");
    WriteAt at = {season, phase};
    season_report_each_object(write_one, &at);
    if (season_shape_lost())                        /* 0.7.4 slice 1: shape notes or keys lost (season_shape.h) */
        fprintf(report, "formatlost\t%d\t%s\t%d\n", season, phase, season_shape_lost());
    season_uefa_report(report, season, phase);      /* slice 22: the stages of the Champions League */
    season_cups_more_report(report, season, phase); /* slice 21c: super cups, group stages, new cups */
    if (*phase == 's') write_clubs(season, phase);
    if (*phase == 's') rt_squad_move_test();       /* open item 187 (original_faults.c) */
    if (*phase == 's') rt_squad_loan_test();       /* issue 159 (original_faults.c) */
    if (*phase == 's') rt_club_key_test();         /* open item 295 (original_faults.c) */
    if (*phase == 's') rt_comp_menu_test();        /* issue 163 (screen_sweep.c) */
    if (sweep_on) {
        fprintf(report, "sweepok\t%d\t%s\t%d objects\t%d round tables\t%d dates\t%d faults\n", season, phase,
                sweep_objects, sweep_tables, sweep_rounds, sweep_faults);
        sweep_objects = sweep_tables = sweep_rounds = sweep_faults = 0;
    }
    fflush(report);
    fprintf(stderr, "recomp: rules report: season %d/%02d %s on %02d.%02d.%04d\n", season, (season + 1) % 100, phase,
            d, m, y);
    /* The game's heap at each report (the arena from RT_HEAP_BASE): the top, the free bytes below it,
     * and the bytes in use. A text line only. */
    uint32_t top = rt_heap_top() - RT_HEAP_BASE, freed = rt_heap_free_bytes();
    fprintf(stderr, "recomp: heap at season %d/%02d %s: top %u MB of %u MB, free below the top %u MB, in use %u MB\n",
            season, (season + 1) % 100, phase, top >> 20, rt_heap_arena_bytes() >> 20, freed >> 20,
            (top - freed) >> 20);
    uint32_t sb, sn, spans;
    rt_heap_free_parts(&sb, &sn, &spans);
    fprintf(stderr, "recomp: heap free parts: small blocks %u MB in %u blocks, large spans %u MB in %u spans\n", sb >> 20,
            sn, (freed - sb) >> 20, spans);
}

void season_report_init(void)
{
    const char *v = getenv("RECOMP_SEASON_JUMP");
    if (v && *v) {
        char *end;
        long y = strtol(v, &end, 10);
        if (*end || y < SEASON_FIRST_YEAR || y > SEASON_YEAR_MAX) {
            fprintf(stderr, "cm0102_recomp: RECOMP_SEASON_JUMP=%s is not a year from %d to %d.\n", v,
                    SEASON_FIRST_YEAR, SEASON_YEAR_MAX);
            exit(2);
        }
        jump_to = (int)y;
    }
    const char *sweep = getenv("RECOMP_DATA_SWEEP");
    sweep_on = sweep && *sweep == '1';
    const char *stop = getenv("RECOMP_RULES_REPORT_STOP");
    stop_at_start = stop && !strcmp(stop, "start");
    const char *path = getenv("RECOMP_RULES_REPORT");
    if (path && *path) {
        report = host_fopen(path, "w");
        if (!report) {
            fprintf(stderr, "cm0102_recomp: RECOMP_RULES_REPORT: cannot write %s.\n", path);
            exit(2);
        }
        season_shape_set_on(1);                     /* 0.7.4 slice 1: keep the shape notes for the format lines */
        fprintf(report, "#bosman-rules-report\t2\n"
                "columns\tseason\tphase\tslot\trecord\tfile\tclass\tkind\tvtable\tyear\tclubs\trounds\tsubs_used"
                "\tbench\tmatches\tup\tplayoff_up\tplayoff_down\tdown\tflags\tabove\tbelow\tname\n");
    }
}

void season_report_turn(void)
{
    if (jump_to < 0 && !report) return;
    if (!started) {
        started = 1;
        if (jump_to >= 0 && fullplay_on()) {        /* RECOMP_FULL_PLAY (fullplay.c): the engine stays on */
            fprintf(stderr, "recomp: season jump to the end of %d/%02d with the match engine\n", jump_to,
                    (jump_to + 1) % 100);
        } else if (jump_to >= 0) {
            g_mem[MATCH_ENGINE_ON] = 0;
            fprintf(stderr, "recomp: season jump to the end of %d/%02d with no match engine\n", jump_to,
                    (jump_to + 1) % 100);
        }
    }
    int y = 0, m = 0, d = 0;
    if (!win_game_date(&y, &m, &d)) return;
    int season = -1;
    int part = season_report_part(season_start_year(), y, m, stop_at_start, &last_start, &last_end, &season);
    const char *phase = part == 's' ? "start" : part == 'e' ? "end" : NULL;
    if (phase) {
        if (report) write_season(season, phase);
        else fprintf(stderr, "recomp: season jump: season %d/%02d %s\n", season, (season + 1) % 100, phase);
    }
    if (stop_at_start && last_start >= 0) last_end = jump_to = last_start;   /* RECOMP_RULES_REPORT_STOP=start */
    if (jump_to >= 0 && last_end >= jump_to) {
        if (report) fclose(report);
        report = NULL;
        fprintf(stderr, "recomp: season jump: done\n");
        if (rt_on_fatal) rt_on_fatal();
        SDL_Quit();
        exit(0);
    }
}
