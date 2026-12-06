/* Native player turn of the match engine, N2 slice A3 (the framework of native.h, docs/research/2026-12-06-nm-turn.md).
 *
 * MATCH_PLAYER::take_turn 0x7103e0 and the leaves it calls. The code follows the original instruction by instruction
 * with the registers as local variables (eax, ecx, edx, ebx, esi, edi, esp), so that eax at each ret, the words that
 * the original pushes and the bytes of its frame are the same. Comments cite the addresses of the original.
 *
 * Rules of this file:
 * - esp is the esp of the original at each point. A call writes its return address at esp - 4 and the callee's sp
 *   is esp - 4. A callee with ret n takes 4 + n off; a cdecl callee (utils_random) takes 4, the caller adds the rest.
 * - Before a call that can go to recompiled code, sync() puts eax, edx, ebx, esi and edi in cpu, so that the callee
 *   pushes the original's values. After it, ecx and edx come back from cpu. At each ret the kept registers ebx, esi
 *   and edi go back to the values at entry (the original pops them).
 * - utils_random 0x90cfc0 goes through c_0090cfc0 (N1's). rnd() also writes its two pushes (ecx, esi at 0x90cfc0,
 *   0x90cfc1) and gives the original's ecx (popped, so as before) and edx (the remainder, so the result, at
 *   0x90d028) for a range within -0xffff..0xffff.
 * - The entry eax of take_turn comes from cpu.eax (the adapter a_ leaves it as the recompiled caller had it). A native
 *   caller must put eax in cpu.eax before it calls n_007103e0. */
#include "native.h"

#pragma STDC FP_CONTRACT OFF

NATIVE_IMPL(007103e0);

/* The registers of a native copy. */
typedef struct {
    uint32_t eax, ecx, edx, ebx, esi, edi, esp, ebp;
} R;

#define LO8(r, v) ((r) = ((r) & ~0xffu) | ((uint32_t)(v) & 0xffu))
#define PUSH(r, v) do { (r)->esp -= 4u; NW32((r)->esp, (v)); } while (0)

static inline void sync(const R *r)
{
    cpu.eax = r->eax;
    cpu.edx = r->edx;
    cpu.ebx = r->ebx;
    cpu.esi = r->esi;
    cpu.edi = r->edi;
    cpu.ebp = r->ebp;
}

/* utils_random 0x90cfc0 (cdecl, one word): the caller pushed n at esp; call writes ra at esp - 4. */
static inline uint32_t rnd(R *r, uint32_t ra, uint32_t n)
{
    uint32_t sp = r->esp - 4u;
    NW32(sp, ra);
    NW32(sp - 4u, r->ecx);                           /* 0x90cfc0 push ecx */
    NW32(sp - 8u, r->esi);                           /* 0x90cfc1 push esi */
    sync(r);
    uint32_t v = c_0090cfc0(sp, ra, r->ecx, n);
    if (n && (int32_t)n <= 0xffff && (int32_t)n >= -0xffff) r->edx = v;   /* 0x90d020 idiv, 0x90d026 neg edx */
    else if (n) r->edx = cpu.edx;
    r->eax = v;
    return v;
}

/* _ftol 0x945640 of st0 = v: call at esp (writes ra at esp - 4), the frame of crt.c ftol_host (push ebp). Gives eax,
 * edx the high word. */
static inline uint32_t ftol(R *r, uint32_t ra, double v)
{
    uint32_t sp = r->esp - 4u;
    uint16_t cw = fpu.cw;
    int64_t x = n_ftol64(v);
    NW32(sp, ra);
    NW32(sp - 4u, r->ebp);                           /* 0x945640 push ebp */
    wr16(g_mem, sp - 6u, cw);                        /* fnstcw [ebp - 2] */
    wr16(g_mem, sp - 8u, (uint16_t)(cw | 0x0c00u));  /* mov [ebp - 4], ax */
    wr64(g_mem, sp - 16u, (uint64_t)x);              /* fistp qword [ebp - 0xc] */
    r->eax = (uint32_t)(uint64_t)x;
    r->edx = (uint32_t)((uint64_t)x >> 32);
    return r->eax;
}

/* ---- 0x6c38c0 CM3_MATCH_ENGINE position of a player's slot (thiscall, ecx the engine, one argument, ret 4) ----
 * The caller pushed the player at esp; call at esp. 0x6c38c0: edx = the player; al = the slot byte at +0x19
 * (0x6c38c4). Below 0 or above 10 (0x6c38c9, 0x6c38cd): xor ax, ax (0x6c38e4). Else edx = the signed side at +0x27
 * (0x6c38cf), eax = the slot (0x6c38d3), ecx = [ecx + side * 4 + 0x8ebc] (0x6c38d6), ax = the word at
 * [ecx + slot * 2] (0x6c38dd). ret 4 takes the return address and the argument. */
static inline void pos_6c38c0(R *r, uint32_t ra)
{
    uint32_t pl = NR32(r->esp);
    NW32(r->esp - 4u, ra);
    r->edx = pl;
    uint32_t slot = NR8(pl + 0x19u);
    LO8(r->eax, slot);
    if ((int8_t)slot < 0 || (int8_t)slot > 10) {
        r->eax &= 0xffff0000u;
    } else {
        r->edx = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
        r->eax = slot;
        r->ecx = NR32(r->ecx + r->edx * 4u + 0x8ebcu);
        r->eax = (r->eax & 0xffff0000u) | NR16(r->ecx + r->eax * 2u);
    }
    r->esp += 4u;
}

/* A position call with the null test of the original (0x714418, 0x715f59 and the others): ecx = the engine; none
 * gives 0. */
static inline uint32_t pos_or0(R *r, uint32_t ra)
{
    if (r->ecx) {
        PUSH(r, r->esi);
        pos_6c38c0(r, ra);
    } else
        r->eax = 0;
    return r->eax;
}

/* ---- 0x6f09b0 MATCH_PLAYER::distance_to_cell (thiscall, ecx the player, x and y, ret 8, float result) ----
 * The caller pushed y, then x (x at esp, y at esp + 4); call at esp. 0x6f09b0: eax = the row at +0x103, edx = y
 * ([esp + 8] at entry, 0x6f09b7); eax - edx, absolute by cdq, xor, sub (0x6f09bc..0x6f09c2); push esi (0x6f09be);
 * esi = the signed low byte * 9 (0x6f09c4, 0x6f09c7); the same for the column at +0x102 and x ([esp + 8] after the
 * push, 0x6f09ca..0x6f09dd); esi += the signed low byte (0x6f09e0); st0 = the float at [esi * 4 + 0xa15e44]
 * (0x6f09e2). pop esi, ret 8. Gives the value; eax, ecx and edx as the original leaves them. */
static inline double dist_6f09b0(R *r, uint32_t ra)
{
    uint32_t sp = r->esp - 4u, pl = r->ecx;
    uint32_t x = NR32(r->esp), y = NR32(r->esp + 4u);
    NW32(sp, ra);
    int32_t a = (int32_t)(int8_t)NR8(pl + 0x103u) - (int32_t)(int8_t)y;
    int32_t s = a >> 31;
    a = (a ^ s) - s;                                   /* 0x6f09bf cdq, xor, sub */
    NW32(sp - 4u, r->esi);                           /* 0x6f09be push esi */
    uint32_t idx = (uint32_t)(int32_t)(int8_t)a * 9u;
    int32_t b = (int32_t)(int8_t)NR8(pl + 0x102u) - (int32_t)(int8_t)x;
    r->ecx = (uint32_t)(int32_t)(int8_t)x;
    s = b >> 31;
    b = (b ^ s) - s;
    r->eax = (uint32_t)b;
    r->edx = (uint32_t)(int32_t)(int8_t)b;
    idx += r->edx;
    r->esp += 8u;                                      /* ret 8: the return address and the two words */
    return (double)NRF32(idx * 4u + 0xa15e44u);
}

/* ---- 0x6cb960 the ball cell in the attacking box (thiscall, ecx the engine unused, side flag, x, y, ret 0xc) ----
 * The caller pushed flag, x, y (flag at esp); call at esp. 0x6cb960: side flag 1 (0x6cb964): x in 2..6 and y in
 * 10..11 give al = 1 (0x6cb96c..0x6cb980); else x in 2..6 and y in 0..1 (0x6cb985..0x6cb999). Else al = 0
 * (0x6cb99e). The high bytes of eax stay. */
static inline uint32_t box_6cb960(R *r, uint32_t ra)
{
    uint32_t f = NR8(r->esp), x = NR8(r->esp + 4u), y = NR8(r->esp + 8u);
    NW32(r->esp - 4u, ra);
    uint32_t v = 0;
    int8_t xs = (int8_t)x, ys = (int8_t)y;
    if (f == 1)
        v = xs >= 2 && xs <= 6 && ys >= 10 && ys <= 11;
    else
        v = xs >= 2 && xs <= 6 && ys >= 0 && ys <= 1;
    LO8(r->eax, v);
    r->esp += 12u;                                     /* ret 0xc */
    return v;
}

/* ---- 0x6bce20 CM3_MATCH_ENGINE::can_marker_challenge (thiscall, ecx the engine, marker, x, y, ret 0xc) ----
 * The caller pushed y, x, then the marker (the marker at esp); call at esp. 0x6bce20: push esi; esi = the engine;
 * ecx = the marker (0x6bce23). No marker: 0 (0x6bce29). The marker on the cell x, y: 0 (0x6bce2b..0x6bce45). His
 * state byte at +0x2b 2 or more: 0 (0x6bce47). He holds the ball ([engine + 0xf582]) or is the engine's
 * [0xf57a]: 0 (0x6bce4d..0x6bce5b). Else his marking rating 0x6f4600 (0x6bce5d) 0: 0; a stoppage
 * ([engine + 0x8eb2] not 0): 0 (0x6bce66); else 1 (0x6bce70).
 * 0x6f4600 (thiscall, the marker): push esi; esi = the marker; al = his slot at +0x19; push eax (0x6f4606); ecx =
 * [his engine + 0x19e] + side * 6371 + 0x91e2, his side's formation (0x6f4607..0x6f4622), edx = side * 3185 on the
 * way (0x6f4616); call 0x5b57c0 Formation::get_marking_type (0x6f4629): eax = the signed slot, al = the byte at
 * [formation + slot + 0x5b4] (0x5b57c0, 0x5b57c5), ret 4. Bit 2: al = the rating at +0x10a, else +0x108
 * (0x6f462e..0x6f463a). */
static inline uint32_t mark_6bce20(R *r, uint32_t ra)
{
    uint32_t sp = r->esp - 4u, eng = r->ecx;
    uint32_t mk = NR32(r->esp), x = NR8(r->esp + 4u), y = NR8(r->esp + 8u);
    NW32(sp, ra);
    NW32(sp - 4u, r->esi);                           /* 0x6bce20 push esi */
    r->ecx = mk;
    r->esp += 12u;                                     /* ret 0xc */
    if (!mk) goto zero;
    LO8(r->eax, NR8(mk + 0x102u));
    LO8(r->edx, x);
    if ((r->eax & 0xffu) == x) {
        LO8(r->edx, NR8(mk + 0x103u));
        LO8(r->eax, y);
        if ((r->edx & 0xffu) == y) goto zero;
    }
    if ((int8_t)NR8(mk + 0x2bu) >= 2) goto zero;
    if (mk == NR32(eng + 0xf582u)) goto zero;
    if (mk == NR32(eng + 0xf57au)) goto zero;
    {
        NW32(sp - 8u, 0x6bce62u);                    /* 0x6bce5d call 0x6f4600 */
        NW32(sp - 12u, eng);                         /* 0x6f4600 push esi */
        uint32_t slot = NR8(mk + 0x19u);
        LO8(r->eax, slot);
        NW32(sp - 16u, r->eax);                      /* 0x6f4606 push eax */
        uint32_t side = (uint32_t)(int32_t)(int8_t)NR8(mk + 0x27u);
        uint32_t c = side * 637u;                      /* 0x6f460b..0x6f4613 */
        r->edx = c * 5u;                               /* 0x6f4616 */
        uint32_t form = side + r->edx * 2u + NR32(mk + 0x19eu) + 0x91e2u;   /* 0x6f461f, 0x6f4622 */
        r->ecx = form;
        NW32(sp - 20u, 0x6f462eu);                   /* 0x6f4629 call 0x5b57c0 */
        r->eax = (uint32_t)(int32_t)(int8_t)slot;
        uint32_t mt = NR8(r->eax + form + 0x5b4u);
        LO8(r->eax, (mt & 2) ? NR8(mk + 0x10au) : NR8(mk + 0x108u));
    }
    if (!(r->eax & 0xffu)) goto zero;
    LO8(r->eax, NR8(eng + 0x8eb2u));
    if (r->eax & 0xffu) goto zero;
    r->eax = 1;
    return 1;
zero:
    r->eax = 0;
    return 0;
}

/* A call of a function of the set that may run recompiled: ra at esp - 4, the callee's sp esp - 4. */
#define CALL_SET(r, hex, ra, ...) ({                                                                           \
        NW32((r)->esp - 4u, (ra));                                                                             \
        sync(r);                                                                                               \
        uint32_t v_ = c_##hex((r)->esp - 4u, (ra), (r)->ecx, ##__VA_ARGS__);                       \
        (r)->ecx = cpu.ecx;                                                                                    \
        (r)->edx = cpu.edx;                                                                                    \
        (r)->eax = v_;                                                                                         \
        v_;                                                                                                    \
    })

/* One pass of the marker loop of take_turn (four copies in the original: 0x7105dc, 0x7106e4, 0x710778, 0x710837,
 * 0x7108f1, the same steps with other registers). The counter byte at [esp + 0xe]. For each marker i below the
 * count at +0x101: edi = this + i * 4 + 0x1ae; push the row +0x103, the column +0x102 and the marker [edi] (in
 * that order) and call 0x6bce20 on the engine. Yes: dl = +0x107, bl = +0x104 (his ratings), push 0x384, the byte
 * dl at [esp + 0x13], random(900); when +0x107 * +0x104 (signed bytes) is at most the roll + 0x32, ecx = the marker
 * and call 0x714d40, his defensive move. Then al = the counter + 1 (0x71063c..0x71064e).
 * v selects the registers of the copy: 0 for 0x7105dc and 0x7106e4, 1 for 0x710778 and 0x7108f1, 2 for 0x710837. */
