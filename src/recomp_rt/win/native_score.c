/* Native manager_manager.cpp and player_stats.cpp parts of the AI transfer search (native.h, slice N-score):
 * score_staff_for_job 0x69d1b0, MANAGER_MANAGER::is_vacancy_candidate 0x69fc60 and PlayerStats::get_language_fluency
 * 0x7c6830. Plan: docs/research/2026-12-06-native-shortlist-plan.md; method and checks:
 * docs/research/2026-12-06-native-score.md.
 *
 * 0x69d1b0 score_staff_for_job, stdcall (staff, club, viewer, job) ret 0x10. A Staff record is 0x6e bytes (the
 * staff table [0xae23bc]); viewer is a Staff (the chairman or manager who judges), or 0.
 *   Reads: staff +0x00 id, +0x18 age, +0x1a nation, +0x24 and +0x39 clubs, +0x28 and +0x3d job bytes, +0x58..+0x5b
 *   staff attributes, +0x59, +0x69 the non-player record (+0x04 ability, +0x06 potential, +0x0c reputation,
 *   +0x0e..+0x22 attribute bytes, +0x1d, +0x1e); viewer +0x69 and its non-player bytes +0x0e..+0x22 and +0x1d;
 *   club +0x53 nation, +0x57, +0x80 reputation, +0x9b..+0xaf likes and dislikes, +0xbf; a club of the staff +0x53,
 *   +0x57, +0x80; nation +0x77 language, +0x7e, +0x85; [club +0x57] +0x69; [0xae2364] the staff count; the game
 *   date [0xae2c90] and [0xae2c92]; the month table 0x9b8448; [0xb74350] the PlayerStats object. The callees
 *   0x5407e0, 0x53b900, 0x53d980, 0x7c6830 and the pow call 0x945ff0 read their own.
 *   Writes (stack only): its argument 3 (sp + 0xc) when it takes the club's [club +0xbf] as the viewer (0x69d202,
 *   0x69d214), and a stand-in Staff record at esp + 0x2c of its frame (sp - 0x7c) for 0x5407e0 when there is no
 *   viewer (0x69d25b..0x69d2d9). The SEH frame at fs:[0] is put back before each return, so it is left out.
 *   The other locals ([esp + 0x10], [esp + 0x14], [esp + 0x1a..0x28]) are C variables. [esp + 0x10] holds the
 *   nation read at 0x69ea71: the code stores it at 0x69e5e2 only when it finds a nation, else the last scratch
 *   value stays there; s10 below follows that (see the comment at 0x69e5b9).
 *   x87: the pow call 0x945ff0 (0x69d737) runs recompiled with the two operands on the x87 stack as the original
 *   has them; every other x87 step is in double in the original's order.
 * 0x69fc60 is_vacancy_candidate, thiscall (int *id) ret 4. Reads [this +8] the list (+0 count, +2 first node, +0xa
 *   cursor), each node (+0 data, +6 next) and data +6, and [id]. Writes the cursor [list +0xa] while it walks and
 *   puts it back at each exit, so the native walk leaves it alone; the error box path (a node or data of 0) runs the
 *   original's calls 0x944cff, 0x90d130, 0x944c9f and 0x5e8290 recompiled and writes [0xb67a34] = 0.
 * 0x7c6830 get_language_fluency, thiscall (staff, club, language, use_contract) ret 0x10. Reads staff +0x00, +0x1a,
 *   +0x1e, +0x39, the nations +0x77, club +0x53, [0xae2364], the contract of 0x4cf5f0 +0x4f, this +0x3c and +0x44
 *   (a sorted table of 6-byte rows: staff id, language, fluency) and [0xae1050]. Writes nothing outside its stack:
 *   the bsearch key at sp - 8 is a local here (the comparator 0x7c6d40 is pure and native below). */
#include "native.h"

#pragma clang fp contract(off)

NATIVE_IMPL(0069d1b0);
NATIVE_IMPL(0069fc60);
NATIVE_IMPL(007c6830);

void f_00945ff0(void);   /* _CIpow */
void f_00944cff(void);
void f_0090d130(void);
void f_00944c9f(void);
void f_005e8290(void);

#define STAFF_COUNT 0xae2364u
#define GAME_DAY 0xae2c90u
#define GAME_YEAR 0xae2c92u
#define MONTH_DAYS 0x9b8448u
#define PLAYER_STATS 0xb74350u
#define CONTRACTS 0xae1050u
#define NEG_SCORE 0xffffd8f0u   /* -10000, 0x69d5fc */

static inline int32_t ft(double v) { return (int32_t)n_ftol(v); }
static inline int32_t s8(uint32_t a) { return (int8_t)NR8(a); }
static inline int32_t s16(uint32_t a) { return (int16_t)NR16(a); }

/* v * (attr * c + 1.0), then _ftol: fild attr; fmul c; fadd 1.0; fimul v (or fmulp with v). */
static inline int32_t mul_plus(int32_t v, int32_t attr, double c)
{
    double t = (double)attr * c;
    t = t + 1.0;
    return ft(t * (double)v);
}
/* v * (1.0 - |e| * c), then _ftol: fild e; fabs; fmul c; fsubr 1.0; fmulp. */
static inline int32_t mul_near(int32_t v, int32_t e, double c)
{
    double t = fabs((double)e) * c;
    t = 1.0 - t;
    return ft((double)v * t);
}
/* v * (1.0 - |e| / d), then _ftol: fild e; fabs; fdiv d; fsubr 1.0; fmulp. */
static inline int32_t mul_near_div(int32_t v, int32_t e, double d)
{
    double t = fabs((double)e) / d;
    t = 1.0 - t;
    return ft((double)v * t);
}

