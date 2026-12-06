/* Native Shortlist_Manager::staff_interest_in_joining_club 0x846920 (native.h, slice N-join, issue 76).
 *
 * thiscall (this, Staff *staff, Club *club, int check_wages, char mode, char squad_status, uint32_t *out_reasons),
 * ret 0x18, float result in st0 (here: double). 3829 instructions, translated block by block with the original's
 * addresses as labels (L_xxxxxx). The frame: ebp = sp - 4; esp = ebp & ~7 (A); the SEH record at A - 0xc; after
 * the sub 0xe4 and the pushes of ebx, esi and edi the frame base FR = A - 0xfc. "[FR + n]" below is the original's
 * [esp + n] at a point with no pushed arguments. A callee entered after k pushes has sp = FR - 4k - 4.
 *
 * Stack slots that stay in g_mem (a callee reads or writes them): the two Date objects at FR + 0x98 and FR + 0x90
 * (Date::Date 0x54a110, later Date arguments), the Date::sub_days result at FR + 0x44, and the others named where
 * they are used. All other locals are C variables. The SEH record (fs:[0]) is not written: the original restores
 * it before each return, and an unwinding through this function stops native code (nx_call).
 *
 * Reads of g_mem: the staff record (staff + 0x00 .. 0x6d), the staff's nation (staff + 0x61) and preferences
 * (staff + 0x69), the clubs (club + 0x00 .. 0x1df), club nations (+0x53), the contract records (get_contract), the
 * contract table [0xae2d0c] + id * 0x4f, the club table [0xae23b4], the date [0xae2c90], the nation ids
 * [0x9d0118], [0x9d011c], [0x9cf2ac], [0x9cf51c], [0x9cf360], [0x9cf6f8], the tables [0xae2d14], [0xae23d0], the
 * x87 constants of .rdata (0x967878 ..).
 * Writes of g_mem outside the stack: [0xae1080] (the contract of the staff, 0x846a58) and *out_reasons. All other
 * writes come from the callees. */
#include "native.h"

/* The x87 rounds each operation. Clang on arm64 fuses a * b + c into one fma by default (-ffp-contract=on), which
 * rounds once: switch that off for this file. */
#pragma STDC FP_CONTRACT OFF

NATIVE_IMPL(00846920);

static inline double K(uint32_t a) { return NRF64(a); }
static inline double KF(uint32_t a) { return (double)NRF32(a); }
/* fcom: C0 is set when st0 < src or unordered (the "test ah, 1" tests). */
static inline int x87_c0(double st0, double src) { return !(st0 >= src); }
/* "test ah, 0x41; jne": C0 or C3, i.e. not (st0 > src). */
static inline int x87_c0c3(double st0, double src) { return !(st0 > src); }
static inline void orw(uint32_t p, uint32_t bits) { NW32(p, NR32(p) | bits); }
static inline int32_t S8(uint32_t a) { return (int8_t)NR8(a); }
static inline int32_t S16(uint32_t a) { return (int16_t)NR16(a); }

/* Recompiled callees (not in the native set). */
void f_0054a110(void); /* Date::Date */
void f_0054cdb0(void); /* Date::days_since */
void f_004b02e0(void); /* comp_util_get_league_clash_type */
void f_004ca470(void); /* contract_manager_get_deserved_squad_status */
void f_004a4850(void); /* Comp_Stats::find_club_entry */
void f_005444a0(void); /* staff_is_transfer_listed */
void f_004cbb60(void); /* CONTRACT_MANAGER::get_squad_placement */
void f_00669bd0(void); /* key_nation_club_in_season */
void f_0085e410(void); /* STAFF_CONTRACT::STAFF_CONTRACT */
void f_00864550(void); /* STAFF_CONTRACT::default_staff_contract */
void f_005968d0(void); /* Finance::get_max_wage */

/* Own copies of four pure leaves (they read only; the slice N-job may add them to the set as well, so they stay static
 * here). Each takes (a, b) as the original's [esp + 4], [esp + 8].
 * 0x547d30 staff_dislikes_club(staff, club): [[staff + 0x65] + 0x10 / 0x14 / 0x18] == club.
 * 0x547d60 staff_favours_club(staff, club): [[staff + 0x65] + 0x4 / 0x8 / 0xc] == club.
 * 0x547810 (a, b): [[b + 0x65] + 0x1c / 0x20 / 0x24] == a.  0x547840 (a, b): [[b + 0x65] + 0x28 / 0x2c / 0x30] == a.
 * A null pointer in any operand gives 0. */
static inline uint32_t pref3(uint32_t owner, uint32_t v, uint32_t off)
{
    if (!owner || !v) return 0;
    uint32_t p = NR32(owner + 0x65u);
    if (!p) return 0;
    return NR32(p + off) == v || NR32(p + off + 4u) == v || NR32(p + off + 8u) == v;
}
static inline uint32_t j_547d30(uint32_t staff, uint32_t club) { return pref3(staff, club, 0x10u); }
static inline uint32_t j_547d60(uint32_t staff, uint32_t club) { return pref3(staff, club, 0x4u); }
static inline uint32_t j_547810(uint32_t a, uint32_t b) { return pref3(b, a, 0x1cu); }
static inline uint32_t j_547840(uint32_t a, uint32_t b) { return pref3(b, a, 0x28u); }

/* 0x84807d / 0x84818b: the distance between two cities (their x and y at + 0x23 and + 0x2b) times [0x96d1b8]. */
static inline double join_dist(uint32_t c1, uint32_t c2)
{
    double dy = NRF64(c1 + 0x2bu) - NRF64(c2 + 0x2bu);
    double dx = NRF64(c1 + 0x23u) - NRF64(c2 + 0x23u);
    return sqrt(dx * dx + dy * dy) * K(0x96d1b8u);
}

/* The stack image (the brief of 6 December, second round): the native code leaves the stack words that the original
 * leaves, because later code reads stack bytes below its esp that earlier calls left. Three parts:
 * - the frame FR .. FR + 0xff: a local copy fb, loaded from g_mem at the entry, written where the original writes
 *   its frame (I32 .. IF64 with the original's address in a comment), refreshed after a callee that writes into it
 *   (FB_SYNC), and written back at each return (RET);
 * - the words below FR: the arguments and return address of each call (PUT, nx_call), the _ftol frames (FT), and
 *   the callees' own words;
 * - the kept registers at each call (KS): a callee pushes them, so they are set to the original's ebx, esi, edi and
 *   ebp at that call. RET puts the caller's values back, as the original's pops do. */
static inline void fbw(uint8_t *fb, uint32_t o, const void *v, size_t n) { memcpy(fb + o, v, n); }
static inline void put_args(uint32_t sp, uint32_t ra, int k, const uint32_t *a)
{
    NW32(sp, ra);
    for (int i = 0; i < k; i++) NW32(sp + 4u + 4u * (uint32_t)i, a[i]);
}
/* _ftol 0x945640 called at esp B from site: its return address, the push of ebp, the two control words and the
 * fistp qword (0x945640..0x945659). */
static inline int64_t ftol_at(uint32_t B, uint32_t site, uint32_t ebp, double v)
{
    int64_t r = n_ftol64(v);
    NW32(B - 4u, site + 5u);
    NW32(B - 8u, ebp);
    NW16(B - 10u, fpu.cw);
    NW16(B - 12u, (uint16_t)(fpu.cw | 0x0c00u));
    NW32(B - 20u, (uint32_t)(uint64_t)r);
    NW32(B - 16u, (uint32_t)((uint64_t)r >> 32));
    return r;
}

static inline uint32_t nx2(RtFn f, uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    const uint32_t a[2] = {a1, a2};
    return nx_call(f, sp, ra, ecx, 2, a);
}

double n_00846920(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club, uint32_t a3, uint32_t a4,
                  uint32_t a5, uint32_t out)
{
    (void)ra;
    const uint32_t A = (sp - 4u) & ~7u, FR = A - 0xfcu, EBP = sp - 4u;
#define CSP(k) (FR - 4u * (k) - 4u)
    const uint32_t E_ebx = cpu.ebx, E_esi = cpu.esi, E_edi = cpu.edi, E_ebp = cpu.ebp;
    uint8_t fb[0x100];
    int dw = 0;                      /* 1 once [FR + 0xc] holds the score (0x846c92) */
    memcpy(fb, g_mem + FR, 0x100);
#define I32(o, v) do { uint32_t v_ = (uint32_t)(v); fbw(fb, (o), &v_, 4); } while (0)
#define I8(o, v) do { uint8_t v_ = (uint8_t)(v); fbw(fb, (o), &v_, 1); } while (0)
#define IF32(o, v) do { float v_ = (float)(v); fbw(fb, (o), &v_, 4); } while (0)
#define IF64(o, v) do { double v_ = (double)(v); fbw(fb, (o), &v_, 8); } while (0)
#define FB_SYNC(o, n) memcpy(fb + (o), g_mem + FR + (o), (n))
#define KS(b, s, d) (cpu.ebx = (b), cpu.esi = (s), cpu.edi = (d), cpu.ebp = EBP)
#define PUT(sp_, ra_, ...)                                                                                     \
    put_args((sp_), (ra_), (int)(sizeof((const uint32_t[]){__VA_ARGS__}) / 4), (const uint32_t[]){__VA_ARGS__})
#define FT(site, v) ftol_at(FR, (site), EBP, (v))
#define RET(x) do {                                                                                              \
        double r_ = (x);                                                                                         \
        if (dw) IF64(0xc, d0c);                                                                                  \
        memcpy(g_mem + FR, fb, 0x100);                                                                           \
        NW32(EBP, E_ebp);                                                                                        \
        NW32(RT_FS_BASE, E_fs);                                                                                  \
        cpu.ebx = E_ebx, cpu.esi = E_esi, cpu.edi = E_edi, cpu.ebp = E_ebp;                                      \
        return r_;                                                                                               \
    } while (0)
    uint32_t esi, edi, ebx, eax, edx;
    int32_t cxv;
    double d0c = 0;                  /* [FR + 0xc], the score */
    float f5c, f7c, f50;             /* [FR + 0x5c], [FR + 0x7c], [FR + 0x50] (fstp dword) */
    uint32_t d30, d3c, d64;          /* the contract's club, the contract, its flags [contract + 0x45] */
    int32_t d44 = 0;                 /* days since the contract date, later the squad status */
    uint8_t b1b, b1a = 0, b43 = 0, b57 = 0;
    uint32_t d78 = 0, d80 = 0;       /* [FR + 0x78], [FR + 0x80] */
    double d84 = 1.0;                /* [FR + 0x84] */
    int32_t d68 = 0;                 /* [FR + 0x68] */
    uint32_t d6c = 0;                /* [FR + 0x6c] as a dword (its low half after the qword stores) */
    uint32_t d1c = 0;                /* [FR + 0x1c] as written at 0x847ea2 */
    double q5c = 0;                  /* [FR + 0x5c] as a qword (0x848fb0, 0x84905d, 0x84962e, 0x849981) */
    uint8_t b56 = 0;                 /* [FR + 0x56] */
    uint32_t esi_t = 0;              /* the original's esi at 0x8497c5 */

    /* 0x846920..0x846973: the frame, two Date::Date at FR + 0x98 and FR + 0x90. */
    const uint32_t E_fs = NR32(RT_FS_BASE);
    I32(0xf0, E_fs);                                         /* 0x846926..0x846934: the SEH record, and fs:[0] */
    NW32(RT_FS_BASE, FR + 0xf0u);                            /* points at it: callees with SEH push it */
    I32(0xf4, 0x962568u);
    I32(0xf8, 0xffffffffu);
    I32(0x8, E_ebx);                                         /* 0x846941..0x846949 */
    I32(0x24, ecx);
    I32(0x4, E_esi);
    I32(0x0, E_edi);
    I8(0x57, 0);
    I32(0x80, 0);
    I32(0x78, 0);
    KS(0, E_esi, E_edi);
    nx_call(f_0054a110, FR - 4u, 0x846965u, FR + 0x98u, 0, NULL);
    I32(0xf8, 0);                                            /* 0x84696c */
    nx_call(f_0054a110, FR - 4u, 0x846978u, FR + 0x90u, 0, NULL);
    FB_SYNC(0x90, 0x10);
    I8(0xf8, 1);
    I32(0x84, 0);
    I32(0x88, 0x3ff00000u);
    /* 0x846978..0x846999 */
    if (out) NW32(out, 0);
    /* 0x84699b..0x8469e6 */
    esi = staff;
    if (!NR32(staff + 0x61u)) goto L_846c70;
    if (!NR32(club + 0x53u)) goto L_846c70;
    if (!NR32(staff + 0x1au)) goto L_846c70;
    KS(0, staff, E_edi);
    PUT(CSP(2), 0x8469c9u, staff, 0);
    if (c_008cca10(CSP(2), 0x8469c9u, NR32(0xde1f54u), staff, 0)) goto L_846c70;
    {
        uint32_t id = NR32(staff);
        if (NR8(id * 0x4fu + NR32(0xae2d0cu) + 0xbu) & 0x30u) goto L_846c70;
    }
    /* 0x8469ec..0x846a4d */
    {
        double x = (double)S8(staff + 0x57u);
        b1b = NR8(staff + 0x18u);
        double y = (double)S8(staff + 0x5bu);
        double t = (K(0x968dc0u) - x * K(0x967878u)) - y * K(0x967878u);
        f5c = (float)t;
        f7c = (float)(x * K(0x968a98u) + K(0x9689b0u));
        f50 = (float)(x * K(0x967888u) + K(0x968968u));
        I32(0x1c, S8(staff + 0x5bu));                        /* 0x8469f0, 0x846a07 */
        I8(0x1b, b1b);
        IF32(0x5c, f5c);
        IF32(0x7c, f7c);
        IF32(0x50, f50);
    }
    /* 0x846a51 get_contract (after push esi) */
    KS(0, staff, E_edi);
    PUT(CSP(1), 0x846a56u, staff);
    eax = c_004cf5a0(CSP(1), 0x846a56u, NR32(0xae1050u), staff);
    NW32(0xae1080u, eax);
    if (!eax) goto L_846ab4;
    {
        uint32_t cid = NR32(eax + 4u);
        edi = NR32(0xae23b4u) + cid * 0x245u;
    }
    d30 = edi;
    I32(0x30, edi);
    if (!edi) goto L_846aba;
    if (!NR32(edi + 0x53u)) RET(K(0x968e38u));            /* 0x846a82 */
    /* 0x846a9f */
    KS(0, staff, edi);
    PUT(CSP(1), 0x846aabu, staff);
    eax = c_004cf5a0(CSP(1), 0x846aabu, NR32(0xae1050u), staff);
    if ((NR8(eax + 0x35u) & 0x3fu) != 5u) goto L_846aba;