static void marker_loop(R *r, int v, uint32_t ra_mark, uint32_t ra_rnd, uint32_t ra_def)
{
    uint32_t E = r->esp, pl = r->esi;
    uint32_t cl = NR8(pl + 0x101u);
    LO8(r->ecx, cl);
    LO8(r->eax, 0);                                    /* xor al, al */
    NW8(E + 0xeu, 0);
    if ((int8_t)cl <= 0) return;
    for (;;) {
        uint32_t i = r->eax & 0xffu, row = NR8(pl + 0x103u), col = NR8(pl + 0x102u);
        if (v == 0) {                                  /* 0x7105dc: dl row, ecx i, al col; push edx, eax, ecx */
            LO8(r->edx, row);
            r->ecx = (uint32_t)(int32_t)(int8_t)i;
            LO8(r->eax, col);
            r->edi = pl + r->ecx * 4u + 0x1aeu;
            PUSH(r, r->edx);
            PUSH(r, r->eax);
            r->ecx = NR32(r->edi);
            PUSH(r, r->ecx);
        } else if (v == 1) {                           /* 0x710778: cl row, dl col, eax i; push ecx, edx, eax */
            LO8(r->ecx, row);
            LO8(r->edx, col);
            r->eax = (uint32_t)(int32_t)(int8_t)i;
            PUSH(r, r->ecx);
            r->edi = pl + r->eax * 4u + 0x1aeu;
            PUSH(r, r->edx);
            r->eax = NR32(r->edi);
            PUSH(r, r->eax);
        } else {                                       /* 0x710837: cl col, edx i, al row; push eax, ecx, edx */
            LO8(r->ecx, col);
            r->edx = (uint32_t)(int32_t)(int8_t)i;
            LO8(r->eax, row);
            r->edi = pl + r->edx * 4u + 0x1aeu;
            PUSH(r, r->eax);
            PUSH(r, r->ecx);
            r->edx = NR32(r->edi);
            PUSH(r, r->edx);
        }
        r->ecx = NR32(pl + 0x19eu);
        if (mark_6bce20(r, ra_mark)) {
            uint32_t a = NR8(pl + 0x107u), b = NR8(pl + 0x104u);
            if (v == 0) {
                LO8(r->edx, a);
                LO8(r->ebx, b);
            } else if (v == 1) {
                LO8(r->ecx, a);
                LO8(r->ebx, b);
            } else {
                LO8(r->eax, a);
                LO8(r->ebx, b);
            }
            PUSH(r, 0x384u);
            NW8(r->esp + 0x13u, a);
            rnd(r, ra_rnd, 0x384u);
            int32_t p = (int32_t)(int8_t)a * (int32_t)(int8_t)b;
            if (v == 1) {                              /* 0x7107bc: movsx edx, [esp + 0x13]; movsx ecx, bl; imul edx, ecx */
                r->edx = (uint32_t)p;
                r->ecx = (uint32_t)(int32_t)(int8_t)b;
            } else if (v == 0) {                       /* 0x710620: movsx ecx, [esp + 0x13]; movsx edx, bl; imul ecx, edx */
                r->ecx = (uint32_t)p;
                r->edx = (uint32_t)(int32_t)(int8_t)b;
            } else {                                   /* 0x71087b: movsx edx, [esp + 0x13]; movsx ecx, bl; imul ecx, edx */
                r->ecx = (uint32_t)p;
                r->edx = (uint32_t)(int32_t)(int8_t)a;
            }
            r->eax += 0x32u;
            r->esp += 4u;
            if (p <= (int32_t)r->eax) {
                r->ecx = NR32(r->edi);
                CALL_SET(r, 00714d40, ra_def);
            }
        }
        uint32_t n = (NR8(E + 0xeu) + 1u) & 0xffu;
        LO8(r->eax, n);
        LO8(r->ecx, NR8(pl + 0x101u));
        NW8(E + 0xeu, n);
        if (!((int8_t)n < (int8_t)(r->ecx & 0xffu))) return;
    }
}

/* The end of 0x7107ec and 0x7108ab: the state byte +0x2b becomes 1 when 0, the action 0x67 at +0x198, then
 * random(5) + 5 goes to [esp + 0x14] and is added to the float at +0x4d (0x710805..0x71081e). */
static void rest_end(R *r, uint32_t ra)
{
    uint32_t pl = r->esi;
    PUSH(r, 5u);
    rnd(r, ra, 5u);
    r->esp += 4u;
    r->eax += 5u;
    NW32(r->esp + 0x14u, r->eax);
    float f = (float)((double)(int32_t)r->eax + (double)NRF32(pl + 0x4du));   /* fild, fadd dword, fstp dword */
    NWF32(pl + 0x4du, f);
}

/* ---- 0x7103e0 MATCH_PLAYER::take_turn (thiscall, the player in ecx, ret) ----
 * sub esp, 0x14; push ebx, esi, edi; esi = this (0x7103e0..0x7103e6). Frame: E = esp after the pushes; [E + 0xe] the
 * marker counter, [E + 0x10], [E + 0x14] and [E + 0x18] words of the rolls. */
uint32_t n_007103e0(uint32_t sp, uint32_t ra, uint32_t ecx)
{
    (void)ra;
    const uint32_t ebx0 = cpu.ebx, esi0 = cpu.esi, edi0 = cpu.edi;
    R rr = {cpu.eax, ecx, cpu.edx, cpu.ebx, cpu.esi, cpu.edi, sp - 0x14u, cpu.ebp};
    R *r = &rr;
    PUSH(r, r->ebx);
    PUSH(r, r->esi);
    PUSH(r, r->edi);
    const uint32_t E = r->esp;
    uint32_t pl = r->ecx;
    r->esi = pl;
    uint32_t eng;

top:                                                   /* 0x7103e8 */
    eng = NR32(pl + 0x19eu);
    r->ecx = eng;
    if (pl == NR32(eng + 0xf582u)) goto L_71044f;
    if (eng) {
        PUSH(r, pl);
        pos_6c38c0(r, 0x710400u);
    } else
        r->eax = 0;
    if (r->eax & 1) goto L_71044f;
    /* 0x710408: the rest roll. */
    {
        float f = NRF32(pl + 0x4du);
        NWF32(r->esp + 0x14u, f);
        PUSH(r, 0x41u);
        uint32_t a = rnd(r, 0x710416u, 0x41u);
        NW32(r->esp + 0x14u, a);
        PUSH(r, 0xau);
        double da = (double)(int32_t)NR32(r->esp + 0x18u);
        NWF64(r->esp + 0x20u, da);
        uint32_t b = rnd(r, 0x710429u, 0xau);
        NW32(r->esp + 0x18u, b);
        r->esp += 8u;
        double st1 = (double)(int32_t)NR32(r->esp + 0x10u);
        double st0 = (double)NRF32(r->esp + 0x14u) * NRF64(0x96d818u);
        st1 = st1 + st0;
        fcompare(st1, NRF64(r->esp + 0x18u));
        r->eax = (r->eax & 0xffff0000u) | fstatus();
        if (fstatus() & 0x4100u) goto L_7106d4;
    }
L_71044f:
    eng = NR32(pl + 0x19eu);
    r->ecx = eng;
    if (pl == NR32(eng + 0xf582u)) goto L_7104e7;
    if (eng) {
        PUSH(r, pl);
        pos_6c38c0(r, 0x71046bu);
    } else
        r->eax = 0;
    if (r->eax & 1) goto L_7104e7;
    {                                                  /* 0x710473 */
        r->edi = NR32(pl + 0x19eu);
        uint32_t al = NR8(pl + 0x27u);
        LO8(r->eax, al);
        uint32_t cl = NR8(r->edi + 0x8eaeu);
        LO8(r->ecx, cl);
        r->ebx = (uint32_t)(int32_t)(int8_t)cl;
        r->edx = al == 0;
        if (r->ebx == r->edx) goto L_7104cb;
        if (al == cl) goto L_7104e7;
        r->ecx = NR32(r->edi + 0xf57au);
        if (r->ecx && NR8(r->ecx + 0x27u) == al) goto L_7104e7;
        LO8(r->ecx, NR8(r->edi + 0x8ea8u));
        LO8(r->edx, NR8(r->edi + 0x8ea7u));
        PUSH(r, r->ecx);
        PUSH(r, r->edx);
        LO8(r->eax, al == 0);
        PUSH(r, r->eax);
        r->ecx = r->edi;
        if (box_6cb960(r, 0x7104beu) && NR8(r->edi + 0x8ea9u) != 0xffu) goto L_7104e7;
    }
L_7104cb:
    PUSH(r, 0x14u);
    rnd(r, 0x7104d2u, 0x14u);
    r->esp += 4u;
    if (r->eax) goto L_7104e7;
    LO8(r->eax, NR8(pl + 0x10du));
    if (!(r->eax & 0xffu)) goto L_710768;
L_7104e7:
    eng = NR32(pl + 0x19eu);
    r->ecx = eng;
    if (pl == NR32(eng + 0xf582u)) goto L_7105a1;
    r->edx = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
    if (NR8(r->edx + eng + 0x1abu) != 5) goto L_7105a1;
    if (eng) {
        PUSH(r, pl);
        pos_6c38c0(r, 0x710515u);
    } else
        r->eax = 0;
    if (r->eax & 1) goto L_7105a1;
    {                                                  /* 0x710521: the distance to the own goal */
        double st;
        LO8(r->eax, NR8(pl + 0x27u));
        if (!(r->eax & 0xffu)) {
            int32_t a = (int32_t)(int8_t)NR8(pl + 0x103u) - 0xb;
            int32_t s = a >> 31;
            a = (a ^ s) - s;
            r->ecx = (uint32_t)(int32_t)(int8_t)a * 9u;
            int32_t b = (int32_t)(int8_t)NR8(pl + 0x102u) - 4;
            s = b >> 31;
            b = (b ^ s) - s;
            r->edx = (uint32_t)(int32_t)(int8_t)b;
            r->eax = (uint32_t)b;
            r->ecx += r->edx;
            st = (double)NRF32(r->ecx * 4u + 0xa15e44u);
        } else {
            PUSH(r, 0);
            PUSH(r, 4);
            r->ecx = pl;
            st = dist_6f09b0(r, 0x710565u);
        }
        float d = (float)st;
        NWF32(r->esp + 0x10u, d);
        PUSH(r, 0xcu);
        uint32_t a = rnd(r, 0x710570u, 0xcu);
        NW32(r->esp + 0x18u, a);
        r->esp += 4u;
        fcompare((double)(int32_t)NR32(r->esp + 0x14u), (double)NRF32(r->esp + 0x10u));
        r->eax = (r->eax & 0xffff0000u) | fstatus();
        if (fstatus() & 0x4100u) goto L_7105a1;
        uint32_t bl = NR8(pl + 0x10du);
        LO8(r->ebx, bl);
        PUSH(r, 0xau);
        rnd(r, 0x710593u, 0xau);
        r->ecx = (uint32_t)(int32_t)(int8_t)bl;
        r->esp += 4u;
        if ((int32_t)r->ecx < (int32_t)r->eax) goto L_710827;
    }
L_7105a1:
    LO8(r->eax, NR8(pl + 0x2bu));
    if (r->eax & 0xffu) {
        r->edx = NR32(pl + 0x19eu);
        if (pl != NR32(r->edx + 0xf582u)) goto L_7108e1;
    }
    r->eax = NR32(pl + 0x19eu);                      /* 0x7105ba */
    if (pl != NR32(r->eax + 0xf582u)) goto L_710975;
    /* 0x7105cc: the ball holder. The markers move, then he plays the ball. */
    marker_loop(r, 0, 0x710602u, 0x710620u, 0x71063cu);
    PUSH(r, 0);                                        /* 0x710650 */
    r->ecx = pl;
    CALL_SET(r, 007109f0, 0x710659u, 0);
    r->esp += 4u;
    r->eax = NR32(pl + 0x19eu);
    NW8(r->eax + 0x1a7u, 0);
    r->eax = NR32(pl + 0x19eu);
    if (pl == NR32(r->eax + 0xf582u)) goto done;
    if (NR16(pl + 0x198u) == 0x6d) goto done;
    LO8(r->ecx, NR8(pl + 0x2bu));
    if (r->ecx & 0xffu) goto done;
    LO8(r->ecx, NR8(r->eax + 0x8eb2u));
    if (r->ecx & 0xffu) goto done;
    LO8(r->eax, NR8(pl + 0x107u));
    if (!(r->eax & 0xffu)) goto done;
    {                                                  /* 0x7106ad: another action this tick? */
        uint32_t n = ftol(r, 0x7106b5u, (double)NRF32(pl + 0x7du));
        PUSH(r, n);
        rnd(r, 0x7106bbu, n);
        PUSH(r, 5u);
        r->edi = r->eax;
        rnd(r, 0x7106c4u, 5u);
        r->esp += 8u;
        if ((int32_t)r->edi <= (int32_t)r->eax) goto done;
        goto top;
    }

L_7106d4:                                              /* rests: the markers move, action 0x67 */
    marker_loop(r, 0, 0x71070au, 0x710728u, 0x710744u);
    NW16(pl + 0x198u, 0x67);
    goto done;

L_710768:                                              /* rests in his own box area: 0x710768 */
    marker_loop(r, 1, 0x71079eu, 0x7107bcu, 0x7107d8u);
    {
        uint32_t al = NR8(pl + 0x2bu);
        LO8(r->eax, al);
        NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) - 0xfu));   /* 0x7107ef add word [esi + 0x35], -0xf */
        NW16(pl + 0x198u, 0x67);
        if (!al) NW8(pl + 0x2bu, 1);
        rest_end(r, 0x71080cu);
    }
    goto done;

L_710827:
    marker_loop(r, 2, 0x71085du, 0x71087bu, 0x710897u);
    {
        uint32_t al = NR8(pl + 0x2bu);
        LO8(r->eax, al);
        NW16(pl + 0x198u, 0x67);
        if (!al) NW8(pl + 0x2bu, 1);
        rest_end(r, 0x7108c6u);
    }
    goto done;

L_7108e1:
    marker_loop(r, 1, 0x710917u, 0x710935u, 0x710951u);
    NW16(pl + 0x198u, 0x67);
    goto done;

L_710975:                                              /* off the ball */
    r->edi = NR32(pl + 0x19eu);
    {
        uint32_t al = NR8(pl + 0x27u);
        LO8(r->eax, al);
        uint32_t cl = NR8(r->edi + 0x8eaeu);
        LO8(r->ecx, cl);
        r->ebx = (uint32_t)(int32_t)(int8_t)cl;
        r->edx = al == 0;
        if (r->ebx == r->edx) goto L_7109dd;
        if (al == cl) goto L_7109cd;
        r->ecx = NR32(r->edi + 0xf57au);
        if (r->ecx && NR8(r->ecx + 0x27u) == al) goto L_7109cd;
        LO8(r->ecx, NR8(r->edi + 0x8ea8u));
        LO8(r->edx, NR8(r->edi + 0x8ea7u));
        PUSH(r, r->ecx);
        PUSH(r, r->edx);
        LO8(r->eax, al == 0);
        PUSH(r, r->eax);
        r->ecx = r->edi;
        if (!box_6cb960(r, 0x7109c0u)) goto L_7109dd;
        if (NR8(r->edi + 0x8ea9u) == 0xffu) goto L_7109dd;
    }
L_7109cd:                                              /* his side has the ball */
    PUSH(r, 1);
    r->ecx = pl;
    CALL_SET(r, 00713fc0, 0x7109d6u, 1);
    r->esp += 4u;
    goto done;
L_7109dd:
    r->ecx = pl;
    CALL_SET(r, 00714d40, 0x7109e4u);
done:
    cpu.ebx = ebx0;
    cpu.esi = esi0;
    cpu.edi = edi0;
    cpu.ecx = r->ecx;
    cpu.edx = r->edx;
    return r->eax;
}

/* ======== MATCH_PLAYER::choose_defensive_off_ball_move 0x714d40 and its leaves ======== */

static uint32_t bias_715f50(R *r, uint32_t ra);

NATIVE_IMPL(00714d40);

/* Recompiled callees (no native version here). */
void f_006c2a40(void);
void f_006f46b0(void);
void f_006f09f0(void);
void f_006f5b80(void);
void f_006ce110(void);
void f_006f4920(void);
void f_006d6f70(void);
void f_006f0630(void);
void f_006c3950(void);
void f_006cc4e0(void);
void f_006cd5f0(void);
void f_006c2be0(void);
void f_00715f50(void);
void f_00944cff(void);
void f_0090d130(void);
void f_00944c9f(void);
void f_005e8290(void);
void f_005cc7d0(void);
void f_005a8f60(void);
void f_00945934(void);

/* A call of a recompiled function whose arguments the code pushed: ra at esp - 4; pops: the bytes of arguments the
 * callee takes off (ret n). Gives eax; ecx and edx come back from cpu. */
