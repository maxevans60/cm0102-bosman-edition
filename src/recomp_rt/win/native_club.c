/* Native shortlist_manager.cpp, the club part (slice N-club, docs/research/2026-12-06-native-club.md): the functions
 * that the club loop of the day loop (0x5cdc97..0x5cdd83) reaches through update_club_shortlist 0x83a730.
 *
 * The records. A club shortlist entry is 9 bytes at [mgr + 0xdc] + club id * 9: +0 the slots (40 slots of 0x25
 * bytes), +4 a state byte (1: the club shares out its budget, 2: it bids), +8 a byte. A slot: +0 the type (0xb a
 * player, 6..10 staff jobs), +3 a fee, +7 the money given to the slot, +0xb its weight, +0xf the target staff id,
 * +0x13 a second staff id, +0x17 the bid marker, +0x1b a Date, +0x24 flags (bit 0, bits 1..4 the priority).
 * Staff records: [0xae23bc] + id * 0x6e (+0x39 the club, +0x52 the value). Clubs: [0xae23b4] + id * 0x245.
 *
 * Reads and writes of g_mem, per function (callees not counted):
 * 0x844540 count_slots_with_bids: reads [mgr + 0xdc], the entry and its slots, [club + 0xcf] + 0x3e (a Date),
 *   [0xae23bc], [0xde1f54]; writes slot +0xf and +0x17 (-1 for a stale bid), the Date that sub_days writes at
 *   esp0 - 8 (through 0x54c8e0).
 * 0x849ce0 find_club_shortlist_entry: reads [mgr + 0xdc], the entry and its slots. No writes.
 * 0x844660 release_club_slot_targets: reads the slots, [0xae2364], [0xae23bc], [0xae1050], [0xae23b4], the contract
 *   +4 and +0x35, staff +0x39; writes slot +0xf (-1 for an id past the staff count) and [0xae1080].
 * 0x843e10 update_staff_status: reads [mgr], [mgr + 4], [mgr + 0x10], [mgr + 0x14], [mgr + 0xdc], the slots, staff
 *   +0x39, [0xae2d0c], [0xae1050], [0xae23b4], the jump table 0x844264; writes fs:[0] (g_mem 0, put back), its SEH
 *   frame and the LLIST at esp0 - 0x1c (the callees 0x68d020, 0x842180, 0x68d1b0, 0x68d040 use it), the bsearch key
 *   at esp0 - 0x64, the pair arrays [mgr] and [mgr + 4] and their counts +0x10 and +0x14, the byte [0xae2d0c] +
 *   id * 0x4f + 0xb, slot +7, +0xb, +0xf, +0x13, +0x17, +0x24, the Dates at esp0 - 0x5c, - 0x4c, - 0x3c, - 0x2c
 *   (through 0x54c5b0 and 0x54c8e0), contract +0x4f, entry +8.
 * 0x83b6e0 allocate_transfer_budget: reads [mgr + 0xdc], the entry and slots, club +0x64, [0xae23bc], [0xae1050],
 *   [0xae23b4], [0xae2a38], [0xde1f54], the constants 0x969540, 0x968968, 0x96f878, 0x968e58, the jump tables
 *   0x83bcd0 and 0x83bce0, contract +4, +0x25, +0x27, +0x4f; writes slot +7, +0xb, +0x24, [0xae1080], the Date at
 *   esp0 - 0x14 (through 0x54c8e0).
 * 0x83cb40 assess_club_squad: reads [0xdd6ec8], [0xdd6ecc], the entry and slots, the club (+0x53, +0x57, +0x64, +0x80,
 *   +0xcf, +0xd3, +0x19f, +0x1b3, +0x1cf, +0x1db), [0xadadfc], [0x9cf6f8], [0xae2d14], [0xae23d0], [0xae2364],
 *   [0xae23bc], [0xae1050], [0xb63c98], [0xb63d28], [0xb7434c], [0xb67a44], [0xde1f54], the pair array [mgr],
 *   staff +0x18, +0x39, +0x3d, +0x3e, +0x42, +0x52, +0x5a, +0x5b, +0x61 (and its +5, +7, +0xb, +0xd, +0xf, +0x44),
 *   contract +0xc, +0x2d, +0x2f, +0x35, +0x45, +0x49, the constants 0x968e18, 0x969040, 0x96d708, 0x96f890,
 *   0x968a98, 0x9689e0, 0x96afc8, 0x9688a8, 0x968960 (float), 0x968f18 (float), 0x96f888, 0x968928, 0x967890,
 *   0x96f880, 0x968968, 0x96d640, 0x9689b0, the jump tables 0x83f330..0x83f39c; writes entry +4, +7, +8, the slots
 *   (+0x3, +7, +0xb, +0xf, +0x13, +0x1b, +0x23, +0x24), contract +0x3d, +0x3e, +0x3f, +0x4e, +0x4f, and in its frame
 *   at esp0 - 0x8b4 + n: the lists 0x80, 0x274, 0x468 (positions), 0x2d8, 0x4cc, 0x594, 0x65c, 0x724, 0xe4, the
 *   counts 0x14, 0x40, 0x58, 0x6c, the flag 0x78, the score 0x38, the bsearch key 0x24, the list that 0x541f90 fills
 *   at 0x7ec and the Dates that the callees write (0x1c, 0x24, 0x48, 0x50, 0x6c, 0x78), the callees read them.
 * 0x83a730 update_club_shortlist: reads [mgr + 0xdc], [club]. No writes of its own.
 *
 * The kept registers: before each call into a recompiled subtree, ebx, esi, edi and ebp are set as the original
 * has them (kept_set), because callees push them and code below reads stack bytes it did not write. */
#include "native.h"

#pragma STDC FP_CONTRACT OFF

#define STAFF_TAB 0xae23bcu
#define CLUB_TAB 0xae23b4u
#define CONTRACTS 0xae1050u
#define CONTRACT_LAST 0xae1080u     /* the last contract that get_contract gave (the callers store it) */
#define TRANSFERS 0xde1f54u
#define GAME_DATE 0xae2c90u

static inline uint32_t staff_at(uint32_t id) { return NR32(STAFF_TAB) + id * 0x6eu; }
static inline uint32_t club_at(uint32_t id) { return NR32(CLUB_TAB) + id * 0x245u; }
static inline uint32_t entry_of(uint32_t mgr, uint32_t club) { return NR32(mgr + 0xdcu) + NR32(club) * 9u; }
static inline uint32_t ia(int32_t v) { return (uint32_t)v; }

/* The kept registers as the original has them at a call. A recompiled callee pushes them in its prologue, and
 * code below it reads such stack bytes before it writes them (the reads below the entry esp of the S3 study,
 * under 0x840d80): the bytes must be the original's. Each native function puts the caller's values back at its
 * return (RESTORE), as the original's pops do. */
typedef struct { uint32_t ebx, esi, edi, ebp; } Kept;
static inline Kept kept_now(void) { Kept k = {cpu.ebx, cpu.esi, cpu.edi, cpu.ebp}; return k; }
static inline void kept_set(uint32_t b, uint32_t s, uint32_t d, uint32_t p)
{
    cpu.ebx = b;
    cpu.esi = s;
    cpu.edi = d;
    cpu.ebp = p;
}
static inline void kept_back(Kept k) { kept_set(k.ebx, k.esi, k.edi, k.ebp); }

/* Outside the set (recompiled). */
void f_0068d020(void);   /* LLIST constructor, thiscall () */
void f_0068d040(void);   /* LLIST destructor, thiscall () */
void f_0068d1b0(void);   /* LLIST next, thiscall () */
void f_00842180(void);   /* Shortlist_Manager list of clubs for a person, thiscall (5 words), ret 0x14 */
void f_00946464(void);   /* bsearch, cdecl (key, base, n, size, compare) */
void f_00945333(void);   /* qsort, cdecl (base, n, size, compare) */
void f_00598800(void);   /* Finance, the transfer budget, thiscall (5 words), ret 0x14 */
void f_008c61e0(void);   /* TRANSFER_MANAGER, the offer of a bid marker, thiscall (1 word) */
void f_0085fa00(void);   /* Contract, days to its end date, thiscall () */
void f_0054cdb0(void);   /* Date::days_since, thiscall (Date by value, 2 words), ret 8 */
void f_00540a50(void);   /* cdecl (club, out, 1) */
void f_007bca90(void);   /* cdecl (club, out, 0) */
void f_0083bf40(void);   /* Shortlist_Manager, thiscall (club), ret 4 */
void f_0083c090(void);   /* Shortlist_Manager, thiscall (entry), ret 4 */
void f_00549ef0(void);   /* Date constructor, thiscall (day, year), ret 8 */
void f_00541f90(void);   /* the squad list of a club, cdecl (club, out, 0) */
void f_004cc0b0(void);   /* CONTRACT_MANAGER, thiscall (staff, club), ret 8 */
void f_004cc0f0(void);   /* CONTRACT_MANAGER, thiscall (staff, club), ret 8 */
void f_004cf6d0(void);   /* CONTRACT_MANAGER, thiscall (staff), ret 4 */
void f_004cb250(void);   /* CONTRACT_MANAGER, thiscall (staff, club, contract), ret 0xc */
void f_004cc9e0(void);   /* CONTRACT_MANAGER, thiscall (staff id, club id), ret 8 */
void f_0062ece0(void);   /* Injury, thiscall (staff), ret 4 */
void f_0062c3d0(void);   /* thiscall (staff id), ret 4 */
void f_007a7ed0(void);   /* thiscall (staff, 1), ret 8 */
void f_006e2000(void);   /* match_man, the picks for the slot positions, cdecl (15 words) */
void f_008c1870(void);   /* TRANSFER_MANAGER, thiscall (staff), ret 4 */
void f_008c16b0(void);   /* TRANSFER_MANAGER, list for transfer, thiscall (staff, 0, -1), ret 0xc */
void f_0053c590(void);   /* cdecl (club, 0, 0) */
void f_00842320(void);   /* Shortlist_Manager, thiscall (staff, flag), ret 8 */
void f_00690890(void);   /* MANAGER_MANAGER, thiscall (staff, club), ret 8 */

NATIVE_IMPL(00849ce0);
NATIVE_IMPL(00844540);
NATIVE_IMPL(00844660);
NATIVE_IMPL(00843e10);
NATIVE_IMPL(0083b6e0);
NATIVE_IMPL(0083a730);
NATIVE_IMPL(0083cb40);

/* ---- 0x849ce0 Shortlist_Manager::find_club_shortlist_entry, thiscall (club, staff, want_non_player,
 * match_secondary), ret 0x10. The slot of the club whose target +0xf (or, with match_secondary, +0x13) is the
 * person; want_non_player picks a slot of another type than 0xb, else a player slot (0x849d07..0x849d35). The
 * slot's address, or 0. */
uint32_t n_00849ce0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)sp;
    (void)ra;
    uint32_t slots = NR32(entry_of(ecx, a1));             /* 0x849ce4..0x849cff */
    uint32_t id = NR32(a2);                                 /* 0x849d05 */
    for (int cl = 0; cl < 0x28; cl++) {                     /* 0x849d07..0x849d35 */
        uint32_t s = slots + (uint32_t)cl * 0x25u;
        if (NR32(s + 0xf) != id && (!a4 || NR32(s + 0x13) != id)) continue;
        int player = NR8(s) == 0xb;                         /* 0x849d20..0x849d2e */
        if (a3 ? !player : player) return s;                /* 0x849d40..0x849d4f */
    }
    return 0;                                               /* 0x849d3a */
}

/* ---- 0x844540 Shortlist_Manager::count_slots_with_bids, thiscall (club, position byte or 0xff), ret 8. Counts
 * the slots with a target +0xf and a bid marker +0x17 (of the position, 0xff any). A club in state 2 that a human
 * does not run drops a marker older than 20 days with no offer for the target (0x844591..0x844633). */
static uint32_t body_00844540(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2);

uint32_t n_00844540(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    Kept k = kept_now();
    uint32_t r = body_00844540(sp, ra, ecx, a1, a2);
    kept_back(k);
    return r;
}

