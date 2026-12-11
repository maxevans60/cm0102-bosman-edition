/* The Brazilian state championships by their real form, game part (0.7.4 slice 21c, S17; season_bra_champ.h). The forms
 * and the pure part: season_bra_form.h. Only a season game with changing rules on; a row with no form, or with too few
 * clubs in the data, plays the form of 0.7.3 (the class's own code, season_bra_states.c).
 *
 * The edition. The season change of Brazil's entry comes in January (0.7.4 slice 21 runs: day 11 of 2002), and the
 * classes' dates are in the year +0x40 itself (year offset 0 at 0x68a160, 0x43c625..0x43c636), so edition +0x40 is the
 * real season of that year: the row of the year before.
 *
 * The classes: BraRegBahia 0x42f2d0, Gaucho 0x4317c0, MinasGerais 0x433d50, Northeast 0x4363f0 (the Cearense), Parana
 * 0x437400, Pern 0x4388f0, Rio 0x439a40, Sp 0x43c280. Each start_new_season frees the table, calls set_up_rules (vtable
 * +0x8c), create_table, League::create_fixtures 0x6835c0 and the sort (0x43cd40..), as the constructor does. Here:
 *
 * - set_up_rules (0x4322d0, 0x43a600, 0x437fc0, 0x439430, 0x43bc70; shared by classes): after it, the meetings, the
 *   dates of the first table (+0xba, +0xa9), the matches +0xa7 (one more than the most that a club plays, see the mark),
 *   no play-off places (+0xbe to +0xc1 0) and no status flags (+0xd9 0), the stage array and count.
 * - create_table: the clubs of the state, the championship's record (club +0x60) first, then its lower record, then the
 *   highest reputation; the record then holds the field (record_holds). The number of a club (season_bra_form.h) is its first row. It is kept in the last byte of the
 *   row's position array (row +9, +0xa7 bytes, 0x687570..0x687582; the sort writes index played - 1 only, 0x682b0f):
 *   MARK + the number. The save keeps the rows and their arrays. An edition without marks (an older save) is the class's.
 * - create_fixtures: the fixed list (+0xea) of the plan, as season_subgroups.c: an entry with one club twice is no match.
 * - advance_stage (vtable +0x28, called when the table and each stage made are complete and +0x30 < +0x2c - 1,
 *   0x6849a2..0x6849e0, the stages 0 to +0x30 each through vtable +0x10 at 0x6849b3..0x6849cf): every stage of the form
 *   that can start now (the wave of season_bra_form.h, F122: stages that ran at the same time in reality are made
 *   together, in the slots after those made), and the replay finds the slot of a stage by its clubs; at the end the
 *   settle: the champion (status 5 and the title record 0x868c50, as the class's code 1, 0x4302b6..0x4302c1), the
 *   clubs down (status 3), and the count becomes the stages made, so that the season ends.
 * - the handlers of result codes (0x430210, 0x434d90) and of news (0x432770, 0x43ab20) know stage 0 as the semi-finals
 *   and final: a form drops the result codes and gives
 *   the news to Comp::build_fate_news_text 0x48c6d0, as the classes do with their other cases (0x432878). The honours (0x432970, 0x434ed0, 0x4384e0, 0x43ad20) take the champion and the
 *   runner-up in rows 0 and 1 and then call 0x42bba0, as the classes do (0x43297a, 0x434ee4).
 * - add_result of the classes with halves (0x435130, 0x4386e0, 0x43af20) puts the first 11 rounds in a half stage: a form
 *   takes League::add_result 0x685d30, which they call first (0x43513f).
 * - the exchange 0x42b130 sends the last +0xc1 rows of each table to the lower record and takes as many up (0x42b305,
 *   0x42b454..0x42b4ef): before it the clubs down go to the last rows and +0xc1 is their count.
 *
 * Level rules (Cup::decide_tie_winner 0x51f2f0, the word of the deciding match): 0x800 the home side through
 * (0x51f652), 2 extra time (0x51f696), 4 no away goals (0x51f751), 1 penalties (0x51f79e). One match, better ranked
 * through: 0x800 in +0xd, which the fixture takes by the seeds (0x51cd8d..0x51cdce).
 *
 * Not proved: no game was run on this code (L30). */
#include "win.h"
#include "season_english.h"
#include "../rt_host.h"
#include "season.h"
#include "season_bra_champ.h"
#include "season_rules.h"
#include "season_bra_form.h"
#include "season_bra_pick.h"
#include "season_bra_stage.h"
#include "season_bra_states.h"
#include "season_change.h"
#include "season_comps.h"
#include "season_cup_forms_game.h"
#include "season_po_plan.h"
#include "season_po_shapes.h"
#include "season_playoffs.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_template.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATIONAL_TEAMS 0xae2350u
#define CLUB_SIZE 0x245u
#define CLUB_STATE_RECORD 0x60u
#define CLUB_REPUTATION 0x80u
#define GAME_DATE 0x00ae2c90u
#define STAFF_RECORDS 0x00dd7f00u
#define COMP_OBJECTS 0xadadfcu
#define COMP_SLOTS 0xadadf8u

#define OBJ_RECORD 4u
#define OBJ_STAGES 0x0cu
#define OBJ_COUNT 0x2cu
#define OBJ_NOW 0x30u
#define OBJ_MEETINGS 0x3cu
#define OBJ_CLUBS 0x3eu
#define OBJ_YEAR 0x40u
#define OBJ_MATCHES 0xa7u
#define OBJ_DATES 0xa9u
#define OBJ_TABLE 0xb1u
#define OBJ_TEMPLATE 0xbau
#define OBJ_FLAGS 0xd9u
#define OBJ_FIXED 0xeau
#define ROW_SIZE 0x3bu
#define ROW_POSITIONS 9u
#define ROW_PLAYED 0x11u
#define ROW_WON 0x12u
#define ROW_FOR 0x15u
#define ROW_POINTS 0x19u
#define ROW_STATUS 0x37u
#define DATE_SIZE 0x41u
#define FIXED_SIZE 0x10u
#define FIX_HOME_ID 0xcu
#define FIX_AWAY_ID 0x10u
#define ROUND_SIZE 0x68u
#define STAGE_TYPE 0x43u                    /* 1 Cup_Stage, 2 League_Stage */
#define CUP_ENTRIES 0xa7u
#define CUP_TIES 0xadu
#define TIE_SIZE 0x35u
#define AWAY_HOST_MARK 0x800              /* season_po_tie_result: away goals, then the second leg's home side */
#define MARK 0x40
#define STATUS_CHAMPION 5
#define STATUS_DOWN 3
#define SUNDAY 6
#define WEDNESDAY 2
#define TIME_MIDWEEK 2
#define FIRST_DAY 13                        /* 14 January: the change is on day 11 */
#define LAST_DAY 130                        /* about 10 May */

#define F_RANDOM 0x0090cfc0u            /* utils_random, cdecl (range) */
#define F_MALLOC 0x00944e46u
#define F_NEW 0x00944cf1u
#define F_ADD_ROW 0x00687430u
#define F_LEAGUE_STAGE 0x0068b100u
#define F_CUP_STAGE 0x00522e00u
#define F_SET_UP_ROUND 0x0051c800u
#define F_SORT_TABLE 0x006827d0u
#define F_LEAGUE_HONOURS 0x00684640u
#define F_CHAMPIONS_FILL 0x0042bba0u
#define F_CHAMPIONS_RECORD 0x00868c50u
#define F_BASE_PREDICTED 0x0068a850u
#define F_BASE_PROGRESS 0x0048e380u
#define F_BASE_ADD_RESULT 0x00685d30u

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }
static int logging(void) { return getenv("RECOMP_BRA_STATES_LOG") != NULL; }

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

/* ---- The 24 championships ---- */

/* region 1: an object that plays one state of a region (season_bra_states.c): the region objects of the Cearense, the
 * Paraense and the Mato-Grossense and the 12 new objects of the North class. Its clubs come from season_bra_states.c and
 * its record is not the state's own, so no club +0x60 is written. 0.8.3 (issue 191) adds the 16 states after the
 * first eight: Santa Catarina (BraRegSanta 0x43b130) and Goiás (BraRegGoias 0x432b50), single-state classes as the
 * first seven, and the region and new objects. */
#define STATE_COUNT 24
static const struct {
    const char *file, *uf;
    int region;
} STATE[STATE_COUNT] = {
    {"bra_reg_sp", "sp", 0}, {"bra_reg_rio", "rj", 0}, {"bra_reg_minas_gerais", "mg", 0}, {"bra_reg_gaucho", "rs", 0},
    {"bra_reg_parana", "pr", 0}, {"bra_reg_bahia", "ba", 0}, {"bra_reg_pern", "pe", 0}, {"bra_reg_northeast", "ce", 1},
    {"bra_reg_santa", "sc", 0}, {"bra_reg_goias", "go", 0}, {"bra_reg_north", "pa", 1}, {"bra_reg_central", "mt", 1},
    {"new_maranhense_state_championship", "ma", 1}, {"new_amazonense_state_championship", "am", 1},
    {"new_piauiense_state_championship", "pi", 1}, {"new_acriano_state_championship", "ac", 1},
    {"new_potiguar_state_championship", "rn", 1}, {"new_paraibano_state_championship", "pb", 1},
    {"new_alagoano_state_championship", "al", 1}, {"new_sergipano_state_championship", "se", 1},
    {"new_brasiliense_state_championship", "df", 1}, {"new_capixaba_state_championship", "es", 1},
    {"new_sul-mato-grossense_state_championship", "ms", 1}, {"new_tocantinense_state_championship", "to", 1},
};