static inline uint32_t callx(R *r, RtFn f, uint32_t ra, uint32_t pops)
{
    NW32(r->esp - 4u, ra);
    sync(r);
    uint32_t v = nx_call(f, r->esp - 4u, ra, r->ecx, 0, NULL);
    r->eax = v;
    r->ecx = cpu.ecx;
    r->edx = cpu.edx;
    r->esp += pops;
    return v;
}
/* The same for a float result (st0, popped here). */
static inline double callx_f(R *r, RtFn f, uint32_t ra, uint32_t pops)
{
    NW32(r->esp - 4u, ra);
    sync(r);
    double v = nx_call_f(f, r->esp - 4u, ra, r->ecx, 0, NULL);
    r->eax = cpu.eax;
    r->ecx = cpu.ecx;
    r->edx = cpu.edx;
    r->esp += pops;
    return v;
}

/* The formation of the player's side: the engine + side * 6371 + 0x91e2 (the lea chains at 0x6f4607..0x6f4622,
 * 0x714dde..0x714df9, 0x7156bb..0x7156da). */
static inline uint32_t side_x6371(uint32_t side) { return side * 6371u; }

/* 0x5b57c0 Formation::get_marking_type (thiscall, ecx the formation, the slot byte, ret 4): eax = the signed slot
 * byte (0x5b57c0), al = [formation + slot + 0x5b4] (0x5b57c5). The caller pushed the slot word at esp. */
static inline void marking_type_5b57c0(R *r, uint32_t ra)
{
    NW32(r->esp - 4u, ra);
    r->eax = (uint32_t)(int32_t)(int8_t)NR8(r->esp);
    LO8(r->eax, NR8(r->eax + r->ecx + 0x5b4u));
    r->esp += 4u;
}

/* 0x5b5270 Formation::get_player_instructions (thiscall, the slot byte, ret 4): edx = the signed slot (0x5b5270),
 * eax and edx = the two words at [formation + slot * 8 + 0x188b] (0x5b5275, 0x5b527c). */
static inline void instructions_5b5270(R *r, uint32_t ra)
{
    NW32(r->esp - 4u, ra);
    uint32_t s = (uint32_t)(int32_t)(int8_t)NR8(r->esp);
    r->eax = NR32(r->ecx + s * 8u + 0x188bu);
    r->edx = NR32(r->ecx + s * 8u + 0x188fu);
    r->esp += 4u;
}

/* 0x6c4180 the rows past the offside line (thiscall, ecx the engine, flag byte, row byte, ret 8): flag 1: al =
 * [engine + 0x8eb0], cl = the row, eax -= ecx (0x6c4187..0x6c4191). Else dl = [engine + 0x8eaf], al = the row,
 * eax -= edx (0x6c4196..0x6c41a0). The caller pushed the row, then the flag. */
static inline void offside_rows_6c4180(R *r, uint32_t ra)
{
    uint32_t f = NR8(r->esp), row = NR8(r->esp + 4u);
    NW32(r->esp - 4u, ra);
    if (f == 1) {
        LO8(r->eax, NR8(r->ecx + 0x8eb0u));
        LO8(r->ecx, row);
        r->eax -= r->ecx;
    } else {
        LO8(r->edx, NR8(r->ecx + 0x8eafu));
        LO8(r->eax, row);
        r->eax -= r->edx;
    }
    r->esp += 8u;
}

/* 0x6cb930 the row in the attacking half (flag byte, row byte, ret 8): flag 1: al = row below 3 (0x6cb934..0x6cb94f);
 * flag 0: al = row above 8 (0x6cb944..0x6cb94f); other flags 0. The high bytes of eax stay. */
static inline uint32_t half_6cb930(R *r, uint32_t ra)
{
    uint32_t f = NR8(r->esp);
    int8_t row = (int8_t)NR8(r->esp + 4u);
    NW32(r->esp - 4u, ra);
    uint32_t v = f == 1 ? row < 3 : f == 0 ? row > 8 : 0;
    LO8(r->eax, v);
    r->esp += 8u;
    return v;
}

/* 0x6cfda0 CM3_MATCH_ENGINE::is_player_nearest_to_ball (thiscall, ecx the engine, the player, ret 4). The caller
 * pushed the player at esp. push esi, esi = the player, push edi, edi = the engine (0x6cfda0..0x6cfda6); ecx = the
 * player, call get_position 0x717410 (0x6cfdaa): eax = the player, ecx = his engine, none: eax = 0 (0x717423), else
 * push eax and call 0x6c38c0 (0x71741c). Position 1 (the goalkeeper, 0x6cfdaf): side 1 (0x714d30 at 0x6cfdb7) gives
 * [engine + 0x8ead], side 0 gives [engine + 0x8eac] (0x6cfdc0, 0x6cfdd6). Else side 1: eax = the player is
 * [engine + 0xf58a] (0x6cfdec), else [engine + 0xf586] (0x6cfdfe). */
static inline uint32_t nearest_6cfda0(R *r, uint32_t ra)
{
    uint32_t sp = r->esp - 4u, pl = NR32(r->esp), eng = r->ecx;
    NW32(sp, ra);
    NW32(sp - 4u, r->esi);
    NW32(sp - 8u, r->edi);
    NW32(sp - 12u, 0x6cfdafu);                       /* 0x6cfdaa call 0x717410 */
    r->eax = pl;
    r->ecx = NR32(pl + 0x19eu);
    if (!r->ecx)
        r->eax = 0;
    else {
        R t = *r;
        t.esp = sp - 16u;
        NW32(t.esp, pl);                             /* 0x71741c push eax */
        pos_6c38c0(&t, 0x717422u);                    /* 0x71741d call 0x6c38c0 */
        r->eax = t.eax;
        r->ecx = t.ecx;
        r->edx = t.edx;
    }
    r->esp += 4u;                                      /* ret 4 */
    if ((r->eax & 0xffffu) == 1) {
        NW32(sp - 12u, 0x6cfdbcu);
        uint32_t side = NR8(pl + 0x27u);
        r->ecx = pl;
        if (side == 1) {
            LO8(r->eax, NR8(eng + 0x8eadu));
            return r->eax & 0xffu;
        }
        NW32(sp - 12u, 0x6cfdd2u);
        if (side == 0) {
            LO8(r->eax, NR8(eng + 0x8eacu));
            return r->eax & 0xffu;
        }
    }
    r->ecx = pl;
    NW32(sp - 12u, 0x6cfde8u);
    uint32_t side = NR8(pl + 0x27u);
    r->ecx = NR32(eng + (side == 1 ? 0xf58au : 0xf586u));
    r->eax = pl == r->ecx;
    return r->eax;
}

/* A move_to 0x6f09f0 call (thiscall, ret 0x14): the caller pushed its five words; ecx = the player. */
static inline uint32_t move_to(R *r, uint32_t ra)
{
    r->ecx = r->esi;
    return callx(r, f_006f09f0, ra, 0x14u);
}

/* The rule of 0x714f30 and 0x7150c0: the dword [engine + side * 6371 + 0x9766] (the side's team instructions)
 * and a bit. */
static inline uint32_t team_instr(uint32_t eng, uint32_t side) { return NR32(eng + side_x6371(side) + 0x9766u); }

/* The error stop of 0x71592b..0x71599a: 0x6ce110 found no player. It writes the message, shows the box and ends
 * the program (0x945934 is exit(-1)). */
static void defensive_no_player(R *r, uint32_t E)
{
    PUSH(r, E + 0x48u);
    PUSH(r, E + 0x148u);
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0xa16058u);
    callx(r, f_00944cff, 0x715946u, 0);
    r->esp += 0x14u;
    PUSH(r, 0x5418u);
    PUSH(r, E + 0x48u);
    PUSH(r, E + 0x148u);
    callx(r, f_0090d130, 0x715960u, 0);
    PUSH(r, r->eax);
    PUSH(r, 0x9870e8u);
    PUSH(r, 0xae24d0u);
    callx(r, f_00944c9f, 0x715970u, 0);
    PUSH(r, 0);
    PUSH(r, 0xae24d0u);
    PUSH(r, 0x9870e0u);
    callx(r, f_005e8290, 0x715981u, 0);
    r->esp += 0x24u;
    NW32(0xb67a34u, 0);
    callx(r, f_005cc7d0, 0x715993u, 0);
    callx(r, f_005a8f60, 0x715998u, 0);
    PUSH(r, 0xffffffffu);
    callx(r, f_00945934, 0x71599fu, 0);
    native_fatal(0x71599au, "exit(-1) returned");
}

/* ---- 0x714d40 MATCH_PLAYER::choose_defensive_off_ball_move (thiscall, the player in ecx, ret) ----
 * push ebp; ebp = esp; esp &= ~7; esp -= 0x238; push ebx, ebp, esi, edi; esi = this (0x714d40..0x714d51).
 * Frame (E = esp after the pushes): [E + 0x13] the flag of a set target, [E + 0x27] marking type bit 4,
 * [E + 0x14] and [E + 0x20] the target row and column (bytes, read as words), [E + 0x38] the position word,
 * [E + 0x3c] and [E + 0x40] the out words of 0x6c2a40 and later his column and row, [E + 0x18] and [E + 0x28] the
 * target cell of 0x6c2be0 and 0x715f50, [E + 0x2c] a float distance or a roll, [E + 0x30] a double factor, [E + 0x44]
 * a float; [E + 0x48] and [E + 0x148] the buffers of the error stop. */
uint32_t n_00714d40(uint32_t sp, uint32_t ra, uint32_t ecx)
{
    (void)ra;
    const uint32_t ebx0 = cpu.ebx, esi0 = cpu.esi, edi0 = cpu.edi, ebp0 = cpu.ebp;
    R rr = {cpu.eax, ecx, cpu.edx, cpu.ebx, cpu.esi, cpu.edi, sp, cpu.ebp};
    R *r = &rr;
    PUSH(r, r->ebp);                                   /* 0x714d40 push ebp */
    r->ebp = r->esp;
    r->esp = (r->esp & ~7u) - 0x238u;
    PUSH(r, r->ebx);
    PUSH(r, r->ebp);
    PUSH(r, r->esi);
    const uint32_t pl = r->ecx;
    r->esi = pl;
    PUSH(r, r->edi);
    const uint32_t E = r->esp;
    uint32_t eng;
    double st = 0;

    NW8(E + 0x13u, 0);
    r->eax = NR32(pl + 0x19eu);
    NW8(E + 0x27u, 0);
    if (NR8(r->eax + 0x8eaeu) != 0xffu) goto L_714dda;
    if (NR32(r->eax + 0xf57au) != pl) goto L_714dac;
    LO8(r->ebx, NR8(pl + 0x107u));                    /* 0x714d73 */
    PUSH(r, 0x14u);
    rnd(r, 0x714d80u, 0x14u);
    r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
    r->esp += 4u;
    r->eax += r->ecx;
    if (!r->eax) goto L_714dac;
    r->eax = NR32(pl + 0x19eu);                      /* 0x714d8a: chase the loose ball */
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0x100u);
    LO8(r->edx, NR8(r->eax + 0x8ea8u));
    LO8(r->eax, NR8(r->eax + 0x8ea7u));
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    goto L_715261;

L_714dac:
    r->ecx = NR32(pl + 0x19eu);
    r->eax = NR32(r->ecx + 0xf57au);
    if (r->eax) goto L_714dda;
    PUSH(r, pl);
    if (!(nearest_6cfda0(r, 0x714dc2u) & 0xffu)) goto L_714dda;
    r->eax = NR32(pl + 0x19eu);
    LO8(r->ecx, NR8(r->eax + 0x1c5u));
    if (!(r->ecx & 0xffu)) goto L_71524a;

L_714dda:
    {
        LO8(r->eax, NR8(pl + 0x19u));
        PUSH(r, r->eax);
        uint32_t side = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
        r->eax = side;
        r->edx = side * 3185u;
        r->ecx = side_x6371(side) + NR32(pl + 0x19eu) + 0x91e2u;
        r->eax = side_x6371(side);
        marking_type_5b57c0(r, 0x714e05u);
        if (r->eax & 4) NW8(E + 0x27u, 1);
    }
    r->ecx = NR32(pl + 0x19eu);                      /* 0x714e0e */
    NW16(pl + 0x198u, 0xffffu);
    PUSH(r, pl);
    LO8(r->edx, NR8(r->ecx + 0x8ea7u));
    LO8(r->eax, NR8(r->ecx + 0x8ea8u));
    NW8(E + 0x20u, r->edx);                            /* [esp + 0x24] */
    NW8(E + 0x14u, r->eax);                            /* [esp + 0x18] */
    pos_6c38c0(r, 0x714e37u);
    r->ecx = NR32(pl + 0x19eu);
    r->edi = r->eax;
    NW32(E + 0x38u, r->edi);
    if (NR8(r->ecx + 0x8ea9u) != 0xffu) goto L_714e87;
    if (NR8(r->ecx + 0x8eaeu) == 0xffu) goto L_714e87;
    r->edx = E + 0x40u;                              /* 0x714e55: a dead ball, to his place */
    r->eax = E + 0x3cu;
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    PUSH(r, pl);
    callx(r, f_006c2a40, 0x714e65u, 0xcu);
    r->ecx = NR32(E + 0x40u);
    r->edx = NR32(E + 0x3cu);
    PUSH(r, r->ecx);
    PUSH(r, r->edx);
    r->ecx = pl;
    NW16(pl + 0x198u, 0x68);
    callx(r, f_006f46b0, 0x714e7fu, 8u);
    goto done;

L_714e87:
    LO8(r->eax, NR8(pl + 0x27u));
    LO8(r->ebx, NR8(pl + 0x10au));
    r->ebp = 0x400u;
    if (r->eax & 0xffu) goto L_71502d;
    {                                                  /* 0x714e9d: side 0, step up to the offside line */
        uint32_t a = NR8(pl + 0x106u), c = NR8(pl + 0x105u);
        LO8(r->eax, a);
        LO8(r->ecx, c);
        PUSH(r, 0x19u);
        NW8(E + 0x12u, a);
        NW8(E + 0x1fu, c);
        rnd(r, 0x714eb8u, 0x19u);
        r->edx = (uint32_t)(int32_t)(int8_t)c;
        r->ecx = (uint32_t)(int32_t)(int8_t)a;
        r->edx *= r->ecx;
        r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->edx *= r->ecx;
        r->esp += 4u;
        if ((int32_t)r->edx <= (int32_t)r->eax) goto L_7151b4;
        r->edx = NR32(pl + 0x19eu);
        r->eax = NR32(r->edx + 0xf582u);
        if (!r->eax) goto L_7151b4;
        if ((r->edi & 0xffffu) == 1) goto L_7151b4;
        LO8(r->eax, NR8(pl + 0x103u));
        LO8(r->ecx, NR8(E + 0x14u));
        if ((int8_t)r->ecx <= (int8_t)r->eax) goto L_7151b4;
        if ((int8_t)r->eax >= 6) goto L_7151b4;
        r->eax = NR32(r->edx + 0xf59au);
        if (r->eax) LO8(r->eax, NR8(r->eax + 0x103u));
        else LO8(r->eax, 9);
        LO8(r->ebx, NR8(r->edx + 0x8eb0u));
        if ((int8_t)r->eax > (int8_t)r->ebx) goto L_7151b4;
        {
            uint32_t side = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
            r->ecx = side * 3185u;
            r->eax = side + r->edx;
            if (!(NR32(r->eax + r->ecx * 2u + 0x9766u) & r->ebp)) goto L_714f92;
        }
        r->eax = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x103u);
        r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->eax -= r->ecx;
        if ((int32_t)r->eax >= 2 || (int32_t)r->eax <= -2) goto L_714f92;
        LO8(r->eax, NR8(pl + 0x102u));               /* 0x714f63 */
        NW16(pl + 0x198u, 0x7a);
        LO8(r->edx, NR8(r->edx + 0x8eb0u));
        PUSH(r, 0);
        PUSH(r, 0);
        LO8(r->edx, r->edx + 2u);
        PUSH(r, 0xffffffffu);
        PUSH(r, r->edx);
        PUSH(r, r->eax);
        move_to(r, 0x714f8au);
        goto done;
    L_714f92:
        LO8(r->ecx, NR8(pl + 0x106u));
        LO8(r->ebx, NR8(pl + 0x10bu));
        PUSH(r, 0x64u);
        NW8(E + 0x12u, r->ecx);
        rnd(r, 0x714fa9u, 0x64u);
        r->edx = (uint32_t)(int32_t)(int8_t)NR8(E + 0x12u);
        r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->edx *= r->ecx;
        r->esp += 4u;
        if ((int32_t)r->edx <= (int32_t)r->eax) goto L_7151b4;
        r->eax = NR32(pl + 0x19eu);
        r->ecx = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x103u);
        r->edx = (uint32_t)(int32_t)(int8_t)NR8(r->eax + 0x8eb0u);
        r->ecx -= r->edx;
        if (r->ecx != 1) goto L_7151b4;
        r->ecx = NR32(r->eax + 0xf59au);
        if (r->ecx) LO8(r->ecx, NR8(r->ecx + 0x103u));
        else LO8(r->ecx, 9);
        r->ecx = (uint32_t)(int32_t)(int8_t)r->ecx + 1u;
        if ((int32_t)r->ecx > (int32_t)r->edx) goto L_7151b4;
        NW16(pl + 0x198u, 0x7a);                     /* 0x714ffe */
        LO8(r->edx, NR8(r->eax + 0x8eb0u));
        LO8(r->eax, NR8(pl + 0x102u));
        PUSH(r, 0);
        PUSH(r, 0);
        LO8(r->edx, r->edx + 2u);
        PUSH(r, 0xffffffffu);
        PUSH(r, r->edx);
        PUSH(r, r->eax);
        move_to(r, 0x715025u);
        goto done;
    }