L_846ab4:
    edi = 0;
    d30 = 0;
    I32(0x30, 0);
L_846aba:
    KS(0, staff, edi);
    PUT(CSP(2), 0x846ac7u, staff, edi);
    d3c = c_004cf5f0(CSP(2), 0x846ac7u, NR32(0xae1050u), staff, edi);
    d64 = d3c ? NR32(d3c + 0x45u) : 0u;
    I32(0x3c, d3c);
    I32(0x64, d64);
    /* 0x846adc */
    if (!club) goto L_846c0f;
    if (club != d30) goto L_846c1e;
    if (!d3c) goto L_846c0f;
    /* 0x846aff: Date::days_since(contract + 0x2d, today) */
    KS(0, staff, edi);
    d44 = (int32_t)nx2(f_0054cdb0, CSP(2), 0x846b18u, d3c + 0x2du, NR32(0xae2c90u), NR32(0xae2c94u));
    I32(0x44, d44);
    esi = staff;
    {
        uint32_t nat = NR32(staff + 0x61u);
        int32_t e = S16(club + 0x80u) - S16(nat + 0xbu);
        edi = (uint32_t)S16(nat + 0xbu);
        I32(0x1c, e);
        int32_t v = (int32_t)FT(0x846b40u, (double)e * K(0x968968u));
        ebx = d64;
        if (ebx & 0x10u) {
            I32(0x1c, (int16_t)v);
            v = (int32_t)FT(0x846b61u, (double)(int16_t)v * K(0x968968u));
        }
        /* 0x846b68 */
        if ((int16_t)v < 0)
            cxv = 0;
        else {
            int32_t lim = S8(staff + 0x59u) * 10 + 0x465;
            cxv = (int16_t)v;
            if ((int16_t)v > lim) cxv = (int16_t)lim;
        }
    }
    /* 0x846b96 */
    if (ebx & 0x161a8u) goto L_846c0f;
    {
        int32_t id = (int32_t)NR32(staff);
        if (d44 >= id % 0x23 + 0x14) goto L_846c0f;
        if (NR8((uint32_t)id * 0x4fu + NR32(0xae2d0cu) + 0xbu) & 0xfu) goto L_846c0f;
        int32_t lim = (S8(staff + 0x59u) + 0xaa) * 25 + (int16_t)cxv;
        if ((int32_t)edi + S8(staff + 0x57u) * 20 >= lim) goto L_846c0f;
    }
    RET(K(0x968e38u));                                       /* 0x846bf2 */

L_846c0f:
    if (club == d30) goto L_846e34;
L_846c1e:
    esi = d3c;
    edi = d30;
    if (esi && edi) {
        uint32_t n1 = NR32(edi + 0x53u);
        if (n1) {
            uint32_t n2 = NR32(club + 0x53u);
            if (n2 && NR8(n2 + 0x77u) == NR8(n1 + 0x77u) && (d64 & 0x20u)) goto L_846c70;
        }
    }
    /* 0x846c50 */
    if ((int8_t)b1b >= 0x10) goto L_846c8d;
    ebx = staff;
    {
        const uint32_t a[3] = {staff, NR32(club + 0x53u), 1};
        KS(staff, d3c, d30);
        if (!c_0053d980(CSP(3), 0x846c69u, 0, a[0], a[1], a[2])) goto L_846c90;
    }
L_846c70:
    RET(K(0x9689a0u));
L_846c8d:
    ebx = staff;
L_846c90:
    d0c = 2.75;                                              /* 0x846c92: 0x4006000000000000 */
    dw = 1;
    if (!esi || !NR8(esi + 0x49u)) goto L_846d36;
    {
        /* 0x846cb3: days from today to the contract date [contract + 0x2d] */
        uint32_t yr = NR16(d3c + 0x2fu) - (uint32_t)NR16(0xae2c92u);
        int32_t n = (int32_t)(yr * 365u - (uint32_t)S16(0xae2c90u) + (uint32_t)S16(d3c + 0x2du));
        esi = out;
        I32(0x1c, n);                                        /* 0x846ce9 */
        double s = K(0x9689c0u) - (double)n * K(0x969048u);
        if (esi) {
            I32(0x1c, S8(ebx + 0x5au));                      /* 0x846d05 */
            double t = (double)S8(ebx + 0x5au) * K(0x968a98u) + K(0x968e48u);
            if (x87_c0(s, t)) orw(esi, 1u);
        }
        d0c = s * K(0x9690a8u);
        goto L_846da0;
    }
L_846d36:
    if (edi) goto L_846d9d;
    {
        /* 0x846d3a: days from the staff's date [staff + 0x3e] to today, squared */
        uint32_t yr = (uint32_t)NR16(0xae2c92u) - (uint32_t)NR16(ebx + 0x40u);
        int32_t n = (int32_t)(yr * 365u - (uint32_t)S16(ebx + 0x3eu) + (uint32_t)S16(0xae2c90u));
        I32(0x1c, (uint32_t)n * (uint32_t)n);                /* 0x846d6e */
        double v = (double)(int32_t)((uint32_t)n * (uint32_t)n) * K(0x96f9b8u);
        if (x87_c0(K(0x96d6a0u), v)) v = K(0x96d6a0u);
        d0c = v + K(0x9690a8u);
    }
L_846d9d:
    esi = out;
L_846da0:
    if (!(uint8_t)a4) goto L_846f18;
    edx = NR32(ebx + 0x61u);
    if (!edx || S16(edx + 0xdu) >= 0x128e || !club || !edi || club == edi || !(d64 & 0x10u)) goto L_846f18;
    {
        int32_t ax = S16(club + 0x80u);
        if (ax <= S16(edi + 0x80u)) goto L_846e6f;
        if (NR32(club + 0x53u) == NR32(edi + 0x53u) || ax > 0x1676) {
            /* 0x846e06 */
            if (S16(edx + 0xbu) > 0x1c52) goto L_846efe;
            if ((KS(ebx, out, edi), PUT(CSP(2), 0x846e1au, ebx, 0), !c_00544590(CSP(2), 0x846e1au, 0, ebx, 0))) goto L_846efe;
            d0c = d0c * K(0x968940u);
            goto L_846f18;
        }
    L_846e6f:
        if (ax <= 0xabe) goto L_846ebd;
        if (NR32(club + 0x53u) == NR32(edi + 0x53u) || ax > 0x1676) {
            /* 0x846e83 */
            int32_t cx = S16(edx + 0xbu);
            if (ax > cx) {
                if (cx > 0x1c52 || (KS(ebx, out, edi), PUT(CSP(2), 0x846e9bu, ebx, 0), !c_00544590(CSP(2), 0x846e9bu, 0, ebx, 0)))
                    d0c = d0c * K(0x968980u);
                else
                    d0c = d0c * K(0x969588u);
                goto L_846f18;
            }
        }
    L_846ebd:
        if (ax <= 0x109a) goto L_846f18;
        if (NR32(club + 0x53u) != NR32(edi + 0x53u)) goto L_846f18;
        {
            int32_t cx = S16(edx + 0xbu);
            if (cx > 0x186a && ax < 0x1482) {
                d0c = d0c * K(0x968fa0u);
                goto L_846f18;
            }
            if (cx > 0x1c52) goto L_846f0a;
            if ((KS(ebx, out, edi), PUT(CSP(2), 0x846ef7u, ebx, 0), !c_00544590(CSP(2), 0x846ef7u, 0, ebx, 0))) goto L_846f0a;
        }
    L_846efe:
        d0c = d0c * K(0x968928u);
        goto L_846f18;
    L_846f0a:
        d0c = d0c * K(0x9689c0u);
    }
    goto L_846f18;

L_846e34:
    if (d3c && d64 && d64 != 2u) goto L_846c70;
    edi = d30;
    esi = out;
    ebx = staff;
    d0c = 3.5;                                               /* 0x846e57: 0x400c000000000000 */
    dw = 1;
    goto L_846da0;

