/* Native leaves of the AI transfer search (native.h, docs/research/2026-12-06-native-leaves.md): the small functions
 * of the Database, contract, transfer, finance, injury, human manager and Date files that the search calls millions
 * of times a day.
 *
 * The rare paths. An assert path (an error box, 0x944cff .. 0x5e8290 and [0xb67a34] = 0) that the function reaches
 * before it writes anything or calls a function with a side effect runs the recompiled body o_XXXXXXXX with the
 * same esp, return address and arguments (orig_call), so the box and its writes stay those of the original. An
 * assert path after such a call stops the program (native_fatal).
 *
 * Reads and writes of g_mem outside the stack, per function (callees not counted):
 * 0x4cf5a0 CONTRACT_MANAGER::get_contract: reads [staff], [0xae2364], [0xae2d0c] + id * 0x4f, [this]. No writes.
 * 0x4cf5f0 get_contract_for_club: the same, [club], the loan link at contract-link record + 4, and [rec + 4] of the
 *   contract records; calls club_get_linked_b_team 0x540a50 (club, &out, 1) when the main contract is not the
 *   club's. No writes.
 * 0x53ca90 database_get_club_manager: [club + 0xcf], [club], [club + 0x53], [0xae235c], [0xae2350]; calls 0x540a50
 *   and database_get_national_team 0x53b3d0. No writes.
 * 0x53b900 database_is_national_team, 0x5409b0 club_is_national_team: [club], [0xae235c], [0xae2350]. No writes.
 * 0x5a0590 FinanceTable::get_club_finance: [club], [this]; calls 0x540a50. No writes.
 * 0x5986b0 Finance::get_wealth_band (the inner function; inflation.c wraps it): [fin], [fin + 4], [fin + 8],
 *   [0xae23b4], the reputation word [club + 0x80]; calls 0x53b900. No writes.
 * 0x8cca10 TRANSFER_MANAGER::get_future_transfer: the flag byte [[this + 0x86e] + id * 8] (bit 0x10 cleared when
 *   no future transfer is found), the offers [this] and their state byte + 0x2c, the future table [this + 0x920],
 *   [this + 0x928]; writes [out]. A list on its stack (0x68d020) that 0x8c5cf0 and 0x8c5e40 fill, and
 *   LLIST::clear 0x68d080 and ~LLIST 0x68d040 free (heap).
 * 0x8c5cf0 get_offers_for_player: [this], [this + 4], the offers (+0xc player, +0x2c state, +0x2e, +0 list);
 *   writes the iterator word + 0xa of the offer's list; appends to the out list (0x68d0d0, heap).
 * 0x8c5e40 get_exchange_offers_for_player: [this], [this + 4], [this + 0x86e], the offers (+8 club, +0x2c, +0x2e,
 *   +4 list); writes [0xae1080] (the get_contract result, twice) and the iterator word of each list it walks;
 *   appends to the out list.
 * 0x8c7560 TRANSFER_MANAGER::player_needs_work_permit (the inner function; season_kind_nation.c wraps it): [club +
 *   0x53], [nation + 0x76], the contract byte + 0x35, [this + 0x86e], [this + 0x93a], [this + 0x93e]; calls 0x53d740,
 *   0x4cf5a0 and bsearch 0x946464. No writes.
 * 0x62ed70 Injury::get_player_injury: [player], [0xae2364], [this], [this + 4]; calls the injury update 0x62c680
 *   (writes, random).
 * 0x54c8e0 Date::sub_days, 0x54c5b0 Date::add_days: [this], [this + 2]; write the static date 0xae24c0 (word, word,
 *   dword) or 0xae2420, and [out], [out + 4]. The first call sets the guard bit (0xae249e, 0xae2469): orig_call.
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
 *   return. The nation [0x9cf434] path calls 0x53d740, 0x4cf5a0 and the Date constructor 0x549f70.
 * 0x5408c0 database_get_reputation_scope: [viewer + 0x39], [person + 0x1a], [person + 0x39], [club + 0x53],
 *   [0xae2364], [viewer + 0x61] word + 9, [club + 0x80]; calls 0x53d980 at 0x540910 and 0x54092f. No writes.
 * 0x5407e0 database_get_staff_reputation_for_viewer: calls 0x5408c0; reads the reputation words of [staff + 0x69]
 *   (+8, +0xa, +0xc) or [staff + 0x61] (+9, +0xb, +0xd). No writes.
 * 0x600a50 human_manager_is_human_club: the common path of hot_loops.c (a club of the computer that is not a
 *   national side); every other case runs o_00600a50. No writes. */
