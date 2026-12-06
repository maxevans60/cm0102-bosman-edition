/* Native value_player_for_club and its leaves (native.h; slice N-value of
 * docs/research/2026-12-06-native-shortlist-plan.md).
 *
 * Shortlist_Manager::value_player_for_club 0x840d80, thiscall (club, player, slot, out, min, flag), ret 0x18.
 *   inflation.c wraps it (column 5 = 1): its wrapper reaches n_00840d80 through NATIVE_OR.
 *   Reads: the slot (+1 word position, +7, +0xb, +0xf, +0x24), the club (+0x53, +0x57, +0x80, +0xcf, +0x1b3..+0x1cb),
 *     the club's manager (+0x69), the coaches at club + 0x1b3 (+0x69), the player (+0, +0x18, +0x39, +0x61), the
 *     player record (+5, +0xb, +0xd, +0x2d), the contract byte [0xae2d0c] + id * 0x4f + 0xb, this + 0xdc (word
 *     at + id * 9 + 5), the nation of the club ([club + 0x53] + 0) against [0x9cf434] and [0x9cf300],
 *     [0xae2368], [0xae23c0], [0xb74448].
 *   Writes: [manager + 0x69] (a random non-player record, 0x840dc5..0x840dea), [out].
 *   Random: one utils_random([0xae2368]) when the club's manager has no non-player record.
 * match_man_judge_player_ability 0x6e86d0, cdecl (judge, player, club, kind, reputation), returns a short.
 *   Reads: [0xdd7120], the player (+0, +0x18, +0x61), the record (+5, +7, +0xf), the judge (+0, +0x69), the judge's
 *     non-player record (+0x17, +0x18), the club (+0xcf).
 *   Writes its own argument slots, as the original: the byte at sp + 20 always, the word at sp + 8 (a float32) when
 *   it gets past 0x6e87c7, the word at sp + 4 when it rates the judge.
 * non_player_attribute_rating 0x544410, cdecl (non-player, attribute byte), returns a byte through _ftol.
 *   Reads: the non-player + 4 (word). Writes its two argument slots (0x54441d, 0x544421).
 * staff_is_transfer_listed_or_requested 0x544520 and staff_is_loan_listed 0x544590, cdecl (staff, club or 0).
 *   Reads: [0xae1050], [0xae23b4], the contract (+4, +0x4e). Writes [0xae1080] (the contract) when club is 0.
 * SCOUT_MANAGER::is_player_shortlisted 0x7f7490, thiscall (player, manager or 0), ret 8.
 *   Reads: this + 0xc + 4 * index, [0xae2364] (byte), the manager (+0, byte), [0xb77c7a], [0xb74c26 + i * 0x300],
 *     the shortlist entry + 0xa. Writes the byte at its own frame (entry esp - 0x204), as the original (see below).
 *
 * Leftover stack bytes (track S3, docs/research/2026-12-06-speed-cache.md on claude/speed-cache): the tree of
 * 0x840d80 reads stack bytes below its entry esp that it did not write. 0x7f7490 is the reader of entry esp
 * - 601..603 and - 605..607 (the two cases of the 8-byte alignment at 0x840d83): 0x7f759c reads the dword at its
 * frame + 0xc whose low byte 0x7f7598 / 0x7f75b8 wrote, and pushes it as the first argument of 0x7f6cd0, which reads
 * only the low byte (0x7f6cd0: mov dl, byte ptr [esp + 4]). n_007f7490 writes the byte and reads the dword back from
 * g_mem, so it passes the same bytes; they change no decision either way. The others: see the slice doc. */
#include "native.h"

/* The x87 rounds after each operation: no fused multiply-add (clang contracts a * b + c by default on arm64). */
#pragma STDC FP_CONTRACT OFF

void f_00945ff0(void);   /* _CIpow: st1 ^ st0 */
void f_007f6cd0(void);
void f_00804540(void);
void f_007af600(void);

NATIVE_IMPL(00840d80);
NATIVE_IMPL(006e86d0);
NATIVE_IMPL(00544410);
NATIVE_IMPL(00544520);
NATIVE_IMPL(00544590);
NATIVE_IMPL(007f7490);

/* The double constants of the original (.rdata), bit for bit. */
#define K_967878 0x1.999999999999ap-6  /* 0.025 */
#define K_967880 0x1.999999999999ap-4  /* 0.1 */
#define K_967888 0x1.999999999999ap-5  /* 0.05 */
#define K_967890 0x1.0000000000000p+0  /* 1.0 */
#define K_967898 0x1.47ae147ae147bp-7  /* 0.01 */
#define K_968870 0x1.e848000000000p+18 /* 500000.0 */
#define K_968878 0x1.f400000000000p+8  /* 500.0 */
#define K_968880 0x1.86a0000000000p+15 /* 50000.0 */
#define K_9688b0 0x1.4000000000000p+3  /* 10.0 */
#define K_9688c8 0x1.312d000000000p+22 /* 5000000.0 */
#define K_9688d8 0x1.e848000000000p+19 /* 1000000.0 */
#define K_968918 0x1.999999999999ap-3  /* 0.2 */
#define K_968940 0x1.8000000000000p+0  /* 1.5 */
#define K_968950 0x1.0000000000000p+1  /* 2.0 */
#define K_968968 0x1.0000000000000p-1  /* 0.5 */
#define K_968978 0x1.3333333333333p+0  /* 1.2 */
#define K_9689a0 0x0.0p+0              /* 0.0 */
#define K_9689b0 0x1.999999999999ap-1  /* 0.8 */
#define K_9689b8 0x1.0cccccccccccdp+0  /* 1.05 */
#define K_9689d8 0x1.ccccccccccccdp-1  /* 0.9 */
#define K_9689e0 0x1.0000000000000p-2  /* 0.25 */
#define K_968a80 0x1.5555555555555p-2  /* 1/3 */
#define K_968e18 0x1.4000000000000p+1  /* 2.5 */
#define K_968e40 0x1.6666666666666p-1  /* 0.7 */
#define K_968e48 0x1.3333333333333p-1  /* 0.6 */
#define K_968e80 0x1.3333333333333p-2  /* 0.3 */
#define K_968e88 0x1.65e9f80f29212p-23 /* 1/6000000 */
#define K_968e90 0x1.6e36000000000p+22 /* 6000000.0 */
#define K_968ea8 0x1.4000000000000p+4  /* 20.0 */
#define K_968eb8 0x1.5798ee2308c3ap-27 /* 1e-08 */
#define K_968f20 0x1.3333333333333p-3  /* 0.15 */
#define K_968f40 0x1.5d867c3ece2a5p-13 /* 1/6000 */
#define K_968f48 0x1.b800000000000p+7  /* 220.0 */
#define K_969040 0x1.8000000000000p-1  /* 0.75 */
#define K_9690b8 0x1.d4c0000000000p+12 /* 7500.0 */
#define K_96a630 0x1.c9c3800000000p+23 /* 15000000.0 */
#define K_96a650 0x1.312d000000000p+21 /* 2500000.0 */
#define K_96a670 0x1.5555555555555p-1  /* 2/3 */
#define K_96a680 0x1.0624dd2f1a9fcp-12 /* 0.00025 */
#define K_96d238 0x1.a36e2eb1c432dp-15 /* 5e-05 */
#define K_96d240 0x1.a36e2eb1c432dp-16 /* 2.5e-05 */
#define K_96d438 0x1.1111111111111p-4  /* 1/15 */
#define K_96d568 0x1.7d78400000000p+26 /* 100000000.0 */
#define K_96d718 0x1.d1745d1745d17p-1  /* 10/11 */
#define K_96d850 0x1.e848000000000p+22 /* 8000000.0 */
#define K_96f8c0 0x1.5000000000000p+1  /* 2.625 */
#define K_96f8c8 0x1.2200000000000p+7  /* 145.0 */
#define K_96f8d0 0x1.6e36000000000p+20 /* 1500000.0 */
#define K_96f8d8 0x1.12a8800000000p+22 /* 4500000.0 */
#define K_96f8e0 0x1.6e36000000000p+23 /* 12000000.0 */
#define K_96f8e8 0x1.6e36000000000p+19 /* 750000.0 */
#define K_96f8f0 0x1.5752a00000000p+25 /* 45000000.0 */
#define K_96f8f8 0x1.92d5000000000p+20 /* 1650000.0 */
#define K_96f900 0x1.a0aae147ae148p+10 /* 1666.67 */
#define K_96f908 0x1.312d000000000p+23 /* 10000000.0 */
#define K_96f910 0x1.47ae147ae147cp-7  /* 0.010000000000000002 */
#define K_96f918 0x1.47ae147ae147bp-2  /* 0.32 */