static int state_index(uint32_t obj)
{
    /* No rules table: nothing is known, and the base game stays the original (L2). */
    const char *f = readable(obj) && season_comps_on() && season_rules_count() ? season_change_file(obj) : NULL;
    for (int i = 0; f && i < STATE_COUNT; i++)
        if (!strcmp(f, STATE[i].file)) return i;
    return -1;
}

static int edition(uint32_t obj) { return (int16_t)rd16(g_mem, obj + OBJ_YEAR); }

/* The form of the edition's row, whether or not it can be played. */
static const BraForm *row_form(uint32_t obj)
{
    int i = season_changing_rules() ? state_index(obj) : -1;
    return i < 0 ? NULL : season_bra_form_find(STATE[i].uf, edition(obj) - 1);
}

static uint32_t row_at(uint32_t obj, int i) { return rd32(g_mem, obj + OBJ_TABLE) + (uint32_t)i * ROW_SIZE; }

/* The number of the club of a row of the first table, or -1 (no mark). */
static int number_of_row(uint32_t obj, uint32_t row)
{
    int len = (int16_t)rd16(g_mem, obj + OBJ_MATCHES);
    uint32_t at = rd32(g_mem, row + ROW_POSITIONS);
    int m = len >= 1 && readable(at) ? g_mem[at + (uint32_t)(len - 1)] - MARK : -1;
    return m >= 0 && m < BRA_CLUBS_MAX ? m : -1;
}

/* The form that an edition plays: its row's, when each row of the table holds its mark. club gets the club of each
 * number. */
static const BraForm *form_now(uint32_t obj, uint32_t *club)
{
    const BraForm *f = row_form(obj);
    uint32_t seen = 0, own[BRA_CLUBS_MAX];
    if (!f || (int16_t)rd16(g_mem, obj + OBJ_CLUBS) != f->clubs || !readable(rd32(g_mem, obj + OBJ_TABLE))) return NULL;
    for (int i = 0; i < f->clubs; i++) {
        uint32_t row = row_at(obj, i);
        int k = number_of_row(obj, row);
        if (k < 0 || k >= f->clubs || (seen & (1u << k))) return NULL;
        seen |= 1u << k;
        own[k] = rd32(g_mem, row);
        if (!readable(own[k])) return NULL;
    }
    if (club) memcpy(club, own, sizeof own[0] * (size_t)f->clubs);
    return f;
}

static int number_of(const BraForm *f, const uint32_t *club, uint32_t c)
{
    for (int i = 0; i < f->clubs; i++)
        if (club[i] == c) return i;
    return -1;
}

/* ---- The clubs ---- */

/* The clubs of a state's last edition: those that stay, and those that went down. Club pointers outside the save are safe
 * here: one call of the season change fills the list in the exchange and reads it in create_table (0x42a640 calls 0x42b130
 * at 0x42a669, then the state objects of the entry start, made after Série A at 0x832b1f..0x832fa5), so no save or load
 * comes between. The year tells the edition, and season_bra_champ_reset clears the list at a new game and a load. */
static struct { int year, form, stay_n, down_n; uint32_t stay[BRA_CLUBS_MAX], down[BRA_CLUBS_MAX]; } last_field[STATE_COUNT];

static int in_list(const uint32_t *list, int n, uint32_t c)
{
    for (int i = 0; i < n; i++)
        if (list[i] == c) return 1;
    return 0;
}

static int by_reputation(const void *a, const void *b)
{
    const BraPickClub *x = a, *y = b;
    return x->reputation != y->reputation ? y->reputation - x->reputation : x->index - y->index;
}

static uint32_t lower_record(uint32_t rec)
{
    const char *n = readable(rec) ? season_change_data_name(rec) : NULL;
    char low[64];
    size_t k = n ? strlen(n) : 0, t = strlen(" State Championship");
    if (k <= t || k - t > 40 || strcmp(n + k - t, " State Championship")) return 0;
    snprintf(low, sizeof low, "%.*s Lower Division", (int)(k - t), n);
    return season_comps_record(low);
}

/* The clubs of a state with the championship record or its lower record (season_bra_pick.h). */
static BraPickClub picks[512];

static int state_picks(uint32_t obj, int state)
{
    uint32_t base = rd32(g_mem, CLUBS), rec = rd32(g_mem, obj + OBJ_RECORD), low = lower_record(rec);
    int32_t count = (int32_t)rd32(g_mem, CLUB_COUNT) - 2 * (int32_t)rd32(g_mem, NATIONAL_TEAMS);
    int k = 0;
    for (int32_t i = 0; readable(base) && i < count && k < 512; i++) {
        uint32_t c = base + (uint32_t)i * CLUB_SIZE, r = rd32(g_mem, c + CLUB_STATE_RECORD);
        if (!readable(r) || (r != rec && r != low)) continue;
        picks[k++] = (BraPickClub){c, (int16_t)rd16(g_mem, c + CLUB_REPUTATION), (int)i, r == rec,
                                   in_list(last_field[state].stay, last_field[state].stay_n, c),
                                   in_list(last_field[state].down, last_field[state].down_n, c)};
    }
    return k;
}

static int field_known(uint32_t obj, int state)
{
    return last_field[state].year == edition(obj) - 1 && last_field[state].stay_n > 0;
}

/* The n clubs of the state's field, the highest reputation first, or fewer. */
static int field_clubs(uint32_t obj, int state, uint32_t *out, int n)
{
    if (STATE[state].region) {       /* a region or new object: the clubs of its state (season_bra_states.c) */
        uint32_t all[64], back[BRA_CLUBS_MAX];
        int k = season_bra_states_clubs(obj, all, 64), m = 0, j = 0, known = field_known(obj, state);
        for (int i = 0; i < k; i++) {
            if (known && j < BRA_CLUBS_MAX && in_list(last_field[state].down, last_field[state].down_n, all[i]))
                back[j++] = all[i];
            else if (m < n) out[m++] = all[i];
        }
        for (int i = 0; i < j && m < n; i++) out[m++] = back[i];
        return m;
    }
    int k = state_picks(obj, state);
    season_bra_pick_order(picks, k, field_known(obj, state));
    if (k > n) k = n;
    qsort(picks, (size_t)k, sizeof picks[0], by_reputation);
    for (int i = 0; i < k; i++) out[i] = picks[i].club;
    return k;
}

/* F391: the field of an edition whose real exemption took the clubs of a cup (BraForm field_cup): the clubs of the state
 * that the cup's edition of the same year takes come first, in the cup's order, so they are "@.1" up; the rest keep the
 * reputation order. The Cearense of 2021 (row bra-668) left Ceará and Fortaleza out of its first stage as the clubs of
 * the Copa do Nordeste 2021 (docs/research/bra-states/field-cups.tsv). The reputation order made "@.1" and "@.2" the
 * two best-known clubs, and in a 2016 game (the 0.8.2 full chain, leg 2020) those were Ceará and Icasa: Fortaleza,
 * which the Copa do Nordeste took as the Ceará champion of the game (season_cup_forms_game.c state_place), played
 * the first stage too. Its state matches met its Copa do Nordeste and Copa do Brasil ties (Wednesdays and
 * Saturdays, find_fixture_clashes 0x5ad780 severities 8 and 4) and add_fixture 0x5aa680 moved them (0x5aa96e) in
 * steps of two days (find_new_fixture_date 0x5ab510 finds no free day before the stage's last round and takes the old
 * day + 2, 0x5aba50..0x5abac4): the first stage ended on day 86 in place of 73, the second stage met the Copa
 * Libertadores and Copa Sudamericana ties of Ceará and Fortaleza, and the final came after 1 June
 * (run-logs/083-bra-finals). A cup club that is not in the field keeps no place; with no cup clubs the order is the
 * reputation order. */
static int state_clubs(uint32_t obj, int state, uint32_t *out, int n)
{
    int m = field_clubs(obj, state, out, n);
    const BraForm *f = row_form(obj);
    if (rt_unwinding || !f || !f->field_cup || f->field_cup_clubs < 1) return m;
    uint32_t cup[16];
    int k = season_cup_forms_state_clubs(f->field_cup, edition(obj), STATE[state].uf, cup, 16), front = 0;
    if (rt_unwinding) return 0;
    for (int i = 0; i < k && front < f->field_cup_clubs; i++)
        for (int j = front; j < m; j++) {
            if (out[j] != cup[i]) continue;
            memmove(out + front + 1, out + front, sizeof out[0] * (size_t)(j - front));
            out[front++] = cup[i];
            break;
        }
    static uint32_t logged_obj;
    static int logged_year;
    if (front && (logged_obj != obj || logged_year != edition(obj))) {
        logged_obj = obj, logged_year = edition(obj);
        fprintf(stderr, "recomp: brazil states: %s %d: the clubs of %s first:", f->uf, edition(obj), f->field_cup);
        for (int i = 0; i < front; i++) fprintf(stderr, "%s %s", i ? "," : "", win_str(out[i] + 4));
        fputc('\n', stderr);
    }
    return m;
}

/* The championship record (club +0x60) holds the n clubs that play the edition, the lower record the others: the exchange
 * 0x42b130 (its clubs up come from the lower record, 0x42b3f0..0x42b41c) and the class's create_table (the clubs with the
 * record in club order up to its count, 0x43cce4..0x43cd0f) count on it. Not for a region or new object (STATE region 1),
 * whose record is not the state's own. */
static void record_holds(uint32_t obj, int state, int n)
{
    uint32_t rec = rd32(g_mem, obj + OBJ_RECORD), low = lower_record(rec);
    if (STATE[state].region || !readable(low)) return;
    int k = state_picks(obj, state);
    season_bra_pick_record(picks, k, field_known(obj, state), n);
    for (int i = 0; i < k; i++) wr32(g_mem, picks[i].club + CLUB_STATE_RECORD, picks[i].record ? rec : low);
}

