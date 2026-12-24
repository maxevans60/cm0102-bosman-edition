/* Native leaves of the AI transfer search (native.h, docs/research/2026-12-06-native-leaves.md): the small functions
 * of the Database, contract, transfer, finance, injury, human manager and Date files that the search calls millions
 * of times a day.
 *
 * The rare paths. A path that the native code does not cover (an assert with its error box, a call that can
 * write: the linked club 0x540a50, the offer lists, the permit search, a negative day count) runs the recompiled
 * body o_XXXXXXXX with the same esp, return address, arguments and registers (orig_call). The native code decides
 * this before it writes anything outside the stack, so the body starts from the same state.
 *
 * Reads and writes of g_mem outside the stack on the native paths, per function (callees not counted):
 * 0x4cf5a0 CONTRACT_MANAGER::get_contract: reads [staff], [0xae2364], [0xae2d0c] + id * 0x4f, [this]. No writes.
 * 0x4cf5f0 get_contract_for_club: the same, [club], the loan link at contract-link record + 4, and [rec + 4] of the
 *   contract records. When club_get_linked_b_team 0x540a50 (club, &out, 1) can give a club (linked_none), the
 *   recompiled body runs. No writes.
 * 0x53ca90 database_get_club_manager: [club + 0xcf]. A club with no manager runs the recompiled body. No writes.
 * 0x53b900 database_is_national_team, 0x5409b0 club_is_national_team: [club], [0xae235c], [0xae2350]. No writes.
 * 0x5a0590 FinanceTable::get_club_finance: [club], [this]; a club that 0x540a50 can link runs the recompiled body.
 * 0x5986b0 Finance::get_wealth_band (the inner function; inflation.c wraps it): [fin], [fin + 4], [fin + 8],
 *   [0xae23b4], the reputation word [club + 0x80]; calls 0x53b900. No writes.
 * 0x8cca10 TRANSFER_MANAGER::get_future_transfer: the flag byte [[this + 0x86e] + id * 8], fs:[0] (written and
 *   put back). The case with the flag 0x10 (offers, a future transfer) runs the recompiled body.
 * 0x8c5cf0 get_offers_for_player: [this], [this + 4], the offers (+0xc player). When the player has an offer, the
 *   recompiled body runs (it writes the offer list's cursor and appends to the out list).
 * 0x8c5e40 get_exchange_offers_for_player: [player], [0xae2364], the byte [[this + 0x86e] + id * 8 + 2]. Past these
 *   exits the recompiled body runs (it writes [0xae1080], list cursors and the out list).
 * 0x8c7560 TRANSFER_MANAGER::player_needs_work_permit (the inner function; season_kind_nation.c wraps it): [club +
 *   0x53], [nation + 0x76], the contract byte + 0x35, [this + 0x86e]; calls 0x53d740 and 0x4cf5a0. The permit list
 *   search (bsearch 0x946464) runs in the recompiled body. No writes.
 * 0x62ed70 Injury::get_player_injury: [player], [0xae2364], [this], [this + 4]; calls the injury update 0x62c680
 *   (writes, random).
 * 0x54c8e0 Date::sub_days, 0x54c5b0 Date::add_days: [this], [this + 2]; write the static date 0xae24c0 (word, word,
 *   dword) or 0xae2420, and [out], [out + 4]. The first call (the guard bits 0xae249e, 0xae2469) and a negative
 *   count run the recompiled body.
 * 0x417c10 Date::operator=: [src], [src + 2], [src + 4]; writes [this], [this + 2], [this + 4], [result],
 *   [result + 4].
 * 0x600e90 human_manager_get_stand_in_manager: [club + 0xd3], [club + 0x19f + 4 * i], [staff + 0x69], word + 0xa.
 * 0x5fd210 HUMAN_MANAGER::is_on_holiday (the inner function; quick_result.c wraps it), 0x5fea50 get_holiday_option:
 *   [manager], [0xae2364], [this], [this + 4], [0xb77c7a], [0xb74c26 + 0x300 * i], the record dword + 0x9a01 or byte
 *   + 0x9b23 + option. No writes.
 * 0x53d740 database_is_staff_eu_national: the nations of the staff (+0x1a, +0x1e), bytes + 0x7f, + 0x71, the nation
 *   ids at 0x9cf2c0 .. 0x9cfa10, [0xae23a4]. No writes.
 * 0x53d980 database_is_staff_foreign (the inner function; foreign_limits.c wraps it): the nations of the staff, the
 *   nation ids at 0x9cf224 .. 0x9cf510; writes the argument word [esp + 8] (0x53d9a5), above the esp after the
 *   return. The nation [0x9cf434] path (calls of 0x53d740, 0x4cf5a0 and 0x549f70) runs the recompiled body.
 * 0x5408c0 database_get_reputation_scope: [viewer + 0x39], [person + 0x1a], [person + 0x39], [club + 0x53],
 *   [0xae2364], [viewer + 0x61] word + 9, [club + 0x80]; calls 0x53d980 at 0x540910 and 0x54092f. No writes.
 * 0x5407e0 database_get_staff_reputation_for_viewer: calls 0x5408c0; reads the reputation words of [staff + 0x69]
 *   (+8, +0xa, +0xc) or [staff + 0x61] (+9, +0xb, +0xd). No writes.
 * 0x600a50 human_manager_is_human_club: the common path of hot_loops.c (a club of the computer that is not a
 *   national side); every other case runs o_00600a50. No writes. */
#include "market_par.h"
#include "native.h"

void f_0062c680(void);

NATIVE_IMPL(004cf5a0);
NATIVE_IMPL(004cf5f0);
NATIVE_IMPL(0053ca90);
NATIVE_IMPL(0053b900);
NATIVE_IMPL(005409b0);
NATIVE_IMPL(005a0590);
NATIVE_IMPL(005986b0);
NATIVE_IMPL(008cca10);
NATIVE_IMPL(008c5cf0);
NATIVE_IMPL(008c5e40);
NATIVE_IMPL(008c7560);
NATIVE_IMPL(0062ed70);
NATIVE_IMPL(0054c8e0);
NATIVE_IMPL(0054c5b0);
NATIVE_IMPL(00417c10);
NATIVE_IMPL(00600e90);
NATIVE_IMPL(005fd210);
NATIVE_IMPL(005fea50);
NATIVE_IMPL(0053d740);
NATIVE_IMPL(0053d980);
NATIVE_IMPL(005408c0);
NATIVE_IMPL(005407e0);
NATIVE_IMPL(00600a50);

