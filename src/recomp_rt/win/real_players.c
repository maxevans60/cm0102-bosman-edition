/* Real new players (RULE_REAL_PLAYERS, 0.8.0 slice 33, issue 208). Functions, addresses and the save part:
 * docs/research/2026-12-02-real-players-entry-0.8.0.md.
 *
 * A player of the list (Seasons/real_players.tsv) takes over a new player that PLAYER_REGEN::
 * regenerate_as_youth_player 0x7abac0 makes when an old player retired, so the world keeps its size. He is due in
 * the season of his entry, and in the two seasons after it when he found no place, and only when his entry is later
 * than the start season of the game. The best potential goes first, then the lower row of the list. A player whom the game holds at its start is left out.
 *
 * 0x7abac0 gets his nation through the pool entry (youth_pool.c), and the two picks of a club give none in the call.
 * After the call his own values replace those of the new player: names, birth date, nations, bytes, abilities and
 * reputations. Then player_regen_sign_for_club 0x7a6f10 gives him his contract at his club.
 *
 * The save part bosman_real_players.dat, version 1, little endian, only with the option on:
 *   +0  u32 format version (1)
 *   +4  u32 length of the part in bytes
 *   +8  u32 count
 *   +12 u32 0
 *   +16 count u64 keys (real_player_key) of the players who joined or whom the game held at its start
 * A later version only adds fields after the keys; this version keeps them and the version. */
#include "win.h"
#include "season_english.h"
#include "real_players.h"
#include "name_rows.h"
#include "regen_rules_game.h"
#include "rules.h"
#include "save_part.h"
#include "season.h"
#include "season_names.h"
#include "youth_pool.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAFF_TABLE 0xae23bcu       /* 0x6e bytes a staff */
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define MANAGER_ROWS 16             /* the last staff are the human managers (0x7a6e73) */
#define NATION_TABLE 0xae23a8u      /* 0x122 bytes a nation */
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define CLUB_TABLE 0xae23b4u        /* 0x245 bytes a club, the last two of each nation are national teams (0x7ad107) */
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define SQUAD 50
#define GAME_DATE 0xae2c90u         /* s16 day of the year from 0, then the u16 year */
#define STAFF_STATE 0xae2d0cu       /* 0x4f bytes a staff: +0 the contract, +0xb the flags */
#define STATE_SIZE 0x4fu
#define NEWS 0xb7431cu
#define TRAINING 0xde1f44u          /* the training manager */

#define PART_NAME "bosman_real_players.dat"
#define PART_MIN 16u
#define PART_MAX (1u << 22)         /* only stops a damaged row from asking for a block of gigabytes */

/* ---- The list ---- */

static RealPlayer *list;
static RealClub *clubs;
static RealNation *nations;
static int players, club_rows, nation_rows;

static char *read_file(const char *name, char *path, size_t room)
{
    season_data_path(win_game_dir, name, path, room);
    FILE *f = host_fopen(path, "rb");
    if (!f) return NULL;
    char *text = NULL;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size >= 0 && size < 1 << 26) text = malloc((size_t)size + 1);
    if (text && fread(text, 1, (size_t)size, f) != (size_t)size) {
        free(text);
        text = NULL;
    }
    if (text) text[size] = 0;
    fclose(f);
    return text;
}

static int load_list(void)
{
    static int tried;
    if (tried) return players > 0;
    tried = 1;
    char path[1200];
    RealFault fault = {0, "no such file"};
    int n = -1, c = -1, k = -1;
    char *text = read_file("real_players.tsv", path, sizeof path);
    if (text) n = real_players_parse(text, &list, &fault);
    if (n >= 0 && (text = read_file("real_player_clubs.tsv", path, sizeof path))) c = real_clubs_parse(text, &clubs, &fault);
    if (c >= 0 && (text = read_file("real_player_nations.tsv", path, sizeof path)))
        k = real_nations_parse(text, &nations, &fault);
    if (k < 0) {
        fprintf(stderr, "recomp: real players: %s, line %d: %s; no real new players\n", path, fault.line, fault.why);
        return 0;
    }
    players = n, club_rows = c, nation_rows = k;
    fprintf(stderr, "recomp: real players: %d players from %s\n", players, path);
    return players > 0;
}