/* An edition of the class's form. create_table is true only with exactly the class's count, so a record with fewer clubs
 * is filled (a box at 0x43cdf3 otherwise). After an edition of a form a larger record is cut to the count too: the class
 * takes its clubs in club order. A record that no form wrote keeps its clubs (the form of 0.7.3). */
static void class_record(uint32_t obj, int state)
{
    static const struct { const char *uf; int count; } CLASS[] = {{"sp", 16}, {"rj", 12}, {"mg", 12}, {"rs", 17},
                                                                  {"pr", 12}, {"ba", 10}, {"pe", 10},
                                                                  {"sc", 10}, {"go", 14}};
    for (int c = 0; c < (int)(sizeof CLASS / sizeof CLASS[0]); c++) {
        if (strcmp(CLASS[c].uf, STATE[state].uf)) continue;
        int k = state_picks(obj, state), have = 0;
        for (int i = 0; i < k; i++) have += picks[i].record;
        if (season_bra_pick_class_acts(have, CLASS[c].count, field_known(obj, state), last_field[state].form))
            record_holds(obj, state, CLASS[c].count);
    }
}

/* The club numbers: in pick order when the form enters the clubs one by one; in an equal deal over the groups when all
 * enter a first stage of groups (1st pick to group a, 2nd to b, ... and back), after the clubs whose names meet the
 * groups that the page names (0.8.3, season_bra_form_deal). */
static void deal(const BraForm *f, uint32_t *club)
{
    const BraStage *s = &f->stage[0];
    if (!s->all || s->groups < 2) return;
    uint32_t in[BRA_CLUBS_MAX];
    static char keys[BRA_CLUBS_MAX][64];
    int used[BRA_GROUPS_MAX] = {0}, first[BRA_GROUPS_MAX], group[BRA_CLUBS_MAX];
    for (int i = 0, at = 0; i < s->groups; i++) first[i] = at, at += s->size[i];
    memcpy(in, club, sizeof in[0] * (size_t)f->clubs);
    for (int i = 0; i < f->clubs; i++) {
        keys[i][0] = 0;
        if (s->named) season_bra_form_name_key(season_english_field(in[i], 4), keys[i], sizeof keys[i]);
    }
    season_bra_form_deal(s, f->clubs, (const char (*)[64])keys, group);
    for (int i = 0; i < f->clubs; i++) club[first[group[i]] + used[group[i]]++] = in[i];
    if (s->named && logging()) {
        fprintf(stderr, "recomp: brazil states: %s %d: named groups:", f->uf, f->season + 1);
        for (int g = 0, k = 0; g < s->groups; g++, fputc(g < s->groups ? '|' : '\n', stderr))
            for (int j = 0; j < s->size[g]; j++, k++) fprintf(stderr, " %.30s;", win_str(club[k] + 4));
    }
}

/* The objects whose set_up_rules took the form (create_table follows at once). */
static struct { uint32_t obj; int year; } taken[STATE_COUNT];

static int took(uint32_t obj)
{
    for (int i = 0; i < STATE_COUNT; i++)
        if (taken[i].obj == obj && taken[i].year == edition(obj)) return 1;
    return 0;
}

static void take(uint32_t obj, int on)
{
    int at = -1;
    for (int i = 0; i < STATE_COUNT; i++)
        if (taken[i].obj == obj) at = i;
    for (int i = 0; i < STATE_COUNT && at < 0; i++)
        if (!taken[i].obj) at = i;
    if (at < 0) return;
    taken[at].obj = on ? obj : 0;
    taken[at].year = on ? edition(obj) : 0;
}

void season_bra_champ_reset(void)
{
    memset(taken, 0, sizeof taken);
    memset(last_field, 0, sizeof last_field);
}

/* ---- The plan and the dates of the first table ---- */

static int plan_of(const BraForm *f, int i, BraPlan *p, int *n)
{
    const BraStage *s = &f->stage[i];
    *n = 0;
    if (s->all) *n = f->clubs;
    else
        for (int k = 0; k < s->from_count; k++) (*n)++;
    return season_bra_form_plan(s, *n, p);
}

static int most_matches(const BraPlan *p, int n)
{
    int most = 0;
    for (int k = 0; k < n; k++) {
        int m = season_bra_form_plan_matches(p, k);
        if (m > most) most = m;
    }
    return most;
}

/* The match days of the whole season after the first table. */
static int later_days(const BraForm *f)
{
    static BraPlan p;
    int days = 0, n;
    for (int i = 1; i < f->stages; i++) days += f->stage[i].kind == BRA_TABLE ? plan_of(f, i, &p, &n) : f->stage[i].legs;
    return days;
}

/* The days of the year of the first table's rounds. Sundays alone when the season fits by 10 May that way (the classes
 * play Sundays and few midweeks), else Sundays and Wednesdays, earlier by weeks when those do not fit with MOVE_SLACK
 * days to spare.
 *
 * MOVE_SLACK (F122): a later table of midweek rounds loses days to the game's clash moves. In the Campeonato Carioca
 * 2021 (row bra-479, England and Brazil 2020, turbo 6) the Taça Guanabara made on day 61 had its last round on day 101
 * and its last match on day 122: on the clash of a new state match with a Copa do Brasil tie (Wednesday rounds) or with
 * a club of the same stadium at home that day (severity 20, resolve_same_day_clash 0x5ae380, Fluminense and Flamengo),
 * add_fixture 0x5aa680 moved it (0x5aa97d, 0x5ae5eb) with find_new_fixture_date 0x5ab510, which tries Wednesday and
 * Tuesday first (0x5ab593..0x5ab5c5): onto a later round of the same clubs, whose match moved in turn (0x5aaa25). The
 * final was then drawn on day 141 and the champion came after the season end report of 1 June. Six more Sundays and
 * Wednesdays (three weeks) before the first table keep those moves inside the season. 0: no room. */
#define MOVE_SLACK 6
static int table_days(int year, int rounds, int later, int from, int *day)
{
    int need = rounds + later, sundays = 0, both = 0, start = -1;
    for (int d = from; d <= LAST_DAY; d++) {
        int w = season_template_weekday(year, d);
        sundays += w == SUNDAY;
        both += w == SUNDAY || w == WEDNESDAY;
    }
    int midweek = sundays < need;
    for (start = from; midweek && both < need + MOVE_SLACK && start > FIRST_DAY; start--) {
        int w = season_template_weekday(year, start - 1);
        both += w == SUNDAY || w == WEDNESDAY;
    }
    if (midweek && both < need) return 0;
    int k = 0;
    for (int d = start; k < rounds && d < 364; d++) {
        int w = season_template_weekday(year, d);
        if (w == SUNDAY || (midweek && w == WEDNESDAY)) day[k++] = d;
    }
    return k == rounds;
}

/* The template of `rounds` days of the year: copies of the class's records on the same kind of day. */
static int set_template(uint32_t obj, const int *day, int rounds)
{
    uint32_t old = rd32(g_mem, obj + OBJ_TEMPLATE);
    int have = (int16_t)rd16(g_mem, obj + OBJ_DATES), year = edition(obj);
    if (!readable(old) || have < 1 || have > SEASON_TEMPLATE_MAX) return 0;
    uint32_t t = season_sizes_game_malloc((uint32_t)rounds * DATE_SIZE);
    if (!t) return 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t dst = t + (uint32_t)r * DATE_SIZE, src = old + (uint32_t)((long)r * have / rounds) * DATE_SIZE;
        memcpy(g_mem + dst, g_mem + src, DATE_SIZE);
        wr16(g_mem, dst, (uint16_t)day[r]);
        wr16(g_mem, dst + 2, 0);
        if (season_template_weekday(year, day[r]) != SUNDAY) {      /* as season_sizes.c writes a midweek date */
            g_mem[dst + 4] = TIME_MIDWEEK;
            wr32(g_mem, dst + 5, 0);
            g_mem[dst + 9] = g_mem[dst + 0xa] = g_mem[dst + 0xb] = 0xff;
        }
    }
    season_sizes_game_free(old);
    wr32(g_mem, obj + OBJ_TEMPLATE, t);
    wr16(g_mem, obj + OBJ_DATES, (uint16_t)rounds);
    return 1;
}

/* An edition of the class's own form after one of a form: the class's start writes the stage count only when it has
 * halves (3, 0x434979), so the others get their constructor's 1 (0x43c2f1) with room for the stage; the matches +0xa7
 * are counted again (League::add_row 0x687453). The other fields are those of set_up_rules. */
static void class_form(uint32_t obj)
{
    const char *uf = STATE[state_index(obj)].uf;
    int halves = !strcmp(uf, "mg") || !strcmp(uf, "rj") || !strcmp(uf, "pr");
    wr16(g_mem, obj + OBJ_MATCHES, 0xffffu);
    class_record(obj, state_index(obj));
    if (!halves && rd32(g_mem, obj + OBJ_COUNT) != 1 && season_bra_room(obj, 1)) wr32(g_mem, obj + OBJ_COUNT, 1);
}

static int form_rules(uint32_t obj, const BraForm *f);

/* After set_up_rules of a class. */
static void rules(uint32_t obj)
{
    if (rt_unwinding || state_index(obj) < 0) return;
    take(obj, 0);
    /* a stage or a table is live: not the start of an edition (0x687970 frees the table and clears +0xb1 before) */
    if ((int32_t)rd32(g_mem, obj + OBJ_NOW) >= 0 || readable(rd32(g_mem, obj + OBJ_TABLE))) return;
    const BraForm *f = row_form(obj);
    if ((!f || !form_rules(obj, f)) && !rt_unwinding && season_changing_rules()) class_form(obj);
}