/* 0x547790 club_likes_staff (staff, club) and 0x5477d0 club_dislikes_staff: club +0x9b/+0x9f/+0xa3 or
 * +0xa7/+0xab/+0xaf holds the staff. 0x547810 and 0x547840 (staff, viewer): the viewer's [+0x65] +0x1c/+0x20/+0x24
 * or +0x28/+0x2c/+0x30. Pure reads with stack writes below esp only, so they run here. */
static int club_lists(uint32_t staff, uint32_t club, uint32_t off)
{
    if (!staff || !club) return 0;
    return NR32(club + off) == staff || NR32(club + off + 4) == staff || NR32(club + off + 8) == staff;
}
static int viewer_lists(uint32_t staff, uint32_t viewer, uint32_t off)
{
    if (!staff || !viewer) return 0;
    uint32_t l = NR32(viewer + 0x65);
    if (!l) return 0;
    return NR32(l + off) == staff || NR32(l + off + 4) == staff || NR32(l + off + 8) == staff;
}

/* _CIpow 0x945ff0 with y = 2.0 and x an integer, as the recompiled code computes it (the x87 of the runtime:
 * fyl2x is y * log2(x), frndint rounds by the control word, f2xm1 is exp2 - 1, fscale is ldexp by the truncated
 * power). P is the esp at its entry; the stack words of the original are written (later game code reads leftover
 * stack bytes, open item 85).
 * 0x945ff0: sub esp, 0x10; x at [esp], y at [esp + 8]; call 0x946012 (return 0x946005). 0x946012: push eax (the
 * high word of y), fnstcw over its low half (0x27f: no call of 0x94bbe5); y's exponent is not 0x7ff; 0x94bc15
 * (return 0x946041) loads x. x = 0 (0x946148..0x94619a): the result is +0.0 (y even, 0x9461e5 returns cl 2,
 * return 0x94616d). x < 0 (0x9461c0): 0x9461e5 (return 0x9461c7) finds y even, x becomes -x and the path of x > 0
 * follows with no sign change (0x946066). x > 0 (0x94605f): fyl2x; 0x94bbd0 (return 0x946066) takes 2 to that
 * power; [0xde2f84] = 0 goes on to 0x94bcb9, which stores the result at its esp - 8 and returns it as it is for a
 * normal result (exponent not 0 nor 0x7ff). Another control word than 0x27f runs the recompiled code. */
static double pow_int_sq(uint32_t P, int32_t xi, uint32_t ecx)
{
    if (__builtin_expect(fpu.cw != 0x27f, 0)) {
        fpush((double)xi);
        fpush(2.0);
        nx_call(f_00945ff0, P, 0x69d73cu, ecx, 0, NULL);
        double r = ST(0);
        fpop();
        return r;
    }
    const uint32_t S = P - 0x10u;                       /* esp of 0x945ff0 after sub esp, 0x10 */
    const double x = (double)xi, y = 2.0;
    NW32(P, 0x69d73cu);
    NWF64(S, x);
    NWF64(S + 8u, y);
    NW32(S - 4u, 0x946005u);
    NW32(S - 8u, 0x40000000u | 0x27fu);                /* push eax (y high word); fnstcw [esp] */
    NW32(S - 0xcu, 0x946041u);
    if (xi == 0) {
        NW32(S - 0xcu, 0x94616du);
        return 0.0;
    }
    if (xi < 0) NW32(S - 0xcu, 0x9461c7u);
    double ax = xi < 0 ? -x : x;
    double v = y * log2(ax);                            /* fyl2x */
    double r = nearbyint(v);                            /* 0x94bbd0: fld st0; frndint */
    double f = r - v;                                   /* fsubr st(1), st(0) */
    f = -f;                                             /* fxch; fchs */
    f = exp2(f) - 1.0;                                  /* f2xm1 */
    f = f + 1.0;                                        /* fld1; faddp */
    double res = ldexp(f, (int)trunc(r));               /* fscale; fstp st(1) */
    NW32(S - 0xcu, 0x946066u);
    if (NR32(0xde2f84u)) return res;                    /* 0x94606d: straight to 0x94bc6e */
    uint64_t bits;
    memcpy(&bits, &res, 8);
    uint32_t e = (uint32_t)(bits >> 32) & 0x7ff00000u;
    if (__builtin_expect(e == 0 || e == 0x7ff00000u, 0)) native_fatal(0x94bcb9u, "pow result not normal");
    NWF64(S - 0x10u, res);                              /* 0x94bcb9: sub esp, 8; fst [esp] */
    return res;
}

static inline int is_human(uint32_t staff) { return (int32_t)NR32(staff) >= (int32_t)(NR32(STAFF_COUNT) - 0x10u); }

/* max(v * k, v + add) as at 0x69d374..0x69d3a1: fst; fmul k; fld; fadd add; fstp; fcom; take st0 when above. */
static inline double above_or(double a, double b) { return a > b ? a : b; }

/* The kept registers at each call as the original has them: ebx the club (0x69d1e8), esi the staff (0x69d1ce), edi
 * and ebp as given. Native leaves write their pushes from them (open item 85: the game reads leftover stack bytes). */
#define KEEP(d, p) (cpu.ebx = club, cpu.esi = staff, cpu.edi = (uint32_t)(d), cpu.ebp = (p))