/* ---- The state of the game ---- */

static RealClosed closed;           /* what the save holds */
static uint8_t *out_now;            /* a byte a row of the list: closed, or no place for his names or nation */
static int scanned;                 /* out_now fits the game that runs */

static int logging(void)
{
    static int on = -1;
    if (on < 0) on = (getenv("RECOMP_REAL_PLAYERS_LOG") && *getenv("RECOMP_REAL_PLAYERS_LOG")) ||
                     (getenv("RECOMP_REAL_PLAYERS_NOW") && *getenv("RECOMP_REAL_PLAYERS_NOW"));
    return on;
}

/* RECOMP_REAL_PLAYERS_NOW=1, a test aid: every player of the list is due at once. His birth year moves so that he has
 * the age of his real entry. */
static int all_due(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_REAL_PLAYERS_NOW") && *getenv("RECOMP_REAL_PLAYERS_NOW");
    return on;
}

void real_players_reset(void)
{
    real_closed_free(&closed);
    scanned = 0;
}

int real_players_read(const char *host, RealClosed *out)
{
    memset(out, 0, sizeof *out);
    uint8_t *data = NULL;
    uint32_t size = 0;
    int result = save_part_read(host, PART_NAME, PART_MIN, PART_MAX, &data, &size);
    if (result == 1) result = real_closed_read(out, data, size);
    free(data);
    return result;
}

void real_players_take(RealClosed *c)
{
    real_players_reset();
    closed = *c;
    memset(c, 0, sizeof *c);
}

int real_players_part_needed(void)
{
    return rule_on(RULE_REAL_PLAYERS) && (closed.count || closed.tail_size);
}

int real_players_write(const char *host)
{
    uint32_t size = real_closed_size(&closed);
    uint8_t *data = malloc(size);
    if (!data) return 1;
    real_closed_write(&closed, data);
    int bad = save_part_add(host, PART_NAME, data, size);
    free(data);
    return bad;
}

/* Whom a real new player replaces (issue 261), kept after the keys in the save part: u32 "REPL", u32 count, then rows
 * of u32 staff id and 60 bytes of name (the game's Latin-1, with its end). Bytes of another kind there are left as
 * they are and no row is kept. */
#define REPL_MAGIC 0x4c504552u
#define REPL_HEAD 8u
#define REPL_ROW 64u

static uint32_t repl_count(void)
{
    uint32_t h[2];
    if (closed.tail_size < REPL_HEAD) return 0;
    memcpy(h, closed.tail, sizeof h);
    return h[0] == REPL_MAGIC && h[1] <= (closed.tail_size - REPL_HEAD) / REPL_ROW ? h[1] : 0;
}

static uint8_t *repl_find(uint32_t id)
{
    for (uint32_t i = 0, n = repl_count(); i < n; i++) {
        uint8_t *row = closed.tail + REPL_HEAD + REPL_ROW * i;
        if (!memcmp(row, &id, 4)) return row;
    }
    return NULL;
}

/* The staff id goes to another player. */
void real_players_forget(uint32_t id)
{
    uint8_t *row = repl_find(id);
    if (!row) return;
    uint32_t n = repl_count() - 1;
    memmove(row, closed.tail + REPL_HEAD + REPL_ROW * n, REPL_ROW);
    memcpy(closed.tail + 4, &n, 4);
    closed.tail_size = REPL_HEAD + REPL_ROW * n;
}