static int form_rules(uint32_t obj, const BraForm *f)
{
    uint32_t club[BRA_CLUBS_MAX];
    int have = state_clubs(obj, state_index(obj), club, f->clubs);
    if (rt_unwinding) return 0;
    if (have < f->clubs) {
        fprintf(stderr, "recomp: brazil states: %s %d: %d clubs in the data for a form of %d: the form of 0.7.3\n", f->uf,
                edition(obj), have, f->clubs);
        return 0;
    }
    static BraPlan p;
    int n, rounds = plan_of(f, 0, &p, &n), day[BRA_ROUNDS_MAX];
    uint32_t tmpl = rd32(g_mem, obj + OBJ_TEMPLATE);
    int from = readable(tmpl) ? (int16_t)rd16(g_mem, tmpl) : -1;
    /* F392: the real first match day of the edition, not before FIRST_DAY. The class templates start the first table in
     * the second half of February (the Paulista and the Cearense on days 48 to 50), the real editions mostly in the
     * second half of January (start-days.tsv): the stages ran three to five weeks later than in real life, over the
     * midweek rounds of the Copa do Brasil, the Copa do Nordeste and the continental cups of their clubs. Each clash moved
     * a state match (add_fixture 0x5aa680, 0x5aa96e), and with no free day before the stage's last round
     * find_new_fixture_date 0x5ab510 gave the old day + 2 (0x5aba50..0x5abac4), so a match moved up to 15 times and the
     * stage, which waits for its last match, ended late: in a 2016 game (the 0.8.2 full chain, leg 2020) the Cearense
     * final of 2021 came in June (real: 23 May; run-logs/083-bra-finals). */
    if (readable(tmpl) && f->start_day > 0) from = f->start_day < FIRST_DAY ? FIRST_DAY : f->start_day;
    if (rounds < 1 || from < FIRST_DAY || from > 120 || !table_days(edition(obj), rounds, later_days(f), from, day) ||
        !season_bra_room(obj, BRA_STAGES_MAX) || !set_template(obj, day, rounds)) {
        if (!rt_unwinding)
            fprintf(stderr, "recomp: brazil states: %s %d: no room for the form: the form of 0.7.3\n", f->uf, edition(obj));
        return 0;
    }
    wr16(g_mem, obj + OBJ_MEETINGS, 1);
    wr16(g_mem, obj + OBJ_MATCHES, (uint16_t)(most_matches(&p, n) + 1));
    g_mem[obj + 0xbeu] = g_mem[obj + 0xbfu] = g_mem[obj + 0xc0u] = g_mem[obj + 0xc1u] = 0;
    wr16(g_mem, obj + OBJ_FLAGS, 0);
    wr32(g_mem, obj + OBJ_COUNT, (uint32_t)f->stages);       /* one slot more than the later stages: the settle */
    take(obj, 1);
    return 1;
}

void o_004322d0(void);
void o_0043a600(void);
void o_00437fc0(void);
void o_00439430(void);
void o_0043bc70(void);
static void with_rules(void (*original)(void))
{
    uint32_t obj = cpu.ecx;
    original();
    if (rt_unwinding) return;
    Cpu saved = cpu;
    rules(obj);
    if (!rt_unwinding) cpu = saved;
}
RT_WRAP(004322d0, bra_rules_sp_rs_ce) { with_rules(o_004322d0); }
RT_WRAP(0043a600, bra_rules_mg_rj) { with_rules(o_0043a600); }
RT_WRAP(00437fc0, bra_rules_pr) { with_rules(o_00437fc0); }
RT_WRAP(00439430, bra_rules_pe) { with_rules(o_00439430); }
RT_WRAP(0043bc70, bra_rules_ba_sc) { with_rules(o_0043bc70); }
/* BraRegCentral::set_up_rules 0x430ff0 and BraRegGoias::set_up_rules 0x433640 write the same fields as the others
 * (+0x3c, +0xbe..+0xc7, +0xd9, the template +0xba from create_schedule -1 at 0x431082, 0x4336d3). */
void o_00430ff0(void);
void o_00433640(void);
RT_WRAP(00430ff0, bra_rules_mt) { with_rules(o_00430ff0); }
RT_WRAP(00433640, bra_rules_go) { with_rules(o_00433640); }

/* ---- The table ---- */

/* create_table: 1 when the edition plays a form (the wrap has returned true). */
int season_bra_champ_create(uint32_t obj)
{
    const BraForm *f = took(obj) ? row_form(obj) : NULL;
    if (!f) return 0;
    uint32_t club[BRA_CLUBS_MAX];
    if (state_clubs(obj, state_index(obj), club, f->clubs) < f->clubs) return 0;
    record_holds(obj, state_index(obj), f->clubs);
    deal(f, club);
    uint32_t a[1] = {(uint32_t)f->clubs * ROW_SIZE};
    uint32_t table = call_cdecl(F_MALLOC, 1, a);
    if (rt_unwinding) return 1;
    wr16(g_mem, obj + OBJ_CLUBS, (uint16_t)f->clubs);
    wr32(g_mem, obj + OBJ_TABLE, table);
    if (!readable(table)) {                 /* as the class's failed malloc */
        rt_ret_cdecl(0);
        return 1;
    }
    for (int i = 0; i < f->clubs && !rt_unwinding; i++) {
        uint32_t r[4] = {(uint32_t)i, club[i], 0, 0};
        call_this(F_ADD_ROW, obj, 4, r);
        uint32_t at = rt_unwinding ? 0 : rd32(g_mem, row_at(obj, i) + ROW_POSITIONS);
        if (readable(at)) g_mem[at + (uint32_t)((int16_t)rd16(g_mem, obj + OBJ_MATCHES) - 1)] = (uint8_t)(MARK + i);
    }
    if (rt_unwinding) return 1;
    fprintf(stderr, "recomp: brazil states: %s %d: the real form, %d clubs, %d stages%s\n", f->uf, edition(obj), f->clubs,
            f->stages, f->usual ? " (a level rule is not proved)" : "");
    rt_ret_cdecl(1);
    return 1;
}

void o_0042fd10(void);
void o_004321d0(void);
void o_00434810(void);
void o_00437ec0(void);
void o_00439330(void);
void o_0043a500(void);
void o_0043cc40(void);
RT_WRAP(0042fd10, bra_create_ba) { if (!season_bra_champ_create(cpu.ecx)) o_0042fd10(); }
RT_WRAP(004321d0, bra_create_rs) { if (!season_bra_champ_create(cpu.ecx)) o_004321d0(); }
RT_WRAP(00434810, bra_create_mg) { if (!season_bra_champ_create(cpu.ecx)) o_00434810(); }
RT_WRAP(00437ec0, bra_create_pr) { if (!season_bra_champ_create(cpu.ecx)) o_00437ec0(); }
RT_WRAP(00439330, bra_create_pe) { if (!season_bra_champ_create(cpu.ecx)) o_00439330(); }
RT_WRAP(0043a500, bra_create_rj) { if (!season_bra_champ_create(cpu.ecx)) o_0043a500(); }
RT_WRAP(0043cc40, bra_create_sp) { if (!season_bra_champ_create(cpu.ecx)) o_0043cc40(); }
/* BraRegGoias::create_table 0x433540 and BraRegSanta::create_table 0x43bb70 (thiscall, no argument, bool); the region
 * objects' create_table is wrapped in season_bra_states.c, which calls season_bra_champ_create first. */
void o_00433540(void);
void o_0043bb70(void);
RT_WRAP(00433540, bra_create_go) { if (!season_bra_champ_create(cpu.ecx)) o_00433540(); }
RT_WRAP(0043bb70, bra_create_sc) { if (!season_bra_champ_create(cpu.ecx)) o_0043bb70(); }

/* ---- The fixtures ---- */

static uint32_t list_of(const uint32_t *club, int n, const BraPlan *p, int per, int year)
{
    uint32_t a[1] = {4u + FIXED_SIZE * (uint32_t)(p->rounds * per)};
    uint32_t block = call_cdecl(F_NEW, 1, a);
    if (rt_unwinding || !readable(block)) return 0;
    memset(g_mem + block, 0, a[0]);
    wr32(g_mem, block, (uint32_t)(p->rounds * per));
    for (int r = 0; r < p->rounds; r++)
        for (int m = 0; m < per; m++) {
            uint32_t e = block + 4 + FIXED_SIZE * (uint32_t)(r * per + m);
            int h = m < p->matches[r] ? p->at[r][m][0] : 0, w = m < p->matches[r] ? p->at[r][m][1] : 0;
            wr16(g_mem, e + 2, (uint16_t)year);
            wr32(g_mem, e + 8, rd32(g_mem, club[h < n ? h : 0]));
            wr32(g_mem, e + 0xc, rd32(g_mem, club[w < n ? w : 0]));
        }
    return block + 4;
}

/* The later table that is being made. */
static struct { uint32_t stage; const BraPlan *plan; const uint32_t *club; int n, year; } making;
static int list_on;

/* From the wrap of League::create_fixtures 0x6835c0 (season_uefa_league.c): the list of a table of a form, else 0. */
uint32_t season_bra_champ_fixtures(uint32_t league)
{
    static BraPlan p;
    list_on = 0;
    if (!readable(league)) return 0;
    if (making.stage == league && making.plan) {
        uint32_t list = list_of(making.club, making.n, making.plan, making.n / 2, making.year);
        list_on = list != 0;
        return list;
    }
    uint32_t club[BRA_CLUBS_MAX], own[BRA_CLUBS_MAX];
    const BraForm *f = state_index(league) >= 0 ? form_now(league, club) : NULL;
    if (!f || (int32_t)rd32(g_mem, league + OBJ_NOW) >= 0) return 0;
    BraSeason s;
    int number[BRA_CLUBS_MAX], n;
    memset(&s, 0, sizeof s);
    n = season_bra_form_clubs(f, &s, 0, number);
    if (n < 2 || season_bra_form_plan(&f->stage[0], n, &p) != (int16_t)rd16(g_mem, league + OBJ_DATES)) return 0;
    for (int i = 0; i < n; i++) own[i] = club[number[i]];
    uint32_t list = list_of(own, n, &p, f->clubs / 2, edition(league));
    list_on = list != 0;
    return list;
}

