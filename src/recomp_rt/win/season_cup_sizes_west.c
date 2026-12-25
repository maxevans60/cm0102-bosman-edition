/* The cups of western Europe take the real divisions (0.7.2 league sizes, slice 5; spec
 * docs/specs/2026-11-13-league-sizes-0.7.2-spec.md, D14). */
#include "win.h"
#include "../rt.h"
#include "season.h"
#include "season_change.h"
#include "season_cup_sizes_west.h"
#include "season_names.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUBS 0xae23b4u             /* the club table (0x245 bytes a club) */
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u      /* the clubs are [0xae235c] - 2 * [0xae2350]; the national sides follow */
#define NATIONS 0xae23a8u           /* the nation table, 0x122 bytes a nation */
#define CLUB_SIZE 0x245u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u
#define CLUB_LAST_DIVISION 0x5bu
#define CLUB_LAST_POSITION 0x5fu
#define CLUB_REPUTATION 0x80u
#define CLUB_SQUAD 0xd7u            /* 50 player pointers (0x90d43a) */
#define SQUAD_SLOTS 50
#define SQUAD_LEAST 15              /* fill_fixture_squads 0x90d45f */
#define RECORD_LEVEL 0x69u
#define LOWER 0x9cf764u             /* A Lower Division */
#define NO_LEVEL (-1000)

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* As season_sizes.c: a season game with the sizes on (RECOMP_LEAGUE_SIZES=off: the original's counts). */
static int sizes_on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_LEAGUE_SIZES") && !strcmp(getenv("RECOMP_LEAGUE_SIZES"), "off");
    return !off && season_game_changes();
}

static int logging(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_SIZE_LOG") && *getenv("RECOMP_SIZE_LOG");
    return on;
}

static int club_count(void) { return (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT); }

static uint32_t club_at(int i) { return rd32(g_mem, CLUBS) + (uint32_t)i * CLUB_SIZE; }

/* The nation pointer of a nation key id global, as the cups compare it (0x5512fa..0x551318). */
static uint32_t nation_of_key(uint32_t key) { return rd32(g_mem, NATIONS) + rd32(g_mem, key) * 0x122u; }

/* The record id of a club's division, -1 for none. */
static int32_t division_id(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION);
    return readable(d) ? (int32_t)rd32(g_mem, d) : -1;
}

static int level_of(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION);
    return readable(d) ? (int16_t)rd16(g_mem, d + RECORD_LEVEL) : NO_LEVEL;
}

static int in_key(uint32_t club, uint32_t key) { return key && division_id(club) == (int32_t)rd32(g_mem, key); }

/* The players of a club (the slots that fill_fixture_squads 0x90d2f0 counts). */
static int squad_of(uint32_t club)
{
    int n = 0;
    for (int i = 0; i < SQUAD_SLOTS; i++) n += rd32(g_mem, club + CLUB_SQUAD + 4u * (uint32_t)i) != 0;
    return n;
}

/* The clubs of up to five divisions (key id globals, 0 for none). */
static int clubs_of(const uint32_t *keys, int nkeys)
{
    int n = 0, count = club_count();
    if (!readable(rd32(g_mem, CLUBS))) return -1;
    for (int i = 0; i < count; i++)
        for (int k = 0; k < nkeys; k++)
            if (in_key(club_at(i), keys[k])) {
                n++;
                break;
            }
    return n;
}

/* The best club of a nation for an empty place that is not taken yet. */
static uint32_t best_club(uint32_t nation, const uint32_t *skip, int nskip, int none_only,
                          int (*taken)(uint32_t, void *), void *ctx)
{
    uint32_t best = 0, most = 0;
    int count = club_count(), most_players = -1;
    for (int i = 0; i < count; i++) {
        uint32_t c = club_at(i);
        if (rd32(g_mem, c + CLUB_NATION) != nation) continue;
        if (none_only && readable(rd32(g_mem, c + CLUB_DIVISION))) continue;
        int skipped = 0;
        for (int k = 0; k < nskip && !skipped; k++) skipped = in_key(c, skip[k]);
        if (skipped || taken(c, ctx)) continue;
        int players = squad_of(c);
        if (players < SQUAD_LEAST) {
            if (players > most_players) most = c, most_players = players;
            continue;
        }
        if (best) {
            int lc = level_of(c), lb = level_of(best);
            if (lc < lb || (lc == lb && (int16_t)rd16(g_mem, c + CLUB_REPUTATION) <=
                                         (int16_t)rd16(g_mem, best + CLUB_REPUTATION)))
                continue;
        }
        best = c;
    }
    return best ? best : most;
}

/* ---- Belgian Cup ---- */