#include "native.h"
#include "foreign_limits.h"

void f_00540a50(void);
void f_0053b3d0(void);
void f_0068d080(void);
void f_0068d040(void);
void f_0068d0d0(void);
void f_00946464(void);
void f_0062c680(void);
void f_00549f70(void);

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

/* The recompiled body of a set function from native code, with the original's esp, return address and arguments:
 * the assert paths reached before any write. */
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
uint32_t n_004cf5a0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff)
{
    (void)sp, (void)ra;
    if (!staff) return 0;                                         /* 0x4cf5a6 */
    int32_t id = (int32_t)NR32(staff);
    if (id >= (int32_t)NR32(STAFF_COUNT)) return 0;               /* 0x4cf5b3 jl */
    int32_t link = (int32_t)NR32(NR32(CONTRACT_LINKS) + (uint32_t)id * 0x4fu);   /* 0x4cf5bc..0x4cf5c9 */
    if (link < 0) return 0;                                       /* 0x4cf5ce */
    return (uint32_t)link * 0x50u + NR32(ecx);                    /* 0x4cf5d5..0x4cf5dd */
}

/* 0x4cf5f0 CONTRACT_MANAGER::get_contract_for_club, thiscall (staff, club), ret 8. Pushes ebx, ebp, esi, edi. */
uint32_t n_004cf5f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club)
{
    (void)ra;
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
    /* 0x4cf65d: 0x540a50 (club, &out, 1) with out the argument word [esp + 0x14] = sp + 4; esp sp - 0x10 after the
     * pushes, three arguments, so the callee's esp is sp - 0x20. */
    if (!linked_none(club)) {
        const uint32_t a[3] = {club, sp + 4u, 1};
        uint32_t l = nx_call(f_00540a50, sp - 0x20u, 0x4cf66au, 0, 3, a);
        if (l && !NR32(sp + 4u)) club = l;                        /* 0x4cf66d..0x4cf679 */
    }
    cid = NR32(club);                                             /* 0x4cf67b */
    if (NR32(main + 4) == cid) return main;                       /* 0x4cf67e..0x4cf68b */
    if (other && NR32(other + 4) == cid) return other;            /* 0x4cf6a6..0x4cf6b5 */
    return 0;
}

/* ---- Database.cpp ---- */

/* 0x53ca90 database_get_club_manager, cdecl (club). sub esp, 0x200; push esi. */
uint32_t n_0053ca90(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    (void)ecx;
    if (!club) {                                                  /* 0x53caa0: the assert, nothing done yet */
        const uint32_t a[1] = {club};
        return orig_call(o_0053ca90, sp, ra, 0, 1, a);
    }
    for (;;) {
        uint32_t m = NR32(club + 0xcf);                           /* 0x53caa2 */
        if (m) return m;
        if (!linked_none(club)) {                                 /* 0x53cab0: (club, 0, 1), esp sp - 0x210 */
            const uint32_t a[3] = {club, 0, 1};
            uint32_t l = nx_call(f_00540a50, sp - 0x214u, 0x53cabau, 0, 3, a);
            if (l && NR32(l + 0xcf)) return NR32(l + 0xcf);       /* 0x53cabd..0x53cac9, 0x53cb6f */
        }
        if ((int32_t)NR32(club) < (int32_t)(NR32(CLUB_COUNT) - NR32(NATION_COUNT))) return 0;   /* 0x53cacf..0x53cae0 */
        const uint32_t a[1] = {NR32(club + 0x53)};                /* 0x53cae2: push, esp sp - 0x208 */
        club = nx_call(f_0053b3d0, sp - 0x20cu, 0x53caebu, 0, 1, a);
        if (!club) native_fatal(0x53caf4u, "database_get_club_manager: no national team (the assert path)");
    }
}

/* 0x53b900 database_is_national_team, cdecl (club): the last 2 * nations rows of the club table. */
uint32_t n_0053b900(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    (void)ecx;
    if (!club) {
        const uint32_t a[1] = {club};
        return orig_call(o_0053b900, sp, ra, 0, 1, a);
    }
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
    return (int32_t)NR32(club) >= (int32_t)(NR32(CLUB_COUNT) - NR32(NATION_COUNT));   /* 0x540a2a..0x540a43 */
}