#define S8(v) ((int32_t)(int8_t)(uint8_t)(v))
#define S16(v) ((int32_t)(int16_t)(uint16_t)(v))

/* edx of "mov eax, magic; imul x; sar edx, s; add edx, edx >> 31": x / d truncated. */
static inline int32_t magic_div(int32_t x, int32_t magic, int s)
{
    int32_t hi = (int32_t)(((int64_t)x * (int64_t)magic) >> 32);
    hi >>= s;
    return hi + (int32_t)((uint32_t)hi >> 31);
}

/* The stack words of the original (the game reads stack bytes that earlier calls left, open item 85). */
/* A call at esp sp: the return address at sp and the k argument words above it. A native callee does not write them. */
static inline void put_call(uint32_t sp, uint32_t ra, int k, const uint32_t *a)
{
    NW32(sp, ra);
    for (int i = 0; i < k; i++) NW32(sp + 4u + 4u * (uint32_t)i, a[i]);
}
#define CALL_AT(sp, ra, ...) do { const uint32_t a_[] = {__VA_ARGS__}; put_call((sp), (ra), (int)(sizeof a_ / 4), a_); } while (0)
/* The frame of _ftol 0x945640 entered at esp e (its return address at e): push ebp, fnstcw [ebp - 2], the control
 * word with truncation at [ebp - 4], fistp qword [ebp - 0xc]. ebp: the caller's ebp. */
static inline uint32_t ftol_frame(uint32_t e, uint32_t ebp, double v)
{
    int64_t r = n_ftol64(v);
    NW32(e - 4u, ebp);
    NW16(e - 6u, fpu.cw);
    NW16(e - 8u, (uint16_t)(fpu.cw | 0x0c00u));
    wr64(g_mem, e - 0x10u, (uint64_t)r);
    return (uint32_t)(uint64_t)r;
}
/* A call of _ftol at esp b (before the call): the return address at b - 4 and the frame below. */
static inline uint32_t ftol_call(uint32_t b, uint32_t ra, uint32_t ebp, double v)
{
    NW32(b - 4u, ra);
    return ftol_frame(b - 4u, ebp, v);
}
typedef struct { uint32_t ebx, esi, edi, ebp; } Kept;
static inline Kept kept_now(void) { Kept k = {cpu.ebx, cpu.esi, cpu.edi, cpu.ebp}; return k; }
static inline void kept_set(uint32_t b, uint32_t s_, uint32_t d, uint32_t p)
{
    cpu.ebx = b;
    cpu.esi = s_;
    cpu.edi = d;
    cpu.ebp = p;
}
static inline void kept_back(Kept k) { kept_set(k.ebx, k.esi, k.edi, k.ebp); }

/* ---- 0x544410 non_player_attribute_rating ---- */
uint32_t n_00544410(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    (void)ra;
    (void)ecx;
    int32_t c = S16(NR16(a1 + 4u)), d = S8(a2);          /* 0x544414, 0x544419 */
    NW32(sp + 4u, (uint32_t)c);                           /* 0x54441d */
    NW32(sp + 8u, (uint32_t)d);                           /* 0x544421 */
    double v = (double)c + ((double)d + (double)d);       /* 0x544425..0x54442f */
    v = v * K_967888 + K_9688b0;                          /* 0x544431, 0x544437 */
    double w = v * v * K_967880;                          /* 0x54443d..0x544441 */
    v = (w + v) * K_968a80 + K_968968;                    /* 0x544447..0x544451 */
    if (v > K_967890) {                                   /* 0x544457..0x544462 */
        if (!(v < K_968ea8)) v = K_968ea8;                /* 0x544464..0x54448c */
    } else
        v = K_967890;                                     /* 0x544473..0x544482, NaN too */
    return ftol_frame(sp, cpu.ebp, v);                    /* 0x544492: jmp _ftol, at the entry esp */
}

/* ---- 0x544520 / 0x544590: the contract flags 9 (listed or requested) and 2 (loan listed) ---- */
static uint32_t contract_flag2(uint32_t sp, uint32_t staff, uint32_t club, uint8_t mask, uint32_t base)
{
    NW32(sp - 4u, cpu.esi);                                                  /* push esi */
    if (!staff) return 0;                                                    /* +0x05 */
    cpu.esi = staff;                                                         /* +0x01 */
    if (!club) {                                                             /* +0x0d */
        CALL_AT(sp - 12u, base + 0x1du, staff);
        uint32_t k = c_004cf5a0(sp - 12u, base + 0x1du, NR32(0xae1050u), staff);   /* push esi, push esi, call */
        NW32(0xae1080u, k);                                                  /* +0x1f */
        if (!k) return 0;
        club = NR32(0xae23b4u) + NR32(k + 4u) * 0x245u;                      /* +0x26..+0x39 */
        if (!club) return 0;
    }
    CALL_AT(sp - 16u, base + 0x4du, staff, club);
    uint32_t c = c_004cf5f0(sp - 16u, base + 0x4du, NR32(0xae1050u), staff, club);  /* push esi, eax, esi, call */
    return c && (NR8(c + 0x4eu) & mask) ? 1u : 0u;                           /* +0x4d..+0x5e */
}

static uint32_t contract_flag(uint32_t sp, uint32_t staff, uint32_t club, uint8_t mask, uint32_t base)
{
    uint32_t esi = cpu.esi, r = contract_flag2(sp, staff, club, mask, base);
    cpu.esi = esi;                                                           /* pop esi */
    return r;
}

uint32_t n_00544520(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    (void)ra;
    (void)ecx;
    return contract_flag(sp, a1, a2, 9, 0x544520u);
}

uint32_t n_00544590(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    (void)ra;
    (void)ecx;
    return contract_flag(sp, a1, a2, 2, 0x544590u);
}