static uint32_t score_staff_for_job(uint32_t sp, uint32_t staff, uint32_t club, uint32_t viewer, uint32_t a4,
                                    uint32_t edi0)
{
    const uint32_t body = sp - 0xa8u;                  /* esp after the four pushes at 0x69d1cb..0x69d1d5 */
    const int32_t job = (int8_t)a4;                    /* [esp + 0xb8] */
    uint32_t s10 = NR32(body + 0x10u);                 /* [esp + 0x10] as the caller left it */
    int32_t edi, s14;
    double x;
    /* 0x69d1d6..0x69d1db */
    const uint32_t np = NR32(staff + 0x69);
    if (!np) return NEG_SCORE;
    /* 0x69d1e1..0x69d214: the viewer, else the club's +0xbf, when it has a non-player record. */
    uint32_t ebp = viewer;
    if (!ebp || !NR32(ebp + 0x69)) {
        ebp = NR32(club + 0xbf);
        NW32(sp + 0xcu, ebp);
        if (!ebp || !NR32(ebp + 0x69)) {
            ebp = 0;
            NW32(sp + 0xcu, 0);
        }
    }
    viewer = ebp;
    uint32_t rbp = ebp;                                /* ebp of the original */
    /* 0x69d21b..0x69d23a */
    int32_t b1b = (int8_t)NR8(staff + 0x18);
    int32_t b1a = (int8_t)NR8(staff + 0x3d);
    if (!b1a) {
        b1a = (int8_t)NR8(staff + 0x28);
        if (!b1a) b1a = 0xb;
    }
    if (ebp) {
        /* 0x69d243..0x69d252 */
        KEEP(edi0, rbp);
        edi = (int16_t)c_005407e0(body - 0x10u, 0x69d24cu, 0, staff, ebp, 1);
    } else {
        /* 0x69d25b..0x69d2e8: a stand-in Staff at esp + 0x2c with five dates (0x54a110: day 0x28, year 0x7b4,
         * flag 1), id 0, nation = the club's, second nation 0, club +0x39 = club, +0x61 and +0x69 0. */
        static const uint32_t dates[5] = {0x3c, 0x55, 0x5d, 0x6a, 0x72};
        for (int i = 0; i < 5; i++) {
            NW16(body + dates[i], 0x28);
            NW16(body + dates[i] + 2, 0x7b4);
            NW32(body + dates[i] + 4, 1);
        }
        NW32(body + 0x46u, NR32(club + 0x53));
        NW32(body + 0x95u, 0);
        NW32(body + 0x8du, 0);
        NW32(body + 0x4au, 0);
        NW32(body + 0x65u, club);
        NW32(body + 0x2cu, 0);
        KEEP(0, rbp);                                  /* 0x69d264: xor edi, edi */
        edi = (int16_t)c_005407e0(body - 0x10u, 0x69d2e2u, 0, staff, body + 0x2cu, 1);
    }
    const int32_t rep = (int16_t)NR16(club + 0x80);   /* club reputation, read at each use in the original */
    /* 0x69d2f7..0x69d33a: a manager judged for a manager's job at a big club: ability and potential. */
    if ((b1a == 0xc || b1a == 5) && rep > 0x109a) {
        edi += 25 * s16(np + 4);
        if (s16(np + 0xc) > 0xcb2) edi += 5 * s16(np + 6);
    }
    /* 0x69d33e..0x69d362 */
    if (NR32(staff + 0x39) == club) {
        if (is_human(staff))
            edi += 0x64;
        else {
            int32_t a = s8(staff + 0x59);
            edi += a * a;
        }
    }
    /* 0x69d366..0x69d3c2: the club likes (max of * 1.1 and + 2000) or dislikes (* 0.25) him. */
    if (club_lists(staff, club, 0x9b)) {
        x = (double)edi;
        edi = ft(above_or(x * 1.1, x + 2000.0));
    } else if (club_lists(staff, club, 0xa7))
        edi = ft((double)edi * 0.25);
    /* 0x69d3c6..0x69d422: the same for the viewer. */
    if (viewer_lists(staff, ebp, 0x1c)) {
        x = (double)edi;
        edi = ft(above_or(x * 1.1, x + 2000.0));
    } else if (viewer_lists(staff, ebp, 0x28))
        edi = ft((double)edi * 0.25);
    s14 = edi;
    int human_path = 0;
    const uint32_t on_staff = NR32(staff + 0x39) == club || NR32(staff + 0x24) == club;
    /* 0x69d426..0x69d43a: the job, table 0x69eaec. */
    switch (job) {
    case 5:
    case 12: {
        /* 0x69d441 */
        if (is_human(staff)) {
            human_path = 1;
            break;
        }
        /* 0x69d454..0x69d46a: the staff's own job, table 0x69eb18; ebp = 0x1676. */
        rbp = 0x1676;
        int ok = 1;
        switch (b1a) {
        case 5: break;                                                                     /* 0x69d65a */
        case 12: edi = ft((double)edi * 0.95); break;                                      /* 0x69d471 */
        case 16:                                                                           /* 0x69d48b */
            edi = ft((double)edi * 0.75);
            if (!on_staff && rep > 0x1676) ok = 0;                                         /* 0x69d4f9 */
            break;
        case 13:                                                                           /* 0x69d4b6 */
        case 6:                                                                            /* 0x69d4da */
            if (on_staff)
                edi = ft((double)edi * 0.75);                                              /* 0x69d4c0 */
            else {
                edi = ft((double)edi * 0.6);                                               /* 0x69d4e4 */
                if (rep > 0x1676) ok = 0;
            }
            break;
        case 7:                                                                            /* 0x69d50b */
            if (on_staff)
                edi = ft((double)edi * 0.5);                                               /* 0x69d53e */
            else {
                edi = ft((double)edi * 0.3);
                if (rep > 0x1482) ok = 0;
            }
            break;
        case 15:                                                                           /* 0x69d558 */
            if (on_staff)
                edi = ft((double)edi * 0.6);                                               /* 0x69d5b0 */
            else {
                edi = ft((double)edi * 0.4);
                if (rep > 0x1676) ok = 0;
            }
            break;
        case 8:                                                                            /* 0x69d580 */
            if (on_staff)
                edi = ft((double)edi * 0.6);
            else {
                edi = ft((double)edi * 0.475);
                if (rep > 0x1482) ok = 0;
            }
            break;
        case 11:                                                                           /* 0x69d5ca */
            if (on_staff)
                edi = ft((double)edi * 0.95);
            else {
                edi = ft((double)edi * 0.75);
                if (rep > 0x1482) ok = 0;
            }
            break;
        case 9:                                                                            /* 0x69d61c */
            edi = ft((double)edi * 0.2);
            if (rep > 0xcb2) ok = 0;
            break;
        default:                                                                           /* 0x69d63c */
            edi = ft((double)edi * 0.001);
            if (rep > 0x1676) ok = 0;
            break;
        }
        if (!ok) return NEG_SCORE;
        s14 = edi;
        /* 0x69d65a..0x69d6db: age. */
        rbp = 0x1b58;                                  /* 0x69d65e */
        if (b1b > 0x3b) {
            KEEP(edi, rbp);
            if (c_0053b900(body - 8u, 0x69d66du, 0, club) && rep > 0x1b58)
                x = (double)s14 * 0.875;
            else
                x = (double)s14 * (rep > 0x1c52 ? 0.9 : 0.95);
            edi = s14 = ft(x);
        } else if (b1b < 0x26 && s16(np + 0xc) < 0x109a) {
            x = (double)b1b * 0.05;
            x = x - 0.95;
            edi = s14 = ft(x * (double)s14);
        }
        /* 0x69d6df..0x69d74d: a young man at a small club: (min(potential - ability, 50)) ^ 2 by pow. */
        if (b1b < 0x2d && rep < 0x1b58) {
            int32_t d = s16(np + 6) - s16(np + 4);
            int32_t s = d > 0x32 ? 0x32 : d;
            int32_t m = viewer ? s8(NR32(viewer + 0x69) + 0x1d) : 0xa;
            /* ecx at 0x69d737: np (0x69d6ef), or the viewer's byte (0x69d71b) */
            double p = pow_int_sq(body - 4u, s, viewer ? (uint32_t)m : np);
            p = p * (double)m;
            p = p * 0.1;
            edi += ft(p);
            s14 = edi;
        }
        /* 0x69d751..0x69d950: against the viewer's attributes. F = 1.25 - viewer[0x16] * 0.025. */
        if (viewer) {
            const uint32_t nv = NR32(viewer + 0x69);
            rbp = np;                                  /* 0x69d762 */
            double f = (double)s8(nv + 0x16) * 0.025;
            f = 1.25 - f;
            const double a = f * 100.0, d150 = f * 150.0, d300 = f * 300.0;
            int32_t v = ft((double)s14 * 1.5);
            v = mul_near_div(v, s8(nv + 0xe) - s8(np + 0xe), a);
            v = mul_near_div(v, s8(nv + 0x12) - s8(np + 0x12), f * 250.0);
            v = mul_near_div(v, s8(nv + 0x13) - s8(np + 0x13), a);
            v = mul_near_div(v, s8(nv + 0x14) - s8(np + 0x14), d150);
            v = mul_near_div(v, s8(nv + 0x15) - s8(np + 0x15), d150);
            v = mul_near_div(v, s8(nv + 0x1a) - s8(np + 0x1a), d300);
            v = mul_near_div(v, s8(nv + 0x1c) - s8(np + 0x1c), d300);
            v = mul_near_div(v, s8(nv + 0x1f) - s8(np + 0x1f), f * 200.0);
            v = mul_near_div(v, s8(nv + 0x22) - s8(np + 0x22), d150);
            s14 = v;
        }
        /* 0x69d954..0x69da3b */
        int32_t v = mul_plus(s14, s8(np + 0x11), 0.0008333333333333334);
        v = mul_plus(v, s8(np + 0x10), 0.0008333333333333334);
        v = mul_plus(v, s8(np + 0x17), 0.002);
        v = mul_plus(v, s8(np + 0x18), 0.002);
        v = mul_plus(v, s8(np + 0x19), 0.002);
        v = mul_plus(v, s8(np + 0x1b), 0.002);
        /* 0x69da3f..0x69da96 */
        v = mul_plus(v, s8(np + 0x21), rep > 0x1c52 ? 0.008 : rep > 0x1676 ? 0.004 : 0.002);
        /* 0x69da9b..0x69db34, 0x69e5a6 */
        v = mul_plus(v, s8(staff + 0x59) - 10, 0.005);
        v = mul_plus(v, s8(staff + 0x58) - 10, 0.005);
        v = mul_plus(v, s8(staff + 0x5a) - 10, 0.005);
        v = mul_plus(v, s8(staff + 0x5b) - 10, 0.005);
        edi = s14 = v;
        break;
    }
    case 6:
    case 7:
    case 13:
    case 14: {
        /* 0x69db39..0x69dd04 */
        if (ebp) {
            const uint32_t nv = NR32(ebp + 0x69);
            rbp = nv;                                  /* 0x69db4b, 0x69dec8, 0x69e23f */
            double t = fabs((double)(s8(nv + 0xe) - s8(np + 0xe))) * 0.006666666666666667;
            t = 1.0 - t;
            int32_t v = ft((double)s14 * 1.5);
            v = ft((double)v * t);
            v = mul_near(v, s8(nv + 0x12) - s8(np + 0x12), 0.006666666666666667);
            v = mul_near(v, s8(nv + 0x13) - s8(np + 0x13), 0.01);
            v = mul_near(v, s8(nv + 0x14) - s8(np + 0x14), 0.0044444444444444444);
            v = mul_near(v, s8(nv + 0x15) - s8(np + 0x15), 0.006666666666666667);
            v = mul_near(v, s8(nv + 0x1a) - s8(np + 0x1a), 0.01);
            v = mul_near(v, s8(nv + 0x1c) - s8(np + 0x1c), 0.01);
            v = mul_near(v, s8(nv + 0x1f) - s8(np + 0x1f), 0.006666666666666667);
            v = mul_near(v, s8(nv + 0x22) - s8(np + 0x22), 0.004);
            s14 = v;
        }
        /* 0x69dd08..0x69deb1, 0x69e5a6 */
        int32_t v = mul_plus(s14, s8(np + 0x11), 0.002);
        v = mul_plus(v, s8(np + 0x10), 0.002);
        v = mul_plus(v, s8(np + 0x17), 0.0013333333333333333);
        v = mul_plus(v, s8(np + 0x18), 0.0013333333333333333);
        v = mul_plus(v, s8(np + 0x19), 0.0006666666666666666);
        v = mul_plus(v, s8(np + 0x1b), 0.0013333333333333333);
        v = mul_plus(v, s8(np + 0x21), 0.002);
        v = mul_plus(v, s8(staff + 0x59) - 10, 0.005);
        v = mul_plus(v, s8(staff + 0x58) - 10, 0.005);
        v = mul_plus(v, s8(staff + 0x5a) - 10, 0.005);
        v = mul_plus(v, s8(staff + 0x5b) - 10, 0.005);
        edi = s14 = v;
        break;
    }
    case 8:
    case 15: {
        /* 0x69deb6..0x69e081 */
        if (ebp) {
            const uint32_t nv = NR32(ebp + 0x69);
            rbp = nv;                                  /* 0x69db4b, 0x69dec8, 0x69e23f */
            double t = fabs((double)(s8(nv + 0xe) - s8(np + 0xe))) * 0.006666666666666667;
            t = 1.0 - t;
            int32_t v = ft((double)s14 * 1.5);
            v = ft((double)v * t);
            v = mul_near(v, s8(nv + 0x12) - s8(np + 0x12), 0.01);
            v = mul_near(v, s8(nv + 0x13) - s8(np + 0x13), 0.01);
            v = mul_near(v, s8(nv + 0x14) - s8(np + 0x14), 0.0044444444444444444);
            v = mul_near(v, s8(nv + 0x15) - s8(np + 0x15), 0.006666666666666667);
            v = mul_near(v, s8(nv + 0x1a) - s8(np + 0x1a), 0.01);
            v = mul_near(v, s8(nv + 0x1c) - s8(np + 0x1c), 0.01);
            v = mul_near(v, s8(nv + 0x1f) - s8(np + 0x1f), 0.006666666666666667);
            v = mul_near(v, s8(nv + 0x22) - s8(np + 0x22), 0.004);
            s14 = v;
        }
        /* 0x69e085..0x69e228, 0x69e5a0 */
        int32_t v = mul_plus(s14, s8(np + 0x11), 0.005);
        v = mul_plus(v, s8(np + 0x10), 0.005);
        v = mul_plus(v, s8(np + 0x17), 0.0013333333333333333);
        v = mul_plus(v, s8(np + 0x18), 0.0013333333333333333);
        v = mul_plus(v, s8(np + 0x19), 0.0013333333333333333);
        v = mul_plus(v, s8(np + 0x1b), 0.0008333333333333334);
        v = mul_plus(v, s8(np + 0x21), 0.004);
        v = mul_plus(v, s8(staff + 0x59) - 10, 0.02);
        v = mul_plus(v, s8(staff + 0x58) - 10, 0.02);
        v = mul_plus(v, s8(staff + 0x5a) - 10, 0.02);
        v = mul_plus(v, s8(staff + 0x5b) - 10, 0.02);
        edi = s14 = v;
        break;
    }
    case 9: {
        /* 0x69e22d..0x69e3f8 */
        if (ebp) {
            const uint32_t nv = NR32(ebp + 0x69);
            rbp = nv;                                  /* 0x69db4b, 0x69dec8, 0x69e23f */
            double t = fabs((double)(s8(nv + 0xe) - s8(np + 0xe))) * 0.002;
            t = 1.0 - t;
            int32_t v = ft((double)s14 * 1.5);
            v = ft((double)v * t);
            static const uint8_t offs[8] = {0x12, 0x13, 0x14, 0x15, 0x1a, 0x1c, 0x1f, 0x22};
            for (int i = 0; i < 8; i++) v = mul_near(v, s8(nv + offs[i]) - s8(np + offs[i]), 0.002);
            s14 = v;
        }
        /* 0x69e3fc..0x69e4e2, 0x69e5a6 */
        int32_t v = mul_plus(s14, s8(np + 0x17), 0.005);
        v = mul_plus(v, s8(np + 0x18), 0.005);
        v = mul_plus(v, s8(staff + 0x59) - 10, 0.002);
        v = mul_plus(v, s8(staff + 0x58) - 10, 0.002);
        v = mul_plus(v, s8(staff + 0x5a) - 10, 0.002);
        v = mul_plus(v, s8(staff + 0x5b) - 10, 0.002);
        edi = s14 = v;
        break;
    }
    case 10: {
        /* 0x69e4e7..0x69e5ae */
        int32_t v = mul_plus(s14, s8(np + 0x1e), 0.01);
        v = mul_plus(v, s8(staff + 0x59) - 10, 0.02);
        v = mul_plus(v, s8(staff + 0x58) - 10, 0.02);
        v = mul_plus(v, s8(staff + 0x5a) - 10, 0.02);
        v = mul_plus(v, s8(staff + 0x5b) - 10, 0.02);
        edi = s14 = v;
        break;
    }
    default:                                            /* 11 (0x69d5fc) and outside 5..15 (0x69d434) */
        return NEG_SCORE;
    }
    /* [esp + 0x10] at 0x69e5b9: every path through the job blocks ends with the store of staff +0x5b - 10
     * (0x69db26, 0x69dea3, 0x69e220, 0x69e4d4, 0x69e598); the human path (0x69d44e) stores nothing to it. */
    if (!human_path) s10 = (uint32_t)(s8(staff + 0x5b) - 10);
    /* 0x69e5b9..0x69e5e2: the nation of a club of his of the club's nation, else his own. */
    const uint32_t cn0 = NR32(club + 0x53);
    {
        uint32_t c = NR32(staff + 0x39);
        if (c && NR32(c + 0x53) == cn0)
            s10 = NR32(c + 0x53);
        else {
            c = NR32(staff + 0x24);
            if (c && NR32(c + 0x53) == cn0)
                s10 = NR32(c + 0x53);
            else if (NR32(staff + 0x1a))
                s10 = NR32(staff + 0x1a);
        }
    }
    /* 0x69e5e6..0x69e6cb: a foreigner at a big club, by the football level of the nations (+0x85). */
    KEEP(edi, rbp);
    if (rep > 0x128e && cn0 && NR32(staff + 0x1a) && c_0053d980(body - 0x10u, 0x69e614u, 0, staff, cn0, 1)) {
        uint32_t c = NR32(staff + 0x39);
        if (!(c && NR32(c + 0x53) == NR32(club + 0x53))) {
            int32_t lc = s8(NR32(club + 0x53) + 0x85);      /* [esp + 0x1b] */
            int32_t ls = s8(NR32(staff + 0x1a) + 0x85);
            int go = 1;
            if (c) {
                uint32_t n2 = NR32(c + 0x53);
                rbp = n2;                              /* 0x69e64e */
                if (n2 && s8(n2 + 0x85) > ls) ls = s8(n2 + 0x85);
                if (s16(c + 0x80) >= 0x1a5e) go = 0;
            }
            if (go && ls < lc) {
                double f = (double)(ls - lc) * 0.025;
                f = f + 1.0;
                if (f < 0.75) f = 0.75;                     /* fld dword [0x96d248] */
                if (b1a != 0xc && b1a != 5) return NEG_SCORE;
                edi = s14 = ft((double)s14 * f);
            }
        }
    }
    /* 0x69e6cf: a national team. */
    KEEP(edi, rbp);
    if (c_0053b900(body - 8u, 0x69e6d5u, 0, club)) {
        uint32_t cn = NR32(club + 0x53);
        if (NR32(staff + 0x1a) == cn) {
            /* 0x69e6ea..0x69e717 */
            double a = (double)s14 * 1.2, b = (double)(int32_t)((uint32_t)edi + 0x7d0u);
            x = above_or(a, b);
        } else if (KEEP(edi, rbp), !c_0053d980(body - 0x10u, 0x69e722u, 0, staff, cn, 1)) {
            x = (double)s16(club + 0x80) * 2.5e-05;          /* 0x69e729 */
            x = 0.75 - x;
            x = x * (double)s14;
        } else
            x = (double)s14 * 0.35;                         /* 0x69e74a */
        edi = s14 = ft(x);
        /* 0x69e759..0x69e7ed */
        if (s16(club + 0x80) > 0x186a) {
            const int32_t r = s16(NR32(staff + 0x69) + 0xc);
            if (b1a != 0xc && b1a != 5) {
                x = (double)r * 2.5e-05;
                x = x + 0.5;
            } else if (KEEP(edi, rbp), c_0053d980(body - 0x10u, 0x69e7a3u, 0, staff, NR32(club + 0x53), 1)) {
                x = (double)r * 5e-05;
                x = x + 0.5;
            } else {
                x = (double)r * 2.5e-05;
                x = x + 0.75;
            }
            edi = s14 = ft(x * (double)s14);
        }
        /* 0x69e7f1..0x69e8a1: a human manager by his reputation for the viewer. */
        if (is_human(staff)) {
            KEEP(edi, rbp);
            rbp = c_005407e0(body - 0x10u, 0x69e814u, 0, staff, NR32(sp + 0xcu), 1);   /* 0x69e814: mov ebp, eax */
            int16_t bp = (int16_t)rbp;
            if (bp < 0x109a)
                edi = s14 = 0;
            else if (bp < 0x1a5e)
                edi = s14 = ft((double)s14 * 0.75);
            if (bp < 0x1c52) {
                /* 0x69e84b..0x69e891: Date::set 0x549f70 (23, 6, 2003, -1) at esp + 0x1c: day of the year
                 * [0x9b8448 + 6 * 2] + 23, not a leap year; no error box for these values. The game date
                 * before it: the year above, or the same year and a day above. */
                uint16_t day = (uint16_t)(NR16(MONTH_DAYS + 12u) + 0x17u), year = 0x7d3;
                uint16_t gy = NR16(GAME_YEAR);
                if (year > gy || (year == gy && (int16_t)day > (int16_t)NR16(GAME_DAY)))
                    edi = s14 = ft((double)s14 * 0.75);
            }
        }
    } else {
        /* 0x69e8a6 */
        const int16_t bp = (int16_t)NR16(club + 0x80);
        rbp = (rbp & 0xffff0000u) | (uint16_t)bp;     /* mov bp, word [ebx + 0x80] */
        uint32_t cn = NR32(club + 0x53);
        if (bp > 0x1c52 && NR32(club + 0x57) && cn && s8(cn + 0x85) > 0xa) {
            /* 0x69e8db..0x69e925 */
            uint32_t c = NR32(staff + 0x39);
            int32_t d;
            if (c)
                d = s16(c + 0x80) - bp;
            else {
                uint32_t n = NR32(staff + 0x69);
                if (!n) return NEG_SCORE;
                d = s16(n + 0xc) - bp;
            }
            edi += (int16_t)ft((double)d * 0.15);
            s14 = edi;
            /* 0x69e920..0x69e972 */
            uint32_t n = NR32(staff + 0x69);
            if (bp > 0x203a && n && s16(n + 0xc) < 0x109a) {
                KEEP(edi, rbp);
                if (c_0053d980(body - 0x10u, 0x69e946u, 0, staff, NR32(club + 0x53), 1)) return NEG_SCORE;
                uint32_t c2 = NR32(staff + 0x39);
                if (!c2) return NEG_SCORE;
                uint32_t o = NR32(c2 + 0x57);
                if (!o) return NEG_SCORE;
                if (s16(o + 0x69) < s16(NR32(club + 0x57) + 0x69)) return NEG_SCORE;
            }
            /* 0x69e978..0x69ea2d */
            if (job != 9) {
                const int32_t r = s16(NR32(staff + 0x69) + 0xc);
                if (b1a != 0xc && b1a != 5) {
                    x = (double)r * 2.5e-05;
                    x = x + 0.5;
                } else if (KEEP(edi, rbp), c_0053d980(body - 0x10u, 0x69e9b5u, 0, staff, NR32(club + 0x53), 1)) {
                    x = (double)r * 5e-05;
                    x = x + 0.5;
                } else {
                    x = (double)r * 2.5e-05;
                    x = x + 0.75;
                }
                edi = s14 = ft(x * (double)s14);
            }
        } else if (KEEP(edi, rbp), c_0053d980(body - 0x10u, 0x69e9f6u, 0, staff, NR32(club + 0x53), 1) && job != 9) {
            /* 0x69e9ea..0x69ea2d */
            x = (double)s16(NR32(staff + 0x69) + 0xc) * 5e-05;
            x = x + 0.5;
            edi = s14 = ft(x * (double)s14);
        }
    }
    /* 0x69ea31..0x69ea6d: the language of the club's nation. */
    {
        uint32_t cn = NR32(club + 0x53);
        if (cn) {
            KEEP(edi, rbp);
            uint32_t l = c_007c6830(body - 0x14u, 0x69ea4bu, NR32(PLAYER_STATS), staff, club, NR8(cn + 0x77), 1);
            x = (double)(int8_t)l * 0.05;
            x = x + 0.5;
            edi = s14 = ft(x * (double)s14);
        }
    }
    /* 0x69ea71..0x69eae4: the development state (+0x7e) of the nation in [esp + 0x10]. */
    if (!s10) return (uint32_t)ft((double)s14 * 0.25);
    switch (s8(s10 + 0x7e)) {
    case 1: return (uint32_t)edi;                                                      /* 0x69eabf */
    case 2: {                                                                          /* 0x69eac6 */
        uint32_t cn = NR32(club + 0x53);
        if (cn && NR8(cn + 0x7e) == 1) return (uint32_t)ft((double)s14 * 0.75);
        return (uint32_t)edi;
    }
    case 3: {                                                                          /* 0x69ea9c */
        uint32_t cn = NR32(club + 0x53);
        if (!cn) return (uint32_t)edi;
        uint8_t k = NR8(cn + 0x7e);
        if (k == 1 || k == 2) return (uint32_t)ft((double)s14 * 0.25);
        return (uint32_t)edi;
    }
    default: return (uint32_t)ft((double)s14 * 0.05);                                 /* 0x69ea86 */
    }
}