L_846f18:
    /* staff_dislikes_club(staff, club) */
    if ((PUT(CSP(2), 0x846f22u, ebx, club), j_547d30(ebx, club))) {
        d0c = d0c * K(0x968f78u);
        if (esi) orw(esi, 2u);
    }
    /* 0x846f41 staff_dislikes_club(staff, contract club) */
    if ((PUT(CSP(2), 0x846f48u, ebx, edi), j_547d30(ebx, edi))) {
        int8_t s = (int8_t)(uint8_t)(NR8(ebx + 0x5au) + NR8(ebx + 0x59u) + NR8(ebx + 0x5bu));
        if (s > 0x2d)
            d0c = d0c * K(0x968928u);
        else if (s > 0x19)
            d0c = d0c * K(0x968940u);
        else
            d0c = d0c + d0c;
        if (esi) orw(esi, 4u);
    }
    /* 0x846f8c staff_favours_club(staff, contract club) */
    if ((PUT(CSP(2), 0x846f93u, ebx, edi), j_547d60(ebx, edi))) {
        if (!(KS(ebx, out, edi), PUT(CSP(2), 0x846fa1u, ebx, edi), c_00544520(CSP(2), 0x846fa1u, 0, ebx, edi)) && !NR8(d3c + 0x49u)) {
            d0c = d0c * K(0x968968u);
            if (esi) orw(esi, 8u);
        }
    }
    /* 0x846fcb staff_favours_club(staff, club) */
    if ((PUT(CSP(2), 0x846fd5u, ebx, club), j_547d60(ebx, club))) {
        if (esi) orw(esi, 0x10u);
        d0c = d0c * K(0x968930u);
    }
    /* 0x846ff4 */
    if ((int8_t)b1b > 0x22 && edi != club && NR32(club + 0x53u) != NR32(ebx + 0x1au)) d0c = d0c * K(0x969040u);
    /* 0x84701b */
    if (!edi || edi == club) goto L_84709d;
    {
        uint32_t n1 = NR32(0x9d0118u), n2 = NR32(0x9d011cu);
        eax = NR32(club);
        if (eax == n1 || eax == n2) {
            eax = NR32(edi);
            if (eax == n1 || eax == n2) goto L_8472cc;
        }
    }
    /* 0x84704e */
    {
        uint32_t k2ac = NR32(0x9cf2acu), k51c = NR32(0x9cf51cu);
        edx = NR32(NR32(club + 0x53u));
        if (edx == k51c && NR32(NR32(edi + 0x53u)) == k2ac && NR32(NR32(staff + 0x1au)) == k2ac) {
            d0c = d0c * K(0x967888u);
            if (esi) orw(esi, 2u);
            ebx = staff;
            goto L_84709d;
        }
        ebx = staff;
        /* 0x847186 */
        if (edx == k2ac && NR32(NR32(edi + 0x53u)) == k51c && NR32(NR32(ebx + 0x1au)) == k51c) {
            d0c = d0c * K(0x967880u);
            if (esi) orw(esi, 2u);
            goto L_84709d;
        }
    }
    /* 0x8471b9 */
    if (club == NR32(edi + 0xb3u) || club == NR32(edi + 0xb7u) || club == NR32(edi + 0xbbu)) {
        double f;
        if (edx == NR32(0x9cf360u)) {
            I32(0x1c, S8(ebx + 0x59u));                      /* 0x8471e2 */
            f = K(0x967890u) - (double)S8(ebx + 0x59u) * K(0x968a98u);
        } else {
            int32_t v = S8(ebx + 0x59u);
            if ((int8_t)v < 1) v = 1;
            I32(0x1c, v);                                    /* 0x8471ff, 0x84720c */
            f = K(0x968918u) / (double)v;
        }
        d0c = f * d0c;
        if (esi && x87_c0(f, K(0x968e40u))) orw(esi, 0x20u);
    }
    /* 0x84723f comp_util_get_league_clash_type(club, contract club) */
    KS(ebx, out, edi);
    if (!(uint8_t)nx2(f_004b02e0, CSP(2), 0x847249u, 0, club, edi)) goto L_84709d;
    {
        double f;
        if (NR32(NR32(club + 0x53u)) == NR32(0x9cf360u)) {
            I32(0x1c, S8(ebx + 0x59u));                      /* 0x84726a */
            f = K(0x967890u) - (double)S8(ebx + 0x59u) * K(0x968a98u);
        } else {
            int32_t v = S8(ebx + 0x59u);
            if ((int8_t)v < 1) v = 1;
            I32(0x1c, v);                                    /* 0x847287, 0x847294 */
            f = K(0x969040u) / (double)v;
        }
        d0c = f * d0c;
        if (esi && x87_c0(f, K(0x968e40u))) orw(esi, 0x20u);
    }
    goto L_84709d;
L_8472cc:
    {
        int32_t v = S8(ebx + 0x59u);
        if ((int8_t)v < 1) v = 1;
        I32(0x1c, v);                                        /* 0x8472d3, 0x8472e0 */
        d0c = (K(0x967878u) / (double)v) * d0c;
        if (esi) orw(esi, 0x20u);
    }
L_84709d:
    /* staff_is_favoured_by(staff, club manager) */
    if ((PUT(CSP(2), 0x8470adu, NR32(club + 0xcfu), ebx), j_547810(NR32(club + 0xcfu), ebx))) {
        d0c = d0c + d0c;
        if (esi) orw(esi, 0x40u);
    }
    /* 0x8470c8 staff_is_disliked_by(staff, club manager) */
    if ((PUT(CSP(2), 0x8470d8u, NR32(club + 0xcfu), ebx), j_547840(NR32(club + 0xcfu), ebx))) {
        d0c = d0c * K(0x968f78u);
        if (esi) orw(esi, 0x80u);
    }
    /* 0x8470f7 */
    if (edi) {
        if ((PUT(CSP(2), 0x847108u, NR32(edi + 0xcfu), ebx), j_547840(NR32(edi + 0xcfu), ebx))) {
            d0c = d0c + d0c;
            if (esi) orw(esi, 0x100u);
        }
        if ((PUT(CSP(2), 0x847131u, NR32(edi + 0xcfu), ebx), j_547810(NR32(edi + 0xcfu), ebx))) {
            d0c = d0c * K(0x968968u);
            if (esi && !(NR8(d3c + 0x4eu) & 8u)) orw(esi, 0x200u);
        }
    }
    /* 0x84715b */
    if (d3c) goto L_847320;
    if (club != edi) {
        b1a = 7;                                             /* 0x847310 */
        b43 = 0x9c;
        I8(0x43, b43);
        I8(0x1a, b1a);
        goto L_847520;
    }
    b1a = (uint8_t)a5;                                       /* 0x847172 */
    b43 = 0;
    I8(0x43, b43);
    I8(0x1a, b1a);
    goto L_847520;

L_847320:
    {
        int32_t c44 = S8(d3c + 0x44u);
        uint8_t bl;
        I32(0x1c, c44);                                      /* 0x84732c, 0x8473c0 */
        if (club == edi) {
            d0c = ((double)c44 * K(0x969028u) + K(0x967890u)) * d0c;
            if (!NR32(club + 0xcfu)) {
                bl = (uint8_t)a5;
                goto L_84750a;
            }
            /* 0x847352 Date::sub_days(today, FR + 0x44, 150) */
            KS(ebx, out, edi);
            PUT(CSP(2), 0x847366u, FR + 0x44u, 0x96u);
            uint32_t r = c_0054c8e0(CSP(2), 0x847366u, 0xae2c90u, FR + 0x44u, 0x96u);
            FB_SYNC(0x44, 8);
            uint32_t lo = NR32(r);
            I32(0x1c, lo);                                   /* 0x84736e, 0x847377 */
            I32(0x20, NR32(r + 4u));
            uint32_t p = NR32(club + 0xcfu) + 0x3eu;
            uint16_t si = (uint16_t)(lo >> 16), cx = NR16(p + 2u);
            if (si > cx || (si == cx && (int16_t)lo > (int16_t)NR16(p))) {
                KS(ebx, (out & 0xffff0000u) | si, edi);
                bl = (uint8_t)nx2(f_004ca470, CSP(2), 0x8473b1u, NR32(0xae1050u), staff, d3c);
                goto L_84750a;
            }
            bl = (uint8_t)a5;
            goto L_84750a;
        }
        /* 0x8473c0 */
        double f = K(0x967890u) - (double)c44 * K(0x969028u);
        d0c = f * d0c;
        if (!x87_c0c3(f, K(0x96afa8u))) d0c = f * d0c;
        /* 0x8473f5 */
        if (d64 & 0x10u) f7c = (float)((double)f7c * K(0x968940u));
        if (d64 & 0x100u) f7c = (float)((double)f7c * K(0x968940u));
        if (d64 & 0x1u) f50 = (float)((double)f50 * K(0x968940u));
        IF32(0x7c, f7c);
        IF32(0x50, f50);
        if (esi) {
            if (!x87_c0c3(f, K(0x968940u)) && !(NR8(d3c + 0x4eu) & 8u))
                orw(esi, 0x400u);
            else if (x87_c0(f, K(0x968968u)))
                orw(esi, 0x800u);
        }
        /* 0x84746a */
        if (edi && NR32(edi + 0xcfu)) {
            KS(ebx, out, edi);
            PUT(CSP(2), 0x84748cu, FR + 0x44u, 0x96u);
            uint32_t r = c_0054c8e0(CSP(2), 0x84748cu, 0xae2c90u, FR + 0x44u, 0x96u);
            FB_SYNC(0x44, 8);
            uint32_t lo = NR32(r);
            I32(0x1c, lo);                                   /* 0x847495, 0x84749e */
            I32(0x20, NR32(r + 4u));
            uint32_t p = NR32(d30 + 0xcfu) + 0x3eu;
            uint16_t si = (uint16_t)(lo >> 16), cx = NR16(p + 2u);
            if (si > cx || (si == cx && (int16_t)lo > (int16_t)NR16(p))) {
                KS(ebx, (out & 0xffff0000u) | si, edi);
                bl = (uint8_t)nx2(f_004ca470, CSP(2), 0x8474d8u, NR32(0xae1050u), staff, d3c);
                goto L_8474e6;
            }
        }
        bl = (uint8_t)(NR8(d3c + 0x4fu) >> 4);               /* 0x8474dc */
    L_8474e6:
        b1a = bl;
        I8(0x1a, b1a);
        if (NR8(d3c + 0x4eu) & 8u) {
            if (bl == 1)
                bl = 3;
            else if ((int8_t)bl > 1 && (int8_t)bl <= 3)
                bl = 4;
            else
                bl = 7;
        } else
            goto L_84750e;
    L_84750a:
        b1a = bl;
        I8(0x1a, b1a);
    L_84750e:
        edi = d30;
        esi = out;
        b43 = NR8(d3c + 0x3du);
        I8(0x43, b43);
    }
