/* Native staff_interest_in_job_at_club 0x844780 and four staff preference getters (native.h, slice N-job, issue 76).
 *
 * 0x844780 staff_interest_in_job_at_club, stdcall (Staff *staff, Club *club, int check_wage, char job,
 * uint32_t *out_reasons), ret 0x14, float result in st0 (here: double). It also reads ecx (the Shortlist_Manager,
 * 0x8447ab, used at 0x845809 and 0x84600a). 2502 instructions, translated in the original's order with its
 * addresses as labels (L_xxxxxx).
 *
 * The frame: ebp = sp - 4; A = ebp & ~7; the SEH record at A - 0xc; after the sub 0x2d4 and the pushes of ebx, esi
 * and edi the frame base is E = A - 0x2ec. "[E + n]" is the original's [esp + n] at a point with no pushed
 * arguments; a callee entered after k pushes has sp = E - 4k - 4.
 * Stack slots that stay in g_mem (a callee reads or writes them): the name buffer at E + 0xec
 * (database_format_staff_name 0x53dba0 writes it, the strcmp loops read it) and the STAFF_CONTRACT at E + 0x9c
 * (0x85e410 builds it, 0x864550 uses it as this). All other locals are C variables. Date::operator= 0x417c10 at
 * 0x844c9a writes only the frame (this E + 0x64, the result E + 0x94): it is done here in C (the slot L64).
 * The SEH record (fs:[0] at g_mem 0) is not written: the original restores it before each return, and an
 * unwinding through this function stops native code (nx_call). The try level [E + 0x2e8] = 0 (0x84665f) is a
 * stack write that only the unwinder reads.
 * The x87 stack is empty (as at entry) at every call of the original, so the calls need no x87 set-up.
 *
 * Reads of g_mem: the staff record (staff + 0x00 .. 0x69: id, clubs +0x1a +0x24 +0x39, jobs +0x28 +0x3d, dates
 * +0x3e +0x40 +0x42, attributes +0x22 +0x57 .. +0x5b, nation +0x61, preferences +0x65, the record +0x69 and its
 * words +4 +8 +0xa +0xc +0x38), the clubs (+0x00, +0x53 nation and its +0x71 +0x77 +0x7e, +0x57 and its +0x69,
 * +0x64, +0x69 and its +0x38 -> +0x33, +0x73, +0x80, +0xb3 +0xb7 +0xbb, +0xcf manager and its +0x1a +0x69 and its
 * +0xa, +0x1db), the contract record (get_contract_for_club: +0xc +0x44 +0x45 +0x49 +0x4e), the nations' +0x71
 * records, the dates [0xae2c90] [0xae2c92] [0xdd6ec8 .. 0xdd6ecf], the staff count [0xae2364], the tables
 * [0xae2d14] [0xae23d0] [0xb67a44] [0xae2a38] [0xae1050] [0xde1f54] [0xb74350], the slot table [this + 0xdc], the
 * nation and club ids [0x9d0118] [0x9d011c] [0x9cf2ac] [0x9cf51c] [0x9cf360] [0x9cf6f8] [0x9cf764] [0x9cfa10],
 * the names at 0xa82604 0xa82614 0xa82620 and the x87 constants of .rdata (0x967878 .. 0x96f9b8, float 0x968e70).
 * Writes of g_mem outside the stack: *out_reasons only. All other writes come from the callees.
 *
 * The four getters (Database.cpp), cdecl, 2 arguments, pure reads of the preference record at staff + 0x65:
 * 0x547d30 staff_dislikes_club (staff, club): club in [pref + 0x10], [pref + 0x14], [pref + 0x18].
 * 0x547d60 staff_favours_club (staff, club): club in [pref + 4], [pref + 8], [pref + 0xc].
 * 0x547810 staff_is_favoured_by (target, owner): target in [owner pref + 0x1c], [+ 0x20], [+ 0x24].
 * 0x547840 staff_is_disliked_by (target, owner): target in [owner pref + 0x28], [+ 0x2c], [+ 0x30]. */
#include "native.h"

/* The x87 rounds each operation; clang on arm64 would fuse a * b + c into one fma (-ffp-contract=on). */
#pragma STDC FP_CONTRACT OFF

NATIVE_IMPL(00844780);
NATIVE_IMPL(00547d30);
NATIVE_IMPL(00547d60);
NATIVE_IMPL(00547810);
NATIVE_IMPL(00547840);

static inline double K(uint32_t a) { return NRF64(a); }
/* fcom: C0 is set when st0 < src or unordered ("test ah, 1"). */
static inline int c0(double st0, double src) { return !(st0 >= src); }
/* C0 or C3 ("test ah, 0x41"): not (st0 > src). */
static inline int c0c3(double st0, double src) { return !(st0 > src); }
static inline void orw(uint32_t p, uint32_t bits) { NW32(p, NR32(p) | bits); }
static inline int32_t S8(uint32_t a) { return (int8_t)NR8(a); }
static inline int32_t S16(uint32_t a) { return (int16_t)NR16(a); }

/* ---- The getters ---- */

uint32_t n_00547d30(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club)
{
    (void)sp, (void)ra, (void)ecx;
    if (!staff) return 0;                                           /* 0x547d34 */
    uint32_t p = NR32(staff + 0x65);                                /* 0x547d38 */
    if (!p || !club) return 0;
    return NR32(p + 0x10) == club || NR32(p + 0x14) == club || NR32(p + 0x18) == club; /* 0x547d47 .. 0x547d54 */
}

uint32_t n_00547d60(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club)
{
    (void)sp, (void)ra, (void)ecx;
    if (!staff) return 0;                                           /* 0x547d64 */
    uint32_t p = NR32(staff + 0x65);                                /* 0x547d68 */
    if (!p || !club) return 0;
    return NR32(p + 4) == club || NR32(p + 8) == club || NR32(p + 0xc) == club; /* 0x547d77 .. 0x547d84 */
}

uint32_t n_00547810(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t target, uint32_t owner)
{
    (void)sp, (void)ra, (void)ecx;
    if (!target || !owner) return 0;                                /* 0x547814, 0x54781c */
    uint32_t p = NR32(owner + 0x65);                                /* 0x547820 */
    if (!p) return 0;
    return NR32(p + 0x1c) == target || NR32(p + 0x20) == target || NR32(p + 0x24) == target; /* 0x547827 .. */
}

uint32_t n_00547840(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t target, uint32_t owner)
{
    (void)sp, (void)ra, (void)ecx;
    if (!target || !owner) return 0;                                /* 0x547844, 0x54784c */
    uint32_t p = NR32(owner + 0x65);                                /* 0x547850 */
    if (!p) return 0;
    return NR32(p + 0x28) == target || NR32(p + 0x2c) == target || NR32(p + 0x30) == target; /* 0x547857 .. */
}

/* ---- staff_interest_in_job_at_club ---- */