static uint32_t body_00844540(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    (void)ra;
    const uint32_t E = sp - 0x24u;                          /* esp after the pushes, 0x84454c */
    uint32_t entry = entry_of(ecx, a1);                     /* 0x84454a..0x844563 */
    uint8_t pos = (uint8_t)a2, count = 0;
    for (uint32_t off = 0; off < 0x28u * 0x25u; off += 0x25u) {
        uint32_t s = NR32(entry) + off;                     /* 0x844567..0x84456c */
        if ((int32_t)NR32(s + 0xf) <= -1 || (int32_t)NR32(s + 0x17) <= -1) continue;
        if (pos != 0xff && NR8(s) != pos) continue;         /* 0x844580..0x84458b */
        if (NR8(entry + 4) != 2) { count++; continue; }     /* 0x844591 */
        /* 0x84459b: human_manager_is_human_club(club, 1, 1, 0, 0) */
        if (!c_00600a50(E - 0x18u, 0x8445a9u, ecx, a1, 1, 1, 0, 0)) { count++; continue; }
        /* 0x8445b4: Date::sub_days(game date, out esp0 - 8, 20) */
        uint32_t out = c_0054c8e0(E - 0xcu, 0x8445c5u, GAME_DATE, E + 0x1cu, 0x14);
        uint32_t lo = NR32(out);
        uint32_t d = NR32(a1 + 0xcf) + 0x3eu;               /* 0x8445ce..0x8445d4 */
        uint16_t y = (uint16_t)(lo >> 16), dy = NR16(d + 2);
        int older;
        if (y > dy) older = 1;                              /* 0x8445e4..0x8445f0 */
        else if (y < dy) older = 0;
        else older = (int16_t)lo > (int16_t)NR16(d);
        if (!older) { count++; continue; }
        /* 0x8445f9: TRANSFER_MANAGER::get_offers_for_player(staff, 0, 0) */
        uint32_t st = staff_at(NR32(s + 0xf));
        if (c_008c5cf0(E - 0x10u, 0x844620u, NR32(TRANSFERS), st, 0, 0)) { count++; continue; }
        NW32(NR32(entry) + off + 0xf, 0xffffffffu);         /* 0x844624..0x84462f */
        NW32(NR32(entry) + off + 0x17, 0xffffffffu);
    }
    return count;                                           /* 0x84464b: eax was 0 from the loop count */
}

/* ---- 0x844660 shortlist_manager_release_club_slot_targets, (club, entry), ret 8, with ecx the Shortlist_Manager
 * (kept at 0x84466f for the call at 0x844716). A target past the staff count goes (0x84467d..0x844692). A target
 * whose contract is not with the club (or who is at no other club) and who is not at the club gets event 3 when the
 * slot has no bid marker (0x844698..0x844716). Gives 0 (the loop count). */
static uint32_t body_00844660(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2);

uint32_t n_00844660(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    Kept k = kept_now();
    uint32_t r = body_00844660(sp, ra, ecx, a1, a2);
    kept_back(k);
    return r;
}

static uint32_t body_00844660(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    (void)ra;
    const uint32_t E = sp - 0x18u;
    uint32_t club = a1, entry = a2, mgr = ecx;
    for (uint32_t off = 0; off < 0x28u * 0x25u; off += 0x25u) {
        uint32_t s = NR32(entry) + off;
        if ((int32_t)NR32(s + 0xf) > (int32_t)(NR32(0xae2364u) - 1u)) NW32(s + 0xf, 0xffffffffu);
        int32_t t = (int32_t)NR32(NR32(entry) + off + 0xf); /* 0x844698 */
        if (t <= -1) continue;
        uint32_t st = staff_at((uint32_t)t);
        uint32_t c = c_004cf5a0(E - 8u, 0x8446c0u, NR32(CONTRACTS), st);
        NW32(CONTRACT_LAST, c);                             /* 0x8446c2 */
        uint32_t at = 0;
        if (c && (NR8(c + 0x35) & 0x3f) != 5) at = club_at(NR32(c + 4));
        if (at == club || NR32(st + 0x39) == club) continue;  /* 0x8446ee..0x8446f5 */
        s = NR32(entry) + off;
        if (NR32(s + 0x17) != 0xffffffffu) continue;          /* 0x8446f7..0x844703 */
        /* 0x844705: push (eax & ~0xff) | (type != 0xb): eax was the slot's address */
        uint32_t k = (s & 0xffffff00u) | (NR8(s) != 0xb);
        c_00843e10(E - 0x14u, 0x84471bu, mgr, st, club, 3, k);
    }
    return 0;
}

/* ---- 0x843e10 Shortlist_Manager::update_staff_status, thiscall (staff, club, event 1..5, kind), ret 0x10, with
 * an SEH frame (0x962518) for the LLIST at esp0 - 0x1c. Event 4 for the person's own club (or no club) first runs
 * event 1 for every club of the list that 0x842180 gives (0x843e55..0x843eb4). Then, for a club: events other than
 * 4 and 5 for another club than the person's take the pair (person, club) out of the arrays [mgr] and [mgr + 4] by
 * bsearch, and lower the low nibble of the person's byte +0xb of [0xae2d0c] when both were there and a human does
 * not run the club (0x843eda..0x844037). Then each slot of the club of the kind (1: not players, 0: players,
 * else all) whose target is the person (event 4: also the second id) takes the event (the jump table 0x844264):
 * 1 clears and refills it, 2 and 5 mark it for 120 and 14 days, 3 and 4 clear it with a Date 120 days back. Gives
 * 1, or 0 when [mgr] or [mgr + 4] is not there; the upper bytes of eax are those of the LLIST destructor's eax. */
static uint32_t body_00843e10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);

uint32_t n_00843e10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    Kept k = kept_now();
    uint32_t r = body_00843e10(sp, ra, ecx, a1, a2, a3, a4);
    kept_back(k);
    return r;
}

static uint32_t body_00843e10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)ra;
    const uint32_t E = sp - 0x78u;                          /* esp after the pushes, 0x843e2e */
    const uint32_t list = sp - 0x1cu;                       /* [esp + 0x5c] */
    uint32_t mgr = ecx, staff = a1, club = a2;
    uint8_t ev = (uint8_t)a3, kind = (uint8_t)a4;
    uint32_t fs0 = NR32(RT_FS_BASE);                        /* 0x843e10..0x843e1e: the SEH frame */
    NW32(sp - 4u, 0xffffffffu);
    NW32(sp - 8u, 0x962518u);
    NW32(sp - 0xcu, fs0);
    NW32(RT_FS_BASE, sp - 0xcu);
    cpu.ebx = mgr;                                          /* 0x843e2a; esi, edi, ebp are still the caller's */
    nx_call(f_0068d020, E - 4u, 0x843e37u, list, 0, NULL);
    kept_set(mgr, 0, club, staff);                          /* 0x843e37..0x843e42 */
    NW32(sp - 4u, 0);                                       /* 0x843e46: the try level */
    uint32_t r;
    if ((!club || club == NR32(staff + 0x39)) && ev == 4) {
        /* 0x843e60: 0x842180(staff, list, 0, 3, 0) */
        const uint32_t a[5] = {staff, list, 0, 3, 0};
        nx_call(f_00842180, E - 0x18u, 0x843e71u, mgr, 5, a);
        NW32(sp - 0x12u, NR32(sp - 0x1au));                 /* 0x843e71..0x843e75 */
        for (uint32_t x = nx_call(f_0068d1b0, E - 4u, 0x843e82u, list, 0, NULL); x;
             x = nx_call(f_0068d1b0, E - 4u, 0x843eb2u, list, 0, NULL))
            kept_set(mgr, 0, club, staff), c_00843e10(E - 0x14u, 0x843ea9u, mgr, staff, club_at(NR32(x + 4)), 1, 2);   /* 0x843e86..0x843ea4 */
    }
    int in_loop = 0;
    if (!club) goto done;                                   /* 0x843ebd */
    if (ev == 5 || (ev != 4 && club != NR32(staff + 0x39))) {
        /* 0x843eda: take the pair out of both arrays */
        if (!NR32(mgr) || !NR32(mgr + 4)) {
            NW32(sp - 4u, 0xffffffffu);
            r = nx_call(f_0068d040, E - 4u, 0x843ef1u, list, 0, NULL);
            r &= 0xffffff00u;
            goto out;
        }
        int missing = 0;
        NW32(E + 0x14u, NR32(staff));                       /* the key (person, club) for bsearch */
        NW32(E + 0x18u, NR32(club));
        for (int k = 0; k < 2; k++) {
            uint32_t base_at = mgr + (k ? 4u : 0u), n_at = mgr + (k ? 0x14u : 0x10u);
            const uint32_t a[5] = {E + 0x14u, NR32(base_at), NR32(n_at), 8, k ? 0x844740u : 0x757ea0u};
            uint32_t p = nx_call(f_00946464, E - 0x18u, k ? 0x843fa4u : 0x843f38u, 0, 5, a);
            if (!p) { missing = 1; continue; }
            int32_t i = (int32_t)((p - NR32(base_at)) >> 3);    /* 0x843f44..0x843f46 */
            while (i < (int32_t)(NR32(n_at) - 1u)) {            /* 0x843f49..0x843f66 */
                uint32_t b = NR32(base_at);
                i++;
                NW32(b + (uint32_t)i * 8u - 8u, NR32(b + (uint32_t)i * 8u));
                NW32(b + (uint32_t)i * 8u - 4u, NR32(b + (uint32_t)i * 8u + 4u));
            }
            uint32_t n = NR32(n_at);
            NW32(NR32(base_at) + n * 8u - 4u, 0);               /* 0x843f68..0x843f7e */
            NW32(NR32(base_at) + NR32(n_at) * 8u - 8u, 0);
            NW32(n_at, NR32(n_at) - 1u);
        }
        /* 0x843ffb: human_manager_is_human_club(club, 0, 1, 0, 0) */
        kept_set(mgr, 0, club, staff);
        if (!c_00600a50(E - 0x18u, 0x844006u, 0, club, 0, 1, 0, 0) && !missing) {
            uint32_t b = NR32(staff) * 0x4fu + NR32(0xae2d0cu) + 0xbu;    /* 0x844013..0x844037 */
            uint8_t v = NR8(b);
            NW8(b, (uint8_t)((((uint8_t)(v - 1u) ^ v) & 0xf) ^ v));
        }
    }
    /* 0x844039 */
    uint32_t entry = entry_of(mgr, club);
    kept_set(mgr, entry, club, staff);                      /* 0x844048 */
    uint32_t contract = c_004cf5f0(E - 0xcu, 0x844053u, NR32(CONTRACTS), staff, club);
    in_loop = 1;
    for (uint32_t off = 0; off < 0x28u * 0x25u; off += 0x25u) {
        uint32_t s = NR32(entry) + off;
        if (kind == 1) { if (NR8(s) == 0xb) continue; }     /* 0x844068..0x844084 */
        else if (kind == 0) { if (NR8(s) != 0xb) continue; }
        uint32_t id = NR32(staff);                          /* 0x84408a..0x8440ab */
        if (NR32(s + 0xf) != id && (ev != 4 || NR32(s + 0x13) != id)) continue;
        uint32_t ra2 = 0x84414cu, dst = 0;
        kept_set(mgr, entry, off, staff);
        switch ((int8_t)ev) {                               /* 0x8440b1..0x8440c3, the table 0x844264 */
        case 1:                                             /* 0x8440ca */
            NW32(s + 0xf, 0xffffffffu);
            NW32(NR32(entry) + off + 0x17, 0xffffffffu);
            if (NR32(NR32(entry) + off + 0x13) == NR32(staff)) NW32(NR32(entry) + off + 0x13, 0xffffffffu);
            s = NR32(entry) + off + 0x24u;
            NW8(s, NR8(s) & 0xfe);
            kept_set(mgr, entry, off, staff);               /* 0x844108: ebx, esi, edi, ebp */
            c_0083f3a0(E - 0x10u, 0x84410du, mgr, NR32(entry) + off, club, staff);
            break;
        case 2:                                             /* 0x844112: 120 days on */
        case 5: {                                           /* 0x84412a: 14 days on */
            uint32_t d = c_0054c5b0(E - 0xcu, ev == 2 ? 0x844123u : 0x84413bu, GAME_DATE,
                                    ev == 2 ? E + 0x1cu : E + 0x2cu, ev == 2 ? 0x78u : 0xeu);
            dst = ev == 2 ? E + 0x24u : E + 0x34u;
            c_00417c10(E - 0xcu, ra2, NR32(entry) + off + 0x1bu, dst, d);
            NW32(NR32(entry) + off + 0x13, NR32(staff));    /* 0x84414c..0x84416f */
            NW32(NR32(entry) + off + 0x17, 0xffffffffu);
            NW32(NR32(entry) + off + 0xb, 0);
            NW32(NR32(entry) + off + 7, 0);
            if (contract) {                                 /* 0x844175..0x84418a */
                uint8_t p = (uint8_t)(((NR8(NR32(entry) + off + 0x24) >> 1) & 0xf) << 4);
                NW8(contract + 0x4f, (uint8_t)((NR8(contract + 0x4f) & 0xf) | p));
            }
            NW8(entry + 8, 0x64);                           /* 0x84418d */
            break;
        }
        case 3: {                                           /* 0x844196 */
            NW32(s + 0xf, 0xffffffffu);
            NW32(NR32(entry) + off + 0x17, 0xffffffffu);
            uint32_t d = c_0054c8e0(E - 0xcu, 0x8441b3u, GAME_DATE, E + 0x3cu, 0x78);
            c_00417c10(E - 0xcu, 0x8441c4u, NR32(entry) + off + 0x1bu, E + 0x44u, d);
            uint32_t q = NR32(entry) + off + 0x13u;
            if (NR32(q) == NR32(staff)) NW32(q, 0xffffffffu);
            break;
        }
        case 4: {                                           /* 0x8441db */
            if (NR32(s + 0x13) == id) NW32(s + 0x13, 0xffffffffu);
            uint32_t q = NR32(entry) + off + 0xfu;
            if (NR32(q) != NR32(staff)) break;
            NW32(q, 0xffffffffu);
            NW32(NR32(entry) + off + 0x17, 0xffffffffu);
            uint32_t d = c_0054c8e0(E - 0xcu, 0x844219u, GAME_DATE, E + 0x4cu, 0x78);
            c_00417c10(E - 0xcu, 0x84422au, NR32(entry) + off + 0x1bu, E + 0x54u, d);
            break;
        }
        default:
            break;
        }
    }