uint32_t n_0069d1b0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club, uint32_t viewer,
                    uint32_t a4)
{
    (void)ra;
    (void)ecx;
    win_work_tick();
    /* 0x69d1b0..0x69d1d5: the SEH record (state -1, handler 0x95cd48, the old head) with fs:[0] at it while the
     * function runs, and the pushes of ebx, ebp, esi and edi. */
    const uint32_t b = cpu.ebx, s = cpu.esi, d = cpu.edi, p = cpu.ebp, head = NR32(RT_FS_BASE);
    NW32(sp - 4u, 0xffffffffu);
    NW32(sp - 8u, 0x95cd48u);
    NW32(sp - 0xcu, head);
    NW32(RT_FS_BASE, sp - 0xcu);
    NW32(sp - 0x9cu, b);
    NW32(sp - 0xa0u, p);
    NW32(sp - 0xa4u, s);
    NW32(sp - 0xa8u, d);
    uint32_t r = score_staff_for_job(sp, staff, club, viewer, a4, d);
    NW32(RT_FS_BASE, head);                            /* 0x69d60c */
    cpu.ebx = b;
    cpu.esi = s;
    cpu.edi = d;
    cpu.ebp = p;
    return r;
}

/* ---- 0x69fc60 MANAGER_MANAGER::is_vacancy_candidate ---- */