/* 0x53d740 database_is_staff_eu_national, cdecl (staff, nation of the club or 0). */
uint32_t n_0053d740(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t nation)
{
    (void)sp, (void)ra, (void)ecx;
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

/* 0x53d980 database_is_staff_foreign, cdecl (person, nation, groups), the inner function (foreign_limits.c wraps it
 * with the rule of no foreign limits, by return address). sub esp, 0x10; push ebx, ebp, esi, edi: esp sp - 0x20. */
uint32_t n_0053d980(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t person, uint32_t nation, uint32_t groups)
{
    (void)ra, (void)ecx;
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
    /* 0x53dab6: 0x53d740 (person, 0), esp sp - 0x28 after the pushes. */
    if (c_0053d740(sp - 0x2cu, 0x53dac2u, 0, person, 0)) return 1;
    uint32_t con = c_004cf5a0(sp - 0x28u, 0x53dad9u, NR32(CONTRACT_MANAGER), person);   /* 0x53dac9..0x53dad4 */
    if (!con) return 1;                                           /* 0x53dadd */
    /* 0x53dadf: Date (1, 0, 1998, -1) into [esp + 0x28] = sp - 8 (four pushes, esp sp - 0x30). */
    const uint32_t a[4] = {1, 0, 0x7ceu, 0xffffffffu};
    uint32_t d = nx_call(f_00549f70, sp - 0x34u, 0x53daf3u, sp - 8u, 4, a);
    uint32_t lo = NR32(d);
    uint16_t year = (uint16_t)(lo >> 16), cyear = NR16(con + 0x27);
    if (year > cyear) return 0;                                   /* 0x53db09 ja */
    if (year < cyear) return 1;                                   /* jb */
    return (int16_t)lo > (int16_t)NR16(con + 0x25) ? 0 : 1;       /* 0x53db10..0x53db1b */
}

/* 0x53d980 from 0x5408c0 (return addresses 0x540915, 0x540934, where the wrapper of foreign_limits.c does nothing). */
static inline uint32_t foreign_from_scope(uint32_t sp, uint32_t ra, uint32_t person, uint32_t nation)
{
    if (native_ok[NI_0053d980]) return n_0053d980(sp, ra, 0, person, nation, 1);
    const uint32_t a[3] = {person, nation, 1};
    return nx_call(f_0053d980, sp, ra, 0, 3, a);
}

/* 0x5408c0 database_get_reputation_scope, cdecl (staff, viewer): al 0 same club or nation of clubs, 2 same nation,
 * 3 or 4. eax bits 8..31 are those of the last eax; on the path with no viewer (0x5408c8), the caller's eax (eax_in).
 * push esi; push edi: esp sp - 8. */
static inline uint32_t scope(uint32_t sp, uint32_t staff, uint32_t viewer, uint32_t eax_in)
{
    uint32_t eax = eax_in;
    uint8_t al;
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
    eax = foreign_from_scope(sp - 0x18u, 0x540915u, viewer, eax); /* 0x54090c: three pushes */
    if (!eax) { al = 2; goto out; }                               /* 0x540918 */
    eax = NR32(staff + 0x39);                                     /* 0x540921 */
    if (eax) {
        eax = foreign_from_scope(sp - 0x18u, 0x540934u, viewer, NR32(eax + 0x53));   /* 0x540928 */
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

/* 0x5408c0, cdecl (staff, viewer). Column 5 is 2: hot_spots.c holds an exact host copy and adds nothing. From
 * recompiled code (the adapter) cpu.eax is the caller's eax; native callers read al only. */
uint32_t n_005408c0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t viewer)
{
    (void)ra, (void)ecx;
    return scope(sp, staff, viewer, cpu.eax);
}

/* The reputation blend of 0x5407e0: (a + (a < 0)) >> 1 + (b + (b < 0)) >> 1 in ax, eax bits 16..31 from the second
 * half (0x540829..0x54085b). */
static inline uint32_t rep_blend(int32_t a, int32_t b)
{
    int32_t x = (a + (a < 0)) >> 1, y = (b + (b < 0)) >> 1;
    return ((uint32_t)y & 0xffff0000u) | ((uint32_t)(x + y) & 0xffffu);
}

/* 0x5407e0 database_get_staff_reputation_for_viewer, cdecl (staff, viewer, non_player): by the scope, the current
 * (+0xc / +0xd), home (+8 / +9) or world (+0xa / +0xb) reputation word, or a blend. push esi; then two pushes and
 * the call: 0x5408c0's esp is sp - 0x10. */
uint32_t n_005407e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t viewer, uint32_t non_player)
{
    (void)ra, (void)ecx;
    uint32_t s;
    if (non_player) {
        /* 0x5407e9: eax = viewer at the call. */
        if (!native_ok[NI_005408c0]) cpu.eax = viewer;
        s = native_ok[NI_005408c0] ? scope(sp - 0x10u, staff, viewer, viewer)
                                   : c_005408c0(sp - 0x10u, 0x5407f8u, 0, staff, viewer);
        uint8_t al = (uint8_t)s;
        uint32_t r = NR32(staff + 0x69);
        if (al == 4) return (s & 0xffff0000u) | NR16(r + 0xc);   /* 0x5407fb */
        if (al == 2) return (s & 0xffff0000u) | NR16(r + 8);     /* 0x540808 */
        if (al == 0) return (r & 0xffff0000u) | NR16(r + 0xa);   /* 0x540815: mov eax, [esi + 0x69] */
        int32_t a = al == 3 ? (int16_t)NR16(r + 0xc) : (int16_t)NR16(r + 0xa);   /* 0x540825 */
        return rep_blend(a, (int16_t)NR16(r + 8));
    }
    /* 0x54085f: eax = 0 (the third argument) at the call. */
    if (!native_ok[NI_005408c0]) cpu.eax = 0;
    s = native_ok[NI_005408c0] ? scope(sp - 0x10u, staff, viewer, 0)
                               : c_005408c0(sp - 0x10u, 0x54086eu, 0, staff, viewer);
    uint8_t al = (uint8_t)s;
    uint32_t r = NR32(staff + 0x61);
    if (al == 4) return (r & 0xffff0000u) | NR16(r + 0xd);       /* 0x540871: mov eax, [esi + 0x61] */
    if (al == 2) return (s & 0xffff0000u) | NR16(r + 9);         /* 0x54087e */
    if (al == 0) return (s & 0xffff0000u) | NR16(r + 0xb);       /* 0x54088b */
    int32_t a = al == 3 ? (int16_t)NR16(r + 0xd) : (int16_t)NR16(r + 0xb);   /* 0x540898..0x5408a5 */
    return rep_blend(a, (int16_t)NR16(r + 9));
}

/* ---- fin_prm.cpp ---- */

/* 0x5a0590 FinanceTable::get_club_finance, thiscall (club), ret 4: records of 0x167 bytes, by the senior side of a
 * B team. sub esp, 0x204; push esi, edi: esp sp - 0x20c; the out word [esp + 8] = sp - 0x204. */
uint32_t n_005a0590(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    if (!club) {                                                  /* 0x5a05a3 */
        const uint32_t a[1] = {club};
        return orig_call(o_005a0590, sp, ra, ecx, 1, a);
    }
    if (!linked_none(club)) {                                     /* 0x5a060e: three pushes */
        const uint32_t a[3] = {club, sp - 0x204u, 1};
        uint32_t l = nx_call(f_00540a50, sp - 0x21cu, 0x5a061bu, 0, 3, a);
        if (l && !NR32(sp - 0x204u)) club = l;                    /* 0x5a061e..0x5a062a */
    }
    return NR32(club) * 0x167u + NR32(ecx);                       /* 0x5a062c..0x5a063c */
}

/* 0x5986b0 Finance::get_wealth_band, thiscall (), the inner function (inflation.c wraps it). The 64-bit balance
 * [fin], [fin + 4] against steps of the club reputation c: above 2500c + 5000000 gives 2, above 1000c + 3500000 1,
 * below -1500c - 2500000 -2, below -250c (c < 5000) or 1000 (3750 - c) -1, else 0. al only: eax bits 8..31 are those
 * of the last step. push ebx, esi, edi; push edi; the call of 0x53b900 at sp - 0x14. */
uint32_t n_005986b0(uint32_t sp, uint32_t ra, uint32_t ecx)
{
    (void)ra;
    uint32_t idx = NR32(ecx + 8);
    uint32_t club = NR32(CLUBS) + idx * 0x245u;                   /* 0x5986b4..0x5986c8 */
    uint32_t nat = c_0053b900(sp - 0x14u, 0x5986d1u, 0, club);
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

/* The LLIST of the game (+0 count word, +2 head, +6 tail, +0xa cursor; a node: +0 data, +6 next). */
static inline uint32_t list_next(uint32_t l)                     /* LLIST::next 0x68d1b0 */
{
    uint32_t n = NR32(l + 0xa);
    if (!n) return 0;
    uint32_t d = NR32(n);
    NW32(l + 0xa, NR32(n + 6));
    return d;
}

/* The offer states that the offer counts skip: 2, 3, 4, 0x10, 0x14, and 0xf from the third round (+0x2e). */
static inline int offer_open(uint32_t o)
{
    uint8_t s = NR8(o + 0x2c);
    if (s == 2 || s == 3 || s == 0x14 || s == 0x10 || s == 4) return 0;
    if (s == 0xf) return NR8(o + 0x2e) < 3;
    return 1;
}

/* 0x8c5cf0 TRANSFER_MANAGER::get_offers_for_player, thiscall (player, out list or 0, all), ret 0xc. Five pushes:
 * esp sp - 0x14; the appends 0x68d0d0 (data, 4) at sp - 0x20. */
uint32_t n_008c5cf0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t out, uint32_t all)
{
    (void)ra;
    int32_t id = (int32_t)NR32(player);                           /* 0x8c5cf9, read before the test */
    if (player && id >= (int32_t)NR32(STAFF_COUNT)) return 0;     /* 0x8c5cfb..0x8c5d14 */
    int32_t n = (int32_t)NR32(ecx + 4);
    uint32_t p = NR32(ecx), o = 0;
    for (int32_t i = 0; i < n; i++, p += 4) {                     /* 0x8c5d23..0x8c5d34 */
        uint32_t c = NR32(p);
        if (c && (int32_t)NR32(c + 0xc) == id) { o = c; break; }
    }
    if (!o) return 0;
    uint32_t l = NR32(o);                                         /* 0x8c5d50 */
    if (!l) {                                                     /* 0x8c5de9 */
        if (!all && !offer_open(o)) return 0;
        if (out) {
            const uint32_t a[2] = {o + 0x20u, 4};
            nx_call(f_0068d0d0, sp - 0x20u, 0x8c5e33u, out, 2, a);
        }
        return 1;
    }
    NW32(l + 0xa, NR32(l + 2));                                   /* 0x8c5d5a..0x8c5d65 */
    uint32_t count = 0;
    for (uint32_t d = list_next(NR32(o)); d; d = list_next(NR32(o))) {
        uint32_t c = NR32(NR32(ecx) + NR32(d) * 4u);              /* 0x8c5d7b..0x8c5d80 */
        if (!c || (int32_t)NR32(c + 0xc) != id) continue;
        if (!all && !offer_open(c)) continue;                     /* 0x8c5d90..0x8c5dbe */
        if (out) {
            const uint32_t a[2] = {d, 4};
            nx_call(f_0068d0d0, sp - 0x20u, 0x8c5dceu, out, 2, a);
        }
        count++;
    }
    return count;
}

/* 0x8c5e40 TRANSFER_MANAGER::get_exchange_offers_for_player, thiscall (player, out list or 0), ret 8: the open offers
 * of the player's club that hold the player in part exchange. Four pushes (esp sp - 0x10), push esi at 0x8c5eed. */
uint32_t n_008c5e40(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t out)
{
    (void)ra;
    if (player && (int32_t)NR32(player) >= (int32_t)NR32(STAFF_COUNT)) return 0;   /* 0x8c5e4a..0x8c5e67 */
    if (!NR8(NR32(ecx + 0x86e) + NR32(player) * 8u + 2u)) return 0;               /* 0x8c5e6a..0x8c5e81 */
    uint32_t con = c_004cf5a0(sp - 0x18u, 0x8c5e90u, NR32(CONTRACT_MANAGER), player);
    NW32(0xae1080u, con);                                         /* 0x8c5e92 */
    if (!con || !(NR32(CLUBS) + NR32(con + 4) * 0x245u)) return 0;   /* 0x8c5e97..0x8c5eb1 */
    con = c_004cf5a0(sp - 0x18u, 0x8c5ec8u, NR32(CONTRACT_MANAGER), player);
    NW32(0xae1080u, con);                                         /* 0x8c5eca */
    uint32_t club = con ? NR32(CLUBS) + NR32(con + 4) * 0x245u : 0;
    uint32_t cid = NR32(club);                                    /* 0x8c5eeb */
    uint32_t count = 0;
    uint32_t p = NR32(ecx);
    for (int32_t i = 0; i < (int32_t)NR32(ecx + 4); i++, p += 4) {   /* 0x8c5ef4..0x8c5faa */
        uint32_t o = NR32(p);
        if (!o || NR32(o + 8) != cid || !offer_open(o)) continue; /* 0x8c5eff..0x8c5f3b */
        uint32_t l = NR32(o + 4);                                 /* 0x8c5f3d */
        if (l) {
            NW32(l + 0xa, NR32(l + 2));                           /* 0x8c5f44 */
            for (uint32_t d = list_next(NR32(NR32(p) + 4)); d; d = list_next(NR32(NR32(p) + 4))) {
                if (NR32(d) != NR32(player)) continue;            /* 0x8c5f58..0x8c5f5f */
                if (out) {                                        /* 0x8c5f71: esp sp - 0x1c after two pushes */
                    const uint32_t a[2] = {NR32(p) + 0x20u, 4};
                    nx_call(f_0068d0d0, sp - 0x20u, 0x8c5f86u, out, 2, a);
                }
                count++;
                break;
            }
        }
        if (count == NR8(NR32(ecx + 0x86e) + NR32(player) * 8u + 2u)) break;   /* 0x8c5f8a..0x8c5f9f */
    }
    return count;
}

/* 0x8cca10 TRANSFER_MANAGER::get_future_transfer, thiscall (player, out entry or 0), ret 8: 1 and the entry of the
 * future transfers table when an offer of the player (state 0x13) points to one. The frame: the SEH record at
 * sp - 0xc .. sp - 4 (fs:[0] ends as it was; an exception stops native code in nx_call), the list at sp - 0x1c, four
 * pushes, esp sp - 0x2c. */
uint32_t n_008cca10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t out)
{
    (void)ra;
    uint32_t flags = NR32(ecx + 0x86e);
    if (!(NR8(flags + NR32(player) * 8u) & 0x10)) return 0;      /* 0x8cca49..0x8cca50; ~LLIST of an empty list frees
                                                                   * nothing (0x68d043) */
    const uint32_t L = sp - 0x1cu;
    NW32(L + 2, 0);                                               /* LLIST::LLIST 0x68d020 */
    NW32(L + 6, 0);
    NW32(L + 0xa, 0);
    NW16(L, 0);
    uint32_t fut = 0xffffffffu, found = 0;
    if (c_008c5cf0(sp - 0x3cu, 0x8cca65u, ecx, player, L, 0)) {   /* 0x8cca56 */
        NW32(L + 0xa, NR32(L + 2));                               /* 0x8cca6b..0x8cca73 */
        for (uint32_t d = list_next(L); d; d = list_next(L))
            if (NR8(NR32(NR32(ecx) + NR32(d) * 4u) + 0x2c) == 0x13) {   /* 0x8cca80..0x8cca8a */
                fut = NR32(d);
                found = fut != 0xffffffffu;                       /* 0x8cca9b..0x8ccaa0 */
                break;
            }
    }
    if (!found) {
        nx_call(f_0068d080, sp - 0x30u, 0x8ccaafu, L, 0, NULL);   /* 0x8ccaa6 LLIST::clear */
        if (c_008c5e40(sp - 0x38u, 0x8ccabcu, ecx, player, L)) {  /* 0x8ccaaf */
            NW32(L + 0xa, NR32(L + 2));                           /* 0x8ccac0..0x8ccac8 */
            for (uint32_t d = list_next(L); d; d = list_next(L))
                if (NR8(NR32(NR32(ecx) + NR32(d) * 4u) + 0x2c) == 0x13) {   /* 0x8ccad5..0x8ccadf */
                    fut = NR32(d);
                    found = fut != 0xffffffffu;                   /* 0x8ccb2a..0x8ccb2f */
                    break;
                }
        }
        if (!found) {                                             /* 0x8ccaee: no future transfer, clear the flag */
            uint32_t a = NR32(ecx + 0x86e) + NR32(player) * 8u;
            NW8(a, NR8(a) & 0xefu);
            nx_call(f_0068d040, sp - 0x30u, 0x8ccb13u, L, 0, NULL);   /* 0x8ccb0e ~LLIST */
            return 0;
        }
    }
    if (out) {                                                    /* 0x8ccb31..0x8ccb62 */
        int32_t n = (int32_t)NR32(ecx + 0x928);
        uint32_t t = NR32(ecx + 0x920);
        for (int32_t i = 0; i < n; i++)
            if (NR32(t + (uint32_t)i * 12u + 8u) == fut) {
                NW32(out, t + (uint32_t)i * 12u);
                break;
            }
    }
    nx_call(f_0068d040, sp - 0x30u, 0x8ccb75u, L, 0, NULL);       /* 0x8ccb70 ~LLIST */
    return 1;
}