void season_bra_champ_fixtures_end(void) { list_on = 0; }

/* FIXTURE_MANAGER::add_fixture 0x5aa680: an entry with one club twice is no match. */
int season_bra_champ_drop_fixture(uint32_t fixture)
{
    return list_on && readable(fixture) && rd32(g_mem, fixture + FIX_HOME_ID) == rd32(g_mem, fixture + FIX_AWAY_ID);
}

/* ---- What has been played ---- */

static uint32_t stage_at(uint32_t obj, int k)
{
    uint32_t arr = rd32(g_mem, obj + OBJ_STAGES);
    return readable(arr) && k >= 0 && k <= (int32_t)rd32(g_mem, obj + OBJ_NOW) ? rd32(g_mem, arr + 4u * (uint32_t)k) : 0;
}

/* A table's rows into p: the order of the game's table, and the figures (+0x15 goals for, +0x17 against, +0x19 points,
 * 0x683264..0x683275; the wins +0x12). */
static int read_table(const BraForm *f, const uint32_t *club, uint32_t league, BraPlayed *p)
{
    int n = (int16_t)rd16(g_mem, league + OBJ_CLUBS), k = 0;
    if (!readable(rd32(g_mem, league + OBJ_TABLE)) || n > BRA_CLUBS_MAX) return 0;
    for (int i = 0; i < n; i++) {
        uint32_t row = row_at(league, i);
        int c = number_of(f, club, rd32(g_mem, row));
        if (c < 0) return 0;
        int in = 0;
        for (int j = 0; j < p->n; j++) in |= p->club[j] == c;
        if (!in) continue;                  /* a club of the field that enters later */
        p->order[k++] = c;
        p->points[c] = (int16_t)rd16(g_mem, row + ROW_POINTS);
        p->wins[c] = (int8_t)g_mem[row + ROW_WON];
        p->gf[c] = (int16_t)rd16(g_mem, row + ROW_FOR);
        p->gd[c] = p->gf[c] - (int16_t)rd16(g_mem, row + ROW_FOR + 2);
    }
    return k == p->n;
}

static int table_played(const BraForm *f, int i, const uint32_t *own, int n, uint32_t league)
{
    static BraPlan p;
    int rows = (int16_t)rd16(g_mem, league + OBJ_CLUBS);
    if (season_bra_form_plan(&f->stage[i], n, &p) < 1 || !readable(rd32(g_mem, league + OBJ_TABLE))) return 0;
    for (int r = 0; r < rows; r++) {
        uint32_t row = row_at(league, r), c = rd32(g_mem, row);
        for (int k = 0; k < n; k++)
            if (own[k] == c && (int8_t)g_mem[row + ROW_PLAYED] < season_bra_form_plan_matches(&p, k)) return 0;
    }
    return 1;
}

/* The figures of a complete round of ties into p, 3 1 0 (Cup::process_fixture 0x51a150): the ties of round 0 are at
 * [[stage +0xad]], 0x35 bytes each (0x51a3c4..0x51a3ce); +0 and +2 the entries of the first leg's home and away side; a
 * played match copies 10 bytes of the fixture from +0x43 to +0x14, +0x1e (the second leg, its own home side first) or +0x28
 * (0x51a431..0x51a461): the goals, +4 the score after extra time or 0xff (as League::add_result reads +0x47, 0x68601d). */
static int read_ties(const BraForm *f, const uint32_t *club, uint32_t stage, int ties, int legs, BraPlayed *p)
{
    uint32_t rounds = rd32(g_mem, stage + CUP_TIES), e = rd32(g_mem, stage + CUP_ENTRIES);
    uint32_t t = readable(rounds) ? rd32(g_mem, rounds) : 0;
    if (!readable(t) || !readable(e)) return 0;
    for (int k = 0; k < ties; k++) {
        uint32_t rec = t + TIE_SIZE * (uint32_t)k;
        int a = (int16_t)rd16(g_mem, rec), b = (int16_t)rd16(g_mem, rec + 2);
        if (a < 0 || b < 0 || a >= 2 * ties || b >= 2 * ties) return 0;
        int side[2] = {number_of(f, club, rd32(g_mem, e + 6u * (uint32_t)a)),
                       number_of(f, club, rd32(g_mem, e + 6u * (uint32_t)b))};
        if (side[0] < 0 || side[1] < 0) return 0;
        for (int l = 0; l < legs; l++) {
            uint32_t m = rec + (l ? 0x1eu : 0x14u);
            if (g_mem[m + 4] != 0xff) m += 4;
            int home = side[l], away = side[!l], gh = (int8_t)g_mem[m], ga = (int8_t)g_mem[m + 1];
            p->points[home] += gh > ga ? 3 : gh == ga;
            p->points[away] += ga > gh ? 3 : gh == ga;
            p->wins[home] += gh > ga;
            p->wins[away] += ga > gh;
            p->gd[home] += gh - ga;
            p->gd[away] += ga - gh;
            p->gf[home] += gh;
            p->gf[away] += ga;
        }
    }
    return 1;
}

/* The links of a form (season_bra_form_links), kept for the forms of the table, which do not move. */
static const BraLinks *links_of(const BraForm *f)
{
    static const BraForm *form[64];
    static BraLinks links[64];
    static int next;
    for (int k = 0; k < 64; k++)
        if (form[k] == f) return &links[k];
    int k = next++ % 64;
    form[k] = f;
    season_bra_form_links(f, &links[k]);
    return &links[k];
}

/* 1 when the stage object holds exactly the n clubs of own: the rows of a table (League_Stage), the entries of a round
 * of ties (Cup_Stage, +0xa7, 6 bytes a club, season_bra_stage.h). */
static int holds_clubs(uint32_t st, const uint32_t *own, int n)
{
    if (!readable(st) || (int16_t)rd16(g_mem, st + OBJ_CLUBS) != n) return 0;
    int cup = g_mem[st + STAGE_TYPE] == 1;
    uint32_t list = rd32(g_mem, st + (cup ? CUP_ENTRIES : OBJ_TABLE));
    if (!readable(list)) return 0;
    for (int k = 0; k < n; k++) {
        uint32_t c = rd32(g_mem, list + (uint32_t)k * (cup ? 6u : ROW_SIZE));
        if (!in_list(own, n, c)) return 0;
    }
    return 1;
}

/* Stage i into p when its stage object st is complete: 1 complete, 0 not yet, -1 a fault. */
static int read_stage(const BraForm *f, const uint32_t *club, BraSeason *s, int i, uint32_t st, const uint32_t *own)
{
    BraPlayed *p = &s->stage[i];
    if (f->stage[i].kind == BRA_TABLE) {
        if (!table_played(f, i, own, p->n, st)) return 0;
        return read_table(f, club, st, p) ? 1 : -1;
    }
    int lots[BRA_TIES_MAX] = {0}, home[BRA_TIES_MAX], away[BRA_TIES_MAX], better[BRA_TIES_MAX];
    uint32_t win[BRA_TIES_MAX];
    int t = season_bra_form_ties(f, s, i, lots, home, away, better);
    if (t < 1) return -1;
    if (season_bra_tie_winners(st, win, BRA_TIES_MAX) != t) return 0;
    for (int k = 0; k < t; k++) {
        p->win[k] = -1;
        for (int w = 0; w < t; w++) {
            int c = number_of(f, club, win[w]);
            if (c >= 0 && (c == home[k] || c == away[k])) p->win[k] = c;
        }
        if (p->win[k] < 0) return -1;
        p->lose[k] = p->win[k] == home[k] ? away[k] : home[k];
    }
    return read_ties(f, club, st, t, f->stage[i].legs, p) ? 1 : -1;
}

/* The state of the edition: s gets the stages that are complete, at[i] the slot of later stage i (-1: not made), *made
 * the slots that hold a stage. Stages that run at the same time (season_bra_form.h) are made together in slots one after
 * the other, so the slot of a stage is found by its clubs: the first slot not yet taken that holds exactly the clubs of
 * the stage. That also reads an edition whose stages were made one after the other (a save before F122). Returns 1 when
 * every stage is done or skipped, 0 while a stage is being played or is still to be made, -1 for a fault. */