uint32_t n_0069fc60(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    (void)ra;
    const uint32_t body = sp - 0x210u;                 /* esp after sub 0x200 and four pushes (0x69fc60..0x69fc6b) */
    const uint32_t list = NR32(ecx + 8);
    /* 0x69fc71..0x69fc77: the cursor goes to the first node; the original puts the old one back at each exit. */
    uint32_t cur = NR32(list + 2);
    int32_t n = (int16_t)NR16(list);
    if (n <= 0) return list & ~0xffu;                  /* 0x69fc7d, 0x69fcab */
    for (int32_t i = 0;;) {
        /* 0x69fc89: the step 0x68d1b0 (data of the cursor node, the cursor to its next node) */
        uint32_t data = 0;
        if (cur) {
            data = NR32(cur);
            cur = NR32(cur + 6);
        }
        if (!data) break;
        if (NR32(data + 6) == NR32(a1)) return (list & ~0xffu) | 1u;   /* 0x69fd38 */
        i++;
        n = (int16_t)NR16(NR32(ecx + 8));
        if (i >= n) return (uint32_t)n & ~0xffu;        /* 0x69fca0..0x69fcb4 */
    }
    /* 0x69fcc0..0x69fd29: the error box. */
    uint32_t a[5] = {0x9f18a4u, 0, 0, body + 0x110u, body + 0x10u};
    nx_call(f_00944cff, body - 0x18u, 0x69fce1u, list, 5, a);
    uint32_t b[3] = {body + 0x110u, body + 0x10u, 0x3724u};
    uint32_t r = nx_call(f_0090d130, body - 0x10u, 0x69fcfbu, body + 0x10u, 3, b);
    uint32_t c[3] = {0xae24d0u, 0x9870e8u, r};
    nx_call(f_00944c9f, body - 0x1cu, 0x69fd0bu, cpu.ecx, 3, c);
    uint32_t d[3] = {0x9870e0u, 0xae24d0u, 0};
    r = nx_call(f_005e8290, body - 0x28u, 0x69fd1cu, cpu.ecx, 3, d);
    NW32(0xb67a34u, 0);
    return r & ~0xffu;
}