done:
    NW32(sp - 4u, 0xffffffffu);                             /* 0x84423c */
    kept_set(mgr, in_loop ? entry : 0, in_loop ? 0x28u * 0x25u : club, staff);
    r = nx_call(f_0068d040, E - 4u, 0x84424du, list, 0, NULL);
    r = (r & 0xffffff00u) | 1u;
out:
    NW32(RT_FS_BASE, NR32(sp - 0xcu));                      /* 0x84424f..0x844257 */
    return r;
}

/* ---- 0x83b6e0 Shortlist_Manager::allocate_transfer_budget, thiscall (club), ret 4. For a club of the AI with a
 * finance record and its entry in state 1: sorts the slots (qsort, compare 0x83b690), takes the first slots up to
 * the fourth open player slot (at most 8), gives each open slot a share of the budget by its priority or job
 * (the jump tables 0x83bcd0 and 0x83bce0), then for each open slot (not type 7) scales its money and fills it
 * (fill_shortlist_slot), and last looks from that slot on for a player of the club to sell (0x83bb21..0x83bcc2). */
static inline int32_t max1(int32_t v) { return v >= 1 ? v : 1; }

static uint32_t body_0083b6e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1);

uint32_t n_0083b6e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    Kept k = kept_now();
    uint32_t r = body_0083b6e0(sp, ra, ecx, a1);
    kept_back(k);
    return r;
}

static uint32_t body_0083b6e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    (void)ra;
    const uint32_t E = sp - 0x3cu;                          /* esp after the pushes, 0x83b6ed */
    uint32_t mgr = ecx, club = a1, r;
    r = c_00600a50(E - 0x18u, 0x83b711u, 0, club, 0, 1, 0, 0);
    if (r) return r;
    r = c_0053b900(E - 8u, 0x83b722u, 0, club);
    if (r) return r;
    uint32_t fin = c_005a0590(E - 8u, 0x83b739u, NR32(0xae2a38u), club);
    if (!fin) return 0;
    const uint32_t fa[5] = {0, 0, 0, 1, 0};
    int32_t budget = (int32_t)nx_call(f_00598800, E - 0x18u, 0x83b74eu, fin, 5, fa);
    if (budget < 0) budget = 0;                             /* 0x83b750..0x83b75a */
    uint32_t entry = entry_of(mgr, club);
    uint8_t state = NR8(entry + 4);
    if (state != 1) return (NR32(club) & 0xffffff00u) | state;     /* 0x83b75e..0x83b775 */
    {
        const uint32_t a[4] = {NR32(entry), 0x28, 0x25, 0x83b690u};
        nx_call(f_00945333, E - 0x14u, 0x83b78cu, 0, 4, a);
    }
    /* 0x83b78c: the open slots, up to the fourth open player slot */
    uint32_t slots = NR32(entry);
    int8_t lim = 8, open_n = 0;
    uint8_t players = 0;
    int32_t sum_w = 0, sum_m = 0;
    for (int8_t cl = 0; cl < lim; cl++) {
        uint32_t s = slots + (uint32_t)(int32_t)cl * 0x25u;
        if (NR32(s + 0xf) != 0xffffffffu) continue;
        if (NR8(s) == 0xb && ++players == 4) lim = (int8_t)(cl + 1);
        sum_w += (int32_t)NR32(s + 0xb);
        open_n++;
    }
    if (lim <= 0) native_fatal(0x83b7e1u, "no open slots counted");    /* lim is 1..8 */
    /* 0x83b7e7: the share of each open slot */
    for (int32_t i = 0; i < lim; i++) {
        uint32_t s = NR32(entry) + (uint32_t)i * 0x25u;
        if (NR32(s + 0xf) != 0xffffffffu) continue;
        uint8_t ty = NR8(s);
        int32_t d;
        int club_dep;
        if (ty == 0xb) {
            uint32_t p = (NR8(s + 0x24) >> 1) & 0xf;
            if (p - 2u > 3u) continue;
            static const int32_t pd[4] = {2, 2, 4, 10};    /* the table 0x83bcd0: 0x83b833, 0x83b833, 0x83b842, 0x83b877 */
            d = pd[p - 2u];
            club_dep = 0;
        } else {
            if (NR32(s + 0x13) != 0xffffffffu) continue;
            uint32_t j = (uint32_t)((int32_t)(int8_t)ty - 6);
            if (j > 4u) continue;
            static const int32_t jd[5] = {10, 1000, 10, 20, 20};  /* the table 0x83bce0: 0x83b86d, 0x83b886,
                                                                     0x83b86d, 0x83b8a6, 0x83b8c0 */
            d = jd[j];
            club_dep = 1;
        }
        int32_t v = club_dep && NR8(club + 0x64) != 1 ? 0 : budget / ((int32_t)open_n * d);
        NW32(s + 7, ia(v));                                 /* 0x83b8dc */
        sum_m += v;
    }
    budget -= sum_m;                                        /* 0x83b903 */
    /* 0x83b911: scale and fill each open slot */
    int8_t picked = 0;
    for (int32_t i = 0; i < lim; i++) {
        uint32_t off = (uint32_t)i * 0x25u, s = NR32(entry) + off;
        uint8_t ty = NR8(s);
        if (ty != 0xb && (int32_t)NR32(s + 0x13) > -1) continue;
        int32_t t = (int32_t)NR32(s + 0xf);
        if (t > -1 || ty == 7) continue;
        int32_t mk = (int32_t)NR32(s + 0x17);
        if (mk > -1) {                                      /* 0x83b94a: a bid marker */
            if (t == -1) { NW32(s + 0x17, 0xffffffffu); continue; }
            if (ty == 0xb) {                                /* 0x83b96a */
                const uint32_t a[1] = {ia(mk)};
                uint32_t p = nx_call(f_008c61e0, E - 8u, 0x83b976u, NR32(TRANSFERS), 1, a);
                uint32_t o = NR32(p);
                if (o) budget -= (int32_t)NR32(o + 0x1b);
            } else
                budget -= (int32_t)NR32(staff_at((uint32_t)t) + 0x52u);   /* 0x83b98c */
            continue;
        }
        if (NR8(club + 0x64) != 1 && ty != 0xb)
            NW32(s + 7, 0);                                 /* 0x83b9b6 */
        else {                                              /* 0x83b9c4 */
            int32_t dv = sum_m < 1000 ? 1000 : sum_m;
            int32_t m = (int32_t)NR32(s + 7);
            double v = (double)m;
            v = v / (double)dv;
            v = v * (double)budget;
            v = v * NRF64(0x969540u);
            NW32(s + 7, ia(m - (int32_t)n_ftol(v)));
        }
        s = NR32(entry) + off;                              /* 0x83ba0b */
        uint8_t pr = NR8(s + 0x24) & 0x1e;
        int add = 1;
        double v;
        if (pr <= 6) {
            if (picked >= 3) add = 0;                       /* 0x83ba1e */
            else {
                picked++;
                v = (double)budget;
                v = v / (double)max1(sum_w);
                v = v * (double)max1((int32_t)NR32(s + 0xb));
            }
        } else {                                            /* 0x83ba61 */
            v = (double)budget;
            v = v / (double)max1(sum_w);
            v = v * (double)max1((int32_t)NR32(s + 0xb));
            v = v * NRF64(0x968968u);
        }
        if (add) NW32(s + 7, NR32(s + 7) + n_ftol(v));      /* 0x83ba8e..0x83ba93 */
        s = NR32(entry) + off + 0x24u;                      /* 0x83ba96 */
        NW8(s, NR8(s) & 0xfe);
        kept_set(entry, NR32(entry), off, (uint32_t)budget);   /* 0x83bab7: ebx, esi, edi, ebp */
        c_0083f3a0(E - 0x10u, 0x83babcu, mgr, NR32(entry) + off, club, 0);
        s = NR32(entry) + off;
        t = (int32_t)NR32(s + 0xf);
        if (t > -1 && !(NR8(s + 0x24) & 1)) {               /* 0x83bac5..0x83baf0 */
            double w = (double)(int32_t)NR32(staff_at((uint32_t)t) + 0x52u);
            w = w * NRF64(0x96f878u);
            budget += (int32_t)n_ftol(w);
        }
        sum_w -= (int32_t)NR32(s + 0xb);                    /* 0x83baf4..0x83bafd */
    }
    /* 0x83bb13: from slot lim on, a player of the club to sell for the money left. eax at each exit is the value
     * that the original has there. */
    r = (uint32_t)(uint8_t)lim;
    for (int8_t bl = lim; bl < 0x28; bl++) {
        if (budget <= 0) return r;                          /* 0x83bb21 */
        uint32_t s = NR32(entry) + (uint32_t)(int32_t)bl * 0x25u;
        uint8_t ty = NR8(s);
        if (ty != 0xb) { r = (entry & 0xffffff00u) | ty; continue; }
        int32_t t = (int32_t)NR32(s + 0xf);
        r = ia(t);
        if (t <= -1 || NR32(s + 0x17) != 0xffffffffu) continue;
        uint32_t st = staff_at((uint32_t)t);
        r = NR32(st + 0x39);
        if (r != club) continue;
        uint32_t c = c_004cf5a0(E - 8u, 0x83bb89u, NR32(CONTRACTS), st);
        NW32(CONTRACT_LAST, c);
        r = c ? club_at(NR32(c + 4)) : 0;
        if (r == club) continue;
        r = c_00544590(E - 0xcu, 0x83bbbeu, 0, st, 0);
        if (r) continue;
        uint32_t cc = c_004cf5f0(E - 0xcu, 0x83bbdau, NR32(CONTRACTS), st, club);
        uint32_t want = cc ? (uint32_t)(int32_t)(int8_t)(NR8(cc + 0x4f) >> 4) : 4u;
        cpu.eax = want;                                     /* eax at the call; a recompiled callee sets its own */
        double x = c_00846920(E - 0x1cu, 0x83bc06u, mgr, st, club, 1, 0, want, 0);
        fcompare(x, NRF64(0x968e58u));                      /* 0x83bc06..0x83bc11 */
        if (x < NRF64(0x968e58u) || x != x) {           /* C0: below, or unordered */
            r = (cpu.eax & 0xffff0000u) | fstatus();
            continue;
        }
        int sell = 0;
        if (cc) {
            int32_t lim2 = 20 - (int32_t)c_0090cfc0(E - 8u, 0x83bc22u, 0, 10);
            int32_t days = (int32_t)(int16_t)nx_call(f_0085fa00, E - 4u, 0x83bc33u, cc, 0, NULL);
            if (days < lim2) sell = 1;
        }
        if (!sell) {
            r = c_008c5cf0(E - 0x10u, 0x83bc4eu, NR32(TRANSFERS), st, 0, 0);
            if (r) sell = 1;
            else if (!cc) continue;
            else {
                uint32_t n = c_0090cfc0(E - 8u, 0x83bc5du, 0, 0x64) + 0x1eu;
                uint32_t out = c_0054c8e0(E - 0xcu, 0x83bc73u, GAME_DATE, E + 0x28u, n);
                uint32_t lo = NR32(out);
                uint16_t y = (uint16_t)(lo >> 16), cy = NR16(cc + 0x27);
                r = (out & 0xffff0000u) | cy;
                if (y > cy) sell = 1;
                else if (y < cy) continue;
                else {
                    r = 0;
                    if ((int16_t)lo > (int16_t)NR16(cc + 0x25)) sell = 1;
                    else continue;
                }
            }
        }
        /* 0x83bca9: the slot takes its fee as weight and the money left */
        uint32_t off = (uint32_t)(int32_t)bl * 0x25u;
        s = NR32(entry) + off;
        NW32(s + 0xb, NR32(s + 3));
        NW32(NR32(entry) + off + 7, ia(budget));
        return off;                                         /* eax: the slot offset (0x83bcb3) */
    }
    return r;
}