#define STAFF_COUNT 0xae2364u
#define CONTRACT_LINKS 0xae2d0cu
#define CONTRACT_MANAGER 0xae1050u
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u

/* The stack image. A native function writes the stack words that the original writes on the path it takes: the
 * pushes of the kept registers (their values are cpu.ebx, cpu.ebp, cpu.esi and cpu.edi at the entry, as the caller
 * has them), locals that the original sets, and the arguments and return address of each call. Later code of the
 * game reads some of these words below esp (a saved esi of 0x53b900 changes the game in 10 days when it is left
 * out). Before a call, the native code sets cpu.ebx .. cpu.edi to the original's values at that call, so that the
 * callee pushes the same words, and puts the entry values back after it. Native callers of these functions must do
 * the same. */
typedef struct {
    uint32_t ebx, ebp, esi, edi;
} KeptRegs;

static inline KeptRegs regs_get(void)
{
    KeptRegs r = {cpu.ebx, cpu.ebp, cpu.esi, cpu.edi};
    return r;
}

static inline void regs_set(KeptRegs r)
{
    cpu.ebx = r.ebx, cpu.ebp = r.ebp, cpu.esi = r.esi, cpu.edi = r.edi;
}

/* The recompiled body of a set function from native code, with the original's esp, return address and arguments and
 * the registers of the entry: the assert paths and the rare paths, reached before any write outside the stack. */
static inline uint32_t orig_call(RtFn o, uint32_t sp, uint32_t ra, uint32_t ecx, int k, const uint32_t *args)
{
    return nx_call(o, sp, ra, ecx, k, args);
}

/* 1 when club_get_linked_b_team 0x540a50 (club, out, 1), club not 0, gives 0 before it writes anything: no nation
 * (0x540aca..0x540ad7), the byte [club + 0x244] 0 (0x540ad8..0x540af5, the third argument is 1 at every call here),
 * or a nation other than the three with B teams (0x540af6..0x540b1a). The other cases call the function. */
static inline int linked_none(uint32_t club)
{
    uint32_t nat = NR32(club + 0x53);
    if (!nat) return 1;
    if (!NR8(club + 0x244)) return 1;
    uint32_t id = NR32(nat);
    return id != NR32(0x9cf488u) && id != NR32(0x9cf314u) && id != NR32(0x9cf434u);
}

/* ---- contract_manager.cpp ---- */

/* 0x4cf5a0 CONTRACT_MANAGER::get_contract, thiscall (staff), ret 4. */
static inline uint32_t get_004cf5a0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff)
{
    (void)sp, (void)ra;
    if (!staff) return 0;                                         /* 0x4cf5a6 */
    int32_t id = (int32_t)NR32(staff);
    if (id >= (int32_t)NR32(STAFF_COUNT)) return 0;               /* 0x4cf5b3 jl */
    int32_t link = (int32_t)NR32(NR32(CONTRACT_LINKS) + (uint32_t)id * 0x4fu);   /* 0x4cf5bc..0x4cf5c9 */
    if (link < 0) return 0;                                       /* 0x4cf5ce */
    return (uint32_t)link * 0x50u + NR32(ecx);                    /* 0x4cf5d5..0x4cf5dd */
}
uint32_t n_004cf5a0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff) { return mp_held(get_004cf5a0(sp, ra, ecx, staff)); }

static inline uint32_t get_004cf5f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club)
{
    NW32(sp - 4u, cpu.ebx);                                       /* 0x4cf5f4..0x4cf5f9 */
    NW32(sp - 8u, cpu.ebp);
    NW32(sp - 0xcu, cpu.esi);
    NW32(sp - 0x10u, cpu.edi);
    if (!staff || !club) return 0;                                /* 0x4cf5fa, 0x4cf606 */
    int32_t id = (int32_t)NR32(staff);
    if (id >= (int32_t)NR32(STAFF_COUNT)) return 0;               /* 0x4cf616 */
    uint32_t links = (uint32_t)id * 0x4fu + NR32(CONTRACT_LINKS); /* 0x4cf61c..0x4cf629 */
    int32_t link = (int32_t)NR32(links);
    if (link < 0) return 0;                                       /* 0x4cf62f */
    uint32_t base = NR32(ecx);
    uint32_t main = (uint32_t)link * 0x50u + base;                /* 0x4cf635..0x4cf63d */
    if (!main) return 0;                                          /* 0x4cf63f */
    uint32_t cid = NR32(club);
    if (NR32(main + 4) == cid) return main;                       /* 0x4cf641..0x4cf651 */
    int32_t loan = (int32_t)NR32(links + 4);                      /* 0x4cf654 */
    uint32_t other = 0;                                           /* esi */
    if (loan >= 0) {
        other = (uint32_t)loan * 0x50u + base;                    /* 0x4cf68e..0x4cf694 */
        if (other && NR32(other + 4) == cid) return other;        /* 0x4cf696..0x4cf6a3 */
    }
    /* 0x4cf65d: 0x540a50 (club, &out, 1), out the argument word sp + 4. When it can give a club, the recompiled body
     * runs (nothing is written outside the stack yet). Else its arguments and return address stay on the stack. */
    if (!linked_none(club)) {
        const uint32_t a[2] = {staff, club};
        return orig_call(o_004cf5f0, sp, ra, ecx, 2, a);
    }
    NW32(sp - 0x14u, 1);
    NW32(sp - 0x18u, sp + 4u);
    NW32(sp - 0x1cu, club);
    NW32(sp - 0x20u, 0x4cf66au);
    if (NR32(main + 4) == cid) return main;                       /* 0x4cf67b..0x4cf68b */
    if (other && NR32(other + 4) == cid) return other;            /* 0x4cf6a6..0x4cf6b5 */
    return 0;
}
uint32_t n_004cf5f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club) { return mp_held(get_004cf5f0(sp, ra, ecx, staff, club)); }

/* ---- Database.cpp ---- */

/* 0x53ca90 database_get_club_manager, cdecl (club). sub esp, 0x200; push esi. The club's own manager here; the
 * linked club and the national team (0x540a50, 0x53b3d0) in the recompiled body. */