/* ---- 0x7f7490 SCOUT_MANAGER::is_player_shortlisted ---- */
uint32_t n_007f7490(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{
    (void)ra;
    uint32_t B = sp - 0x210u;                     /* esp after sub esp, 0x204 and push ebx, esi, edi */
    uint32_t player = a1, self = ecx, mgr = a2;
    Kept k0 = kept_now();
    NW32(sp - 0x208u, k0.ebx);
    NW32(sp - 0x20cu, k0.esi);
    NW32(sp - 0x210u, k0.edi);
    uint32_t r = 0;
    if (!player) native_fatal(0x7f74a3u, "is_player_shortlisted: no player (error box path)");
    if (!mgr) {                                                   /* 0x7f7512..0x7f7532 */
        int32_t h = S16(NR16(0xb77c7au));
        mgr = NR32((uint32_t)(h * 0x300) + 0xb74c26u);
        if (!mgr) native_fatal(0x7f7534u, "is_player_shortlisted: no manager (error box path)");
    }
    int8_t i = (int8_t)(uint8_t)(NR8(mgr) - NR8(0xae2364u) + 0x10u);   /* 0x7f7567..0x7f7571 */
    uint32_t ebx = (k0.ebx & 0xffffff00u) | NR8(0xae2364u);       /* 0x7f7569 mov bl */
    if (i < 0 || i > 0xf) goto done;                              /* 0x7f7573, 0x7f7577 */
    uint32_t list = NR32(self + (uint32_t)(int32_t)i * 4u + 0xcu);   /* 0x7f757c */
    if (list) {                                                   /* 0x7f7584: push edx, call, ecx = list */
        const uint32_t args[] = {player};
        kept_set(ebx, mgr, self, k0.ebp);
        r = nx_call(f_00804540, B - 8u, 0x7f758au, list, 1, args);
        goto done;
    }
    for (uint8_t bl = 0; (int8_t)bl < 10; bl++) {                 /* 0x7f7596..0x7f75bc */
        /* 0x7f7598 / 0x7f75b8 write the low byte; 0x7f759c reads the dword, whose upper bytes are leftovers that
         * 0x7f6cd0 does not read. Kept as the original has them. */
        NW8(B + 0xcu, bl);
        const uint32_t args[] = {NR32(B + 0xcu), mgr};
        kept_set((ebx & 0xffffff00u) | bl, mgr, self, k0.ebp);
        uint32_t e = nx_call(f_007f6cd0, B - 12u, 0x7f75a9u, self, 2, args);
        if (e && NR8(e + 0xau) == 1) {                            /* 0x7f75a9..0x7f75b1 */
            const uint32_t a[] = {player};                        /* 0x7f75cc: [esp + 0x214] */
            kept_set((ebx & 0xffffff00u) | bl, mgr, self, k0.ebp);
            r = nx_call(f_007af600, B - 8u, 0x7f75dbu, e, 1, a);
            goto done;
        }
    }
done:
    kept_back(k0);
    return r;
}

/* ---- 0x6e86d0 match_man_judge_player_ability ---- */
static uint32_t judge_ability(uint32_t sp, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4,
                              uint32_t a5, Kept k0)
{
    const uint32_t E = sp, B = sp - 20u;          /* push ecx, ebx, ebp, esi, edi */
    NW32(E - 4u, ecx);
    NW32(E - 8u, k0.ebx);
    NW32(E - 12u, k0.ebp);
    NW32(E - 16u, k0.esi);
    NW32(E - 20u, k0.edi);
    NW32(E - 4u, 0);                                                  /* 0x6e86e3 */
    const uint32_t ebx1 = (k0.ebx & 0xffffff00u) | 1u;                /* 0x6e86ee mov bl, 1 */
    uint32_t judge = a1, player = a2, club = a3;
    uint8_t kind = (uint8_t)a4;
    int32_t esi = (int32_t)(NR32(player) + NR32(0xdd7120u));          /* 0x6e86d1, 0x6e86eb..0x6e86f0 */
    uint32_t np = 0;                                                  /* [esp + 0x10] = 0, 0x6e86e3 */
    uint8_t bl = 1;                                                   /* 0x6e86ee */
    int32_t edi;
    if (S16(a5) > -1)                                                 /* 0x6e86f2: cmp ax, 0xffff; jle */
        edi = magic_div(S16(a5), 0x51eb851f, 4);                      /* 0x6e86f8..0x6e870a */
    else {
        uint32_t v = judge ? judge : NR32(club + 0xcfu);              /* 0x6e870e..0x6e871c */
        CALL_AT(B - 16u, 0x6e8729u, player, v, 0);
        kept_set(ebx1, (uint32_t)esi, k0.edi, player);
        uint32_t r = c_005407e0(B - 16u, 0x6e8729u, ecx, player, v, 0);   /* push 0, eax, ebp; call */
        edi = magic_div(S16(r), 0x51eb851f, 4);                       /* 0x6e8729..0x6e873e */
    }
    if (kind == 2)                                                    /* 0x6e8742..0x6e874b */
        NW8(E + 20u, 0);
    else {
        uint32_t pi = NR32(player + 0x61u);                           /* 0x6e8752..0x6e8766 */
        uint8_t al = (uint8_t)NR8(player + 0x18u);
        al = (uint8_t)(al - (NR8(pi + 0xfu) == 0x14 ? 0x1au : 0x17u));
        NW8(E + 20u, al);
    }
    if (judge) {                                                      /* 0x6e876a..0x6e8770 */
        np = NR32(judge + 0x69u);                                     /* 0x6e8772..0x6e8779 */
        esi += (int32_t)NR32(judge);
        NW32(E - 4u, np);                                             /* 0x6e8779 */
        if (np && kind == 2 && (int16_t)edi > 0x32) {                 /* 0x6e877d..0x6e8788 */
            uint32_t a2_ = (np & 0xffffff00u) | NR8(np + 0x17u);
            CALL_AT(B - 12u, 0x6e8796u, np, a2_);
            kept_set(ebx1, (uint32_t)esi, (uint32_t)edi, player);
            uint32_t r = c_00544410(B - 12u, 0x6e8796u, 0, np, a2_);
            int32_t c = (int32_t)(int16_t)edi + (S8(r) - 10) * 10;    /* 0x6e8796..0x6e87aa */
            if (c > esi % 200) {                                      /* 0x6e87ad..0x6e87b4 */
                uint32_t pi = NR32(player + 0x61u);                   /* 0x6e87b6..0x6e87c1 */
                return (pi & 0xffff0000u) | NR16(pi + 5u);
            }
        }
    }
    /* 0x6e87cb */
    int32_t rem = esi % 101;
    NW32(E + 8u, (uint32_t)rem);                                      /* 0x6e87db */
    NWF32(E + 8u, (double)rem * K_967898);                            /* 0x6e87df..0x6e87e9 */
    double f = NRF32(E + 8u);
    if (np) {                                                         /* 0x6e87ed */
        int32_t m10 = esi % 10;                                       /* 0x6e87ef..0x6e87f7 */
        double st;
        if (!m10)
            st = f * NRF32(0x96afb0u);                                /* 0x6e87fd..0x6e8801 */
        else {
            uint32_t at = kind == 2 ? NR8(np + 0x17u) : NR8(np + 0x18u);   /* 0x6e8809..0x6e882d */
            uint32_t a2_ = ((uint32_t)m10 & 0xffffff00u) | at, ra_ = kind == 2 ? 0x6e881au : 0x6e8834u;
            CALL_AT(B - 12u, ra_, np, a2_);
            kept_set(10u, (uint32_t)esi, (uint32_t)edi, player);       /* 0x6e87f1 mov ebx, 0xa */
            uint32_t r = c_00544410(B - 12u, ra_, 0, np, a2_);
            int32_t rr = S8(r);
            NW32(E + 4u, (uint32_t)rr);                               /* 0x6e881d / 0x6e8837 */
            st = (double)rr * f;                                      /* 0x6e8824..0x6e8842 */
        }
        bl = (uint8_t)ftol_call(B, 0x6e8851u, player, st + K_968968);  /* 0x6e8846..0x6e8851, ebp = player */
        if ((int8_t)bl > 0x14) bl = 0x14;                             /* 0x6e8853..0x6e8858 */
    }
    uint32_t pi = NR32(player + 0x61u);
    int32_t c = S8(bl), d = (21 - c) * 2;                             /* 0x6e8861..0x6e8870, 0x6e88a4..0x6e88b2 */
    int32_t r = esi % d;
    int16_t si = (int16_t)(uint16_t)((uint32_t)r + (uint32_t)(uint16_t)(int16_t)c - 0x15u);   /* lea esi */
    int32_t w = S8((uint8_t)((c - (c >> 31)) >> 1) + 10u);           /* cdq; sub; sar 1; add al, 0xa */
    int32_t word;
    int16_t di = (int16_t)edi;
    if (kind == 2)
        word = S16(NR16(pi + 5u));                                    /* 0x6e8882 */
    else {
        int8_t al = (int8_t)NR8(E + 20u);                             /* 0x6e8891..0x6e88a2 */
        if (al > 0) di = (int16_t)(uint16_t)((uint32_t)(uint16_t)di - (uint32_t)((int32_t)al * (int32_t)al));
        word = S16(NR16(pi + 7u));                                    /* 0x6e88c5 */
    }
    int32_t x = (int32_t)((uint32_t)(word + si) * (uint32_t)w + (uint32_t)(20 - w) * (uint32_t)(int32_t)di);
    int64_t p = (int64_t)x * 0x66666667;                              /* 0x6e88e9..0x6e88fd */
    int32_t q = (int32_t)(p >> 32) >> 3;
    q += (int32_t)((uint32_t)q >> 31);
    return ((uint32_t)p & 0xffff0000u) | ((uint32_t)q & 0xffffu);
}

uint32_t n_006e86d0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4,
                    uint32_t a5)
{
    (void)ra;
    Kept k0 = kept_now();
    uint32_t r = judge_ability(sp, ecx, a1, a2, a3, a4, a5, k0);
    kept_back(k0);
    return r;
}