/* Recompiled callees (not in the native set). */
void f_0053dba0(void); /* database_format_staff_name, cdecl (staff, buffer, size, style) */
void f_004b02e0(void); /* comp_util_get_league_clash_type, cdecl (club_a, club_b), char */
void f_0085e410(void); /* STAFF_CONTRACT::STAFF_CONTRACT, thiscall */
void f_00864550(void); /* STAFF_CONTRACT::default_staff_contract, thiscall, 6 words, ret 0x18, float */
void f_00597db0(void); /* Finance::get_max_staff_wage, thiscall (job), ret 4 */

/* database_format_staff_name (staff, E + 0xec, 0x1f4, 1) and the inline strcmp with a name of .rdata
 * (0x84480b .. 0x844848 and the two copies): 1 when the names are equal. */
static int name_is(uint32_t E, uint32_t staff, uint32_t ra, uint32_t name)
{
    const uint32_t a[4] = {staff, E + 0xecu, 0x1f4u, 1u};
    nx_call(f_0053dba0, E - 0x14u, ra, cpu.ecx, 4, a);
    uint32_t p = E + 0xecu, q = name;
    for (;;) {
        uint8_t c = NR8(p);
        if (c != NR8(q)) return 0;
        if (!c) return 1;
        p++, q++;
    }
}

/* The x87 _ftol result as the 16-bit register that the original keeps. */
static inline int32_t ftol16(double v) { return (int16_t)n_ftol(v); }

/* The wage-level value of a club, 0x8455b9 .. 0x8455e1 and 0x845db2 .. 0x845dda: min(rep * K, K2), _ftol. */
static inline uint32_t rep_level(int32_t rep) {
    double x = (double)rep * K(0x9689b0);
    if (!c0(x, K(0x96d470))) x = K(0x96d470);
    return n_ftol(x);
}

/* The manager-ability blend, 0x845650 .. 0x845717 and 0x845e54 .. 0x845f1b. r: the _ftol of the club record
 * value (16 bits), d: the manager value. */
static uint32_t manager_blend(int32_t r, int32_t d)
{
    double v;
    if (r < 0x1388) {                                               /* 0x845679 */
        double f = K(0x9688a0) - (double)r * K(0x96a618);           /* 0x845686 .. 0x845697 */
        double dd = (double)d;
        double q = dd / f;                                          /* 0x8456a3 */
        double m = dd - f * K(0x968908);                            /* 0x8456ab, 0x8456b1 */
        v = c0c3(q, m) ? m : q;                                     /* 0x8456b7 .. 0x8456c6 */
    } else {
        double f = (double)r * K(0x96a5c0) + K(0x968968);           /* 0x8456d3 .. 0x8456e4 */
        double dd = (double)d;
        double q = dd * f;                                          /* 0x8456f0 */
        double m = f * K(0x968908) + dd;                            /* 0x8456f8, 0x8456fe */
        v = c0(q, m) ? q : m;                                       /* 0x845704 .. 0x845713 */
    }
    return n_ftol(v);
}