L_71502d:
    {                                                  /* side 1, the same with the other line */
        uint32_t c = NR8(pl + 0x106u), d = NR8(pl + 0x105u);
        LO8(r->ecx, c);
        LO8(r->edx, d);
        PUSH(r, 0x19u);
        NW8(E + 0x1fu, c);
        NW8(E + 0x12u, d);
        rnd(r, 0x715048u, 0x19u);
        r->ecx = (uint32_t)(int32_t)(int8_t)d;
        r->edx = (uint32_t)(int32_t)(int8_t)c;
        r->ecx *= r->edx;
        r->edx = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->ecx *= r->edx;
        r->esp += 4u;
        if ((int32_t)r->ecx <= (int32_t)r->eax) goto L_7151b4;
        r->edx = NR32(pl + 0x19eu);
        r->eax = NR32(r->edx + 0xf582u);
        if (!r->eax) goto L_7151b4;
        if ((r->edi & 0xffffu) == 1) goto L_7151b4;
        LO8(r->eax, NR8(pl + 0x103u));
        LO8(r->ecx, NR8(E + 0x14u));
        if ((int8_t)r->ecx >= (int8_t)r->eax) goto L_7151b4;
        if ((int8_t)r->eax <= 5) goto L_7151b4;
        r->eax = NR32(r->edx + 0xf596u);
        if (r->eax) LO8(r->eax, NR8(r->eax + 0x103u));
        else r->eax |= 0xffu;
        LO8(r->ebx, NR8(r->edx + 0x8eafu));
        if ((int8_t)r->eax < (int8_t)r->ebx) goto L_7151b4;
        {
            uint32_t side = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
            r->ecx = side * 3185u;
            r->eax = side + r->edx;
            if (!(NR32(r->eax + r->ecx * 2u + 0x9766u) & r->ebp)) goto L_715122;
        }
        r->ecx = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x103u);
        r->eax = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->eax -= r->ecx;
        if ((int32_t)r->eax >= 2 || (int32_t)r->eax <= -2) goto L_715122;
        LO8(r->eax, NR8(pl + 0x102u));               /* 0x7150f3 */
        NW16(pl + 0x198u, 0x7a);
        LO8(r->edx, NR8(r->edx + 0x8eafu));
        PUSH(r, 0);
        PUSH(r, 0);
        LO8(r->edx, r->edx - 2u);
        PUSH(r, 0xffffffffu);
        PUSH(r, r->edx);
        PUSH(r, r->eax);
        move_to(r, 0x71511au);
        goto done;
    L_715122:
        LO8(r->ecx, NR8(pl + 0x106u));
        LO8(r->ebx, NR8(pl + 0x10bu));
        PUSH(r, 0x64u);
        NW8(E + 0x12u, r->ecx);
        rnd(r, 0x715139u, 0x64u);
        r->edx = (uint32_t)(int32_t)(int8_t)NR8(E + 0x12u);
        r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->edx *= r->ecx;
        r->esp += 4u;
        if ((int32_t)r->edx <= (int32_t)r->eax) goto L_7151b4;
        r->eax = NR32(pl + 0x19eu);
        r->ecx = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x103u);
        r->edx = (uint32_t)(int32_t)(int8_t)NR8(r->eax + 0x8eafu);
        r->ebx = r->edx - r->ecx;
        if (r->ebx != 1) goto L_7151b4;
        r->ecx = NR32(r->eax + 0xf596u);
        if (r->ecx) LO8(r->ecx, NR8(r->ecx + 0x103u));
        else r->ecx |= 0xffu;
        r->ecx = (uint32_t)(int32_t)(int8_t)r->ecx - 1u;
        if ((int32_t)r->ecx < (int32_t)r->edx) goto L_7151b4;
        NW16(pl + 0x198u, 0x7a);                     /* 0x715185 */
        LO8(r->edx, NR8(r->eax + 0x8eafu));
        LO8(r->eax, NR8(pl + 0x102u));
        PUSH(r, 0);
        PUSH(r, 0);
        LO8(r->edx, r->edx - 2u);
        PUSH(r, 0xffffffffu);
        PUSH(r, r->edx);
        PUSH(r, r->eax);
        move_to(r, 0x7151acu);
        goto done;
    }

L_7151b4:
    LO8(r->ecx, NR8(pl + 0x102u));
    LO8(r->edx, NR8(pl + 0x103u));
    NW8(E + 0x3cu, r->ecx);
    NW8(E + 0x40u, r->edx);
    r->ebp = 0x100u;
    if ((r->edi & 0xffffu) == 1) goto L_7153cf;
    r->ecx = NR32(pl + 0x19eu);
    if (NR8(r->ecx + 0x8eaeu) == 0xffu) goto L_71521c;
    r->eax = NR32(r->ecx + 0xf582u);
    if (!r->eax) goto L_7153cf;
    LO8(r->edx, NR8(pl + 0x27u));
    LO8(r->ebx, NR8(r->eax + 0x27u));
    if ((r->ebx & 0xffu) == (r->edx & 0xffu)) goto L_7153cf;
    LO8(r->eax, NR8(r->eax + 0x103u));
    LO8(r->edx, (r->edx & 0xffu) == 0);
    PUSH(r, r->eax);
    PUSH(r, r->edx);
    offside_rows_6c4180(r, 0x715214u);
    if ((int8_t)r->eax < 0) goto L_7153cf;
L_71521c:
    r->ecx = NR32(pl + 0x19eu);
    r->eax = NR32(r->ecx + 0xf57au);
    if (r->eax) {
        LO8(r->eax, NR8(r->eax + 0x27u));
        LO8(r->edx, NR8(pl + 0x27u));
        if ((r->eax & 0xffu) == (r->edx & 0xffu)) goto L_7153cf;
    }
    PUSH(r, pl);
    if (!(nearest_6cfda0(r, 0x715240u) & 0xffu)) goto L_715279;
    r->eax = NR32(pl + 0x19eu);
L_71524a:
    LO8(r->ecx, NR8(r->eax + 0x8ea8u));
    LO8(r->edx, NR8(r->eax + 0x8ea7u));
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0x100u);
    PUSH(r, r->ecx);
    PUSH(r, r->edx);
L_715261:
    move_to(r, 0x715268u);
    NW16(pl + 0x198u, 0x100);
    goto done;

L_715279:
    {
        static const uint32_t ra_pos[6] = {0x715289u, 0x7152a7u, 0x7152c2u, 0x7152e4u, 0x7152fcu, 0x715314u};
        uint32_t p[6];
        int hit = 0;
        for (int k = 0; k < 6; k++) {
            /* 0x715279..0x715318: the position flags 0x200, 0x100 (ebp), 0x400, then 8, 0x10, 0x20. */
            if (k == 3 && !hit) goto L_7153cf;
            if (k == 3) hit = 0;
            r->ecx = NR32(pl + 0x19eu);
            if (r->ecx) {
                PUSH(r, pl);
                pos_6c38c0(r, ra_pos[k]);
            } else
                r->eax = 0;
            p[k] = r->eax;
            if (k < 3) {
                static const uint32_t m[3] = {0x200u, 0, 0x400u};
                r->eax &= k == 1 ? r->ebp : m[k];
                if (r->eax & 0xffffu) {
                    hit = 1;
                    k = 2;                             /* to 0x7152d4 */
                }
            } else {
                static const uint32_t m[3] = {8u, 0x10u, 0x20u};
                if (r->eax & m[k - 3]) {
                    hit = 1;
                    break;
                }
            }
        }
        (void)p;
        if (!hit) goto L_7153cf;
    }
    {                                                  /* 0x715320: a run at the ball */
        r->ecx = NR32(pl + 0x19eu);
        LO8(r->ebx, NR8(pl + 0x10du));
        int32_t a = (int32_t)(int8_t)NR8(pl + 0x103u) - (int32_t)(int8_t)NR8(r->ecx + 0x8ea8u);
        int32_t s = a >> 31;
        a = (a ^ s) - s;
        r->ecx = (uint32_t)(int32_t)(int8_t)NR8(r->ecx + 0x8ea7u);
        r->edi = (uint32_t)(int32_t)(int8_t)a * 9u;
        int32_t b = (int32_t)(int8_t)NR8(pl + 0x102u) - (int32_t)r->ecx;
        s = b >> 31;
        b = (b ^ s) - s;
        r->eax = (uint32_t)b;
        r->edx = (uint32_t)(int32_t)(int8_t)b;
        r->edi += r->edx;
        float d = NRF32(r->edi * 4u + 0xa15e44u);
        NWF32(E + 0x2cu, d);
        uint32_t n = ftol(r, 0x715377u, (double)NRF32(pl + 0xddu));
        PUSH(r, n);
        rnd(r, 0x71537du, n);
        double v = (double)NRF32(E + 0x2cu) * (double)NRF32(0x96d784u);
        r->edi = r->eax;
        r->eax = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->edi += r->eax;
        n = ftol(r, 0x715393u, v);
        PUSH(r, n);
        rnd(r, 0x715399u, n);
        r->esp += 8u;
        if ((int32_t)r->edi <= (int32_t)r->eax) goto L_7153cf;
        r->eax = NR32(pl + 0x19eu);
        PUSH(r, 0);
        PUSH(r, 0);
        PUSH(r, r->ebp);
        LO8(r->ecx, NR8(r->eax + 0x8ea8u));
        LO8(r->edx, NR8(r->eax + 0x8ea7u));
        PUSH(r, r->ecx);
        PUSH(r, r->edx);
        move_to(r, 0x7153c0u);
        NW16(pl + 0x198u, r->ebp);
        goto done;
    }

L_7153cf:
    r->edi = NR32(pl + 0x1aau);                      /* the man he marks */
    if (!r->edi) goto L_71558d;
    LO8(r->ebx, NR8(pl + 0x27u));
    r->ecx = NR32(pl + 0x19eu);
    {
        uint32_t side = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->edx = side * 3185u;
        r->eax = side + r->ecx;
        if (!(NR8(r->eax + r->edx * 2u + 0x9767u) & 4)) goto L_715470;
    }
    r->eax = NR32(r->ecx + 0xf582u);
    if (!r->eax) goto L_715470;
    if (r->ebx & 0xffu) goto L_715438;
    LO8(r->eax, NR8(pl + 0x103u));
    if ((int8_t)r->eax >= 6) goto L_715438;
    r->edx = (uint32_t)(int32_t)(int8_t)NR8(E + 0x14u);
    r->eax = (uint32_t)(int32_t)(int8_t)r->eax;
    r->edx--;
    if ((int32_t)r->edx < (int32_t)r->eax) goto L_715470;
    LO8(r->edx, NR8(r->ecx + 0x8eafu));
    LO8(r->eax, NR8(r->edi + 0x103u));
    if ((int8_t)r->edx <= (int8_t)r->eax) goto L_715470;
L_715438:
    if ((r->ebx & 0xffu) != 1) goto L_71558d;
    LO8(r->eax, NR8(pl + 0x103u));
    if ((int8_t)r->eax <= 5) goto L_71558d;
    r->edx = (uint32_t)(int32_t)(int8_t)NR8(E + 0x14u);
    r->eax = (uint32_t)(int32_t)(int8_t)r->eax;
    r->edx++;
    if ((int32_t)r->edx > (int32_t)r->eax) goto L_715470;
    LO8(r->edx, NR8(r->ecx + 0x8eb0u));
    LO8(r->eax, NR8(r->edi + 0x103u));
    if ((int8_t)r->edx < (int8_t)r->eax) goto L_71558d;
L_715470:
    LO8(r->eax, NR8(r->edi + 0x19u));
    if ((r->eax & 0xffu) == 0xfbu) goto L_715583;
    if (!((int8_t)r->eax <= (int8_t)0xfc) && (int8_t)r->eax < 0) goto L_715583;
    LO8(r->eax, NR8(pl + 0x105u));
    if (!(r->eax & 0xffu)) goto L_7154c1;
    if (NR32(r->ecx + 0xf57au) != r->edi) goto L_7154c1;
    r->eax = NR32(E + 0x14u);                        /* 0x715499 */
    r->ecx = NR32(E + 0x20u);
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0xffffffffu);
    PUSH(r, r->eax);
    PUSH(r, r->ecx);
    r->ecx = pl;
    NW16(pl + 0x198u, 0x105);
    move_to(r, 0x7154b9u);
    goto done;
L_7154c1:
    NW16(pl + 0x198u, 0x105);
    LO8(r->eax, NR8(r->edi + 0x103u));
    LO8(r->edx, NR8(r->edi + 0x102u));
    NW8(E + 0x14u, r->eax);
    NW8(E + 0x20u, r->edx);
    r->edx = NR32(E + 0x14u);
    LO8(r->eax, (r->ebx & 0xffu) == 0);
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    if (half_6cb930(r, 0x7154eeu)) goto L_715564;
    LO8(r->eax, NR8(E + 0x27u));
    if (r->eax & 0xffu) goto L_715564;
    r->edi = NR32(pl + 0x1aau);
    PUSH(r, 0x15u);
    rnd(r, 0x715507u, 0x15u);
    NW32(E + 0x2cu, r->eax);
    r->esp += 4u;
    fcompare((double)(int32_t)NR32(E + 0x2cu), (double)NRF32(r->edi + 0xadu));
    r->eax = (r->eax & 0xffff0000u) | fstatus();
    if (fstatus() & 0x4100u) goto L_715564;
    LO8(r->eax, NR8(pl + 0x27u));                    /* 0x71551f: a step goal side of him */
    if (!(r->eax & 0xffu)) {
        LO8(r->ecx, NR8(E + 0x14u));
        if ((int8_t)r->ecx > 0) {
            LO8(r->eax, (r->ecx & 0xffu) - 1u);
            NW8(E + 0x14u, r->eax);
            goto L_715546;
        }
    }
    if ((r->eax & 0xffu) == 1) {
        LO8(r->eax, NR8(E + 0x14u));
        if ((int8_t)r->eax < 0xb) {
            LO8(r->eax, (r->eax & 0xffu) + 1u);
            NW8(E + 0x14u, r->eax);
        }
    }