static int replay(uint32_t obj, const BraForm *f, const uint32_t *club, BraSeason *s, int *at, int *made)
{
    const BraLinks *l = links_of(f);
    uint32_t own[BRA_CLUBS_MAX], taken = 0;
    int now = (int32_t)rd32(g_mem, obj + OBJ_NOW), slots = now < 0 ? 0 : now + 1;
    memset(s, 0, sizeof *s);
    for (int i = 0; i < BRA_STAGES_MAX; i++) at[i] = -1;
    *made = slots;
    BraPlayed *p = &s->stage[0];
    if ((p->n = season_bra_form_clubs(f, s, 0, p->club)) < 2) return -1;
    for (int k = 0; k < p->n; k++) own[k] = club[p->club[k]];
    int r = read_stage(f, club, s, 0, obj, own);
    if (r <= 0) return r;
    p->done = 1;
    for (int progress = 1; progress;) {
        progress = 0;
        season_bra_form_skip(f, l, s);
        for (int i = 1; i < f->stages; i++) {
            p = &s->stage[i];
            if (p->done || at[i] >= 0 || !season_bra_form_needs_done(l, s, i)) continue;
            if (season_bra_form_when(f, s, i) == 0) {  /* its needs were done in this pass: skipped (the FN of the
                                                        * Paranaense 2018 when one club won both turns) */
                p->done = 2;
                progress = 1;
                continue;
            }
            if ((p->n = season_bra_form_clubs(f, s, i, p->club)) < 2) return -1;
            for (int k = 0; k < p->n; k++) own[k] = club[p->club[k]];
            for (int k = 0; k < slots && at[i] < 0; k++)
                if (!(taken >> k & 1) && holds_clubs(stage_at(obj, k), own, p->n)) at[i] = k;
            if (at[i] < 0) continue;
            taken |= 1u << at[i];
            if ((r = read_stage(f, club, s, i, stage_at(obj, at[i]), own)) < 0) return -1;
            if (r) p->done = progress = 1;
        }
    }
    for (int i = 0; i < f->stages; i++)
        if (!s->stage[i].done) return 0;
    return 1;
}

/* League::check_complete 0x689ad0 (rt_league_played_target, season_split.c): a table of a form is complete when each club
 * of the stage has played its own matches. */
static uint32_t owner_of(uint32_t obj)
{
    uint32_t rec = rd32(g_mem, obj + OBJ_RECORD), table = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t o = readable(table) && id >= 0 && id < slots ? rd32(g_mem, table + 4u * (uint32_t)id) : 0;
    return readable(o) && rd32(g_mem, o + OBJ_RECORD) == rec ? o : 0;
}

uint32_t season_bra_champ_played_target(uint32_t obj, uint32_t original)
{
    if (!readable(obj) || !season_changing_rules() || !season_comps_on()) return original;
    uint32_t owner = owner_of(obj), club[BRA_CLUBS_MAX];
    if (!owner || state_index(owner) < 0 || edition(obj) != edition(owner)) return original;
    const BraForm *f = form_now(owner, club);
    if (!f) return original;
    BraSeason s;
    int at[BRA_STAGES_MAX], made, number[BRA_CLUBS_MAX], i = 0;
    memset(&s, 0, sizeof s);
    if (owner != obj) {
        /* The stage that obj holds, also when it is complete. The stages that it needs are done, so its clubs are
         * known. */
        replay(owner, f, club, &s, at, &made);
        int k = 0;
        while (k < made && stage_at(owner, k) != obj) k++;
        for (i = 1; i < f->stages && (k >= made || at[i] != k); i++) {}
        if (i >= f->stages || f->stage[i].kind != BRA_TABLE) return original;
    }
    int n = season_bra_form_clubs(f, &s, i, number);
    uint32_t own[BRA_CLUBS_MAX];
    for (int k = 0; k < n; k++) own[k] = club[number[k]];
    return n > 1 && table_played(f, i, own, n, obj) ? 0 : 127;      /* 127: a count that no row has */
}

/* ---- The later stages ---- */

static int today(void) { return (int16_t)rd16(g_mem, GAME_DATE); }

/* The days from today of the next rounds, on Sundays and Wednesdays, the first at least 2 days away. */
static void round_days(int rounds, int *in)
{
    int y = (int16_t)rd16(g_mem, GAME_DATE + 2), k = 0;
    for (int d = 2; k < rounds; d++) {
        int w = (season_template_weekday(y, today()) + d) % 7;
        if (w == SUNDAY || w == WEDNESDAY) in[k++] = d;
    }
}

static uint32_t new_object(uint32_t size)
{
    uint32_t a[1] = {size}, r = call_cdecl(F_NEW, 1, a);
    return !rt_unwinding && readable(r) ? r : 0;
}

static void put_stage(uint32_t obj, int slot, uint32_t stage)
{
    wr32(g_mem, rd32(g_mem, obj + OBJ_STAGES) + 4u * (uint32_t)slot, stage);
    wr32(g_mem, obj + OBJ_NOW, (uint32_t)slot);             /* only now: the save reads stages[0..+0x30] */
}

/* A later table: one League_Stage with the fixed list (the arguments of season_bra_group). */
static int make_table(uint32_t obj, int slot, const BraForm *f, int i, const uint32_t *own, int n)
{
    static BraPlan p;
    int rounds = season_bra_form_plan(&f->stage[i], n, &p), in[BRA_ROUNDS_MAX], base = edition(obj);
    uint32_t tmpl = rd32(g_mem, obj + OBJ_TEMPLATE);
    if (rounds < 1 || !readable(tmpl)) return 0;
    round_days(rounds, in);
    int ty = (int16_t)rd16(g_mem, GAME_DATE + 2), now = season_template_day(base, ty - base, today());
    uint32_t t = season_sizes_game_malloc((uint32_t)rounds * DATE_SIZE);
    if (!t) return 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t d = t + (uint32_t)r * DATE_SIZE;
        int y, doy;
        memcpy(g_mem + d, g_mem + tmpl, DATE_SIZE);
        season_template_split(base, now + in[r], &y, &doy);
        wr16(g_mem, d, (uint16_t)doy);
        wr16(g_mem, d + 2, (uint16_t)y);
        if (season_template_weekday(base + y, doy) != SUNDAY) {
            g_mem[d + 4] = TIME_MIDWEEK;
            wr32(g_mem, d + 5, 0);
            g_mem[d + 9] = g_mem[d + 0xa] = g_mem[d + 0xb] = 0xff;
        }
    }
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)n), places = list ? season_sizes_game_malloc(4) : 0;
    uint32_t stage = places ? new_object(0xee) : 0;
    if (stage && !rt_unwinding) {
        for (int k = 0; k < n; k++) wr32(g_mem, list + 4u * (uint32_t)k, own[k]);
        g_mem[places] = 1;
        int most = most_matches(&p, n), meet = most > n - 1 ? (most + n - 2) / (n - 1) : 1;
        uint32_t a[22] = {obj, (uint32_t)n, list, (uint32_t)meet, rd32(g_mem, obj + OBJ_RECORD), t, (uint32_t)rounds,
                          g_mem[obj + 0xc2u], g_mem[obj + 0xc3u], g_mem[obj + 0xc4u], obj + 0xc5u, places, (uint32_t)base,
                          (uint32_t)slot, SEASON_PO_NAME_PLAYOFF, 0x14, 1, 0, 0x22, 0xffffffffu, 0, 2};
        making.stage = stage, making.plan = &p, making.club = own, making.n = n, making.year = base;
        stage = call_this(F_LEAGUE_STAGE, stage, 22, a);
        memset(&making, 0, sizeof making);
    }
    season_sizes_game_free(t);
    season_sizes_game_free(places);
    season_sizes_game_free(list);
    if (rt_unwinding || !readable(stage)) return 0;
    uint32_t z[1] = {0};
    call_this(F_SORT_TABLE, stage, 1, z);
    if (rt_unwinding) return 0;
    put_stage(obj, slot, stage);
    return 1;
}

static int round_id(int ties) { return ties >= 4 ? BRA_ROUND_QF : ties == 2 ? BRA_ROUND_SF : BRA_ROUND_FINAL; }

/* A round of ties: one Cup_Stage of one round. The seeds: the better ranked of a tie has the lower number. */
static int make_ties(uint32_t obj, int slot, const BraStage *s, const uint32_t *club, int t, const int *home,
                     const int *away, const int *better)
{
    static const uint16_t two[] = {0x804, 5, 7, 0, 1, 0, 3}, one[] = {0xa00, 0x201, 0x203, 0, 0, 0, 0x203};
    uint32_t year = (uint32_t)edition(obj);
    int n = 2 * t, word = s->legs == 2 ? two[s->level] : one[s->level];
    uint32_t table = season_sizes_game_malloc(ROUND_SIZE);
    if (!table) return 0;
    memset(g_mem + table, 0, ROUND_SIZE);
    wr16(g_mem, table + 0x07, (uint16_t)round_id(t));
    wr16(g_mem, table + 0x0d, (uint16_t)(s->legs == 2 ? 0x200 : word));
    wr16(g_mem, table + 0x0f, (uint16_t)(s->legs == 2 ? word : 0));
    if (s->legs == 2 && s->level == BRA_LV_AWAY_BETTER) wr16(g_mem, table + 0x11, AWAY_HOST_MARK);
    g_mem[table + 0x17] = 6;
    wr16(g_mem, table + 0x18, (uint16_t)n);
    wr16(g_mem, table + 0x1a, (uint16_t)t);
    wr16(g_mem, table + 0x1c, (uint16_t)n);
    g_mem[table + 0x21] = s->legs;
    g_mem[table + 0x22] = s->legs == 2 ? BRA_LEG_DAYS : 0;
    /* On Sundays: a Wednesday tie of a club in the Copa Libertadores went a week on with each of its rounds, past the
     * end of the season (season_bra_form.h). */
    int y = (int16_t)rd16(g_mem, GAME_DATE + 2);
    season_playoffs_round_dates(table, 0, 1, season_bra_form_tie_in(season_template_weekday(y, today())), 1,
                                s->home == BRA_HOME_NEUTRAL ? SEASON_PO_VENUE_NEUTRAL : 0, year);
    uint32_t list = rt_unwinding ? 0 : season_sizes_game_malloc(4u * (uint32_t)n);
    uint32_t seeds = list ? season_sizes_game_malloc((uint32_t)n) : 0, stage = seeds ? new_object(0xb2) : 0;
    if (stage && !rt_unwinding) {
        for (int k = 0; k < t; k++) {
            wr32(g_mem, list + 8u * (uint32_t)k, club[home[k]]);
            wr32(g_mem, list + 8u * (uint32_t)k + 4u, club[away[k]]);
            g_mem[seeds + 2u * (uint32_t)k] = (uint8_t)(2 * k + (better[k] == home[k] ? 1 : 2));
            g_mem[seeds + 2u * (uint32_t)k + 1u] = (uint8_t)(2 * k + (better[k] == home[k] ? 2 : 1));
        }
        uint32_t a[15] = {obj, (uint32_t)n, list, 1, rd32(g_mem, obj + OBJ_RECORD), table, year, (uint32_t)slot, 1,
                          SEASON_PO_NAME_PLAYOFF, 0x14, 1, 0, 0, seeds};
        stage = call_this(F_CUP_STAGE, stage, 15, a);
    }
    season_sizes_game_free(list);
    season_sizes_game_free(seeds);
    season_sizes_game_free(table);
    if (rt_unwinding || !readable(stage)) return 0;
    wr32(g_mem, rd32(g_mem, obj + OBJ_STAGES) + 4u * (uint32_t)slot, stage);
    uint32_t r0[1] = {0};
    call_this(F_SET_UP_ROUND, stage, 1, r0);
    if (rt_unwinding) return 0;
    put_stage(obj, slot, stage);
    return 1;
}