static const uint32_t BEL_KEYS[] = {0x9cf7c4u, 0x9cf5a4u, 0x9cf5a8u, 0x9cf5a0u, 0x9cf59cu};
#define BEL_PLACES 112

uint32_t rt_bel_cup_lower(uint32_t original, uint32_t pool)
{
    if (!sizes_on()) return original;
    int top = clubs_of(BEL_KEYS, 5), want = BEL_PLACES - top, have = (int16_t)(pool & 0xffffu);
    if (top < 0 || want < 1) return original;
    if (want > have) want = have;
    if (want < 1) return original;
    static int said = -1;
    if (logging() && want != said) {
        said = want;
        fprintf(stderr, "recomp: cup sizes: Belgian Cup: %d lower clubs of %d in the pool, %d of the divisions "
                        "(the original takes 44)\n", want, have, top);
    }
    return (uint32_t)want;
}

uint32_t rt_bel_cup_place(uint32_t original, uint32_t taken)
{
    return sizes_on() ? taken * 6u : original;
}

/* ---- Dutch Cup ---- */

static const uint32_t HOL_KEYS[] = {0x9cf56cu, 0x9cf568u};
#define HOL_PLACES 86

uint32_t rt_hol_cup_lower(uint32_t original, uint32_t esp)
{
    if (!sizes_on()) return original;
    int top = clubs_of(HOL_KEYS, 2), want = HOL_PLACES - top, pool = (int16_t)rd16(g_mem, esp + 0x10u);
    if (top < 0) return original;
    if (want > pool) want = pool;
    if (want < 1) want = 1;                   /* the copy loop (dec edx, jne at 0x5f49f7) needs 1 or more */
    static int said = -1;
    if (logging() && want != said) {
        said = want;
        fprintf(stderr, "recomp: cup sizes: Dutch Cup: %d lower clubs of %d in the pool, %d of the two divisions "
                        "(the original takes 50)\n", want, pool, top);
    }
    return (uint32_t)want;
}

/* ---- Danish Cup ---- */

#define DEN_NATION 0x9cf2c0u
#define DEN_PLACES 92
#define ENTRY 6u

struct list6 { uint32_t list; int n; };

static int in_list6(uint32_t club, void *ctx)
{
    struct list6 *l = ctx;
    for (int i = 0; i < l->n; i++)
        if (rd32(g_mem, l->list + ENTRY * (uint32_t)i) == club) return 1;
    return 0;
}

#define MOST_PLACES 256

/* A cup with a list of 6-byte places. */
static int fill_short(uint32_t cup, int places, uint32_t nation_key, const uint32_t *keys, int nkeys, int none_only,
                      const char *name)
{
    uint32_t list = rd32(g_mem, cup + 0xa7u);
    int count = (int16_t)rd16(g_mem, cup + 0x3eu), placed = 0, lower = 0;
    if (!readable(list) || count != places || count > MOST_PLACES || !readable(rd32(g_mem, CLUBS))) return 0;
    while (placed < count && readable(rd32(g_mem, list + ENTRY * (uint32_t)placed))) placed++;
    for (int top = 0; lower < placed && !top; lower += !top) {
        uint32_t c = rd32(g_mem, list + ENTRY * (uint32_t)lower);
        for (int k = 0; k < nkeys && !top; k++) top = in_key(c, keys[k]);
    }
    struct list6 l = {list, placed};
    uint32_t nation = nation_of_key(nation_key), add[MOST_PLACES];
    int k = 0;
    while (placed + k < count) {
        uint32_t c = best_club(nation, keys, nkeys, none_only, in_list6, &l);
        if (!c) break;
        add[k++] = c;
        wr32(g_mem, list + ENTRY * (uint32_t)(placed + k - 1), c);    /* the next search sees it in the list */
        l.n = placed + k;
    }
    /* move the divisions up by k and put the new clubs before them */
    for (int i = placed - 1; i >= lower; i--) {
        uint32_t from = list + ENTRY * (uint32_t)i, to = list + ENTRY * (uint32_t)(i + k);
        wr32(g_mem, to, rd32(g_mem, from));
        g_mem[to + 4] = g_mem[from + 4];
        g_mem[to + 5] = g_mem[from + 5];
    }
    for (int j = 0; j < k; j++) {
        uint32_t at = list + ENTRY * (uint32_t)(lower + j);
        wr32(g_mem, at, add[j]);
        g_mem[at + 4] = 0;
        g_mem[at + 5] = 0;
    }
    if (logging() || placed + k < count)
        fprintf(stderr, "recomp: cup sizes: %s: %d lower clubs, %d of the divisions, %d more clubs of the nation%s\n",
                name, lower, placed - lower, k, placed + k < count ? " (still short)" : "");
    if (placed + k < count) {          /* why: the nation's clubs that the cup does not hold */
        int none = 0, none_squad = 0, other = 0, other_squad = 0, n = club_count();
        for (int i = 0; i < n; i++) {
            uint32_t c = club_at(i);
            if (rd32(g_mem, c + CLUB_NATION) != nation || in_list6(c, &l)) continue;
            int sq = squad_of(c) >= SQUAD_LEAST, nd = !readable(rd32(g_mem, c + CLUB_DIVISION));
            none += nd, none_squad += nd && sq, other += !nd, other_squad += !nd && sq;
        }
        fprintf(stderr, "recomp: cup sizes: %s: the nation's clubs out of the cup: %d with no division (%d with 15 "
                        "players), %d in a division (%d with 15 players)\n", name, none, none_squad, other, other_squad);
    }
    return placed + k == count;
}