static void replaced_add(uint32_t id, const char *name)
{
    uint32_t n = repl_count(), magic = REPL_MAGIC;
    if (closed.tail_size && !n && memcmp(closed.tail, &magic, 4)) return;
    uint8_t *tail = realloc(closed.tail, REPL_HEAD + REPL_ROW * (n + 1));
    if (!tail) return;
    closed.tail = tail;
    uint8_t *row = tail + REPL_HEAD + REPL_ROW * n;
    memset(row, 0, REPL_ROW);
    memcpy(row, &id, 4);
    snprintf((char *)row + 4, REPL_ROW - 4, "%s", name);
    n++;
    memcpy(tail, &magic, 4);
    memcpy(tail + 4, &n, 4);
    closed.tail_size = REPL_HEAD + REPL_ROW * n;
}

const char *real_players_replaced(uint32_t id)
{
    uint8_t *row = repl_find(id);
    if (!row) return NULL;
    row[REPL_ROW - 1] = 0;
    return (const char *)row + 4;
}

static void close_player(int i)
{
    out_now[i] = 1;
    if (!real_closed_add(&closed, list[i].key)) fprintf(stderr, "recomp: real players: no memory\n");
}

static const char *name_at(uint32_t row) { return row ? (const char *)g_mem + row : ""; }

/* Once for each game or load, before the first new player: the players of the list whom the game holds. */
static int scan(void)
{
    if (scanned) return 1;
    if (!load_list()) return 0;
    free(out_now);
    out_now = calloc((size_t)players, 1);
    int *next = malloc((size_t)players * sizeof *next), first[256], held = 0;
    if (!out_now || !next) {
        free(next);
        return 0;
    }
    for (int i = 0; i < 256; i++) first[i] = -1;
    for (int i = players - 1; i >= 0; i--) {
        out_now[i] = (uint8_t)real_closed_has(&closed, list[i].key);
        next[i] = first[list[i].born_year & 255];
        first[list[i].born_year & 255] = i;
    }
    uint32_t staff = rd32(g_mem, STAFF_TABLE);
    int n = (int)rd32(g_mem, STAFF_COUNT) - MANAGER_ROWS;
    for (int k = 0; staff && k < n; k++) {
        uint32_t s = staff + (uint32_t)k * STAFF_SIZE;
        int year = (int)rd16(g_mem, s + 0x12), day = (int16_t)rd16(g_mem, s + 0x10);
        for (int i = first[year & 255]; i >= 0; i = next[i]) {
            if (out_now[i] || !real_same_person(&list[i], name_at(rd32(g_mem, s + 4)), name_at(rd32(g_mem, s + 8)),
                                                name_at(rd32(g_mem, s + 0xc)), year, day))
                continue;
            close_player(i);
            held++;
            if (logging())
                fprintf(stderr, "recomp: real players: held: %d %s %s %s\n", i, list[i].first, list[i].second, list[i].common);
        }
    }
    free(next);
    scanned = 1;
    fprintf(stderr, "recomp: real players: the game holds %d players of the list, %u are closed\n", held, closed.count);
    return 1;
}

static int season_now(void) { return real_season((int)rd16(g_mem, GAME_DATE + 2), (int16_t)rd16(g_mem, GAME_DATE)); }

static int due(int i, int season)
{
    return !out_now[i] && (all_due() || real_due(&list[i], season_start_year(), season));
}

static int nation_named(const char *name)
{
    uint32_t table = rd32(g_mem, NATION_TABLE);
    int n = (int)rd32(g_mem, NATION_COUNT);
    for (int i = 0; table && *name && i < n; i++)
        if (real_same_name(name, season_english_field(table + (uint32_t)i * NATION_SIZE, 4))) return i;
    return -1;
}

static int nation_of(const char *name)
{
    int row = nation_named(name);
    for (int i = 0; row < 0 && i < nation_rows; i++)
        if (!strcmp(nations[i].nation, name)) row = nation_named(nations[i].other);
    return row;
}

