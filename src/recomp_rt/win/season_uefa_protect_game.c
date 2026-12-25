/* Country protection in the UEFA qualifying and play-off rounds, the game part (0.7.4 slice 33, issue 68, L12; the
 * repair: season_uefa_protect.c). */
#include "win.h"
#include "season_comps.h"
#include "season_uefa.h"
#include "season_uefa_protect.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CL_VTABLE 0x0096a1d0u
#define UC_VTABLE 0x00970790u
#define F_RANDOM 0x0090cfc0u
#define ROUND_SIZE 0x68u
#define TIE_SIZE 0x35u
#define ENTRY 6u
#define SOURCE_DEPTH 4

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int env_is(const char *name, const char *value)
{
    const char *v = getenv(name);
    return v && !strcmp(v, value);
}

static int game_random(int n, void *ctx)
{
    (void)ctx;
    uint32_t a[1] = {(uint32_t)n};
    Cpu saved = cpu;
    uint32_t k = rt_callback(F_RANDOM, 1, a);
    if (rt_unwinding) return -1;
    cpu = saved;
    return (int)k;
}

typedef struct {
    uint32_t cup, recs, arr, entries;
    int rounds, slots;
} Cup;

static uint32_t tie_at(const Cup *c, int r, int t)
{
    if (r < 0 || r >= c->rounds || t < 0 || t >= (int16_t)rd16(g_mem, c->recs + ROUND_SIZE * (uint32_t)r + 0x1a))
        return 0;
    uint32_t ties = rd32(g_mem, c->arr + 4u * (uint32_t)r);
    return readable(ties) ? ties + TIE_SIZE * (uint32_t)t : 0;
}

static uint32_t club_of(const Cup *c, int slot)
{
    if (slot < 0 || slot >= c->slots) return 0;
    uint32_t club = rd32(g_mem, c->entries + ENTRY * (uint32_t)slot);
    return readable(club) ? club : 0;
}

static void add_nation(SeasonProtectSide *s, uint32_t nation)
{
    if (!nation) return;
    for (int i = 0; i < s->nations; i++)
        if (s->nation[i] == nation) return;
    if (s->nations < SEASON_PROTECT_MAX_NATIONS) s->nation[s->nations++] = nation;
}

/* The nations that side h of tie (r, t) can hold. */
static void side_nations(const Cup *c, int r, int t, int h, int depth, SeasonProtectSide *s)
{
    uint32_t tie = tie_at(c, r, t);
    if (!tie) return;
    int16_t slot = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)h);
    if (slot >= 0) {
        uint32_t club = club_of(c, slot);
        if (club) add_nation(s, rd32(g_mem, club + 0x53));
        return;
    }
    int16_t src_t = (int16_t)rd16(g_mem, tie + 0xau + 2u * (uint32_t)h);
    int16_t src_r = (int16_t)rd16(g_mem, tie + 0xeu + 2u * (uint32_t)h);
    if (depth <= 0 || src_r < 0 || src_r >= r || src_t < 0) return;
    side_nations(c, src_r, src_t, 0, depth - 1, s);
    side_nations(c, src_r, src_t, 1, depth - 1, s);
}

static const char *cup_name(uint32_t cup, char kind)
{
    if (kind == 'c') return "Champions League";
    if (season_uefa_cup_kind(cup) == 'k') return "Conference League";
    return (int16_t)rd16(g_mem, cup + 0x40) >= 2009 ? "Europa League" : "UEFA Cup";
}

static int qualifying_code(int code)
{
    return code == 220 || code == 230 || code == 240 || code == 250 || code == 260 || code == 270;
}

static void describe(const SeasonProtectSide *s, char *out, size_t room)
{
    out[0] = 0;
    for (int i = 0; i < s->nations; i++)
        snprintf(out + strlen(out), room - strlen(out), "%s%u", i ? "/" : "", s->nation[i]);
    if (!s->nations) snprintf(out, room, "-");
}

static void log_ties(const Cup *c, const char *name, int code, int r, int ties)
{
    int year = (int16_t)rd16(g_mem, c->cup + 0x40);
    for (int t = 0; t < ties; t++) {
        SeasonProtectSide s[2];
        char n[2][96];
        const char *club[2];
        uint32_t tie = tie_at(c, r, t);
        for (int h = 0; h < 2; h++) {
            memset(&s[h], 0, sizeof s[h]);
            side_nations(c, r, t, h, SOURCE_DEPTH, &s[h]);
            describe(&s[h], n[h], sizeof n[h]);
            uint32_t k = tie ? club_of(c, (int16_t)rd16(g_mem, tie + 2u * (uint32_t)h)) : 0;
            club[h] = k ? win_str(k + 4) : "(winner to come)";
        }
        fprintf(stderr, "recomp: uefa: protect tie: %s %d/%02d code %d tie %d: %.30s [%s] v %.30s [%s] %s\n", name,
                year, (year + 1) % 100, code, t, club[0], n[0], club[1], n[1],
                season_protect_clash(&s[0], &s[1]) ? "CLASH" : "ok");
    }
}