uint32_t n_0053ca90(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    (void)ecx;
    NW32(sp - 0x204u, cpu.esi);                                   /* 0x53ca96 */
    uint32_t m = club ? NR32(club + 0xcf) : 0;                    /* 0x53caa0..0x53caaa */
    if (m) return m;
    const uint32_t a[1] = {club};
    return orig_call(o_0053ca90, sp, ra, 0, 1, a);
}

/* 0x53b900 database_is_national_team, cdecl (club): the last 2 * nations rows of the club table. */
uint32_t n_0053b900(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    (void)ecx;
    if (!club) {
        const uint32_t a[1] = {club};
        return orig_call(o_0053b900, sp, ra, 0, 1, a);
    }
    NW32(sp - 0x204u, cpu.esi);                                   /* 0x53b980 push esi */
    return (int32_t)NR32(club) >= (int32_t)(NR32(CLUB_COUNT) - 2u * NR32(NATION_COUNT));   /* 0x53b97a..0x53b996 */
}

/* 0x5409b0 club_is_national_team, cdecl (club): the last nations rows. */
uint32_t n_005409b0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    (void)ecx;
    if (!club) {
        const uint32_t a[1] = {club};
        return orig_call(o_005409b0, sp, ra, 0, 1, a);
    }
    NW32(sp - 0x204u, cpu.esi);                                   /* 0x540a36 push esi */
    return (int32_t)NR32(club) >= (int32_t)(NR32(CLUB_COUNT) - NR32(NATION_COUNT));   /* 0x540a2a..0x540a43 */
}

/* 0x53d740 database_is_staff_eu_national, cdecl (staff, nation of the club or 0). Pushes esi, edi. */
uint32_t n_0053d740(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t nation)
{
    (void)ra, (void)ecx;
    NW32(sp - 4u, cpu.esi);                                       /* 0x53d746, 0x53d74a */
    NW32(sp - 8u, cpu.edi);
    uint32_t n1 = NR32(staff + 0x1a);                             /* 0x53d747 */
    if (NR8(n1 + 0x7f) == 2) return 1;                            /* 0x53d74b */
    uint32_t id1 = NR32(n1);
    if (id1 == NR32(0x9cf4acu)) return 1;                         /* 0x53d750..0x53d75a */
    uint32_t n2 = NR32(staff + 0x1e);
    if (n2 && NR8(n2 + 0x7f) == 2) return 1;                      /* 0x53d75c..0x53d766 */
    if (!nation) return 0;                                        /* 0x53d76e */
    uint32_t id = NR32(nation);
    if (id == NR32(0x9cf314u)) {                                  /* 0x53d772..0x53d799 */
        uint32_t t = NR32(0x9cfa10u);
        if (NR32(n1 + 0x71) == NR32(0xae23a4u) + t * 198u) return 1;
    }
    if (id == NR32(0x9cf360u)) return 1;                          /* 0x53d79b */
    if (id == NR32(0x9cf2c0u) &&                                  /* 0x53d7a3..0x53d7c1 */
        (id1 == NR32(0x9cf348u) || id1 == NR32(0x9cf408u) || id1 == NR32(0x9cf3a0u)))
        return 1;
    return 0;
}

/* 0x53d980 database_is_staff_foreign, cdecl (person, nation, groups), the inner function, with the kept registers
 * of the caller in r. sub esp, 0x10; push ebx, ebp, esi, edi: esp sp - 0x20. The nation [0x9cf434] (0x53daae, with
 * calls of 0x53d740, 0x4cf5a0 and 0x549f70) runs the recompiled body. */
static inline uint32_t foreign(uint32_t sp, uint32_t ra, uint32_t person, uint32_t nation, uint32_t groups,
                               KeptRegs r)
{
    NW32(sp - 0x14u, r.ebx);                                      /* 0x53d989..0x53d98c */
    NW32(sp - 0x18u, r.ebp);
    NW32(sp - 0x1cu, r.esi);
    NW32(sp - 0x20u, r.edi);
    if (!nation) return 1;                                        /* 0x53d98d */
    uint32_t ebp = NR32(person + 0x1a);                           /* 0x53d9a0 */
    NW32(sp + 8u, ebp);                                           /* 0x53d9a5: the argument word, above the final esp */
    if (ebp == nation) return 0;
    uint32_t esi = NR32(person + 0x1e);
    if (esi == nation) return 0;                                  /* 0x53d9b4 */
    if (!groups) return 1;                                        /* 0x53d9c0 */
    uint32_t id = NR32(nation);                                   /* 0x53d9cf */
    uint32_t e2e4 = NR32(0x9cf2e4u), e45c = NR32(0x9cf45cu), e510 = NR32(0x9cf510u);
    if (id == e2e4 || id == e45c || id == e510 || id == NR32(0x9cf3e4u) || id == NR32(0x9cf2dcu)) {
        uint32_t c = NR32(ebp);                                   /* 0x53d9ff */
        if (c == e2e4 || c == e45c || c == e510 || c == NR32(0x9cf2dcu) || c == NR32(0x9cf3e4u)) return 0;
        if (esi) {                                                /* 0x53da34 */
            c = NR32(esi);
            if (c == e2e4 || c == e45c || c == e510 || c == NR32(0x9cf2dcu) || c == NR32(0x9cf3e4u)) return 0;
        }
    }
    if (ebp) {                                                    /* 0x53da6a */
        uint32_t a = NR32(0x9cf224u), b = NR32(0x9cf3f4u);
        if (id == a || id == b) {
            uint32_t c = NR32(ebp);
            if (c == a || c == b) return 0;                       /* 0x53da82..0x53da8f */
        }
    }
    if (id == NR32(0x9cf360u) && ebp && NR32(ebp) == NR32(0x9cf4f0u)) return 0;   /* 0x53da95..0x53daac */
    if (id != NR32(0x9cf434u)) return 1;                          /* 0x53daae */
    KeptRegs in = regs_get();
    regs_set(r);
    const uint32_t a[3] = {person, nation, groups};
    uint32_t v = orig_call(o_0053d980, sp, ra, 0, 3, a);
    regs_set(in);
    return v;
}

