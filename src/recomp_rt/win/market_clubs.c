/* add_player_to_club_shortlists 0x842c00 on several cores (market_par.c): one player is offered to all clubs, and the
 * first five that take him keep him. The workers run the club test 0x842e10 for pieces of the club list, each club with a
 * random stream of its own. A club that refuses changes nothing. A club that takes him, or that a worker cannot decide,
 * goes back to the game process, which runs the test for it with the same numbers, in the order of the clubs.
 *
 * 0x842e10 writes trial prices into the club's 40 shortlist slots and puts the old ones back, so a worker gives it a copy
 * of the slots (rt_market_slots at 0x84305d, tools/recomp/multicore.py). */
#include "market_par.h"
#include "native.h"

#define CLUB_PIECE 32u
#define SLOTS_SIZE (40u * 0x25u)
#define SLOTS_COPY 0x10010000u         /* the low end of the game stack, private in a worker */

void o_004cca30(void);

/* 0x4cca30, thiscall (staff id): the entry of the list [this + 0x34] with that id and kind 2, or 0. The original walks the
 * list with the cursor that the list holds; a worker walks it without, as it may not write to the list. */
RT_WRAP(004cca30, future_contract)
{
    if (!mp_worker) { o_004cca30(); return; }
    uint32_t list = rd32(g_mem, cpu.ecx + 0x34u), id = rt_arg(0), r = 0, d;
    for (uint32_t n = list ? rd32(g_mem, list + 2u) : 0; n && (d = rd32(g_mem, n)); n = rd32(g_mem, n + 6u))
        if (rd32(g_mem, d) == id && rd8(g_mem, d + 0x50u) == 2) { r = d; break; }
    rt_ret_stdcall(r, 1);
}

void f_00600a50(void);
void f_00842e10(void), f_004cca30(void), f_008cca10(void), f_0054c8e0(void), f_004cf5a0(void), f_005b7d20(void), f_0053b900(void);

typedef struct {
    uint32_t esp, this_, staff, own, mask, seed;
    CompensationLook comp;
    int listed, priced;                /* he is on a list now; a price above the slot's ends the test (0x8430fb..0x843103) */
} ClubJob;
#define PRICES 1400u
/* What an item leaves for the game process, in the order of the clubs: a club to test there (addr 0, value = its place),
 * or a word of a slot that the test changed (the trial price stays on some of its paths, 0x843428). */
typedef struct { uint32_t place, addr, value; } ClubNote;
typedef struct { uint32_t n; ClubNote note[PRICES]; MpNotes updates; } ClubRes;

static uint32_t slots_real;            /* a worker: the slots that the copy stands for */

uint32_t rt_market_slots(uint32_t slots)
{
    if (__builtin_expect(!mp_worker, 1)) return slots;
    memcpy(g_mem + SLOTS_COPY, g_mem + slots, SLOTS_SIZE);
    slots_real = slots;
    return SLOTS_COPY;
}

#define LIST_COPY 0x10011000u

uint32_t rt_list_head(uint32_t list)
{
    if (__builtin_expect(!mp_worker, 1)) return list;
    memcpy(g_mem + LIST_COPY, g_mem + list, 14);
    return LIST_COPY;
}

#define CLUB_IDS 0xae2d1cu      /* the table of the club ids, in the order of the loop */
static uint32_t club_at(uint32_t i) { return rd32(g_mem, 0xae23b4u) + rd32(g_mem, rd32(g_mem, CLUB_IDS) + i * 4u) * 0x245u; }

/* 0x842db5..0x842dd9 for one club. */
static uint32_t offer(const ClubJob *j, uint32_t club)
{
    if (club == j->own || club == rd32(g_mem, j->staff + 0x39u)) return 0;
    if (nx_call(f_0053b900, j->esp, 0x842dbbu, cpu.ecx, 1, &club)) return 0;
    uint32_t a[3] = {j->staff, club, j->mask};
    return nx_call(f_00842e10, j->esp, 0x842dd9u, j->this_, 3, a);
}

/* The clubs that 0x842e10 turns away for certain: of 9.4 million in three days, 7.2 million have no list in use
 * (0x842f44) and 1.8 million no slot that the player fits (0x84306e..0x8431b9). These tests only read. */