/* ---- The advance and the settle ---- */

static void status(uint32_t obj, uint32_t c, int code)
{
    for (int i = 0; i < (int16_t)rd16(g_mem, obj + OBJ_CLUBS); i++)
        if (rd32(g_mem, row_at(obj, i)) == c) g_mem[row_at(obj, i) + ROW_STATUS] = (uint8_t)code;
}

/* The piece form: of the edition, read from the stages that the game made and the matches that their tables hold: a
 * table's clubs and matches, a round's ties, legs and level word (the round record at Cup +0xa3: +0x21 legs, +0xd the word
 * of one match, +0xf of the second leg). make_bra_formats.py gives the same text for the row. */
static void note_shape(uint32_t obj, const BraForm *f, const BraSeason *s, const int *at)
{
    char text[200], piece[48];
    text[0] = 0;
    for (int i = 0; i < f->stages; i++) {
        if (s->stage[i].done == 2 || (i && at[i] < 0)) continue;
        uint32_t st = i ? stage_at(obj, at[i]) : obj;
        if (!readable(st)) continue;
        int n = (int16_t)rd16(g_mem, st + OBJ_CLUBS);
        uint32_t round = i && g_mem[st + STAGE_TYPE] == 1 ? rd32(g_mem, st + 0xa3u) : 0;
        if (readable(round)) {
            int legs = (int8_t)g_mem[round + 0x21];
            snprintf(piece, sizeof piece, "%st%dx%dw%x", text[0] ? "-" : "", n / 2, legs,
                     rd16(g_mem, round + (legs == 2 ? 0xfu : 0xdu)));
        } else {
            int played = 0, clubs = 0;
            for (int r = 0; readable(rd32(g_mem, st + OBJ_TABLE)) && r < n; r++) {
                int p = (int8_t)g_mem[row_at(st, r) + ROW_PLAYED];
                played += p;
                clubs += p > 0;
            }
            snprintf(piece, sizeof piece, "%sg%dm%d", text[0] ? "-" : "", clubs, played / 2);
        }
        strncat(text, piece, sizeof text - strlen(text) - 1);
    }
    season_shape_form(obj, f->season, text);
}

/* The season ends after `used` later stages: the champion and the clubs down. */
static void settle(uint32_t obj, const BraForm *f, const uint32_t *club, const BraSeason *s, const int *at, int used)
{
    wr32(g_mem, obj + OBJ_COUNT, (uint32_t)used);
    int c = season_bra_form_champion(f, s);
    if (c >= 0) {
        uint32_t a[2] = {club[c], rd32(g_mem, obj + OBJ_RECORD)};
        call_this(F_CHAMPIONS_RECORD, rd32(g_mem, STAFF_RECORDS), 2, a);
        if (rt_unwinding) return;
        status(obj, club[c], STATUS_CHAMPION);
    }
    for (int k = 0; k < f->downs; k++) {
        int d = season_bra_form_down(f, s, k);
        if (d >= 0 && d != c) status(obj, club[d], STATUS_DOWN);
    }
    note_shape(obj, f, s, at);
    fprintf(stderr, "recomp: brazil states: %s %d: champion %.40s\n", f->uf, edition(obj),
            c >= 0 ? (const char *)g_mem + club[c] + 4 : "none");
    if (logging()) fprintf(stderr, "recomp: brazil states: %s %d: settled on day %d\n", f->uf, edition(obj), today());
}

/* Makes later stage i in slot `slot`: 1 made. */
static int make_stage(uint32_t obj, int slot, const BraForm *f, const uint32_t *club, BraSeason *s, int i)
{
    const BraStage *st = &f->stage[i];
    BraPlayed *p = &s->stage[i];
    uint32_t own[BRA_CLUBS_MAX];
    if ((p->n = season_bra_form_clubs(f, s, i, p->club)) < 2) return 0;
    if (st->kind == BRA_TABLE) {
        for (int k = 0; k < p->n; k++) own[k] = club[p->club[k]];
        return make_table(obj, slot, f, i, own, p->n);
    }
    int lots[BRA_TIES_MAX], home[BRA_TIES_MAX], away[BRA_TIES_MAX], better[BRA_TIES_MAX];
    uint32_t two[1] = {2};
    for (int k = 0; k < BRA_TIES_MAX; k++) {
        lots[k] = st->home == BRA_HOME_LOT ? (int)(call_cdecl(F_RANDOM, 1, two) & 1) : 0;
        if (rt_unwinding) return 0;
    }
    int t = season_bra_form_ties(f, s, i, lots, home, away, better);
    return t > 0 && make_ties(obj, slot, st, club, t, home, away, better);
}

/* 1 when the edition plays a form (the advance is done). The game calls it when the table and every stage made are
 * complete (0x6849aa..0x6849e0), so it makes every stage that can start now: the wave of season_bra_form.h. */
static int advance(uint32_t obj)
{
    uint32_t club[BRA_CLUBS_MAX];
    const BraForm *f = state_index(obj) >= 0 ? form_now(obj, club) : NULL;
    if (!f) return 0;
    BraSeason s;
    int at[BRA_STAGES_MAX], made, wave[BRA_STAGES_MAX], n = 0, r = replay(obj, f, club, &s, at, &made), first = made;
    if (r == 1) {
        settle(obj, f, club, &s, at, made);
        return 1;
    }
    if (r == 0) {
        uint16_t busy = 0;
        for (int i = 1; i < f->stages; i++)
            if (at[i] >= 0 && !s.stage[i].done) busy |= (uint16_t)(1u << i);
        n = season_bra_form_wave(f, links_of(f), &s, busy, wave);
    }
    for (int k = 0; k < n; k++) {
        int i = wave[k];
        if (!make_stage(obj, made, f, club, &s, i)) {
            if (rt_unwinding) return 1;
            n = 0;
            break;
        }
        made++;
        if (logging())
            fprintf(stderr, "recomp: brazil states: %s %d: stage %s, %d clubs, slot %d, on day %d\n", f->uf,
                    edition(obj), f->stage[i].name, s.stage[i].n, made - 1, today());
    }
    if (!n) {                               /* the edition ends with what was played, and the check sees it */
        fprintf(stderr, "recomp: brazil states: %s %d: no stage was made (replay %d, slot %d)\n", f->uf, edition(obj), r,
                made);
        wr32(g_mem, obj + OBJ_COUNT, (uint32_t)(made > first ? made : first));
        season_shape_form(obj, f->season, "broken");
    }
    return 1;
}

void o_0042ffc0(void);
void o_00432520(void);
void o_00434ae0(void);
void o_00437040(void);
void o_00438230(void);
void o_00439680(void);
void o_0043a870(void);
void o_0043cef0(void);
static void with_advance(void (*original)(void))
{
    if (!advance(cpu.ecx)) original();
    else if (!rt_unwinding) rt_ret_stdcall(0, 0);
}
RT_WRAP(0042ffc0, bra_advance_ba) { with_advance(o_0042ffc0); }
RT_WRAP(00432520, bra_advance_rs) { with_advance(o_00432520); }
RT_WRAP(00434ae0, bra_advance_mg) { with_advance(o_00434ae0); }
RT_WRAP(00437040, bra_advance_ce) { with_advance(o_00437040); }
RT_WRAP(00438230, bra_advance_pr) { with_advance(o_00438230); }
RT_WRAP(00439680, bra_advance_pe) { with_advance(o_00439680); }
RT_WRAP(0043a870, bra_advance_rj) { with_advance(o_0043a870); }
RT_WRAP(0043cef0, bra_advance_sp) { with_advance(o_0043cef0); }
/* The advance of BraRegNorth (0x436030: the Paraense and the 12 new objects), BraRegCentral 0x431240, BraRegGoias
 * 0x4338a0 and BraRegSanta 0x43bec0: thiscall, no argument, as the others (ret at 0x4360aa, 0x4312ba, 0x43391a,
 * 0x43bf3a). */
void o_00436030(void);
void o_00431240(void);
void o_004338a0(void);
void o_0043bec0(void);
RT_WRAP(00436030, bra_advance_north) { with_advance(o_00436030); }
RT_WRAP(00431240, bra_advance_mt) { with_advance(o_00431240); }
RT_WRAP(004338a0, bra_advance_go) { with_advance(o_004338a0); }
RT_WRAP(0043bec0, bra_advance_sc) { with_advance(o_0043bec0); }

/* ---- The handlers that know the class's stages ---- */

static int plays_form(uint32_t obj) { return state_index(obj) >= 0 && form_now(obj, NULL) != NULL; }