/* ---- 0x7c6830 PlayerStats::get_language_fluency ---- */

/* The comparator 0x7c6d40 of the key {id, language} with a row: the id difference, else 0 when either language is
 * 0xff, else the language difference. key is never 0 here. */
static int32_t fluency_cmp(uint32_t id, uint8_t lang, uint32_t row)
{
    if (!row) return 1;
    uint32_t rid = NR32(row);
    if (id != rid) return (int32_t)(id - rid);
    uint8_t rl = NR8(row + 4);
    if (lang == 0xff || rl == 0xff) return 0;
    return (int32_t)(int8_t)lang - (int32_t)(int8_t)rl;
}

/* bsearch 0x946464 (MSVC) with 6-byte rows: the same probes in the same order. */
static uint32_t fluency_find(uint32_t id, uint8_t lang, uint32_t base, uint32_t num)
{
    const uint32_t w = 6;
    uint32_t lo = base, hi = (num - 1u) * w + base;
    if (lo > hi) return 0;
    for (;;) {
        uint32_t half = num >> 1;
        if (!half) {
            if (!num) return 0;
            return fluency_cmp(id, lang, lo) ? 0 : lo;   /* 0x9464d6..0x9464ee */
        }
        uint32_t odd = num & 1u, mid = lo + (odd ? half : half - 1u) * w;
        int32_t r = fluency_cmp(id, lang, mid);
        if (!r) return mid;
        if (r < 0) {
            hi = mid - w;
            num = odd ? half : half - 1u;
        } else {
            lo = mid + w;
            num = half;
        }
        if (lo > hi) return 0;
    }
}