static int club_away(const ClubJob *j, uint32_t id)
{
    const uint32_t e = rd32(g_mem, j->this_ + 0xdcu) + id * 9u;
    if (rd8(g_mem, e + 4u) != 1 || rd8(g_mem, e + 8u) >= 0x64) return 1;
    if (j->listed) return 0;                             /* a club that has him on its list gives 1 (0x842f96) */
    const uint32_t club = rd32(g_mem, 0xae23b4u) + id * 0x245u;
    const int dear = j->priced && (int16_t)rd16(g_mem, club + 0x80u) < 0x1b58;
    const uint32_t today = rd32(g_mem, 0xae2c90u);
    uint32_t s = rd32(g_mem, e);
    for (uint32_t k = 0; k < 40; k++, s += 0x25u) {
        const uint32_t w = rd32(g_mem, s);               /* +0 the job, +1 the positions */
        const uint16_t pos = (uint16_t)(w >> 8);
        if ((uint8_t)w != 0xb || !pos || (pos & ~j->mask)) continue;
        const uint8_t b = rd8(g_mem, s + 0x24u);
        if ((b & 1) || rd32(g_mem, s + 0x17u) != 0xffffffffu) continue;
        if (dear && (double)(int32_t)rd32(g_mem, j->staff + 0x52u) > (double)(int32_t)rd32(g_mem, s + 7u) * rdf64(g_mem, 0x968de8u) &&
            compensation_never(&j->comp, s)) continue;   /* 0x8430d2..0x843103 */
        const uint32_t has = rd32(g_mem, s + 0xfu), d = rd32(g_mem, s + 0x1bu);
        if (has == rd32(g_mem, s + 0x13u) && has != 0xffffffffu) continue;                       /* 0x843153 */
        if ((d >> 16) > (today >> 16) || ((d >> 16) == (today >> 16) && (int16_t)d >= (int16_t)today)) continue;
        if ((b & 0x1e) == 0xa && (int8_t)rd8(g_mem, j->staff + 0x18u) > 0x18) continue;          /* 0x8431a6 */
        return 0;
    }
    return 1;
}

static void clubs_item(const void *arg, uint32_t item, void *res)
{
    static uint32_t i, end;
    static ClubRes *r;
    const ClubJob *j = arg;
    const Cpu c0 = cpu;
    const Fpu f0 = fpu;
    r = res;
    r->n = 0;
    r->updates.n = 0;
    mp_notes = &r->updates;
    i = item * CLUB_PIECE;
    end = i + CLUB_PIECE;
    if (end > rd32(g_mem, 0xae235cu)) end = rd32(g_mem, 0xae235cu);
    compensation_use(j->comp.contract ? &j->comp : NULL);
    static uint32_t n0;
    if (sigsetjmp(mp_jb, 0)) { mp_recover(); r->n = n0; r->note[r->n++] = (ClubNote){i++, 0, 0}; }
    for (; i < end; i++) {
        if (club_away(j, rd32(g_mem, rd32(g_mem, CLUB_IDS) + i * 4u))) continue;
        cpu = c0; fpu = f0; rt_unwinding = 0;
        mp_stream_item(j->seed, i);
        slots_real = 0;
        n0 = r->n;
        if (offer(j, club_at(i)) || (mp_dirty && !mp_settle())) mp_bail();
        if (!slots_real || !memcmp(g_mem + SLOTS_COPY, g_mem + slots_real, SLOTS_SIZE)) continue;
        for (uint32_t o = 0; o < SLOTS_SIZE; o += 0x25u)
            for (uint32_t f = 7; f <= 0xf; f += 8) {     /* the price and the player */
                uint32_t v = rd32(g_mem, SLOTS_COPY + o + f);
                if (v == rd32(g_mem, slots_real + o + f)) continue;
                if (r->n + (end - i) >= PRICES) mp_bail();
                r->note[r->n++] = (ClubNote){i, slots_real + o + f, v};
            }
    }
    compensation_use(NULL);
}

/* Is he in a pair (staff id, club id) of the sorted list [this], which 0x842f58..0x842f94 searches? */
static int on_a_list(uint32_t this_, uint32_t id)
{
    const uint32_t list = rd32(g_mem, this_);
    uint32_t lo = 0, hi = list ? rd32(g_mem, this_ + 0x10u) : 0;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2, at = rd32(g_mem, list + mid * 8u);
        if (at == id) return 1;
        if ((int32_t)at < (int32_t)id) lo = mid + 1; else hi = mid;
    }
    return 0;
}

static int human(uint32_t S, uint32_t club)              /* 0x843101..0x84311e */
{
    const uint32_t a[5] = {club, 0, 1, 0, 0};
    return nx_call(f_00600a50, S, 0x843119u, club, 5, a) != 0;
}