/* 0x8c7560 TRANSFER_MANAGER::player_needs_work_permit, thiscall (player, club, ignore_granted), ret 0xc, the inner
 * function (season_kind_nation.c wraps it). sub esp, 0x210; push esi, edi: esp sp - 0x218. */
uint32_t n_008c7560(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t club, uint32_t ignore)
{
    if (!club) return 0;                                          /* 0x8c7570 */
    uint32_t nat = NR32(club + 0x53);
    if (!nat) return 0;                                           /* 0x8c7577 */
    if (!player) {                                                /* 0x8c7582: the assert, nothing done yet */
        const uint32_t a[3] = {player, club, ignore};
        return orig_call(o_008c7560, sp, ra, ecx, 3, a);
    }
    if (NR8(nat + 0x76) != 0xe) return 0;                         /* 0x8c75ed */
    if (c_0053d740(sp - 0x224u, 0x8c75fbu, 0, player, 0)) return 0;   /* 0x8c75f3: two pushes */
    if (ignore) return 1;                                         /* 0x8c7602 */
    uint32_t con = c_004cf5a0(sp - 0x220u, 0x8c7629u, NR32(CONTRACT_MANAGER), player);   /* 0x8c761d */
    if (!con || (NR8(con + 0x35) & 0x3f) != 2) return 1;          /* 0x8c7629..0x8c7636 */
    int32_t id = (int32_t)NR32(player);
    if (id >= (int32_t)NR32(STAFF_COUNT)) return 1;               /* 0x8c7638..0x8c7642 */
    if (!(NR8(NR32(ecx + 0x86e) + (uint32_t)id * 8u) & 0x20)) return 1;   /* 0x8c7644..0x8c764e */
    /* 0x8c7650: bsearch (&key, [this + 0x93a], [this + 0x93e], 0xe, 0x8e55c0), the key [esp + 8] = sp - 0x210. */
    NW32(sp - 0x210u, (uint32_t)id);
    const uint32_t a[5] = {sp - 0x210u, NR32(ecx + 0x93a), NR32(ecx + 0x93e), 0xe, 0x8e55c0u};
    if (nx_call(f_00946464, sp - 0x230u, 0x8c7673u, 0, 5, a)) return 0;   /* 0x8c7676 */
    return 1;
}