L_847520:
    /* 0x847520: push 0, 0, 1, 0 (the arguments of human_manager_is_human_club, pushed before the test) */
    if (club == edi) goto L_84875a;
    edi = club;
    KS((staff & 0xffffff00u) | b1a, out, club);
    PUT(CSP(5), 0x84753bu, club, 0, 1, 0, 0);
    if (c_00600a50(CSP(5), 0x84753bu, 0, club, 0, 1, 0, 0)) {
        I32(0x1c, S8(NR32(club + 0xcfu) + 0x59u));          /* 0x84754e */
        double f = (double)S8(NR32(club + 0xcfu) + 0x59u) * K(0x967878u) + K(0x968968u);
        d0c = f * d0c;
        if (esi && x87_c0(f, K(0x96a698u))) orw(esi, 0x20000000u);
    }
    /* 0x847585: the jump table 0x849c58 by the squad status (bl = b1a on every path here) */
    {
        const int32_t b1bs = (int8_t)b1b;
        switch ((int8_t)b1a) {
        case 1: /* 0x847599 */
            d0c = d0c * K(0x96a5d0u);
            if (esi && !NR32(d3c + 0x45u)) orw(esi, 0x1000u);
            break;
        case 2: /* 0x8475c8 */
            d0c = d0c * K(0x969040u);
            if (esi && !NR32(d3c + 0x45u)) orw(esi, 0x1000u);
            break;
        case 3: /* 0x847673 */
            d0c = d0c * K(0x9689d8u);
            break;
        case 4: /* 0x8475f7 */
            d0c = d0c * K(0x96d640u);
            if (esi) orw(esi, 0x2000u);
            if (b1bs > 0x17) {
                if (b1bs >= 0x20) break;
                d0c = d0c + d0c;
            }
            if (b1bs >= 0x20) break;
            if (NR8(staff + 0x22u)) d0c = d0c + d0c;
            break;
        case 5: /* 0x84763f */
            if (!(uint8_t)a4) d0c = d0c * K(0x969040u);
            if (b1bs >= 0x20) break;
            if (NR8(staff + 0x22u)) d0c = d0c + d0c;
            break;
        case 6: /* 0x847683 */
            d0c = d0c * K(0x9689c0u);
            if (b1bs >= 0x20) break;
            if (NR8(staff + 0x22u)) d0c = d0c * K(0x968938u);
            break;
        case 7: /* 0x8476b4 */
            d0c = d0c * K(0x968988u);
            if (esi) orw(esi, 0x2000u);
            break;
        default:
            break;
        }
        /* 0x8476d1: the jump table 0x849c74 by the squad status argument; cl = b1b */
        d44 = (int8_t)a5;
        I32(0x44, d44);                                      /* 0x8476d5 */
        const int flag = d3c && (NR8(d3c + 0x45u) & 0x10u);
        const uint32_t nat = NR32(staff + 0x61u);
        switch (d44) {
        case 1: /* 0x8476ea */
            if (flag) {
                d0c = d0c + d0c;
                if (esi) orw(esi, 0x4000u);
            } else
                d0c = d0c * K(0x96f9b0u);
            f50 = (float)((double)f50 * KF(0x96a33cu));
            break;
        case 2: /* 0x847741 */
            if (flag) {
                d0c = d0c * K(0x96f9a8u);
                if (esi) orw(esi, 0x4000u);
            } else
                d0c = d0c * K(0x96f9a0u);
            f50 = (float)((double)f50 * KF(0x96d3b8u));
            break;
        case 3: /* 0x84779c */
            if (!flag) d0c = d0c * K(0x96f998u);
            if (NR8(NR32(staff + 0x61u) + 0xfu) == 0x14u) d0c = d0c * K(0x9689b0u);
            break;
        case 4: /* 0x8477d7 */
            if (d64 & 0x10u) {
                d0c = d0c * K(0x96f990u);
                if (NR32(staff + 0x69u))
                    d0c = d0c * K(0x96f988u);
                else if (esi)
                    orw(esi, 0x8000u);
            } else
                d0c = d0c * (NR8(nat + 0xfu) == 0x14u ? K(0x968f20u) : K(0x968fb0u));
            /* 0x847831 */
            if (b1bs < 0x20) {
                if (b1bs > 0x17) d0c = d0c * K(0x968968u);
                if (NR8(staff + 0x22u)) d0c = d0c * K(0x968968u);
            }
            f50 = (float)((double)f50 * KF(0x96d38cu));
            break;
        case 5: /* 0x847876 */
            if (d64 & 0x10u) {
                d0c = d0c * K(0x969020u);
                if (esi) orw(esi, 0x8000u);
            } else
                d0c = d0c * (NR8(nat + 0xfu) == 0x14u ? K(0x968918u) : K(0x968e00u));
            if (b1bs < 0x20 && NR8(staff + 0x22u)) d0c = d0c * K(0x968968u);
            f50 = (float)((double)f50 * KF(0x96f980u));
            break;
        case 6: /* 0x8478e7 */
            if (d64 & 0x10u) {
                d0c = d0c * K(0x968a98u);
                if (esi) orw(esi, 0x8000u);
            } else
                d0c = d0c * (NR8(nat + 0xfu) == 0x14u ? K(0x967880u) : K(0x968f20u));
            if (b1bs < 0x20 && NR8(staff + 0x22u)) d0c = d0c * K(0x9689e0u);
            f50 = (float)((double)f50 * KF(0x968f18u));
            break;
        case 7: /* 0x847958 */
            d0c = d0c * K(0x969048u);
            break;
        default:
            break;
        }
    }
    /* 0x847966: edi = club */
    {
        int8_t al = (int8_t)NR8(NR32(club + 0x53u) + 0x7eu);
        if (al < 1 || al > 3) al = 3;
        b57 = (uint8_t)(al * al);
        I8(0x57, b57);
        IF32(0x50, f50);                                     /* the stores of the second jump table */
    }
    {
        int32_t esiv;                    /* the club reputation, movsx of di */
        uint32_t p = NR32(club + 0x69u);
        int32_t d34;
        double d6cq = 0.0;               /* [FR + 0x6c] as a qword (0x847ed8) */
        /* "mov di, word ptr [club + 0x80]": the upper half of edi stays the club pointer's (read at 0x847a9a). */
        edi = (club & 0xffff0000u) | NR16(club + 0x80u);
        esiv = (int16_t)edi;
        if (p && (p = NR32(p + 0x38u)) != 0) {
            uint8_t al = NR8(p + 0x33u);
            if (!al)
                d34 = esiv / 2;                              /* 0x847995: cdq, sub, sar 1 */
            else {
                /* 0x8479ab */
                int32_t c = (int8_t)al * esiv;
                int64_t pr = (int64_t)(int32_t)0x88888889 * (int64_t)c;
                int32_t q = (int32_t)(pr >> 32) + c;
                q >>= 3;
                q += (int32_t)((uint32_t)q >> 31);
                double st = (double)esiv * K(0x96d5e0u);
                I32(0x58, esiv);                             /* 0x8479c7 */
                IF64(0x1c, (double)q);                       /* 0x8479df, 0x8479e7 */
                if (!(st > (double)q)) st = (double)q;
                d34 = (int32_t)FT(0x8479fcu, st);
            }
        } else {
            I32(0x58, esiv);                                 /* 0x847a14 */
            d34 = (int32_t)FT(0x847a22u, (double)esiv * K(0x96d5e0u));
        }
        I32(0x34, d34);                                      /* 0x847a01, 0x847a2a */
        ebx = club;
        /* 0x847a2e */
        eax = NR32(club + 0x57u);
        if (!eax)
            d68 = (int32_t)edi;
        else if ((int16_t)edi >= 0x1d4c && (int32_t)NR32(club + 0x73u) > 0x88b8) {
            int32_t v = S16(eax + 0x69u) * 500;
            d68 = v > esiv ? v : esiv;
        } else {
            int32_t c = S16(eax + 0x69u);
            int32_t e = esiv / 2 + c * 250;
            int32_t v = c * 500;
            d68 = v > e ? v : e;
        }
        I32(0x68, d68);
        /* 0x847a9e */
        uint32_t esi_r = (uint32_t)esiv;                     /* the original's esi */
        eax = NR32(club + 0x1dbu);
        if ((int32_t)eax <= -1 || (eax == NR32(0x9cf6f8u) && (int16_t)edi >= 0x1388)) {
            eax = NR32(NR32(0xae2d14u) + NR32(club) * 6u);   /* 0x847ab8 */
            if ((int32_t)eax <= -1) goto L_847b5c;
        }
        /* 0x847acf */
        {
            uint32_t c = eax * 107u + NR32(0xae23d0u);
            d80 = c;
            I32(0x80, c);
            if (!c) goto L_847b5c;
            eax = NR32(c);
            uint32_t sv;
            if (eax == NR32(0x9cf6e8u))
                sv = 0x3a98u;
            else
                sv = ((uint32_t)esiv & 0xffff0000u) | (uint16_t)(NR16(c + 0x69u) * 0x258u);
            d6c = sv;                                        /* 0x847b0f */
            esi_r = sv;
            I32(0x6c, d6c);
            uint32_t tab = NR32(NR32(NR32(0xadadfcu) + eax * 4u) + 8u);
            KS(club, sv, edi);
            uint32_t r = nx_call(f_004a4850, CSP(1), 0x847b1eu, tab, 1, &ebx);
            if (!r || NR8(r + 4u)) goto L_847b8d;
            uint8_t pos = NR8(r + 0x72u);
            if (pos < 1 || pos > 0x10) goto L_847b8d;
            I32(0x1c, (int16_t)sv);                          /* 0x847b39, 0x847b4a */
            double st = (K(0x96af38u) - (double)pos * K(0x968a98u)) * (double)(int16_t)sv;
            d6c = (uint32_t)FT(0x847b84u, st);
            I32(0x6c, d6c);
            goto L_847b8d;
        }
    L_847b5c:
        {
            I32(0x1c, (int16_t)d68);                         /* 0x847b61 */
            double st = (double)(int16_t)d68 * K(0x9689b0u);
            if (!x87_c0(st, K(0x96d470u))) st = K(0x96d470u);
            d6c = (uint32_t)FT(0x847b84u, st);
            I32(0x6c, d6c);
        }
    L_847b8d:
        /* 0x847b8d: the reputation of the club's manager as the staff sees it */
        eax = NR32(club + 0xcfu);
        if (!eax || !NR32(eax + 0x69u))
            edi = 0;
        else {
            KS(club, esi_r, edi);
            PUT(CSP(3), 0x847bb8u, eax, staff, 1);
            edi = c_005407e0(CSP(3), 0x847bb8u, 0, eax, staff, 1);
            uint32_t t = NR32(0xb67a44u);
            if (t) {
                int32_t ax = 0, dx = 0, cx = 0;
                if (club) {
                    uint32_t q = NR32(club) * 73u + NR32(t);
                    dx = S16(q + 8u);
                    cx = S16(q + 6u);
                    ax = S16(q + 0xau);
                }
                I32(0x1c, cx);                               /* 0x847bf6, 0x847bfe, 0x847c0b */
                double st = ((double)ax + (double)dx) * K(0x9689e0u) + (double)cx * K(0x968968u);
                int16_t v = (int16_t)FT(0x847c21u, st);
                double r;
                if (v < 0x1388) {
                    double a = K(0x9688a0u) - (double)v * K(0x96a618u);
                    double b = (double)(int16_t)edi;
                    double q = b / a;
                    IF64(0x1c, q);                           /* 0x847c2f, 0x847c40, 0x847c52 */
                    r = b - a * K(0x968908u);
                    if (q > r) r = q;
                } else {
                    double a = (double)v * K(0x96a5c0u) + K(0x968968u);
                    double b = (double)(int16_t)edi;
                    double q = a * b;
                    IF64(0x1c, q);                           /* 0x847c7c, 0x847c8d, 0x847c9f */
                    r = a * K(0x968908u) + b;
                    if (x87_c0(q, r)) r = q;
                }
                edi = (uint32_t)FT(0x847cc4u, r);
            }
        }
        /* 0x847ccb: the club's finances */
        {
            uint32_t sv = (esi_r & 0xffff0000u) | NR16(club + 0x80u);   /* mov si */
            KS(club, sv, edi);
            PUT(CSP(1), 0x847cdeu, club);
            uint32_t fin = c_005a0590(CSP(1), 0x847cdeu, NR32(0xae2a38u), club);
            if (fin && b57 == 1) {
                NW32(CSP(0), 0x847cf4u);
                int8_t band = (int8_t)c_005986b0(CSP(0), 0x847cf4u, fin);
                if (band == 1 || band == 2) {
                    double st = (double)(int16_t)sv * (band == 1 ? K(0x968928u) : K(0x968940u));
                    double q = (double)((int16_t)sv + (band == 1 ? 0x2ee : 0x5dc));
                    I32(0x58, (int16_t)sv);                  /* 0x847d00, 0x847d35 */
                    IF64(0x1c, q);                           /* 0x847d0d .. 0x847d50 */
                    if (!(st > q)) st = q;
                    sv = (uint32_t)FT(0x847d65u, st);
                }
            }
            /* 0x847d6c */
            /* [FR + 0x24] is this (0x846942) */
            int16_t ax = (int16_t)NR16(NR32(club) * 9u + NR32(ecx + 0xdcu) + 5u);
            if ((int16_t)sv > ax) ax = (int16_t)sv;
            I32(0x1c, ax);                                   /* 0x847d8a, 0x847d9b */
            uint32_t c = (uint32_t)FT(0x847dabu, (double)(int16_t)sv * K(0x96a5d0u) + (double)ax * K(0x969510u));
            double sum = (double)f50 + (double)f7c + (double)f5c + KF(0x9689a8u);
            float f58 = (float)sum;
            if (!(sum > K(0x9689a0u))) f58 = 0.5f;
            IF32(0x58, f58);                                 /* 0x847dc4, 0x847dd5; 0x848e89 reads it */
            double st = (double)(int16_t)d6c * (double)f50 + (double)(int16_t)d68 * (double)f7c;
            st = st + (double)(int16_t)d34 * (double)f5c;
            st = st + (double)(int16_t)c;
            st = st + (double)(int16_t)edi;
            st = st / (double)f58;
            I32(0x1c, (int16_t)edi);                         /* 0x847de7 .. 0x847e22 */
            int32_t v = (int16_t)FT(0x847e2eu, st);
            /* 0x847e33 */
            uint8_t cl = NR8(club + 0x64u);
            if (cl != 1) {
                if (!(d3c && (NR8(d3c + 0x45u) & 0x10u) && !NR8(staff + 0x22u))) {
                    int32_t lim = v - 0x7d0, h = v / 2;
                    v = (int16_t)(h < lim ? h : lim);
                }
                if (cl == 3) {
                    int32_t lim = v - 0x7d0, h = v / 2;
                    v = (int16_t)(h < lim ? h : lim);
                }
            }
            /* 0x847e7f */
            I32(0x1c, v);                                    /* 0x847e82 */
            int64_t w = FT(0x847e96u, (double)v * K(0x968940u) - K(0x9688e8u));
            uint32_t cv = (uint32_t)w;
            d1c = cv;                                        /* 0x847ea2 */
            I32(0x1c, cv);
            eax = NR32(club + 0x53u);
            if (!eax) {
                esi = out;
                goto L_847f85;
            }
            /* 0x847eac */
            double x = (double)((int16_t)cv + 0x1388);
            uint32_t edxv = ((uint32_t)((uint64_t)w >> 32) & 0xffffff00u) | NR8(eax + 0x77u);
            d6cq = x * K(0x968d78u) * x;
            {
                uint64_t bits;
                memcpy(&bits, &d6cq, 8);
                d6c = (uint32_t)bits;                        /* 0x847ed8: fstp qword [FR + 0x6c] */
            }
            I32(0x34, (int16_t)cv + 0x1388);                 /* 0x847eb8 */
            IF64(0x6c, d6cq);
            /* 0x847ede PlayerStats::get_language_fluency(staff, club, nation language, 1) after 4 pushes */
            KS(club, staff, edi);
            PUT(CSP(4), 0x847ee3u, staff, club, edxv, 1);
            double lang = (double)(int8_t)c_007c6830(CSP(4), 0x847ee3u, NR32(0xb74350u), staff, club, edxv, 1);
            IF64(0x34, lang);                                /* 0x847ee6, 0x847ef4 */
            if ((int8_t)b1b < 0x12 && x87_c0(lang, K(0x9688a0u))) {
                if (NR32(NR32(staff + 0x1au) + 0x71u) != NR32(NR32(club + 0x53u) + 0x71u)) goto L_846c70;
            }
            /* 0x847f1f */
            double a = lang * K(0x967880u);
            double b = d6cq / (K(0x96f938u) - lang * K(0x96a648u));
            IF64(0x34, b);                                   /* 0x847f3d */
            if (!(a > b)) a = b;
            a = a + K(0x968918u);
            esi = out;
            d0c = a * d0c;
            if (esi && x87_c0(a, K(0x968e48u))) orw(esi, 0x10000u);
        }
    }