L_715546:
    LO8(r->eax, NR8(E + 0x20u));
    if ((int8_t)r->eax <= 2 && (int8_t)r->eax < 8) {
        LO8(r->eax, (r->eax & 0xffu) + 1u);
        NW8(E + 0x20u, r->eax);
    } else if (!((int8_t)r->eax < 6) && !((int8_t)r->eax <= 0)) {
        LO8(r->eax, (r->eax & 0xffu) - 1u);
        NW8(E + 0x20u, r->eax);
    }
L_715564:
    r->ecx = NR32(E + 0x14u);
    r->edx = NR32(E + 0x20u);
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0xffffffffu);
    PUSH(r, r->ecx);
    PUSH(r, r->edx);
    move_to(r, 0x71557bu);
    goto done;

L_715583:
    NW32(pl + 0x1aau, 0);
L_71558d:
    r->ecx = NR32(pl + 0x19eu);
    eng = r->ecx;
    if (NR8(r->ecx + 0x8eaeu) == 0xffu) goto L_71584d;
    if (NR8(E + 0x38u) & 1) goto L_71584d;
    {                                                  /* 0x7155ab: his own side has the ball, back to his place? */
        uint32_t n = ftol(r, 0x7155bcu, (double)NRF32(pl + 0xe1u) + NRF64(0x968968u));
        PUSH(r, n);
        rnd(r, 0x7155c2u, n);
        r->esp += 4u;
        if (!r->eax) {
            st = NRF64(0x9689a0u);
            goto L_715672;
        }
        LO8(r->ebx, NR8(pl + 0x10du));
        PUSH(r, 0xau);
        NW32(E + 0x30u, 0);
        NW32(E + 0x34u, 0x3ff80000u);
        rnd(r, 0x7155f1u, 0xau);
        r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->esp += 4u;
        if ((int32_t)r->ecx > (int32_t)r->eax) {
            NW32(E + 0x30u, 0x1eb851ecu);
            NW32(E + 0x34u, 0x3fffeb85u);
        }
        LO8(r->eax, NR8(pl + 0x106u));
        if (!(r->eax & 0xffu)) NWF64(E + 0x30u, NRF64(E + 0x30u) * NRF64(0x968ee0u));
        LO8(r->eax, NR8(pl + 0x10au));
        if (!(r->eax & 0xffu)) NWF64(E + 0x30u, NRF64(E + 0x30u) * NRF64(0x968ee0u));
        NWF32(E + 0x44u, NRF32(pl + 0x1a2u));
        PUSH(r, 0x96u);
        rnd(r, 0x71564fu, 0x96u);
        r->eax += 0x1eu;
        r->esp += 4u;
        NW32(E + 0x2cu, r->eax);
        fcompare((double)(int32_t)r->eax, (double)NRF32(E + 0x44u));
        st = NRF64(E + 0x30u);
        fpu.top = (fpu.top - 1) & 7;                 /* fnstsw with st on the stack (0x715661 fld) */
        r->eax = (r->eax & 0xffff0000u) | fstatus();
        fpu.top = (fpu.top + 1) & 7;
        if (r->eax & 0x100u) st = st * NRF64(0x968ee0u);
    }
L_715672:
    {
        int32_t a = (int32_t)(int8_t)NR8(pl + 0x103u) - (int32_t)(int8_t)NR8(E + 0x14u);
        LO8(r->ebx, NR8(E + 0x20u));
        int32_t s = a >> 31;
        a = (a ^ s) - s;
        r->edx = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->ecx = (uint32_t)(int32_t)(int8_t)a * 9u;
        int32_t b = (int32_t)(int8_t)NR8(pl + 0x102u) - (int32_t)r->edx;
        s = b >> 31;
        b = (b ^ s) - s;
        r->edx = (uint32_t)s;
        r->eax = (uint32_t)(int32_t)(int8_t)b;
        r->ecx += r->eax;
        double d = (double)NRF32(r->ecx * 4u + 0xa15e44u);
        fcompare(d, st);                               /* 0x7156ac fcomp st(1) */
        fpu.top = (fpu.top - 1) & 7;
        r->eax = (r->eax & 0xffff0000u) | fstatus();
        fpu.top = (fpu.top + 1) & 7;
        if (!(r->eax & 0x100u)) goto L_71582e;
    }
    {                                                  /* 0x7156bb: too far from his target */
        uint32_t side = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
        LO8(r->ecx, NR8(pl + 0x19u));
        PUSH(r, r->ecx);
        r->edx = side_x6371(side);
        r->ecx = r->edx + NR32(pl + 0x19eu) + 0x91e2u;
        r->eax = NR32(pl + 0x19eu);
        instructions_5b5270(r, 0x7156e6u);
        r->eax &= 0x8000u;
        r->ecx = 0;
        if (r->eax) goto L_71581a;
        LO8(r->ecx, NR8(pl + 0x19u));
        PUSH(r, r->ecx);
        r->edx = side_x6371(side);
        r->ecx = r->edx + NR32(pl + 0x19eu) + 0x91e2u;
        r->eax = NR32(pl + 0x19eu);
        instructions_5b5270(r, 0x715720u);
        r->eax &= 0x2000u;
        r->ecx = 0;
        if (r->eax) {
            r->ecx = NR32(pl + 0x19eu);
            r->edx = side * 3185u;
            r->eax = side * 6371u;
            if (NR32(r->eax + r->ecx + 0x9766u) & r->ebp) goto L_71581a;
        }
        r->ecx = NR32(pl + 0x19eu);                  /* 0x715753 */
        r->edx = side * 3185u;
        r->eax = side + r->ecx;
        if (NR32(r->eax + r->edx * 2u + 0x9766u) & 0x4000u) goto L_71581a;
        if (r->ecx) {
            PUSH(r, pl);
            pos_6c38c0(r, 0x715788u);
        } else
            r->eax = 0;
        if (r->eax & 2) goto L_7157fb;
        r->ecx = NR32(pl + 0x19eu);
        if (r->ecx) {
            PUSH(r, pl);
            pos_6c38c0(r, 0x7157a0u);
        } else
            r->eax = 0;
        if (r->eax & 4) goto L_7157fb;
        LO8(r->eax, NR8(pl + 0x27u));                /* 0x7157a8 */
        uint32_t z = (r->eax & 0xffu) == 0;
        r->eax = NR32(pl + 0x19eu);
        LO8(r->ecx, z);
        r->edx = z;
        r->ecx = (uint32_t)(int32_t)(int8_t)NR8(r->edx + r->eax + 0x8d46u);
        PUSH(r, r->ecx);
        rnd(r, 0x7157c7u, r->ecx);
        PUSH(r, 0x19u);
        r->edi = r->eax;
        rnd(r, 0x7157d0u, 0x19u);
        r->esp += 8u;
        if ((int32_t)r->edi <= (int32_t)r->eax) goto L_7157fb;
        r->ecx = NR32(pl + 0x19eu);
        PUSH(r, pl);
        callx(r, f_006cd5f0, 0x7157e3u, 4u);
        if (r->eax & 0xffu) goto L_7157fb;
        LO8(r->edx, NR8(E + 0x14u));
        NW8(E + 0x18u, r->ebx);
        LO8(r->ebx, 1);
        NW8(E + 0x28u, r->edx);
        NW8(E + 0x13u, r->ebx);
        goto L_715873;
    }
L_7157fb:
    r->eax = E + 0x28u;
    PUSH(r, 1);
    r->ecx = E + 0x18u;
    PUSH(r, r->eax);
    PUSH(r, r->ecx);
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, pl);
    callx(r, f_006c2be0, 0x715813u, 0x10u);
    r->edx = NR32(E + 0x18u);
    PUSH(r, r->edx);
    goto L_715864;
L_71581a:
    LO8(r->eax, NR8(E + 0x14u));
    NW8(E + 0x18u, r->ebx);
    LO8(r->ebx, 1);
    NW8(E + 0x28u, r->eax);
    NW8(E + 0x13u, r->ebx);
    goto L_715873;
L_71582e:
    r->ecx = E + 0x28u;
    PUSH(r, 1);
    r->edx = E + 0x18u;
    PUSH(r, r->ecx);
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, r->edx);
    PUSH(r, pl);
    callx(r, f_006c2be0, 0x715846u, 0x10u);
    r->eax = NR32(E + 0x18u);
    PUSH(r, r->eax);
    goto L_715864;
L_71584d:
    r->edx = E + 0x28u;
    PUSH(r, 1);
    r->eax = E + 0x18u;
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    PUSH(r, pl);
    callx(r, f_006c2be0, 0x71585fu, 0x10u);
    r->ecx = NR32(E + 0x18u);
    PUSH(r, r->ecx);
L_715864:
    r->ecx = pl;
    bias_715f50(r, 0x71586bu);
    LO8(r->ebx, NR8(E + 0x13u));
    NW8(E + 0x18u, r->eax);

L_715873:
    if (NR16(E + 0x38u) == 1) goto L_7159d4;
    r->ecx = NR32(pl + 0x19eu);
    r->edi = NR32(E + 0x20u);
    r->ebp = NR32(E + 0x14u);
    if (NR8(r->ecx + 0x8eaeu) == 0xffu) goto L_7158ba;
    LO8(r->edx, NR8(pl + 0x27u));
    LO8(r->eax, NR8(pl + 0x102u));
    {
        int8_t x = (int8_t)r->eax, y;
        if ((r->edx & 0xffu) == 1) {
            if (x < 2 || x > 6) goto L_7158ba;
            LO8(r->eax, NR8(pl + 0x103u));
            y = (int8_t)r->eax;
            if (y < 0xa) goto L_7158ba;
            if (!(y <= 0xb)) goto L_7158ba;
        } else {
            if (x < 2 || x > 6) goto L_7158ba;
            LO8(r->eax, NR8(pl + 0x103u));
            y = (int8_t)r->eax;
            if (y < 0 || y > 1) goto L_7158ba;
        }
    }
    PUSH(r, r->ebp);                                   /* 0x71590c: in the box: is the keeper there? */
    PUSH(r, r->edi);
    PUSH(r, r->edx);
    if (!box_6cb960(r, 0x715914u)) goto L_7158ba;
    LO8(r->edx, NR8(pl + 0x27u));
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, r->edx);
    callx(r, f_006ce110, 0x715927u, 4u);
    if (!r->eax) defensive_no_player(r, E);
    if ((int8_t)NR8(r->eax + 0x2bu) <= 1) goto L_7158ba;
    LO8(r->ecx, NR8(pl + 0x27u));                    /* 0x7159a9 */
    PUSH(r, 0);
    LO8(r->ecx, (r->ecx & 0xffu) ? 0xffu : 0);
    PUSH(r, 0);
    r->ecx &= 0xbu;
    PUSH(r, 0xffffffffu);
    PUSH(r, r->ecx);
    PUSH(r, 4);
    move_to(r, 0x7159c3u);
    NW16(pl + 0x198u, 0x78);
    goto done;

L_7158ba:
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, pl);
    CALL_SET(r, 006c4130, 0x7158c6u, pl);                 /* A1's get_offside_margin */
    r->esp += 4u;
    if ((int8_t)r->eax < 0) goto L_715c08;
    LO8(r->eax, NR8(pl + 0x107u));
    if (!(r->eax & 0xffu)) goto L_715c08;
    PUSH(r, 0);
    r->ecx = pl;
    callx(r, f_006f5b80, 0x7158e5u, 4u);
    NW16(pl + 0x198u, 0x6b);
    goto done;

L_7159d4:
    LO8(r->edx, NR8(pl + 0x102u));
    LO8(r->eax, NR8(E + 0x20u));
    if ((r->eax & 0xffu) != (r->edx & 0xffu)) goto L_715a80;
    LO8(r->ecx, NR8(pl + 0x103u));
    LO8(r->ebx, NR8(E + 0x14u));
    if ((r->ebx & 0xffu) != (r->ecx & 0xffu)) goto L_715a84;
    r->eax = NR32(pl + 0x19eu);                      /* 0x7159f8: the goalkeeper on his cell takes the ball */
    if (NR8(r->eax + 0x8eaeu) != 0xffu) goto done;
    if ((int8_t)NR8(r->eax + 0x8ea9u) >= 5) goto done;
    LO8(r->ebx, NR8(r->eax + 0x1c5u));
    if (r->ebx & 0xffu) goto done;
    LO8(r->eax, NR8(pl + 0x27u));
    LO8(r->eax, (r->eax & 0xffu) != 0);
    r->eax = (r->eax - 1u) & 0xbu;
    PUSH(r, r->eax);
    PUSH(r, 4);
    PUSH(r, r->ecx);
    PUSH(r, r->edx);
    r->ecx = pl;
    callx(r, f_006f4920, 0x715a3eu, 0x10u);
    LO8(r->ecx, NR8(pl + 0x27u));
    LO8(r->edx, NR8(pl + 0x2eu));
    r->eax = NR32(pl + 0x19eu);
    PUSH(r, 0);
    PUSH(r, 0xffffffffu);
    PUSH(r, 0xffffffffu);
    PUSH(r, r->ecx);
    r->ecx = NR32(r->eax + 0x8f7au);
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    PUSH(r, 0x1f46u);
    callx(r, f_006d6f70, 0x715a63u, 0x1cu);
    r->ecx = pl;
    callx(r, f_006f0630, 0x715a6au, 0);
    NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) + 4u));
    NW16(pl + 0x198u, 0x103);
    goto done;

L_715a80:
    LO8(r->ebx, NR8(E + 0x14u));
L_715a84:
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, pl);
    if (!(nearest_6cfda0(r, 0x715a90u) & 0xffu)) goto L_715bf4;
    {
        int32_t a = (int32_t)(int8_t)NR8(pl + 0x103u) - (int32_t)(int8_t)r->ebx;
        int32_t s = a >> 31;
        a = (a ^ s) - s;
        r->edx = (uint32_t)(int32_t)(int8_t)NR8(E + 0x20u);
        r->ecx = (uint32_t)(int32_t)(int8_t)a * 9u;
        int32_t b = (int32_t)(int8_t)NR8(pl + 0x102u) - (int32_t)r->edx;
        s = b >> 31;
        b = (b ^ s) - s;
        r->edx = (uint32_t)s;
        r->eax = (uint32_t)(int32_t)(int8_t)b;
        r->ecx += r->eax;
        fcompare((double)NRF32(r->ecx * 4u + 0xa15e44u), NRF64(0x968940u));
        r->eax = (r->eax & 0xffff0000u) | fstatus();
        if (!(r->eax & 0x4100u)) goto L_715bf4;
    }
    r->edi = NR32(E + 0x14u);
    r->ebp = NR32(E + 0x20u);
    LO8(r->ecx, NR8(pl + 0x27u));
    PUSH(r, r->edi);
    PUSH(r, r->ebp);
    PUSH(r, r->ecx);
    r->ecx = NR32(pl + 0x19eu);
    if (!box_6cb960(r, 0x715af8u)) goto L_715b42;
    r->edx = NR32(pl + 0x19eu);
    if (NR8(r->edx + 0x8eaeu) != 0xffu) {
        LO8(r->eax, NR8(pl + 0x106u));
        if (r->eax & 0xffu) goto L_715b42;
        LO8(r->eax, NR8(pl + 0x10au));
        if (r->eax & 0xffu) goto L_715b42;
    }
    PUSH(r, 0);                                        /* 0x715b1f */
    PUSH(r, 0);
    PUSH(r, 0x100u);
    PUSH(r, r->edi);
    PUSH(r, r->ebp);
    r->ecx = pl;
    NW16(pl + 0x198u, 0x103);
    move_to(r, 0x715b3au);
    goto done;