RealNew real_players_pick(void)
{
    RealNew n = {.list = -1};
    if (!rule_on(RULE_REAL_PLAYERS) || !scan()) return n;
    int season = season_now();
    for (;;) {
        int best = -1;
        for (int i = 0; i < players; i++)
            if (due(i, season) && (best < 0 || real_before(list, best, i))) best = i;
        if (best < 0) return n;
        const RealPlayer *r = &list[best];
        n.nation = nation_of(r->nation);
        if (n.nation >= 0 && name_rows_write(r->first, r->second, r->common, n.names)) {
            int second = nation_named(r->nation2);
            n.list = best;
            n.nation2 = second < 0 || second == n.nation ? 0 : rd32(g_mem, NATION_TABLE) + (uint32_t)second * NATION_SIZE;
            return n;
        }
        fprintf(stderr, "recomp: real players: no %s for player %d of the list\n", n.nation < 0 ? "nation" : "name rows", best);
        out_now[best] = 1;          /* not in the save: the next load tries again */
    }
}

static int in_call;
void real_players_in_call(int on) { in_call = on; }
int real_players_no_club(void) { return in_call; }

/* PLAYER_REGEN::pick_best_club_for_player 0x7ad0e0, thiscall (ret 4). The other pick, 0x7ad590, is in
 * youth_club_lists.c. */
void o_007ad0e0(void);
RT_WRAP(007ad0e0, real_players_best_club)
{
    if (in_call) {
        rt_ret_stdcall(0, 1);
        return;
    }
    o_007ad0e0();
}

/* A call of the original that changes memory only. Returns its result. rt_unwinding can be set after it. */
static uint32_t call(uint32_t target, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    if (self) cpu.ecx = self;
    uint32_t v = rt_callback(target, n, args);
    if (!rt_unwinding) cpu = saved;
    return v;
}

static int squad(uint32_t club)
{
    int n = 0;
    for (uint32_t k = 0; k < SQUAD; k++) n += rd32(g_mem, club + 0xd7 + 4 * k) != 0;
    return n;
}

/* A second team, as 0x7ad0e0 leaves it out: club_get_linked_b_team 0x540a50 (club, &first team, 1). */
static int second_team(uint32_t club)
{
    static uint32_t out;
    if (!out) out = win_static_alloc(4);
    wr32(g_mem, out, 0);
    uint32_t args[3] = {club, out, 1};
    return call(0x540a50u, 0, 3, args) && !rd32(g_mem, out);
}

/* His first club, or a club of his nation when that has no place or is not there. 0 for none. */
static uint32_t listed_club;        /* the club that the list names, as club_for found it: 0 for none (the log only) */

static uint32_t club_for(const RealPlayer *r, int nation, int *real)
{
    uint32_t table = rd32(g_mem, CLUB_TABLE), found = 0;
    uint32_t home = rd32(g_mem, NATION_TABLE) + (uint32_t)nation * NATION_SIZE;
    int n = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT), best = 0;
    for (int i = 0; i < n; i++) {
        uint32_t c = table + (uint32_t)i * CLUB_SIZE, where = rd32(g_mem, c + 0x53);
        if (!where) continue;
        int m = real_club_match(r, clubs, club_rows, nations, nation_rows, season_english_field(c, 4), season_english_field(where, 4));
        if (m > best) best = m, found = c;
    }
    listed_club = found;
    *real = found && squad(found) < SQUAD;
    if (*real) return found;
    uint32_t other = 0;
    for (int i = 0; i < n; i++) {
        uint32_t c = table + (uint32_t)i * CLUB_SIZE;
        if (rd32(g_mem, c + 0x53) != home || c == found || squad(c) >= SQUAD) continue;
        if (other && !real_club_better(rd32(g_mem, other + 0x57) != 0, (int16_t)rd16(g_mem, other + 0x80),
                                       rd32(g_mem, c + 0x57) != 0, (int16_t)rd16(g_mem, c + 0x80), r->entry_ca))
            continue;
        int second = second_team(c);
        if (rt_unwinding) return 0;
        if (!second) other = c;
    }
    return other;
}