/* ---- 0x840d80 Shortlist_Manager::value_player_for_club ---- */
static inline double u2d(uint64_t b)
{
    double d;
    memcpy(&d, &b, 8);
    return d;
}

/* pow through the recompiled _CIpow 0x945ff0 (st1 ^ st0), with the x87 stack as the original has it. */
static double ci_pow(uint32_t sp, uint32_t ra, uint32_t ecx, double x, double y)
{
    fpush(x);
    fpush(y);
    return nx_call_f(f_00945ff0, sp, ra, ecx, 0, NULL);
}

/* The original's ebx, esi and edi at a call (ebp is its frame, entry esp - 4). A recompiled callee pushes them, so the
 * stack bytes that callees leave below the frame are the original's (the check's leftover range went from esp - 632 to
 * esp - 102). n_00840d80 gives the caller's registers back. */
#define L32(o, v) NW32(A + (o), (uint32_t)(v))
#define L8(o, v) NW8(A + (o), (uint8_t)(v))
#define LD(o, v) NWF64(A + (o), (v))
#define L64(o, v) (NW32(A + (o), (uint32_t)(v)), NW32(A + (o) + 4u, 0))
#define FT(ra_, v) ftol_call(A, (ra_), sp - 4u, (v))
#define REGS(b, s_, d) (cpu.ebx = (uint32_t)(b), cpu.esi = (uint32_t)(s_), cpu.edi = (uint32_t)(d), cpu.ebp = sp - 4u)