/* The whole of 0x842c00 (ecx, staff, force). 0: not done, the caller takes the original. */
int market_clubs(uint32_t this_, uint32_t staff, uint32_t force)
{
    if (!market_par_on()) return 0;
    double t0 = mp_now();
    const Cpu c0 = cpu;
    const Fpu f0 = fpu;
    const uint32_t S = cpu.esp - 0x40u;
    uint32_t p = rd32(g_mem, staff + 0x61u), a[3];
    if (!p || (!force && (int16_t)rd16(g_mem, p + 0xbu) < 0x157c)) return 1;                     /* 0x842c11..0x842c28 */
    uint8_t link = rd8(g_mem, rd32(g_mem, 0xae2d0cu) + rd32(g_mem, staff) * 0x4fu + 0xbu);
    if ((link & 0x30) == 0x10 || rd8(g_mem, staff + 0x3du) != 0xb) return 1;                     /* 0x842c2e..0x842c50 */
    if (rd32(g_mem, staff + 0x24u) && rd8(g_mem, staff + 0x28u) == 5) return 1;                  /* 0x842c56..0x842c5f */
    uint32_t nation = rd32(g_mem, staff + 0x1au);
    if (nation && rd32(g_mem, nation) == rd32(g_mem, 0x9cf458u)) return 1;                       /* 0x842c65..0x842c75 */
    a[0] = staff; a[1] = 0;
    int stop = nx_call(f_008cca10, S, 0x842c88u, rd32(g_mem, 0xde1f54u), 2, a) != 0;             /* 0x842c7b..0x842c8a */
    if (!stop && rd32(g_mem, staff + 0x39u)) {                                                   /* 0x842c90..0x842cf1 */
        a[0] = S - 0x20u; a[1] = 0xc8;
        uint32_t d = nx_call(f_0054c8e0, S - 0x40u, 0x842ca9u, 0xae2c90u, 2, a), lo = rd32(g_mem, d);
        uint16_t y = (uint16_t)(lo >> 16), sy = rd16(g_mem, staff + 0x40u);
        if (y != sy ? y < sy : (int16_t)lo < (int16_t)rd16(g_mem, staff + 0x3eu)) {
            uint32_t c = nx_call(f_004cf5a0, S, 0x842cdfu, rd32(g_mem, 0xae1050u), 1, &staff);
            stop = c && (rd8(g_mem, c + 0x4fu) & 0xf0) != 0x70 && !rd32(g_mem, c + 0x45u);
        }
    }
    if (stop) { cpu = c0; fpu = f0; return 1; }
    uint32_t c = nx_call(f_004cf5a0, S, 0x842d03u, rd32(g_mem, 0xae1050u), 1, &staff);           /* 0x842cf7..0x842d28 */
    ClubJob j = {S, this_, staff, c ? rd32(g_mem, 0xae23b4u) + rd32(g_mem, c + 4u) * 0x245u : 0};
    j.listed = on_a_list(this_, rd32(g_mem, staff));
    if (c) j.comp = compensation_look(S, c, j.own);
    j.priced = c && !human(S, j.own);
    uint32_t taken = link & 0xf;                                                                 /* 0x842d2c..0x842d42 */
    uint32_t m = nx_call(f_005b7d20, S, 0x842d4fu, cpu.ecx, 1, &p);                              /* 0x842d46..0x842d81 */
    if (m & 2) m |= 4;
    if (m & 8) m |= 0x10;
    if (m & 0x20) m |= 0x10;
    if (m & 0x80) m |= 0x100;
    if (m & 0x800) m |= 0x400;
    j.mask = m;
    int32_t n = (int32_t)rd32(g_mem, 0xae235cu);
    if (n <= 0 || taken >= 5) { cpu = c0; fpu = f0; return 1; }
    /* 0x8ce990 clears the flag 0x40 of a player with no such entry at its first look (0x8cea1c..0x8cea3d). */
    uint32_t flag = rd32(g_mem, rd32(g_mem, 0xde1f54u) + 0x86eu) + rd32(g_mem, staff) * 8u;
    if ((rd8(g_mem, flag) & 0x40) && !nx_call(f_004cca30, S, 0x8cea2eu, rd32(g_mem, 0xae1050u), 1, (uint32_t *)(g_mem + staff)))
        wr8(g_mem, flag, rd8(g_mem, flag) & 0xbf);
    MpNotes one = {1, {staff}};                          /* every club looks at him: his update comes first */
    mp_refresh(&one);
    cpu = c0; fpu = f0;
    MpStream s0 = mp_stream();
    j.seed = mp_seed(rd32(g_mem, staff) ^ 0x842c00u);
    uint32_t items = ((uint32_t)n + CLUB_PIECE - 1u) / CLUB_PIECE, serial = 0, updates = 0;
    if (!mp_run(clubs_item, &j, sizeof j, items, sizeof(ClubRes), S, S + 0x40u)) { mp_stream_set(s0); return 0; }
    double t1 = mp_now();
    MpStream s1 = mp_stream();
    for (uint32_t i = 0; i < items; i++) {
        const ClubRes *r = mp_res(i);
        for (uint32_t k = 0; k < r->n && taken < 5; k++) {                                       /* 0x842daa..0x842ddd */
            const ClubNote *n = &r->note[k];
            if (n->addr) { wr32(g_mem, n->addr, n->value); continue; }
            cpu = c0; fpu = f0;
            mp_stream_item(j.seed, n->place);
            if (offer(&j, club_at(n->place))) taken++;
            serial++;
        }
        updates += r->updates.n;
        cpu = c0; fpu = f0;
        mp_stream_set(s1);
        mp_refresh(&r->updates);
        s1 = mp_stream();
    }
    cpu = c0; fpu = f0;
    mp_count(MP_CLUBS, (uint32_t)n, serial, updates, t1 - t0, mp_now() - t0);
    return 1;
}