L_847f85:
    /* 0x847f85: edi = staff, ebx = club, esi = out */
    {
        uint32_t e = NR32(staff + 0x39u);
        if (!e || NR32(e + 0x53u) != NR32(club + 0x53u)) goto L_848129;
    }
    if (!(uint8_t)a4) goto L_848498;
    {
        double st = d0c;
        KS(club, out, staff);
        PUT(CSP(2), 0x847fb4u, staff, 0);
        if (c_00544590(CSP(2), 0x847fb4u, 0, staff, 0) && S8(staff + 0x18u) < 0x18) {
            uint32_t n = NR32(staff + 0x61u);
            if (n && S16(n + 0xbu) < 0x109a && S8(staff + 0x5bu) > 0xf && S8(staff + 0x5au) > 0xa && d3c && b1a != 4 &&
                b1a != 1 && b1a != 2 && b1a != 3)
                st = d0c * K(0x968e18u);
        }
        /* 0x848008 */
        uint32_t e, c1, c2;
        if (d30 && (e = NR32(club + 0x53u)) != 0 && NR32(e) == NR32(0x9cf360u) && S8(staff + 0x18u) < 0x18 &&
            (e = NR32(d30 + 0x57u)) != 0 && NR32(e) == NR32(0x9cf570u))
            st = st * K(0x968930u);
        /* 0x848041 */
        if (!club || !(e = NR32(club + 0x69u)) || !(c1 = NR32(e + 0x38u)) || !d30 || !(e = NR32(d30 + 0x69u)) ||
            !(c2 = NR32(e + 0x38u))) {
            d0c = st * K(0x968de8u);                        /* 0x84822a */
            goto L_848532;
        }
        double dist = join_dist(c1, c2);
        if (x87_c0(dist, K(0x968e30u))) {
            d0c = st * K(0x96f978u);
            if (esi) orw(esi, 0x20000u);
        } else if (x87_c0(dist, K(0x96d6e0u))) {
            double t = K(0x96afa0u) - dist * K(0x968a90u);  /* 0x8480d8 */
            IF64(0x44, t);                                  /* 0x8480e6 */
            d0c = t * st;
            if (esi && t > K(0x969018u)) orw(esi, 0x20000u);
        } else
            d0c = st * K(0x968de8u);                        /* 0x848118 */
        goto L_848532;
    }
L_848129:
    {
        uint32_t n = NR32(club + 0x53u);
        if (!n || (KS(club, out, staff), c_0053d980(CSP(3), 0x84813du, 0, staff, n, 1))) goto L_848239;
    }
    if (!(uint8_t)a4) goto L_848498;
    if (!d30) goto L_848532;
    {
        uint32_t e, c1, c2;
        if (!(e = NR32(club + 0x69u)) || !(c1 = NR32(e + 0x38u)) || !(e = NR32(d30 + 0x69u)) ||
            !(c2 = NR32(e + 0x38u))) {
            d0c = d0c * K(0x968de8u);                       /* 0x848226 */
            goto L_848532;
        }
        double dist = join_dist(c1, c2);
        if (x87_c0(dist, K(0x968e30u))) {
            d0c = d0c * K(0x96f978u);
            if (esi) orw(esi, 0x20000u);
        } else if (x87_c0(dist, K(0x96d6e0u))) {
            double t = K(0x96afa0u) - dist * K(0x968a90u);
            d0c = t * d0c;
            if (esi && t > K(0x969018u)) orw(esi, 0x20000u);
        } else
            d0c = d0c * K(0x968de8u);
        goto L_848532;
    }
L_848239:
    {
        uint32_t m = NR32(club + 0xcfu), n;
        if (m && (n = NR32(m + 0x1au)) != 0 && !(KS(club, out, staff), c_0053d980(CSP(3), 0x84825bu, 0, staff, n, 1))) {
            uint32_t e = NR32(club + 0x53u);
            if (e && NR32(e) == NR32(0x9cf314u)) d0c = d0c * K(0x969040u);
            if ((uint8_t)a4) {
                d0c = d0c * K(0x96a6a8u);
                if (esi) orw(esi, 0x40000u);
                goto L_848532;
            }
            /* 0x84829c: the jump table 0x849c90 by [FR + 0x44] = the squad status argument (0x8476d5) */
            const double s56 = (double)S8(staff + 0x56u), s57 = (double)S8(staff + 0x57u);
            if (d44 == 2 || d44 == 3) I32(0x44, S8(staff + 0x57u));   /* 0x8482f1 .. 0x848332 */
            switch (d44) {
            case 2: d0c = (s56 * K(0x968ef0u) + s57 * K(0x968a98u) + K(0x9689b0u)) * d0c; break;
            case 3: d0c = (s56 * K(0x968ef0u) + s57 * K(0x968a98u) + K(0x968e40u)) * d0c; break;
            case 4: d0c = d0c * K(0x968968u); if (esi) orw(esi, 0x80000u); break;
            case 5: d0c = d0c * K(0x968e00u); if (esi) orw(esi, 0x80000u); break;
            case 6: d0c = d0c * K(0x968918u); if (esi) orw(esi, 0x80000u); break;
            default: break;
            }
            goto L_848498;
        }
    }
    /* 0x848376 */
    {
        uint32_t e = NR32(club + 0x53u);
        if (e && NR32(e) == NR32(0x9cf314u)) d0c = d0c * K(0x969040u);
        if ((uint8_t)a4) {
            d0c = d0c * K(0x968920u);
            if (esi) orw(esi, 0x40000u);
            goto L_848532;
        }
        /* 0x8483be: the jump table 0x849ca4 */
        const double s2 = (double)S8(staff + 0x56u) + (double)S8(staff + 0x57u);
        if (d44 == 2 || d44 == 3 || d44 == 5) I32(0x44, S8(staff + 0x57u));   /* 0x8483dd .. 0x848460 */
        switch (d44) {
        case 2: d0c = (s2 * K(0x967898u) + K(0x968e40u)) * d0c; break;
        case 3: d0c = (s2 * K(0x967898u) + K(0x968e48u)) * d0c; break;
        case 4: d0c = d0c * K(0x9689e0u); if (esi) orw(esi, 0x80000u); break;
        case 5: d0c = (s2 * K(0x968d60u) + K(0x9689e0u)) * d0c; if (esi) orw(esi, 0x80000u); break;
        case 6: d0c = d0c * K(0x967878u); if (esi) orw(esi, 0x80000u); break;
        default: break;
        }
    }
L_848498:
    if (!d3c || !NR8(d3c + 0x49u)) {
        KS(club, out, staff);
        if (!nx2(f_005444a0, CSP(2), 0x8484afu, 0, staff, 0)) goto L_84862e;
    }
    d0c = d0c * K(0x968e18u);
    if (!x87_c0(d0c, K(0x968950u))) goto L_84862e;
    {
        int32_t ax = S16(club + 0x80u);
        if (ax <= 0x1a5e && ax <= S16(d30 + 0x80u)) goto L_84862e;
        double st = d0c + K(0x967890u);
        d0c = x87_c0(K(0x968950u), st) ? 2.0 : st;
    }
    goto L_84862e;
