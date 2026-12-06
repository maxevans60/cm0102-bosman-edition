/* Native match_man.cpp, slice N-select (native.h, docs/research/2026-12-06-native-select.md).
 *
 * 0x6e6340 match_man_score_player_for_selection, cdecl (staff P, short mask, int flags, club C, int a5, staff V),
 * ret 0, eax. The team selection and the transfer search call it (0x840d80, 0x83cb40, 0x83f3a0 and others).
 * Frame: sub esp 0x50 and four pushes, so the body's esp is B = sp - 0x60; the arguments are at B + 0x64 .. 0x78.
 * Locals live in C variables named after their offset from B (L14 is [B + 0x14]). The function writes its own
 * argument slots (a1 at 0x6e8194.., a2 at 0x6e8314, a4 at 0x6e85e9, a5 at many places, a6 at 0x6e7ac6); those bytes
 * are above the esp after the return, so the native code keeps a mirror of each slot and writes the five slots back
 * to g_mem at every return. The x87 values that the original stores as float32 in the a5 slot and loads back go
 * through the same slot mirror (a5 is an int at some times and a float32 at others).
 *
 * Reads of g_mem: the staff record P (+0x00 id, +0x18 age byte, +0x1a nation, +0x1e second nation, +0x22,
 * +0x39 club, +0x3e date, +0x56, +0x59, +0x5b, +0x61 player record), the player record ([P + 0x61], +0x07..+0x45,
 * +0x4f), the viewer V (+0x3e date, +0x69), the club C (+0x53 nation, +0x80 reputation, +0xcf), [V or manager
 * + 0x69] (+0x0e..+0x22), [L28 + 0x59], the contract (+0x3d, +0x3e, +0x3f, +0x44, +0x45, +0x4f), the work permit
 * (+4, +6), the nation (+0x76, +0x77, +0x8e, +0x53 / +0x57 / +0x69 of the staff's club), the injury record
 * (+0x28, +0x2c), the constants 0x967888..0x970a70, the table 0xa15d50 (int per rating), [0xae1050], [0xae23b4],
 * [0xae2364] (staff count), the game date 0xae2c90, [0xb63d28], [0xb74350] (+0x10, +0x18), [0xde1f54].
 * Writes of g_mem: [0xae1080] (the last contract, 0x6e6a37, 0x6e8265, 0x6e82c9, 0x6e8427), the argument slots
 * sp + 4 .. sp + 0x18 (all but a3), the Date out buffers B + 0x50 and B + 0x2c (by Date::sub_days, below the esp
 * after the return), and what the callees write.
 * Calls: 0x62c590 Injury::get_condition, 0x4cf5f0, 0x4cf5a0, 0x5407e0, 0x5b7d20, 0x54c8e0 Date::sub_days, 0x7c1e30
 * PlayerStats::get_stat (float), 0x7c1950, 0x6e86d0, 0x62ed70 Injury::get_player_injury (exact: it can open a
 * file), 0x7c6830, 0x54cdb0 Date::days_since, 0x5444a0, 0x547d30, 0x547d60, 0x547840, 0x547810, 0x8c7260,
 * 0x8c7560, 0x62c3d0 Injury::get_fatigue (native here), _ftol 0x945640 (n_ftol). No utils_random call.
 * Every callee is called with the empty x87 stack, as in the original.
 *
 * 0x62c3d0 Injury::get_fatigue, thiscall (Injury this, int staff), ret 4: 0 when staff >= [0xae2364] (signed,
 * 0x62c3da); else movsx word [[this] + staff * 31 + 0xc] (0x62c3e3..0x62c3ec). Reads only; edx differs (the
 * original leaves staff * 31 or [0xae2364] in it; no caller here reads edx). */
#include "native.h"

/* The x87 rounds each operation: no fused multiply-add (clang contracts a * b - c by default on arm64). */
#pragma STDC FP_CONTRACT OFF

NATIVE_IMPL(006e6340);
NATIVE_IMPL(0062c3d0);

/* The recompiled callees outside the set. */
void f_0062c590(void);
void f_005b7d20(void);
void f_007c1e30(void);
void f_007c1950(void);
void f_0054cdb0(void);
void f_005444a0(void);
void f_00547d30(void);
void f_00547d60(void);
void f_00547840(void);
void f_00547810(void);
void f_008c7260(void);

uint32_t n_0062c3d0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    NW32(sp, ra);                                                               /* the call's stack bytes, as the */
    NW32(sp + 4u, a1);                                                          /* original caller leaves them */
    if ((int32_t)a1 >= (int32_t)NR32(0xae2364u)) return 0;                       /* 0x62c3d0..0x62c3e0 */
    return (uint32_t)(int32_t)(int16_t)NR16(a1 * 31u + NR32(ecx) + 0xcu);        /* 0x62c3e3..0x62c3ec */
}

/* ---- helpers ---- */
#define S8(a) ((uint32_t)(int32_t)(int8_t)NR8(a))
#define S16(a) ((uint32_t)(int32_t)(int16_t)NR16(a))
#define I32(x) ((int32_t)(x))
#define SAR(x, n) ((uint32_t)((int32_t)(x) >> (n)))
#define SHR31(x) ((uint32_t)(x) >> 31)
#define KD(a) NRF64(a)                                  /* a double constant of the original */
#define KF(a) ((double)NRF32(a))                        /* a float constant of the original */
#define TBL(i) NR32(0xa15d50u + 4u * (uint32_t)(i))     /* the int table at 0xa15d50 */