uint32_t n_0053d980(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t person, uint32_t nation, uint32_t groups)
{
    (void)ecx;
    return foreign(sp, ra, person, nation, groups, regs_get());
}


/* 0x5408c0 database_get_reputation_scope, cdecl (staff, viewer), with the kept registers of the caller in r: al 0
 * same club or nation of clubs, 2 same nation, 3 or 4. eax bits 8..31 are those of the last eax; on the path with no
 * viewer (0x5408c8), the caller's eax (eax_in). Pushes esi, edi; the calls of 0x53d980 at sp - 0x18 with esi the
 * viewer and edi the staff (the wrapper of foreign_limits.c does nothing at 0x540915 and 0x540934). */
static inline uint32_t scope(uint32_t sp, uint32_t staff, uint32_t viewer, uint32_t eax_in, KeptRegs r)
{
    NW32(sp - 4u, r.esi);                                         /* 0x5408c0, 0x5408c7 */
    NW32(sp - 8u, r.edi);
    uint32_t eax = eax_in;
    uint8_t al;
    KeptRegs fr = {r.ebx, r.ebp, viewer, staff};
    if (!viewer) { al = 4; goto out; }                            /* 0x5408c8 */
    eax = NR32(staff + 0x39);                                     /* 0x5408d2 */
    if (eax) {
        uint32_t vc = NR32(viewer + 0x39);
        if (eax == vc) { al = 0; goto out; }                      /* 0x5408d9 */
        if (vc) {
            eax = NR32(eax + 0x53);                               /* 0x5408ee */
            if (eax == NR32(vc + 0x53)) { al = 0; goto out; }
        }
    }
    eax = NR32(staff + 0x1a);                                     /* 0x5408fd */
    if (eax == NR32(viewer + 0x1a)) { al = 2; goto out; }
    NW32(sp - 0xcu, 1);                                           /* 0x54090c: push 1, eax, esi; call */
    NW32(sp - 0x10u, eax);
    NW32(sp - 0x14u, viewer);
    NW32(sp - 0x18u, 0x540915u);
    eax = foreign(sp - 0x18u, 0x540915u, viewer, eax, 1, fr);
    if (!eax) { al = 2; goto out; }                               /* 0x540918 */
    eax = NR32(staff + 0x39);                                     /* 0x540921 */
    if (eax) {
        uint32_t n = NR32(eax + 0x53);                            /* 0x540928 */
        NW32(sp - 0xcu, 1);
        NW32(sp - 0x10u, n);
        NW32(sp - 0x14u, viewer);
        NW32(sp - 0x18u, 0x540934u);
        eax = foreign(sp - 0x18u, 0x540934u, viewer, n, 1, fr);
        if (!eax) { al = 3; goto out; }                           /* 0x540937 */
    }
    eax = NR32(viewer);                                           /* 0x540940 */
    if ((int32_t)eax >= (int32_t)(NR32(STAFF_COUNT) - 0x10u)) { al = 4; goto out; }
    eax = NR32(staff + 0x61);                                     /* 0x54094f */
    if (!eax) { al = 4; goto out; }
    uint32_t vclub = NR32(viewer + 0x39);                         /* 0x540956 */
    if (!vclub) { al = 4; goto out; }
    eax = (uint32_t)(int32_t)(int16_t)NR16(eax + 9) + (uint32_t)(int32_t)(int16_t)NR16(vclub + 0x80);   /* 0x54095d */
    al = (int32_t)eax >= 0x36b0 ? 3 : 4;                          /* 0x54096a */
out:
    return (eax & 0xffffff00u) | al;
}

/* 0x5408c0, cdecl (staff, viewer). Column 5 is 2: hot_spots.c holds an exact host copy and adds nothing. cpu.eax is
 * the caller's eax (from recompiled code, the adapter); native callers read al only. */
uint32_t n_005408c0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t viewer)
{
    (void)ra, (void)ecx;
    if (!native_ok[NI_0053d980]) {
        const uint32_t a[2] = {staff, viewer};
        return orig_call(o_005408c0, sp, ra, 0, 2, a);
    }
    return scope(sp, staff, viewer, cpu.eax, regs_get());
}

/* The reputation blend of 0x5407e0: (a + (a < 0)) >> 1 + (b + (b < 0)) >> 1 in ax, eax bits 16..31 from the second
 * half (0x540829..0x54085b). */
static inline uint32_t rep_blend(int32_t a, int32_t b)
{
    int32_t x = (a + (a < 0)) >> 1, y = (b + (b < 0)) >> 1;
    return ((uint32_t)y & 0xffff0000u) | ((uint32_t)(x + y) & 0xffffu);
}

/* 0x5407e0 database_get_staff_reputation_for_viewer, cdecl (staff, viewer, non_player): by the scope, the current
 * (+0xc / +0xd), home (+8 / +9) or world (+0xa / +0xb) reputation word, or a blend. push esi; push the viewer and
 * the staff; 0x5408c0's esp is sp - 0x10, with esi the staff. */
uint32_t n_005407e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t viewer, uint32_t non_player)
{
    (void)ra, (void)ecx;
    KeptRegs in = regs_get();
    NW32(sp - 4u, in.esi);                                        /* 0x5407e4 */
    NW32(sp - 8u, viewer);                                        /* 0x5407f1 / 0x540867 */
    NW32(sp - 0xcu, staff);
    NW32(sp - 0x10u, non_player ? 0x5407f8u : 0x54086eu);
    KeptRegs sr = {in.ebx, in.ebp, staff, in.edi};
    uint32_t eax_in = non_player ? viewer : 0;                    /* eax at the call: 0x5407e9, or the 0 of 0x5407e5 */
    uint32_t s;
    if (native_ok[NI_005408c0] && native_ok[NI_0053d980])
        s = scope(sp - 0x10u, staff, viewer, eax_in, sr);
    else {
        regs_set(sr);
        cpu.eax = eax_in;
        const uint32_t a[2] = {staff, viewer};
        s = nx_call(f_005408c0, sp - 0x10u, non_player ? 0x5407f8u : 0x54086eu, 0, 2, a);
        regs_set(in);
    }
    uint8_t al = (uint8_t)s;
    if (non_player) {
        uint32_t r = NR32(staff + 0x69);
        if (al == 4) return (s & 0xffff0000u) | NR16(r + 0xc);   /* 0x5407fb */
        if (al == 2) return (s & 0xffff0000u) | NR16(r + 8);     /* 0x540808 */
        if (al == 0) return (r & 0xffff0000u) | NR16(r + 0xa);   /* 0x540815: mov eax, [esi + 0x69] */
        int32_t a = al == 3 ? (int16_t)NR16(r + 0xc) : (int16_t)NR16(r + 0xa);   /* 0x540825 */
        return rep_blend(a, (int16_t)NR16(r + 8));
    }
    uint32_t r = NR32(staff + 0x61);
    if (al == 4) return (r & 0xffff0000u) | NR16(r + 0xd);       /* 0x540871: mov eax, [esi + 0x61] */
    if (al == 2) return (s & 0xffff0000u) | NR16(r + 9);         /* 0x54087e */
    if (al == 0) return (s & 0xffff0000u) | NR16(r + 0xb);       /* 0x54088b */
    int32_t a = al == 3 ? (int16_t)NR16(r + 0xd) : (int16_t)NR16(r + 0xb);   /* 0x540898..0x5408a5 */
    return rep_blend(a, (int16_t)NR16(r + 9));
}