double n_00844780(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club, uint32_t chk, uint32_t a4,
                  uint32_t out)
{
    (void)ra;
    const uint32_t A = (sp - 4u) & ~7u, E = A - 0x2ecu;
    const uint32_t mgr = ecx;                                       /* 0x8447ab: [E + 0x90] */
    const int32_t job = (int8_t)a4;
    double s, t;                                                    /* s: [E + 0x14]; t: st0 where it differs */
    float f60, f74, f84, f88, f8c;
    uint32_t cur, contract, L30 = 0, L34 = 0, L40 = 0, L4c = 0, L5c = 0, L70 = 0, L78 = 0, L1c = 0;
    int32_t j13, L46 = 0, L47 = 0;                                  /* [E + 0x13], [E + 0x46], [E + 0x47] = 0 */
    double L7c = 1.0, L24 = 0, d4c, d1c;                            /* [E + 0x7c] = 1.0 (0x8447bf, 0x8447c3) */
    int32_t si, di, ax, bx;

    if (out) NW32(out, 0);                                          /* 0x8447ce */
    if (!NR32(staff + 0x69) || !NR32(club + 0x53) || !NR32(staff + 0x1a)) goto L_8467f1; /* 0x8447d5 .. 0x8447ed */
    if (staff) {                                                    /* 0x8447f3 */
        int famous = name_is(E, staff, 0x844810u, 0xa82620u) ||     /* "Dario Gradi" */
                     name_is(E, staff, 0x844865u, 0xa82614u) ||     /* "Pat Nevin" */
                     name_is(E, staff, 0x8448b6u, 0xa82604u);       /* "Kevin Keegan" */
        if (famous && NR32(staff + 0x39)) goto L_8467f1;            /* 0x8448f2 */
    }
    {
        const int32_t cl = S8(staff + 0x3d), bl = S8(staff + 0x28);  /* 0x8448fb, 0x844907 */
        if (cl == 0x11 || bl == 0x11) goto L_8467f1;
        if (job != 5 && (int32_t)NR32(staff) >= (int32_t)(NR32(0xae2364) - 0x10u)) goto L_8467f1; /* 0x844916 */
        const uint32_t edx = NR32(staff + 0x24);                    /* 0x84492d */
        if (edx && bl == 5) goto L_8467f1;
        if (job == 0) goto L_8449ec;                                /* 0x84493d: the 0x8449d8 test is skipped */
        if (job != 5 && (cl == 5 || cl == 0xc || bl == 5 || bl == 0xc)) { /* 0x844945 .. 0x84495b */
            uint32_t r = NR32(staff + 0x69);
            if (S16(r + 0xa) > 0x109a || S16(r + 4) > 0x64) goto L_8467f1;
        }
        if (job == 0xa && cl != 0xa && cl != 0) goto L_8467f1;      /* 0x84497d */
        if (bl == 5 && edx) goto L_8467f1;                          /* 0x84498d */
        if (job != 0xf && job != 0xc && job != 5 && NR32(staff + 0x61) && cl == 0xb) { /* 0x84499a .. 0x8449b3 */
            uint32_t c = NR32(staff + 0x39);
            if (c && club != c) goto L_8467f1;                      /* 0x8449b5 .. 0x8449c3 */
        }
        if (job != 0xa && cl == 0xa) goto L_8467f1;                 /* 0x8449d8 */
    L_8449ec:
        if (club) {
            if (job != 5 && (cl == 5 || cl == 0xc || bl == 5 || bl == 0xc)) { /* 0x8449f4 .. 0x844a0a */
                uint32_t c = NR32(staff + 0x39);
                if (c) {
                    uint32_t e = NR32(club + 0x57);
                    if (e) {
                        uint32_t f = NR32(c + 0x57);
                        if (f && S16(f + 0x69) >= S16(e + 0x69)) goto L_8467f1; /* 0x844a21 */
                    }
                    if (S16(c + 0x80) > S16(club + 0x80) - 0x2ee) goto L_8467f1; /* 0x844a2f .. 0x844a45 */
                }
            }
            if (S16(club + 0x80) < 0xabe) {                         /* 0x844a4e */
                uint32_t n = NR32(club + 0x53);
                if (n) {
                    uint32_t c = NR32(staff + 0x39);
                    if (c && NR32(c + 0x53) == n) goto L_8467f1;    /* 0x844a67 */
                    if (c_0053d980(E - 0x10u, 0x844a79u, 0, staff, n, 1)) goto L_8467f1; /* 0x844a74 */
                }
            }
        }
    }
    /* 0x844a87: the weights of the four reputations, kept as float32 in the frame. */
    {
        f74 = (job == 5 || job == 0xc) ? 0.0f : 1.0f;               /* 0x844a89, 0x844a97 */
        double a57 = (double)S8(staff + 0x57), a5b = (double)S8(staff + 0x5b);
        f88 = (float)((K(0x968dc0) - a57 * K(0x967878)) - a5b * K(0x967878)); /* 0x844aa7 .. 0x844acd */
        f84 = (float)(a57 * K(0x968a98) + K(0x9689b0));             /* 0x844ad4 .. 0x844ae2 */
        double v = a57 * K(0x967888) + K(0x968968);                 /* 0x844ae9, 0x844aef */
        f60 = (float)v;                                             /* 0x844af5 fst */
        v = v + (double)f84;
        v = v + (double)f88;
        v = v + (double)f74;
        v = v + (double)NRF32(0x968e70);
        f8c = (float)v;                                             /* 0x844b11 fst */
        if (c0c3(v, K(0x9689a0))) f8c = 0.5f;                       /* 0x844b18 .. 0x844b25 */
    }
    /* 0x844b30: the current club and job of the staff. */
    cur = NR32(staff + 0x39);
    j13 = S8(staff + 0x3d);
    if (!cur || c_0053b900(E - 8u, 0x844b48u, 0, club)) {          /* 0x844b40 .. 0x844b4d */
        uint32_t c = NR32(staff + 0x24);
        if (c) {
            int32_t j = S8(staff + 0x28);
            if (j != 0xb) cur = c, j13 = j;                         /* 0x844b5d .. 0x844b63 */
        }
    }
    if (cur && !NR32(cur + 0x53)) return K(0x968e38);               /* 0x844b67 .. 0x844b8c */
    contract = c_004cf5f0(E - 0xcu, 0x844b9cu, NR32(0xae1050), staff, cur); /* 0x844b97 */
    if (club == cur)
        s = 3.5;                                                    /* 0x844d24: 0x400c0000:0 */
    else {
        if (contract && cur) {                                      /* 0x844baa .. 0x844bce */
            uint32_t n1 = NR32(cur + 0x53), n2;
            if (n1 && (n2 = NR32(club + 0x53)) && NR8(n2 + 0x77) == NR8(n1 + 0x77) && (NR8(contract + 0x45) & 0x20))
                goto L_8467f1;
        }
        s = (job == 5 || job == 0xc) ? 2.25 : 1.5;                  /* 0x844bd4 .. 0x844bf9 */
        if (!cur) {                                                 /* 0x844c01 */
            uint32_t d0 = NR32(0xdd6ec8), d1 = NR32(0xdd6ecc);
            uint32_t cx = NR16(0xae2c92);
            uint32_t L64 = d0, L68 = d1;                            /* 0x844c1d, 0x844c21 */
            uint32_t yr = d0 >> 16;                                 /* [E + 0x66] */
            if (yr > cx) goto L_844d34;                             /* 0x844c2d ja */
            if (yr == cx && (int16_t)d0 > (int16_t)NR16(0xae2c90)) goto L_844d34; /* 0x844c35 .. 0x844c43 */
            uint32_t si16 = NR16(0xdd6eca);
            L64 = NR32(staff + 0x3e);                               /* 0x844c53 .. 0x844c5d */
            L68 = NR32(staff + 0x42);
            uint32_t y2 = L64 >> 16;                                /* [E + 0x36] */
            int later = y2 < si16 || (y2 == si16 && (int16_t)L64 < (int16_t)d0); /* 0x844c74 .. 0x844c87 */
            if (later) {                                            /* 0x844c9a Date::operator=, frame only */
                L64 = (NR16(0xdd6ec8 + 2) << 16) | NR16(0xdd6ec8);
                L68 = NR32(0xdd6ecc);
                cx = NR16(0xae2c92);                                /* 0x844c9f */
            }
            (void)L68;
            int32_t days = ((int32_t)cx - (int32_t)(L64 >> 16)) * 365 - (int16_t)L64 + S16(0xae2c90); /* 0x844ca6 */
            if (days > 0x1f4) days = 0x1f4;                         /* 0x844cd0 */
            double x = (double)(int32_t)((uint32_t)days * (uint32_t)days) /
                       ((double)S16(NR32(staff + 0x69) + 0xa) + K(0x96f958)); /* 0x844cdc .. 0x844d01 */
            if (c0(K(0x96d6a0), x)) x = K(0x96d6a0);                /* 0x844d03 .. 0x844d14 */
            s = x + s;                                              /* 0x844d1a */
        }
    }
L_844d34:
    if (c_00547d30(E - 0xcu, 0x844d41u, 0, staff, club)) {        /* 0x844d3c */
        s = s * K(0x968f78);
        if (out) orw(out, 2);
    }
    if (c_00547d30(E - 0xcu, 0x844d72u, 0, staff, cur)) {         /* 0x844d6d */
        s = s + s;
        if (out) orw(out, 4);
    }
    if (c_00547d60(E - 0xcu, 0x844d94u, 0, staff, cur)) {         /* 0x844d8f */
        if (NR8(cur + 0x64) != 1 && NR8(club + 0x64) == 1)         /* 0x844d9b .. 0x844da9 */
            s = s * K(0x969520);
        else
            s = s * K(0x968968);
        if (out && contract && !NR8(contract + 0x49)) orw(out, 8); /* 0x844dc5 .. 0x844ddc */
    }
    if (c_00547d60(E - 0xcu, 0x844dedu, 0, staff, club)) {        /* 0x844de8 */
        if (out) orw(out, 0x10);
        s = s * K(0x968930);
    }
    /* 0x844e12: the derby and rival factor. */
    if (cur) {
        if (cur != club) {
            if (club != NR32(cur + 0xb3) && club != NR32(cur + 0xb7) && club != NR32(cur + 0xbb)) {
                const uint32_t a[2] = {club, cur};
                if (!(uint8_t)nx_call(f_004b02e0, E - 0xcu, 0x844e43u, cpu.ecx, 2, a)) goto L_844f81; /* 0x844e3e */
            }
            /* 0x844e52 */
            double f, a59 = (double)S8(staff + 0x59);
            uint32_t n1 = NR32(0x9d0118), n2 = NR32(0x9d011c), id = NR32(club);
            if ((id == n1 || id == n2) && (NR32(cur) == n1 || NR32(cur) == n2))
                f = K(0x968968) - a59 * K(0x967878);                /* 0x844f3d */
            else if (NR32(NR32(club + 0x53)) == NR32(0x9cf360))
                f = K(0x967890) - a59 * K(0x968958);                /* 0x844e88 */
            else if ((club == NR32(cur + 0xb3) || club == NR32(cur + 0xb7) || club == NR32(cur + 0xbb)) &&
                     NR32(club + 0x57) == NR32(cur + 0x57)) {       /* 0x844ea8 .. 0x844ec8 */
                int32_t d = S16(club + 0x80) - S16(cur + 0x80);
                if (d < 0) d = -d;                                  /* 0x844eda .. 0x844edd */
                if (d < 0x4e2)
                    f = K(0x969040) - a59 * K(0x967878);            /* 0x844ee6 */
                else
                    f = K(0x9689b0) - a59 * K(0x968958);            /* 0x844f03 */
            } else
                f = K(0x969520) - a59 * K(0x967878);                /* 0x844f20 */
            s = s * f;                                              /* 0x844f58 .. 0x844f5e */
            if (out && c0(f, K(0x968e40))) orw(out, 0x20);          /* 0x844f6c .. 0x844f7d */
            goto L_844fca;
        }
    L_844f81: {
            uint32_t n = NR32(NR32(club + 0x53)), A1 = NR32(0x9cf2ac), B1 = NR32(0x9cf51c);
            if (n == B1 && NR32(NR32(cur + 0x53)) == A1 && NR32(NR32(staff + 0x1a)) == A1) { /* 0x844f92 .. 0x844fad */
                s = s * K(0x967888);                                /* 0x844fb3 */
                if (out) orw(out, 2);
            } else if (n == A1 && NR32(NR32(cur + 0x53)) == B1 && NR32(NR32(staff + 0x1a)) == B1) { /* 0x8450db */
                s = s * K(0x967880);                                /* 0x8450fc */
                if (out) orw(out, 2);
            }
        }
    }
L_844fca:
    if (job != 5 && job != 0xc) {
        uint32_t m = NR32(club + 0xcf);
        if (c_00547810(E - 0xcu, 0x844fe9u, 0, m, staff)) {       /* 0x844fe4 */
            s = s + s;
            if (out) orw(out, 0x40);
        }
        if (c_00547840(E - 0xcu, 0x84501eu, 0, NR32(club + 0xcf), staff)) { /* 0x845019 */
            s = s * K(0x968f78);
            if (out) orw(out, 0x80);
        }
    }
    if (cur) {                                                      /* 0x845040 */
        if (c_00547840(E - 0xcu, 0x845056u, 0, NR32(cur + 0xcf), staff)) { /* 0x845051 */
            s = s + s;
            if (out) orw(out, 0x100);
        }
        if (c_00547810(E - 0xcu, 0x845082u, 0, NR32(cur + 0xcf), staff)) { /* 0x84507d */
            s = s * K(0x968968);
            if (out) orw(out, 0x200);
        }
    }
    if (NR32(staff + 0x61)) {                                       /* 0x8450a5 */
        if (c_008cca10(E - 0xcu, 0x8450c1u, NR32(0xde1f54), staff, 0)) { /* 0x8450bc */
            if (out) orw(out, 0x10000000);
            goto L_8467f1;
        }
    }
    /* 0x845127: the contract's happiness. */
    if (!contract) {
        if (club == cur) {
            j13 = job;                                              /* 0x845139 */
            goto L_845bd4;
        }
    } else {
        double e = (double)S8(contract + 0x44);
        if (club == cur) {
            j13 = job;                                              /* 0x84514e */
            s = s * (e * K(0x969028) + K(0x967890));                /* 0x845152 .. 0x845164 */
            goto L_845bd4;
        }
        double f = K(0x967890) - e * K(0x969028);                   /* 0x84516e .. 0x84517a */
        s = s * f;                                                  /* 0x845180 .. 0x845186 */
        if (out && !(NR8(contract + 0x4e) & 8)) {                   /* 0x84518c .. 0x845192 */
            if (!c0c3(f, K(0x968940)))
                orw(out, 0x400);                                    /* 0x8451a1 */
            else if (c0(f, K(0x968e48)))
                orw(out, 0x800);                                    /* 0x8451b9 */
        }
    }
    /* 0x8451d6: the staff's current job (table 0x846810). */
    {
        int flag = 0;                                               /* 0x845311: or 0x8000000 */
        int j5 = job == 5 || job == 0xc;
        switch (j13) {
        case 1:
        L_8451ea:
            s = s * K(0x967898);
            break;
        case 2: case 3: case 4:                                     /* 0x845259 */
            if (job == 5 && S16(club + 0x80) >= 0x1770)
                s = s * K(0x968968);
            else
                goto L_8451ea;
            break;
        case 5: case 12:                                            /* 0x8451f5 */
            if (cur) {
                s = s * K(0x96a6a8);
                if (out) orw(out, 0x4000000);
            } else
                s = s * K(0x96a5d0);
            break;
        case 6: case 13:                                            /* 0x845274 */
            s = s * K(0x968940);
            flag = out && j5;
            break;
        case 8: case 15: {                                          /* 0x845296 */
            double e = (double)S8(staff + 0x57) * K(0x967888) + K(0x9689b0);
            s = s * e;
            flag = out && j5;
            break;
        }
        case 7: case 14:                                            /* 0x8452c3 */
            s = s * K(0x96d7d0);
            flag = out && j5;
            break;
        case 9: case 10:                                            /* 0x8452d9 */
            flag = out && (j5 || job == 6 || job == 0xd || job == 0xe || job == 0xf || job == 7 || job == 8);
            break;
        case 16: {                                                  /* 0x84521e */
            int32_t a = S8(staff + 0x57);
            if (a <= 1) a = 1;                                      /* 0x845240 */
            s = s * (K(0x9688b0) / (double)a);
            break;
        }
        default:                                                    /* 0x845307, also 11 */
            s = s * K(0x9688b0);
            flag = out != 0;
            break;
        }
        if (flag) orw(out, 0x8000000);
    }
    /* 0x84531a: the job offered (table 0x846850). dl = j13. */
    L5c = (uint32_t)job;
    {
        const int d5 = j13 == 5 || j13 == 0xc;
        switch (job) {
        case 0:
            goto L_8467f1;                                          /* 0x8467ef */
        case 1:
            s = s * K(0x9688b0);                                    /* 0x845331 */
            break;
        case 2: case 3: case 4:
            s = s * K(0x96f950);                                    /* 0x84533c */
            break;
        case 5: case 12:
            s = s * K(0x96f948);                                    /* 0x845347 */
            if (d5) s = s * K(0x968940);                            /* 0x84535b */
            break;
        case 6: case 13:
            s = s * K(0x968968);                                    /* 0x845367 */
            if (d5) s = s * K(0x968e00);                            /* 0x8453cb */
            break;
        case 7: case 8: case 14: case 15:
            s = s * K(0x968e00);                                    /* 0x84537d */
            if (d5) s = s * K(0x968e00);
            break;
        case 9: case 10:                                            /* 0x845385 */
            s = s * ((j13 == 9 || j13 == 0xa) ? K(0x968e00) : K(0x9689e0));
            if (NR32(staff + 0x61)) s = s * K(0x9689e0);            /* 0x8453ab */
            if (d5) s = s * K(0x968e00);
            break;
        default:                                                    /* 0x8453b7, also 11 */
            s = s * K(0x967880);
            if (d5) s = s * K(0x968e00);
            break;
        }
        if (cur && d5) {                                            /* 0x8453d9 .. 0x8453e5 */
            uint32_t tb = NR32(0xb67a44);
            if (tb) {
                uint32_t r = NR32(tb) + NR32(cur) * 0x49u;          /* 0x8453f1 .. 0x845403 */
                int32_t v = (S8(staff + 0x59) + S8(staff + 0x58)) * 500 + S16(r + 8) + S16(r + 6);
                if (v < 0x1f40) s = s * K(0x968dc0);                /* 0x845427 .. 0x845438 */
            }
        }
    }
    /* 0x84543c: the club offering the job: its reputation, its wage level, the manager and the finances. */
    {
        int32_t a = S8(NR32(club + 0x53) + 0x7e);
        if (a < 1 || a > 3) a = 3;
        L47 = (int8_t)(a * a);                                      /* 0x84544c */
        uint32_t r = NR32(club + 0x69), x38;
        int32_t esi;
        di = S16(club + 0x80);
        esi = di;
        if (r && (x38 = NR32(r + 0x38))) {
            int32_t b = S8(x38 + 0x33);
            if (!b)
                L30 = (uint32_t)(esi / 2);                          /* 0x84546b .. 0x84547d */
            else {
                int32_t q = (b * esi) / 15;                         /* 0x845484 .. 0x8454b3 */
                L40 = (uint32_t)esi;
                double x = (double)esi * K(0x96d5e0), dq = (double)q;
                if (c0c3(x, dq)) x = dq;                            /* 0x8454c1 .. 0x8454ce */
                L30 = n_ftol(x);
            }
        } else {
            L40 = (uint32_t)esi;                                    /* 0x8454ea */
            L30 = n_ftol((double)esi * K(0x96d5e0));
        }
        uint32_t e = NR32(club + 0x57);                             /* 0x845504 */
        if (!e)
            L40 = (uint32_t)di;                                     /* 0x84556e */
        else if (di >= 0x1d4c && (int32_t)NR32(club + 0x73) > 0x88b8) {
            int32_t t5 = S16(e + 0x69) * 500;
            L40 = (uint32_t)(t5 > esi ? t5 : esi);
        } else {
            int32_t c = S16(e + 0x69);
            int32_t d = esi / 2 + c * 250, t5 = c * 500;            /* 0x84553b .. 0x84555b */
            L40 = (uint32_t)(t5 > d ? t5 : d);
        }
        int32_t k = (int32_t)NR32(club + 0x1db);                    /* 0x845572 */
        if (k <= -1) k = (int32_t)NR32(NR32(0xae2d14) + NR32(club) * 6u);
        uint32_t rec;
        if (k > -1 && (rec = (uint32_t)k * 0x6bu + NR32(0xae23d0)) != 0) { /* 0x845590 .. 0x8455a8 */
            L78 = rec;
            L4c = (uint16_t)(NR16(rec + 0x69) * 0x258u);            /* 0x8455aa */
        } else
            L4c = rep_level((int16_t)L40);                          /* 0x8455b9 */
        /* 0x8455ea: the club's manager. */
        uint32_t m = NR32(club + 0xcf);
        if (!m || !NR32(m + 0x69))
            di = 0;
        else {
            di = (int32_t)c_005407e0(E - 0x10u, 0x845615u, 0, m, staff, 1); /* 0x845610 */
            uint32_t tb = NR32(0xb67a44);
            if (tb && job != 5) {                                   /* 0x84561e .. 0x84562c */
                int32_t cx = 0, axv = 0;
                if (club) {
                    uint32_t rr = NR32(tb) + NR32(club) * 0x49u;
                    cx = S16(rr + 6);
                    axv = S16(rr + 8);
                }
                int32_t rv = ftol16((double)cx * K(0x968f80) + (double)axv * K(0x968f78)); /* 0x845650 .. 0x845674 */
                di = (int32_t)manager_blend(rv, (int16_t)di);
            }
        }
        /* 0x84571e: the club's reputation, by the wealth band. */
        si = S16(club + 0x80);
        if (!c_0053b900(E - 8u, 0x84572bu, 0, club)) {             /* 0x845726 */
            uint32_t fin = c_005a0590(E - 8u, 0x845742u, NR32(0xae2a38), club); /* 0x84573d */
            if (fin) {
                int32_t band = (int8_t)c_005986b0(E - 4u, 0x845751u, fin); /* 0x84574c */
                switch (band + 2) {                                 /* table 0x846890 */
                case 0: si = ftol16((double)si * K(0x968e40)); break; /* 0x8457c2 */
                case 1: si = ftol16((double)si * K(0x969520)); break; /* 0x8457af */
                case 3:                                             /* 0x845789 */
                    si = ftol16((double)si * K(0x968928));
                    if (si < 0x109a) si = 0x109a;
                    break;
                case 4:                                             /* 0x845763 */
                    si = ftol16((double)si * K(0x968940));
                    if (si < 0x1676) si = 0x1676;
                    break;
                default: break;
                }
            }
        }
        double x;
        if (c_0053b900(E - 8u, 0x8457e0u, 0, club) && !c_005409b0(E - 8u, 0x8457edu, 0, club)) /* 0x8457db .. */
            x = (double)si * K(0x96f940);
        else {
            int32_t v = S16(NR32(club) * 9u + NR32(mgr + 0xdc) + 5u); /* 0x845807 .. 0x84581c */
            x = (double)v * K(0x968e00) + (double)si * K(0x968e48);
        }
        ax = ftol16(x);                                             /* 0x84583f */
        /* 0x845844: the weighted reputation. */
        double w = (double)(int16_t)L4c * (double)f60;
        w = w + (double)(int16_t)L40 * (double)f84;
        w = w + (double)(int16_t)di * (double)f74;
        w = w + (double)(int16_t)L30 * (double)f88;
        w = w + (double)ax;
        w = w / (double)f8c;
        si = ftol16(w);                                             /* 0x8458a4 */
        if (c_0053b900(E - 8u, 0x8458b1u, 0, club) && NR32(club + 0x53) == NR32(staff + 0x1a)) /* 0x8458ac */
            si = ftol16((double)si * K(0x96f940));
        if (!c_0053b900(E - 8u, 0x8458e1u, 0, club)) {             /* 0x8458dc */
            int32_t b = S8(club + 0x64);
            if (b != 1) {
                int32_t c = (int32_t)NR8(staff + 0x22);
                c = c * c + 400;
                int32_t lim = si - c * 5, h = si / 2;               /* 0x8458f3 .. 0x845911 */
                si = (int16_t)(h < lim ? h : lim);
                if (b == 3) {                                       /* 0x84591b */
                    int32_t l2 = si - 0x7d0, h2 = si / 2;
                    si = (int16_t)(h2 < l2 ? h2 : l2);
                }
            }
        }
        L34 = n_ftol((double)(int16_t)si * K(0x968940) - K(0x9688e8)); /* 0x845939 .. 0x84595a */
        uint32_t n = NR32(club + 0x53);
        if (n) {                                                    /* 0x845963 */
            double v = (double)((int16_t)L34 + 0x1388);
            d4c = v * K(0x968d78) * v;                              /* 0x84597f .. 0x845989 */
            double lf;
            if (NR32(staff + 0x61))                                 /* 0x84599f */
                lf = (double)(int8_t)c_007c6830(E - 0x14u, 0x8459a4u, NR32(0xb74350), staff, club, NR8(n + 0x77), 1);
            else
                lf = K(0x9688b0);
            L24 = lf * K(0x967880);                                 /* 0x8459b7 .. 0x8459bf */
            double r2 = d4c / (K(0x96f938) - lf * K(0x96a648));     /* 0x8459c3 .. 0x8459cf */
            double v2 = c0c3(L24, r2) ? r2 : L24;                   /* 0x8459d3 .. 0x8459e2 */
            v2 = v2 + K(0x968918);
            L24 = v2;                                               /* 0x8459f1 */
            s = v2 * s;                                             /* 0x8459f5, 0x8459f9 */
            if (out && c0(L24, K(0x968e48))) orw(out, 0x10000);     /* 0x8459ff .. 0x845a10 */
        }
    }
    /* 0x845a1c: the staff's nationality against the club's nation and its manager. */
    if (cur) {
        uint32_t n = NR32(club + 0x53);
        if (n && !c_0053d980(E - 0x10u, 0x845a36u, 0, staff, n, 1)) goto L_845b1d; /* 0x845a31 */
        if (NR32(cur + 0x53) == NR32(club + 0x53)) goto L_845b1d;   /* 0x845a45 */
    }
    {
        int done = 0;
        uint32_t m;
        if (job != 5 && job != 0xc && (m = NR32(club + 0xcf)) && (m = NR32(m + 0x1a))) { /* 0x845a53 .. 0x845a71 */
            if (!c_0053d980(E - 0x10u, 0x845a7eu, 0, staff, m, 1)) { /* 0x845a79 */
                uint32_t k = L5c - 2u;                              /* tables 0x8468b8, 0x8468a4 */
                double f;
                if (k > 0xd)
                    f = K(0x967898);
                else {
                    static const uint8_t ix[14] = {0, 0, 0, 4, 1, 2, 2, 3, 3, 4, 4, 1, 2, 2};
                    static const uint32_t kf[5] = {0x969520, 0x969040, 0x96a5d0, 0x968968, 0x967898};
                    f = K(kf[ix[k]]);
                }
                s = s * f;                                          /* 0x845aa0 .. 0x845b19 */
                done = 1;
            }
        }
        if (!done) {                                                /* 0x845ae0, table 0x8468c8 */
            uint32_t k = L5c - 2u;
            static const uint32_t kf2[14] = {0x9689e0, 0x9689e0, 0x9689e0, 0x968e80, 0x96d6d8, 0x968918, 0x968918,
                                             0x968918, 0x968918, 0x96a350, 0x968e80, 0x96d6d8, 0x968918, 0x968918};
            s = s * K(k > 0xd ? 0x96a350u : kf2[k]);
        }
    }
L_845b1d:
    if (!cur) {
        s = s * K(0x968e18);                                        /* 0x845b21 */
        goto L_845bd8;
    }
    {
        /* 0x845b30: the time at the current club. */
        int32_t days = ((int32_t)NR16(0xae2c92) - (int32_t)NR16(staff + 0x40)) * 365 - S16(staff + 0x3e) +
                       S16(0xae2c90);
        int32_t a59 = S8(staff + 0x59);
        if (days < (a59 + 8) * 15) goto L_8467f1;                   /* 0x845b6f */
        int32_t q = (int32_t)((uint32_t)days * (uint32_t)days) / 20; /* 0x845b75 .. 0x845b8c */
        int32_t dv = a59 + 6;
        if (dv < 1) dv = 1;
        int32_t y = q / dv;                                         /* 0x845b9b */
        if (y < 0) goto L_8467f1;
        if (y > 0x190) y = 0x190;
        else if (y == 0) goto L_8467f1;
        L7c = (double)y * K(0x969028);                              /* 0x845bc2 .. 0x845bd0 */
    }
L_845bd4:
    if (!cur) goto L_845bd8;
    /* 0x845c35: the current club: the same measures as for the club offering the job. */
    {
        uint32_t c = cur, n = NR32(c + 0x53);
        int32_t a = n ? S8(n + 0x7e) : 3;
        if (a < 1 || a > 3) a = 3;
        L46 = (int8_t)(a * a);                                      /* 0x845c4f */
        uint32_t r = NR32(c + 0x69), x38;
        bx = S16(c + 0x80);
        L5c = (uint32_t)bx;
        int32_t esi = bx;
        if (r && (x38 = NR32(r + 0x38))) {
            int32_t b = S8(x38 + 0x33);
            if (!b)
                L4c = (uint32_t)(esi / 2);                          /* 0x845c78 */
            else {
                int32_t q = (b * esi) / 15;                         /* 0x845c81 .. 0x845ca6 */
                L30 = (uint32_t)esi;
                double x = (double)esi * K(0x96d5e0), dq = (double)q;
                if (c0c3(x, dq)) x = dq;                            /* 0x845cb4 .. 0x845cc1 */
                L4c = n_ftol(x);
            }
        } else {
            L30 = (uint32_t)esi;                                    /* 0x845cd1 */
            L4c = n_ftol((double)esi * K(0x96d5e0));
        }
        uint32_t e = NR32(c + 0x57);                                /* 0x845cec */
        if (!e)
            L30 = (uint32_t)bx;                                     /* 0x845d58 */
        else if (bx >= 0x1d4c && (int32_t)NR32(c + 0x73) > 0x88b8) {
            int32_t t5 = S16(e + 0x69) * 500;
            L30 = (uint32_t)(t5 > esi ? t5 : esi);
        } else {
            int32_t cc = S16(e + 0x69);
            int32_t d = esi / 2 + cc * 250, t5 = cc * 500;          /* 0x845d23 .. 0x845d45 */
            L30 = (uint32_t)(t5 > d ? t5 : d);
        }
        int32_t k = (int32_t)NR32(c + 0x1db);                       /* 0x845d5c */
        int use;
        if (k > -1 && (k != (int32_t)NR32(0x9cf6f8) || bx < 0x1388))
            use = 1;                                                /* 0x845d67 .. 0x845d74 */
        else {
            k = (int32_t)NR32(NR32(0xae2d14) + NR32(c) * 6u);       /* 0x845d76 */
            use = k > -1;
        }
        uint32_t rec;
        if (use && (rec = (uint32_t)k * 0x6bu + NR32(0xae23d0)) != 0) { /* 0x845d89 .. 0x845da1 */
            L70 = rec;
            L1c = (uint16_t)(NR16(rec + 0x69) * 0x258u);            /* 0x845da3 */
        } else
            L1c = rep_level((int16_t)L30);                          /* 0x845db2 */
        /* 0x845de3: the current club's manager. */
        uint32_t m = NR32(c + 0xcf), mr;
        if (!m || !(mr = NR32(m + 0x69)))
            bx = ftol16((double)(int16_t)L30 * K(0x969040));        /* 0x845ded, 0x845e0c */
        else {
            bx = S16(mr + 0xa);                                     /* 0x845e2a */
            uint32_t tb = NR32(0xb67a44);
            if (tb && job != 5) {                                   /* 0x845e2e .. 0x845e3a */
                uint32_t rr = NR32(tb) + NR32(c) * 0x49u;
                int32_t rv = ftol16((double)S16(rr + 6) * K(0x968f80) + (double)S16(rr + 8) * K(0x968f78));
                bx = (int16_t)manager_blend(rv, bx);                /* 0x845e7d .. 0x845f20 */
            }
        }
        si = (int16_t)L5c;                                          /* 0x845f22 */
        if (!c_0053b900(E - 8u, 0x845f2cu, 0, c)) {                /* 0x845f27 */
            uint32_t fin = c_005a0590(E - 8u, 0x845f43u, NR32(0xae2a38), c); /* 0x845f3e */
            if (fin) {
                int32_t band = (int8_t)c_005986b0(E - 4u, 0x845f52u, fin); /* 0x845f4d */
                switch (band + 2) {                                 /* table 0x846900 */
                case 0: si = ftol16((double)si * K(0x969040)); break; /* 0x845fc3 */
                case 1: si = ftol16((double)si * K(0x9689d8)); break; /* 0x845fb0 */
                case 3:                                             /* 0x845f8a */
                    si = ftol16((double)si * K(0x968928));
                    if (si < 0x128e) si = 0x128e;
                    break;
                case 4:                                             /* 0x845f64 */
                    si = ftol16((double)si * K(0x968940));
                    if (si < 0x1676) si = 0x1676;
                    break;
                default: break;
                }
            }
        }
        double x;
        if (c_0053b900(E - 8u, 0x845fe1u, 0, c) && !c_005409b0(E - 8u, 0x845feeu, 0, c)) /* 0x845fdc .. */
            x = (double)si * K(0x969588);
        else {
            int32_t v = S16(NR32(c) * 9u + NR32(mgr + 0xdc) + 5u);  /* 0x846008 .. 0x84601d */
            x = (double)v * K(0x968e00) + (double)si * K(0x968e48);
        }
        ax = ftol16(x);                                             /* 0x846040 */
        double w = (double)(int16_t)L1c * (double)f60;              /* 0x846045 .. 0x84609e */
        w = w + (double)(int16_t)L30 * (double)f84;
        w = w + (double)(int16_t)bx * (double)f74;
        w = w + (double)(int16_t)L4c * (double)f88;
        w = w + (double)ax;
        w = w / (double)f8c;
        si = ftol16(w);                                             /* 0x8460a5 */
        if (!c_0053b900(E - 8u, 0x8460b2u, 0, c)) {                /* 0x8460ad */
            int32_t b = S8(c + 0x64);
            if (b != 1) {
                int32_t cc = (int32_t)NR8(staff + 0x22);
                cc = cc * cc + 400;
                int32_t lim = si - cc * 5, h = si / 2;              /* 0x8460c5 .. 0x8460e3 */
                si = (int16_t)(h < lim ? h : lim);
                if (b == 3) {                                       /* 0x8460ed */
                    int32_t l2 = si - 0x7d0, h2 = si / 2;
                    si = (int16_t)(h2 < l2 ? h2 : l2);
                }
            }
        }
        si = ftol16((double)(int16_t)si * K(0x968940) - K(0x9688e8)); /* 0x846106 .. 0x84611d */
        uint32_t cn = NR32(c + 0x53);
        if (!cn) {
            t = s;                                                  /* 0x8461d0 */
            goto L_8461d7;
        }
        if (club == c) {
            t = s;                                                  /* 0x84662a */
            goto L_84662e;
        }
        double v = (double)(si + 0x1388);                           /* 0x846140 .. 0x846150 */
        d1c = v * K(0x968d78) * v;                                  /* 0x846159 .. 0x846163 */
        double lf;
        if (NR32(staff + 0x61))                                     /* 0x846179 */
            lf = (double)(int8_t)c_007c6830(E - 0x14u, 0x84617eu, NR32(0xb74350), staff, c, NR8(cn + 0x77), 1);
        else
            lf = K(0x9688b0);
        L24 = lf * K(0x967880);                                     /* 0x846191 .. 0x846199 */
        double r2 = d1c / (K(0x96f938) - lf * K(0x96a648));         /* 0x84619d .. 0x8461a9 */
        double v2 = c0c3(L24, r2) ? r2 : L24;                       /* 0x8461ad .. 0x8461bc */
        v2 = v2 + K(0x968918);
        s = s / v2;                                                 /* 0x8461c6, 0x8461ca */
        t = s;
        goto L_8461d7;
    }
L_845bd8:
    {
        /* The staff without a club: the rating of the staff's nation and ability instead. */
        int32_t a = S8(NR32(staff + 0x1a) + 0x7e);
        if (a < 1 || a > 3) a = 3;
        L46 = (int8_t)(a * a);                                      /* 0x845beb */
        uint32_t r = NR32(staff + 0x69);
        int32_t v = (S16(r + 0xc) + S16(r + 0xa) + S16(r + 8)) / 3; /* 0x845bf1 .. 0x845c10 */
        si = ftol16((double)(int16_t)v * K(0x968940) - K(0x9688e8)); /* 0x845c12 .. 0x845c2e */
        t = s;
    }
L_8461d7:
    if (club == cur) goto L_84662e;                                 /* 0x8461df */
    {
        uint32_t e = NR32(club + 0x57);
        if (!e || NR32(e) == NR32(0x9cf764)) t = t * K(0x967880);   /* 0x8461e7 .. 0x8461f9: st0 only */
        uint32_t r = NR32(staff + 0x69);
        int32_t ab = (S16(r + 0xc) + S16(r + 0xa) + S16(r + 8)) / 3; /* 0x8461ff .. 0x846228 */
        int32_t gap = S16(club + 0x80) - ab;
        int32_t cx = (int16_t)L34;                                  /* 0x84622a */
        L24 = (double)gap * K(0x96a6b8) + K(0x967890);              /* 0x846233 .. 0x846247 */
        double y;
        if (cx > si) {                                              /* 0x846230, jle 0x84627f */
            int32_t d = cx - si;
            y = (double)d * ((double)S8(staff + 0x57) * K(0x96f930) + K(0x969040)); /* 0x84624d .. 0x846278 */
        } else if (job != 5 && job != 0xc)
            y = (double)(cx - si) * K(0x968940);                    /* 0x84628a .. 0x84629a */
        else if (!c0c3(t, K(0x9688b0))) {                           /* 0x8462a2 */
            double z = K(0x9689c0) - t * K(0x967898);               /* 0x8462af .. 0x8462b7 */
            if (c0(z, K(0x967880)))
                z = K(0x967880);                                    /* 0x8462cc */
            else if (!c0c3(z, K(0x967890)))
                z = K(0x967890);                                    /* 0x8462e5 */
            y = z * (double)(cx - si);                              /* 0x8462f9 fimul */
        } else
            y = (double)(cx - si);                                  /* 0x8462ff */
        /* 0x84630f */
        if (!c0c3(y, K(0x9689a0)) && c0(L7c, K(0x967890))) {
            double w = y * K(0x968a98);                             /* 0x84632d */
            if (c0(K(0x9688a8), w)) w = K(0x9688a8);                /* 0x846335 .. 0x846346 */
            double u = w + (K(0x968f50) - w) * L7c;                 /* 0x84634c .. 0x84635d */
            u = u * K(0x96d1d0);
            t = t * u;                                              /* 0x846365 .. 0x846367 */
            if (out && c0(u, K(0x968e48))) orw(out, 0x100000);      /* 0x84636d .. 0x84637a */
        }
        /* 0x846389 */
        if (j13 != 5 && j13 != 0xc && (job == 5 || job == 0xc) && c0(y, K(0x9689a0))) {
            double z;
            if (j13 == 8 || j13 == 0xf || j13 == 6) {
                z = K(0x967890) - t * K(0x968a90);                  /* 0x8463e3 .. 0x8463eb */
                if (c0(z, K(0x968e00))) z = K(0x968e00);
            } else {
                z = K(0x967890) - t * K(0x967880);                  /* 0x8463bc .. 0x8463c4 */
                if (c0(z, K(0x968918))) z = K(0x968918);
            }
            y = y * z;                                              /* 0x8463df, 0x846406 */
        }
        y = y * K(0x96f928) + K(0x967890);                          /* 0x84640d, 0x846413 */
        s = y;                                                      /* 0x846419 fst */
        if (c0(y, K(0x96a350))) s = 0.001;                          /* 0x84642a: 0x3f50624d:0xd2f1a9fc */
        t = t * s;                                                  /* 0x84643a */
        if (out) {                                                  /* 0x84643e */
            int cnt = contract == 0 || NR8(contract + 0x49) == 0;
            if (c0(s, K(0x968e48))) {                               /* 0x846446 .. 0x846455 */
                if (!c0c3((double)f60, K(0x968978)) && L70 && !L78 && !c0c3(t, K(0x968928)) &&
                    (j13 == 5 || j13 == 0xc) && cnt)
                    orw(out, 0x400000);                             /* 0x84649e */
                else
                    orw(out, 0x800000);                             /* 0x8464a7 */
            } else if (!c0c3(s, K(0x968940)) && !c0c3((double)f60, K(0x968978)) && !L70 && L78 &&
                       (job == 5 || job == 0xc) && cnt)
                orw(out, 0x200000);                                 /* 0x8464fb */
        }
        /* 0x846504: the nation ratings of the two clubs. */
        if (cur) {
            if (L46 != L47) {                                       /* 0x846518 */
                int32_t lo = (int16_t)L30 > 0x1f4 ? (int16_t)L30 : 0x1f4; /* 0x846520 .. 0x846534 */
                double z = ((double)L46 * (double)(int16_t)L40) / ((double)lo * (double)L47); /* 0x84653c .. 0x846567 */
                if (!c0c3(K(0x967898), z))
                    z = K(0x967898);                                /* 0x846578 */
                else if (c0(K(0x9688b0), z))
                    z = K(0x9688b0);                                /* 0x846591 */
                uint32_t g1 = NR32(NR32(club + 0x53) + 0x71), g2 = NR32(NR32(cur + 0x53) + 0x71);
                t = t * z;                                          /* 0x84659f .. 0x8465a9 */
                if (g1 != g2 && c0(z, K(0x967890))) {               /* 0x8465ad .. 0x8465b8 */
                    t = t * K(0x968918);
                    if (out) orw(out, 0x2000000);
                }
            } else {
                uint32_t g0 = NR32(NR32(staff + 0x1a) + 0x71), K1 = NR32(0x9cfa10);
                if (g0 && NR32(g0) == K1) {                         /* 0x8465c2 .. 0x8465d9 */
                    uint32_t g1 = NR32(NR32(club + 0x53) + 0x71);
                    if (g1 && NR32(g1) != K1 && g1 != NR32(NR32(cur + 0x53) + 0x71)) { /* 0x8465db .. 0x8465ef */
                        t = t * K(0x968e00);
                        if (out) orw(out, 0x2000000);
                    }
                }
            }
        }
        t = t * L24;                                                /* 0x846605 */
        s = t;
        if (out && c0(L24, K(0x968e48))) orw(out, 0x800000);        /* 0x846611 .. 0x846622 */
    }
L_84662e:
    if (!chk || c0(t, K(0x968f98))) return t;                       /* 0x84662e .. 0x846644 */
    /* 0x84664a: the wage that the club would pay against the most it pays staff for the job. */
    {
        nx_call(f_0085e410, E - 4u, 0x846658u, E + 0x9cu, 0, NULL); /* 0x846653 */
        uint32_t fin = c_005a0590(E - 8u, 0x84666fu, NR32(0xae2a38), club); /* 0x84666a */
        if (!fin) goto L_8467f1;
        const uint32_t a6[6] = {staff, club, 0, 0xffffffffu, a4, 0};
        double wage = nx_call_f(f_00864550, E - 0x1cu, 0x846694u, E + 0x9cu, 6, a6); /* 0x84668f */
        double mm = c0c3(K(0x967880), s) ? s : K(0x967880);         /* 0x846694 .. 0x8466ad */
        double r = K(0x968e38) / mm;                                /* 0x8466b1 .. 0x8466b9 */
        if (c0(r, K(0x9689d8))) r = 0.9;                            /* 0x8466d0: 0x3feccccc:0xcccccccd */
        L24 = r;
        double rw = r * wage;                                       /* 0x8466e0 .. 0x8466e9 */
        const uint32_t a1[1] = {a4};
        int32_t maxw = (int32_t)nx_call(f_00597db0, E - 8u, 0x8466f7u, fin, 1, a1); /* 0x8466f2 */
        double mw = (double)maxw;                                   /* 0x8466fb .. 0x8466ff */
        double sc, w;
        if (!c0c3(rw, mw) && !c0c3(rw, K(0x9689a0))) {              /* 0x846703 .. 0x846721 */
            sc = mw / rw * s;                                       /* 0x846723 .. 0x84672b */
            w = mw;
        } else {
            sc = s;                                                 /* 0x846735 */
            w = rw;
        }
        if (!contract) return sc;                                   /* 0x846741 .. 0x8467d6 */
        double cw = (double)(int32_t)NR32(contract + 0xc);          /* 0x846749 */
        if (c0(cw, K(0x9688b0))) cw = K(0x9688b0);
        double q = w / cw;                                          /* 0x846763 */
        if (!c0c3(K(0x967880), q)) return sc;                       /* 0x846769 .. 0x846776 */
        if (c0(K(0x9688b0), q)) return sc * (K(0x9688b0) / L24);    /* 0x846778 .. 0x846793 */
        if (c0(q, K(0x967890))) return sc;                          /* 0x8467ac .. 0x8467b7 */
        return sc * (q / L24);                                      /* 0x8467b9 .. 0x8467bd */
    }
L_8467f1:
    return K(0x9689a0);                                             /* 0x8467ef, 0x8467f1 */
}