/* edx of a one-operand imul by a magic number */
static inline uint32_t mh(uint32_t m, uint32_t x) { return (uint32_t)(((int64_t)(int32_t)m * (int32_t)x) >> 32); }
static inline uint32_t idiv32(uint32_t a, uint32_t b) { return (uint32_t)((int32_t)a / (int32_t)b); }
static inline float u2f(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
static inline uint32_t f2u(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
/* fcom / fcomp, then fnstsw and test ah: unordered sets C0, C2 and C3. */
static inline int x_gt(double a, double b) { return a > b; }           /* test ah, 0x41 gives zero */
static inline int x_lt(double a, double b) { return !(a >= b); }       /* test ah, 1 gives non-zero */
static inline int x_eq(double a, double b) { return !(a < b) && !(a > b); } /* test ah, 0x40 gives non-zero */

/* The date of staff record s (+0x3e day word, +0x40 year word) is after the Date d (dlo, the first dword of 8):
 * the compare at 0x6e67ac..0x6e67c6 and its copies: year unsigned, then day signed (setl). */
static inline int date_before_staff(uint32_t dlo, uint32_t s)
{
    uint16_t dy = (uint16_t)(dlo >> 16), sy = NR16(s + 0x40u);
    if (dy < sy) return 1;
    if (dy > sy) return 0;
    return (int16_t)(uint16_t)dlo < (int16_t)NR16(s + 0x3eu);
}
/* 0x6e680a..0x6e6832: days from the staff date to the game date, 365 a year. */
static inline uint32_t days_from_staff(uint32_t s)
{
    uint32_t e = (uint32_t)NR16(0xae2c92u) - (uint32_t)NR16(s + 0x40u);
    e = e * 365u;
    return e - S16(s + 0x3eu) + S16(0xae2c90u);
}
/* The test of 0x6e6799..0x6e6808 (and 0x6e6b45.., 0x6e6d65..), once the club is P's club and V is set: V's date
 * is before P's, and the game date less 365 days (Date::sub_days into out) is also before P's. The original copies
 * each date into a pair of stack slots (lo, hi). Gives 0 (V's date not before), 1 (sub_days called, its date not
 * before) or 2. */
static inline int recent_signing(uint32_t P, uint32_t V, uint32_t out, uint32_t sp_c, uint32_t ra, uint32_t *lo,
                                 uint32_t *hi)
{
    *lo = NR32(V + 0x3eu);
    *hi = NR32(V + 0x42u);
    if (!date_before_staff(*lo, P)) return 0;
    uint32_t r = c_0054c8e0(sp_c, ra, 0xae2c90u, out, 0x16d);
    *lo = NR32(r);
    *hi = NR32(r + 4u);
    return date_before_staff(*lo, P) ? 2 : 1;
}

/* _ftol 0x945640 at esp B (no pending pushes at any site here), called from site: the value and the 20 bytes that
 * the original leaves below B (open item 85: the game reads stack bytes that earlier calls left, crt.c). The call
 * writes its return address at B - 4, then push ebp (the original's ebp, given), fnstcw at B - 10, the cut control
 * word at B - 12, fistp qword at B - 20. */
static inline uint32_t ftol_at(uint32_t B, uint32_t site, uint32_t ebp, double v)
{
    int64_t r = n_ftol64(v);
    NW32(B - 4u, site + 5u);
    NW32(B - 8u, ebp);
    NW16(B - 10u, fpu.cw);
    NW16(B - 12u, (uint16_t)(fpu.cw | 0x0c00u));
    NW32(B - 20u, (uint32_t)(uint64_t)r);
    NW32(B - 16u, (uint32_t)((uint64_t)r >> 32));
    return (uint32_t)(uint64_t)r;
}
#define FT(site, ebp_, v) ftol_at(B, (site), (ebp_), (v))

uint32_t n_006e6340(uint32_t sp, uint32_t ra, uint32_t ecx_in, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4,
                    uint32_t a5, uint32_t a6)
{
    (void)ra;
    (void)ecx_in;
    const uint32_t B = sp - 0x60u;
    /* argument slot mirrors */
    uint32_t A1 = a1, A2 = a2, A4 = a4, A5 = a5, A6 = a6;
    const uint32_t P = a1, F = a3, C = a4, V = a6;
    uint32_t PR = 0, eax, ecx, edx, ebx, edi, ebp;
    uint32_t L14 = 0, L18 = 0, L1c = 0, L20 = 0, L24 = 0, L28 = 0, L2c = 0xffffffffu, L34 = 0, L38 = 0x64,
             L3c = 0x2710, L40 = 0, L44 = 0, L50 = 0, L58 = 0;
    uint8_t B11 = 0, B12 = 0, B13 = 0, bl = 0;
    uint32_t ret;
    double st, s2, t;
    /* The stack temporaries B + 0x48 .. 0x5c that the original writes (wm: a bit per dword), for the frame that the
     * native code leaves at the return (r_ret). stage 1: past 0x6e6452. */
    uint32_t m48 = 0, m4c = 0, m50 = 0, m54 = 0, m58 = 0, m5c = 0, wm = 0, stage = 0;
    const uint32_t c_ebx = cpu.ebx, c_ebp = cpu.ebp, c_esi = cpu.esi, c_edi = cpu.edi;
#define W48(v) (m48 = (v), wm |= 1u)
#define W50(v) (m50 = (v), wm |= 4u)
#define W58(v) (m58 = (v), wm |= 0x10u)
#define WQ(d, lo, hi, bits) do { uint64_t q_; double d_ = (d); memcpy(&q_, &d_, 8); lo = (uint32_t)q_;          \
                                 hi = (uint32_t)(q_ >> 32); wm |= (bits); } while (0)

    /* 0x6e6340..0x6e637d */
    edi = 0;
    if (!P) goto r_none;
    PR = NR32(P + 0x61u);                                                       /* 0x6e6383 */
    if (!PR) goto r_none;
    L44 = F & 0x800u;                                                           /* 0x6e638e..0x6e6399 */
    if (!L44 || (F & 0x210000u)) {                                              /* 0x6e639d..0x6e63a5 */
        eax = nx_call(f_0062c590, B - 0xcu, 0x6e63b4u, NR32(0xb63d28u), 2, (const uint32_t[]){P, 0});
        L3c = eax;                                                              /* 0x6e63b7 */
        L38 = idiv32((uint32_t)(int32_t)(int16_t)eax, 100);                     /* 0x6e63b4..0x6e63cc */
    }
    B12 = NR8(P + 0x18u);                                                       /* 0x6e63d0..0x6e63d7 */
    if (NR32(0xae1050u))                                                        /* 0x6e63db..0x6e63f2 */
        L34 = c_004cf5f0(B - 0xcu, 0x6e63ecu, NR32(0xae1050u), P, C);
    else
        L34 = 0;
    if (I32(A5) > -1) B13 = 1;                                                  /* 0x6e63fa..0x6e6401 */
    if (V) {                                                                    /* 0x6e6406..0x6e6436 */
        eax = V;
        L1c = NR32(V + 0x69u);
    } else if (C && (eax = NR32(C + 0xcfu)) != 0)
        L1c = NR32(eax + 0x69u);
    else {
        L1c = 0;
        eax = 0;
    }
    L28 = eax;                                                                  /* 0x6e643c */
    L24 = c_005407e0(B - 0x10u, 0x6e6445u, 0, P, eax, 0);                      /* 0x6e6438..0x6e6446 */
    L40 = nx_call(f_005b7d20, B - 0x14u, 0x6e644fu, 0, 1, (const uint32_t[]){PR}); /* 0x6e6445..0x6e6452 */
    stage = 1;
    eax = L40;
    if (!(uint16_t)eax) {                                                       /* 0x6e6456..0x6e6460 */
        edi = 0xffffff9cu;
        L20 = edi;
    }

    /* 0x6e6464..0x6e665b: the position rating of the mask */
    ebx = A2;
    if (F & 0x400u) goto l_665b;
    if (ebx & 1) {
        uint32_t v = S8(PR + 0xfu);
        edi = edi + v * v - 0x12cu;                                             /* 0x6e647a..0x6e6483 */
    } else if (eax & 1)                                                         /* 0x6e648f: al, the 0x5b7d20 result */
        edi -= 0xc8u;
    else if (ebx & 2)
        edi += TBL(S8(PR + 0x10u));                                             /* 0x6e64a3 */
    else if (ebx & 4)
        edi += TBL(S8(PR + 0x11u));                                             /* 0x6e64b8 */
    else if ((uint16_t)ebx == 8) {                                              /* 0x6e64c8..0x6e64ef */
        int8_t a = (int8_t)NR8(PR + 0x16u), c;
        c = (int8_t)NR8(PR + 0x11u); if (c > a) a = c;
        c = (int8_t)NR8(PR + 0x12u); if (c > a) a = c;
        c = (int8_t)NR8(PR + 0x13u); if (c > a) a = c;
        edi += TBL((int32_t)a);
    } else if (ebx & 8) {                                                       /* 0x6e64fb..0x6e6525 */
        if (!(ebx & 0x800u) && !(ebx & 0x80u))
            edi += TBL(S8(PR + 0x12u));
        else
            edi += TBL(S8(PR + 0x16u));
    } else if (ebx & 0x10u) {                                                   /* 0x6e6531 */
        if (!(ebx & 0x800u) && !(ebx & 0x80u)) {
            if ((uint16_t)ebx == 0x10) {                                        /* 0x6e6555..0x6e657b */
                int8_t al = (int8_t)NR8(PR + 0x14u), cl = (int8_t)NR8(PR + 0x12u), b, dl;
                b = al > cl ? al : cl;
                dl = (int8_t)NR8(PR + 0x13u);
                if (b > dl) {
                    if (!(al > cl)) al = cl;
                } else
                    al = dl;
                edi += TBL((int32_t)al);
            } else {                                                            /* 0x6e6587..0x6e65c3 */
                uint32_t e = S8(PR + 0x14u) - 5u, c = S8(PR + 0x13u), d;
                uint32_t m = I32(e) > I32(c) ? e : c;
                d = S8(PR + 0x12u) - 5u;
                uint8_t al;
                if (I32(m) > I32(d))
                    al = (uint8_t)(I32(e) > I32(c) ? e : c);
                else
                    al = (uint8_t)d;
                L20 = L20 + TBL((int32_t)(int8_t)al);
                edi = L20;
            }
        } else {                                                                /* 0x6e65ca..0x6e65d9 */
            int8_t al = (int8_t)NR8(PR + 0x14u), cl = (int8_t)NR8(PR + 0x13u);
            if (!(al > cl)) al = cl;
            edi += TBL((int32_t)al);
        }
    } else if (ebx & 0x20u) {                                                   /* 0x6e65e2 */
        if (!(ebx & 0x800u) && !(ebx & 0x80u)) {                                /* 0x6e65f9..0x6e6633 */
            uint32_t e = S8(PR + 0x14u), c = S8(PR + 0x1au) + e;
            st = (double)I32(e);
            t = (double)I32(c) * KD(0x968968u);
            WQ(t, m58, m5c, 0x30u);                                             /* 0x6e6619 */
            L20 = c;
            if (!x_gt(st, t)) st = t;
            edi += TBL(FT(0x6e662eu, P, st));
        } else
            edi += TBL(S8(PR + 0x14u));                                         /* 0x6e663c */
    } else if (ebx & 0x40u)
        edi += TBL(S8(PR + 0x15u));                                             /* 0x6e664e */
    else
    l_665b:
        edi += 0x64u;                                                           /* 0x6e665b */

    /* 0x6e665e..0x6e674f: the second rating, into L20 */
    if (F & 0x200u)
        goto l_674c;
    if (ebx & 0x1000u)
        L20 = edi + (S8(PR + 0x1au) - 10u) * 10u;                               /* 0x6e6678 */
    else if (ebx & 0x80u)
        L20 = edi + (S8(PR + 0x18u) - 10u) * 10u;                               /* 0x6e6693 */
    else if (ebx & 0x100u) {                                                    /* 0x6e66b5..0x6e66d5 */
        uint32_t e = (uint32_t)(I32(S8(PR + 0x18u)) / 2), c = S8(PR + 0x19u);
        if (!(I32(e) > I32(c))) e = c;
        L20 = S8(PR + 0x30u) + edi + (e * 5u - 0x3cu) * 2u;
    } else if (ebx & 0x200u)
        L20 = edi + (S8(PR + 0x19u) - 10u) * 10u;                               /* 0x6e66e8 */
    else if (ebx & 0x400u) {                                                    /* 0x6e6708..0x6e6728 */
        uint32_t e = (uint32_t)(I32(S8(PR + 0x17u)) / 2), c = S8(PR + 0x19u);
        if (!(I32(e) > I32(c))) e = c;
        L20 = S8(PR + 0x3bu) + edi + (e * 5u - 0x3cu) * 2u;
    } else if (ebx & 0x800u)
        L20 = edi + (S8(PR + 0x17u) - 10u) * 10u;                               /* 0x6e6739 */
    else {
    l_674c:
        edi += 0x64u;                                                           /* 0x6e674c */
        L20 = edi;
    }

    /* 0x6e6753..0x6e687d: the current ability */
    if (F & 0x40u) {
        B11 = 1;                                                                /* 0x6e6767 */
        edi = idiv32(S16(PR + 0xbu), 50);                                       /* 0x6e675e..0x6e677b */
        L18 = edi;
        int rs = 0;
        if (C == NR32(P + 0x39u) && V) {
            wm |= 0x30u;
            rs = recent_signing(P, V, B + 0x50u, B - 0xcu, 0x6e67e0u, &m58, &m5c);
            if (rs) {
                m50 = NR32(B + 0x50u);
                m54 = NR32(B + 0x54u);
                wm |= 0xcu;
            }
        }
        if (rs == 2) {
            W48(days_from_staff(P));                                            /* 0x6e6834 */
            st = (double)I32(m48);                                              /* 0x6e6838 */
            st = st * KD(0x96a350u);
            st = KD(0x968fa8u) - st;
            st = st * (double)I32(L18);
            edi = FT(0x6e684cu, P, st);                                                   /* 0x6e684c..0x6e6853 */
            L18 = edi;
        }
        if (B13 && I32(edi * 200u) < I32(A5)) goto r_none;                      /* 0x6e6857..0x6e686e */
    } else
        edi = L18;                                                              /* 0x6e687d */

    /* 0x6e6881.. */
    if (F & 0x10u) {                                                            /* 0x6e688a..0x6e68ee */
        B11++;
        st = (double)I32(S16(PR + 9u));
        W48(S16(NR32(P + 0x1au) + 0x8eu));                                      /* 0x6e6894, 0x6e68aa */
        t = (double)I32(m48) * KD(0x96a5c0u);
        t = KD(0x96d640u) - t;
        t = t * KD(0x968ff8u);
        edi += FT(0x6e68c6u, P, st / t);
        L18 = edi;
        if (B13 && I32(idiv32(edi * 200u, (uint32_t)(int32_t)(int8_t)B11)) < I32(A5)) goto r_none;
    }
    if (F & 0x20u) {                                                            /* 0x6e68f0..0x6e6937 */
        B11++;
        edi += idiv32(S16(PR + 0xdu), 50);
        L18 = edi;
        if (B13 && I32(idiv32(edi * 200u, (uint32_t)(int32_t)(int8_t)B11)) < I32(A5)) goto r_none;
    }
    L58 = F & 4u;                                                               /* 0x6e693d..0x6e6942 */
    W58(L58);
    if (L58 && I32(NR32(P)) < I32(NR32(0xae2364u))) {                           /* 0x6e6946..0x6e6984 */
        st = nx_call_f(f_007c1e30, B - 0x14u, 0x6e6969u, NR32(0xb74350u), 4,
                       (const uint32_t[]){PR, 5, 0x12, 0x40d00000u});
        eax = FT(0x6e696fu, P, st * KD(0x968ea8u));
        if (eax) {
            B11++;
            edi += eax;
            L18 = edi;
        }
    }
    if (F & 0x80u) {                                                            /* 0x6e6988 */
        if (B11) {
            ebx = idiv32(edi * 50u, (uint32_t)(int32_t)(int8_t)B11);            /* 0x6e6995..0x6e69a7 */
            L24 = ebx;
        } else
            ebx = L24;
        eax = c_006e86d0(B - 0x18u, 0x6e69c4u, 0, L28, P, C, 2, ebx);           /* 0x6e69b1..0x6e69bf */
        B11++;                                                                  /* 0x6e69c4..0x6e69d1 */
        L2c = eax;
        edi += (uint32_t)(int32_t)(int16_t)eax;
        L18 = edi;
        if (B13 && I32(idiv32(edi * 200u, (uint32_t)(int32_t)(int8_t)B11)) < I32(A5)) goto r_none; /* 0x6e69e6 */
    } else
        ebx = L24;                                                              /* 0x6e6a0a */
    L50 = F & 0x100u;                                                           /* 0x6e6a0e..0x6e6a17 */
    W50(L50);
    if (L50) {
        if (B11) {                                                              /* 0x6e6a21 */
            uint32_t k = c_004cf5a0(B - 8u, 0x6e6a35u, NR32(0xae1050u), P);
            NW32(0xae1080u, k);                                                 /* 0x6e6a37 */
            uint32_t cp = k ? NR32(0xae23b4u) + NR32(k + 4u) * 0x245u : 0;      /* 0x6e6a3e..0x6e6a56 */
            uint32_t t25 = edi * 25u;                                           /* 0x6e6a5e..0x6e6a61 */
            if (cp == C) {                                                      /* 0x6e6a66..0x6e6a7b */
                uint32_t q = idiv32(t25, (uint32_t)(int32_t)(int8_t)B11);
                uint16_t w = (uint16_t)(NR16(NR32(P + 0x61u) + 7u) * 0x19u);
                ebx = q + ((q & 0xffff0000u) | w);
            } else
                ebx = idiv32(t25 * 2u, (uint32_t)(int32_t)(int8_t)B11);         /* 0x6e6a7f..0x6e6a89 */
            L24 = ebx;
        }
        eax = c_006e86d0(B - 0x18u, 0x6e6aa2u, 0, L28, P, C, 1, ebx);           /* 0x6e6a8f..0x6e6a9d */
        if ((int16_t)L2c > -1 && (int16_t)eax < (int16_t)L2c) eax = L2c;        /* 0x6e6aa5..0x6e6ab6 */
        B11++;                                                                  /* 0x6e6ab8..0x6e6ac7 */
        edi += (uint32_t)(int32_t)(int16_t)eax;
        L18 = edi;
        if (B13 && I32(idiv32(edi * 200u, (uint32_t)(int32_t)(int8_t)B11)) < I32(A5)) goto r_none; /* 0x6e6ad3 */
    }

    /* 0x6e6aec..0x6e6c88 */
    if ((F & 0x40000u) && I32(NR32(P)) < I32(NR32(0xae2364u))) {
        eax = (uint32_t)(int32_t)(int8_t)nx_call(f_007c1950, B - 8u, 0x6e6b17u, NR32(0xb74350u), 1,
                                                 (const uint32_t[]){PR});
        A5 = f2u((float)((double)I32(eax) * KD(0x968918u)));                    /* 0x6e6b1e..0x6e6b2f */
        int rs = 0;
        if (C == NR32(P + 0x39u) && V) {
            wm |= 3u;
            rs = recent_signing(P, V, B + 0x2cu, B - 0xcu, 0x6e6b8cu, &m48, &m4c);
            if (rs) L2c = NR32(B + 0x2cu);
        }
        if (rs == 2) {
            W48(days_from_staff(P));                                            /* 0x6e6be0 */
            double d = (double)I32(m48);
            t = (KD(0x969070u) - d) * KD(0x968eb0u);
            st = d * (double)u2f(A5);
            A5 = f2u((float)((t + st) * KD(0x968e10u)));                        /* 0x6e6bfc..0x6e6c04 */
        }
        st = (double)u2f(A5);                                                   /* 0x6e6c08..0x6e6c1b */
        if (x_gt(st, KD(0x968998u))) {
            bl = B11;                                                           /* 0x6e6c1d..0x6e6c44 */
            st = st * KD(0x96d638u) - KD(0x96d630u);
            A5 = (uint32_t)(int32_t)(int8_t)bl;
            edi += (uint32_t)(int32_t)(int8_t)FT(0x6e6c3au, P, st * (double)I32(A5));
            L18 = edi;
        } else if (x_gt(st, KD(0x9689a0u))) {                                   /* 0x6e6c4a..0x6e6c82 */
            bl = B11;
            st = (double)u2f(A5) * KD(0x96d628u) - KD(0x96d620u);
            A5 = (uint32_t)(int32_t)(int8_t)bl;
            edi += (uint32_t)(int32_t)(int8_t)FT(0x6e6c78u, P, st * (double)I32(A5));
            L18 = edi;
        } else
            bl = B11;
    } else
        bl = B11;                                                               /* 0x6e6c88 */

    /* 0x6e6c8c..0x6e7061: form */
    if ((F & 2u) && I32(NR32(P)) < I32(NR32(0xae2364u))) {
        A5 = 0x40d9999au;                                                       /* 0x6e6caa */
        int useL24 = 1;
        if (bl) {                                                               /* 0x6e6cb4..0x6e6ced */
            eax = idiv32(L18, (uint32_t)(int32_t)(int8_t)bl);
            if (I32(eax) > 0x96) {
                useL24 = 0;
                A5 = eax - 0x96u;
                st = (double)I32(A5) * KF(0x96d61cu) + KF(0x96d618u);
                if (x_gt(st, KD(0x96d610u))) st = KD(0x96d610u);
                A5 = f2u((float)st);                                            /* 0x6e6d2d */
            }
        }
        if (useL24 && (int16_t)L24 > 0x96) {                                    /* 0x6e6cef..0x6e6d2d */
            A5 = (uint32_t)(int32_t)(int16_t)L24 - 0x96u;
            st = (double)I32(A5) * KF(0x96d61cu) + KF(0x96d618u);
            if (x_gt(st, KD(0x96d610u))) st = KD(0x96d610u);
            A5 = f2u((float)st);
        }
        st = nx_call_f(f_007c1e30, B - 0x14u, 0x6e6d46u, NR32(0xb74350u), 4,      /* 0x6e6d31..0x6e6d41 */
                       (const uint32_t[]){PR, 6, 0x12, A5});
        A5 = f2u((float)st);                                                    /* 0x6e6d4d */
        int rs = 0;
        if (C == NR32(P + 0x39u) && V) {
            wm |= 3u;
            rs = recent_signing(P, V, B + 0x2cu, B - 0xcu, 0x6e6dacu, &m48, &m4c);
            if (rs) L2c = NR32(B + 0x2cu);
        }
        if (rs == 2) {
            W48(days_from_staff(P));                                            /* 0x6e6e08 */
            double d = (double)I32(m48);
            uint32_t q = idiv32(S8(NR32(P + 0x61u) + 0xfu), 10);                /* 0x6e6e0c..0x6e6e4b */
            t = (KD(0x969070u) - d) * KD(0x968eb0u);
            st = d * (double)u2f(A5);
            A5 = f2u((float)((t + st) * KD(0x968e10u)));                        /* 0x6e6e47 */
            if ((int32_t)(int8_t)B12 > I32(q + 0x22u)) {                        /* 0x6e6e4f */
                edi = NR32(0xb74350u);                                          /* 0x6e6e53..0x6e6e84 */
                double r = x_eq(NRF64(edi + 0x18u), KD(0x9689a0u)) ? KD(0x968998u)
                                                                   : NRF64(edi + 0x10u) / NRF64(edi + 0x18u);
                if (x_gt((double)u2f(A5), r)) {                                 /* 0x6e6e86..0x6e6ebc */
                    r = x_eq(NRF64(edi + 0x18u), KD(0x9689a0u)) ? KD(0x968998u)
                                                                : NRF64(edi + 0x10u) / NRF64(edi + 0x18u);
                    A5 = f2u((float)((r + (double)u2f(A5)) * KF(0x968f18u)));
                }
            } else
                edi = NR32(0xb74350u);
        } else
            edi = NR32(0xb74350u);                                              /* 0x6e6ec2 */
        st = (double)u2f(A5);                                                   /* 0x6e6ec8.. */
        if (x_gt(st, KD(0x968f10u))) {                                          /* 0x6e6ed9..0x6e6efc */
            st = st * KF(0x96af88u) - KF(0x96d608u);
            W48((uint32_t)(int32_t)(int8_t)bl);
            L18 += (uint32_t)(int32_t)(int8_t)FT(0x6e6ef4u, P, st * (double)I32(m48));
        } else if (x_gt(st, KD(0x968998u))) {                                   /* 0x6e6f02..0x6e6f38 */
            st = st * KD(0x96afc8u) - KD(0x96d510u);
            W48((uint32_t)(int32_t)(int8_t)bl);
            L18 += (uint32_t)(int32_t)(int8_t)FT(0x6e6f30u, P, st * (double)I32(m48));
        } else if (x_gt(st, KD(0x9689a0u))) {                                   /* 0x6e6f3e..0x6e6f74 */
            st = st * KF(0x96af88u) - KF(0x96d608u);
            W48((uint32_t)(int32_t)(int8_t)bl);
            L18 += (uint32_t)(int32_t)(int8_t)FT(0x6e6f66u, P, st * (double)I32(m48));
        }
        if (C) {                                                                /* 0x6e6f78..0x6e6f9b */
            eax = NR32(P + 0x39u);
            if (C == eax || (eax && NR32(C + 0x53u) == NR32(eax + 0x53u))) {
                A5 = f2u((float)((double)u2f(A5) * KD(0x9689d8u)));             /* 0x6e6fa1..0x6e6fab */
                s2 = nx_call_f(f_007c1e30, B - 0x14u, 0x6e6fc0u, edi, 4, (const uint32_t[]){PR, 1, 0x12, A5});
                if (x_gt(s2, KD(0x968998u))) {                                  /* 0x6e6fc0..0x6e6fee */
                    st = s2 * KD(0x96d628u) - KD(0x96d600u);
                    A5 = (uint32_t)(int32_t)(int8_t)bl;
                    L18 += (uint32_t)(int32_t)(int8_t)FT(0x6e6fe6u, P, st * (double)I32(A5));
                } else if (x_lt(s2, (double)u2f(A5))) {                         /* 0x6e6ff4..0x6e7028 */
                    st = s2 * KF(0x96d5f8u);
                    st = st / (double)u2f(A5);
                    A5 = (uint32_t)(int32_t)(int8_t)bl;
                    st = st - KF(0x96d5f8u);
                    L18 += (uint32_t)(int32_t)(int8_t)FT(0x6e701au, P, st * (double)I32(A5));
                }
                s2 = nx_call_f(f_007c1e30, B - 0x14u, 0x6e7045u, NR32(0xb74350u), 4, /* 0x6e7030..0x6e7040 */
                               (const uint32_t[]){PR, 6, 0x14, 0x3fb66666u});
                st = s2 * KD(0x968e30u) - KD(0x96d5f0u);                        /* 0x6e7045..0x6e7061 */
                A5 = (uint32_t)(int32_t)(int8_t)bl;
                L18 += FT(0x6e705cu, P, st * (double)I32(A5));
            }
        }
    }

    /* 0x6e7065..0x6e70e1 */
    if (bl) {
        ebx = idiv32(L18, (uint32_t)(int32_t)(int8_t)B11);                     /* 0x6e7069..0x6e707d */
        L14 = ebx;
        if (I32(ebx) > 0x96) {                                                  /* 0x6e7083..0x6e70a4 */
            A5 = ebx - 0x96u;
            ebx = FT(0x6e709du, P, (double)I32(A5) * KD(0x968940u) + KD(0x968f50u));
            L14 = ebx;
        }
    } else
        ebx = L14;
    if ((F & 8u) && I32(NR32(P)) < I32(NR32(0xae2364u))) {                     /* 0x6e70ae..0x6e70e1 */
        A5 = S8(PR + 0x45u);
        ebx += FT(0x6e70dau, P, (double)I32(A5) * KD(0x968940u) - KD(0x968e08u));
        L14 = ebx;
    }

    /* 0x6e70e5..0x6e74ac */
    if (F & 0x4000u) {
        uint8_t dl;
        edx = idiv32(0x1b58u - S16(C + 0x80u), 100);                           /* 0x6e70f2..0x6e7113 */
        dl = I32(edx) < 10 ? 10 : (uint8_t)edx;                                 /* 0x6e7115..0x6e711a */
        eax = NR32(P + 0x61u);
        int8_t lim;                                                             /* 0x6e711c..0x6e7139 */
        if (NR8(eax + 0xfu) == 0x14)
            lim = 0x24;
        else if (NR8(eax + 0x15u) == 0x14 || NR8(eax + 0x14u) == 0x14)
            lim = 0x22;
        else
            lim = 0x23;
        if ((int8_t)B12 > lim) {                                                /* 0x6e713b..0x6e718f */
            double num = (double)((int32_t)(int8_t)B12 - (int32_t)lim);
            ebx -= 5u;
            A5 = ebx;
            st = num / (double)(int32_t)(int8_t)dl;
            st = KD(0x967890u) - st;
            st = st * (double)I32(L14);
            t = (double)I32(ebx);
            WQ(t, m48, m4c, 3u);                                                /* 0x6e7175 */
            if (!x_lt(st, t)) st = t;
            ebx = FT(0x6e718au, P, st);
        }
        eax = c_0062ed70(B - 8u, 0x6e719du, NR32(0xb63d28u), P);               /* 0x6e7191..0x6e71a5 */
        if (eax) ebx -= S16(eax + 0x2cu);
        edi = L50;                                                              /* 0x6e71a7 */
        if (edi) {                                                              /* 0x6e71af..0x6e7208 */
            int8_t cl = (L40 & 1) ? 0x1d : 0x19;
            A5 = (uint32_t)(int32_t)(int8_t)B11;
            st = KD(0x968e38u) - (double)I32(A5) * KD(0x968f80u);
            if ((int8_t)B12 > cl && x_gt(st, KD(0x9689a0u))) {
                A5 = (uint32_t)((int32_t)(int8_t)B12 - (int32_t)cl);
                ebx -= FT(0x6e71fdu, P, (double)I32(A5) * st);
            }
        }
        if (!(A2 & 1u)) {                                                       /* 0x6e720a..0x6e729f */
            ecx = 0;
            for (uint32_t o = 0x19; o >= 0x10; o--) ecx += (uint32_t)(I32(S8(PR + o)) / 2);
            if (I32(ecx) > 0x23) {
                ecx -= 0x14u;
                ecx *= ecx;
                edx = mh(0x10624dd3u, ecx);
                edx = SAR(edx, 4);
                ebx += edx + SHR31(edx);
            }
        }
        A5 = S8(PR + 0x2fu) - 10u;                                              /* 0x6e72a1..0x6e72c1 */
        ebx += FT(0x6e72b6u, P, (double)I32(A5) * KD(0x96a670u));
        L14 = ebx;
        eax = NR32(C + 0x53u);                                                  /* 0x6e72c5..0x6e72d9 */
        if (eax && NR8(eax + 0x77u) != NR8(NR32(P + 0x1au) + 0x77u)) {
            eax = (eax & 0xffffff00u) | NR8(eax + 0x77u);                       /* 0x6e72d3: mov al, [eax + 0x77] */
            uint8_t cl = (uint8_t)c_007c6830(B - 0x14u, 0x6e72efu, NR32(0xb74350u), P, C, eax, 1);
            if (edi) {                                                          /* 0x6e72f5..0x6e7344 */
                uint32_t h = (uint32_t)(I32(S8(P + 0x56u)) / 2);
                uint8_t al = (uint8_t)(B12 - (uint8_t)h + 5u);
                A5 = (uint32_t)(int32_t)(int8_t)al;
                st = (double)(int32_t)(int8_t)cl;
                t = KD(0x96d5d0u) - (double)I32(A5) * KD(0x96d0e8u);
                WQ(t, m50, m54, 0xcu);                                          /* 0x6e732a */
                if (!x_gt(st, t)) st = t;
                cl = (uint8_t)FT(0x6e733fu, P, st);
            } else {                                                            /* 0x6e7348..0x6e7375 */
                st = (double)I32(L14) * KD(0x96d1e0u) - KD(0x9688a0u);
                A5 = (uint32_t)(int32_t)(int8_t)cl;
                if (x_lt((double)I32(A5), st)) cl = (uint8_t)FT(0x6e736cu, P, st);
            }
            uint8_t ag = NR8(P + 0x22u);                                        /* 0x6e7377..0x6e73a1 */
            if (ag && I32((uint32_t)ag * ag + S16(NR32(P + 0x1au) + 0x8eu)) > 0x1388 && (int8_t)cl <= 5) cl = 5;
            int32_t ci = (int8_t)cl;                                            /* 0x6e73a3..0x6e73af */
            if ((uint32_t)ci <= 9) {
                static const uint32_t ke[10] = {0x96a6a8u, 0x96d588u, 0x96d590u, 0x96d598u, 0x96d5a0u,
                                                0x96d5a8u, 0x96d5b0u, 0x96d5b8u, 0x96d5c0u, 0x96d5c8u};
                static const uint32_t kn[10] = {0x96d588u, 0x96d590u, 0x96d598u, 0x96d5a0u, 0x96d5a8u,
                                                0x96d5b0u, 0x96d5b8u, 0x96d5c0u, 0x96d5c8u, 0x968e50u};
                int e = NR8(NR32(P + 0x1au) + 0x76u) == 0xe;                    /* the cases 0x6e73b6..0x6e749f */
                ebx = FT(0x6e74a5u, P, (double)I32(L14) * KD(e ? ke[ci] : kn[ci]));       /* 0x6e74a5 */
                L14 = ebx;
            }
        }
    }

    /* 0x6e74b0..0x6e783d: the contract */
    edi = L34;
    if (edi && C && (F & 0x2000000u) && I32(NR32(P)) < I32(NR32(0xae2364u))) {
        eax = NR32(P + 0x39u);
        if (!eax) {                                                             /* 0x6e74ee..0x6e7513 */
            eax = nx_call(f_0054cdb0, B - 0xcu, 0x6e7500u, 0xae2c90u, 2,
                          (const uint32_t[]){NR32(P + 0x3eu), NR32(P + 0x42u)});
            if (I32(eax) > 0x3c) {
                ebx = FT(0x6e76b6u, P, (double)I32(L14) * KD(0x969040u));
                L14 = ebx;
            }
            goto l_76c1;
        }
        A5 = S16(eax + 0x80u) - 0x4e2u;                                         /* 0x6e7518..0x6e753d */
        uint16_t dx = NR16(C + 0x80u);
        L50 = (uint32_t)(int32_t)(int16_t)dx;
        W50(L50);                                                               /* 0x6e7539 */
        int16_t ax = (int16_t)(int8_t)NR8(edi + 0x3du);
        if (I32(L50) > I32(A5)) {                                               /* 0x6e7543.. */
            ax = (int16_t)(ax + 0x64);
            if (ax >= 0x7d) goto l_769d;
            st = KF(0x96d248u);                                                 /* 0x6e7550 */
            if (dx) {                                                           /* 0x6e755b..0x6e759c */
                st = (double)I32(A5) / (double)I32(L50);
                A5 = (uint32_t)(int32_t)ax;
                st = st * (double)I32(A5);
                st = st * KF(0x96d5d8u);
                if (x_gt(st, KD(0x967890u)))
                    st = KF(0x968e70u);
                else if (x_lt(st, KD(0x969040u)))
                    st = KF(0x96d248u);
            }
            int8_t al = (int8_t)B12;                                            /* 0x6e75a2..0x6e75c2 */
            if (al > 0x22)
                st *= KD(0x969040u);
            else if (al > 0x1e)
                st *= KD(0x969520u);
            else if (al > 0x1b)
                st *= KD(0x9689d0u);
            if (NR8(PR + 0xfu) == 0x14) {                                       /* 0x6e75c8..0x6e75e9 */
                if (al < 0x12)
                    st *= KD(0x969040u);
                else if (al < 0x14)
                    st *= KD(0x969520u);
                else
                    st *= KD(0x9689d0u);
            }
        } else {
            if (ax >= 0x19) goto l_769d;                                        /* 0x6e75f4 */
            int8_t cl = (int8_t)B12;
            if (cl <= 0x1e) goto l_769d;
            st = cl > 0x25 ? KF(0x968f18u) : cl > 0x22 ? KF(0x96d248u) : KF(0x96d364u); /* 0x6e760b..0x6e7625 */
            if ((int16_t)dx > 0x1482 && cl < 0x14) {                            /* 0x6e762b..0x6e765e */
                if (ax < (int16_t)0xffb5)
                    st = KF(0x968f18u);
                else if (ax < (int16_t)0xffe7)
                    st = KF(0x96d320u);
                else if (ax < 0)
                    st = KF(0x96d364u);
            }
            if (NR8(PR + 0xfu) == 0x14) {                                       /* 0x6e7664..0x6e7684 */
                if (cl < 0x12)
                    st *= KD(0x969040u);
                else if (cl < 0x15)
                    st *= KD(0x969520u);
                else
                    st *= KD(0x9689d0u);
            }
        }
        ebx = FT(0x6e7690u, P, (double)I32(L14) * st);                                    /* 0x6e768a..0x6e7699 */
        L14 = ebx;
    l_769d:
        if (nx_call(f_005444a0, B - 0xcu, 0x6e76a5u, 0, 2, (const uint32_t[]){P, 0})) { /* 0x6e769d..0x6e76bd */
            ebx = FT(0x6e76b6u, P, (double)I32(L14) * KD(0x9689d0u));
            L14 = ebx;
        }
    l_76c1: {
        int8_t cl = (int8_t)B12;                                                /* 0x6e76c1 */
        uint8_t al = NR8(P + 0x22u);
        uint32_t k = 0, ks = 0;                                                 /* k 0: no change; 1: ebx = 5 */
#define AGE(c, site) (k = (c), ks = (site))
        if (cl > 0x22) {                                                        /* 0x6e76ca..0x6e7742 */
            if (!al) AGE(0x9689e0u, 0x6e76dbu);
            else if (al < 8) AGE(0x968968u, 0x6e76f5u);
            else if (cl > 0x23 && al < 0x19) AGE(0x96a5d0u, 0x6e7714u);
            else if (al < 0xf) AGE(0x969040u, 0x6e772eu);
            else if (al >= 0x23) k = 0;
            else AGE(0x969520u, 0x6e77f3u);
        } else if (cl > 0x1b) {                                                 /* 0x6e7747..0x6e779c */
            if (!al) AGE(0x968968u, 0x6e775du);
            else if (al < 8) AGE(0x96a5d0u, 0x6e7777u);
            else if (al >= 0xf) k = 0;
            else AGE(0x9689b0u, 0x6e7795u);
        } else if (cl > 0x18) {                                                 /* 0x6e77a1..0x6e77db */
            if (!al) AGE(0x96a5d0u, 0x6e77b7u);
            else if (al < 8) AGE(0x969040u, 0x6e77ceu);
            else if (al >= 0xf) k = al > 0x14 ? 1 : 0;                          /* 0x6e782a */
            else AGE(0x969520u, 0x6e77f3u);
        } else if (cl > 0x15) {                                                 /* 0x6e77dd..0x6e7828 */
            if (!al) AGE(0x969520u, 0x6e77f3u);
            else if (al < 6) AGE(0x9689d8u, 0x6e780au);
            else if (al < 0xa) AGE(0x9689d0u, 0x6e7821u);
            else k = al > 0x14 ? 1 : 0;                                         /* 0x6e782a */
        } else
            k = al > 0xa ? 1 : 0;                                               /* 0x6e7830 */
#undef AGE
        if (k == 1) {
            ebx = 5;                                                            /* 0x6e7834 */
            L14 = ebx;
        } else if (k) {
            ebx = FT(ks, P, (double)I32(L14) * KD(k));
            L14 = ebx;                                                          /* 0x6e7839 */
        }
    }
    }

    /* 0x6e783d..0x6e791d: condition and injury */
    if (!L44) {
        edi = (uint32_t)(int32_t)(int16_t)L3c;                                  /* 0x6e784d */
        if (!(F & 0x200000u)) {                                                 /* 0x6e7852..0x6e7887 */
            eax = c_0062c3d0(B - 8u, 0x6e7868u, NR32(0xb63d28u), NR32(P));
            if ((int16_t)eax > 0x3e8) {
                eax = c_0062c3d0(B - 8u, 0x6e787du, NR32(0xb63d28u), NR32(P));
                edi += 0x1f4u - (uint32_t)(int32_t)(int16_t)eax;
            }
        }
        if (I32(edi) < 0x1388) {                                                /* 0x6e7889..0x6e78a9 */
            ret = edi + ((L20 * 5u - 0x2710u) * 5u) * 4u;
            goto r_ret;
        }
        if (I32(edi) < 0x2328) {                                                /* 0x6e78aa..0x6e78cd */
            edx = mh(0x51eb851fu, edi * 3u);
            edx = SAR(edx, 5);
            ebx = ebx + edx + SHR31(edx) - 0x118u;
        } else {                                                                /* 0x6e78cf..0x6e78e7 */
            edx = mh(0xae147ae1u, 0x2710u - edi);
            edx = SAR(edx, 5);
            ebx += edx + SHR31(edx);
        }
        L14 = ebx;                                                              /* 0x6e78f0 */
        eax = c_0062ed70(B - 8u, 0x6e78f9u, NR32(0xb63d28u), P);                /* 0x6e78e9..0x6e791d */
        if (eax) {
            int16_t w = (int16_t)NR16(eax + 0x28u);
            if (w > 10)
                ebx += 0xffffffecu - (uint32_t)(int32_t)w;
            else
                ebx += (uint32_t)(-(int32_t)w) * 2u;
            L14 = ebx;
        }
    }
    if (F & 0x200000u) {                                                        /* 0x6e7921..0x6e7967 */
        edi = (uint32_t)(int32_t)(int16_t)L38;
        if (I32(edi) >= 0x63 && (int8_t)NR8(PR + 0x3cu) > 0xe && (int8_t)NR8(PR + 0x2du) < 8 &&
            (int16_t)c_0062c3d0(B - 8u, 0x6e7950u, NR32(0xb63d28u), NR32(P)) < 0x1f4)
            ebx -= 0xc8u;
        else
            ebx += 0x64u - edi;
        L14 = ebx;
    }

    /* 0x6e796b..0x6e814c: the viewer's opinion */
    if ((F & 0x1000u) && L1c && C && I32(L20) >= 0x64) {
        if ((int8_t)B12 <= 0x17) {                                              /* 0x6e79a2..0x6e79c6 */
            A5 = S8(L1c + 0x22u) - 10u;
            edi = L14 + FT(0x6e79bbu, P, (double)I32(A5) * KD(0x96a670u));
            L14 = edi;
        } else
            edi = L14;
        ebp = C;                                                                /* 0x6e79d0 */
        ebx = A1;
        if (nx_call(f_00547d30, B - 0xcu, 0x6e79dfu, 0, 2, (const uint32_t[]){ebx, ebp})) { /* 0x6e79d8..0x6e7a10 */
            edi -= 10u;
            A5 = edi;
            st = (double)I32(edi);
            t = (double)I32(L14) * KD(0x969040u);
            WQ(t, m50, m54, 0xcu);                                              /* 0x6e79fb */
            if (!x_lt(st, t)) st = t;
            edi = FT(0x6e7a4au, C, st);
            L14 = edi;
        } else if (nx_call(f_00547d60, B - 0xcu, 0x6e7a19u, 0, 2, (const uint32_t[]){ebx, ebp})) { /* 0x6e7a12.. */
            edi += 10u;
            A5 = edi;
            st = (double)I32(edi);
            t = (double)I32(L14) * KD(0x9689c0u);
            WQ(t, m50, m54, 0xcu);                                              /* 0x6e7a35 */
            if (!x_gt(st, t)) st = t;
            edi = FT(0x6e7a4au, C, st);
            L14 = edi;
        }
        ebp = A6;                                                               /* 0x6e7a55 */
        if (nx_call(f_00547840, B - 0xcu, 0x6e7a60u, 0, 2, (const uint32_t[]){ebx, ebp})) {
            edi -= 0x32u;                                                       /* 0x6e7a67 */
            L14 = edi;
        } else if (nx_call(f_00547810, B - 0xcu, 0x6e7a77u, 0, 2, (const uint32_t[]){ebx, ebp})) {
            st = (double)I32(L14) * KD(0x968928u);                              /* 0x6e7a7e..0x6e7aad */
            edi += 0x14u;
            A5 = edi;
            t = (double)I32(edi);
            WQ(t, m50, m54, 0xcu);                                              /* 0x6e7a93 */
            if (!x_gt(st, t)) st = t;
            L14 = FT(0x6e7aa8u, V, st);
        }
        /* 0x6e7ab1..0x6e7b3d */
        eax = S8(PR + 0x44u);
        edi = S8(L1c + 0x14u);
        L2c = eax;
        eax -= 10u;
        A6 = eax;
        edx = mh(0x55555556u, edi * eax);
        edx += SHR31(edx);
        ecx = I32(edx) < 10 ? edx : 10u;
        edx = (S8(ebx + 0x5bu) - 10u) * edi;
        edx = mh(0x55555556u, edx);
        edx += SHR31(edx);
        if (I32(edx) >= 10) edx = 10;
        ecx += edx;
        edx = (S8(ebx + 0x59u) - 10u) * S8(L28 + 0x59u);
        edx = mh(0x55555556u, edx);
        edx += SHR31(edx);
        if (I32(edx) >= 10) edx = 10;
        ecx += edx;
        A5 = ecx;
        if (A2 & 1u) goto l_80d8;
        ebx = (!(A2 & 0x80u) && !(A2 & 0x800u)) ? 1 : 0;                        /* 0x6e7b47..0x6e7b60 */
        uint8_t al = (uint8_t)A2;
        const uint32_t V1 = L1c;
        if (al & 6) {                                                           /* 0x6e800d..0x6e80d0 */
            ebp = S8(V1 + 0xeu);
            edx = S8(V1 + 0x1au) * S8(PR + 0x32u);
            edx = mh(0x66666667u, edx);
            edi = SAR(edx, 4);
            edi += SHR31(edi);
            edx = (S8(PR + 0x28u) - 10u) * ebp;
            edx = mh(0x66666667u, edx);
            edx = SAR(edx, 2);
            eax = SHR31(edx);
            edx += edi;
            eax += edx;
            edx = S8(PR + 0x26u) * ebp;
            A5 = eax;
            edx = mh(0x10624dd3u, edx);
            edx = SAR(edx, 5);
            edi = SHR31(edx);
            edx += A5;
            edi += edx;
            edx = S8(PR + 0x27u) * ebp;
            edx = mh(0x5d9f7391u, edx);
            edx = SAR(edx, 7);
            eax = edi;
            edi = SHR31(edx);
            edx += eax;
            edi += edx;
            edx = S8(PR + 0x43u) * ebp;
            edx = mh(0x10624dd3u, edx);
            edx = SAR(edx, 4);
            ebp = SHR31(edx);
            edx += edi;
            ebp += edx;
            eax = S8(V1 + 0x1fu) * A6;
            eax = (uint32_t)(I32(eax) / 8);
            eax += ecx;
            ecx = eax + ebp - 10u;
            A5 = ecx;
            if (!ebx) goto l_80d8;
            ecx = ecx + S8(PR + 0x2eu) - 0xfu;
            A5 = ecx;
        } else if (al & 8) {                                                    /* 0x6e7b76..0x6e7c54 */
            ebp = S8(V1 + 0xeu);
            edx = S8(V1 + 0x1au) * S8(PR + 0x32u);
            edx = mh(0x66666667u, edx);
            eax = (S8(PR + 0x28u) - 10u) * ebp;
            edi = SAR(edx, 4);
            edi += SHR31(edi);
            edx = S8(PR + 0x26u) * ebp;
            edi += (uint32_t)(I32(eax) / 8);
            edx = mh(0x64d319ffu, edx);
            edx = SAR(edx, 7);
            eax = SHR31(edx) + edx + edi;
            edx = S8(PR + 0x43u) * ebp;
            A5 = eax;
            edx = mh(0x1b4e81b5u, edx);
            edx = SAR(edx, 4);
            edi = SHR31(edx) + edx + eax;
            edx = S8(V1 + 0x1fu) * A6;
            edx = mh(0x2aaaaaabu, edx);
            ebp = SHR31(edx) + edx + edi;
            edi = S8(PR + 0x27u);
            edx = mh(0x88888889u, edi) + edi;
            edx = SAR(edx, 3);
            edx += SHR31(edx);
            edx += ecx;
            ecx = edx + ebp - 10u;
            A5 = ecx;
            if (!ebx) goto l_80d8;
            edi = S8(PR + 0x3eu);                                               /* 0x6e7c33 */
            edx = mh(0x88888889u, edi) + edi;
            edx = SAR(edx, 3);
            edx += SHR31(edx);
            edx += L2c;
            ecx = ecx + edx - 0xfu;
            A5 = ecx;
        } else if (al & 0x10) {                                                 /* 0x6e7c61..0x6e7d80 */
            edx = L1c;
            eax = S8(PR + 0x32u);
            ebp = S8(edx + 0x1au) * eax;
            edx = mh(0x88888889u, ebp);
            edi = edx + ebp;
            edi = SAR(edi, 5);
            ebp = S8(V1 + 0xeu);
            edi += SHR31(edi);
            edx = (S8(PR + 0x28u) - 10u) * ebp;
            edx = mh(0x66666667u, edx);
            edx = SAR(edx, 1);
            eax = SHR31(edx) + edx + edi;
            edx = S8(PR + 0x26u) * ebp;
            A5 = eax;
            edx = mh(0x1b4e81b5u, edx);
            edx = SAR(edx, 4);
            edi = SHR31(edx) + edx + eax;
            edx = S8(PR + 0x43u) * ebp;
            edx = mh(0x51eb851fu, edx);
            edx = SAR(edx, 5);
            eax = L2c - 10u;
            ebp = SHR31(edx) + edx + edi;
            edx = S8(V1 + 0x1fu) * eax;
            edx = mh(0x2aaaaaabu, edx);
            edi = SHR31(edx) + edx + ebp;
            edx = mh(0x66666667u, S8(PR + 0x27u));
            edx = SAR(edx, 2);
            edx += SHR31(edx);
            edx += ecx;
            ecx = edx + edi - 10u;
            if (!ebx) {                                                         /* 0x6e7d26..0x6e7d3d */
                edi = S8(PR + 0x23u);
                edx = mh(0x88888889u, edi) + edi;
                edx = SAR(edx, 3);
                edx += SHR31(edx);
                ecx += edx;
            } else {                                                            /* 0x6e7d44..0x6e7d7c */
                uint32_t b = S8(PR + 0x3eu);
                edx = mh(0x88888889u, b);
                edi = SAR(edx + b, 3);
                edi += SHR31(edi);
                b = S8(PR + 0x37u);
                edx = mh(0x88888889u, b) + b;
                edx = SAR(edx, 3);
                edx += SHR31(edx);
                eax = L2c + edi;
                edx += eax;
                ecx = ecx + edx - 0xfu;
            }
            A5 = ecx;                                                           /* 0x6e80d4 */
        } else if (al & 0x20) {                                                 /* 0x6e7d8d..0x6e8008 */
            ebp = S8(V1 + 0xeu);
            edx = S8(V1 + 0x1au) * S8(PR + 0x32u);
            edx = mh(0x1b4e81b5u, edx);
            eax = (S8(PR + 0x28u) - 10u) * ebp;
            edi = SAR(edx, 4);
            edi += SHR31(edi);
            edi += (uint32_t)(I32(eax) / 4);
            eax = S8(V1 + 0x1fu) * A6;
            edi += (uint32_t)(I32(eax) / 8);
            edx = S8(PR + 0x43u) * ebp;
            edx = mh(0x1b4e81b5u, edx);
            edx = SAR(edx, 3);
            eax = SHR31(edx) + edx + edi;
            edx = S8(PR + 0x26u) * ebp;
            A5 = eax;
            edx = mh(0x1b4e81b5u, edx);
            edx = SAR(edx, 4);
            edi = SHR31(edx) + edx + eax;
            eax = (uint32_t)(I32(S8(PR + 0x27u)) / 8);
            eax += ecx;
            ecx = eax + edi - 10u;
            if (!ebx) {                                                         /* 0x6e7e33..0x6e7e4a */
                edi = S8(PR + 0x23u);
                edx = mh(0x88888889u, edi) + edi;
                edx = SAR(edx, 3);
                edx += SHR31(edx);
                ecx += edx;
            } else {                                                            /* 0x6e7e4e..0x6e7e6b */
                edi = S8(PR + 0x43u);
                edx = mh(0x88888889u, edi) + edi;
                edx = SAR(edx, 3);
                edx += SHR31(edx);
                edx += ecx;
                ecx = edx + S8(PR + 0x1au) - 0xfu;
            }
            A5 = ecx;                                                           /* 0x6e7e6f..0x6e7e84 */
            if ((int8_t)NR8(PR + 0x26u) <= 0x1e || (int8_t)NR8(PR + 0x36u) <= 0xf) goto l_80d8;
            edx = mh(0x55555556u, S8(PR + 0x26u));                              /* 0x6e7e8a..0x6e7ea6 */
            edx += SHR31(edx);
            edi = S8(PR + 0x1bu) * edx * S8(PR + 0x36u);
            goto l_7ff5;
        } else if (al & 0x40) {                                                 /* 0x6e7eb6..0x6e8008 */
            ebp = S8(V1 + 0xeu);
            edx = S8(V1 + 0x1au) * S8(PR + 0x32u);
            edx = mh(0x51eb851fu, edx);
            edi = SAR(edx, 7);
            edi += SHR31(edi);
            edx = (S8(PR + 0x28u) - 10u) * ebp;
            edx = mh(0x55555556u, edx);
            eax = SHR31(edx) + edx + edi;
            edx = S8(PR + 0x43u) * ebp;
            A5 = eax;
            edx = mh(0x51eb851fu, edx);
            edx = SAR(edx, 6);
            edi = SHR31(edx) + edx + eax;
            edx = S8(V1 + 0x1fu) * A6;
            edx = mh(0x66666667u, edx);
            edx = SAR(edx, 2);
            eax = edi;
            edi = SHR31(edx) + edx + eax;
            edx = S8(PR + 0x26u) * ebp;
            edx = mh(0x5d9f7391u, edx);
            edx = SAR(edx, 6);
            ebp = SHR31(edx) + edx + edi;
            edx = mh(0x66666667u, S8(PR + 0x27u));
            edx = SAR(edx, 1);
            edx += SHR31(edx);
            edx += ecx;
            ecx = edx + ebp - 10u;
            A5 = ecx;
            if (!ebx) goto l_80d8;
            ebp = S8(PR + 0x33u);                                               /* 0x6e7f7a..0x6e7fc5 */
            edx = mh(0x88888889u, ebp);
            edi = SAR(edx + ebp, 3);
            edi += SHR31(edi);
            eax = S8(PR + 0x27u);
            edx = mh(0x88888889u, eax) + eax;
            ebx = S8(PR + 0x36u);
            ebp = S8(PR + 0x40u) + ebx + edi;
            edx = SAR(edx, 3);
            edx += SHR31(edx);
            edx += ebp;
            ecx = ecx + edx - 0x14u;
            A5 = ecx;
            if ((int8_t)NR8(PR + 0x26u) <= 0x1e || (int8_t)NR8(PR + 0x36u) <= 0xf) goto l_80d8;
            edx = mh(0x55555556u, S8(PR + 0x26u));                              /* 0x6e7fd9..0x6e7ff2 */
            edx += SHR31(edx);
            edi = S8(PR + 0x1bu) * edx * ebx;
        l_7ff5:
            edx = mh(0x057619f1u, edi);                                         /* 0x6e7ff5..0x6e8006 */
            edx = SAR(edx, 5);
            edx += SHR31(edx);
            ecx += edx;
            A5 = ecx;
        }
    l_80d8:
        if ((L40 & 0x40u) && (A2 & 0x40u)) {                                    /* 0x6e80d8..0x6e8115 */
            edx = S8(PR + 0x36u) * S8(PR + 0x2eu) - 0xc8u;
            edx *= S8(L1c + 0x13u);
            edx = mh(0x10624dd3u, edx);
            edx = SAR(edx, 5);
            ecx += edx + SHR31(edx);
            A5 = ecx;
        }
        if (ecx) {                                                              /* 0x6e8119..0x6e814c */
            st = KD(0x967890u) - (double)I32(L14) * KD(0x96d580u);
            eax = FT(0x6e8131u, V, st * (double)I32(A5));
            if (I32(eax) < -0x50) eax = 0xffffffb0u;
            else if (I32(eax) > 0x50) eax = 0x50;
            L14 += eax;
        }
    }

    /* 0x6e8150..0x6e817c */
    ebp = A1;
    if ((F & 0x1000000u) && C) {
        eax = NR32(C + 0x53u);
        if (NR32(ebp + 0x1au) != eax && NR32(ebp + 0x1eu) != eax) L14 -= 0x32u;
    }

    /* 0x6e8180..0x6e8544: contract terms */
    if (F & 0x10000u) {
        edi = L34;                                                              /* 0x6e818c..0x6e819c */
        bl = 0;
        A1 = 0;
        if (!edi) goto l_8548;
        eax = NR32(edi + 0x45u);
        if (eax & 0x2808u) {                                                    /* 0x6e81ac..0x6e81d5 */
            A1 = S8(edi + 0x44u);
            st = (double)I32(A1) * KD(0x96a670u);
            if (x_lt(KD(0x96d578u), st)) st = KD(0x96d578u);
            A1 = FT(0x6e8204u, P, st);                                                    /* 0x6e8204 */
        } else if (eax) {                                                       /* 0x6e81db..0x6e81fe */
            A1 = S8(edi + 0x44u);
            st = (double)I32(A1) * KD(0x968e00u);
            if (x_lt(KD(0x96d410u), st)) st = KD(0x96d410u);
            A1 = FT(0x6e8204u, P, st);
        }
        eax = (uint32_t)(int32_t)(int8_t)(uint8_t)(NR8(edi + 0x4fu) >> 4) - 1u; /* 0x6e820d..0x6e8216 */
        uint32_t ra_tp, ra_k;
        if (eax > 6) goto l_839d;
        switch (eax) {                                                          /* the table 0x6e8694 */
        case 0:                                                                 /* 0x6e8227 */
            A1 += 0x19u;
            if (F & 0x800000u) goto l_839d;
            ra_tp = 0x6e824du;
            ra_k = 0x6e8263u;
            break;
        case 1:                                                                 /* 0x6e828b */
            A1 += 0xfu;
            if (F & 0x800000u) goto l_839d;
            ra_tp = 0x6e82b1u;
            ra_k = 0x6e82c7u;
            break;
        case 2:                                                                 /* 0x6e82e8 */
            if (F & 0x800000u) {
                A1 += 0xau;
                eax = A1;
                goto l_853e;
            }
            {                                                                   /* 0x6e8302..0x6e833b */
                uint32_t d5 = (S8(edi + 0x3eu) - S8(edi + 0x3fu)) * 5u;
                A2 = d5;
                st = (double)I32(d5);
                A2 = (uint32_t)(int32_t)(int16_t)L38;
                t = (double)I32(A2) * KD(0x968e18u) - KD(0x96d570u);
                A1 += FT(0x6e8332u, P, st + t);
            }
            ra_tp = 0x6e824du;
            ra_k = 0x6e8263u;
            break;
        case 6:                                                                 /* 0x6e8398 */
            A1 -= 0x14u;
            goto l_839d;
        default:
            goto l_839d;
        }
        {                                                                       /* 0x6e8241..0x6e8393 */
            edi = nx_call(f_008c7260, B - 8u, ra_tp, NR32(0xde1f54u), 1, (const uint32_t[]){ebp});
            if (!edi) goto l_839d;
            uint32_t k = c_004cf5a0(B - 8u, ra_k, NR32(0xae1050u), ebp);
            NW32(0xae1080u, k);
            uint32_t cp = k ? NR32(0xae23b4u) + NR32(k + 4u) * 0x245u : 0;
            if (!c_008c7560(B - 0x10u, 0x6e8351u, NR32(0xde1f54u), ebp, cp, 1)) goto l_839d;
            eax = NR16(edi + 4u);
            ecx = NR16(edi + 6u) + eax;
            if (ecx) {
                bl = (uint8_t)idiv32(eax * 100u, ecx);
                if ((int8_t)bl >= 0x46) goto l_839d;
            }
            A1 += 0x32u - (uint32_t)((int32_t)(int8_t)bl / 2);                  /* 0x6e837a..0x6e838f */
            eax = A1;
            goto l_853e;
        }
    l_839d:
        eax = A1;                                                               /* 0x6e839d */
    l_853e:
        L14 += eax;                                                             /* 0x6e853e..0x6e8544 */
    } else if (F & 0x20000u) {                                                  /* 0x6e83a6.. */
        eax = c_004cf5f0(B - 0xcu, 0x6e83c3u, NR32(0xae1050u), ebp, C);
        bl = 0;
        if (eax) {
            eax = (uint32_t)(int32_t)(int8_t)(uint8_t)(NR8(eax + 0x4fu) >> 4) - 1u;
            uint32_t add;
            if (eax > 7)
                add = 0;                                                        /* 0x6e849a */
            else if (eax <= 2) {                                                /* 0x6e83e7 */
                add = 0xffffffe7u;
                if (!(F & 0x800000u)) {
                    edi = nx_call(f_008c7260, B - 8u, 0x6e840bu, NR32(0xde1f54u), 1, (const uint32_t[]){A1});
                    if (edi) {
                        uint32_t k = c_004cf5a0(B - 8u, 0x6e8425u, NR32(0xae1050u), A1);
                        NW32(0xae1080u, k);
                        uint32_t cp = k ? NR32(0xae23b4u) + NR32(k + 4u) * 0x245u : 0;
                        if (c_008c7560(B - 0x10u, 0x6e845bu, NR32(0xde1f54u), A1, cp, 1)) {
                            eax = NR16(edi + 4u);
                            ecx = NR16(edi + 6u) + eax;
                            int ok = 1;
                            if (ecx) {
                                bl = (uint8_t)idiv32(eax * 100u, ecx);
                                if ((int8_t)bl >= 0x46) ok = 0;
                            }
                            if (ok) add = (uint32_t)((int32_t)(int8_t)bl / 2) - 0x4bu; /* 0x6e8484..0x6e848e */
                        }
                    }
                }
            } else if (eax == 5 || eax == 6)
                add = 0;
            else
                add = 0x19u;                                                    /* 0x6e8493 */
            L14 += add;                                                         /* 0x6e849c..0x6e84a6 */
            ebp = A1;
        }
        if (!L44) {                                                             /* 0x6e84aa.. */
            if ((int16_t)c_0062c3d0(B - 8u, 0x6e84c5u, NR32(0xb63d28u), NR32(ebp)) < (int16_t)0xfc18) {
                A1 = (uint32_t)(int32_t)(int16_t)c_0062c3d0(B - 8u, 0x6e84dau, NR32(0xb63d28u), NR32(ebp));
                L14 -= FT(0x6e84f1u, P, (double)I32(A1) * KD(0x96a740u) + KD(0x96afc8u)); /* 0x6e84e1..0x6e84fa */
            } else if ((int16_t)c_0062c3d0(B - 8u, 0x6e850du, NR32(0xb63d28u), NR32(ebp)) > 0x1f4) {
                A1 = (uint32_t)(int32_t)(int16_t)c_0062c3d0(B - 8u, 0x6e8522u, NR32(0xb63d28u), NR32(ebp));
                L14 += FT(0x6e8539u, P, KD(0x968890u) - (double)I32(A1) * KD(0x967888u)); /* 0x6e8529..0x6e8542 */
            }
        }
    }

l_8548:
    /* 0x6e8548..0x6e8615 */
    if (F & 0x100000u) {
        eax = (uint32_t)NR8(ebp + 0x22u) * 5u;
        if (I32(eax) >= 0x32) eax = 0x32;
        L14 -= eax;
    } else if (L58 && I32(NR32(ebp)) < I32(NR32(0xae2364u))) {                 /* 0x6e856c..0x6e85c1 */
        eax = NR32(ebp + 0x39u);
        if (!eax) {
            if ((int16_t)NR16(PR + 9u) < 0x1388) L14 -= 0x1e;
        } else if ((eax = NR32(eax + 0x57u)) != 0) {
            A1 = S16(eax + 0x69u) - 0x10u;
            L14 += FT(0x6e85b6u, P, (double)I32(A1) * KD(0x9688a0u));
        }
    }
    if (I32(NR32(ebp)) >= I32(NR32(0xae2364u))) L14 -= 0x1e;                    /* 0x6e85c5..0x6e85d2 */
    if (NR32(ebp + 0x39u) == A4) {                                              /* 0x6e85d7..0x6e8615 */
        A4 = L14 + 5u;
        st = (double)I32(A4);
        t = (double)I32(L14) * KD(0x9689b8u);
        WQ(t, m58, m5c, 0x30u);                                                 /* 0x6e85fb */
        if (!x_gt(st, t)) st = t;
        L14 = FT(0x6e8610u, P, st);
    }
    /* 0x6e8619..0x6e8669 */
    if (F == 0x800u)
        ret = L20;
    else if (I32(L20) < 0)
        ret = (0x1f4u - L14) * L20;
    else if (I32(L14) < 1)
        ret = L14 + L20;
    else
        ret = L20 * L14;
    goto r_ret;

r_none:
    ret = 0xffffd8f0u;                                                          /* 0x6e6870, 0x6e6a00 */
r_ret:
    /* The frame as the original leaves it (callers' later callees read stack bytes that earlier calls left). */
    NW32(B, c_edi);                                                             /* 0x6e6343..0x6e634a */
    NW32(B + 4u, c_esi);
    NW32(B + 8u, c_ebp);
    NW32(B + 0xcu, c_ebx);
    NW8(B + 0x11u, B11);
    NW8(B + 0x13u, B13);
    NW32(B + 0x14u, L14);
    NW32(B + 0x18u, L18);
    NW32(B + 0x20u, L20);
    NW32(B + 0x2cu, L2c);
    NW32(B + 0x38u, L38);
    NW32(B + 0x3cu, L3c);
    if (stage) {
        NW8(B + 0x12u, B12);
        NW32(B + 0x1cu, L1c);
        NW32(B + 0x24u, L24);
        NW32(B + 0x28u, L28);
        NW32(B + 0x34u, L34);
        NW32(B + 0x40u, L40);
        NW32(B + 0x44u, L44);
        if (wm & 1u) NW32(B + 0x48u, m48);
        if (wm & 2u) NW32(B + 0x4cu, m4c);
        if (wm & 4u) NW32(B + 0x50u, m50);
        if (wm & 8u) NW32(B + 0x54u, m54);
        if (wm & 0x10u) NW32(B + 0x58u, m58);
        if (wm & 0x20u) NW32(B + 0x5cu, m5c);
    }
    NW32(sp + 4u, A1);
    NW32(sp + 8u, A2);
    NW32(sp + 16u, A4);
    NW32(sp + 20u, A5);
    NW32(sp + 24u, A6);
    return ret;
}