void o_00551240(void);

/* DenCup::collect_entrants 0x551240, thiscall (cup), returns 1 with 92 clubs. */
RT_WRAP(00551240, den_cup_entrants)
{
    uint32_t cup = cpu.ecx;
    o_00551240();
    if (!sizes_on() || cpu.eax) return;
    static const uint32_t keys[] = {0x9cf5b4u, 0x9cf5b0u, 0x9cf5acu};
    cpu.eax = (uint32_t)fill_short(cup, DEN_PLACES, DEN_NATION, keys, 3, 1, "Danish Cup");
}

/* ---- Coppa Italia Serie C ---- */

#define ITA_NATION 0x9cf360u
#define ITA_A 0x9cf570u
#define ITA_B 0x9cf574u
#define ITA_C_PLACES 90

struct list4 { uint32_t list; int n; };

static int in_list4(uint32_t club, void *ctx)
{
    struct list4 *l = ctx;
    for (int i = 0; i < l->n; i++)
        if (rd32(g_mem, l->list + 4u * (uint32_t)i) == club) return 1;
    return 0;
}

/* At `mov eax, 0x50` (0x63e109), after the first pass: esi the cup, edi the clubs it placed. */
uint32_t rt_ita_c_cup_fill(uint32_t original, uint32_t cup, uint32_t placed)
{
    if (!sizes_on()) return original;
    uint32_t list = rd32(g_mem, cup + 0xeeu);
    int count = (int)rd32(g_mem, cup + 0xf2u), n = (int)placed, from = n;
    if (!readable(list) || count != ITA_C_PLACES || n >= count || n < 1) return original;
    static const uint32_t skip[] = {ITA_A, ITA_B, 0x9cf578u, 0x9cf57cu, 0x9cf580u, 0x9cf584u, 0x9cf588u};
    struct list4 l = {list, n};
    uint32_t nation = nation_of_key(ITA_NATION);
    while (n < count) {
        uint32_t c = best_club(nation, skip, 7, 0, in_list4, &l);
        if (!c) break;
        wr32(g_mem, list + 4u * (uint32_t)n++, c);
        l.n = n;
    }
    if (n < count) {                     /* none left: the places hold a club, never a value of the block */
        for (int i = n; i < count; i++) wr32(g_mem, list + 4u * (uint32_t)i, rd32(g_mem, list + 4u * (uint32_t)(i % from)));
        fprintf(stderr, "recomp: cup sizes: Coppa Italia Serie C: only %d of %d clubs\n", n, count);
    }
    if (logging())
        fprintf(stderr, "recomp: cup sizes: Coppa Italia Serie C: %d clubs of Serie C, %d from below\n", from, n - from);
    return original;
}

/* ---- Coppa Italia ---- */

#define ITA_CUP_PLACES 48
#define ITA_CUP_POOL 32

static int required(uint32_t club) { return in_key(club, ITA_A) || in_key(club, ITA_B); }