/* ---- fin_prm.cpp ---- */

/* 0x5a0590 FinanceTable::get_club_finance, thiscall (club), ret 4: records of 0x167 bytes, by the senior side of a
 * B team. sub esp, 0x204; push esi, edi; the out word [esp + 8] = sp - 0x204. */
static inline uint32_t get_005a0590(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    if (!club || !linked_none(club)) {                            /* 0x5a05a3 (the assert), 0x5a060e (a linked club) */
        const uint32_t a[1] = {club};
        return orig_call(o_005a0590, sp, ra, ecx, 1, a);
    }
    NW32(sp - 0x208u, cpu.esi);                                   /* 0x5a0596, 0x5a059e */
    NW32(sp - 0x20cu, cpu.edi);
    NW32(sp - 0x210u, 1);                                         /* 0x5a0612..0x5a0616: the call of 0x540a50 */
    NW32(sp - 0x214u, sp - 0x204u);
    NW32(sp - 0x218u, club);
    NW32(sp - 0x21cu, 0x5a061bu);
    return NR32(club) * 0x167u + NR32(ecx);                       /* 0x5a062c..0x5a063c */
}
uint32_t n_005a0590(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club) { return mp_held(get_005a0590(sp, ra, ecx, club)); }

/* 0x5986b0 Finance::get_wealth_band, thiscall (), the inner function (inflation.c wraps it). The 64-bit balance
 * [fin], [fin + 4] against steps of the club reputation c: above 2500c + 5000000 gives 2, above 1000c + 3500000 1,
 * below -1500c - 2500000 -2, below -250c (c < 5000) or 1000 (3750 - c) -1, else 0. al only: eax bits 8..31 are those
 * of the last step. push ebx, esi, edi; push edi; the call of 0x53b900 at sp - 0x14 with esi the finance record and
 * edi the club. */
uint32_t n_005986b0(uint32_t sp, uint32_t ra, uint32_t ecx)
{
    (void)ra;
    KeptRegs in = regs_get();
    NW32(sp - 4u, in.ebx);                                        /* 0x5986b0..0x5986ba */
    NW32(sp - 8u, in.esi);
    NW32(sp - 0xcu, in.edi);
    uint32_t idx = NR32(ecx + 8);
    uint32_t club = NR32(CLUBS) + idx * 0x245u;                   /* 0x5986b4..0x5986c8 */
    NW32(sp - 0x10u, club);                                       /* 0x5986cb */
    NW32(sp - 0x14u, 0x5986d1u);
    KeptRegs cr = {in.ebx, in.ebp, ecx, club};
    regs_set(cr);
    uint32_t nat = c_0053b900(sp - 0x14u, 0x5986d1u, idx * 0x91u, club);
    regs_set(in);
    if (nat) return nat & 0xffffff00u;                            /* 0x5986d6 -> 0x5987ac: xor al, al */
    int16_t rep = (int16_t)NR16(club + 0x80);                     /* 0x5986dc */
    uint32_t c = (uint32_t)(int32_t)rep;
    int64_t bal = (int64_t)(((uint64_t)NR32(ecx + 4) << 32) | NR32(ecx));
    uint32_t t = c * 3u + 0x1770u;                                /* 0x5986eb */
    t = c + t * 8u + 0x7d0u;
    t *= 25u;
    t <<= 2;
    if (bal > (int64_t)(int32_t)t) return (t & 0xffffff00u) | 2u;   /* 0x598702..0x598711 */
    t = c * 3u + 0x2904u;                                         /* 0x598713 */
    t = c + t * 8u + 0xdacu;
    t *= 5u;
    t <<= 3;
    if (bal > (int64_t)(int32_t)t) return (t & 0xffffff00u) | 1u;   /* 0x598727..0x598736 */
    t = c * 3u;                                                   /* 0x598738 */
    t = c + t * 8u;
    t *= 3u;
    t = (t * 5u) << 2;
    t = 0xffd9da60u - t;
    if (bal < (int64_t)(int32_t)t) return (t & 0xffffff00u) | 0xfeu;   /* 0x59874e..0x59875d */
    if (rep < 0x1388) {
        t = ((0u - c) << 2) - c;                                  /* 0x598766..0x598775 */
        t *= 25u;
        t <<= 1;
    } else {
        t = 0xea6u - c;                                           /* 0x598788..0x598798 */
        t = t + t * 3u * 8u;
        t *= 5u;
        t <<= 3;
    }
    if (bal < (int64_t)(int32_t)t) return (t & 0xffffff00u) | 0xffu;   /* 0x598777..0x5987aa */
    return t & 0xffffff00u;                                       /* 0x5987ac */
}

/* ---- transfer_manager.cpp ---- */



/* 0x8c5cf0 TRANSFER_MANAGER::get_offers_for_player, thiscall (player, out list or 0, all), ret 0xc. push ecx, ebx,
 * ebp, esi, edi; the player id at [esp + 0x10] = sp - 4. The search for the player's offer here; when there is one,
 * the recompiled body (it writes the offer list's cursor and appends to the out list). */