void o_00430210(void);
void o_00434d90(void);
RT_WRAP(00430210, bra_result_final)
{
    if (plays_form(cpu.ecx)) rt_ret_stdcall(0, 6);
    else o_00430210();
}
RT_WRAP(00434d90, bra_result_halves)
{
    if (plays_form(cpu.ecx)) rt_ret_stdcall(0, 6);
    else o_00434d90();
}
/* BraRegCentral::update_staff_records_for_status 0x4314e0 (Central and Goiás, vtable +0x44; ret 0x18 at 0x431519, as
 * 0x430210 at 0x430249). */
void o_004314e0(void);
RT_WRAP(004314e0, bra_result_knockout)
{
    if (plays_form(cpu.ecx)) rt_ret_stdcall(0, 6);
    else o_004314e0();
}

void o_00432770(void);
void o_0043ab20(void);
#define F_BASE_NEWS 0x0048c6d0u             /* Comp::build_fate_news_text, where the classes send their other cases */
RT_WRAP(00432770, bra_news_final)
{
    if (plays_form(cpu.ecx)) rt_jump(F_BASE_NEWS);
    else o_00432770();
}
RT_WRAP(0043ab20, bra_news_halves)
{
    if (plays_form(cpu.ecx)) rt_jump(F_BASE_NEWS);
    else o_0043ab20();
}

/* The honours: the champion in row 0 and the runner-up in row 1 for League::record_season_honours. */
static int honours(uint32_t obj)
{
    uint32_t club[BRA_CLUBS_MAX], rows[BRA_CLUBS_MAX];
    const BraForm *f = state_index(obj) >= 0 ? form_now(obj, club) : NULL;
    if (!f) return 0;
    BraSeason s;
    int at[BRA_STAGES_MAX], made, c = replay(obj, f, club, &s, at, &made) == 1 ? season_bra_form_champion(f, &s) : -1,
              r = c >= 0 ? season_bra_form_runner_up(f, &s) : -1;
    int saved = 0;
    if (c >= 0) {
        if (r < 0 || r == c)
            for (int k = 0; k < f->clubs && (r < 0 || r == c); k++) r = number_of(f, club, rd32(g_mem, row_at(obj, k)));
        saved = season_po_rows_swap(obj, club[c], club[r], rows, BRA_CLUBS_MAX);
    }
    if (!rt_unwinding) call_this(F_LEAGUE_HONOURS, obj, 0, NULL);
    if (!rt_unwinding && saved) season_po_rows_restore(obj, rows, saved);
    if (!rt_unwinding) call_cdecl(F_CHAMPIONS_FILL, 0, NULL);
    return 1;
}

void o_00432970(void);
void o_00434ed0(void);
void o_004384e0(void);
void o_0043ad20(void);
static void with_honours(void (*original)(void))
{
    if (!honours(cpu.ecx)) original();
    else if (!rt_unwinding) rt_ret_stdcall(0, 0);
}
RT_WRAP(00432970, bra_honours_final) { with_honours(o_00432970); }
RT_WRAP(00434ed0, bra_honours_mg) { with_honours(o_00434ed0); }
RT_WRAP(004384e0, bra_honours_pr) { with_honours(o_004384e0); }
RT_WRAP(0043ad20, bra_honours_rj) { with_honours(o_0043ad20); }

void o_00435130(void);
void o_004386e0(void);
void o_0043af20(void);
static void with_result(void (*original)(void))
{
    if (plays_form(cpu.ecx)) rt_jump(F_BASE_ADD_RESULT);
    else original();
}
RT_WRAP(00435130, bra_add_result_mg) { with_result(o_00435130); }
RT_WRAP(004386e0, bra_add_result_pr) { with_result(o_004386e0); }
RT_WRAP(0043af20, bra_add_result_rj) { with_result(o_0043af20); }

/* The predicted places and the progress codes: the base's. */
void o_00430340(void);
void o_00432980(void);
void o_00434f80(void);
void o_00437290(void);
void o_00438590(void);
void o_004398d0(void);
void o_0043add0(void);
void o_0043d140(void);
void o_00432af0(void);
void o_004350d0(void);
static void or_base(void (*original)(void), uint32_t base)
{
    if (plays_form(cpu.ecx)) rt_jump(base);
    else original();
}
RT_WRAP(00430340, bra_predicted_ba) { or_base(o_00430340, F_BASE_PREDICTED); }
RT_WRAP(00432980, bra_predicted_rs) { or_base(o_00432980, F_BASE_PREDICTED); }
RT_WRAP(00434f80, bra_predicted_mg) { or_base(o_00434f80, F_BASE_PREDICTED); }
RT_WRAP(00437290, bra_predicted_ce) { or_base(o_00437290, F_BASE_PREDICTED); }
RT_WRAP(00438590, bra_predicted_pr) { or_base(o_00438590, F_BASE_PREDICTED); }
RT_WRAP(004398d0, bra_predicted_pe) { or_base(o_004398d0, F_BASE_PREDICTED); }
RT_WRAP(0043add0, bra_predicted_rj) { or_base(o_0043add0, F_BASE_PREDICTED); }
RT_WRAP(0043d140, bra_predicted_sp) { or_base(o_0043d140, F_BASE_PREDICTED); }
RT_WRAP(00432af0, bra_progress_final) { or_base(o_00432af0, F_BASE_PROGRESS); }
RT_WRAP(004350d0, bra_progress_halves) { or_base(o_004350d0, F_BASE_PROGRESS); }
/* set_predicted_positions of North 0x436280, Central 0x431610, Goiás 0x433b40, Santa 0x43c110 (no argument), and
 * BraRegGoias::set_club_progress 0x433cf0 (Central and Goiás, ret 0x14 at 0x433d29, as 0x432af0 at 0x432b29). */
void o_00436280(void);
void o_00431610(void);
void o_00433b40(void);
void o_0043c110(void);
void o_00433cf0(void);
RT_WRAP(00436280, bra_predicted_north) { or_base(o_00436280, F_BASE_PREDICTED); }
RT_WRAP(00431610, bra_predicted_mt) { or_base(o_00431610, F_BASE_PREDICTED); }
RT_WRAP(00433b40, bra_predicted_go) { or_base(o_00433b40, F_BASE_PREDICTED); }
RT_WRAP(0043c110, bra_predicted_sc) { or_base(o_0043c110, F_BASE_PREDICTED); }
RT_WRAP(00433cf0, bra_progress_knockout) { or_base(o_00433cf0, F_BASE_PROGRESS); }

/* ---- The exchange of the season change ---- */

/* The rows of the edition that ends, the clubs down from row `last` on. */
static void keep_field(uint32_t obj, int n, int last, int form)
{
    int st = state_index(obj);
    memset(&last_field[st], 0, sizeof last_field[st]);
    last_field[st].year = edition(obj);
    last_field[st].form = form;
    for (int i = 0; i < n && i < BRA_CLUBS_MAX; i++) {
        uint32_t c = rd32(g_mem, row_at(obj, i));
        if (i < last) last_field[st].stay[last_field[st].stay_n++] = c;
        else last_field[st].down[last_field[st].down_n++] = c;
    }
}

/* own gets the clubs of the rows before (the marks stay with the rows, so the pointers go back after the exchange). */
static int downs_last(uint32_t obj, uint32_t *own)
{
    uint32_t club[BRA_CLUBS_MAX];
    const BraForm *f = state_index(obj) >= 0 ? form_now(obj, club) : NULL;
    if (!f) {       /* an edition of the class's form: its last +0xc1 rows go down (0x42b454..0x42b463) */
        int n = (int16_t)rd16(g_mem, obj + OBJ_CLUBS), down = (int8_t)g_mem[obj + 0xc1u];
        int last = season_bra_pick_class_last(n, down);
        if (last >= 0 && n <= BRA_CLUBS_MAX && readable(rd32(g_mem, obj + OBJ_TABLE))) keep_field(obj, n, last, 0);
        return 0;
    }
    BraSeason s;
    int at[BRA_STAGES_MAX], made, n = f->clubs, last = n, count = 0;
    if (replay(obj, f, club, &s, at, &made) != 1) {     /* a form that was not played to its end: no club goes down */
        keep_field(obj, n, n, 1);
        return 0;
    }
    for (int i = 0; i < n; i++) own[i] = rd32(g_mem, row_at(obj, i));
    for (int k = f->downs - 1; k >= 0; k--) {
        int d = season_bra_form_down(f, &s, k);
        for (int i = 0; d >= 0 && d != season_bra_form_champion(f, &s) && i < last; i++)
            if (rd32(g_mem, row_at(obj, i)) == club[d]) {
                last--;
                wr32(g_mem, row_at(obj, i), rd32(g_mem, row_at(obj, last)));
                wr32(g_mem, row_at(obj, last), club[d]);
                count++;
                break;
            }
    }
    g_mem[obj + 0xc1u] = (uint8_t)count;
    keep_field(obj, n, last, 1);
    return n;
}

void o_0042b130(void);
RT_WRAP(0042b130, bra_state_exchange)
{
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    int32_t slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t obj[STATE_COUNT], own[STATE_COUNT][BRA_CLUBS_MAX];
    int n[STATE_COUNT], k = 0;
    for (int32_t i = 0; season_changing_rules() && readable(table) && i < slots && k < STATE_COUNT; i++) {
        uint32_t o = rd32(g_mem, table + 4u * (uint32_t)i);
        if (!readable(o) || state_index(o) < 0 || !(n[k] = downs_last(o, own[k]))) continue;
        obj[k++] = o;
    }
    o_0042b130();
    for (int i = 0; i < k && !rt_unwinding; i++)
        for (int r = 0; r < n[i]; r++) wr32(g_mem, row_at(obj[i], r), own[i][r]);
}