/* Repairs round r of cup (repair 0: only the log of RECOMP_UEFA_TIES). */
static void protect_round(uint32_t cup, int r, int repair)
{
    uint32_t vt = rd32(g_mem, cup);
    char kind = vt == CL_VTABLE ? 'c' : vt == UC_VTABLE ? 'e' : 0;
    if (!kind) return;
    Cup c = {cup, rd32(g_mem, cup + 0xa3), rd32(g_mem, cup + 0xad), rd32(g_mem, cup + 0xa7),
             (int16_t)rd16(g_mem, cup + 0x3c), (int16_t)rd16(g_mem, cup + 0x3e)};
    if (!readable(c.recs) || !readable(c.arr) || !readable(c.entries) || r < 0 || r >= c.rounds) return;
    uint32_t rec = c.recs + ROUND_SIZE * (uint32_t)r;
    int code = (int16_t)rd16(g_mem, rec + 7), ties = (int16_t)rd16(g_mem, rec + 0x1a);
    if (!qualifying_code(code)) return;
    if (ties < 1 || ties > SEASON_PROTECT_MAX_TIES || !tie_at(&c, r, ties - 1)) return;
    int seeded = (rd16(g_mem, rec + 0xd) & 0x400) != 0;
    int cp = kind == 'c' ? season_uefa_cl_path_ties(cup, r) : 0;
    if (rt_unwinding) return;
    SeasonProtectSide side[2 * SEASON_PROTECT_MAX_TIES];
    int group[SEASON_PROTECT_MAX_TIES], from[2 * SEASON_PROTECT_MAX_TIES];
    int16_t slot[2 * SEASON_PROTECT_MAX_TIES], src_t[2 * SEASON_PROTECT_MAX_TIES], src_r[2 * SEASON_PROTECT_MAX_TIES];
    for (int t = 0; t < ties; t++) {
        uint32_t tie = tie_at(&c, r, t);
        group[t] = cp && t >= cp;
        for (int h = 0; h < 2; h++) {
            int i = 2 * t + h;
            SeasonProtectSide *s = &side[i];
            memset(s, 0, sizeof *s);
            slot[i] = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)h);
            src_t[i] = (int16_t)rd16(g_mem, tie + 0xau + 2u * (uint32_t)h);
            src_r[i] = (int16_t)rd16(g_mem, tie + 0xeu + 2u * (uint32_t)h);
            side_nations(&c, r, t, h, SOURCE_DEPTH, s);
            int tier = slot[i] >= 0 && slot[i] < c.slots ? g_mem[c.entries + ENTRY * (uint32_t)slot[i] + 4] : -1;
            s->key = season_protect_key(seeded, slot[i], tier);
        }
    }
    const char *name = cup_name(cup, kind);
    int year = (int16_t)rd16(g_mem, cup + 0x40);
    int ident[2 * SEASON_PROTECT_MAX_TIES];
    for (int i = 0; i < 2 * ties; i++) ident[i] = i;
    int before = season_protect_clashes(side, ident, ties), moved = 0;
    if (before && repair) {
        int left = season_protect_round(side, group, ties, game_random, NULL, from, &moved);
        if (rt_unwinding || left < 0) return;
        for (int t = 0; t < ties; t++) {
            uint32_t tie = tie_at(&c, r, t);
            for (int h = 0; h < 2; h++) {
                int i = from[2 * t + h];
                wr16(g_mem, tie + 2u * (uint32_t)h, (uint16_t)slot[i]);
                wr16(g_mem, tie + 0xau + 2u * (uint32_t)h, (uint16_t)src_t[i]);
                wr16(g_mem, tie + 0xeu + 2u * (uint32_t)h, (uint16_t)src_r[i]);
                uint32_t up = src_r[i] >= 0 && src_r[i] < r ? tie_at(&c, src_r[i], src_t[i]) : 0;
                if (!up) continue;
                wr16(g_mem, up + 6, (uint16_t)t);
                wr16(g_mem, up + 8, (uint16_t)(h ? 0 : 1));
                wr16(g_mem, up + 0x12, (uint16_t)r);
            }
        }
        fprintf(stderr,
                "recomp: uefa: country protection: %s %d/%02d round code %d: %d of %d ties with two clubs of one "
                "nation, %d sides moved, %d left\n", name, year, (year + 1) % 100, code, before, ties, moved, left);
    }
    if (getenv("RECOMP_UEFA_TIES")) log_ties(&c, name, code, r, ties);
}

void o_0051e870(void);

/* Cup::set_home_teams_for_round, thiscall (round, tie) ret 8: with tie -1 it is the call of draw_round 0x51c5fb
 * after the draw of the round. */
RT_WRAP(0051e870, cup_home_sides)
{
    uint32_t cup = cpu.ecx;
    int r = (int16_t)rt_arg(0), tie = (int16_t)rt_arg(1);       /* the low word, as cmp ax, 0xffff at 0x51e877 */
    /* The base game only logs (RECOMP_UEFA_TIES, a test switch): the log reads memory and draws no number. */
    int repair = !env_is("RECOMP_UEFA_PROTECT", "off") && season_comps_on();
    if (tie == -1 && readable(cup) && (repair || getenv("RECOMP_UEFA_TIES"))) {
        Cpu saved = cpu;
        protect_round(cup, r, repair);
        if (rt_unwinding) return;
        cpu = saved;
    }
    o_0051e870();
}
