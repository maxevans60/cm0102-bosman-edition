/* Native shortlist_manager.cpp bid functions (native.h, slice N-score part 2): Shortlist_Manager::make_club_bids
 * 0x84a020, shortlist_manager_is_compensation_deal 0x84b6f0, shortlist_manager_predict_selling_club_response
 * 0x84af00 and shortlist_manager_passes_work_permit_check 0x84b180. Method and checks:
 * docs/research/2026-12-06-native-score.md.
 *
 * Every callee outside the set runs recompiled (nx_call) with the original's esp, ecx and arguments, among them
 * set_to_desired_contract 0x85fc50, Finance::get_max_wage 0x5968d0, the transfer offer object 0x8e5680, 0x8e5d60,
 * 0x8be300 and 0x8e5710, and the contract writers 0x4cc490 and 0x4cda70. update_staff_status 0x843e10 is called
 * through c_00843e10. The functions give the original's whole eax: where the original leaves the upper bytes of a
 * register under al, the code below follows that register (comments "eax:").
 *
 * 0x84b180 passes_work_permit_check, stdcall (player, -, club) ret 0xc. Reads player +0x1a, +0x1e, +0x22, +0x24,
 *   club +0x53, nation +0x76, [0xde1f54]. Writes nothing. The upper bytes of eax at 0x84b18e are those of the
 *   caller's eax (cpu.eax at the entry: the adapter or the wrapper leaves it).
 * 0x84b6f0 is_compensation_deal, stdcall (slot, contract, buyer, out_fee) ret 0x10. Reads contract +0x00 and +0x49,
 *   the staff record +0x52, slot +0x03 and +0x0b, [0xae23bc], [0xde1f54]. Writes [out_fee] (0 first, then the fee
 *   of 0x8d0780).
 * 0x84af00 predict_selling_club_response, stdcall (seller, player, offer lo, offer hi, buyer, asking lo, asking hi,
 *   loan) ret 0x20. Reads the contract of 0x4cf5f0 (+0x35, +0x3d, +0x49, +0x4f), seller +0xcf and +0x1db, player
 *   +0x52 and +0x61 (+0x0b, +0x0f), buyer +0x80, [0x9cf6e8], [0xb63c98], [0xae1050]. Writes nothing (the x87
 *   status word of its compares, as the original).
 * 0x84a020 make_club_bids, thiscall (club) ret 4. Reads this +0xdc (9-byte rows by club id: +0 the 40 slots of
 *   0x25 bytes, +4, +8), each slot (+0x00 position, +0x01, +0x07, +0x0b fee, +0x0f player, +0x13 player, +0x17
 *   bid, +0x24 flags), club +0x00, +0x53, +0x57, +0x64, +0x80, +0xd3, +0x19f.., +0x1b3.., +0x1cf.., the staff,
 *   club, link and contract tables, [0xae2378], [0xadadfc], [0x9cf300], [0xae2a38], [0xb63c98], [0xb63d28],
 *   [0xde1f54]. Writes [0xae1080] (the contract of 0x4cf5a0 at 0x84a1be, 0x84a402, 0x84a567, 0x84a5aa, 0x84a76f,
 *   0x84aa46, 0x84aa75), slot +0x24 bit 5 cleared (0x84a6db) and slot +0x17 (0x84a9c2, 0x84ab69). On the stack
 *   (read by callees): the date at esp + 0x3c, the objects at esp + 0x44, + 0x88 and + 0xd8, the word at esp + 0x2e
 *   and the pointer at esp + 0x34 of its frame. The SEH frame at fs:[0] and the state at esp + 0x130 are left out:
 *   the original puts fs:[0] back and an unwinding stops native code (nx_call). */
#include "native.h"
#include "market_par.h"

#pragma clang fp contract(off)

NATIVE_IMPL(0084a020);
NATIVE_IMPL(0084b6f0);
NATIVE_IMPL(0084af00);
NATIVE_IMPL(0084b180);

void f_008c7950(void);
void f_00868210(void);
void f_008d0780(void);
void f_008d0a70(void);
void f_00867d30(void);
void f_004d42d0(void);
void f_00867b50(void);
void f_004d1600(void);
void f_005444a0(void);
void f_0085e410(void);
void f_0053c590(void);
void f_008c5450(void);
void f_008ce990(void);
void f_008cdc90(void);
void f_008ced40(void);
void f_008cde70(void);
void f_0085fc50(void);
void f_005968d0(void);
void f_008e5680(void);
void f_008e5d60(void);
void f_008be300(void);
void f_004cc490(void);
void f_004cc9e0(void);
void f_004cda70(void);
void f_00944c94(void);
void f_008e5710(void);
void f_008d0040(void);
void f_00842740(void);

#define STAFF_TABLE 0xae23bcu
#define CLUB_TABLE 0xae23b4u
#define LINKS 0xae2d0cu
#define CONTRACTS 0xae1050u
#define LAST_CONTRACT 0xae1080u
#define TRANSFERS 0xde1f54u
#define HUMANS 0xb63c98u
#define INJURIES 0xb63d28u
#define FINANCES 0xae2a38u

static inline int32_t ft(double v) { return (int32_t)n_ftol(v); }
static inline uint32_t staff_rec(uint32_t id) { return NR32(STAFF_TABLE) + id * 0x6eu; }
static inline uint32_t club_of(uint32_t contract) { return NR32(CLUB_TABLE) + NR32(contract + 4) * 0x245u; }
/* The eax after fnstsw ax of the original: the upper half of the register and the status word with the x87 top as
 * the original has it there (the same as at the entry: every compare below pops what it loads). */
/* The kept registers ebx, esi, edi and ebp as the original has them at a call (see make_club_bids below). */
static inline void kept(uint32_t b, uint32_t s, uint32_t d, uint32_t p)
{
    cpu.ebx = b;
    cpu.esi = s;
    cpu.edi = d;
    cpu.ebp = p;
}
/* The return address and arguments that the original pushes for a call: a native callee does not write them, and
 * later game code reads such leftover stack bytes (open item 85). */
#define CALL_WORDS(sp_, ra_, ...) do {                                                                       \
        const uint32_t w_[] = {__VA_ARGS__};                                                               \
        NW32((sp_), (ra_));                                                                                \
        for (uint32_t i_ = 0; i_ < sizeof w_ / 4; i_++) NW32((sp_) + 4u + 4u * i_, w_[i_]);                \
    } while (0)