L_848532:
    KS(club, out, staff);
    PUT(CSP(2), 0x84853au, staff, 0);
    if (c_00544590(CSP(2), 0x84853au, 0, staff, 0)) d0c = (K(0x968940u) - (double)(int8_t)b43 * K(0x967898u)) * d0c;
    I32(0x44, (int8_t)b43);                                  /* 0x848546, 0x848567 */
    {
        double f = K(0x967890u) - (double)(int8_t)b43 * K(0x96d370u);
        if (x87_c0(f, K(0x967880u))) f = K(0x967880u);
        d0c = f * d0c;
        if (esi && x87_c0(f, K(0x968e48u))) orw(esi, 0x40000u);
    }
    {
        double f;
        if (NR8(NR32(staff + 0x61u) + 0xfu) == 0x14u) {
            I32(0x44, 0x21 - (int8_t)b1b);                   /* 0x8485ca */
            f = (double)(0x21 - (int8_t)b1b);
        } else {
            I32(0x44, 0x1c - (int8_t)b1b);                   /* 0x8485e0 */
            f = (double)(0x1c - (int8_t)b1b);
            if (x87_c0(f, K(0x9689a0u))) f = f * K(0x968e00u);
        }
        f = fabs(f) * K(0x968f00u) + K(0x9689e0u);
        d0c = f * d0c;
        if (esi && x87_c0(f, K(0x968e48u))) orw(esi, 0x40000u);
    }
L_84862e:
    if (!d30) {
        d0c = d0c * K(0x968f98u);
        goto L_8488eb;
    }
    KS(club, out, staff);
    PUT(CSP(2), 0x848651u, staff, 0);
    if (c_00544520(CSP(2), 0x848651u, 0, staff, 0)) goto L_8488df;
    PUT(CSP(2), 0x848663u, staff, 0);
    if (c_00544590(CSP(2), 0x848663u, 0, staff, 0)) goto L_8488df;
    if (d3c && NR8(d3c + 0x49u)) goto L_8488df;
    {
        /* 0x848681: days from the staff's date [staff + 0x3e] to today */
        uint32_t yr = (uint32_t)NR16(0xae2c92u) - (uint32_t)NR16(staff + 0x40u);
        int32_t n = (int32_t)(yr * 365u - (uint32_t)S16(staff + 0x3eu) + (uint32_t)S16(0xae2c90u));
        int32_t v;
        if ((uint8_t)a4)
            v = (int32_t)((uint32_t)(0x14 - (int8_t)b43 / 5) * (uint32_t)n);
        else {
            /* 0x8486d8: [d3c + 0x45] with d3c possibly 0, as the original */
            if (!NR32(d3c + 0x45u) && n < (S8(staff + 0x59u) + 8) * 15) goto L_846c70;
            int32_t dv = S8(staff + 0x59u) + 10;
            if (dv < 1) dv = 1;
            v = (int32_t)((uint32_t)n * 20u) / dv;
        }
        I32(0x34, v);                                        /* 0x84870d */
        if (v < 0) goto L_846c70;
        if (v > 0x190) {
            I32(0x34, 0x190);
            d84 = 400.0 * K(0x969028u);
        } else {
            if (!v) goto L_846c70;
            d84 = (double)v * K(0x969028u);
        }
        IF64(0x84, d84);
        goto L_8488df;
    }

L_84875a:
    /* 0x84875a: club == the contract club; human_manager_is_human_club(club, 0, 1, 0, 0) */
    KS((staff & 0xffffff00u) | b1a, out, edi);
    PUT(CSP(5), 0x848763u, club, 0, 1, 0, 0);
    if (c_00600a50(CSP(5), 0x848763u, 0, club, 0, 1, 0, 0)) {
        PUT(CSP(2), 0x848782u, FR + 0x44u, 0x96u);
        uint32_t r = c_0054c8e0(CSP(2), 0x848782u, 0xae2c90u, FR + 0x44u, 0x96u);
        FB_SYNC(0x44, 8);
        uint32_t lo = NR32(r);
        I32(0x20, NR32(r + 4u));                            /* 0x84878a, 0x84878e */
        I32(0x1c, lo);
        uint32_t p = NR32(club + 0xcfu);
        uint16_t si = (uint16_t)(lo >> 16), cx = NR16(p + 0x40u);
        if (si > cx || (si == cx && (int16_t)lo > S16(p + 0x3eu))) {
            int8_t dl = (int8_t)(uint8_t)(0xceu - NR8(staff + 0x59u));
            int8_t al = (int8_t)b43, bl = (int8_t)b1a;
            if (al < dl && bl != 5 && bl != 6)
                bl = 7;
            else if (al < 0) {
                if (bl < 4) bl = 4;
            } else if (al < 0x32) {
                if (bl < 3) bl = 3;
            } else if (al < 0x4b) {
                if (bl < 2) bl = 2;
            } else if (bl < 1)
                bl = 1;
            b1a = (uint8_t)bl;
            I8(0x1a, b1a);                                   /* 0x8487d7 .. 0x84881b */
        }
    }
    /* 0x848824: the jump table 0x849cb8 */
    {
        const int32_t b1bs = (int8_t)b1b;
        switch ((int8_t)b1a) {
        case 1: d0c = d0c * K(0x968978u); break;
        case 3: d0c = d0c * K(0x9689d8u); break;
        case 4:
            d0c = d0c * K(0x969520u);
            if (b1bs > 0x17) {
                if (b1bs >= 0x20) break;
                d0c = d0c * K(0x968968u);
            }
            if (b1bs < 0x20 && NR8(staff + 0x22u)) d0c = d0c * K(0x968968u);
            break;
        case 5:
            d0c = d0c * K(0x969040u);
            if (b1bs < 0x20 && NR8(staff + 0x22u)) d0c = d0c * K(0x968968u);
            break;
        case 6:
            d0c = d0c * K(0x968e40u);
            if (b1bs < 0x20 && NR8(staff + 0x22u)) d0c = d0c * K(0x9689e0u);
            break;
        case 7: d0c = d0c * K(0x967898u); break;
        default: break;
        }
    }
L_8488df:
    if (d30) goto L_84899d;
L_8488eb:
    {
        int8_t al = (int8_t)NR8(NR32(staff + 0x1au) + 0x7eu);
        if (al < 1 || al > 3) al = 3;
        b56 = (uint8_t)(al * al);
        I8(0x56, b56);
        uint32_t n = NR32(staff + 0x61u);
        int32_t q = (int16_t)((S16(n + 0xdu) + S16(n + 0xbu) + S16(n + 9u)) / 3);
        I32(0x24, q);                                        /* 0x848925 */
        ebx = (uint32_t)FT(0x848939u, (double)q * K(0x968940u) - K(0x9688e8u));
    }
L_848943:
    edi = club;
    if (club == d30) goto L_8497c2;