/* ---- injury.cpp ---- */

/* 0x62ed70 Injury::get_player_injury, thiscall (player), ret 4. sub esp, 0x200; push esi, edi: esp sp - 0x208. */
uint32_t n_0062ed70(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player)
{
    if (!player) {                                                /* 0x62ed83 */
        const uint32_t a[1] = {player};
        return orig_call(o_0062ed70, sp, ra, ecx, 1, a);
    }
    if ((int32_t)NR32(player) >= (int32_t)NR32(STAFF_COUNT)) return 0;   /* 0x62edee..0x62edf7 */
    const uint32_t a[1] = {player};
    nx_call(f_0062c680, sp - 0x210u, 0x62ee01u, ecx, 1, a);       /* 0x62edf9: the injury update of the player */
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

/* 0x417c10 Date::operator=, thiscall (result, src), ret 8: copies src into this, then this into result. */
uint32_t n_00417c10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t result, uint32_t src)
{
    (void)sp, (void)ra;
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
 * edi: esp sp - 0x18; the locals at sp - 0x10 and sp - 8. */
uint32_t n_0054c8e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t out, uint32_t days)
{
    if (!(NR8(SUB_GUARD) & 1)) {                                  /* 0x54c8fc: the first call sets up the static */
        const uint32_t a[2] = {out, days};
        return orig_call(o_0054c8e0, sp, ra, ecx, 2, a);
    }
    int16_t n = (int16_t)days;
    if (n < 0) {                                                  /* 0x54c935 */
        c_00417c10(sp - 0x24u, 0x54c945u, SUB_DATE, sp - 0x10u, ecx);
        uint32_t r = c_0054c5b0(sp - 0x24u, 0x54c957u, SUB_DATE, sp - 0x10u, 0u - days);
        c_00417c10(sp - 0x24u, 0x54c967u, SUB_DATE, sp - 8u, r);
    } else {
        uint16_t year = NR16(ecx + 2);                            /* 0x54c986 bp */
        int16_t day = (int16_t)(NR16(ecx) - (uint16_t)n);         /* 0x54c991..0x54c994 di */
        for (;;) {
            uint16_t prev = (uint16_t)(year - 1);                 /* 0x54c99e si */
            if (day >= 0) break;                                  /* 0x54c9eb / 0x54c9fa */
            day = (int16_t)(day + (leap_year(prev) ? 0x16e : 0x16d));
            year = prev;
        }
        NW16(SUB_DATE + 2, year);                                 /* 0x54ca09..0x54ca6a */
        NW16(SUB_DATE, (uint16_t)day);
        NW32(SUB_DATE + 4, (uint32_t)leap_year(year));
    }
    NW32(out, NR32(SUB_DATE));                                    /* 0x54c967..0x54c97b, 0x54ca74..0x54ca88 */
    NW32(out + 4, NR32(SUB_DATE + 4));
    return out;
}