static uint32_t language_fluency(uint32_t sp, uint32_t ecx, uint32_t staff, uint32_t club, uint32_t a3, uint32_t use,
                                 uint32_t ebp0)
{
    const uint8_t lang = (uint8_t)a3;
    /* 0x7c683a..0x7c6865: a human manager: 10 when his nation speaks it, else 0. */
    if (staff && (int32_t)NR32(staff) >= (int32_t)NR32(STAFF_COUNT))
        return NR8(NR32(staff + 0x1a) + 0x77) != lang ? 0u : 10u;
    /* 0x7c6868..0x7c68a3: the contract's fluency when he plays in the club's nation. */
    uint32_t eax = use;
    if (use) {
        cpu.ebx = ecx;                                 /* the kept registers at 0x7c687c: ebx this (0x7c683c), */
        cpu.esi = staff;                               /* esi staff (0x7c6835), edi club (0x7c686c) */
        cpu.edi = club;
        cpu.ebp = ebp0;
        eax = c_004cf5f0(sp - 0x20u, 0x7c6881u, NR32(CONTRACTS), staff, club);
        if (eax) {
            uint32_t c = NR32(staff + 0x39);
            if (c && NR32(club + 0x53) == NR32(c + 0x53)) return (eax & ~0xffu) | (NR8(eax + 0x4f) & 0xfu);
        }
    }
    /* 0x7c68a6..0x7c68c6: his nations against the club's nation. */
    if (club) {
        uint32_t cn = NR32(club + 0x53);
        if (cn) {
            uint8_t cl = NR8(cn + 0x77);
            eax = NR32(staff + 0x1a);
            if (NR8(eax + 0x77) == cl) return (eax & ~0xffu) | 0xau;
            eax = NR32(staff + 0x1e);
            if (eax && NR8(eax + 0x77) == cl) return (eax & ~0xffu) | 0xau;
        }
    }
    /* 0x7c68c8..0x7c68de: and against the language. */
    if (NR8(NR32(staff + 0x1a) + 0x77) == lang) return (eax & ~0xffu) | 0xau;
    eax = NR32(staff + 0x1e);
    if (eax && NR8(eax + 0x77) == lang) return (eax & ~0xffu) | 0xau;
    /* 0x7c68e0..0x7c6922: the table of learnt languages. */
    uint32_t base = NR32(ecx + 0x3c);
    if (!base) return 0;
    uint32_t row = fluency_find(NR32(staff), lang, base, NR32(ecx + 0x44));
    if (!row) return 0;
    return (row & ~0xffu) | NR8(row + 5);
}

uint32_t n_007c6830(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club, uint32_t a3, uint32_t use)
{
    (void)ra;
    const uint32_t b = cpu.ebx, s = cpu.esi, d = cpu.edi, p = cpu.ebp;
    NW32(sp - 0xcu, b);                                /* 0x7c6830..0x7c6839: sub esp, 8; push ebx, esi, edi */
    NW32(sp - 0x10u, s);
    NW32(sp - 0x14u, d);
    uint32_t r = language_fluency(sp, ecx, staff, club, a3, use, p);
    cpu.ebx = b;
    cpu.esi = s;
    cpu.edi = d;
    cpu.ebp = p;
    return r;
}