/* After ItaCup. */
void season_cup_sizes_ita_cup(uint32_t cup)
{
    if (!sizes_on()) return;
    uint32_t list = rd32(g_mem, cup + 0xeeu), nation = nation_of_key(ITA_NATION);
    int count = (int)rd32(g_mem, cup + 0xf2u), moved = 0, missing = 0, clubs = club_count();
    if (!readable(list) || count != ITA_CUP_PLACES || !readable(rd32(g_mem, CLUBS))) return;
    for (int i = 0; i < clubs; i++) {
        uint32_t c = club_at(i);
        if (rd32(g_mem, c + CLUB_NATION) != nation || !required(c)) continue;
        int in = 0;
        for (int j = 0; j < count && !in; j++) in = rd32(g_mem, list + 4u * (uint32_t)j) == c;
        if (in) continue;
        int weakest = -1;
        for (int j = 0; j < ITA_CUP_POOL; j++) {
            uint32_t o = rd32(g_mem, list + 4u * (uint32_t)j);
            if (readable(o) && required(o)) continue;
            if (!readable(o)) {
                weakest = j;
                break;
            }
            if (weakest >= 0) {
                uint32_t w = rd32(g_mem, list + 4u * (uint32_t)weakest);
                int po = g_mem[o + CLUB_LAST_POSITION], pw = g_mem[w + CLUB_LAST_POSITION];
                if (po < pw || (po == pw && (int16_t)rd16(g_mem, o + CLUB_REPUTATION) >=
                                              (int16_t)rd16(g_mem, w + CLUB_REPUTATION)))
                    continue;
            }
            weakest = j;
        }
        if (weakest < 0) {
            missing++;
            continue;
        }
        wr32(g_mem, list + 4u * (uint32_t)weakest, c);
        moved++;
    }
    if ((moved && logging()) || missing)
        fprintf(stderr, "recomp: cup sizes: Coppa Italia: %d clubs of Serie A and B take pool places%s\n", moved,
                missing ? " (some find no place)" : "");
}

/* ---- French Cup ---- */

void o_005baa50(void);

/* FraCup::collect_entrants 0x5baa50, thiscall (cup), returns 1 with 222 clubs (sete at 0x5bae36). */
RT_WRAP(005baa50, fra_cup_entrants)
{
    uint32_t cup = cpu.ecx;
    o_005baa50();
    if (!sizes_on() || cpu.eax) return;
    static const uint32_t keys[] = {0x9cf5d0u, 0x9cf5ccu};
    cpu.eax = (uint32_t)fill_short(cup, 222, 0x9cf300u, keys, 2, 0, "French Cup");
}

/* After FraLgeCup::collect_entrants 0x5bd160 (its wrap in season_sizes.c) left the list short. */
int season_cup_sizes_fra_lge(uint32_t cup)
{
    if (!sizes_on()) return 0;
    static const uint32_t keys[] = {0x9cf5d4u, 0x9cf5d0u, 0x9cf5ccu};
    return fill_short(cup, 54, 0x9cf300u, keys, 3, 0, "French League Cup");
}

/* ---- French background leagues: the CFA and the French Lower Division ---- */

#define CFA_PLACES 0x48
#define LOWER_PLACES 0x28
#define CLUB_ZONE 0x60u
#define CFA_ZONE 0x9cf5d8u

struct zoned { struct list4 l; int want_zone; uint32_t zone; };

/* Taken: in the array, or (in the first pass) not in the zone that the league's own loop takes. */
static int not_zoned(uint32_t club, void *ctx)
{
    struct zoned *z = ctx;
    if (in_list4(club, &z->l)) return 1;
    if (!z->want_zone) return 0;
    uint32_t r = rd32(g_mem, club + CLUB_ZONE);
    return z->zone ? !(readable(r) && rd32(g_mem, r) == rd32(g_mem, z->zone)) : r != 0;
}

/* Fills a league's club array (4 bytes a club, `count` placed) to `places` with French clubs from below the National:
 * first the clubs of the zone that the league's loop takes (zone_key, or no zone for 0), then any. */
static uint32_t fill_french_league(uint32_t array, uint32_t count, int places, uint32_t zone_key, const char *name)
{
    int n = (int16_t)(count & 0xffffu), from = n;
    if (!sizes_on() || n >= places || n < 0) return count;
    static const uint32_t skip[] = {0x9cf5d4u, 0x9cf5d0u, 0x9cf5ccu};
    struct zoned z = {{array, n}, 1, zone_key};
    uint32_t nation = nation_of_key(0x9cf300u);
    for (int pass = 0; pass < 2 && n < places; pass++) {
        z.want_zone = pass == 0;
        while (n < places) {
            uint32_t c = best_club(nation, skip, 3, 0, not_zoned, &z);
            if (!c) break;
            wr32(g_mem, array + 4u * (uint32_t)n++, c);
            z.l.n = n;
        }
    }
    fprintf(stderr, "recomp: cup sizes: %s: %d clubs, %d more from below the National%s\n", name, from, n - from,
            n < places ? " (still short)" : "");
    return (count & 0xffff0000u) | (uint32_t)n;
}

/* FraCfa. */
uint32_t rt_fra_cfa_fill(uint32_t array, uint32_t count)
{
    return fill_french_league(array, count, CFA_PLACES, CFA_ZONE, "CFA");
}

/* The constructor of the French Lower Division 0x5bd600. */
uint32_t rt_fra_lower_fill(uint32_t array, uint32_t count)
{
    return fill_french_league(array, count, LOWER_PLACES, 0, "French Lower Division");
}