L_715b42:
    r->ecx = NR32(pl + 0x19eu);
    if (NR8(r->ecx + 0x8eaeu) != 0xffu) goto L_715bcc;
    LO8(r->eax, NR8(pl + 0x27u));
    PUSH(r, 1);
    PUSH(r, r->edi);
    PUSH(r, r->ebp);
    LO8(r->eax, (r->eax & 0xffu) == 0);
    PUSH(r, r->eax);
    {
        double v = callx_f(r, f_006c3950, 0x715b63u, 0x10u);
        fcompare(v, NRF64(0x968e18u));
        r->eax = (r->eax & 0xffff0000u) | fstatus();
        if (r->eax & 0x4100u) {
            LO8(r->eax, NR8(pl + 0x106u));
            if (r->eax & 0xffu) goto L_715bcc;
            LO8(r->eax, NR8(pl + 0x10au));
            if (r->eax & 0xffu) goto L_715bcc;
        }
    }
    LO8(r->eax, NR8(E + 0x20u));                     /* 0x715b84 */
    if ((int8_t)r->eax < 0 || (int8_t)r->eax >= 9) goto done;
    if ((int8_t)r->ebx < 0 || (int8_t)r->ebx >= 0xc) goto done;
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0x100u);
    PUSH(r, r->edi);
    PUSH(r, r->ebp);
    r->ecx = pl;
    NW16(pl + 0x198u, 0x103);
    move_to(r, 0x715bc4u);
    goto done;
L_715bcc:
    r->ecx = NR32(E + 0x28u);
    r->edx = NR32(E + 0x18u);
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0xffffffffu);
    PUSH(r, r->ecx);
    PUSH(r, r->edx);
    r->ecx = pl;
    NW16(pl + 0x198u, 0x71);
    move_to(r, 0x715becu);
    goto done;
L_715bf4:
    PUSH(r, 0);
    PUSH(r, 0);
    NW16(pl + 0x198u, 0x71);
    PUSH(r, 0xffffffffu);
    goto L_715f0e;

L_715c08:
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, pl);
    if (!(nearest_6cfda0(r, 0x715c14u) & 0xffu)) goto L_715e0c;
    r->ecx = NR32(pl + 0x19eu);
    LO8(r->edx, NR8(r->ecx + 0x8eaeu));
    {
        int dead = (r->edx & 0xffu) == 0xffu;
        uint32_t side = NR8(pl + 0x27u);
        int8_t row = (int8_t)NR8(pl + 0x103u);
        LO8(r->eax, side);
        if (dead) {
            if (side == 1 && row >= 6) goto L_715ca6;
            if (side == 0 && row < 6) goto L_715ca6;
            if (side == 1 && row >= 6) goto L_715c6c;
            if (side != 0) goto L_715c76;
            if (row >= 6) goto L_715c76;
        }
    }
L_715c6c:
    LO8(r->eax, NR8(pl + 0x10du));
    if (r->eax & 0xffu) goto L_715ca6;
L_715c76:
    LO8(r->eax, NR8(pl + 0x10du));
    if (!(r->eax & 0xffu)) goto L_715e0c;
    r->edx = NR32(E + 0x28u);
    r->eax = NR32(E + 0x18u);
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    PUSH(r, r->ebp);
    PUSH(r, r->edi);
    {
        double v = callx_f(r, f_006cc4e0, 0x715c95u, 0x10u);
        fcompare(v, (double)NRF32(0x9689a8u));
        r->eax = (r->eax & 0xffff0000u) | fstatus();
        if (!(r->eax & 0x100u)) goto L_715e0c;
    }
L_715ca6:
    LO8(r->eax, NR8(E + 0x20u));
    if ((int8_t)r->eax < 0 || (int8_t)r->eax >= 9) goto L_715df3;
    LO8(r->edx, NR8(E + 0x14u));
    if ((int8_t)r->edx < 0 || (int8_t)r->edx >= 0xc) goto L_715df3;
    LO8(r->ecx, NR8(pl + 0x102u));
    if ((r->eax & 0xffu) != (r->ecx & 0xffu)) goto L_715dd0;
    LO8(r->eax, NR8(pl + 0x103u));
    if ((r->edx & 0xffu) != (r->eax & 0xffu)) goto L_715dd0;
    r->edx = NR32(pl + 0x19eu);                      /* 0x715ceb: on the ball's cell, take it */
    if (NR8(r->edx + 0x8eaeu) != 0xffu) goto L_715edd;
    if ((int8_t)NR8(r->edx + 0x8ea9u) >= 5) goto L_715edd;
    LO8(r->ebx, NR8(r->edx + 0x1c5u));
    if (r->ebx & 0xffu) goto L_715edd;
    LO8(r->edx, NR8(pl + 0x27u));
    NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) + 4u));
    LO8(r->edx, (r->edx & 0xffu) != 0);
    r->edx--;
    NW16(pl + 0x198u, 0x100);
    r->edx &= 0xbu;
    PUSH(r, r->edx);
    PUSH(r, 4);
    PUSH(r, r->eax);
    PUSH(r, r->ecx);
    r->ecx = pl;
    callx(r, f_006f4920, 0x715d3fu, 0x10u);
    r->eax = NR32(pl + 0x19eu);
    LO8(r->ebx, NR8(pl + 0x103u));
    LO8(r->edx, NR8(pl + 0x27u));
    LO8(r->ecx, NR8(r->eax + 0x1cdu));
    {
        int big = 0;
        if (r->ecx & 0xffu) {
            if (!(r->edx & 0xffu) && (int8_t)r->ebx >= 0xa) {
                LO8(r->ebx, NR8(pl + 0x102u));
                if (!((int8_t)r->ebx > 5) && (int8_t)r->ebx >= 3) big = 1;
            }
            if (!big && (r->edx & 0xffu) == 1 && !((int8_t)NR8(pl + 0x103u) > (int8_t)r->edx)) {
                LO8(r->ecx, NR8(pl + 0x102u));
                if (!((int8_t)r->ecx > 5) && !((int8_t)r->ecx < 3)) big = 1;
            }
        }
        PUSH(r, 0);
        PUSH(r, 0xffffffffu);
        PUSH(r, 0xffffffffu);
        PUSH(r, r->edx);
        if (big) {                                     /* 0x715d92 */
            LO8(r->ecx, NR8(pl + 0x2eu));
            PUSH(r, r->ecx);
            PUSH(r, r->eax);
            PUSH(r, 0x2113u);
        } else {                                       /* 0x715da5 */
            LO8(r->edx, NR8(pl + 0x2eu));
            PUSH(r, r->edx);
            PUSH(r, r->eax);
            PUSH(r, 0x1f46u);
        }
    }
    r->ecx = NR32(r->eax + 0x8f7au);
    callx(r, f_006d6f70, 0x715dc1u, 0x1cu);
    r->ecx = pl;
    callx(r, f_006f0630, 0x715dc8u, 0);
    goto done;
L_715dd0:
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0x100u);
    PUSH(r, r->ebp);
    PUSH(r, r->edi);
    r->ecx = pl;
    NW16(pl + 0x198u, 0x100);
    move_to(r, 0x715debu);
    goto done;
L_715df3:
    r->ebx = (r->ebx & 0xffu) ? 0x100u : 0x68u;       /* neg bl, sbb ebx, ebx, and 0x98, add 0x68 */
    NW16(pl + 0x198u, r->ebx);
    goto L_715f05;

L_715e0c:
    LO8(r->ebx, NR8(pl + 0x27u));
    LO8(r->edx, NR8(pl + 0x102u));
    {
        int8_t x = (int8_t)r->edx;
        if ((r->ebx & 0xffu) == 1) {
            if (x < 2 || x > 6) goto L_715e34;
            LO8(r->ecx, NR8(pl + 0x103u));
            if ((int8_t)r->ecx < 0xa) goto L_715e34;
            if ((int8_t)r->ecx <= 0xb) goto L_715e88;
            goto L_715e34;
        }
        if (x < 2 || x > 6) goto L_715e34;
        LO8(r->ecx, NR8(pl + 0x103u));
        if ((int8_t)r->ecx < 0 || (int8_t)r->ecx > 1) goto L_715e34;
    }
L_715e88:
    r->eax = (uint32_t)(int32_t)(int8_t)r->edx;
    r->ecx = (uint32_t)(int32_t)(int8_t)r->ecx;
    r->eax = r->ecx + r->eax * 12u;
    r->ecx = NR32(pl + 0x19eu);
    r->eax = r->eax * 90u;
    LO8(r->ebx, (r->ebx & 0xffu) == 0);
    r->edi = (uint32_t)(int32_t)(int8_t)r->ebx + r->ecx;
    LO8(r->ebx, NR8(r->edi + r->eax + 0x21b6u));
    if (!(r->ebx & 0xffu)) goto L_715e34;
    r->edi = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u) + r->ecx;
    if (NR8(r->edi + r->eax + 0x21b6u) != 1) goto L_715e34;
    LO8(r->eax, NR8(pl + 0x10au));
    if (!(r->eax & 0xffu)) goto L_715e34;
L_715edd:
    NW16(pl + 0x198u, 0x104);
    goto done;
L_715e34:
    if (NR8(E + 0x18u) != (r->edx & 0xffu)) goto L_715eee;
    LO8(r->edx, NR8(E + 0x28u));
    LO8(r->eax, NR8(pl + 0x103u));
    if ((r->edx & 0xffu) != (r->eax & 0xffu)) goto L_715eee;
    r->eax = NR8(E + 0x13u) ? 0x100u : 0x76u;         /* 0x715e50 */
    NW16(pl + 0x198u, r->eax);
    goto done;
L_715eee:
    r->eax = NR8(E + 0x13u) ? 0x100u : 0x68u;
    NW16(pl + 0x198u, r->eax);
L_715f05:
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0x100u);
L_715f0e:
    r->eax = NR32(r->esp + 0x34u);
    r->ecx = NR32(r->esp + 0x24u);
    PUSH(r, r->eax);
    PUSH(r, r->ecx);
    move_to(r, 0x715f1fu);
done:
    cpu.ebx = ebx0;
    cpu.esi = esi0;
    cpu.edi = edi0;
    cpu.ebp = ebp0;
    cpu.ecx = r->ecx;
    cpu.edx = r->edx;
    (void)eng;
    return r->eax;
}

/* ---- 0x715f50 MATCH_PLAYER::bias_target_column (thiscall, the player, the column byte, ret 4) ----
 * The caller pushed the column at esp. push esi, esi = this (0x715f50). The goalkeeper flag (position & 1,
 * 0x715f67): the column. push ebx; bl = his rating +0x10a; random(0x15) at or below bl * 2: the column (0x715f73..
 * 0x7160c2). Else bl = the base: when the position has no flag 0x80 and random([data + 0x18]) beats
 * random(0x29), the wing column (side 1: 7, side 0: 1, 0x715fc7); else the column. Then the flags 0x200, 0x100,
 * 0x400: when none is set and random([data + 0x19]) beats random(0x29), bl += 4, else bl += the column
 * (0x715fd9..0x716055). Then flag 0x800: when not set and random([data + 0x17]) beats random(0x29), bl += 7 for
 * side 0 or 1 for side 1 (0x716094), else bl += the column. Gives the signed bl / 3 (0x7160a9..0x7160bd: imul
 * 0x55555556, the high word plus its sign bit). [this + 0x6d] is his player data. */
static uint32_t bias_715f50(R *r, uint32_t ra)
{
    const uint32_t arg = NR8(r->esp);
    R t = *r;
    t.esp = r->esp - 4u;
    NW32(t.esp, ra);
    PUSH(&t, t.esi);                                   /* 0x715f50 push esi */
    const uint32_t pl = t.ecx;
    t.esi = pl;
    t.ecx = NR32(pl + 0x19eu);
    pos_or0(&t, 0x715f63u);
    if (t.eax & 1) {
        LO8(t.eax, arg);                               /* 0x715f6b */
        goto out;
    }
    PUSH(&t, t.ebx);                                   /* 0x715f73 */
    LO8(t.ebx, NR8(pl + 0x10au));
    PUSH(&t, 0x15u);
    rnd(&t, 0x715f81u, 0x15u);
    t.ecx = (uint32_t)(int32_t)(int8_t)t.ebx << 1;
    t.esp += 4u;
    if ((int32_t)t.ecx >= (int32_t)t.eax) {
        LO8(t.eax, arg);                               /* 0x7160c2 */
        goto out;
    }
    t.ecx = NR32(pl + 0x19eu);
    pos_or0(&t, 0x715fa1u);
    {
        uint32_t f80 = t.eax & 0x80u;
        PUSH(&t, t.edi);                               /* 0x715fa7 push edi */
        if (!f80) {
            t.edx = NR32(pl + 0x6du);
            t.eax = (uint32_t)(int32_t)(int8_t)NR8(t.edx + 0x18u);
            PUSH(&t, t.eax);
            rnd(&t, 0x715fb7u, t.eax);
            PUSH(&t, 0x29u);
            t.edi = t.eax;
            rnd(&t, 0x715fc0u, 0x29u);
            t.esp += 8u;
            if ((int32_t)t.edi > (int32_t)t.eax) {
                LO8(t.ebx, NR8(pl + 0x27u) ? 7u : 1u);
                goto L_715fd9;
            }
        }
        LO8(t.ebx, arg);                               /* 0x715fd5 */
    }
L_715fd9:
    {
        static const uint32_t m[3] = {0x200u, 0x100u, 0x400u};
        static const uint32_t ra3[3] = {0x715fe9u, 0x716007u, 0x716025u};
        int hit = 0;
        for (int k = 0; k < 3 && !hit; k++) {
            t.ecx = NR32(pl + 0x19eu);
            pos_or0(&t, ra3[k]);
            t.eax &= m[k];
            hit = (t.eax & 0xffffu) != 0;
        }
        if (!hit) {
            t.ecx = NR32(pl + 0x6du);                /* 0x716033 */
            t.edx = (uint32_t)(int32_t)(int8_t)NR8(t.ecx + 0x19u);
            PUSH(&t, t.edx);
            rnd(&t, 0x716040u, t.edx);
            PUSH(&t, 0x29u);
            t.edi = t.eax;
            rnd(&t, 0x716049u, 0x29u);
            t.esp += 8u;
            if ((int32_t)t.edi > (int32_t)t.eax)
                LO8(t.ebx, (t.ebx & 0xffu) + 4u);
            else
                LO8(t.ebx, (t.ebx & 0xffu) + arg);
        } else
            LO8(t.ebx, (t.ebx & 0xffu) + arg);
    }
    t.ecx = NR32(pl + 0x19eu);                       /* 0x716059 */
    pos_or0(&t, 0x716069u);
    t.eax &= 0x800u;
    if (t.eax & 0xffffu)
        LO8(t.ebx, (t.ebx & 0xffu) + arg);
    else {
        t.eax = NR32(pl + 0x6du);
        t.ecx = (uint32_t)(int32_t)(int8_t)NR8(t.eax + 0x17u);
        PUSH(&t, t.ecx);
        rnd(&t, 0x716084u, t.ecx);
        PUSH(&t, 0x29u);
        t.edi = t.eax;
        rnd(&t, 0x71608du, 0x29u);
        t.esp += 8u;
        if ((int32_t)t.edi > (int32_t)t.eax) {
            LO8(t.edx, NR8(pl + 0x27u) ? 1u : 7u);
            LO8(t.ebx, (t.ebx & 0xffu) + (t.edx & 0xffu));
        } else
            LO8(t.ebx, (t.ebx & 0xffu) + arg);
    }
    {
        int32_t c = (int32_t)(int8_t)t.ebx;          /* 0x7160a9 */
        int64_t p = (int64_t)c * 0x55555556ll;
        t.edx = (uint32_t)((uint64_t)p >> 32);
        t.ecx = t.edx >> 31;
        t.eax = t.edx + t.ecx;
    }
out:
    r->eax = t.eax;
    r->ecx = t.ecx;
    r->edx = t.edx;
    r->esp += 4u;                                      /* ret 4 */
    return r->eax;
}