static inline uint32_t with_status(uint32_t eax) { return (eax & 0xffff0000u) | (fstatus() & 0xffffu); }

/* ---- 0x84b180 ---- */

static uint32_t permit_check(uint32_t sp, uint32_t player, uint32_t club, uint32_t eb, uint32_t ep)
{
    uint32_t nat = NR32(player + 0x1a);
    if (!nat) return cpu.eax & ~0xffu;                                     /* 0x84b18b..0x84b191 */
    uint32_t eax = NR32(club + 0x53);
    /* 0x84b19b..0x84b1b6: a nation with rule 0xe, a player of another nation and no EU passport (0x53d740). */
    if (NR8(eax + 0x76) == 0xe && nat != eax && NR32(player + 0x1e) != eax) {
        kept(eb, player, club, ep);                                        /* esi 0x84b181, edi 0x84b194 */
        CALL_WORDS(sp - 0x14u, 0x84b1b1u, player, eax);
        eax = c_0053d740(sp - 0x14u, 0x84b1b1u, nat, player, eax);
        if (!eax) {
            eax = NR32(player + 0x24);
            if (!eax && !NR8(player + 0x22)) return 0;                     /* 0x84b1bf..0x84b1ca */
            /* 0x84b1cd..0x84b1e5: the work permit test 0x8c7950 */
            const uint32_t a[5] = {player, NR32(club + 0x53), 0, 0, 0};
            kept(eb, player, club, ep);
            return nx_call(f_008c7950, sp - 0x20u, 0x84b1e3u, NR32(TRANSFERS), 5, a);
        }
    }
    return (eax & ~0xffu) | 1u;                                            /* 0x84b1e8 */
}

uint32_t n_0084b180(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t player, uint32_t a2, uint32_t club)
{
    (void)ra;
    (void)ecx;
    (void)a2;
    const uint32_t b = cpu.ebx, s = cpu.esi, d = cpu.edi, p = cpu.ebp;
    NW32(sp - 4u, s);                                                      /* 0x84b180: push esi */
    NW32(sp - 8u, d);                                                      /* 0x84b185: push edi */
    uint32_t r = permit_check(sp, player, club, b, p);
    kept(b, s, d, p);
    return r;
}

/* ---- 0x84b6f0 ---- */

/* ebx out (0x84b6f1), ebp slot (0x84b70a), esi contract (0x84b6f7), edi buyer (0x84b721) at every call. */
#define KEPT_6F0() kept(out, contract, buyer, slot)

/* A market worker offers one player to many clubs (market_clubs.c), and 0x842e10 asks this for each of a club's slots,
 * though the most of it is about the player: compensation_look answers for his contract once, and a club's fee is kept
 * for its other slots. The fee at out counts only when it is below 0 (0x84357f..0x843593). */
static CompensationLook look;
static uint32_t look_buyer, look_dear;
static const double comp_part[5] = {0, 0.5, 0.65, 0.8, 0.9};               /* 0x84b888 */
static const uint8_t comp_band[15] = {0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5, 5, 5, 5};   /* 0x84b8a0 */

static inline int over_part(uint32_t slot, uint32_t c)                     /* 0x84b802..0x84b86f */
{
    return (double)(int32_t)NR32(slot + 3) * comp_part[c] > (double)(int32_t)NR32(slot + 0xb);
}

CompensationLook compensation_look(uint32_t sp, uint32_t contract, uint32_t some_club)
{
    CompensationLook l = {contract, COMP_YES};
    if (!contract || NR8(contract + 0x49)) return l;
    const uint32_t person = staff_rec(NR32(contract));
    const uint32_t a[3] = {some_club, 0, 0};
    if (!nx_call(f_00868210, sp, 0x84b731u, contract, 3, a)) {             /* its fee does not look at the buyer */
        const uint32_t b[3] = {person, some_club, 0};
        if ((int32_t)nx_call(f_008d0780, sp, 0x84b756u, NR32(TRANSFERS), 3, b) >= (int32_t)NR32(person + 0x52)) l.kind = COMP_NO;
        return l;
    }
    l.kind = COMP_NO;
    if (!nx_call(f_008d0a70, sp, 0x84b79cu, NR32(TRANSFERS), 1, &person)) return l;
    const int32_t k = (int8_t)nx_call(f_00867d30, sp, 0x84b7ebu, contract, 0, NULL);
    if ((uint32_t)k <= 0xeu && comp_band[k]) l.kind = COMP_NO + comp_band[k];
    return l;
}

int compensation_never(const CompensationLook *l, uint32_t slot)
{
    return l->kind == COMP_NO || (l->kind > COMP_NO && l->kind < COMP_NO + 5u && !over_part(slot, l->kind - COMP_NO));
}

void compensation_use(const CompensationLook *l)
{
    look = l ? *l : (CompensationLook){0};
    look_buyer = 0;
}

static uint32_t compensation_looked(uint32_t sp, uint32_t slot, uint32_t contract, uint32_t buyer)
{
    if (look.kind == COMP_YES) return 1;
    if (compensation_never(&look, slot)) return 0;
    if (look_buyer != buyer) {
        const uint32_t person = staff_rec(NR32(contract)), b[3] = {person, buyer, 1};
        look_buyer = buyer;
        look_dear = (int32_t)nx_call(f_008d0780, sp - 0x20u, 0x84b7c7u, NR32(TRANSFERS), 3, b) > (int32_t)NR32(person + 0x52);
    }
    return !look_dear;
}