L_848946:
    /* esi = staff, edi = club, ebx = the strength of the contract club (bx) */
    {
        uint32_t e = NR32(club + 0x57u);
        if (!e || NR32(e) == NR32(0x9cf764u))
            d0c = d0c * K(0x967880u);                       /* 0x84900c */
        else if (NR32(staff + 0x39u) == club) {
            uint32_t n = NR32(staff + 0x61u);
            if (n && S8(n + 0x45u) > 0xa) {
                I32(0x24, S8(n + 0x45u));                    /* 0x84898c */
                d0c = (double)S8(n + 0x45u) * d0c * K(0x967880u);
            }
        }
    }
    /* 0x84901a */
    {
        uint32_t n = NR32(staff + 0x61u);
        int32_t q = (S16(n + 0xdu) + S16(n + 0xbu) + S16(n + 9u)) / 3;
        I32(0x24, S16(club + 0x80u) - q);                    /* 0x849044 */
        q5c = (double)(S16(club + 0x80u) - q) * K(0x96a6b8u) + K(0x967890u);
        IF64(0x5c, q5c);                                     /* 0x84905d */
    }
    {
        const int32_t si = (int16_t)d1c, bx = (int16_t)ebx, df = si - bx;
        double st;
        if (!(uint8_t)a4) goto L_849147;
        if (!(d3c && (NR8(d3c + 0x45u) & 0x10u)) &&
            !(KS(ebx, staff, club), PUT(CSP(2), 0x84907du, staff, 0), c_00544590(CSP(2), 0x84907du, 0, staff, 0)))
            goto L_849147;
        {
            uint32_t n = NR32(staff + 0x61u);
            if (S16(n + 5u) * 50 >= S16(d30 + 0x80u)) goto L_849147;
            if (NR8(staff + 0x22u)) goto L_849147;
            if ((int8_t)b1b >= 0x18 && (int8_t)b1b <= 0x20) goto L_849147;
            if (S16(club + 0x80u) <= 0xdac) goto L_849147;
            if (S16(n + 0xbu) >= 0x157c) goto L_849147;
            uint32_t cn = NR32(club + 0x53u), cp, dp, dn;
            if (!cn || !(cp = NR32(club + 0x57u)) || !(dp = NR32(d30 + 0x57u))) goto L_849147;
            int32_t ax = S16(cp + 0x69u);
            if (ax <= 6 && ax <= S16(dp + 0x69u) - 3) goto L_849147;
            if (!(dn = NR32(d30 + 0x53u))) goto L_849147;
            if (S8(cn + 0x85u) < 0xa && S8(cn + 0x85u) < S8(dn + 0x85u)) goto L_849147;
            I32(0x24, df);
            st = (double)df * K(0x968968u);                 /* 0x849126 */
            goto L_849346;
        }
    L_849147:
        if (d3c && (NR8(d3c + 0x45u) & 0x10u) && si < bx) I32(0x24, bx - si);   /* 0x84916d */
        if (d3c && (NR8(d3c + 0x45u) & 0x10u) && si < bx && bx - si < 0x1388) {
            double e = (double)(bx - si);
            st = e * K(0x96f970u) * e;                      /* 0x849173 */
            goto L_849346;
        }
        if (si > bx) {
            /* 0x84918f */
            if (d3c && (NR8(d3c + 0x45u) & 1u))
                st = (double)df * K(0x968e18u);
            else
                st = ((double)S8(staff + 0x57u) * K(0x96f930u) + K(0x969040u)) * (double)df;
            I32(0x24, df);                                   /* 0x8491a7, 0x8491d9 */
            goto L_849346;
        }
        /* 0x8491ee */
        if ((int8_t)a5 > 3) {
            I32(0x24, df);                                   /* 0x8491fe */
            st = (double)df * K(0x968940u);
            goto L_849346;
        }
        if (!(d0c > K(0x9688b0u))) {
            I32(0x24, df);
            st = (double)df;                                /* 0x849334 */
            goto L_849346;
        }
        if (bx > 0x1b58 && si < 0x7d0 && (uint8_t)a4) {
            double t = KF(0x9689a8u) - (double)(bx - si) * KF(0x96f968u);
            double m = x87_c0(d0c, K(0x968ff8u)) ? d0c : K(0x968ff8u);
            if (!x87_c0c3(K(0x9688b0u), t * m))
                st = K(0x9688b0u) * K(0x967898u);           /* 0x849295 */
            else
                st = t * m * K(0x967898u);                  /* 0x8492a5 */
        } else
            st = d0c * K(0x967898u);                        /* 0x8492e0 */
        st = K(0x9689c0u) - st;                             /* 0x8492ea */
        if (x87_c0(st, K(0x967880u)))
            st = K(0x967880u);
        else if (st > K(0x967890u))
            st = K(0x967890u);
        I32(0x24, df);                                      /* 0x84932a (after 0x84924f) */
        st = st * (double)df;                               /* 0x849320 fimul */
    L_849346:
        edi = out;
        if (st > K(0x9689a0u) && x87_c0(d84, K(0x967890u))) {
            double t = st * K(0x968a98u);
            if (x87_c0(K(0x9688a8u), t)) t = K(0x9688a8u);
            double f = (t + (K(0x9688a8u) - t) * d84) * K(0x967898u);
            d0c = d0c * f;
            if (edi && x87_c0(f, K(0x968e48u))) orw(edi, 0x100000u);
        }
        /* 0x8493ca */
        st = st * K(0x96f960u) + K(0x967890u);
        double q24 = st;
        if (x87_c0(st, K(0x96a350u))) q24 = 0.001;          /* 0x3f50624dd2f1a9fc */
        if (d3c && (NR8(d3c + 0x46u) & 1u)) q24 = q24 * K(0x968940u);
        IF64(0x24, q24);                                    /* 0x8493d6 .. 0x84940f */
        double v = q24 * d0c;                               /* 0x849413 */
        if (edi) {
            if (x87_c0(q24, K(0x968e48u))) {
                if ((double)f50 > K(0x968978u) && d78 && !d80 && v > K(0x968928u) && (int8_t)b1a < 4 &&
                    (int8_t)b1a > 0 && (!d3c || !NR8(d3c + 0x49u)))
                    orw(edi, 0x400000u);
                else
                    orw(edi, 0x800000u);
            } else if (q24 > K(0x968940u) && (double)f50 > K(0x968978u) && !d78 && d80 &&
                       (!d30 || S16(d30 + 0x80u) < 0x1d4c) && (int8_t)a5 < 4 && (int8_t)a5 > 0 &&
                       (!d3c || !NR8(d3c + 0x49u)))
                orw(edi, 0x200000u);
        }
        if (!(uint8_t)a4) v = v * q24;                      /* 0x8494fb */
        if (d3c && (NR8(d3c + 0x45u) & 1u)) {
            v = v * q24;                                    /* 0x84951c */
            if (edi) {
                if (x87_c0(q24, K(0x9689b0u))) {
                    if ((double)f50 > K(0x968978u) && d78 && !d80 && v > K(0x968928u) && (int8_t)b1a < 4 &&
                        (int8_t)b1a > 0 && !NR8(d3c + 0x49u))
                        orw(edi, 0x400000u);
                    else
                        orw(edi, 0x800000u);
                } else if (q24 > K(0x968950u) && (double)f50 > K(0x968978u) && !d78 && d80 &&
                           (!d30 || S16(d30 + 0x80u) < 0x1d4c) && (int8_t)a5 < 4 && (int8_t)a5 > 0 &&
                           !NR8(d3c + 0x49u))
                    orw(edi, 0x200000u);
            }
        }
        /* 0x8495f8 */
        if ((uint8_t)a4) {
            uint32_t n = NR32(staff + 0x61u);
            if (S16(n + 0xbu) > bx && bx > si) {
                I32(0x24, df);                              /* 0x849616 */
                q5c = ((double)df * K(0x96a600u) + K(0x967890u)) * q5c;
                if (x87_c0(q5c, K(0x967880u))) q5c = 0.1;  /* 0x3fb999999999999a */
                IF64(0x5c, q5c);                            /* 0x84962e .. 0x849647 */
            }
            I32(0x24, (int8_t)b57);                         /* 0x849659, 0x849661 */
            double r = (double)(int8_t)b56 / (double)(int8_t)b57;
            v = v * r;
            if (edi && x87_c0(r, K(0x968e48u))) orw(edi, 0x1000000u);
        } else if (d30) {
            /* 0x849693 */
            int8_t cl = (int8_t)b56, dl = (int8_t)b57;
            if (cl != dl) {
                int32_t a24 = (int16_t)d6c > 0x1f4 ? (int16_t)d6c : 0x1f4;
                I32(0x1c, (int16_t)d68);                    /* 0x8496d2, 0x8496da */
                I32(0x24, (int8_t)dl);                      /* 0x8496bc, 0x8496eb */
                double r = ((double)cl * (double)(int16_t)d68) / ((double)a24 * (double)dl);
                if (!x87_c0c3(K(0x967898u), r))
                    r = K(0x967898u);
                else if (x87_c0(K(0x9688b0u), r))
                    r = K(0x9688b0u);
                v = v * r;                                  /* 0x849727 */
                if (NR32(NR32(club + 0x53u) + 0x71u) != NR32(NR32(d30 + 0x53u) + 0x71u) &&
                    x87_c0(r, K(0x967890u))) {
                    v = v * K(0x968918u);
                    if (edi) orw(edi, 0x2000000u);
                }
            } else {
                /* 0x849753 */
                uint32_t e = NR32(NR32(staff + 0x1au) + 0x71u), k = NR32(0x9cfa10u), e2;
                if (e && NR32(e) == k && (e2 = NR32(NR32(club + 0x53u) + 0x71u)) != 0 && NR32(e2) != k &&
                    e2 != NR32(NR32(d30 + 0x53u) + 0x71u)) {
                    v = v * K(0x968e00u);
                    if (edi) orw(edi, 0x2000000u);
                }
            }
        }
        /* 0x849799 */
        d0c = q5c * v;
        if (edi && x87_c0(q5c, K(0x968e48u))) orw(edi, 0x800000u);
        esi_t = (uint8_t)a4 ? d1c : d30;                    /* 0x849155 / 0x849186 / 0x849126, 0x849693 */
        goto L_8497c5;
    }

L_84899d:
    /* 0x84899d: the strength of the contract club d30, as 0x847966 does for the club */
    {
        uint32_t n = NR32(d30 + 0x53u);
        int8_t al = n ? (int8_t)NR8(n + 0x7eu) : 3;
        if (al < 1 || al > 3) al = 3;
        b56 = (uint8_t)(al * al);
        I8(0x56, b56);
    }
    {
        uint32_t p = NR32(d30 + 0x69u), sv, e;
        edi = (staff & 0xffff0000u) | NR16(d30 + 0x80u);    /* mov di: edi was the staff pointer */
        int32_t esiv = (int16_t)edi;
        int32_t d44s;
        if (p && (p = NR32(p + 0x38u)) != 0) {
            uint8_t al = NR8(p + 0x33u);
            if (!al)
                d44s = esiv / 2;
            else {
                int32_t c = (int8_t)al * esiv;
                int64_t pr = (int64_t)(int32_t)0x88888889 * (int64_t)c;
                int32_t q = (int32_t)(pr >> 32) + c;
                q >>= 3;
                q += (int32_t)((uint32_t)q >> 31);
                double st = (double)esiv * K(0x96d5e0u);
                I32(0x34, esiv);                             /* 0x848a04 */
                IF64(0x44, (double)q);                       /* 0x848a1c, 0x848a24 */
                if (!(st > (double)q)) st = (double)q;
                d44s = (int32_t)FT(0x848a39u, st);
            }
        } else {
            I32(0x34, esiv);                                 /* 0x848a52 */
            d44s = (int32_t)FT(0x848a60u, (double)esiv * K(0x96d5e0u));
        }
        I32(0x44, d44s);                                     /* 0x848a3e, 0x848a69 */
        /* 0x848a6d */
        e = NR32(d30 + 0x57u);
        if (!e)
            edx = edi;
        else if ((int16_t)edi >= 0x1d4c && (int32_t)NR32(d30 + 0x73u) > 0x88b8) {
            int32_t v = S16(e + 0x69u) * 500;
            edx = (uint32_t)(v > esiv ? v : esiv);
        } else {
            int32_t c = S16(e + 0x69u), e2 = esiv / 2 + c * 250, v = c * 500;
            I32(0x34, c * 125);                              /* 0x848aaf */
            edx = (uint32_t)(v > e2 ? v : e2);
        }
        d6c = edx;                                          /* 0x848adb */
        I32(0x6c, d6c);
        eax = NR32(d30 + 0x1dbu);
        if ((int32_t)eax <= -1 || (eax == NR32(0x9cf6f8u) && (int16_t)edi >= 0x1388)) {
            eax = NR32(NR32(0xae2d14u) + NR32(d30) * 6u);
            if ((int32_t)eax <= -1) goto L_848b9e;
        }
        {
            uint32_t c = eax * 107u + NR32(0xae23d0u);
            d78 = c;
            I32(0x78, c);
            if (!c) goto L_848b9e;
            eax = NR32(c);
            if (eax == NR32(0x9cf6e8u))
                ebx = 0x3a98u;
            else
                ebx = (d30 & 0xffff0000u) | (uint16_t)(NR16(c + 0x69u) * 0x258u);
            uint32_t tab = NR32(NR32(NR32(0xadadfcu) + eax * 4u) + 8u);
            KS(ebx, (uint32_t)esiv, d30);
            uint32_t r = nx_call(f_004a4850, CSP(1), 0x848b59u, tab, 1, &d30);
            if (r && !NR8(r + 4u)) {
                uint8_t pos = NR8(r + 0x72u);
                if (pos >= 1 && pos <= 0x10) {
                    I32(0x34, (int16_t)ebx);                 /* 0x848b74, 0x848b85 */
                    ebx = (uint32_t)FT(0x848b95u, (K(0x96af38u) - (double)pos * K(0x968a98u)) * (double)(int16_t)ebx);
                }
            }
            goto L_848bcf;
        }
    L_848b9e:
        {
            double st = (double)(int16_t)edx * K(0x9689b0u);
            if (!x87_c0(st, K(0x96d470u))) st = K(0x96d470u);
            I32(0x34, (int16_t)edx);                         /* 0x848ba1 */
            ebx = (uint32_t)FT(0x848bc4u, st);
        }
    L_848bcf:
        {
            uint32_t m = NR32(d30 + 0xcfu);
            double st;
            sv = (uint32_t)esiv;
            if (!m || !(e = NR32(m + 0x69u))) {
                st = (double)(int16_t)d6c * K(0x969040u);
                I32(0x34, (int16_t)d6c);                     /* 0x848bde, 0x848bfd */
                sv = (uint32_t)FT(0x848d0cu, st);
            } else {
                sv = (sv & 0xffff0000u) | NR16(e + 0xau);
                uint32_t t = NR32(0xb67a44u);
                if (t) {
                    uint32_t q = NR32(d30) * 73u + NR32(t);
                    int32_t dx = S16(q + 8u), cx = S16(q + 6u), ax = S16(q + 0xau);
                    st = ((double)ax + (double)dx) * K(0x9689e0u) + (double)cx * K(0x968968u);
                    I32(0x34, cx);                           /* 0x848c3e .. 0x848c53 */
                    int16_t v = (int16_t)FT(0x848c69u, st);
                    double r;
                    if (v < 0x1388) {
                        double a = K(0x9688a0u) - (double)v * K(0x96a618u);
                        double b = (double)(int16_t)sv;
                        double qq = b / a;
                        IF64(0x34, qq);                      /* 0x848c77 .. 0x848c9a */
                        r = b - a * K(0x968908u);
                        if (qq > r) r = qq;
                    } else {
                        double a = (double)v * K(0x96a5c0u) + K(0x968968u);
                        double b = (double)(int16_t)sv;
                        double qq = b * a;
                        IF64(0x34, qq);                      /* 0x848cc4 .. 0x848ce7 */
                        r = a * K(0x968908u) + b;
                        if (x87_c0(qq, r)) r = qq;
                    }
                    sv = (uint32_t)FT(0x848d0cu, r);
                }
            }
        }
        /* 0x848d13: the finances of the contract club */
        edi = (d30 & 0xffff0000u) | NR16(d30 + 0x80u);
        {
            KS(ebx, sv, edi);
            PUT(CSP(1), 0x848d2au, d30);
            uint32_t fin = c_005a0590(CSP(1), 0x848d2au, NR32(0xae2a38u), d30);
            if (fin && b56 == 1 && d3c && !NR32(d3c + 0x45u)) {
                NW32(CSP(0), 0x848d5du);
                uint8_t band = (uint8_t)c_005986b0(CSP(0), 0x848d5du, fin);
                if (band == 0xfeu) {
                    if (out) orw(out, 0x40000000u);
                } else if (band == 1 || band == 2) {
                    double st = (double)(int16_t)edi * (band == 1 ? K(0x968928u) : K(0x968940u));
                    double q = (double)((int16_t)edi + (band == 1 ? 0x2ee : 0x5dc));
                    IF64(0x34, q);                           /* 0x848d74 .. 0x848dcb */
                    if (!(st > q)) st = q;
                    edi = (uint32_t)FT(band == 1 ? 0x848de0u : 0x848da4u, st);
                }
            }
        }
        /* 0x848df6 */
        {
            int16_t ax = (int16_t)NR16(NR32(d30) * 9u + NR32(ecx + 0xdcu) + 5u);
            if ((int16_t)edi > ax) ax = (int16_t)edi;
            I32(0x24, ax);                                   /* 0x848e18, 0x848e29 */
            uint32_t c = (uint32_t)FT(0x848e39u, (double)(int16_t)edi * K(0x96a5d0u) + (double)ax * K(0x969510u));
            double st = (double)(int16_t)ebx * (double)f50 + (double)(int16_t)d6c * (double)f7c;
            st = st + (double)(int16_t)d44s * (double)f5c;
            st = st + (double)(int16_t)c;
            st = st + (double)(int16_t)sv;
            /* 0x848e89: [FR + 0x58] from g_mem. When club is the contract club, this call never wrote it (0x847dc4 is
             * on the other path): the original reads the bytes a previous call left there. */
            float f58;
            memcpy(&f58, fb + 0x58, 4);
            st = st / (double)f58;
            I32(0x24, (int16_t)sv);                          /* 0x848e46 .. 0x848e81 */
            edi = (uint32_t)FT(0x848e8du, st);
        }
        if (!(uint8_t)a4 && (KS(ebx, sv, edi), nx2(f_005444a0, CSP(2), 0x848ea6u, 0, staff, 0))) {
            I32(0x24, (int16_t)edi);                         /* 0x848eb0 */
            edi = (uint32_t)FT(0x848ebeu, (double)(int16_t)edi * K(0x9689d8u));
        }
        /* 0x848ec5 */
        {
            uint8_t cl = NR8(d30 + 0x64u);
            if (cl != 1) {
                if (!(d3c && (NR8(d3c + 0x45u) & 0x10u) && !NR8(staff + 0x22u))) {
                    int32_t e2 = (int16_t)edi, lim = e2 - 0x7d0, h = e2 / 2;
                    edi = (uint32_t)(h < lim ? h : lim);
                }
                if (cl == 3) {
                    int32_t e2 = (int16_t)edi, lim = e2 - 0x7d0, h = e2 / 2;
                    edi = (uint32_t)(h < lim ? h : lim);
                }
            }
        }
        /* 0x848f20 CONTRACT_MANAGER::get_squad_placement(staff, contract club) */
        KS(d30, staff, edi);
        if ((uint8_t)nx2(f_004cbb60, CSP(2), 0x848f2du, NR32(0xae1050u), staff, d30) == 3u) {
            I32(0x24, (int16_t)edi);                         /* 0x848f34 */
            edi = (uint32_t)FT(0x848f42u, (double)(int16_t)edi * K(0x968e40u));
        }
        {
            I32(0x24, (int16_t)edi);                         /* 0x848f4c */
            int64_t w = FT(0x848f60u, (double)(int16_t)edi * K(0x968940u) - K(0x9688e8u));
            ebx = (uint32_t)w;
            uint32_t nn = NR32(d30 + 0x53u);
            if (!nn) goto L_848943;
            edi = club;
            if (club == d30) goto L_8497c2;
            /* 0x848f83 */
            double x = (double)((int16_t)ebx + 0x1388);
            uint32_t edxv = (d30 & 0xffffff00u) | NR8(nn + 0x77u);  /* edx = d30 (0x848f65), then mov dl */
            q5c = x * K(0x968d78u) * x;                    /* 0x848fb0: fstp qword [FR + 0x5c] */
            I32(0x24, (int16_t)ebx + 0x1388);                /* 0x848f8f */
            IF64(0x5c, q5c);
            KS(ebx, staff, club);
            PUT(CSP(4), 0x848fbbu, staff, d30, edxv, 1);
            double lang = (double)(int8_t)c_007c6830(CSP(4), 0x848fbbu, NR32(0xb74350u), staff, d30, edxv, 1);
            double a = lang * K(0x967880u), b = q5c / (K(0x96f938u) - lang * K(0x96a648u));
            IF64(0x24, b);                                   /* 0x848fbe .. 0x848fe4 */
            if (!(a > b)) a = b;
            a = a + K(0x968918u);
            d0c = d0c / a;                                  /* 0x848fff fdivr */
            goto L_848946;
        }
    }