uint32_t n_008c5cf0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t out, uint32_t all)
{
    int32_t id = (int32_t)NR32(player);                           /* 0x8c5cf9, read before the test */
    int32_t n = (int32_t)NR32(ecx + 4);
    uint32_t p = NR32(ecx), o = 0;
    if (!(player && id >= (int32_t)NR32(STAFF_COUNT)))            /* 0x8c5cfb..0x8c5d14 */
        for (int32_t i = 0; i < n; i++, p += 4) {                 /* 0x8c5d23..0x8c5d34 */
            uint32_t c = NR32(p);
            if (c && (int32_t)NR32(c + 0xc) == id) { o = c; break; }
        }
    if (o) {
        const uint32_t a[3] = {player, out, all};
        return orig_call(o_008c5cf0, sp, ra, ecx, 3, a);
    }
    NW32(sp - 4u, (uint32_t)id);                                  /* 0x8c5cf0 push ecx, then 0x8c5cff */
    NW32(sp - 8u, cpu.ebx);
    NW32(sp - 0xcu, cpu.ebp);
    NW32(sp - 0x10u, cpu.esi);
    NW32(sp - 0x14u, cpu.edi);
    return 0;
}

/* 0x8c5e40 TRANSFER_MANAGER::get_exchange_offers_for_player, thiscall (player, out list or 0), ret 8. push ecx, ebx,
 * ebp, edi; the count 0 at [esp + 0xc] = sp - 4. The two early exits here; the search (it writes [0xae1080], the
 * cursors of the offer lists and the out list) in the recompiled body. */
uint32_t n_008c5e40(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t out)
{
    int early = (player && (int32_t)NR32(player) >= (int32_t)NR32(STAFF_COUNT)) ||   /* 0x8c5e4a..0x8c5e67 */
                !NR8(NR32(ecx + 0x86e) + NR32(player) * 8u + 2u);                    /* 0x8c5e6a..0x8c5e81 */
    if (!early) {
        const uint32_t a[2] = {player, out};
        return orig_call(o_008c5e40, sp, ra, ecx, 2, a);
    }
    NW32(sp - 4u, 0);                                             /* 0x8c5e40 push ecx, then 0x8c5e4e */
    NW32(sp - 8u, cpu.ebx);
    NW32(sp - 0xcu, cpu.ebp);
    NW32(sp - 0x10u, cpu.edi);
    return 0;
}

/* 0x8cca10 TRANSFER_MANAGER::get_future_transfer, thiscall (player, out entry or 0), ret 8: 1 and the entry of the
 * future transfers table when an offer of the player (state 0x13) points to one. The common exit, no flag 0x10 for
 * the player (0x8cca4c), here; the rest in the recompiled body. The frame of that exit: the SEH record at sp - 0xc
 * (state -1 at the end, the handler 0x963e98, the old fs:[0]; fs:[0] ends as it was), the empty list at sp - 0x1c
 * (LLIST::LLIST 0x68d020, return address at sp - 0x30), ebx, ebp, esi, edi at sp - 0x20 .. sp - 0x2c, and ~LLIST
 * 0x68d040 (return address 0x8ccb13 at sp - 0x30, its push esi = this at sp - 0x34; an empty list frees nothing). */
uint32_t n_008cca10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t out)
{
    if (NR8(NR32(ecx + 0x86e) + NR32(player) * 8u) & 0x10) {     /* 0x8cca49..0x8cca50 */
        const uint32_t a[2] = {player, out};
        return orig_call(o_008cca10, sp, ra, ecx, 2, a);
    }
    const uint32_t L = sp - 0x1cu;
    NW32(sp - 4u, 0xffffffffu);                                   /* 0x8cca10, 0x8ccb06 */
    NW32(sp - 8u, 0x963e98u);
    NW32(sp - 0xcu, NR32(RT_FS_BASE));                            /* 0x8cca17..0x8cca1d */
    NW32(L + 2, 0);                                               /* 0x68d020 */
    NW32(L + 6, 0);
    NW32(L + 0xa, 0);
    NW16(L, 0);
    NW32(sp - 0x20u, cpu.ebx);                                    /* 0x8cca28..0x8cca2d */
    NW32(sp - 0x24u, cpu.ebp);
    NW32(sp - 0x28u, cpu.esi);
    NW32(sp - 0x2cu, cpu.edi);
    NW32(sp - 0x30u, 0x8ccb13u);                                  /* 0x8ccb0e */
    NW32(sp - 0x34u, ecx);                                        /* 0x68d040 push esi */
    return 0;
}

/* 0x8c7560 TRANSFER_MANAGER::player_needs_work_permit, thiscall (player, club, ignore_granted), ret 0xc, the inner
 * function (season_kind_nation.c wraps it). sub esp, 0x210; push esi, edi: esp sp - 0x218. The permit list search
 * (bsearch 0x946464) in the recompiled body. */
uint32_t n_008c7560(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t club, uint32_t ignore)
{
    const uint32_t a[3] = {player, club, ignore};
    KeptRegs in = regs_get();
    NW32(sp - 0x214u, in.esi);                                    /* 0x8c756c, 0x8c756d */
    NW32(sp - 0x218u, in.edi);
    if (!club) return 0;                                          /* 0x8c7570 */
    uint32_t nat = NR32(club + 0x53);
    if (!nat) return 0;                                           /* 0x8c7577 */
    if (!player) return orig_call(o_008c7560, sp, ra, ecx, 3, a); /* 0x8c7582: the assert */
    if (NR8(nat + 0x76) != 0xe) return 0;                         /* 0x8c75ed */
    NW32(sp - 0x21cu, 0);                                         /* 0x8c75f3: 0x53d740 (player, 0) */
    NW32(sp - 0x220u, player);
    NW32(sp - 0x224u, 0x8c75fbu);
    KeptRegs cr = {in.ebx, in.ebp, player, ecx};
    regs_set(cr);
    uint32_t eu = c_0053d740(sp - 0x224u, 0x8c75fbu, 0, player, 0);
    regs_set(in);
    if (eu) return 0;
    if (ignore) return 1;                                         /* 0x8c7602 */
    NW32(sp - 0x21cu, player);                                    /* 0x8c761d */
    NW32(sp - 0x220u, 0x8c7629u);
    uint32_t con = c_004cf5a0(sp - 0x220u, 0x8c7629u, NR32(CONTRACT_MANAGER), player);
    if (!con || (NR8(con + 0x35) & 0x3f) != 2) return 1;          /* 0x8c7629..0x8c7636 */
    int32_t id = (int32_t)NR32(player);
    if (id >= (int32_t)NR32(STAFF_COUNT)) return 1;               /* 0x8c7638..0x8c7642 */
    if (!(NR8(NR32(ecx + 0x86e) + (uint32_t)id * 8u) & 0x20)) return 1;   /* 0x8c7644..0x8c764e */
    return orig_call(o_008c7560, sp, ra, ecx, 3, a);              /* 0x8c7650: the bsearch */
}