static uint32_t compensation_deal(uint32_t sp, uint32_t slot, uint32_t contract, uint32_t buyer, uint32_t out)
{
    NW32(out, 0);                                                          /* 0x84b6fe */
    if (look.contract && contract == look.contract) return compensation_looked(sp, slot, contract, buyer);
    if (!contract || !slot || NR8(contract + 0x49)) return 1;              /* 0x84b704..0x84b71b */
    {
        const uint32_t a[3] = {buyer, 0, 0};
        KEPT_6F0();
        if (!nx_call(f_00868210, sp - 0x20u, 0x84b731u, contract, 3, a)) {
            /* 0x84b735..0x84b77a: the fee of 0x8d0780 below the value at staff +0x52 */
            const uint32_t b[3] = {staff_rec(NR32(contract)), buyer, 0};
            KEPT_6F0();
            uint32_t fee = nx_call(f_008d0780, sp - 0x20u, 0x84b756u, NR32(TRANSFERS), 3, b);
            NW32(out, fee);
            return (int32_t)fee < (int32_t)NR32(staff_rec(NR32(contract)) + 0x52) ? 1u : 0u;
        }
    }
    /* 0x84b77d..0x84b7de */
    {
        const uint32_t a[1] = {staff_rec(NR32(contract))};
        KEPT_6F0();
        if (!nx_call(f_008d0a70, sp - 0x18u, 0x84b79cu, NR32(TRANSFERS), 1, a)) return 0;
    }
    const uint32_t b[3] = {staff_rec(NR32(contract)), buyer, 1};
    KEPT_6F0();
    uint32_t fee = nx_call(f_008d0780, sp - 0x20u, 0x84b7c7u, NR32(TRANSFERS), 3, b);
    NW32(out, fee);
    if ((int32_t)fee > (int32_t)NR32(staff_rec(NR32(contract)) + 0x52)) return 0;
    /* 0x84b7e4..0x84b7fb: the contract state 0x867d30, tables 0x84b8a0 (byte) and 0x84b888 */
    KEPT_6F0();
    int32_t k = (int8_t)nx_call(f_00867d30, sp - 0x14u, 0x84b7ebu, contract, 0, NULL);
    if ((uint32_t)k > 0xeu) return 0;
    uint8_t c = comp_band[k];
    if (c == 0) return 0;                                                  /* 0x84b871 */
    if (c == 5) return 1;                                                  /* 0x84b87a */
    /* 0x84b802..0x84b86f: fild [slot + 0xb]; fild [slot + 3]; fmul part; fcompp: 1 when above. */
    double b2 = (double)(int32_t)NR32(slot + 0xb), a2 = (double)(int32_t)NR32(slot + 3) * comp_part[c];
    fcompare(a2, b2);
    return a2 > b2 ? 1u : 0u;
}

uint32_t n_0084b6f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t slot, uint32_t contract, uint32_t buyer,
                    uint32_t out)
{
    (void)ra;
    (void)ecx;
    const uint32_t b = cpu.ebx, s = cpu.esi, d = cpu.edi, p = cpu.ebp;
    NW32(sp - 4u, b);                                                      /* 0x84b6f0..0x84b6fb: the pushes */
    NW32(sp - 8u, p);
    NW32(sp - 0xcu, s);
    NW32(sp - 0x10u, d);
    uint32_t r = compensation_deal(sp, slot, contract, buyer, out);
    kept(b, s, d, p);
    return r;
}

/* ---- 0x84af00 ---- */