L_8497c2:
    edi = out;
    esi_t = staff;
L_8497c5:
    if (d30 && d30 != club) {
        int32_t si = S16(NR32(staff + 0x61u) + 7u);
        esi_t = (esi_t & 0xffff0000u) | (uint16_t)si;      /* 0x8497e2 mov si */
        if (si > 0x82) {
            ebx = d30;                                      /* 0x8497f1 */
            int32_t c = S16(d30 + 0x80u);
            int64_t pr = (int64_t)(int32_t)0x88888889 * (int64_t)c;
            int32_t q = (int32_t)(pr >> 32) + c;
            q >>= 5;
            q += (int32_t)((uint32_t)q >> 31);
            if (si > q && (int8_t)b1b < 0x1a) {
                /* 0x849836 key_nation_club_in_season(contract club, FR + 0x98, FR + 0x90) */
                const uint32_t a[3] = {d30, FR + 0x98u, FR + 0x90u};
                KS(d30, esi_t, out);
                uint32_t ok = nx_call(f_00669bd0, CSP(3), 0x84983bu, 0, 3, a);
                FB_SYNC(0x90, 0x10);
                if (ok && (int8_t)b43 > 0 && d3c) {
                    uint16_t ax = NR16(d3c + 0x2fu), cx = NR16(FR + 0x92u);
                    if ((cx < ax || (cx == ax && S16(FR + 0x90u) < S16(d3c + 0x2du))) && !NR32(d3c + 0x45u) &&
                        !NR8(d3c + 0x49u)) {
                        PUT(CSP(5), 0x8498a5u, club, 1, 1, 0, 0);
                        if (!c_00600a50(CSP(5), 0x8498a5u, 0, club, 1, 1, 0, 0) || S8(staff + 0x5au) > 0xf) {
                            int32_t days = (int32_t)nx2(f_0054cdb0, CSP(2), 0x8498cfu, FR + 0x90u, NR32(0xae2c90u),
                                                        NR32(0xae2c94u));
                            if (days < 0x96) {
                                if (edi) orw(edi, 0x80000000u);
                                RET(K(0x9689a0u));
                            }
                        }
                    }
                }
            }
        }
    }
    /* 0x8498e9 */
    if (!a3 || (uint8_t)a4) RET(d0c);
    if (x87_c0(d0c, K(0x968f98u))) RET(d0c);
    {
        KS(ebx, esi_t, out);
        nx_call(f_0085e410, FR - 4u, 0x849920u, FR + 0xa0u, 0, NULL);   /* STAFF_CONTRACT at FR + 0xa0 */
        FB_SYNC(0xa0, 0x50);
        I8(0xf8, 2);                                        /* 0x84992a */
        KS(ebx, esi_t, club);
        PUT(CSP(1), 0x849937u, club);
        uint32_t fin = c_005a0590(CSP(1), 0x849937u, NR32(0xae2a38u), club);
        if (!fin) RET(K(0x9689a0u));
        const uint32_t da[6] = {staff, club, 0, a5, 0xb, 0};
        KS(a5, fin, staff);
        double q44 = nx_call_f(f_00864550, CSP(6), 0x84995cu, FR + 0xa0u, 6, da);
        FB_SYNC(0xa0, 0x50);
        IF64(0x44, q44);                                    /* 0x84995c */
        const uint32_t wa[2] = {staff, a5};
        int32_t maxw = (int32_t)nx_call(f_005968d0, CSP(2), 0x849969u, fin, 2, wa);
        I32(0x24, maxw);                                    /* 0x849969 */
        double q1c = 0.0;
        q5c = (double)maxw;                                 /* 0x849981 */
        IF64(0x5c, q5c);
        double s = d0c;
        double m = K(0x967880u) > s ? K(0x967880u) : s;
        double q34 = K(0x968e38u) / m;
        if (x87_c0(q34, K(0x9689d8u))) q34 = 0.9;          /* 0x3feccccccccccccd */
        IF64(0x34, q34);                                    /* 0x8499aa .. 0x8499c9 */
        double t = q34 * q44;
        IF64(0x44, t);                                      /* 0x8499df */
        if (d3c) {
            if (d64 & 0x100u) q1c = 10.0;
            KS(d3c, d64, staff);
            PUT(CSP(2), 0x849a14u, staff, d30);
            if (c_00544520(CSP(2), 0x849a14u, 0, staff, d30)) q1c = q1c + K(0x9688b0u);
            int32_t al = S8(d3c + 0x3du);
            if (al < 0) {
                I32(0x24, al);                              /* 0x849a33 */
                q1c = q1c - (double)al * K(0x968918u);
            }
            if (d64) {
                I32(0x24, S8(d3c + 0x44u));                 /* 0x849a51 */
                q1c = q1c - (double)S8(d3c + 0x44u) * K(0x968918u);
            }
            if (K(0x9689a0u) > q1c)
                q1c = 0.0;
            else if (x87_c0(K(0x968ea8u), q1c))
                q1c = 20.0;
        }
        IF64(0x1c, q1c);                                    /* 0x84996d .. 0x849aa3 */
        /* 0x849ab3: st0 = t, st1 = s */
        if (t * K(0x96a5d0u) > q5c) RET(K(0x9689a0u));
        if (t > q5c) {
            double u = t * K(0x968968u);
            if (q5c > u) u = q5c;
            t = (t * (K(0x968ea8u) - q1c) + u * q1c) * K(0x967888u);
        }
        double X = t;
        if (t > q5c && t > K(0x9689a0u)) {
            double w = q5c / t;
            if (x87_c0(w, K(0x968e40u))) RET(K(0x967880u));
            s = s * w;
            X = q5c;
        }
        /* 0x849b65 */
        if (!d3c) RET(s);
        double y = (double)(int32_t)NR32(d3c + 0xcu);
        if (x87_c0(y, K(0x9688b0u))) y = K(0x9688b0u);
        double Z = d30 == club ? y / X : X / y;
        if (K(0x967880u) > Z)
            Z = K(0x967880u);
        else {
            if (x87_c0(K(0x9688b0u), Z)) RET(s * K(0x9688b0u));
            if (!x87_c0(Z, K(0x967890u))) RET(s * Z);
        }
        /* 0x849baf */
        RET(s * ((((K(0x968ea8u) - q1c) * Z + q1c) * K(0x967888u)) / q34));
    }
#undef CSP
}