/* ---- injury.cpp ---- */

/* 0x62ed70 Injury::get_player_injury, thiscall (player), ret 4. sub esp, 0x200; push esi, edi; the call of the
 * injury update 0x62c680 at sp - 0x210 with esi this and edi the player. */
uint32_t n_0062ed70(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player)
{
    if (!player) {                                                /* 0x62ed83 */
        const uint32_t a[1] = {player};
        return orig_call(o_0062ed70, sp, ra, ecx, 1, a);
    }
    KeptRegs in = regs_get();
    NW32(sp - 0x204u, in.esi);                                    /* 0x62ed76, 0x62ed77 */
    NW32(sp - 0x208u, in.edi);
    if ((int32_t)NR32(player) >= (int32_t)NR32(STAFF_COUNT)) return 0;   /* 0x62edee..0x62edf7 */
    const uint32_t a[1] = {player};
    KeptRegs cr = {in.ebx, in.ebp, ecx, player};
    regs_set(cr);
    nx_call(f_0062c680, sp - 0x210u, 0x62ee01u, ecx, 1, a);       /* 0x62edf9 */
    regs_set(in);
    uint32_t id = NR32(player);
    int32_t i = (int32_t)NR32(id * 31u + NR32(ecx) + 0xeu);       /* 0x62ee01..0x62ee0c */
    if (i == -1) return 0;
    return (uint32_t)i * 0x30u + NR32(ecx + 4);                   /* 0x62ee15..0x62ee1f */
}

/* ---- Date.cpp ---- */

static inline int leap_year(uint32_t y)                            /* the test at 0x54c9ab..0x54c9e9, y unsigned 16 */
{
    if (y & 1) return 0;
    if (y & 3) return 0;
    if (y % 100) return 1;
    return y % 400 == 0;
}

/* 0x417c10 Date::operator=, thiscall (result, src), ret 8: copies src into this, then this into result. push ecx,
 * then [esp] = 0. */
uint32_t n_00417c10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t result, uint32_t src)
{
    (void)ra;
    NW32(sp - 4u, 0);                                             /* 0x417c10, 0x417c15 */
    NW16(ecx + 2, NR16(src + 2));                                 /* 0x417c1d..0x417c2e, in this order */
    NW16(ecx, NR16(src));
    NW32(ecx + 4, NR32(src + 4));
    NW32(result, NR32(ecx));                                      /* 0x417c35..0x417c3c */
    NW32(result + 4, NR32(ecx + 4));
    return result;
}

#define SUB_DATE 0xae24c0u
#define SUB_GUARD 0xae249eu
#define ADD_DATE 0xae2420u
#define ADD_GUARD 0xae2469u

/* 0x54c8e0 Date::sub_days, thiscall (out, s16 days), ret 8, by the static date 0xae24c0. sub esp, 0x10; push esi,
 * edi; [esp + 8] = sp - 0x10 set to 0; push ebx, ebp on the path of a count of 0 or more. The first call (the guard
 * bit) and a negative count run the recompiled body. */
uint32_t n_0054c8e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t out, uint32_t days)
{
    if (!(NR8(SUB_GUARD) & 1) || (int16_t)days < 0) {             /* 0x54c8fc, 0x54c933 */
        const uint32_t a[2] = {out, days};
        return orig_call(o_0054c8e0, sp, ra, ecx, 2, a);
    }
    NW32(sp - 0x14u, cpu.esi);                                    /* 0x54c8e3..0x54c8f2 */
    NW32(sp - 0x18u, cpu.edi);
    NW32(sp - 0x10u, 0);
    NW32(sp - 0x1cu, cpu.ebx);                                    /* 0x54c984, 0x54c985 */
    NW32(sp - 0x20u, cpu.ebp);
    int16_t n = (int16_t)days;
    uint16_t year = NR16(ecx + 2);                                /* 0x54c986 bp */
    int16_t day = (int16_t)(NR16(ecx) - (uint16_t)n);             /* 0x54c991..0x54c994 di */
    for (;;) {
        uint16_t prev = (uint16_t)(year - 1);                     /* 0x54c99e si */
        if (day >= 0) break;                                      /* 0x54c9eb / 0x54c9fa */
        day = (int16_t)(day + (leap_year(prev) ? 0x16e : 0x16d));
        year = prev;
    }
    NW16(SUB_DATE + 2, year);                                     /* 0x54ca09..0x54ca6a */
    NW16(SUB_DATE, (uint16_t)day);
    NW32(SUB_DATE + 4, (uint32_t)leap_year(year));
    NW32(out, NR32(SUB_DATE));                                    /* 0x54ca74..0x54ca88 */
    NW32(out + 4, NR32(SUB_DATE + 4));
    return out;
}

/* 0x54c5b0 Date::add_days, thiscall (out, s16 days), ret 8, by the static date 0xae2420. sub esp, 0x10; push ebx,
 * esi, edi; [esp + 0xc] = sp - 0x10 set to 0; push ebp on the path of a count of 0 or more. The first call and a
 * negative count run the recompiled body. */