/* ebx seller (0x84af07), ebp player (0x84af0c); esi and edi as noted at each call. */
static uint32_t predict_response(uint32_t sp, uint32_t seller, uint32_t player, uint32_t off_lo, uint32_t off_hi,
                                 uint32_t buyer, uint32_t ask_lo, uint32_t ask_hi, uint32_t loan, uint32_t es,
                                 uint32_t ed)
{
    kept(seller, es, ed, player);
    CALL_WORDS(sp - 0x1cu, 0x84af19u, player, seller);
    const uint32_t con = c_004cf5f0(sp - 0x1cu, 0x84af19u, NR32(CONTRACTS), player, seller);
    uint32_t eax = con;
    if (!seller) return eax & ~0xffu;                                       /* 0x84af1d */
    if (con && NR8(con + 0x49)) return eax & ~0xffu;                        /* 0x84af23..0x84af2c */
    if (NR32(seller + 0xcf) == player) return (eax & ~0xffu) | 2u;          /* 0x84af32..0x84af40 */
    if (!con || (NR8(con + 0x35) & 0x3f) != 2) return (uint8_t)loan ? 2u : 0u;   /* 0x84b162..0x84b171 */
    if ((uint8_t)loan) {
        /* 0x84af6d..0x84b022: a loan. */
        kept(seller, es, con, player);                                     /* edi 0x84af1b */
        CALL_WORDS(sp - 0x28u, 0x84af72u, seller, 0, 1, 0, 0);
        eax = c_00600a50(sp - 0x28u, 0x84af72u, 0, seller, 0, 1, 0, 0);
        if (eax) return eax & ~0xffu;
        /* 0x84af77: the holiday loan test of the recompiled code (tools/recomp/original_faults.py,
         * rt_holiday_loan): 1 the answer 2 at 0x84b162 (the loan byte is 1), 2 the answer 0 at 0x84b174 (eax 0). */
        const uint32_t esp0 = cpu.esp;
        cpu.esp = sp - 0x10u;                                                /* the esp at 0x84af77 */
        const uint32_t hl = rt_holiday_loan(seller, con);
        if (rt_unwinding) native_fatal(0x84af77u, "an unwinding passed native code");
        cpu.esp = esp0;
        kept(seller, es, con, player);
        if (hl == 1u) return 2u;
        if (hl == 2u) return 0u;
        CALL_WORDS(sp - 0x1cu, 0x84af84u, player, 0);
        eax = c_00544590(sp - 0x1cu, 0x84af84u, 0, player, 0);
        if (eax) {
            int32_t f1 = (int16_t)NR16(NR32(player + 0x61) + 0xb);
            NW32(sp + 0x20u, (uint32_t)(int32_t)(int16_t)NR16(buyer + 0x80));   /* 0x84af9d, 0x84afa5: scratch */
            double a = (double)(int16_t)NR16(buyer + 0x80) * 1.25, b = (double)f1;
            fcompare(a, b);
            eax = with_status((uint32_t)f1);
            if (a > b) return eax & ~0xffu;                                 /* 0x84afba */
        }
        /* 0x84afc0..0x84afd4 */
        uint8_t k = NR8(con + 0x4f) & 0xf0;
        if (k != 0x60 && k != 0x70) {
            eax = (eax & ~0xffu) | k;
            uint32_t p = NR32(player + 0x61);
            eax = p;
            if (NR8(p + 0xf) != 0x14) return (eax & ~0xffu) | 2u;
        }
        /* 0x84afd6..0x84b016 */
        int32_t f1 = (int16_t)NR16(NR32(player + 0x61) + 0xb);
        NW32(sp + 0x20u, (uint32_t)(int32_t)(int16_t)NR16(buyer + 0x80));       /* 0x84afe4, 0x84afec: scratch */
        double b = (double)f1 * 0.75, a = (double)(int16_t)NR16(buyer + 0x80);
        fcompare(a, b);
        eax = with_status((uint32_t)f1);
        if (!(a > b)) return (eax & ~0xffu) | 2u;
        if ((int8_t)NR8(con + 0x3d) >= (int8_t)0xce) return (eax & ~0xffu) | 2u;
        eax = NR32(0x9cf6e8u);
        if (NR32(seller + 0x1db) != eax) return eax & ~0xffu;
        return (eax & ~0xffu) | 2u;
    }
    /* 0x84b025..0x84b0e7: a transfer. The price. */
    uint32_t price, s30 = 0;
    int have30 = 0;
    kept(seller, es, con, player);
    CALL_WORDS(sp - 0x28u, 0x84b02au, seller, 0, 1, 0, 0);
    eax = c_00600a50(sp - 0x28u, 0x84b02au, 0, seller, 0, 1, 0, 0);
    if (eax) {
        const uint32_t a[3] = {seller, buyer, player};
        uint32_t v = nx_call(f_004d42d0, sp - 0x20u, 0x84b043u, NR32(CONTRACTS), 3, a);
        price = (uint32_t)ft((double)(int32_t)v * 0.8);
        s30 = price;
        NW32(sp + 0x20u, s30);                     /* [esp + 0x30], the argument slot of loan: 0x84b043, 0x84b05a */
        have30 = 1;
        kept(seller, price, con, player);                                  /* esi 0x84b056 */
        eax = nx_call(f_00867b50, sp - 0x14u, 0x84b063u, con, 0, NULL);
        if (!eax) {
            CALL_WORDS(sp - 0x18u, 0x84b071u, seller);
            uint32_t m = c_0053ca90(sp - 0x18u, 0x84b071u, 0, seller);
            CALL_WORDS(sp - 0x18u, 0x84b080u, m);
            eax = c_005fd210(sp - 0x18u, 0x84b080u, NR32(HUMANS), m);
            if (eax) {
                CALL_WORDS(sp - 0x18u, 0x84b08au, seller);
                m = c_0053ca90(sp - 0x18u, 0x84b08au, 0, seller);
                CALL_WORDS(sp - 0x1cu, 0x84b09bu, 0, m);
                int32_t o = (int8_t)c_005fea50(sp - 0x1cu, 0x84b09bu, NR32(HUMANS), 0, m);
                if (o == 1) return 2;                                      /* 0x84b09f: eax 0, al 2 */
                eax = (uint32_t)(o - 1);
                if (o == 2) {
                    price = NR32(player + 0x52);                           /* 0x84b0a8 */
                    s30 = price;
                    NW32(sp + 0x20u, s30);                                 /* 0x84b0e7 */
                }
            }
        }
    } else {
        /* 0x84b02f: the holiday test of the recompiled code (tools/recomp/original_faults.py, rt_holiday_predict):
         * 1 the answer 2 at 0x84b01c (eax 0), 2 the asking price (staff +0x52) as the price at 0x84b0e7. */
        const uint32_t esp0 = cpu.esp;
        cpu.esp = sp - 0x10u;                                                /* the esp at 0x84b02f */
        const uint32_t hp = rt_holiday_predict(seller, con, player);
        if (rt_unwinding) native_fatal(0x84b02fu, "an unwinding passed native code");
        cpu.esp = esp0;
        if (hp == 1u) return 2u;
        int64_t ask = (int64_t)(((uint64_t)ask_hi << 32) | ask_lo);
        if (hp == 2u)
            price = NR32(player + 0x52);
        else if (ask >= 0)
            price = ask_lo;
        else if (!NR32(player + 0x61))
            price = NR32(player + 0x52);
        else {
            const uint32_t a[6] = {seller, buyer, player, 0, 1, 1};
            kept(seller, ask_lo, con, player);                             /* esi 0x84b0b1 */
            price = nx_call(f_004d1600, sp - 0x2cu, 0x84b0e5u, NR32(CONTRACTS), 6, a);
        }
        s30 = price;
        have30 = 1;
        NW32(sp + 0x20u, s30);                                             /* 0x84b0e7 */
    }
    if (!have30) native_fatal(0x84b0ebu, "no price");
    /* 0x84b0eb..0x84b0fc: an offer at or above the price: 0. */
    const int64_t offer = (int64_t)(((uint64_t)off_hi << 32) | off_lo);
    if (offer >= (int64_t)(int32_t)price) return price & ~0xffu;
    /* 0x84b0fe..0x84b13b */
    kept(seller, price, off_hi, player);                                   /* esi 0x84b0e7, edi 0x84b0eb */
    CALL_WORDS(sp - 0x28u, 0x84b10cu, seller, 0, 1, 0, 0);
    eax = c_00600a50(sp - 0x28u, 0x84b10cu, 0, seller, 0, 1, 0, 0);
    if (eax) {
        eax = price - 0x16e360u;
        if ((int64_t)(int32_t)eax < offer) {
            const uint32_t a[2] = {player, 0};
            eax = nx_call(f_005444a0, sp - 0x1cu, 0x84b12eu, cpu.ecx, 2, a);
            if (eax) return (eax & ~0xffu) | 1u;
        }
    }
    /* 0x84b13e..0x84b15f: fild qword offer; fild s30; fmul 0.714...; fcompp: 2 when above, else 1. */
    double b = (double)offer, a = (double)(int32_t)s30 * 0.7142857142857143;
    fcompare(a, b);
    eax = with_status(eax);
    return (eax & ~0xffu) | (a > b ? 2u : 1u);
}

uint32_t n_0084af00(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t seller, uint32_t player, uint32_t off_lo,
                    uint32_t off_hi, uint32_t buyer, uint32_t ask_lo, uint32_t ask_hi, uint32_t loan)
{
    (void)ra;
    (void)ecx;
    const uint32_t b = cpu.ebx, s = cpu.esi, d = cpu.edi, p = cpu.ebp;
    NW32(sp - 4u, b);                                                      /* 0x84af06..0x84af11: the pushes */
    NW32(sp - 8u, p);
    NW32(sp - 0xcu, s);
    NW32(sp - 0x10u, d);
    uint32_t r = predict_response(sp, seller, player, off_lo, off_hi, buyer, ask_lo, ask_hi, loan, s, d);
    kept(b, s, d, p);
    return r;
}