/* ======== MATCH_PLAYER::choose_attacking_off_ball_move 0x713fc0 ======== */

NATIVE_IMPL(00713fc0);

void f_006bce80(void);
void f_006cb700(void);

/* The checks of 0x714442..0x714643 on the ball cell (bytes al = the column [engine + 0x8ea7], cl = the row
 * [engine + 0x8ea8]): 1 when the ball is in the box at the end of the side's flag (0x6cb960 written out: column 2
 * to 6 and row 10 to 11 for dl 0, row 0 to 1 for dl 1). The jumps differ per copy and stay in the caller. */
static inline int ball_in_box(uint32_t side, int8_t col, int8_t row)
{
    if (col < 2 || col > 6) return 0;
    return side == 0 ? row >= 0xa && row <= 0xb : row >= 0 && row <= 1;
}


/* The chance to make a run of 0x714187..0x7141f7 and 0x7142e8..0x714358: p = the position word (al & 0x40 the
 * target man flag), the float (1 - word [this + 0x35] * [0x96a600]) * (+0x101 * +0x107) at [E + 0x28], and
 * random(p ? 20 : 50) below it. v selects the registers of the copy (0 for 0x714187, 1 for 0x7142e8). */
static int run_chance(R *r, uint32_t E, int v, uint32_t ra_pos, uint32_t ra_rnd)
{
    uint32_t pl = r->esi;
    r->ecx = NR32(pl + 0x19eu);
    LO8(r->ebx, NR8(pl + 0x107u));
    pos_or0(r, ra_pos);
    uint32_t w = (uint32_t)(int32_t)(int16_t)NR16(pl + 0x35u), n = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x101u);
    uint32_t b = (uint32_t)(int32_t)(int8_t)r->ebx;
    NW32(E + 0x10u, w);
    LO8(r->eax, r->eax & 0x40u);
    double st = (double)(int32_t)w;
    st = st * NRF64(0x96a600u);
    uint32_t prod = n * b;
    if (v == 0) {                                      /* 0x7141a1: ecx word, edx count; imul edx, ecx */
        r->ecx = b;
        r->edx = prod;
    } else {                                           /* 0x714302: edx word, ecx count; imul ecx, edx */
        r->edx = b;
        r->ecx = prod;
    }
    st = NRF64(0x968e18u) - st;                        /* fsubr */
    NW32(E + 0x10u, prod);
    st = st * (double)(int32_t)prod;                   /* fimul */
    r->eax = ((r->eax & 0xffu) ? 0xffffffe2u : 0) + 0x32u;   /* neg al, sbb, and al 0xe2, add 0x32 */
    PUSH(r, r->eax);
    NWF32(E + 0x28u, (float)st);
    uint32_t a = rnd(r, ra_rnd, r->eax);
    NW32(E + 0x10u, a);
    r->esp += 4u;
    fcompare((double)(int32_t)NR32(E + 0x10u), (double)NRF32(E + 0x28u));
    r->eax = (r->eax & 0xffff0000u) | fstatus();
    return (r->eax & 0x100u) != 0;                     /* test ah, 1: the roll below */
}

/* 0x6bce80 CM3_MATCH_ENGINE::choose_move_cell (pl, &col, &row, kind) on the engine; the caller has pushed
 * nothing yet. Pushes kind, &[E + 0x18], &[E + 0x14], pl. Gives al. */
static inline uint32_t move_cell(R *r, uint32_t E, uint32_t kind, uint32_t ra)
{
    PUSH(r, kind);
    PUSH(r, E + 0x18u);
    PUSH(r, E + 0x14u);
    PUSH(r, r->esi);
    r->ecx = NR32(r->esi + 0x19eu);
    callx(r, f_006bce80, ra, 0x10u);
    return r->eax & 0xffu;
}

/* move_to(x, y, -1, 0, 0) with the action code at +0x198. */
static inline void move_code(R *r, uint32_t x, uint32_t y, uint32_t code, uint32_t ra)
{
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0xffffffffu);
    PUSH(r, y);
    PUSH(r, x);
    r->ecx = r->esi;
    NW16(r->esi + 0x198u, code);
    move_to(r, ra);
}

/* ---- 0x713fc0 MATCH_PLAYER::choose_attacking_off_ball_move (thiscall, the player in ecx, one word, ret 4) ----
 * sub esp, 0x224; push ebx, esi, edi; esi = this (0x713fc0..0x713fca). Frame (E = esp after the pushes): [E + 0xf]
 * the range of a roll, [E + 0x10] a word (the position, the rolls), [E + 0x14] and [E + 0x18] the cell of
 * 0x6bce80 and 0x6c2a40, [E + 0x1c] and [E + 0x20] the target row and column, [E + 0x27] marking type bit 4,
 * [E + 0x28] a float or the marked man's column, [E + 0x2c] his row, [E + 0x30] and [E + 0x130] the buffers of the
 * error report. The word argument is not read. */
uint32_t n_00713fc0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    (void)ra;
    (void)a1;
    const uint32_t ebx0 = cpu.ebx, esi0 = cpu.esi, edi0 = cpu.edi;
    R rr = {cpu.eax, ecx, cpu.edx, cpu.ebx, cpu.esi, cpu.edi, sp - 0x224u, cpu.ebp};
    R *r = &rr;
    PUSH(r, r->ebx);
    PUSH(r, r->esi);
    const uint32_t pl = r->ecx;
    r->esi = pl;
    PUSH(r, r->edi);
    const uint32_t E = r->esp;
    uint32_t eng;

    NW8(E + 0x27u, 0);
    {
        LO8(r->eax, NR8(pl + 0x19u));
        PUSH(r, r->eax);
        uint32_t side = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
        r->edx = side * 3185u;
        r->ecx = side_x6371(side) + NR32(pl + 0x19eu) + 0x91e2u;
        r->eax = side_x6371(side);
        marking_type_5b57c0(r, 0x713ffbu);
        if (r->eax & 4) NW8(E + 0x27u, 1);
    }
    eng = NR32(pl + 0x19eu);                         /* 0x714004 */
    r->ecx = eng;
    NW16(pl + 0x198u, 0xffff);
    LO8(r->eax, NR8(eng + 0x8eaeu));
    if (NR8(eng + 0x8ea9u) == 0xffu) {
        if ((r->eax & 0xffu) != 0xffu) {               /* 0x714027: a dead ball, to his place */
            PUSH(r, E + 0x18u);
            PUSH(r, E + 0x14u);
            PUSH(r, pl);
            r->edx = E + 0x18u;
            r->eax = E + 0x14u;
            callx(r, f_006c2a40, 0x714037u, 0xcu);
            r->ecx = NR32(E + 0x18u);
            r->edx = NR32(E + 0x14u);
            PUSH(r, r->ecx);
            PUSH(r, r->edx);
            r->ecx = pl;
            NW16(pl + 0x198u, 0x68);
            callx(r, f_006f46b0, 0x714051u, 8u);
            goto done;
        }
    } else if ((r->eax & 0xffu) != 0xffu)
        goto L_714100;
    /* 0x714065: a loose ball */
    if (NR32(r->ecx + 0xf57au) != pl) goto L_7140a3;
    LO8(r->ebx, NR8(pl + 0x107u));
    PUSH(r, 0x14u);
    rnd(r, 0x71407au, 0x14u);
    r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
    r->esp += 4u;
    r->eax += r->ecx;
    if (!r->eax) goto L_7140a3;
    r->eax = NR32(pl + 0x19eu);
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0x100u);
    LO8(r->edx, NR8(r->eax + 0x8ea8u));
    LO8(r->eax, NR8(r->eax + 0x8ea7u));
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    goto L_7140e4;
L_7140a3:
    r->ecx = NR32(pl + 0x19eu);
    r->eax = NR32(r->ecx + 0xf57au);
    if (r->eax) goto L_714100;
    PUSH(r, pl);
    if (!(nearest_6cfda0(r, 0x7140b9u) & 0xffu)) goto L_714100;
    r->eax = NR32(pl + 0x19eu);
    LO8(r->ecx, NR8(r->eax + 0x1c5u));
    if (r->ecx & 0xffu) goto L_714100;
    LO8(r->ecx, NR8(r->eax + 0x8ea8u));
    LO8(r->edx, NR8(r->eax + 0x8ea7u));
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0x100u);
    PUSH(r, r->ecx);
    PUSH(r, r->edx);
L_7140e4:
    move_to(r, 0x7140ebu);
    NW16(pl + 0x198u, 0x100);
    goto done;

L_714100:
    LO8(r->ebx, NR8(pl + 0x27u));
    if ((r->ebx & 0xffu) == 1) {
        LO8(r->eax, NR8(pl + 0x103u));
        if ((int8_t)r->eax < 3) goto L_714128;
    }
    if (r->ebx & 0xffu) goto L_71424e;
    LO8(r->eax, NR8(pl + 0x103u));
    if ((int8_t)r->eax <= 8) goto L_71424e;
L_714128:
    LO8(r->ecx, NR8(pl + 0x102u));
    if (!((int8_t)r->ecx < 2) && (int8_t)r->ecx <= 6) goto L_714187;
    {                                                  /* 0x714138: in the attacking third out wide */
        r->ecx = NR32(pl + 0x19eu);
        int32_t a = (int32_t)(int8_t)r->eax - (int32_t)(int8_t)NR8(r->ecx + 0x8ea8u);
        int32_t s = a >> 31;
        a = (a ^ s) - s;
        r->ecx = (uint32_t)(int32_t)(int8_t)NR8(r->ecx + 0x8ea7u);
        r->edi = (uint32_t)(int32_t)(int8_t)a * 9u;
        int32_t b = (int32_t)(int8_t)NR8(pl + 0x102u) - (int32_t)r->ecx;
        s = b >> 31;
        b = (b ^ s) - s;
        r->eax = (uint32_t)b;
        r->edx = (uint32_t)(int32_t)(int8_t)b;
        r->edi += r->edx;
        fcompare((double)NRF32(r->edi * 4u + 0xa15e44u), NRF64(0x968950u));
        r->eax = (r->eax & 0xffff0000u) | fstatus();
        if (r->eax & 0x4100u) goto L_71424e;
    }
L_714187:
    if (!run_chance(r, E, 0, 0x71419du, 0x7141e3u)) goto L_7143a7;
    if (!move_cell(r, E, 4, 0x714215u)) goto L_7143a7;
    NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) + 7u));
    r->ecx = NR32(E + 0x18u);
    r->edx = NR32(E + 0x14u);
    move_code(r, r->edx, r->ecx, 0x6a, 0x714242u);
    goto done;

L_71424e:
    {
        LO8(r->eax, NR8(pl + 0x19u));
        PUSH(r, r->eax);
        uint32_t side = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->edx = side * 3185u;
        r->ecx = side_x6371(side) + NR32(pl + 0x19eu) + 0x91e2u;
        r->eax = side_x6371(side);
        instructions_5b5270(r, 0x714278u);
        r->eax &= 0x200000u;
        r->ecx = 0;
        if (!r->eax) goto L_7142e8;
    }
    r->edx = NR32(pl + 0x6du);                       /* 0x714283 */
    r->eax = (uint32_t)(int32_t)(int8_t)NR8(r->edx + 0x1au);
    PUSH(r, r->eax);
    rnd(r, 0x714290u, r->eax);
    PUSH(r, 5u);
    r->edi = r->eax;
    rnd(r, 0x714299u, 5u);
    r->esp += 8u;
    if ((int32_t)r->edi < (int32_t)r->eax) goto L_7142e8;
    if (!move_cell(r, E, 0xc, 0x7142b8u)) goto L_7142e8;
    r->eax = NR32(E + 0x18u);
    r->ecx = NR32(E + 0x14u);
    move_code(r, r->ecx, r->eax, 0x6a, 0x7142dcu);
    goto done;
L_7142e8:
    if (!run_chance(r, E, 1, 0x7142feu, 0x714344u)) goto L_7143a7;
    if (!move_cell(r, E, 4, 0x714372u)) goto L_7143a7;
    r->edx = NR32(E + 0x18u);
    r->eax = NR32(E + 0x14u);
    NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) + 7u));
    move_code(r, r->eax, r->edx, 0x6a, 0x71439bu);
    goto done;

L_7143a7:
    r->ecx = E + 0x1cu;                              /* his target cell of the tactic */
    PUSH(r, 1);
    r->edx = E + 0x20u;
    PUSH(r, r->ecx);
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, r->edx);
    PUSH(r, pl);
    callx(r, f_006c2be0, 0x7143bfu, 0x10u);
    r->eax = NR32(E + 0x20u);
    r->ecx = pl;
    PUSH(r, r->eax);
    bias_715f50(r, 0x7143cbu);
    NW8(E + 0x20u, r->eax);
    {
        LO8(r->ecx, NR8(pl + 0x19u));
        uint32_t side = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
        PUSH(r, r->ecx);
        r->edx = side_x6371(side);
        r->eax = NR32(pl + 0x19eu);
        r->ecx = r->edx + r->eax + 0x91e2u;
        instructions_5b5270(r, 0x7143fau);
        r->edx &= 4u;
        r->eax = r->edx;
        if (!r->eax) goto L_714643;
    }
    LO8(r->eax, NR8(pl + 0x27u));
    r->ecx = NR32(pl + 0x19eu);
    eng = r->ecx;
    {
        uint32_t side = r->eax & 0xffu;
        static const uint32_t ra0[4] = {0x714422u, 0x71443au, 0x7144b7u, 0x7144d9u};
        static const uint32_t ra1[4] = {0x71454cu, 0x714564u, 0x7145d1u, 0x7145efu};
        const uint32_t *ra_p = side ? ra1 : ra0;
        int8_t col, row;
        pos_or0(r, ra_p[0]);
        if (r->eax & 0x80u) {
            r->ecx = NR32(pl + 0x19eu);
            pos_or0(r, ra_p[1]);
            if (r->eax & 0x78u) {                      /* 0x714442 or 0x71456c */
                r->eax = NR32(pl + 0x19eu);
                LO8(r->edx, NR8(pl + 0x27u));
                LO8(r->ecx, NR8(r->eax + 0x8ea8u));
                LO8(r->eax, NR8(r->eax + 0x8ea7u));
                col = (int8_t)r->eax;
                row = (int8_t)r->ecx;
                if (!side) {                           /* 0x714442 */
                    if (col >= 2 && (col > 6 || ball_in_box(r->edx & 0xffu, col, row))) goto L_714643;
                    if (col >= 6) goto L_714643;
                    NW8(E + 0x20u, 0);
                    NW8(E + 0x1cu, 0xb);
                } else {                               /* 0x71456c */
                    if (col >= 2 && !(col > 6) && ball_in_box(r->edx & 0xffu, col, row)) goto L_714643;
                    if (col >= 2) goto L_714643;
                    NW8(E + 0x20u, 8);
                    NW8(E + 0x1cu, 0);
                }
                goto L_714643;
            }
        }
        r->ecx = NR32(pl + 0x19eu);                  /* 0x7144a7 or 0x7145c1 */
        pos_or0(r, ra_p[2]);
        r->eax &= 0x800u;
        if (!(r->eax & 0xffffu)) goto L_714643;
        r->ecx = NR32(pl + 0x19eu);
        pos_or0(r, ra_p[3]);
        if (!(r->eax & 0x78u)) goto L_714643;
        r->eax = NR32(pl + 0x19eu);
        LO8(r->edx, NR8(pl + 0x27u));
        LO8(r->ecx, NR8(r->eax + 0x8ea8u));
        LO8(r->eax, NR8(r->eax + 0x8ea7u));
        col = (int8_t)r->eax;
        row = (int8_t)r->ecx;
        if (!side) {                                   /* 0x7144e5 */
            if (col >= 2 && !(col > 6) && ball_in_box(r->edx & 0xffu, col, row)) goto L_714643;
            if (col >= 2) goto L_714643;
            NW8(E + 0x20u, 8);
            NW8(E + 0x1cu, 0xb);
        } else {                                       /* 0x7145f7 */
            if (col >= 2 && (col > 6 || ball_in_box(r->edx & 0xffu, col, row))) goto L_714643;
            if (col >= 6) goto L_714643;
            NW8(E + 0x20u, 0);
            NW8(E + 0x1cu, 0);
        }
    }