/* 0x54c5b0 Date::add_days, thiscall (out, s16 days), ret 8, by the static date 0xae2420. sub esp, 0x10; push ebx,
 * esi, edi: esp sp - 0x1c; the locals at sp - 0x10 and sp - 8. */
uint32_t n_0054c5b0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t out, uint32_t days)
{
    if (!(NR8(ADD_GUARD) & 1)) {                                  /* 0x54c5c2 */
        const uint32_t a[2] = {out, days};
        return orig_call(o_0054c5b0, sp, ra, ecx, 2, a);
    }
    int16_t n = (int16_t)days;
    if (n < 0) {                                                  /* 0x54c606 */
        c_00417c10(sp - 0x28u, 0x54c616u, ADD_DATE, sp - 0x10u, ecx);
        uint32_t r = c_0054c8e0(sp - 0x28u, 0x54c628u, ADD_DATE, sp - 0x10u, 0u - days);
        c_00417c10(sp - 0x28u, 0x54c638u, ADD_DATE, sp - 8u, r);
    } else {
        uint16_t year = NR16(ecx + 2);                            /* 0x54c657 bp */
        int16_t day = (int16_t)(NR16(ecx) + (uint16_t)n);         /* 0x54c662..0x54c665 di */
        for (;;) {
            if (leap_year(year)) {                                /* 0x54c66f..0x54c6b1 */
                if (day <= 0x16d) break;
                day = (int16_t)(day - 0x16e);
            } else {
                if (day <= 0x16c) break;                          /* 0x54c6c3 */
                day = (int16_t)(day - 0x16d);
            }
            year++;
        }
        NW16(ADD_DATE + 2, year);                                 /* 0x54c6d3..0x54c72e */
        NW16(ADD_DATE, (uint16_t)day);
        NW32(ADD_DATE + 4, (uint32_t)leap_year(year));
    }
    NW32(out, NR32(ADD_DATE));                                    /* 0x54c638..0x54c64c, 0x54c738..0x54c74c */
    NW32(out + 4, NR32(ADD_DATE + 4));
    return out;
}

/* ---- human_manager.cpp ---- */

/* 0x600e90 human_manager_get_stand_in_manager, cdecl (club): the assistant [club + 0xd3], else of the five coaches
 * at [club + 0x19f] the one with the highest current reputation (word + 0xa of [staff + 0x69]; the first of equals). */
uint32_t n_00600e90(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    (void)sp, (void)ra, (void)ecx;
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
 * (0x5409b0 at 0x600be6) gives 0; every other case runs the recompiled body before anything is written. */
uint32_t n_00600a50(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club, uint32_t ignore, uint32_t quick,
                    uint32_t manager, uint32_t any)
{
    (void)ecx;
    win_work_tick();
    if (club) {
        uint32_t mgr = NR32(club + 0xcf), esi = manager ? manager : mgr;
        int human = mgr && esi == mgr && (int32_t)NR32(esi) >= (int32_t)(NR32(STAFF_COUNT) - 0x10u);
        if (!human && (int32_t)NR32(club) < (int32_t)(NR32(CLUB_COUNT) - NR32(NATION_COUNT))) return 0;
    }
    const uint32_t a[5] = {club, ignore, quick, manager, any};
    return orig_call(o_00600a50, sp, ra, 0, 5, a);
}