/* ---- 0x84a020 ---- */

/* The kept registers at each call, as the original has them there (rb ebx, rs esi, rd edi, ebp the frame at
 * sp - 4): a recompiled callee pushes them, and later code of the game reads such leftover stack bytes (open
 * item 85), so the callees see the original's values. */
#define SYNC() (cpu.ebx = rb, cpu.esi = rs, cpu.edi = rd, cpu.ebp = sp - 4u)

static uint32_t make_club_bids(uint32_t sp, uint32_t ecx, uint32_t club)
{
    const uint32_t self = ecx;
    uint32_t rb = cpu.ebx, rs = cpu.esi, rd = self;            /* 0x84a044: mov edi, ecx */
    const uint32_t al8 = (sp - 4u) & ~7u;                      /* esp after push ebp; and esp, -8 (0x84a020..0x84a023) */
    const uint32_t body = al8 - 0x134u;                        /* after the SEH pushes, sub 0x11c and three pushes */
    uint32_t eax;
    /* 0x84a046..0x84a056: the date in a week, at esp + 0x3c */
    SYNC();
    c_0054c5b0(body - 0xcu, 0x84a05bu, 0xae2c90u, body + 0x3cu, 7);
    SYNC();
    NW32(al8 - 4u, 0);                                         /* 0x84a062: the SEH state */
    nx_call(f_0085e410, body - 4u, 0x84a072u, body + 0xd8u, 0, NULL);
    NW32(al8 - 4u, 1);                                         /* 0x84a075 */
    rb = club;                                                 /* 0x84a072 */
    /* 0x84a07d..0x84a0e9 */
    SYNC();
    eax = c_0053b900(body - 8u, 0x84a083u, 0, club);
    if (eax) return eax;
    SYNC();
    eax = c_00600a50(body - 0x18u, 0x84a099u, 0, club, 0, 1, 0, 0);
    if (eax) return eax;
    SYNC();
    eax = c_00600a50(body - 0x18u, 0x84a0b0u, 0, club, 1, 1, 0, 0);
    if (eax) {
        SYNC();
        uint32_t m = c_0053ca90(body - 8u, 0x84a0bdu, 0, club);
        SYNC();
        eax = c_005fd210(body - 8u, 0x84a0ccu, NR32(HUMANS), m);
        if (eax) {
            SYNC();
            m = c_0053ca90(body - 8u, 0x84a0d6u, 0, club);
            SYNC();
            eax = c_005fea50(body - 0xcu, 0x84a0e7u, NR32(HUMANS), 4, m);
            if ((uint8_t)eax == 1) return eax;
        }
    }
    /* 0x84a0ef..0x84a122 */
    const uint32_t row = NR32(club) * 9u + NR32(self + 0xdc);   /* [esp + 0x18] */
    rs = row;                                                  /* 0x84a0fc */
    if (NR8(row + 4) != 1 || NR8(row + 8) >= 0x64) return eax;
    SYNC();
    eax = c_005a0590(body - 8u, 0x84a120u, NR32(FINANCES), club);
    if (!eax) return eax;
    /* 0x84a128..0x84a14f: bids under way plus 0x53c590 */
    SYNC();
    uint32_t n = c_00844540(body - 0xcu, 0x84a132u, self, club, 0xb);
    {
        const uint32_t a[3] = {club, 0, 0};
        SYNC();
        eax = nx_call(f_0053c590, body - 0x10u, 0x84a140u, cpu.ecx, 3, a);
    }
    uint8_t cnt = (uint8_t)((uint8_t)n + (uint8_t)eax);       /* [esp + 0xf] */
    eax &= ~0xffu;
    for (uint32_t i = 0; i < 0x28; i++) {
        /* 0x84a159..0x84a17f */
        const uint32_t off = i * 0x25u;                         /* [esp + 0x1c] */
        uint32_t slot = NR32(row) + off;
        const int loan = NR8(slot) == 0xb;                     /* [esp + 0x38] */
        rs = row;                                              /* 0x84a155 */
        rd = (uint32_t)loan;                                   /* 0x84a177 */
        eax = (off & ~0xffu) | cnt;
        if ((int8_t)cnt >= 0x32 && loan) goto next;
        eax = NR32(slot + 0xf);
        if ((int32_t)eax <= -1 || NR32(slot + 0x17) != 0xffffffffu) goto next;
        {
            const uint32_t player = staff_rec(eax);
            rs = player;                                       /* 0x84a1b3 */
            /* 0x84a1b6..0x84a1e1 */
            SYNC();
            uint32_t c = c_004cf5a0(body - 8u, 0x84a1bcu, NR32(CONTRACTS), player);
            NW32(LAST_CONTRACT, c);
            eax = c ? club_of(c) : 0;
            if (eax == club) goto next;
            /* 0x84a1e7..0x84a288: a free place of the position at the club */
            if (!loan) {
                uint8_t t = NR8(NR32(row) + off);
                uint32_t base = 0, k = 0;
                if (t == 8) base = 0x19f, k = 5;
                else if (t == 9) base = 0x1b3, k = 7;
                else if (t == 0xa) base = 0x1cf, k = 3;
                if (k) {
                    uint32_t j = 0;
                    while (j < k && NR32(club + j * 4 + base)) j++;
                    eax = (row & ~0xffu) | j;
                    if (j == k) goto next;
                } else if (t == 6 || t == 7) {
                    eax = NR32(club + 0xd3);
                    if (eax) goto next;
                }
            }
            /* 0x84a28e..0x84a2e2 */
            eax = NR32(LINKS);
            if ((NR8(NR32(player) * 0x4fu + eax + 0xb) & 0x30) && loan) goto next;
            SYNC();
            eax = c_008cca10(body - 0xcu, 0x84a2bau, NR32(TRANSFERS), player, 0);
            if (eax) goto next;
            {
                const uint32_t a[2] = {player, 0};
                SYNC();
                eax = nx_call(f_008c5450, body - 0xcu, 0x84a2cfu, NR32(TRANSFERS), 2, a);
            }
            if (eax) goto next;
            eax = NR32(player + 0x24);
            if (eax && NR8(player + 0x28) == 5) goto next;
            /* 0x84a2e8..0x84a2fb */
            slot = NR32(row) + off;
            eax = slot;
            if (NR8(slot + 0x24) & 1) {
                /* ---- 0x84aa05: the slot of a loan out ---- */
                uint32_t cn = NR32(club + 0x53);
                eax = cn;
                if (cn) {
                    eax = NR32(0x9cf300u);
                    if (NR32(cn) == eax && NR8(club + 0x64) == 3) goto next;
                }
                {
                    const uint32_t a[3] = {club, player, 0};
                    SYNC();
                    eax = nx_call(f_008d0040, body - 0x10u, 0x84aa30u, NR32(TRANSFERS), 3, a);
                }
                if (!eax) goto next;
                SYNC();
                c = c_004cf5a0(body - 8u, 0x84aa44u, NR32(CONTRACTS), player);
                NW32(LAST_CONTRACT, c);
                if (c && club_of(c)) {
                    SYNC();
                    c = c_004cf5a0(body - 8u, 0x84aa73u, NR32(CONTRACTS), player);
                    NW32(LAST_CONTRACT, c);
                    SYNC();
                    eax = c_00600a50(body - 0x18u, 0x84aaa4u, 0, c ? club_of(c) : 0, 0, 1, 0, 0);
                    if (eax) {
                        SYNC();
                        eax = c_004cf5a0(body - 8u, 0x84aab7u, NR32(CONTRACTS), player);
                        if (!(NR8(eax + 0x4e) & 2)) goto next;
                    }
                }
                {
                    const uint32_t a[2] = {player, club};
                    SYNC();
                    eax = nx_call(f_008cdc90, body - 0xcu, 0x84aaceu, NR32(TRANSFERS), 2, a);
                }
                if (eax) goto next;
                SYNC();
                eax = c_008c5e40(body - 0xcu, 0x84aae3u, NR32(TRANSFERS), player, 0);
                if (eax) goto next;
                /* 0x84aaeb..0x84ab50: two random tests */
                int32_t rep = (int16_t)NR16(club + 0x80);
                SYNC();
                int32_t r1 = (int32_t)c_0090cfc0(body - 8u, 0x84ab09u, (uint32_t)rep, (uint32_t)(rep / 10)); /* ecx 0x84aaeb */
                rd = (uint32_t)r1;                             /* 0x84ab0d */
                SYNC();
                int32_t r2 = (int32_t)c_0090cfc0(body - 0xcu, 0x84ab1fu, NR32(NR32(row) + off + 0xb), NR32(NR32(row) + off + 0xb)); /* ecx 0x84ab15 */
                if (r2 <= r1) {
                    SYNC();
                    r1 = (int32_t)c_0090cfc0(body - 8u, 0x84ab35u, NR32(NR32(row) + off + 0xb), (uint32_t)((int16_t)NR16(club + 0x80) * 2)); /* ecx as at 0x84ab15 (random keeps ecx) */
                    rd = (uint32_t)r1;                         /* 0x84ab39 */
                    SYNC();
                    r2 = (int32_t)c_0090cfc0(body - 0xcu, 0x84ab4bu, NR32(row), NR32(NR32(row) + off + 0xb)); /* ecx 0x84ab3f */
                    eax = (uint32_t)r2;
                    if (r2 <= r1) goto next;
                }
                /* 0x84ab52..0x84ab94 */
                rd = self;
                {
                    const uint32_t a[2] = {player, club};
                    SYNC();
                    uint32_t v = nx_call(f_00842740, body - 0xcu, 0x84ab5fu, self, 2, a);
                    NW32(NR32(row) + off + 0x17, v);
                }
                slot = NR32(row) + off;
                eax = slot;
                if ((int32_t)NR32(slot + 0x17) > -1) {
                    cnt++;
                    goto next;
                }
                eax = (slot & ~0xffu) | (NR8(slot) != 0xb);
                SYNC();
                eax = c_00843e10(body - 0x14u, 0x84ab99u, self, player, club, 1, eax);
                goto next;
            }
            /* 0x84a301..0x84a358 */
            if ((int16_t)NR16(slot + 1) <= -1 && loan) goto next;
            {
                const uint32_t a[4] = {player, club, body + 0x2eu, 0};
                SYNC();
                eax = nx_call(f_008ce990, body - 0x14u, 0x84a324u, NR32(TRANSFERS), 4, a);
            }
            if (!eax && NR16(body + 0x2eu) != 9) goto next;
            {
                const uint32_t a[2] = {player, club};
                SYNC();
                eax = nx_call(f_008cdc90, body - 0xcu, 0x84a341u, NR32(TRANSFERS), 2, a);
            }
            if (eax) goto next;
            SYNC();
            eax = c_008c5e40(body - 0xcu, 0x84a356u, NR32(TRANSFERS), player, 0);
            if (eax) goto next;
            /* 0x84a35e..0x84a3dd: the most the club pays, [esp + 0x10] */
            slot = NR32(row) + off;
            rd = slot;                                         /* 0x84a368 */
            uint32_t fee = NR32(slot + 0xb);
            if (NR8(slot + 0x24) & 0x20) {
                fee <<= 1;
                if ((int32_t)fee <= 0x4e20) fee = 0x4e20;
            }
            uint32_t s10 = fee;
            {
                uint32_t c57 = NR32(club + 0x57);
                if (c57) {
                    int32_t x = (int32_t)NR32(c57);
                    if (x > -1 && x < (int32_t)NR32(0xae2378u) && NR32(NR32(0xadadfcu) + (uint32_t)x * 4u)) {
                        if ((int16_t)NR16(club + 0x80) > 0x128e) {
                            if ((int8_t)cnt < 0x19) s10 = fee * 3u;
                            else if ((int8_t)cnt < 0x23) s10 = fee * 2u;
                        } else if ((int8_t)cnt < 0x19)
                            s10 = fee * 2u;
                    }
                }
            }
            /* 0x84a3e1..0x84a555: an exchange: the other player's value, injury and age */
            if ((int32_t)NR32(slot + 0x13) > -1 && NR8(slot) == 0xb) {
                SYNC();
                c = c_004cf5a0(body - 8u, 0x84a400u, NR32(CONTRACTS), player);
                NW32(LAST_CONTRACT, c);
                {
                    const uint32_t a[6] = {club, body + 0x3cu, player, c ? club_of(c) : 0, 1, body + 0x2eu};
                    SYNC();
                    eax = nx_call(f_008ced40, body - 0x1cu, 0x84a43du, NR32(TRANSFERS), 6, a);
                }
                if (!eax && NR16(body + 0x2eu) != 9) {
                    int32_t v = (int32_t)NR32(NR32(row) + off + 0xb);
                    if (v <= 0x2710) v = 0x2710;
                    s10 += (uint32_t)v;
                }
                const uint32_t other = staff_rec(NR32(NR32(row) + off + 0x13));
                rd = other;                                    /* 0x84a489 */
                SYNC();
                if (c_0062ed70(body - 8u, 0x84a492u, NR32(INJURIES), other)) {
                    SYNC();
                    uint32_t j1 = c_0062ed70(body - 8u, 0x84a4a2u, NR32(INJURIES), other);
                    int32_t d1 = (int16_t)NR16(j1 + 0x2c);
                    rb = (uint32_t)d1;                         /* 0x84a4a9 */
                    SYNC();
                    uint32_t j2 = c_0062ed70(body - 8u, 0x84a4b2u, NR32(INJURIES), other);
                    int32_t prod = d1 * (int16_t)NR16(j2 + 0x2c);
                    rb = club;                                 /* 0x84a4bd */
                    int32_t q = (int16_t)NR16(club + 0x80) / 500;           /* 0x84a4c0..0x84a4da */
                    s10 += (uint32_t)(prod * q);
                }
                uint32_t np = NR32(other + 0x61);
                if (np) {
                    double t = (double)(int8_t)NR8(np + 0x45) * 0.03333333333333333;
                    t = 1.5 - t;
                    s10 += (uint32_t)ft(t * (double)(int32_t)s10);
                }
                {
                    const uint32_t a[2] = {other, 0};
                    SYNC();
                    eax = nx_call(f_008cde70, body - 0xcu, 0x84a523u, NR32(TRANSFERS), 2, a);
                }
                if (eax) {
                    double t = (double)(int32_t)NR32(NR32(row) + off + 0xb) * 1.5;
                    fcompare(t, 10000.0);
                    if (!(t > 10000.0)) t = 10000.0;
                    s10 += (uint32_t)ft(t);
                }
            }
            /* 0x84a559..0x84a691: a loan of a player of the computer, or one of the club: the wage test */
            SYNC();
            c = c_004cf5a0(body - 8u, 0x84a565u, NR32(CONTRACTS), player);
            NW32(LAST_CONTRACT, c);
            eax = c;
            if (c && (eax = club_of(c)) != 0 && loan) {
                SYNC();
                c = c_004cf5a0(body - 8u, 0x84a5a8u, NR32(CONTRACTS), player);
                NW32(LAST_CONTRACT, c);
                SYNC();
                eax = c_00600a50(body - 0x18u, 0x84a5d9u, 0, c ? club_of(c) : 0, 0, 1, 0, 0);
                if (eax || NR32(player + 0x39) == club) {
                    SYNC();
                    nx_call(f_0085e410, body - 4u, 0x84a5f5u, body + 0x88u, 0, NULL);
                    NW32(al8 - 4u, 2);                         /* 0x84a603 */
                    rd = row;                                  /* 0x84a5f5 */
                    slot = NR32(row) + off;
                    const uint32_t edx = (cpu.edx & ~0xffu) | NR8(slot);
                    eax = (slot & ~0xffu) | ((NR8(slot + 0x24) >> 1) & 0xfu);
                    const uint32_t a[7] = {player, club, 0xffffffffu, eax, edx, 0, 0};
                    SYNC();
                    uint32_t v = nx_call(f_0085fc50, body - 0x20u, 0x84a628u, body + 0x88u, 7, a);
                    /* 0x84a628..0x84a645: fild; fcomp 0.0; equal: next */
                    fcompare((double)(int32_t)v, 0.0);
                    eax = with_status(v);
                    if ((int32_t)v == 0) {
                        NW32(al8 - 4u, 1);                     /* 0x84a63d */
                        goto next;
                    }
                    eax = (eax & ~0xffu) | ((NR8(NR32(row) + off + 0x24) >> 1) & 0xfu);
                    SYNC();
                    uint32_t fin = c_005a0590(body - 0x10u, 0x84a666u, NR32(FINANCES), club);
                    const uint32_t b[2] = {player, eax};
                    SYNC();
                    uint32_t w = nx_call(f_005968d0, body - 0xcu, 0x84a66du, fin, 2, b);
                    NW32(al8 - 4u, 1);                         /* 0x84a678 */
                    /* 0x84a66d..0x84a691: fild [esp + 0x94]; fild wage; fmul 1.3; fcompp: below: next */
                    double b2 = (double)(int32_t)NR32(body + 0x94u), a2 = (double)(int32_t)w * 1.3;
                    fcompare(a2, b2);
                    eax = with_status(w);
                    if (a2 < b2) goto next;
                }
            }
            /* 0x84a697..0x84a6bc: two random draws */
            {
                SYNC();
                uint32_t r1 = c_0090cfc0(body - 8u, 0x84a6abu, (uint32_t)(int32_t)(int16_t)NR16(club + 0x80), (uint32_t)((int16_t)NR16(club + 0x80) * 2 + 0x3e8)); /* ecx 0x84a697 */
                rd = r1;                                       /* 0x84a6ab */
                SYNC();
                eax = c_0090cfc0(body - 0xcu, 0x84a6b7u, (uint32_t)(int32_t)(int16_t)NR16(club + 0x80), s10); /* ecx kept */
                if ((int32_t)eax <= (int32_t)r1) goto next;
            }
            /* 0x84a6c2..0x84a715: the offer */
            slot = NR32(row) + off;
            rd = off;                                          /* 0x84a6c6 */
            NW8(slot + 0x24, NR8(slot + 0x24) & 0xdf);
            SYNC();
            nx_call(f_008e5680, body - 4u, 0x84a6e2u, body + 0x44u, 0, NULL);
            NW32(al8 - 4u, 3);                                 /* 0x84a6f2 */
            NW32(body + 0x34u, 0);
            {
                slot = NR32(row) + off;
                const uint32_t a[6] = {player, club, slot, NR32(slot + 7), 0, body + 0x34u};
                SYNC();
                eax = nx_call(f_008e5d60, body - 0x1cu, 0x84a713u, body + 0x44u, 6, a);
            }
            if (!eax) {
                /* 0x84a9d4..0x84a9ea */
                eax = NR8(NR32(row) + off) != 0xb;
                SYNC();
                eax = c_00843e10(body - 0x14u, 0x84a9efu, self, player, club, 1, eax);
            } else {
                {
                    const uint32_t a[2] = {body + 0x44u, 0};
                    SYNC();
                    nx_call(f_008be300, body - 0xcu, 0x84a72du, NR32(TRANSFERS), 2, a);
                }
                uint32_t p = NR32(body + 0x34u);
                if (p) {
                    /* 0x84a739..0x84a75c: the contract offer 0x4cc490 */
                    const uint32_t edx = (NR32(row) & ~0xffu) | NR8(NR32(row) + off);
                    const uint32_t a[7] = {p, NR32(body + 0x64u), NR32(body + 0x68u), edx, 0, 1, 0};
                    SYNC();
                    nx_call(f_004cc490, body - 0x20u, 0x84a761u, NR32(CONTRACTS), 7, a);
                    SYNC();
                    c = c_004cf5a0(body - 8u, 0x84a76du, NR32(CONTRACTS), player);
                    NW32(LAST_CONTRACT, c);
                    uint32_t pc = c ? club_of(c) : 0;
                    if (c) rd = pc;                            /* 0x84a78d */
                    SYNC();
                    if (c && pc && !c_00600a50(body - 0x18u, 0x84a7a6u, 0, pc, 0, 1, 0, 0)) {
                        const uint32_t b[2] = {NR32(player), NR32(pc)};
                        SYNC();
                        if (!nx_call(f_004cc9e0, body - 0xcu, 0x84a7c2u, NR32(CONTRACTS), 2, b)) {
                            SYNC();
                            uint32_t k = c_004cf5f0(body - 0xcu, 0x84a7d7u, NR32(CONTRACTS), player, pc);
                            if (k) {
                                int32_t t = (int32_t)(NR8(k + 0x4f) >> 4) - 1;
                                if (t >= 0 && t <= 4) {
                                    uint32_t ra2 = t <= 1 ? 0x84a808u : 0x84a8deu;
                                    SYNC();
                                    if (c_00849ce0(body - 0x14u, ra2, self, pc, player, 0, 0)) {
                                        int32_t rep = (int16_t)NR16(club + 0x80);
                                        uint32_t d = NR8(NR32(LINKS) + NR32(player) * 0x4fu + 0xb) & 0xfu;
                                        double v;
                                        if (t <= 1) {
                                            /* 0x84a810..0x84a8ca: clamp(d / 10 + rep / max(rep, 1), 1.0, 1.4) */
                                            int32_t s10b = rep < 1 ? 1 : rep;
                                            double x = (double)d * 0.1;
                                            v = (double)rep / (double)s10b;
                                            v = x + v;
                                            fcompare(1.0, v);
                                            if (!(1.0 <= v)) v = 1.0;
                                            else {
                                                fcompare(1.4, v);
                                                if (1.4 < v) v = 1.4;
                                            }
                                        } else {
                                            /* 0x84a8e6..0x84a985: clamp(d / 10 + rep / max(2 rep, 1) + 0.5, 1.0, 1.2) */
                                            int32_t s10b = rep * 2 >= 1 ? rep * 2 : 1;
                                            double x = (double)d * 0.1;
                                            v = (double)rep / (double)s10b;
                                            v = x + v;
                                            v = v + 0.5;
                                            fcompare(1.0, v);
                                            if (!(1.0 <= v)) v = 1.0;
                                            else {
                                                fcompare(1.2, v);
                                                if (1.2 < v) v = 1.2;
                                            }
                                        }
                                        uint64_t bits;
                                        memcpy(&bits, &v, 8);
                                        const uint32_t a[7] = {player, 0, 0, 0xffffffffu, (uint32_t)bits,
                                                               (uint32_t)(bits >> 32), 2};
                                        SYNC();
                                        nx_call(f_004cda70, body - 0x20u, 0x84a9a3u, NR32(CONTRACTS), 7, a);
                                    }
                                }
                            }
                        }
                    }
                    /* 0x84a9a3..0x84a9b1 */
                    p = NR32(body + 0x34u);
                    if (p) {
                        const uint32_t a[1] = {p};
                        SYNC();
                        nx_call(f_00944c94, body - 8u, 0x84a9b1u, cpu.ecx, 1, a);
                    }
                }
                /* 0x84a9b4..0x84a9d2 */
                NW32(NR32(row) + off + 0x17, NR32(body + 0x64u));
                eax = (uint32_t)loan;                          /* 0x84a9c6: mov eax, [esp + 0x38] */
                if (loan) cnt++;
            }
            /* 0x84a9ef..0x84aa00 */
            SYNC();
            NW32(al8 - 4u, 1);                                 /* 0x84a9f3 */
            eax = nx_call(f_008e5710, body - 4u, 0x84aa00u, body + 0x44u, 0, NULL);
        }
    next:
        eax = (eax & ~0xffu) | ((i + 1) & 0xffu);
    }
    return eax;
}

uint32_t n_0084a020(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club)
{
    (void)ra;
    const uint32_t b = cpu.ebx, s = cpu.esi, d = cpu.edi, p = cpu.ebp;
    /* 0x84a020..0x84a043: push ebp; the SEH record (state -1, handler 0x9625a9, the old head) and fs:[0] at it
     * (callees read the head: the destructor 0x8e5710 returns it in eax); push ebx, esi, edi. */
    const uint32_t al8 = (sp - 4u) & ~7u, body = al8 - 0x134u, head = NR32(RT_FS_BASE);
    NW32(sp - 4u, p);
    NW32(al8 - 4u, 0xffffffffu);
    NW32(al8 - 8u, 0x9625a9u);
    NW32(al8 - 0xcu, head);
    NW32(RT_FS_BASE, al8 - 0xcu);
    NW32(body + 8u, b);
    NW32(body + 4u, s);
    NW32(body, d);
    uint32_t r = make_club_bids(sp, ecx, club);
    NW32(RT_FS_BASE, head);                                    /* 0x84abb4 */
    cpu.ebx = b;                                               /* 0x84abb2..0x84abbe: the pops */
    cpu.esi = s;
    cpu.edi = d;
    cpu.ebp = p;
    return r;
}