L_714643:
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, pl);
    NW8(E + 0xfu, 0);
    pos_6c38c0(r, 0x714654u);
    r->eax &= 0x200u;
    if (!(r->eax & 0xffffu))
        NW8(E + 0xfu, 0x10);
    else {
        r->ecx = NR32(pl + 0x19eu);
        PUSH(r, pl);
        pos_6c38c0(r, 0x71466au);
        if (r->eax & 8)
            NW8(E + 0xfu, 0x12);
        else {
            r->ecx = NR32(pl + 0x19eu);
            PUSH(r, pl);
            pos_6c38c0(r, 0x714681u);
            if (r->eax & 4) NW8(E + 0xfu, 0x14);
        }
    }
    {                                                  /* 0x714691 */
        uint32_t side = (uint32_t)(int32_t)(int8_t)NR8(pl + 0x27u);
        r->eax = side;
        r->edx = NR32(pl + 0x19eu);
        r->edi = r->edx + side;
        r->ecx = r->edi + side * 3185u * 2u;
        if (NR32(r->ecx + 0x9766u) & 0x1000u) {
            LO8(r->eax, NR8(r->edx + r->eax + 6u));
            if (!(r->eax & 0xffu)) goto L_7146e2;
        } else {                                       /* 0x714795 */
            LO8(r->edx, NR8(pl + 0x19u));
            r->ecx += 0x91e2u;
            PUSH(r, r->edx);
            instructions_5b5270(r, 0x7147a4u);
            r->eax &= 0x800000u;
            r->ecx = 0;
            if (!r->eax) goto L_7146e2;
        }
    }
    r->eax = (uint32_t)(int32_t)(int8_t)NR8(E + 0xfu);   /* 0x7146c7 */
    LO8(r->ebx, NR8(pl + 0x107u));
    PUSH(r, r->eax);
    rnd(r, 0x7146d8u, r->eax);
    r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
    r->esp += 4u;
    if ((int32_t)r->ecx > (int32_t)r->eax) goto L_714743;
L_7146e2:
    LO8(r->edx, NR8(pl + 0x27u));
    if (!(r->edx & 0xffu)) {
        r->ecx = NR32(pl + 0x19eu);
        LO8(r->eax, NR8(pl + 0x103u));
        if ((int8_t)NR8(r->ecx + 0x8ea8u) > (int8_t)r->eax && (int8_t)r->eax > 7) goto L_71471e;
    }
    if ((r->edx & 0xffu) != 1) goto L_714764;
    r->ecx = NR32(pl + 0x19eu);
    LO8(r->eax, NR8(pl + 0x103u));
    if ((int8_t)NR8(r->ecx + 0x8ea8u) >= (int8_t)r->eax) goto L_714764;
    if ((int8_t)r->eax >= 4) goto L_714764;
L_71471e:
    LO8(r->ebx, NR8(pl + 0x109u));
    if (!(r->ebx & 0xffu)) goto L_714764;
    PUSH(r, 1);
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    callx(r, f_006cb700, 0x714731u, 0xcu);
    PUSH(r, 3);
    r->edi = (uint32_t)(int32_t)(int8_t)r->eax;
    rnd(r, 0x71473bu, 3);
    r->esp += 4u;
    r->eax++;
    if ((int32_t)r->edi >= (int32_t)r->eax) goto L_714764;
L_714743:
    {
        LO8(r->edx, NR8(pl + 0x27u));
        r->eax = (uint32_t)(int32_t)(int8_t)NR8(E + 0x20u);
        LO8(r->edx, (r->edx & 0xffu) != 0);
        r->edx--;
        r->eax += 4u;
        r->edx &= 0xbu;
        NW8(E + 0x1cu, r->edx);
        r->edx = (uint32_t)((int32_t)r->eax >> 31);   /* cdq */
        r->eax -= r->edx;
        r->eax = (uint32_t)((int32_t)r->eax >> 1);
        NW8(E + 0x20u, r->eax);
    }
L_714764:
    LO8(r->eax, NR8(pl + 0x107u));
    if (!(r->eax & 0xffu)) goto L_7147be;
    r->eax = NR32(E + 0x1cu);
    LO8(r->ecx, NR8(pl + 0x27u));
    PUSH(r, r->eax);
    PUSH(r, r->ecx);
    r->ecx = NR32(pl + 0x19eu);
    offside_rows_6c4180(r, 0x714782u);
    if ((int8_t)r->eax < 0) goto L_7147be;
    {
        uint32_t side = NR8(pl + 0x27u);
        LO8(r->ecx, NR8(E + 0x1cu));
        if (!side) LO8(r->ecx, (r->ecx & 0xffu) - (r->eax & 0xffu));
        else LO8(r->ecx, (r->ecx & 0xffu) + (r->eax & 0xffu));
        NW8(E + 0x1cu, r->ecx);
    }
L_7147be:
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, pl);
    pos_6c38c0(r, 0x7147cau);
    NW32(E + 0x10u, r->eax);
    r->eax = NR32(pl + 0x1aau);                      /* the man he marks */
    if (!r->eax) goto L_714928;
    LO8(r->ecx, NR8(r->eax + 0x19u));
    if ((r->ecx & 0xffu) == 0xfbu || (r->ecx & 0xffu) == 0xffu) goto L_7148c5;
    NW16(pl + 0x198u, 0x105);
    LO8(r->edx, NR8(r->eax + 0x102u));
    LO8(r->ebx, NR8(r->eax + 0x103u));
    LO8(r->eax, NR8(pl + 0x10au));
    NW8(E + 0x28u, r->edx);
    NW8(E + 0x2cu, r->ebx);
    if (!(r->eax & 0xffu)) goto L_714928;
    r->eax = NR32(E + 0x2cu);
    PUSH(r, r->eax);
    LO8(r->eax, NR8(pl + 0x27u));
    LO8(r->ecx, (r->eax & 0xffu) == 0);
    PUSH(r, r->ecx);
    r->ecx = NR32(pl + 0x19eu);
    if (half_6cb930(r, 0x714835u)) goto L_7148a2;
    LO8(r->eax, NR8(E + 0x27u));
    if (r->eax & 0xffu) goto L_7148a2;
    r->edi = NR32(pl + 0x1aau);
    PUSH(r, 0x15u);
    rnd(r, 0x71484eu, 0x15u);
    NW32(E + 0x10u, r->eax);
    r->esp += 4u;
    fcompare((double)(int32_t)NR32(E + 0x10u), (double)NRF32(r->edi + 0xadu));
    r->eax = (r->eax & 0xffff0000u) | fstatus();
    if (r->eax & 0x4100u) goto L_7148a2;
    LO8(r->eax, NR8(pl + 0x27u));                    /* 0x714866 */
    if (!(r->eax & 0xffu) && (int8_t)r->ebx > 0) {
        LO8(r->ebx, (r->ebx & 0xffu) - 1u);
        NW8(E + 0x2cu, r->ebx);
    } else if ((r->eax & 0xffu) == 1 && (int8_t)r->ebx < 0xb) {
        LO8(r->ebx, (r->ebx & 0xffu) + 1u);
        NW8(E + 0x2cu, r->ebx);
    }
    LO8(r->eax, NR8(E + 0x28u));                     /* 0x714884 */
    if ((int8_t)r->eax <= 2 && (int8_t)r->eax < 8) {
        LO8(r->eax, (r->eax & 0xffu) + 1u);
        NW8(E + 0x28u, r->eax);
    } else if (!((int8_t)r->eax < 6) && !((int8_t)r->eax <= 0)) {
        LO8(r->eax, (r->eax & 0xffu) - 1u);
        NW8(E + 0x28u, r->eax);
    }
L_7148a2:
    r->edx = NR32(E + 0x2cu);
    r->eax = NR32(E + 0x28u);
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0xffffffffu);
    PUSH(r, r->edx);
    PUSH(r, r->eax);
    move_to(r, 0x7148b9u);
    goto done;

L_7148c5:                                              /* the error report of a bad marked man; it goes on */
    r->ecx = E + 0x30u;
    r->edx = E + 0x130u;
    PUSH(r, r->ecx);
    PUSH(r, r->edx);
    PUSH(r, 0);
    PUSH(r, 0);
    PUSH(r, 0xa16058u);
    callx(r, f_00944cff, 0x7148e0u, 0);
    r->esp += 0x14u;
    PUSH(r, 0x5226u);
    PUSH(r, E + 0x30u);
    PUSH(r, E + 0x130u);
    callx(r, f_0090d130, 0x7148fau, 0);
    PUSH(r, r->eax);
    PUSH(r, 0x9870e8u);
    PUSH(r, 0xae24d0u);
    callx(r, f_00944c9f, 0x71490au, 0);
    PUSH(r, 0);
    PUSH(r, 0xae24d0u);
    PUSH(r, 0x9870e0u);
    callx(r, f_005e8290, 0x71491bu, 0);
    r->esp += 0x24u;
    NW32(0xb67a34u, 0);
L_714928:
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, pl);
    CALL_SET(r, 006c4130, 0x714934u, pl);                 /* A1's get_offside_margin */
    r->esp += 4u;
    if ((int8_t)r->eax >= 0) {
        LO8(r->ebx, NR8(pl + 0x107u));
        r->eax = (uint32_t)(int32_t)(int8_t)r->eax;
        r->edx = r->eax * 5u;
        PUSH(r, r->edx);
        rnd(r, 0x71494au, r->edx);
        r->edi = r->eax;
        PUSH(r, 3);
        r->eax = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->edi += r->eax;
        rnd(r, 0x714958u, 3);
        r->esp += 8u;
        if ((int32_t)r->edi > (int32_t)r->eax) {       /* 0x71495f: step back onside */
            PUSH(r, 0);
            r->ecx = pl;
            NW16(pl + 0x198u, 0x6b);
            callx(r, f_006f5b80, 0x714971u, 4u);
            goto done;
        }
    }
    LO8(r->ecx, NR8(pl + 0x102u));                   /* 0x71497d */
    LO8(r->eax, NR8(E + 0x20u));
    if ((r->ecx & 0xffu) != (r->eax & 0xffu)) goto L_714b18;
    LO8(r->eax, NR8(pl + 0x103u));
    LO8(r->edx, NR8(E + 0x1cu));
    if ((r->eax & 0xffu) != (r->edx & 0xffu)) goto L_714b18;
    r->ebx = NR32(E + 0x10u);                        /* 0x7149a1: on his target cell */
    if ((r->ebx & 0xffffu) == 1) {
        LO8(r->edx, NR8(pl + 0x10au));
        if (r->edx & 0xffu) {
            move_code(r, r->ecx, r->eax, 0x76, 0x7149cdu);
            goto done;
        }
    }
    LO8(r->eax, NR8(pl + 0x10au));
    if (r->eax & 0xffu) goto L_714ae8;
    r->ecx = NR32(pl + 0x19eu);
    PUSH(r, pl);
    callx(r, f_006cd5f0, 0x7149f3u, 4u);
    if (r->eax & 0xffu) goto L_714ae8;
    LO8(r->eax, NR8(pl + 0x107u));
    if (r->eax & 0xffu) {
        if (move_cell(r, E, 4, 0x714a1du)) {
            r->eax = NR32(E + 0x18u);
            r->ecx = NR32(E + 0x14u);
            NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) + 7u));
            move_code(r, r->ecx, r->eax, 0x6a, 0x714a46u);
            goto done;
        }
    }
    LO8(r->eax, NR8(pl + 0x101u));                   /* 0x714a52 */
    if ((r->eax & 0xffu) && !(r->ebx & 6)) {
        LO8(r->eax, NR8(pl + 0x107u));
        if ((r->eax & 0xffu) && move_cell(r, E, 4, 0x714a83u)) {
            r->ecx = NR32(E + 0x18u);
            r->edx = NR32(E + 0x14u);
            NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) + 7u));
            move_code(r, r->edx, r->ecx, 0x69, 0x714aacu);
            goto done;
        }
    }
    LO8(r->eax, NR8(pl + 0x103u));                   /* 0x714ab8 */
    LO8(r->ecx, NR8(pl + 0x102u));
    move_code(r, r->ecx, r->eax, 0x76, 0x714adcu);
    goto done;
L_714ae8:
    LO8(r->edx, NR8(pl + 0x103u));
    LO8(r->eax, NR8(pl + 0x102u));
    move_code(r, r->eax, r->edx, 0x76, 0x714b0cu);
    goto done;

L_714b18:
    {
        LO8(r->ebx, NR8(pl + 0x109u));
        uint32_t n = ftol(r, 0x714b2fu, (double)NRF32(pl + 0xe1u) + (double)NRF32(0x968a78u));
        PUSH(r, n);
        rnd(r, 0x714b35u, n);
        r->ecx = (uint32_t)(int32_t)(int8_t)r->ebx;
        r->esp += 4u;
        if ((int32_t)r->ecx <= (int32_t)r->eax) {      /* 0x714c2e */
            r->eax = NR32(E + 0x1cu);
            r->ecx = NR32(E + 0x20u);
            move_code(r, r->ecx, r->eax, 0x68, 0x714c4eu);
            goto done;
        }
    }
    LO8(r->eax, NR8(pl + 0x107u));
    if ((r->eax & 0xffu) && move_cell(r, E, 4, 0x714b65u)) {
        r->ecx = NR32(E + 0x18u);
        r->edx = NR32(E + 0x14u);
        NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) + 7u));
        move_code(r, r->edx, r->ecx, 0x6a, 0x714b8eu);
        goto done;
    }
    LO8(r->eax, NR8(pl + 0x101u));                   /* 0x714b9a */
    if ((r->eax & 0xffu) && !(NR8(E + 0x10u) & 6)) {
        LO8(r->eax, NR8(pl + 0x107u));
        if ((r->eax & 0xffu) && move_cell(r, E, 4, 0x714bcdu)) {
            r->edx = NR32(E + 0x18u);
            r->eax = NR32(E + 0x14u);
            NW16(pl + 0x35u, (uint16_t)(NR16(pl + 0x35u) + 7u));
            move_code(r, r->eax, r->edx, 0x69, 0x714bf6u);
            goto done;
        }
    }
    r->ecx = NR32(E + 0x1cu);                        /* 0x714c02 */
    r->edx = NR32(E + 0x20u);
    move_code(r, r->edx, r->ecx, 0x68, 0x714c22u);
done:
    cpu.ebx = ebx0;
    cpu.esi = esi0;
    cpu.edi = edi0;
    cpu.ebp = r->ebp;
    cpu.ecx = r->ecx;
    cpu.edx = r->edx;
    (void)eng;
    return r->eax;
}