/* ---- 0x83cb40 Shortlist_Manager::assess_club_squad, thiscall (entry, club, daily, reset), ret 0x10. ---- */
#define L8(o) NR8(E + (o))
#define L16(o) NR16(E + (o))
#define L32(o) NR32(E + (o))
#define SL8(o, v) NW8(E + (o), (v))
#define SL32(o, v) NW32(E + (o), (v))

/* Takes the staff pointer p out of the list at E + 0x2d8 (n entries, n in *bl), as at 0x83d544..0x83d576: the
 * last entry moves to its place and the last place becomes 0; the entry that moved is not looked at again. */
static void drop_from_list(uint32_t E, int8_t *bl, uint32_t p, int store_v14)
{
    for (int8_t dl = 0; dl < *bl; dl++) {
        uint32_t at = E + 0x2d8u + 4u * (uint32_t)(int32_t)dl;
        if (NR32(at) != p) continue;
        uint32_t last = E + 0x2d4u + 4u * (uint32_t)(int32_t)*bl;
        uint32_t v = NR32(last);
        (*bl)--;
        NW32(at, v);
        if (store_v14) NW8(E + 0x14u, (uint8_t)*bl);
        NW32(last, 0);
    }
}

/* 0x6e2000 for one of the three slot kinds (0x83d484, 0x83d5a0, 0x83d76e): the squad list E + 0x2d8, its count
 * (the dword at E + 0x14), the positions (words at E + pos), their count (the dword at E + n), the result list
 * E + res, the flags, the club, and the stand-in manager (a human club) or the club's +0xcf. Gives the count byte
 * at E + n after the call. */
static void call_6e2000(uint32_t E, uint32_t club, uint32_t pos, uint32_t n, uint32_t res, uint32_t flags,
                        uint32_t who, uint32_t ra)
{
    const uint32_t a[15] = {E + 0x2d8u, NR32(E + 0x14u), E + pos, NR32(E + n), 0, E + res, flags, club, 0, who, 1, 0,
                            0, 0, 0};
    nx_call(f_006e2000, E - 0x40u, ra, 0, 15, a);
}

static uint32_t body_0083cb40(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);

uint32_t n_0083cb40(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    Kept k = kept_now();
    uint32_t r = body_0083cb40(sp, ra, ecx, a1, a2, a3, a4);
    kept_back(k);
    return r;
}

static uint32_t body_0083cb40(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)ra;
    const uint32_t E = sp - 0x8b4u;                         /* esp after the pushes, 0x83cb4f */
    const uint32_t mgr = ecx, entry = a1, club = a2;
    uint8_t reset = (uint8_t)a4, daily = (uint8_t)a3;
    uint32_t r;                                             /* eax where the original returns */
    int32_t v18 = 0, v2c = 0, v30 = 0, v3c, v44, v60 = 0, v64, v68, v74;
    SL32(0x78, 0);                                          /* 0x83cb74; Dates land on it later (0x83e5c8) */
    int8_t bl;
    uint8_t v13;
    /* 0x83cb57: Date::days_since(game date, [0xdd6ec8], [0xdd6ecc]) */
    v68 = (int32_t)nx_call(f_0054cdb0, E - 0xcu, 0x83cb80u, GAME_DATE, 2, (const uint32_t[]){NR32(0xdd6ec8u), NR32(0xdd6eccu)});
    r = c_00600a50(E - 0x18u, 0x83cb96u, 0, club, 0, 1, 0, 0);
    v44 = r ? 0x800 : 0x1802;                               /* 0x83cba0..0x83cbb0 */
    if (NR8(NR32(entry) + 0x23) == 0xff) reset = 1;         /* 0x83cbb4..0x83cbbb */
    NW8(entry + 8, 0);
    r = c_0053b900(E - 8u, 0x83cbcdu, 0, club);
    if (r) goto quit;
    if (!NR32(club + 0x53)) goto quit;                      /* r = 0 */
    r = c_00600a50(E - 0x18u, 0x83cbe4u, 0, club, 0, 1, 0, 0);
    if (r) {
        r = (r & 0xffffff00u) | daily;
        if (daily) goto quit;
    }
    if (NR8(club + 0x64) == 3) goto quit;
    {
        const uint32_t a[3] = {club, E + 0x3cu, 1};
        r = nx_call(f_00540a50, E - 0x10u, 0x83cc09u, 0, 3, a);
    }
    if (r) {
        v3c = (int32_t)L32(0x3c);
        if (!v3c) goto quit;
    } else
        v3c = 0;                                            /* 0x83cc27 */
    /* 0x83cc2b */
    r = c_00844540(E - 0xcu, 0x83cc35u, mgr, club, 0xffffffffu);
    {
        uint8_t st = NR8(entry + 4);
        if ((uint8_t)r) {
            if (st == 2) return (r & 0xffffff00u) | st;     /* 0x83ccc8: leaves the entry as it is */
            goto go;
        }
        if (st == 2) {
            uint32_t h = c_00600a50(E - 0x18u, 0x83cc50u, 0, club, 1, 1, 0, 0);
            NW8(entry + 4, 1);
            reset = 1;
            v60 = h ? 0 : 1;
        }
    }
    {
        uint32_t nat = NR32(club + 0x53);                   /* 0x83cc68 */
        uint32_t div = NR32(club + 0x57);
        if (NR8(nat + 0x11c) && div && NR32(NR32(0xadadfcu) + NR32(div) * 4u)) goto go;
        int16_t rep = (int16_t)NR16(club + 0x80);
        if (rep >= 0xfa0) goto go;
        int32_t x = (int32_t)c_0090cfc0(E - 8u, 0x83cca4u, 0, (uint32_t)((int32_t)rep + 0x3e8));
        r = c_0090cfc0(E - 0xcu, 0x83ccb0u, 0, 0x1388);
        if (x >= (int32_t)r) goto go;
        NW8(entry + 4, 0);                                  /* 0x83ccb7 */
        return r;
    }
quit:
    NW8(entry + 4, 0);                                      /* 0x83cc16 */
    return r;