/* The reputations as 0x7abac0 makes them, from his own ability: the lines at 0x7ac4ee to 0x7ac504 for the young, at
 * 0x7ac001 and 0x7ac124 for 20 and older, without the corrections that follow there for single ages. */
static void reputations(uint32_t p, int ca, int age)
{
    int home = regen_game_random(750) + 250 + ca * (age < 20 ? 20 : 30);
    int world = age < 20 ? regen_game_random(20) + 1 + ca * 5 : regen_game_random(200) + 1 + ca * 15;
    if (home < world) home = world + 10;
    wr16(g_mem, p + 9, (uint32_t)home);
    wr16(g_mem, p + 0xd, (uint32_t)world);
    wr16(g_mem, p + 0xb, (uint32_t)(home + regen_game_random(50)));
}

/* The training of the retired person, which stays with the player row and the slot. Training manager +0x651d: 6 bytes
 * a player row, the schedule +0 and the progress in the nibbles of +3, +4 and +5, which 0x8b3640 takes off and puts
 * back around 0x538ec0 and 0x538bc0. The new entry is that of a new game (0x8b3c50). Position training: +5 bit 0x10,
 * and the rows of 8 bytes at +0x6521 (count +0x6525), sorted by staff id (0x8b49b0, 0x8b4b20). */
static void clear_training(uint32_t s, uint32_t p)
{
    uint32_t t = rd32(g_mem, TRAINING);
    if (!t || !rd32(g_mem, t + 0x651d)) return;
    uint32_t e = rd32(g_mem, t + 0x651d) + rd32(g_mem, p) * 6, rows = rd32(g_mem, t + 0x6521), kept = 0;
    memset(g_mem + e, 0, 6);
    g_mem[e] = (int8_t)g_mem[p + 0xf] < 15 ? 1 : 6;
    wr16(g_mem, e + 1, rd16(g_mem, t + 0x688d));   /* the count of the last update (0x8b1750): no steps to make up */
    uint32_t n = rows ? rd32(g_mem, t + 0x6525) : 0;
    for (uint32_t i = 0; i < n; i++) {
        if (rd32(g_mem, rows + 8 * i) == rd32(g_mem, s)) continue;
        if (kept != i) memmove(g_mem + rows + 8 * kept, g_mem + rows + 8 * i, 8);
        kept++;
    }
    if (kept != n) wr32(g_mem, t + 0x6525, kept);
}