static uint32_t value_player(uint32_t sp, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5,
                             uint32_t a6)
{
    const uint32_t A = ((sp - 4u) & ~7u) - 0x48u;   /* push ebp; and esp, -8; sub esp, 0x3c; push ebx, esi, edi */
    const uint32_t self = ecx, club = a1, player = a2, slot = a3, out = a4;
    const int32_t minv = (int32_t)a5;
    /* The frame words, in the original's order (the game reads stack bytes that calls leave, open item 85). */
    NW32(sp - 4u, cpu.ebp);
    NW32(A + 8u, cpu.ebx);
    NW32(A + 4u, cpu.esi);
    NW32(A, cpu.edi);
    int32_t lim = (int32_t)NR32(slot + 7u);                            /* 0x840d91, [esp + 0x3c] */
    L32(0x28, self);                                                   /* 0x840d9e */
    L32(0x18, NR32(club + 0xcfu));                                     /* 0x840da2 */
    L32(0x3c, (uint32_t)lim);
    if (lim <= 1) lim = 1;                                             /* 0x840d9b..0x840dac */
    L32(0x3c, (uint32_t)lim);
    uint32_t scout = NR32(club + 0xcfu);                               /* 0x840d95, [esp + 0x18] */
    int8_t bF = 4;                                                     /* [esp + 0xf], 0x840db6 */
    L8(0xf, 4);
    int flag20 = 0;                                                    /* [esp + 0x20], 0x840dbb */
    L32(0x20, 0);
    if (scout && !NR32(scout + 0x69u)) {                               /* 0x840db4..0x840dca */
        REGS(slot, club, scout);
        CALL_AT(A - 8u, 0x840dd7u, NR32(0xae2368u));
        uint32_t r = c_0090cfc0(A - 8u, 0x840dd7u, self, NR32(0xae2368u));
        NW32(scout + 0x69u, NR32(0xae23c0u) + r * 0x44u);             /* 0x840dd7..0x840dea */
    }
    /* 0x840ded: the flags of the selection score, [esp + 0x10] */
    uint32_t flags;
    uint8_t al = NR8(slot + 0x24u) & 0x1eu;
    if (al == 4 || al == 6) {                                          /* 0x840e60 */
        flags = 0x5882u;
        L32(0x10, flags);
        REGS(flags, club, player);
        if (NR32(slot + 0xfu) == NR32(player) && NR32(player + 0x39u) == club) {
            CALL_AT(A - 24u, 0x840e88u, club, 1, 1, 0, 0);
            if (c_00600a50(A - 24u, 0x840e88u, 0, club, 1, 1, 0, 0)) {
                flags = 0x815882u;                                     /* 0x840e8f */
                L32(0x10, flags);
            }
        }
        REGS(flags, club, player);
        CALL_AT(A - 12u, 0x840ea5u, player, NR32(club + 0xcfu));
        uint32_t s = (uint32_t)S8(c_005408c0(A - 12u, 0x840ea5u, 0, player, NR32(club + 0xcfu)));
        static const uint32_t add[5] = {0x40, 0x50, 0x10, 0x30, 0x20};   /* 0x841fd4 */
        if (s <= 4) flags |= add[s];
    } else if (al == 8) {                                              /* 0x840e01 */
        flags = 0x5982u;
        L32(0x10, flags);
        REGS(flags, club, player);
        CALL_AT(A - 12u, 0x840e17u, player, NR32(club + 0xcfu));
        uint32_t s = (uint32_t)S8(c_005408c0(A - 12u, 0x840e17u, 0, player, NR32(club + 0xcfu)));
        static const uint32_t set[5] = {0x59c2, 0x59d2, 0x5992, 0x59b2, 0x59a2};   /* 0x841fc0 */
        if (s <= 4) flags = set[s];
    } else
        flags = 0x5902u;                                               /* 0x840e59 */
    L32(0x10, flags);                                                  /* 0x840ece */
    /* 0x840ed2 */
    REGS(flags, club, player);
    if (NR8(slot + 0x24u) & 1) {
        CALL_AT(A - 12u, 0x840ee3u, player, 0);
        bF = c_00544590(A - 12u, 0x840ee3u, 0, player, 0) ? 16 : 6;    /* 0x840ee6..0x840eee */
        L8(0xf, (uint8_t)bF);
    }
    CALL_AT(A - 24u, 0x840f00u, club, 1, 1, 0, 0);
    if (c_00600a50(A - 24u, 0x840f00u, 0, club, 1, 1, 0, 0)) {         /* a human club, 0x840f0b */
        CALL_AT(A - 8u, 0x840f11u, club);
        uint32_t m = c_0053ca90(A - 8u, 0x840f11u, 0, club);
        CALL_AT(A - 12u, 0x840f21u, player, m);
        if (c_007f7490(A - 12u, 0x840f21u, NR32(0xb74448u), player, m)) {   /* 0x840f25: shortlisted */
            CALL_AT(A - 8u, 0x840f2bu, club);
            uint32_t sm = c_00600e90(A - 8u, 0x840f2bu, 0, club);
            uint32_t pos = (cpu.ecx & 0xffff0000u) | NR16(slot + 1u);   /* mov cx: the upper half is ecx after the
                                                                         * call; 0x6e6340 reads the low word only */
            CALL_AT(A - 32u, 0x840f3eu, player, pos, flags, club, 0xffffffffu, sm);
            int32_t score = (int32_t)c_006e6340(A - 32u, 0x840f3eu, 0, player, pos, flags, club, 0xffffffffu, sm);
            L32(0x18, (uint32_t)score);                                /* 0x840f41 */
            NW32(out, (uint32_t)score);                                /* 0x840f48 */
            L32(0x30, (uint32_t)score + 15000u);
            double st = (double)(int32_t)((uint32_t)score + 15000u);   /* 0x840f4a..0x840f53 */
            double q = (double)score * K_968940;                       /* 0x840f57..0x840f61 */
            LD(0x40, q);
            if (!(st > q)) st = q;                                     /* 0x840f65..0x840f76 */
            NW32(out, FT(0x8411ccu, st));                              /* 0x8411c7..0x8411cc */
        } else {                                                       /* 0x840f7f */
            double x = (double)minv;
            NW32(A - 4u, club);                                        /* push esi */
            LD(0x40, x);                                               /* 0x840f83 */
            NW32(A - 8u, 0x840f8cu);
            uint32_t sm = c_00600e90(A - 8u, 0x840f8cu, 0, club);
            L32(0x30, (uint32_t)(int32_t)bF);                          /* 0x840f9f */
            NW32(A - 8u, sm);                                          /* 0x840fa3 push eax */
            double v = x * K_96d240 * x / (double)bF;                  /* 0x840f8c..0x840fa8 */
            uint32_t t = ftol_call(A - 8u, 0x840fafu, sp - 4u, v);
            uint32_t pos = (cpu.ecx & 0xffff0000u) | NR16(slot + 1u);   /* 0x840fb5, as above */
            CALL_AT(A - 32u, 0x840fc0u, player, pos, flags, club, t, sm);
            NW32(out, c_006e6340(A - 32u, 0x840fc0u, 0, player, pos, flags, club, t, sm));   /* 0x8411cc */
        }
    } else {
        /* 0x840fcb: the scout who rates the player best */
        int8_t bE = 0;                                                 /* [esp + 0xe] */
        uint8_t bl_reg = (uint8_t)flags;                               /* bl: the loops put the ratings in it */
        if (flags & 0x100u) {
            L8(0xe, 0);                                                /* 0x840fd8 */
            if (scout) {
                uint32_t np = NR32(scout + 0x69u);
                if (np) {                                              /* 0x840fe1..0x84101b */
                    REGS(flags, club, player);
                    CALL_AT(A - 12u, 0x840ff0u, np, 6);
                    bE = (int8_t)c_00544410(A - 12u, 0x840ff0u, 0, np, 6);
                    L8(0xe, (uint8_t)bE);                              /* 0x840ff4 */
                    CALL_AT(A - 20u, 0x840fffu, player, scout);
                    int32_t s = S8(c_005408c0(A - 20u, 0x840fffu, 0, player, scout));
                    if (s == 3) bE = (int8_t)(bE - 5);
                    else if (s == 4) bE = (int8_t)(bE - 10);
                    L8(0xe, (uint8_t)bE);                              /* 0x84101b */
                }
            }
            L32(0x30, 7);                                              /* 0x841022 */
            for (uint32_t p = club + 0x1b3u, n = 7; n; n--, p += 4, L32(0x30, n - 1)) {   /* 0x84101f..0x84109e */
                uint32_t s = NR32(p), np;
                if (!s || !(np = NR32(s + 0x69u))) continue;
                REGS((flags & 0xffffff00u) | bl_reg, p, player);
                CALL_AT(A - 12u, 0x841045u, np, 6);
                int8_t b = (int8_t)c_00544410(A - 12u, 0x841045u, 0, np, 6);
                bl_reg = (uint8_t)b;
                REGS((flags & 0xffffff00u) | bl_reg, p, player);
                CALL_AT(A - 20u, 0x841050u, player, NR32(p));
                int32_t sc = S8(c_005408c0(A - 20u, 0x841050u, 0, player, NR32(p)));
                if (sc == 3) {
                    if ((int16_t)NR16(club + 0x80u) < 0xdac) continue;
                    b = (int8_t)(b - 5);
                } else if (sc == 4) {
                    if ((int16_t)NR16(club + 0x80u) < 0xdac) continue;
                    b = (int8_t)(b - 10);
                }
                bl_reg = (uint8_t)b;
                if (b > bE) {                                          /* 0x841082..0x84108e */
                    bE = b;
                    scout = NR32(p);
                    L8(0xe, (uint8_t)bE);
                    L32(0x18, scout);
                }
            }
        } else if (flags & 0x80u) {                                    /* 0x8410a5 */
            L8(0xe, 0);                                                /* 0x8410b2 */
            if (scout) {
                REGS(flags, scout, player);
                CALL_AT(A - 12u, 0x8410c8u, NR32(scout + 0x69u), 5);
                int8_t b = (int8_t)(c_00544410(A - 12u, 0x8410c8u, 0, NR32(scout + 0x69u), 5) + 5);
                bE = b;
                REGS((flags & 0xffffff00u) | (uint8_t)b, scout, player);
                CALL_AT(A - 20u, 0x8410d8u, player, scout);
                L8(0xe, (uint8_t)b);                                   /* 0x8410cf */
                int32_t s = S8(c_005408c0(A - 20u, 0x8410d8u, 0, player, scout));
                if (s == 3) bE = (int8_t)(b - 5);
                else if (s == 4) bE = (int8_t)(b - 10);
                L8(0xe, (uint8_t)bE);                                  /* 0x8410ee */
                bl_reg = (uint8_t)bE;
            }
            L32(0x30, 7);                                              /* 0x8410f5 */
            for (uint32_t p = club + 0x1b3u, n = 7; n; n--, p += 4, L32(0x30, n - 1)) {   /* 0x8410f2..0x841155 */
                uint32_t s = NR32(p), np;
                if (!s || !(np = NR32(s + 0x69u))) continue;
                REGS((flags & 0xffffff00u) | bl_reg, p, player);
                CALL_AT(A - 12u, 0x841118u, np, 5);
                int8_t b = (int8_t)c_00544410(A - 12u, 0x841118u, 0, np, 5);
                REGS((flags & 0xffffff00u) | (uint8_t)b, p, player);
                CALL_AT(A - 20u, 0x841123u, player, NR32(p));
                int32_t sc = S8(c_005408c0(A - 20u, 0x841123u, 0, player, NR32(p)));
                if (sc == 3) b = (int8_t)(b - 5);
                else if (sc == 4) b = (int8_t)(b - 10);
                bl_reg = (uint8_t)b;
                if (b > bE) {
                    bE = b;
                    scout = NR32(p);
                    L8(0xe, (uint8_t)bE);
                    L32(0x18, scout);
                }
            }
        }
        /* 0x84115a */
        uint32_t t = 0xffffffffu;
        if (minv > -1) {
            double x = (double)minv;
            L32(0x30, (uint32_t)(int32_t)bF);                          /* 0x841174 */
            t = FT(0x841185u, x * K_96d240 * x / (double)bF);          /* 0x841164..0x841185 */
        }
        uint32_t pos = (scout & 0xffff0000u) | NR16(slot + 1u);        /* 0x841187, 0x841196 */
        REGS((flags & 0xffffff00u) | bl_reg, club, player);
        CALL_AT(A - 28u, 0x8411a1u, player, pos, flags, club, t, scout);
        NW32(out, c_006e6340(A - 28u, 0x8411a1u, 0, player, pos, flags, club, t, scout));   /* 0x8411a7 */
        REGS(out, club, player);
        if (club != NR32(player + 0x39u)) {
            CALL_AT(A - 12u, 0x8411b8u, player, 0);
            if (c_00544520(A - 12u, 0x8411b8u, 0, player, 0))
                NW32(out, FT(0x8411ccu, (double)(int32_t)NR32(out) * K_9689b8));   /* 0x8411bf..0x8411cc */
        }
    }
    /* 0x8411ce */
    int32_t v = (int32_t)NR32(out);
    L32(0x18, (uint32_t)v);                                            /* 0x8411d2 */
    int loan_end = 0;
    if (v < 0 || v < (int32_t)((uint32_t)minv - 10000u)) {            /* 0x8411d0..0x8411e7 */
        if (NR8(slot + 0x24u) & 1) loan_end = 1;                      /* 0x841f62..0x841f69 */
        else return 0;
    } else if (NR8(slot + 0x24u) & 1)                                  /* 0x8411ed..0x8411f4 */
        loan_end = 1;
    if (loan_end) {                                                    /* 0x841f6b */
        REGS(out, slot, player);
        CALL_AT(A - 12u, 0x841f73u, player, 0);
        if (c_00544590(A - 12u, 0x841f73u, 0, player, 0)) {
            int32_t w = (int32_t)NR32(out);
            L32(0x18, (uint32_t)w);
            L32(0x3c, (uint32_t)w + 5000u);
            double a = (double)(int32_t)((uint32_t)w + 5000u), b = (double)w * K_968978;
            LD(0x40, b);
            NW32(out, FT(0x841fb1u, a > b ? a : b));                   /* 0x841f89..0x841fb1 */
        }
        return 0;                                                      /* 0x841fb5 */
    }
    uint32_t ecx_pos = (uint32_t)v;                                    /* ecx at 0x841265 */
    uint8_t nib = NR8(NR32(player) * 0x4fu + NR32(0xae2d0cu) + 0xbu) & 0xfu;   /* 0x8411fa..0x84120d */
    if (nib) {
        double a = (double)(int32_t)((uint32_t)v + 5000u);             /* 0x841211..0x841228 */
        L32(0x30, (uint32_t)v + 5000u);
        L32(0x30, nib);
        LD(0x40, a);
        REGS(out, slot, player);
        double p = ci_pow(A - 4u, 0x84123bu, (uint32_t)v + 5000u, (double)nib, K_968950);
        ecx_pos = cpu.ecx;
        p = (p * K_967898 + K_967890) * (double)v;                     /* 0x84123b..0x841247 */
        if (!(a >= p)) p = a;                                    /* 0x84124b..0x84125a */
        NW32(out, FT(0x841263u, p));                                   /* 0x84125e..0x841263 */
    }
    /* 0x841265: the base fee and the factor by the position */
    bF = 0x1c;
    L8(0xf, 0x1c);
    REGS(out, slot, player);
    CALL_AT(A - 8u, 0x841278u, (ecx_pos & 0xffff0000u) | NR16(slot + 1u));
    int32_t idx = S8(c_0083bd00(A - 8u, 0x841278u, self, (ecx_pos & 0xffff0000u) | NR16(slot + 1u))) - 1;
    static const uint8_t pick[21] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 5, 5, 0, 2, 1, 4, 3};   /* 0x842000 */
    static const uint64_t base_bits[6] = {0x415e848000000000ull, 0x41612a8800000000ull, 0x416312d000000000ull,
                                          0x4164fb1800000000ull, 0x4168cba800000000ull, 0x4156e36000000000ull};
    static const uint64_t fac_bits[6] = {0x3fe3333333333333ull, 0x3fe4cccccccccccdull, 0x3fe8000000000000ull,
                                         0x3fe999999999999aull, 0x3ff0000000000000ull, 0x3fe2666666666666ull};
    int k = (uint32_t)idx > 0x14u ? 5 : pick[idx];                     /* 0x84127c..0x84128d, 0x841fe8 */
    double base40 = u2d(base_bits[k]), fac10 = u2d(fac_bits[k]);       /* [esp + 0x40], [esp + 0x10] */
    LD(0x40, base40);
    LD(0x10, fac10);
    if (k == 5) {
        bF = 0x20;                                                     /* 0x841354 */
        L8(0xf, 0x20);
    }
    /* 0x841369 */
    v = (int32_t)NR32(out);
    L32(0x18, (uint32_t)v);
    uint32_t fee;
    if (v >= 0x88b8) L32(0x30, NR32(slot + 0xbu));                     /* 0x84138d */
    if (v >= 0x88b8 && (int32_t)NR32(slot + 0xbu) >= (v < 0 ? v + 7 : v) >> 3 &&
        (int16_t)NR16(slot + 1u) >= 0x80) {                            /* 0x841373..0x84139c */
        flag20 = 1;
        L32(0x20, 1);
        double x = (double)v;
        double t = (x * K_96d238 - K_967890) * x + (double)(int32_t)NR32(slot + 0xbu) * K_9689e0;
        fee = FT(0x8413d1u, t * K_96f918);                             /* 0x84139e..0x8413d1 */
    } else
        fee = FT(0x8413f8u, ((double)(int32_t)NR32(slot + 0xbu) * K_9689e0 + (double)v * K_969040) * K_96f918);
    if (fee < 1) fee = 1;                                              /* 0x8413f8..0x8413ff, unsigned */
    int8_t bE = (int8_t)NR8(player + 0x18u);                           /* 0x84140d, [esp + 0xe] */
    L8(0xe, (uint8_t)bE);
    uint32_t kind = ((uint32_t)NR8(slot + 0x24u) >> 1) & 0xfu;         /* 0x841404..0x841412 */
    double vv = 0;
    switch (kind) {                                                    /* 0x842018 */
    case 4:                                                            /* 0x84142a */
        L64(0x30, fee);
        fee = FT(0x841445u, (double)fee * K_968968);
        break;
    case 5:                                                            /* 0x84144c */
        L64(0x30, fee);
        fee = FT(0x841467u, (double)fee * K_968a80);
        bF = (int8_t)(bF - 9);
        L8(0xf, (uint8_t)bF);
        break;
    case 6:                                                            /* 0x8417fa */
        L64(0x30, fee);
        fee = FT(0x841815u, (double)fee * K_968918);
        break;
    case 1:
    case 2:
    case 3:
        if (kind == 3) {                                               /* 0x84161c */
            L64(0x30, fee);
            fee = FT(0x841655u, (double)fee * ((int16_t)NR16(slot + 1u) < 0x80 ? K_96a670 : K_96d718));
        }
        if (bE >= 0x1b || v <= 20000) break;                           /* 0x841478..0x841487 */
        {
            REGS(fee, v, club);
            uint32_t ra_ = kind == 3 ? 0x841691u : 0x8414afu, v4 = (uint32_t)((v < 0 ? v + 3 : v) >> 2);
            CALL_AT(A - 24u, ra_, NR32(club + 0xcfu), player, club, 1, v4);
            int32_t r = S16(c_006e86d0(A - 24u, ra_, kind == 3 ? NR32(club + 0xcfu) : player, NR32(club + 0xcfu), player,
                                       club, 1, v4));   /* ecx: 0x841493 player, 0x841678 the manager */
            L32(0x30, (uint32_t)r);
            vv = (double)(int32_t)NR32(out);                           /* [esp + 0x18] */
            LD(0x18, vv);
            double st = (double)r * K_968f48 / vv;
            double q = fac10 + K_968e48;
            LD(0x30, q);
            if (!(st < q) && st == st) st = q;                         /* 0x8414de..0x8414eb */
            switch (bE) {                                              /* 0x8414ef..0x841521 */
            case 0x18: st = st * K_968e40 + K_968e80; break;
            case 0x19: st = (st + K_967890) * K_968968; break;
            case 0x1a: st = st * K_968e80 + K_968e40; break;
            default: break;
            }
            double m = (double)minv * K_9689b8;                        /* 0x841527..0x841530 */
            if (m < vv || m != m || flag20) {                          /* 0x841536..0x841541 */
                if (!(st > K_967890)) break;                           /* 0x841547..0x841552 */
                int32_t rep = S16(NR16(club + 0x80u));                 /* 0x841558..0x841572 */
                int32_t den = rep < 0x3e8 ? 0x3e8 : rep;
                L32(0x30, (uint32_t)den);
                int32_t num = S16(NR16(NR32(club) * 9u + NR32(self + 0xdcu) + 5u));     /* 0x841576..0x84158a: [club] */
                L32(0x28, (uint32_t)num);
                double rr = (double)num / (double)den;
                if (K_967890 > rr) rr = K_967890;                      /* 0x841596..0x8415ad */
                else if (K_968978 < rr || rr != rr) rr = K_968978;     /* 0x8415af..0x8415c0 */
                st = st * rr;
            }
            if (!(st > K_967890)) break;                               /* 0x8415c8..0x8415d3 */
            fac10 = st * fac10;                                        /* 0x8415d9..0x8415eb */
            L64(0x30, fee);
            LD(0x10, fac10);
            st = (st + K_967890) * K_968968;
            fee = FT(kind == 3 ? 0x8417e4u : 0x841606u, (double)fee * st);   /* 0x8415fb..0x841601 */
            NW32(out, FT(kind == 3 ? 0x8417f1u : 0x841613u, vv * st));       /* 0x841606..0x841615 */
        }
        break;
    default:
        break;
    }
    /* 0x84181e: the player's ability against the club's scouting */
    if (bE > bF) {
        int32_t d = (int32_t)bE - (int32_t)bF;                        /* 0x84182e..0x841843 */
        double dq28 = 0.0;
        L32(0x28, 0);
        L32(0x30, (uint32_t)d);
        L32(0x2c, 0);
        int32_t pot = S16(NR16(NR32(player + 0x61u) + 0xdu));          /* 0x841847..0x84184e */
        double dd = (double)d;
        LD(0x18, dd);
        double g = K_967890 / (dd * K_968e80 + K_9689b0);              /* 0x84185e..0x841874 */
        LD(0x20, g);
        if (pot > 0x1770) {
            L32(0x28, (uint32_t)pot);
            dq28 = (double)pot * K_96a680 - K_968940;                  /* 0x84185a..0x841891 */
            LD(0x28, dq28);
        }
        double st;
        REGS(fee, (int32_t)bE, (int32_t)bF);
        CALL_AT(A - 16u, 0x8418a7u, player, NR32(club + 0x53u), 1);
        if (c_0053d980(A - 16u, 0x8418a7u, 0, player, NR32(club + 0x53u), 1))   /* 0x841895..0x8418ac */
            st = g / (dd * K_968f20 + K_9689d8);                       /* 0x8418ae..0x8418be */
        else {
            uint8_t sk = NR8(slot + 0x24u) & 0x1eu;
            if ((int32_t)bE > (int32_t)bF + 2 && (sk == 8 || sk == 6) &&
                (int16_t)NR16(NR32(player + 0x61u) + 0xbu) < (int16_t)NR16(club + 0x80u)) {   /* 0x8418c4..0x8418ef */
                L32(0x30, (uint32_t)(d - 2));
                st = (K_967890 - (double)(d - 2) * K_96d438) * g;      /* 0x8418f1..0x84190c */
            } else
                st = g;                                                /* 0x841912 */
        }
        if ((NR8(slot + 0x24u) & 0x1eu) == 0xa)                       /* 0x841916..0x84193c */
            NW32(out, FT(0x84193cu, ((K_967890 - dq28) * st + dq28) * (double)(int32_t)NR32(out)));
        L64(0x30, fee);
        fee = FT(0x841965u, (double)fee * ((K_967890 - dq28) * st + dq28));   /* 0x84193e..0x841960 */
    }
    /* 0x84196c: the player's age (record + 0x2d) */
    uint32_t pinfo = NR32(player + 0x61u);
    REGS(fee, pinfo, club);
    L32(0x30, (uint32_t)S8(NR8(pinfo + 0x2du)));                       /* 0x841976 */
    double pw = ci_pow(A - 4u, 0x841989u, player, (double)S8(NR8(pinfo + 0x2du)), K_968950);
    L64(0x30, fee);
    fee = FT(0x8419aau, (double)fee * (K_967890 - pw * K_968f40));     /* 0x841989..0x8419a5 */
    L64(0x30, fee * fee);
    double q = (double)(fee * fee) * base40 * K_968eb8;                /* 0x8419aa..0x8419cf */
    LD(0x40, q);
    uint8_t sk = NR8(slot + 0x24u) & 0x1eu;
    if (sk == 0xc) {                                                   /* 0x8419d9 */
        int32_t rep = S16(NR16(club + 0x80u));
        if (rep > 0x1388) {
            L32(0x30, (uint32_t)(rep - 0x1388));
            double l = (double)(rep - 0x1388) * K_968ea8 + K_968880;
            if (q > l) {
                L32(0x30, (uint32_t)(rep - 100000));
                q = (double)(rep - 100000) + K_968880;                 /* 0x8419e6..0x841a28 */
                LD(0x40, q);
            }
        } else {
            L32(0x28, (uint32_t)rep);
            L32(0x30, (uint32_t)(rep * 10));
            if (q > (double)(rep * 10)) {                              /* 0x841a2d..0x841a5c */
                q = (double)rep * K_9688b0;
                LD(0x40, q);
            }
        }
    } else if (sk == 0xa) {                                            /* 0x841a62 */
        int32_t rep = S16(NR16(club + 0x80u));
        double l;
        if (rep > 0x1388) {
            L32(0x30, (uint32_t)(rep - 0x1388));
            double t = (double)(rep - 0x1388) * K_968918 + K_968878;
            l = t * t;                                                 /* 0x841a6f..0x841a94 */
        } else {
            L32(0x30, (uint32_t)rep);
            double t = (double)rep;
            l = t * t * K_96f910;                                      /* 0x841aa9..0x841ac2 */
        }
        LD(0x30, l);
        if (q > l) {
            q = l;
            LD(0x40, q);
        }
    }
    /* 0x841ad9: the cap by the player's ability (record + 0xd) */
    int32_t ab = S16(NR16(pinfo + 0xdu));
    if (ab <= 0x1388) {
        double c = fac10 * K_96f908;
        LD(0x30, c);
        if (!(c >= q)) { q = c; LD(0x40, q); }
    } else if (ab <= 0x1f40) {
        L32(0x30, (uint32_t)ab);
        double c = (double)ab * fac10 * K_96f900 + K_96f8f8;
        LD(0x30, c);
        if (!(c >= q)) { q = c; LD(0x40, q); }
    } else if (ab < 0x2328) {
        L32(0x30, (uint32_t)ab);
        double c = ((double)ab * K_9690b8 - K_96f8f0) * fac10;
        LD(0x30, c);
        if (!(c >= q)) { q = c; LD(0x40, q); }
        fac10 = fac10 * K_968940;                                      /* 0x841b82..0x841ba4 */
        LD(0x10, fac10);
    } else {
        q = K_96d568;                                                  /* 0x841b8e..0x841b96 */
        LD(0x40, q);
        fac10 = fac10 * K_968e18;
        LD(0x10, fac10);
    }
    /* 0x841ba8: the cap by age (player + 0x18) */
    static const uint8_t age_pick[25] = {0, 1, 2, 3, 12, 12, 12, 12, 12, 12, 12, 12, 4, 5, 6, 2, 7, 8, 9, 10, 11, 11,
                                         11, 11, 11};                  /* 0x842064 */
    static const double age_k[12] = {K_96f8d8, K_968e90, K_96d850, K_96f8e0, K_96a630, K_96f8e0, K_96f908, K_9688c8,
                                      K_96a650, K_9688d8, K_96f8e8, K_968870};   /* 0x842030 */
    uint32_t ai = (uint32_t)((int32_t)bE - 0x10);
    if (ai <= 0x18 && age_pick[ai] < 12) {
        double c = fac10 * age_k[age_pick[ai]];
        LD(0x30, c);
        if (!(c >= q)) { q = c; LD(0x40, q); }
    }
    double s = q;
    /* 0x841d6d */
    if (q > K_96f8d0) {
        int32_t o = (int32_t)NR32(out);
        REGS(0, (pinfo & 0xffff0000u) | (uint16_t)ab, club);
        uint32_t o4 = (uint32_t)((o < 0 ? o + 3 : o) >> 2);
        CALL_AT(A - 24u, 0x841d9eu, NR32(club + 0xcfu), player, club, 2, o4);
        int32_t ca = S16(c_006e86d0(A - 24u, 0x841d9eu, NR32(club + 0xcfu), NR32(club + 0xcfu), player, club, 2, o4));
        L32(0x30, (uint32_t)ca);
        double st = (double)ca;
        if (st < K_96f8c8) {                                           /* 0x841da8..0x841db7 */
            st = st * K_967878 - K_96f8c0;
            if (K_9689a0 > st) st = K_9689a0;                          /* 0x841dc5..0x841dd6 */
            s = (q - K_96f8d0) * st + K_96f8d0;                        /* 0x841ddc..0x841de8 */
        }
    }
    /* 0x841df6: the floor by the reputation of the club's competition */
    uint32_t co = NR32(club + 0x57u);
    if (co && (int16_t)NR16(co + 0x69u) < 0x10) {
        int32_t m = magic_div(S16(NR16(club + 0x80u)), 0x10624dd3, 5), si = S16(NR16(co + 0x69u));
        if (!(m > si)) m = si;                                         /* 0x841e2a..0x841e2e */
        int32_t minfee = (int32_t)((uint32_t)m * 670000u);             /* 0x841e30..0x841e46 */
        L32(0x28, (uint32_t)minfee);
        if (minfee <= 1000000) minfee = 1000000;
        L32(0x28, (uint32_t)minfee);
        int32_t pot = S16(NR16(NR32(player + 0x61u) + 0xdu));          /* 0x841e5e..0x841e6c */
        if (pot > 0x1f40) minfee = (int32_t)((uint32_t)minfee + (uint32_t)(pot - 0x1f40) * 10000u);
        L32(0x28, (uint32_t)minfee);
        double mf = (double)minfee;
        LD(0x40, mf);
        if (s > mf) {                                                  /* 0x841e93..0x841e9c */
            double f = K_967890 < fac10 || fac10 != fac10 ? K_967890 : fac10;   /* 0x841ea0..0x841eb9 */
            uint32_t r = FT(0x841ec8u, mf * f);                        /* 0x841ebd..0x841ece */
            L32(0x30, r);
            s = (double)(int32_t)r;
        }
    }
    /* 0x841ed2: the nation of the club */
    uint32_t nat = NR32(NR32(club + 0x53u));
    if (nat == NR32(0x9cf434u)) {
        if (s < K_968e90) s = s * ((s * K_968e88) * K_968e48 + K_968e80);   /* 0x841eee..0x841f02 */
        else s = s * K_9689d8;
    } else if (nat == NR32(0x9cf300u)) {
        uint32_t r = FT(0x841f21u, s * K_9689b0);                      /* 0x841f16..0x841f25 */
        L32(0x30, r);
        s = (double)(int32_t)r;
    }
    if (a6) {                                                          /* 0x841f29..0x841f50 */
        double l = (double)lim;
        LD(0x40, l);
        if (l < s || l != l) s = l;
        uint32_t r = FT(0x841f4cu, s);
        L32(0x3c, r);
        s = (double)(int32_t)r;
    }
    return FT(0x841f59u, s);                                           /* 0x841f54 */
}

uint32_t n_00840d80(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4,
                    uint32_t a5, uint32_t a6)
{
    (void)ra;
    uint32_t ebx = cpu.ebx, esi = cpu.esi, edi = cpu.edi, ebp = cpu.ebp;
    uint32_t r = value_player(sp, ecx, a1, a2, a3, a4, a5, a6);
    cpu.ebx = ebx;
    cpu.esi = esi;
    cpu.edi = edi;
    cpu.ebp = ebp;
    return r;
}