go:
    /* 0x83ccd0 */
    NW8(entry + 4, 1);
    memset(g_mem + E + 0x80u, 0, 0x64);
    memset(g_mem + E + 0x468u, 0, 0x64);
    memset(g_mem + E + 0x274u, 0, 0x64);
    memset(g_mem + E + 0x4ccu, 0, 0xc8);
    memset(g_mem + E + 0x594u, 0, 0xc8);
    memset(g_mem + E + 0x65cu, 0, 0xc8);
    memset(g_mem + E + 0x2d8u, 0, 0x190);
    memset(g_mem + E + 0x724u, 0, 0xc8);
    {
        int32_t t = (int32_t)NR32(club + 0x1db);            /* 0x83cd46 */
        int set = 0;
        if (t > -1 && (t != (int32_t)NR32(0x9cf6f8u) || (int16_t)NR16(club + 0x80) < 0x1388)) set = 1;
        else {
            t = (int32_t)NR32(NR32(0xae2d14u) + NR32(club) * 6u);   /* 0x83cd64 */
            if (t > -1) set = 1;
        }
        if (set) v18 = (int32_t)(NR32(0xae23d0u) + (uint32_t)t * 0x6bu);   /* 0x83cd77 */
    }
    {
        const uint32_t a[3] = {club, E + 0x74u, 0};         /* 0x83cd8d */
        v64 = (int32_t)nx_call(f_007bca90, E - 0x10u, 0x83cd99u, 0, 3, a);
        v74 = (int32_t)L32(0x74);
    }
    {
        const uint32_t a[1] = {club};
        nx_call(f_0083bf40, E - 8u, 0x83cdacu, mgr, 1, a);
    }
    if (c_00600a50(E - 0x18u, 0x83cdb8u, 0, club, 1, 1, 0, 0)) {
        v2c = (int32_t)c_00600e90(E - 8u, 0x83cdc5u, 0, club);
        uint32_t m = c_0053ca90(E - 0xcu, 0x83cdcfu, 0, club);
        v30 = (int32_t)c_005fd210(E - 8u, 0x83cddeu, NR32(0xb63c98u), m);
    }
    if (reset) {
        /* 0x83cdf1: the scouting byte entry + 7 */
        uint8_t b7 = 0;
        if (!c_00600a50(E - 0x18u, 0x83cdfcu, 0, club, 0, 1, 0, 0) && NR32(club + 0xcf)) {
            uint32_t p = NR32(NR32(club + 0xcf) + 0x69);
            if (!p || NR8(p + 0x43)) {
                int keep0 = 0;
                if (v30) {
                    uint32_t m = c_0053ca90(E - 8u, 0x83ce27u, 0, club);
                    if ((uint8_t)c_005fea50(E - 0xcu, 0x83ce38u, NR32(0xb63c98u), 2, m)) keep0 = 1;
                }
                if (!keep0) {
                    p = NR32(NR32(club + 0xcf) + 0x69);
                    b7 = p ? NR8(p + 0x43) : 3;
                }
            }
        }
        NW8(entry + 7, b7);
        {
            const uint32_t a[1] = {entry};
            nx_call(f_0083c090, E - 8u, 0x83ce63u, mgr, 1, a);
        }
        /* 0x83ce63: each slot: its number, a Date of 1 January 1997 and a priority */
        for (int8_t i = 0; i < 0x28; i++) {
            uint32_t off = (uint32_t)(int32_t)i * 0x25u;
            NW8(NR32(entry) + off + 0x23, (uint8_t)i);
            const uint32_t da[2] = {1, 0x7cd};
            uint32_t d = nx_call(f_00549ef0, E - 0xcu, 0x83ce8fu, E + 0x24u, 2, da);
            c_00417c10(E - 0xcu, 0x83cea0u, NR32(entry) + off + 0x1bu, E + 0x1cu, d);
            uint32_t b = NR32(entry) + off + 0x24u;
            uint8_t and_ = 0, or_ = 0;
            if (i == 0) { and_ = 0xe5; or_ = 4; goto prio; }
            if (i > 0 && i < 0x18 && NR16(NR32(entry) + off + 1) == 1) { and_ = 0xe9; or_ = 8; goto prio; }
            {
                int at88 = 0;
                if (!v3c) {
                    if (!c_00600a50(E - 0x18u, 0x83cef4u, 0, club, 1, 1, 0, 0)) {
                        int hi = v18 ? v74 >= 0x1770 : 0;
                        if (!hi) hi = v74 >= 0x2134;
                        if (hi) {
                            SL32(0x78, 1);                        /* 0x83cf15 */
                            if (i >= 0x14) { and_ = 0xeb; or_ = 0xa; }
                            else { and_ = 0xe7; or_ = 6; }
                            goto prio;
                        }
                        /* 0x83cf3a */
                        if (i >= 0xb) goto p72;
                        and_ = 0xe5; or_ = 4;
                        goto prio;
                    }
                }
                /* 0x83cf48 */
                if (v74 >= 0x1770 || v3c) at88 = 1;
                if (!at88) {
                    if (i >= 0xb) goto p72;
                    and_ = 0xe5; or_ = 4;
                    goto prio;
                }
                SL32(0x78, 1);                                    /* 0x83cf88 */
                if (i < 0x13) { and_ = 0xe7; or_ = 6; }
                else if (v3c) { and_ = 0xe9; or_ = 8; }
                else { and_ = 0xeb; or_ = 0xa; }
                goto prio;
            p72:
                if (i >= 0x14) { and_ = 0xeb; or_ = 0xa; }
                else { and_ = 0xe9; or_ = 8; }
            }
        prio:
            b = NR32(entry) + off + 0x24u;
            NW8(b, (uint8_t)((NR8(b) & and_) | or_));
        }
    } else {
        const uint32_t a[4] = {NR32(entry), 0x28, 0x25, 0x83b6c0u};  /* 0x83cfe5 */
        nx_call(f_00945333, E - 0x14u, 0x83cff6u, 0, 4, a);
    }
    /* 0x83cff9: free the slots whose target has gone or whose Date has passed; note the positions of the open
     * player slots of priorities 2 to 5 (the tables 0x83f330 and 0x83f340: 2, 3 -> E + 0x80, 4 -> E + 0x468,
     * 5 -> E + 0x274) */
    SL8(0x40, 0);
    SL8(0x6c, 0);
    SL8(0x58, 0);
    for (uint32_t off = 0; off < 0x28u * 0x25u; off += 0x25u) {
        uint32_t s = NR32(entry) + off;
        int32_t t = (int32_t)NR32(s + 0xf);
        if (t <= -1) {
            NW32(s + 0xf, 0xffffffffu);                     /* 0x83d133 */
        } else {
            if (NR32(s + 0x17) != 0xffffffffu) continue;
            uint32_t dlo = NR32(s + 0x1b);
            uint16_t y = (uint16_t)(dlo >> 16), gy = NR16(0xae2c92u);
            int past;
            if (y < gy) past = 1;
            else if (y > gy) past = 0;
            else past = (int16_t)dlo < (int16_t)NR16(GAME_DATE);
            if (!past && NR8(staff_at((uint32_t)t) + 0x3d) != 0x10) continue;   /* 0x83d05e */
            /* 0x83d078 */
            uint32_t pairs = NR32(mgr);
            if (pairs) {
                SL32(0x24, NR32(staff_at((uint32_t)t)));
                SL32(0x28, club ? NR32(club) : 0xffffffffu);
                const uint32_t a[5] = {E + 0x24u, pairs, NR32(mgr + 0x10), 8, 0x757ea0u};
                if (nx_call(f_00946464, E - 0x18u, 0x83d0c7u, 0, 5, a))
                    c_00843e10(E - 0x14u, 0x83d0f2u, mgr, staff_at(NR32(NR32(entry) + off + 0xf)), club, 3, 0);
            }
            NW32(NR32(entry) + off + 0xf, 0xffffffffu);     /* 0x83d0f2 */
        }
        NW32(NR32(entry) + off + 0x13, 0xffffffffu);
        NW32(NR32(entry) + off + 7, 0);
        s = NR32(entry) + off;
        if (NR8(s) != 0xb) continue;
        uint32_t p = (NR8(s + 0x24) >> 1) & 0xf;
        if (p - 2u > 3u) continue;
        uint32_t at = p == 4 ? 0x6cu : p == 5 ? 0x58u : 0x40u;
        uint32_t arr = p == 4 ? 0x468u : p == 5 ? 0x274u : 0x80u;
        int8_t k = (int8_t)L8(at);
        NW16(E + arr + 2u * (uint32_t)(int32_t)k, NR16(s + 1));
        SL8(at, (uint8_t)(k + 1));
    }
    /* 0x83d1c7: the squad (0x541f90 writes the 50 staff pointers at E + 0x7ec) */
    bl = 0;
    v13 = 0;
    SL8(0x14, 0);
    {
        const uint32_t a[3] = {club, E + 0x7ecu, 0};
        nx_call(f_00541f90, E - 0x10u, 0x83d1e2u, 0, 3, a);
    }
    for (uint32_t pp = E + 0x7ecu; pp < E + 0x7ecu + 0x32u * 4u; pp += 4u) {   /* 0x83d1e2: [esp + 0x7f8] at esp0 - 0xc */
        uint32_t st = NR32(pp);
        if (!st || (int32_t)NR32(st) >= (int32_t)NR32(0xae2364u) || !NR32(st + 0x61) || NR8(st + 0x3d) == 0x10)
            continue;
        if (c_00849ce0(E - 0x14u, 0x83d239u, mgr, club, st, 0, 0)) continue;
        uint32_t ct = c_004cf5f0(E - 0xcu, 0x83d24eu, NR32(CONTRACTS), st, club);
        if (!ct) continue;
        if (c_008cca10(E - 0xcu, 0x83d266u, NR32(TRANSFERS), st, 0)) continue;
        if (NR8(ct + 0x49)) continue;
        if (!v30) {
            NW8(ct + 0x4e, NR8(ct + 0x4e) & 0xfc);          /* 0x83d281 */
            if ((int8_t)NR8(st + 0x18) < 0x14) {
                NW8(ct + 0x4f, (uint8_t)((NR8(ct + 0x4f) & 0xf) | 0x60));
                const uint32_t a[2] = {st, club};
                nx_call(f_004cc0b0, E - 0xcu, 0x83d2aau, NR32(CONTRACTS), 2, a);
            } else {
                uint32_t h = c_00600a50(E - 0x18u, 0x83d2bau, 0, club, 0, 1, 0, 0);
                uint8_t b = NR8(ct + 0x4f) & 0xf;
                NW8(ct + 0x4f, h ? b : (uint8_t)(b | 0x70));
                const uint32_t a[2] = {st, club};
                nx_call(f_004cc0b0, E - 0xcu, 0x83d2dcu, NR32(CONTRACTS), 2, a);
            }
        } else if (reset && !c_00600a50(E - 0x18u, 0x83d2f7u, 0, club, 1, 1, 0, 0)) {
            if ((int8_t)NR8(st + 0x18) < 0x14) NW8(ct + 0x4f, (uint8_t)((NR8(ct + 0x4f) & 0xf) | 0x60));
            else NW8(ct + 0x4f, NR8(ct + 0x4f) & 0xf);
        }
        /* 0x83d316 */
        uint32_t inj = c_0062ed70(E - 8u, 0x83d322u, NR32(0xb63d28u), st);
        int32_t need = 0x96;
        uint32_t ia1[1] = {st};
        uint32_t k = nx_call(f_0062ece0, E - 8u, 0x83d33au, NR32(0xb63d28u), 1, ia1);
        if (c_0090cfc0(E - 8u, 0x83d344u, 0, (uint32_t)((int32_t)(int8_t)k + 1)))
            need = 0x1e;
        else {
            if (!inj) goto c2;
            int32_t sc = (int32_t)c_006e6340(E - 0x1cu, 0x83d378u, 0, st, 0xffffffffu, (uint32_t)v44 | 0x6c0u, club,
                                             0xffffffffu, (uint32_t)v2c);
            SL32(0x38, (uint32_t)sc);                       /* [esp + 0x38]: read again at 0x83e87b */
            if (sc >= v64) need = 0x190;
            else {
                double x = (double)v64;                     /* 0x83d391..0x83d3a6 */
                x = x * NRF64(0x969040u);
                if (!(x > (double)sc)) need = 0x12c;
            }
        }
        if (!inj) goto c2;                                  /* 0x83d3b0 */
        if ((int32_t)(int16_t)NR16(inj + 0x2c) >= need) goto d8;
    c2:
        {
            const uint32_t a[2] = {st, 1};
            if (!nx_call(f_007a7ed0, E - 0xcu, 0x83d3d0u, NR32(0xb7434cu), 2, a)) goto x14;
        }
    d8:
        if (!v3c || !(inj == 0 || (int16_t)NR16(inj + 0x2c) <= 0x12c)) {
            const uint32_t a[2] = {st, club};               /* 0x83d3ec */
            nx_call(f_004cc0f0, E - 0xcu, 0x83d3f9u, NR32(CONTRACTS), 2, a);
        }
        if (c_00600a50(E - 0x18u, 0x83d407u, 0, club, 0, 1, 0, 0)) NW8(ct + 0x4f, NR8(ct + 0x4f) & 0xf);
        continue;
    x14:
        {
            const uint32_t a[1] = {st};
            uint32_t q = nx_call(f_004cf6d0, E - 8u, 0x83d420u, NR32(CONTRACTS), 1, a);
            if (q && NR32(st + 0x39) != club) {
                SL32(0xe4u + 4u * (uint32_t)(int32_t)(int8_t)v13, st);
                v13++;
            } else {
                SL32(0x2d8u + 4u * (uint32_t)(int32_t)bl, st);
                bl++;
            }
        }
        if (reset) NW8(ct + 0x3d, 0);                       /* 0x83d44b */
    }
    SL8(0x14, (uint8_t)bl);                                 /* 0x83d478 */
    /* 0x83d474: the players that 0x6e2000 picks for each slot kind leave the squad list */
    if (L8(0x40)) {
        uint32_t h = c_00600a50(E - 0x18u, 0x83d492u, 0, club, 1, 1, 0, 0);
        call_6e2000(E, club, 0x80u, 0x40u, 0x4ccu, h ? (uint32_t)v44 | 0xc100c0u : (uint32_t)v44 | 0xc0u,
                    h ? (uint32_t)v2c : NR32(club + 0xcf), 0x83d517u);
        int8_t n = (int8_t)L8(0x40);
        for (int32_t i = 0; i < n; i++) {
            uint32_t p = L32(0x4ccu + 4u * (uint32_t)i);
            if (p) drop_from_list(E, &bl, p, 1);
        }
    }
    if (L8(0x6c)) {
        uint32_t h = c_00600a50(E - 0x18u, 0x83d5aeu, 0, club, 1, 1, 0, 0);
        call_6e2000(E, club, 0x468u, 0x6cu, 0x65cu, (uint32_t)v44 | 0x1c0u, h ? (uint32_t)v2c : NR32(club + 0xcf),
                    0x83d63bu);
        int8_t n = (int8_t)L8(0x6c);
        for (int32_t i = 0; i < n; i++) {
            uint32_t p = L32(0x65cu + 4u * (uint32_t)i);
            if (p) drop_from_list(E, &bl, p, 1);
        }
    }
    /* 0x83d6bb: the players with a contract elsewhere join the end of the list */
    for (int32_t i = 0; i < (int8_t)v13; i++) {
        SL32(0x2d8u + 4u * (uint32_t)(int32_t)bl, L32(0xe4u + 4u * (uint32_t)i));
        bl++;
        SL8(0x14, (uint8_t)bl);
    }
    /* 0x83d6e5: players older than (the age byte of +0x61 +0xf) / 10 + 22 go to the list E + 0x724 */
    v13 = 0;
    for (int8_t cl = 0; cl < bl; cl++) {
        uint32_t at = E + 0x2d8u + 4u * (uint32_t)(int32_t)cl;
        uint32_t st = NR32(at);
        if (!st) continue;
        int32_t q = (int32_t)(int8_t)NR8(NR32(st + 0x61) + 0xf);
        int32_t lim = q / 10 + 0x16;                        /* 0x83d708..0x83d71b: idiv by 10 with the round to 0 */
        if ((int32_t)(int8_t)NR8(st + 0x18) <= lim) continue;
        SL32(0x724u + 4u * (uint32_t)(int32_t)(int8_t)v13, st);
        v13++;
        cl--;                                               /* 0x83d730 */
        uint32_t last = E + 0x2d4u + 4u * (uint32_t)(int32_t)bl;
        uint32_t v = NR32(last);
        bl--;
        NW32(at, v);
        SL8(0x14, (uint8_t)bl);
        NW32(last, 0);
    }
    if (L8(0x58)) {
        uint32_t h = c_00600a50(E - 0x18u, 0x83d77cu, 0, club, 1, 1, 0, 0);
        call_6e2000(E, club, 0x274u, 0x58u, 0x594u, (uint32_t)v44 | 0x100u, h ? (uint32_t)v2c : NR32(club + 0xcf),
                    0x83d7feu);
        int8_t n = (int8_t)L8(0x58);
        if (n > 0) {
            for (int32_t i = 0; i < n; i++) {
                uint32_t p = L32(0x594u + 4u * (uint32_t)i);
                if (p) drop_from_list(E, &bl, p, 0);
            }
            SL8(0x14, (uint8_t)bl);                         /* 0x83d87a */
        }
    }
    if ((int8_t)v13 > 0) {                                  /* 0x83d87e: the older players back at the end */
        for (int32_t i = 0; i < (int8_t)v13; i++) {
            uint32_t p = L32(0x724u + 4u * (uint32_t)i);
            if (p) {
                SL32(0x2d8u + 4u * (uint32_t)(int32_t)bl, p);
                bl++;
            }
        }
        SL8(0x14, (uint8_t)bl);
    }
    /* 0x83d8ac: each player of the squad list: contracts, squad status and the sale list */
    for (uint32_t pp = E + 0x2d8u; pp < E + 0x2d8u + 0x32u * 4u; pp += 4u) {
        uint32_t st = NR32(pp);
        if (!st) continue;
        {
            const uint32_t a[1] = {st};
            if (nx_call(f_004cf6d0, E - 8u, 0x83d8d9u, NR32(CONTRACTS), 1, a)) {
                if (NR32(st + 0x39) == club) continue;      /* 0x83d8e0 */
                if (v3c && (int16_t)NR16(NR32(st + 0x61) + 0xd) >= 0x1388) continue;
                const uint32_t b[2] = {st, club};           /* 0x83dc5e */
                nx_call(f_004cc0f0, E - 0xcu, 0x83dc6bu, NR32(CONTRACTS), 2, b);
                continue;
            }
        }
        if (NR32(st + 0x39) != club) continue;              /* 0x83d8f9 */
        uint32_t ct = c_004cf5f0(E - 0xcu, 0x83d90eu, NR32(CONTRACTS), st, club);
        if (!ct) continue;
        int8_t age = (int8_t)NR8(st + 0x18);                /* 0x83d918: also [esp + 0x13] */
        {
            const uint32_t a[1] = {st};
            if (nx_call(f_008c1870, E - 8u, 0x83d92bu, NR32(TRANSFERS), 1, a)) {
                if (reset) NW8(ct + 0x3d, 0x9c);
                continue;
            }
        }
        v18 = age;                                          /* 0x83d947 */
        double x = (double)v18;
        x = x * NRF64(0x96d708u);
        x = x - NRF64(0x96f890u);
        x = x * (double)v74;
        x = x * NRF64(0x968a98u);
        uint32_t want = n_ftol(x);                          /* ebx */
        int32_t v24;
        {
            int32_t hi = (int32_t)(((int64_t)v74 * (int64_t)0x78787879) >> 32);   /* 0x83d96d..0x83d982 */
            hi >>= 5;
            v24 = hi + (int32_t)((uint32_t)hi >> 31) - 0x23;
        }
        uint32_t pd = NR32(st + 0x61);
        int32_t v48;
        {
            double s = (double)(int16_t)NR16(pd + 0xb) * NRF64(0x9689e0u);    /* 0x83d98d..0x83d9de */
            s = s + (double)(int16_t)NR16(pd + 7) * NRF64(0x96afc8u);
            s = s + (double)(int16_t)NR16(pd + 5) * NRF64(0x96afc8u);
            s = s + (double)(int16_t)NR16(club + 0x80) * NRF64(0x9689e0u);
            v48 = (int32_t)n_ftol(s);
        }
        if (NR8(st + 0x3d) != 0xb) goto c70;
        if ((int16_t)c_006e86d0(E - 0x18u, 0x83da07u, 0, NR32(club + 0xcf), st, club, 1, (uint32_t)v48) >=
            (int16_t)want)
            goto c70;
        /* 0x83da13: a player below what the club wants */
        if ((NR8(ct + 0x35) & 0x3f) == 2) {
            const uint32_t a[2] = {NR32(st + 0x3e), NR32(st + 0x42)};
            int32_t d1 = (int32_t)nx_call(f_0054cdb0, E - 0xcu, 0x83da2eu, GAME_DATE, 2, a);
            if (d1 <= (int32_t)(int8_t)NR8(st + 0x5b) + (int32_t)(int8_t)NR8(st + 0x5a) + 0x1c2) goto b75;
            const uint32_t b[2] = {NR32(GAME_DATE), NR32(GAME_DATE + 4u)};
            if ((int32_t)nx_call(f_0054cdb0, E - 0xcu, 0x83da5au, ct + 0x2d, 2, b) >= 0x1c2) goto b75;
        }
        {
            int32_t val = (int32_t)NR32(st + 0x52);         /* 0x83da65 */
            if (val >= (int32_t)(int16_t)NR16(club + 0x80) * 50) goto b75;
            int32_t yd = (int32_t)((uint32_t)NR16(ct + 0x2f) - (uint32_t)NR16(0xae2c92u));
            int32_t d = yd * 365 + (int32_t)(int16_t)NR16(ct + 0x2d) - (int32_t)(int16_t)NR16(GAME_DATE);
            d = (int32_t)((uint32_t)d * NR32(ct + 0xc));
            int32_t hi = (int32_t)(((int64_t)(int32_t)0x88888889 * (int64_t)d) >> 32) + d;
            hi >>= 4;
            hi += (int32_t)((uint32_t)hi >> 31);
            if (val >= hi) goto b75;
        }
        if (c_00600a50(E - 0x18u, 0x83dad5u, 0, club, 1, 1, 0, 0) || reset) goto c47;
        if (c_008c5cf0(E - 0x10u, 0x83daffu, NR32(TRANSFERS), st, 0, 0)) goto c47;
        if (c_008c5e40(E - 0xcu, 0x83db14u, NR32(TRANSFERS), st, 0)) goto c47;
        {
            const uint32_t a[1] = {st};
            if (nx_call(f_008c1870, E - 8u, 0x83db28u, NR32(TRANSFERS), 1, a)) goto c47;
        }
        {
            const uint32_t a[3] = {club, 0, 0};
            int32_t q = (int8_t)nx_call(f_0053c590, E - 0x10u, 0x83db38u, 0, 3, a);
            int32_t hi = (int32_t)(((int64_t)(int16_t)NR16(club + 0x80) * (int64_t)0x10624dd3) >> 32);
            hi >>= 5;
            if (q <= hi + (int32_t)((uint32_t)hi >> 31) + 0x19) goto c47;
            const uint32_t b[3] = {st, 0, 0xffffffffu};     /* 0x83db60: list him for transfer */
            nx_call(f_008c16b0, E - 0x10u, 0x83db70u, NR32(TRANSFERS), 3, b);
            goto c47;
        }
    b75:
        {
            const uint32_t a[3] = {club, 0, 0};
            int32_t q = (int8_t)nx_call(f_0053c590, E - 0x10u, 0x83db7fu, 0, 3, a);
            int32_t hi = (int32_t)(((int64_t)(int16_t)NR16(club + 0x80) * (int64_t)0x10624dd3) >> 32);
            hi >>= 5;
            if (q <= hi + (int32_t)((uint32_t)hi >> 31) + 0x14) goto c47;
        }
        if (reset) {                                        /* 0x83dba7 */
            NW8(ct + 0x3d, 0x9c);
            NW8(ct + 0x3e, 0);
            NW8(ct + 0x3f, 0);
            const uint32_t a[3] = {st, club, ct};
            nx_call(f_004cb250, E - 0x10u, 0x83dbccu, NR32(CONTRACTS), 3, a);
        }
        if (c_00600a50(E - 0x18u, 0x83dbdau, 0, club, 1, 1, 0, 0)) goto c47;
        if ((int16_t)c_006e86d0(E - 0x18u, 0x83dbf6u, 0, NR32(club + 0xcf), st, club, 2, (uint32_t)v48) >=
            (int16_t)v24)
            goto c47;
        {
            uint32_t q = NR32(st + 0x61);
            int32_t hi = (int32_t)(((int64_t)(int8_t)NR8(q + 0xf) * (int64_t)0x66666667) >> 32);
            hi >>= 1;
            int32_t lim = hi + (int32_t)((uint32_t)hi >> 31) + 0x15;
            int32_t w = (int16_t)NR16(club + 0x80);
            if (v18 > lim || (int32_t)(int16_t)NR16(q + 0xb) > w / 2) {
                const uint32_t a[2] = {st, reset == 0};     /* 0x83dc35 */
                nx_call(f_00842320, E - 0xcu, 0x83dc47u, mgr, 2, a);
            }
        }
    c47:
        if (v3c && (int16_t)NR16(NR32(st + 0x61) + 0xd) >= 0x1388) continue;
        {
            const uint32_t a[2] = {st, club};
            nx_call(f_004cc0f0, E - 0xcu, 0x83dc6bu, NR32(CONTRACTS), 2, a);
        }
        continue;
    c70:
        if (v30) continue;                                  /* 0x83dc70 */
        if (reset) {
            NW8(ct + 0x3d, 0xce);
            NW8(ct + 0x3e, 0);
            NW8(ct + 0x3f, 0);
            const uint32_t a[3] = {st, club, ct};
            nx_call(f_004cb250, E - 0x10u, 0x83dca1u, NR32(CONTRACTS), 3, a);
        }
        if (!v3c || (int16_t)NR16(NR32(st + 0x61) + 0xd) < 0x1388) {
            const uint32_t a[2] = {st, club};
            nx_call(f_004cc0f0, E - 0xcu, 0x83dcc1u, NR32(CONTRACTS), 2, a);
        }
        if (!v3c && !c_00600a50(E - 0x18u, 0x83dcdbu, 0, club, 0, 1, 0, 0)) {
            int8_t sq = (int8_t)NR8(ct + 0x3d);             /* 0x83dce6 */
            if (sq >= 0 || NR8(st + 0x3d) != 0xb) continue;
            int pos20 = NR8(NR32(st + 0x61) + 0xf) == 0x14;
            if (age <= (pos20 ? 0x13 : 0x11)) continue;
            int32_t m = v18 * 50;
            int32_t hi = (int32_t)(((int64_t)m * (int64_t)0x55555556) >> 32);
            int32_t lim = hi + (int32_t)((uint32_t)hi >> 31) - (pos20 ? 0x1b1 : 0x190);
            if ((int32_t)sq > lim) continue;
            NW8(ct + 0x4e, NR8(ct + 0x4e) | 2);
            if (age >= 0x18) continue;
            NW8(ct + 0x4f, (uint8_t)((NR8(ct + 0x4f) & 0xf) | 0x60));
            continue;
        }
        {
            /* 0x83ddb7 */
            int pos20 = NR8(NR32(st + 0x61) + 0xf) == 0x14;
            if (age >= (pos20 ? 0x1b : 0x17)) continue;
            double y = (double)(int32_t)(int16_t)v48;
            y = y * NRF64(0x969040u);
            uint32_t t = n_ftol(y);
            int32_t j = (int16_t)c_006e86d0(E - 0x18u, pos20 ? 0x83ddf6u : 0x83de41u, 0, NR32(club + 0xcf), st, club,
                                            1, t);
            uint8_t b = NR8(ct + 0x4f) & 0xf;
            NW8(ct + 0x4f, (uint8_t)(b | (j > (int32_t)(int16_t)want + 0x14 ? 0x50 : 0x60)));
        }
    }
    /* 0x83de85: each player that 0x6e2000 picked for a priority 2 or 3 slot: how much better he is than the
     * others for that position, into his squad status +0x3d and the sale byte +0x4f */
    v13 = 0;
    if ((int8_t)L8(0x40) > 0) {
        for (;;) {
            if (v30) break;                                 /* 0x83de97 */
            int32_t i = (int8_t)v13;
            uint32_t st = L32(0x4ccu + 4u * (uint32_t)i);
            if (st && NR32(st + 0x39) != club) goto n16f;
            {
                uint32_t ct = c_004cf5f0(E - 0xcu, 0x83dec7u, NR32(CONTRACTS), st, club);
                if (!ct || !st) goto n168;
                uint32_t fl = (uint32_t)v44 | 0xc0u;
                if (c_00600a50(E - 0x18u, 0x83def3u, 0, club, 1, 1, 0, 0)) fl |= 0x810000u;
                uint32_t pw = E + 0x80u + 2u * (uint32_t)i;
                /* The position word: dx, edx's upper half as 0x600a50 left it (recompiled, column 5 = 1); in the
                 * calls below, the upper half of the stand-in manager [esp + 0x2c] (0x83df52). */
                int32_t sc = (int32_t)c_006e6340(E - 0x1cu, 0x83df26u, 0, st, (cpu.edx & 0xffff0000u) | NR16(pw), fl,
                                                 club, 0xffffffffu, (uint32_t)v2c);
                const uint32_t posw = ((uint32_t)v2c & 0xffff0000u) | NR16(pw);
                SL32(0x38, (uint32_t)sc);
                int32_t best = 0;
                static const struct { uint32_t list, n; uint32_t ra; } G[4] = {
                    {0x4ccu, 0x40u, 0x83df6cu}, {0x65cu, 0x6cu, 0x83dfc5u}, {0x594u, 0x58u, 0x83e017u},
                    {0x2d8u, 0x14u, 0x83e069u}};
                for (int g = 0; g < 4; g++) {
                    int8_t n = (int8_t)L8(G[g].n);
                    if (g == 0) {
                        /* 0x83df3f: a do-while over the list, past the player himself */
                        int8_t j = 0;
                        do {
                            uint32_t o = L32(0x4ccu + 4u * (uint32_t)(int32_t)j);
                            if (o && j != (int8_t)v13) {
                                int32_t s2 = (int32_t)c_006e6340(E - 0x1cu, G[g].ra, 0, o, posw, fl, club,
                                                                 0xffffffffu, (uint32_t)v2c);
                                if (best <= s2) best = s2;
                            }
                            j++;
                        } while (j < (int8_t)L8(0x40));
                        continue;
                    }
                    for (int32_t j = 0; j < n; j++) {
                        uint32_t o = L32(G[g].list + 4u * (uint32_t)j);
                        if (!o) continue;
                        int32_t s2 = (int32_t)c_006e6340(E - 0x1cu, G[g].ra, 0, o, posw, fl, club, 0xffffffffu,
                                                         (uint32_t)v2c);
                        if (best <= s2) best = s2;
                    }
                }
                /* 0x83e084 */
                int32_t lo = best > sc ? sc : best;
                int32_t dv = sc >= 1 ? sc : 1;
                double y = (double)lo;
                y = y / (double)dv;
                y = y * NRF64(0x9688a8u);
                y = (double)NRF32(0x968960u) - y;
                y = y * (double)NRF32(0x968f18u);
                int8_t c = (int8_t)n_ftol(y);
                {
                    int32_t hi = (int32_t)(((int64_t)c * (int64_t)0x66666667) >> 32) >> 1;
                    int8_t dl = (int8_t)(hi + (int32_t)((uint32_t)hi >> 31));
                    c = (int8_t)(c + (int8_t)(0x14 - dl));  /* 0x83e0d5..0x83e0d9 */
                }
                if (reset) {
                    int8_t sq = (int8_t)NR8(ct + 0x3d);
                    int32_t sum = (int32_t)sq + (int32_t)c;
                    NW8(ct + 0x3d, sum > 100 ? 0x64 : sum < -100 ? 0x9c : (uint8_t)(sq + c));
                    int32_t hi = (int32_t)(((int64_t)(int32_t)c * (int64_t)0x66666667) >> 32) >> 2;
                    int8_t t = (int8_t)(hi + (int32_t)((uint32_t)hi >> 31));
                    NW8(ct + 0x3f, (uint8_t)(t > 100 ? 100 : t));
                    NW8(ct + 0x3e, 0);
                }
                if (c > 0x14) {
                    if (c >= 0x1e && sc > v64)
                        NW8(ct + 0x4f, (uint8_t)((NR8(ct + 0x4f) & 0xf) | 0x10));
                    else
                        NW8(ct + 0x4f, (uint8_t)((NR8(ct + 0x4f) & 0xf) | 0x20));
                }
            }
        n168:
        n16f:
            v13++;
            if ((int8_t)v13 >= (int8_t)L8(0x40)) break;
        }
    }
    /* 0x83e185: the picked players become the targets of the open slots, in slot order */
    {
        int8_t sb = 0;                                      /* bl */
        static const struct { uint32_t list, n, out, res; uint32_t ra_c, ra_d, ra_e; } P[3] = {
            {0x4ccu, 0x40u, 0x50u, 0x48u, 0x83e21au, 0x83e2acu, 0x83e2c4u},
            {0x65cu, 0x6cu, 0x50u, 0x6cu, 0x83e371u, 0x83e3fau, 0x83e412u},
            {0x594u, 0x58u, 0x78u, 0x50u, 0x83e54bu, 0x83e5d4u, 0x83e5ecu}};
        for (int g = 0; g < 3; g++) {
            int8_t n = (int8_t)L8(P[g].n);
            if (n <= 0) continue;
            for (int32_t k = 0; k < n; k++) {
                uint32_t pp = E + P[g].list + 4u * (uint32_t)k;
                uint32_t slots = NR32(entry);
                while ((int32_t)NR32(slots + (uint32_t)(int32_t)sb * 0x25u + 0xf) > -1) sb++;
                uint32_t off = (uint32_t)(int32_t)sb * 0x25u;
                uint32_t st = NR32(pp);
                if (!st) {
                    NW32(slots + off + 0x13, 0xffffffffu);
                    NW32(NR32(entry) + off + 0xf, 0xffffffffu);
                    sb++;
                    continue;
                }
                NW32(slots + off + 0x13, NR32(st));
                uint32_t ct = c_004cf5f0(E - 0xcu, P[g].ra_c, NR32(CONTRACTS), NR32(pp), club);
                if (!v30 && ct) {
                    uint8_t cl = NR8(ct + 0x4f);
                    if (g || ((cl & 0xf0) != 0x10 && (cl & 0xf0) != 0x20))
                        NW8(ct + 0x4f, (uint8_t)(((NR8(NR32(entry) + off + 0x24) & 0xfe) << 3) | (cl & 0xf)));
                }
                if (reset && NR32(club + 0xcf)) {
                    uint32_t mc = NR32(club + 0xcf);
                    uint32_t p = NR32(pp);
                    uint32_t dlo = NR32(p + 0x3e);
                    uint16_t y = (uint16_t)(dlo >> 16), my = NR16(mc + 0x40);
                    int later = y > my ? 1 : y < my ? 0 : (int16_t)dlo > (int16_t)NR16(mc + 0x3e);
                    if (later) {
                        uint32_t d = c_0054c5b0(E - 0xcu, P[g].ra_d, p + 0x3eu, E + P[g].out, 0x78);
                        c_00417c10(E - 0xcu, P[g].ra_e, NR32(entry) + off + 0x1bu, E + P[g].res, d);
                    }
                }
                sb++;
                if (g == 0) continue;
                if (g == 1) {
                    /* 0x83e412 */
                    if (v3c || c_00600a50(E - 0x18u, 0x83e42au, 0, club, 0, 1, 0, 0)) {
                        uint32_t p = NR32(pp);
                        if (sb == 0x19 && p != NR32(club + 0xcf) && !L32(0x78)) {
                            const uint32_t a[2] = {p, club};
                            nx_call(f_004cc0f0, E - 0xcu, 0x83e45bu, NR32(CONTRACTS), 2, a);
                        }
                    }
                    const uint32_t a[1] = {NR32(NR32(pp))};
                    int16_t f = (int16_t)nx_call(f_0062c3d0, E - 8u, 0x83e46fu, NR32(0xb63d28u), 1, a);
                    if (f >= -1000) continue;
                    if ((int16_t)NR16(NR32(NR32(pp) + 0x61) + 0xb) >= 0x1194) continue;
                    /* 0x83e482: a byte against 0xcb2 is always below it */
                    if (ct && (int8_t)NR8(ct + 0x3d) < (int8_t)0xce) NW8(ct + 0x4e, NR8(ct + 0x4e) | 2);
                } else {
                    /* 0x83e5ec */
                    if (!v3c) {
                        uint32_t p = NR32(pp);
                        if (p != NR32(club + 0xcf)) {
                            const uint32_t a[2] = {p, club};
                            nx_call(f_004cc0f0, E - 0xcu, 0x83e613u, NR32(CONTRACTS), 2, a);
                        }
                    }
                    int32_t lim = (int32_t)0xfffffe0cu - (int32_t)c_0090cfc0(E - 8u, 0x83e61du, 0, 0x12c);
                    const uint32_t a[1] = {NR32(NR32(pp))};
                    int32_t f = (int16_t)nx_call(f_0062c3d0, E - 8u, 0x83e63bu, NR32(0xb63d28u), 1, a);
                    if (f >= lim) continue;
                    if (ct && (int8_t)NR8(ct + 0x3d) < 0) NW8(ct + 0x4e, NR8(ct + 0x4e) | 2);
                }
            }
        }
    }
    /* 0x83e66f: each open player slot: the money and weight, or the picked player as its target */
    {
        double K1 = NRF64(0x968e18u);
        for (uint32_t off = 0; off < 0x28u * 0x25u; off += 0x25u) {
            uint32_t s = NR32(entry) + off;
            if ((int32_t)NR32(s + 0xf) > -1 || NR8(s) != 0xb) continue;
            int32_t v14 = v64 < 0x8ca0 ? v64 : 0x8ca0;      /* 0x83e69d */
            if (NR16(s + 1) == 1 && NR32(s + 0x13) == 0xffffffffu) {
                double y = (double)v14;
                y = y * NRF64(0x969040u);
                v14 = (int32_t)n_ftol(y);
            }
            int32_t t = (int32_t)NR32(s + 0x13);
            if (t <= -1) {
                /* 0x83eb2a: no player: the slot's fee, and its weight by priority (the table 0x83f374) */
                NW32(s + 3, (uint32_t)v14);
                NW32(NR32(entry) + off + 0xf, 0xffffffffu);
                NW32(NR32(entry) + off + 7, 0);
                s = NR32(entry) + off;
                uint32_t c = (NR8(s + 0x24) >> 1) & 0xf;
                double y = (double)v14;
                double w = (double)(int32_t)(int16_t)NR16(club + 0x80);
                switch (c) {
                case 1: y = y * K1; y = y + w; break;
                case 2: y = y + y; y = y + w; break;
                case 3: y = y * NRF64(0x96d640u); y = y + w; break;
                case 4:
                case 5: y = y * NRF64(0x9689b0u); break;
                default: y = y * NRF64(0x968968u); break;
                }
                NW32(s + 0xb, n_ftol(y));
                s = NR32(entry) + off;
                if (NR8(s + 1) & 1) NW32(s + 0xb, NR32(s + 0xb) * 3u);
                continue;
            }
            uint32_t st = staff_at((uint32_t)t);
            uint32_t ct = c_004cf5f0(E - 0xcu, 0x83e706u, NR32(CONTRACTS), st, club);
            uint32_t pr = (NR8(NR32(entry) + off + 0x24) >> 1) & 0xf;
            switch (pr) {                                   /* the table 0x83f350 */
            case 2:
            case 3: {                                       /* 0x83e72d */
                if (ct && reset) {
                    int8_t sq = (int8_t)NR8(ct + 0x3d);
                    int32_t sum = (int32_t)sq + 0x32;
                    NW8(ct + 0x3d, sum > 100 ? 0x64 : sum < -100 ? 0x9c : (uint8_t)(sq + 0x32));
                    NW8(ct + 0x3f, 0xa);
                    NW8(ct + 0x3e, 0);
                }
                {
                    const uint32_t a[2] = {st, club};
                    nx_call(f_004cc0b0, E - 0xcu, 0x83e775u, NR32(CONTRACTS), 2, a);
                }
                uint32_t h = c_00600a50(E - 0x18u, 0x83e783u, 0, club, 1, 1, 0, 0);
                uint32_t fl = h ? (uint32_t)v44 | 0x8100c0u : (uint32_t)v44 | 0xc0u;
                uint32_t pos = (fl & 0xffff0000u) | NR16(NR32(entry) + off + 1);
                int32_t sc = (int32_t)c_006e6340(E - 0x1cu, 0x83e7d3u, 0, st, pos, fl, club, 0xffffffffu, (uint32_t)v2c);
                SL32(0x38, (uint32_t)sc);
                if (v68 >= 0xc8) break;
                double y = (double)v68;                     /* 0x83e7ec */
                y = y * NRF64(0x96f888u);
                y = NRF64(0x968928u) - y;
                y = y * (double)sc;
                SL32(0x38, n_ftol(y));
                break;
            }
            case 4: {                                       /* 0x83e807 */
                const uint32_t a[2] = {st, club};
                nx_call(f_004cc0b0, E - 0xcu, 0x83e814u, NR32(CONTRACTS), 2, a);
                uint32_t fl = (uint32_t)v44 | 0x1c0u;
                uint32_t pos = (fl & 0xffff0000u) | NR16(NR32(entry) + off + 1);
                SL32(0x38, c_006e6340(E - 0x1cu, 0x83e874u, 0, st, pos, fl, club, 0xffffffffu, (uint32_t)v2c));
                break;
            }
            case 5: {                                       /* 0x83e827 */
                if (st != NR32(club + 0xcf) && (!v3c || (int16_t)NR16(NR32(st + 0x61) + 0xd) < 0x1388)) {
                    const uint32_t a[2] = {st, club};
                    nx_call(f_004cc0f0, E - 0xcu, 0x83e84fu, NR32(CONTRACTS), 2, a);
                }
                uint32_t fl = (uint32_t)v44 | 0x100u;
                uint32_t pos = (fl & 0xffff0000u) | NR16(NR32(entry) + off + 1);
                SL32(0x38, c_006e6340(E - 0x1cu, 0x83e874u, 0, st, pos, fl, club, 0xffffffffu, (uint32_t)v2c));
                break;
            }
            default:
                break;
            }
            /* 0x83e87b */
            int32_t v38 = (int32_t)L32(0x38);
            if (v38 < -10000) { v38 = -10000; SL32(0x38, (uint32_t)v38); }
            else if (v38 > 60000) { v38 = 60000; SL32(0x38, (uint32_t)v38); }
            if (v38 >= v14) {
                int keep = 1;
                if (ct) {
                    uint32_t f = NR32(ct + 0x45);
                    if (f) {
                        if ((f & 0x100) || (f & 1)) keep = 0;
                        else if ((int16_t)nx_call(f_0085fa00, E - 4u, 0x83e8beu, ct, 0, NULL) < 0x16d) keep = 0;
                    }
                }
                if (keep) {
                    NW32(NR32(entry) + off + 0xf, NR32(st));   /* 0x83e8c4 */
                    continue;
                }
            }
            /* 0x83e8d8: x87 A = v38, B = v14 */
            double A = (double)v38, B = (double)v14;
            {
                double y = A / B;
                y = NRF64(0x967890u) - y;
                y = y * NRF64(0x96f880u);
                int8_t d = (int8_t)n_ftol(y);
                if (ct) {
                    if (reset) {
                        int8_t sq = (int8_t)NR8(ct + 0x3d);
                        int32_t sum = (int32_t)d + (int32_t)sq;
                        NW8(ct + 0x3d, sum > 100 ? 0x64 : sum < -100 ? 0x9c : (uint8_t)(d + sq));
                    }
                    uint8_t p = NR8(NR32(entry) + off + 0x24) & 0x1e;
                    if (p == 4 || p == 6) {
                        if ((int8_t)NR8(ct + 0x3d) < 0x19 && reset) NW8(ct + 0x3d, 0x19);
                        NW32(NR32(entry) + off + 0xf, 0xffffffffu);
                    } else if ((int8_t)NR8(ct + 0x3d) < 0 && reset)
                        NW8(ct + 0x3d, 0);
                    if (!v30 && (NR8(NR32(entry) + off + 0x24) & 0x1e) == 0xa)
                        NW8(ct + 0x4f, (uint8_t)((NR8(ct + 0x4f) & 0xf) | 0x60));
                } else {
                    uint8_t p = NR8(NR32(entry) + off + 0x24) & 0x1e;
                    if (p == 4 || p == 6) NW32(NR32(entry) + off + 0xf, 0xffffffffu);
                }
            }
            /* 0x83e9bd */
            NW32(NR32(entry) + off + 3, (uint32_t)v14);
            NW32(NR32(entry) + off + 7, 0);
            double F;
            {
                int32_t d = v14 > 1000 ? v14 : 1000;
                double X = A / (double)d;
                X = NRF64(0x968928u) - X;
                fcompare(X, NRF64(0x967890u));
                if (X > NRF64(0x967890u)) F = NRF64(0x967890u);
                else {
                    fcompare(X, NRF64(0x968968u));
                    F = (X < NRF64(0x968968u) || X != X) ? NRF64(0x968968u) : X;
                }
            }
            s = NR32(entry) + off;
            uint32_t c = (NR8(s + 0x24) >> 1) & 0xf;        /* the table 0x83f360 */
            double y;
            if (c >= 1 && c <= 3) {
                double W = (double)(int32_t)(int16_t)NR16(club + 0x80);
                double k = c == 1 ? K1 : c == 3 ? NRF64(0x96d640u) : 0;
                double wf = W * F, bk, ak;
                if (c == 2) { bk = B + B; ak = A + A; }
                else { bk = B * k; ak = A * k; }
                y = wf + bk;
                y = y - ak;
            } else {
                double k = c == 4 || c == 5 ? NRF64(0x9689b0u) : NRF64(0x968968u);
                double bk = B * k, ak = A * k;
                y = bk - ak;
            }
            NW32(s + 0xb, n_ftol(y));
        }
    }
    /* 0x83ebfb: the club's staff that hold no staff slot (+0xd3, +0x19f x 5, +0x1cf x 3, +0x1b3 x 7) */
    v13 = 0;
    {
        uint32_t m = NR32(club + 0xd3);
        if (m && !c_00849ce0(E - 0x14u, 0x83ec1bu, mgr, club, m, 1, 0)) {
            v13 = 1;
            SL32(0xe4, NR32(club + 0xd3));
        }
        static const struct { uint32_t at, n, ra; } S[3] = {{0x19f, 5, 0x83ec55u}, {0x1cf, 3, 0x83ec93u},
                                                           {0x1b3, 7, 0x83ecd1u}};
        for (int g = 0; g < 3; g++)
            for (uint32_t k = 0; k < S[g].n; k++) {
                uint32_t q = club + S[g].at + 4u * k;
                uint32_t p = NR32(q);
                if (!p || c_00849ce0(E - 0x14u, S[g].ra, mgr, club, p, 1, 0)) continue;
                SL32(0xe4u + 4u * (uint32_t)(int32_t)(int8_t)v13, NR32(q));
                v13++;
            }
    }
    {
        int32_t hi = (int32_t)(((int64_t)v64 * (int64_t)0x66666667) >> 32) >> 1;   /* 0x83ecf1 */
        int32_t v14 = hi + (int32_t)((uint32_t)hi >> 31);
        if (v14 >= 0x1388) v14 = 0x1388;
        for (uint32_t off = 0; off < 0x28u * 0x25u; off += 0x25u) {
            uint32_t s = NR32(entry) + off;
            if (NR8(s) == 0xb) continue;
            NW8(s + 0x24, NR8(s + 0x24) & 0xfe);            /* 0x83ed39 */
            NW32(NR32(entry) + off + 7, 0);
            double y = (double)v14;
            y = y * NRF64(0x968e18u);
            NW32(NR32(entry) + off + 0xb, n_ftol(y));
            s = NR32(entry) + off;
            if (NR32(s + 0x17) != 0xffffffffu) continue;
            NW32(s + 3, (uint32_t)v14);
            s = NR32(entry) + off;
            uint32_t j = (uint32_t)((int32_t)(int8_t)NR8(s) - 6);
            if (j > 4u) continue;
            /* the table 0x83f388: the jobs and the staff roles +0x3d that fill them */
            static const uint8_t R1[5] = {6, 7, 8, 9, 0xa}, R2[5] = {0xd, 0xe, 0xf, 9, 0xa};
            static const uint32_t RA[5][5] = {
                {0x83edecu, 0x83ee28u, 0x83ee50u, 0x83ee77u, 0},
                {0x83eefcu, 0x83ef38u, 0x83ef60u, 0x83ef87u, 0},
                {0x83f00cu, 0x83f048u, 0x83f070u, 0x83f097u, 0},
                {0x83f115u, 0x83f151u, 0x83f179u, 0x83f1a0u, 0},
                {0x83f22fu, 0x83f26bu, 0x83f28fu, 0x83f2b6u, 0}};
            int8_t n = (int8_t)v13, al;
            if (n <= 0) continue;
            for (al = 0; al < n; al++) {
                uint8_t role = NR8(L32(0xe4u + 4u * (uint32_t)(int32_t)al) + 0x3d);
                if (role == R1[j] || role == R2[j]) break;
            }
            if (al >= n) continue;
            uint32_t slotp = E + 0xe4u + 4u * (uint32_t)(int32_t)al;
            uint32_t st = NR32(slotp);
            v30 = (int32_t)slotp;                           /* [esp + 0x30] */
            NW32(s + 0x13, NR32(st));
            uint32_t who, jw;
            /* The job word keeps the upper bytes of the register it was read into: ecx (human, 0x83edf3) or edx
             * (0x83ee07) as human_manager_is_human_club left them (it runs recompiled: column 5 = 1). */
            if (c_00600a50(E - 0x18u, RA[j][0], 0, club, 1, 1, 0, 0)) {
                jw = (cpu.ecx & 0xffffff00u) | NR8(NR32(entry) + off);
                who = (uint32_t)v2c;
            } else {
                jw = (cpu.edx & 0xffffff00u) | NR8(NR32(entry) + off);
                who = NR32(club + 0xcf);
            }
            int32_t sc = (int32_t)c_0069d1b0(E - 0x14u, RA[j][1], NR32(0xb67a44u), st, club, who, jw);
            if (sc >= v14) {
                NW32(NR32(entry) + off + 0xf, NR32(st));    /* 0x83f2dc */
                NW32(NR32(entry) + off + 0xb, 0);
            } else if (v60 && !nx_call(f_004cc9e0, E - 0xcu, RA[j][2], NR32(CONTRACTS), 2,
                                       (const uint32_t[]){NR32(st), NR32(club)})) {
                NW32(NR32(entry) + off + 0x13, 0xffffffffu);
                NW32(NR32(entry) + off + 0xf, 0xffffffffu);
                const uint32_t a[2] = {st, club};
                nx_call(f_00690890, E - 0xcu, RA[j][3], NR32(0xb67a44u), 2, a);
            } else {
                double z = (double)(v14 - sc);
                NW32(NR32(entry) + off + 0xf, 0xffffffffu);
                z = z * NRF64(0x968e18u);
                NW32(NR32(entry) + off + 0xb, n_ftol(z));
            }
            /* 0x83f2f5: the last of the list takes his place */
            int8_t last = (int8_t)v13;
            v13 = (uint8_t)(last - 1);
            NW32((uint32_t)v30, L32(0xe0u + 4u * (uint32_t)(int32_t)last));
        }
    }
    return 0;                                               /* eax: the loop count */
}
#undef L8
#undef L16
#undef L32
#undef SL8
#undef SL32

/* ---- 0x83a730 Shortlist_Manager::update_club_shortlist, thiscall (club), ret 4: release_club_slot_targets,
 * assess_club_squad (entry, club, 1, 0) and allocate_transfer_budget; gives the last one's eax. */
uint32_t n_0083a730(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    (void)ra;
    const uint32_t E = sp - 8u;
    uint32_t mgr = ecx, club = a1;
    c_00844660(E - 0xcu, 0x83a74eu, mgr, club, entry_of(mgr, club));
    c_0083cb40(E - 0x14u, 0x83a768u, mgr, entry_of(mgr, club), club, 1, 0);
    return c_0083b6e0(E - 8u, 0x83a770u, mgr, club);
}