void real_players_enter(uint32_t self, uint32_t s, const RealNew *n, const char *replaced)
{
    if (replaced[0]) replaced_add(rd32(g_mem, s), replaced);
    const RealPlayer *r = &list[n->list];
    uint32_t p = rd32(g_mem, s + 0x61), nation = rd32(g_mem, NATION_TABLE) + (uint32_t)n->nation * NATION_SIZE;
    int year = (int)rd16(g_mem, GAME_DATE + 2), day = (int16_t)rd16(g_mem, GAME_DATE);
    int born = r->born_year + (all_due() ? season_now() - r->entry : 0);
    int age = youth_pool_age(year, day, born, r->born_day), ca = r->entry_ca < r->pa ? r->entry_ca : r->pa;
    close_player(n->list);
    for (uint32_t k = 0; k < 3; k++) wr32(g_mem, s + 4 + 4 * k, n->names[k]);
    wr16(g_mem, s + 0x10, (uint32_t)r->born_day);       /* a Date (0x549ef0): +4 says that the day counts 29 February */
    wr16(g_mem, s + 0x12, (uint32_t)born);
    wr32(g_mem, s + 0x14, 0);
    wr16(g_mem, s + 0x18, (uint32_t)age);               /* 0x53ab90 at 0x7ac761 */
    wr32(g_mem, s + 0x1a, nation);
    wr32(g_mem, s + 0x1e, n->nation2);
    real_player_make(r, (int8_t)g_mem[nation + 0x76], g_mem + p, g_mem + s + 0x56, regen_game_random);
    if (rt_unwinding) return;
    g_mem[p + 0x45] = 10;                               /* as the load (0x536285) */
    clear_training(s, p);
    wr16(g_mem, p + 5, (uint32_t)r->attr_ca);           /* the load normalises with the ability of the bytes */
    wr16(g_mem, p + 7, (uint32_t)r->pa);
    uint32_t args[2] = {s};
    call(0x538ec0u, 0, 1, args);                        /* as 0x538a62 and 0x538a68 */
    if (rt_unwinding) return;
    call(0x538bc0u, 0, 1, args);
    if (rt_unwinding) return;
    wr16(g_mem, p + 5, (uint32_t)ca);
    reputations(p, ca, age);
    if (rt_unwinding) return;
    int real;
    uint32_t club = club_for(r, n->nation, &real);
    if (rt_unwinding) return;
    if (club) {
        args[1] = club;
        call(0x7a6f10u, self, 2, args);                 /* player_regen_sign_for_club, ret 8 */
        if (rt_unwinding) return;
        uint32_t of[1] = {club};
        if (age < 19 && call(0x7875e0u, rd32(g_mem, NEWS), 1, of) && !rt_unwinding)    /* 0x7acec9 to 0x7aced6 */
            call(0x7a8ba0u, self, 2, args);
        if (rt_unwinding) return;
    }
    if (logging())
        fprintf(stderr, "recomp: real players: joined: %d/%d %d staff %u %s: %s%s%s\n", day, year, n->list, rd32(g_mem, s),
                !club ? "no club" : real ? "his club" : "a club of his nation", club ? win_str(club + 4) : "",
                real ? "" : listed_club ? " | listed club full: " : " | listed club not in game: ",
                real ? "" : listed_club ? win_str(listed_club + 4) : r->club);
}

/* The test aid: up to 250 free agents a day go through 0x7abac0 as if they had retired, until every listed player is
 * in. The pool gets the player data of each (add_player_data_to_pool 0x7a8350, ret 0xc), so it keeps its size. */
void real_players_test_day(uint32_t self)
{
    static int at;
    if (!all_due() || rt_unwinding || !rule_on(RULE_REAL_PLAYERS) || !scan()) return;
    uint32_t staff = rd32(g_mem, STAFF_TABLE), state = rd32(g_mem, STAFF_STATE), nation0 = rd32(g_mem, NATION_TABLE);
    int n = (int)rd32(g_mem, STAFF_COUNT) - MANAGER_ROWS, made = 0, left = 0;
    for (int i = 0; i < players; i++) left += !out_now[i];
    if (at >= n) at = 0;
    for (int k = 0; k < n && left > 0 && made < 250; k++, at = (at + 1) % n) {
        uint32_t s = staff + (uint32_t)at * STAFF_SIZE, flags = state + (uint32_t)at * STATE_SIZE + 0xb;
        uint32_t nation = rd32(g_mem, s + 0x1a);
        if (!rd32(g_mem, s + 0x61) || rd32(g_mem, s + 0x39) || rd32(g_mem, s + 0x69) || !nation || (g_mem[flags] & 0x30) ||
            (int32_t)rd32(g_mem, flags - 0xb) >= 0 || (rd32(g_mem, s + 0x1a) - nation0) % NATION_SIZE ||
            (int)rd16(g_mem, s + 0x12) + 16 > (int)rd16(g_mem, GAME_DATE + 2))
            continue;
        uint32_t args[3] = {(uint32_t)at, rd32(g_mem, nation), 0};
        call(0x7a8350u, self, 3, args);
        if (rt_unwinding) return;
        g_mem[flags] |= 0x10;
        uint32_t slot[1] = {s};
        call(0x7abac0u, self, 1, slot);
        if (rt_unwinding) return;
        made++;
        left--;
    }
    if (made) fprintf(stderr, "recomp: real players: test aid: %d players today, %d left\n", made, left);
}