uint32_t n_0054c5b0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t out, uint32_t days)
{
    if (!(NR8(ADD_GUARD) & 1) || (int16_t)days < 0) {             /* 0x54c5c2, 0x54c604 */
        const uint32_t a[2] = {out, days};
        return orig_call(o_0054c5b0, sp, ra, ecx, 2, a);
    }
    NW32(sp - 0x14u, cpu.ebx);                                    /* 0x54c5b8..0x54c5c4 */
    NW32(sp - 0x18u, cpu.esi);
    NW32(sp - 0x1cu, cpu.edi);
    NW32(sp - 0x10u, 0);
    NW32(sp - 0x20u, cpu.ebp);                                    /* 0x54c656 */
    int16_t n = (int16_t)days;
    uint16_t year = NR16(ecx + 2);                                /* 0x54c657 bp */
    int16_t day = (int16_t)(NR16(ecx) + (uint16_t)n);             /* 0x54c662..0x54c665 di */
    for (;;) {
        if (leap_year(year)) {                                    /* 0x54c66f..0x54c6b1 */
            if (day <= 0x16d) break;
            day = (int16_t)(day - 0x16e);
        } else {
            if (day <= 0x16c) break;                              /* 0x54c6c3 */
            day = (int16_t)(day - 0x16d);
        }
        year++;
    }
    NW16(ADD_DATE + 2, year);                                     /* 0x54c6d3..0x54c72e */
    NW16(ADD_DATE, (uint16_t)day);
    NW32(ADD_DATE + 4, (uint32_t)leap_year(year));
    NW32(out, NR32(ADD_DATE));                                    /* 0x54c738..0x54c74c */
    NW32(out + 4, NR32(ADD_DATE + 4));
    return out;
}

/* ---- human_manager.cpp ---- */

/* 0x600e90 human_manager_get_stand_in_manager, cdecl (club): the assistant [club + 0xd3], else of the five coaches
 * at [club + 0x19f] the one with the highest current reputation (word + 0xa of [staff + 0x69]; the first of equals).
 * Pushes ebx, esi, edi. */
uint32_t n_00600e90(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    (void)ra, (void)ecx;
    NW32(sp - 4u, cpu.ebx);                                       /* 0x600e90..0x600e98 */
    NW32(sp - 8u, cpu.esi);
    NW32(sp - 0xcu, cpu.edi);
    uint32_t best = NR32(club + 0xd3);                            /* 0x600ea1 */
    if (best) return best;
    for (uint32_t i = 0; i < 5; i++) {                            /* 0x600ead..0x600eda */
        uint32_t s = NR32(club + 0x19fu + i * 4u);
        if (!s) continue;
        uint32_t r = NR32(s + 0x69);
        if (!r) continue;
        if (!best || (int16_t)NR16(r + 0xa) > (int16_t)NR16(NR32(best + 0x69) + 0xa)) best = s;
    }
    return best;
}

/* The record of a human manager, or the assert: the current manager when none is given (0x5fd222..0x5fd237). */
#define HUMAN_CURRENT() NR32(0xb74c26u + (uint32_t)((int32_t)(int16_t)NR16(0xb77c7au) * 0x300))

/* 0x5fd210 HUMAN_MANAGER::is_on_holiday, thiscall (manager or 0), ret 4, the inner function (quick_result.c). */
uint32_t n_005fd210(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t manager)
{
    uint32_t m = manager ? manager : HUMAN_CURRENT();
    if (!m) {
        const uint32_t a[1] = {manager};
        return orig_call(o_005fd210, sp, ra, ecx, 1, a);
    }
    int32_t i = (int32_t)(NR32(m) - NR32(STAFF_COUNT) + 0x10u);   /* 0x5fd2a5..0x5fd2ae */
    if (i < 0 || i > (int32_t)(NR32(ecx + 4) - 1u)) return 0;     /* 0x5fd2b1, 0x5fd2b9 */
    return NR32((uint32_t)i * 0xa6efu + NR32(ecx) + 0x9a01u);     /* 0x5fd2bb..0x5fd2d2 */
}

/* 0x5fea50 HUMAN_MANAGER::get_holiday_option, thiscall (s8 option, manager or 0), ret 8: al the option byte, eax bits
 * 8..31 those of the sign-extended option. */
uint32_t n_005fea50(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t option, uint32_t manager)
{
    uint32_t m = manager ? manager : HUMAN_CURRENT();
    int32_t i = m ? (int32_t)(NR32(m) - NR32(STAFF_COUNT) + 0x10u) : -1;
    if (!m || i < 0 || i > (int32_t)(NR32(ecx + 4) - 1u)) {       /* 0x5fea73, 0x5feab1, 0x5feab9: the asserts */
        const uint32_t a[2] = {option, manager};
        return orig_call(o_005fea50, sp, ra, ecx, 2, a);
    }
    int32_t o = (int8_t)option;                                   /* 0x5fead2 */
    uint8_t b = NR8((uint32_t)i * 0xa6efu + (uint32_t)o + NR32(ecx) + 0x9b23u);
    return ((uint32_t)o & 0xffffff00u) | b;
}

/* 0x600a50 human_manager_is_human_club, cdecl (club, ignore_holiday, quick, manager, any). Column 5 is 2: the
 * wrapper of hot_loops.c ticks the window pump and runs an exact host copy of the common path. This does the same:
 * a club, no human manager at [club + 0xcf] for the argument (0x600a83..0x600aa5), and not a national side
 * (0x5409b0 at 0x600be6) gives 0, with the stack words of hot_loops.c; every other case runs the recompiled body
 * before anything is written. */
uint32_t n_00600a50(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club, uint32_t ignore, uint32_t quick,
                    uint32_t manager, uint32_t any)
{
    (void)ecx;
    win_work_tick();
    if (club) {
        uint32_t mgr = NR32(club + 0xcf), esi = manager ? manager : mgr;
        int human = mgr && esi == mgr && (int32_t)NR32(esi) >= (int32_t)(NR32(STAFF_COUNT) - 0x10u);
        if (!human && (int32_t)NR32(club) < (int32_t)(NR32(CLUB_COUNT) - NR32(NATION_COUNT))) {
            NW32(sp - 0x204u, cpu.ebx);                           /* 0x600a56..0x600a59 */
            NW32(sp - 0x208u, cpu.ebp);
            NW32(sp - 0x20cu, cpu.esi);
            NW32(sp - 0x210u, cpu.edi);
            NW32(sp - 0x214u, club);                              /* 0x600be5 push edi; call 0x5409b0 */
            NW32(sp - 0x218u, 0x600bebu);
            NW32(sp - 0x41cu, esi);                               /* 0x540a36 push esi */
            return 0;
        }
    }
    const uint32_t a[5] = {club, ignore, quick, manager, any};
    return orig_call(o_00600a50, sp, ra, 0, 5, a);
}
