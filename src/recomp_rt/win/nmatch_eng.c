/* Native match_eng.cpp, N2 slice A1 (the framework of native.h): the action order, the offside lines and the offside margin of
 * CM3_MATCH_ENGINE. Each function cites the instructions of the original that it copies. */
#include "native.h"

/* x87 work in double, one operation at a time, as the recompiled code does: no fused multiply-add. */
#pragma STDC FP_CONTRACT OFF

/* The kept registers as the original has them at the next call out (its callee pushes them). */
static inline void kept_regs(uint32_t ebx, uint32_t esi, uint32_t edi, uint32_t ebp)
{
    cpu.ebx = ebx;
    cpu.esi = esi;
    cpu.edi = edi;
    cpu.ebp = ebp;
}

/* _ftol 0x945640 with the bytes that it writes on the stack (crt.c ftol_host has the code): sp is the esp after the
 * call instruction (the return address ra at [sp]), ebp the caller's ebp. Writes [sp - 0x10, sp + 4). Gives eax;
 * *edx the high word when edx is not NULL. */
static inline uint32_t ftol_at(uint32_t sp, uint32_t ra, uint32_t ebp, double v, uint32_t *edx)
{
    uint16_t cw = fpu.cw;
    int64_t r = n_ftol64(v);
    wr32(g_mem, sp, ra);
    wr32(g_mem, sp - 4u, ebp);                       /* 0x945640 push ebp */
    wr16(g_mem, sp - 6u, cw);                        /* 0x945647 fnstcw [ebp - 2] */
    wr16(g_mem, sp - 8u, (uint16_t)(cw | 0x0c00u));  /* 0x945652 mov [ebp - 4], ax */
    wr64(g_mem, sp - 16u, (uint64_t)r);              /* 0x945659 fistp qword [ebp - 0xc] */
    if (edx) *edx = (uint32_t)((uint64_t)r >> 32);
    return (uint32_t)(uint64_t)r;
}

/* ---- registers of a native copy that follows the original's code step by step ---- */
typedef struct {
    uint32_t eax, ecx, edx, ebx, esi, edi, ebp;
} NmRegs;

/* ---- compare_action_order 0x6bd840 (cdecl: two pointers to rows of the action list, each row a player) ----
 * 0x6bd840: eax = the first pointer, ecx = the second; push esi, push edi; esi = A (the first row's player),
 * eax = B (0x6bd84a, 0x6bd84c); ecx = the engine [0xb67a64] (0x6bd84e); dl = [engine + 0x8eb2] (0x6bd854).
 * When dl is not 0: A = [engine + 0xf582] gives -1 (0x6bd85e), B = it gives 1 (0x6bd870).
 * Then ecx = [engine + 0x91de] (0x6bd880): A = ecx gives -1, B = ecx gives 1.
 * Else for B (0x6bd89c..0x6bd8d5) and A (0x6bd8da..0x6bd915): s = the signed bytes at +0x105 and +0x104 added, w the
 * signed word at +0x3b, both through the first argument word [esp + 0xc] (0x6bd8ac, 0x6bd8b8); the x87 value
 * s * (w * [0x968ef0] + [0x968968]) * the float at +0x4d; _ftol. Gives ftol(B) - ftol(A), so the rows go by the
 * value from high to low. ecx is then the byte at A + 0x104, edx the high word of the second _ftol.
 * sp is the esp at entry; esi, edi and ebp the caller's (pushed at 0x6bd848, 0x6bd849; ebp goes to _ftol). */
static uint32_t cmp_6bd840(uint32_t sp, const NmRegs *q, uint32_t *ecx, uint32_t *edx)
{
    uint32_t a = NR32(NR32(sp + 4u)), b = NR32(NR32(sp + 8u));
    uint32_t eng = NR32(0xb67a64u);
    NW32(sp - 4u, q->esi);
    NW32(sp - 8u, q->edi);
    uint32_t dl = NR8(eng + 0x8eb2u);
    *edx = (*edx & ~0xffu) | dl;
    if (dl) {
        uint32_t ball = NR32(eng + 0xf582u);
        *ecx = eng;
        if (a == ball) return 0xffffffffu;              /* 0x6bd867 */
        if (b == ball) return 1;                        /* 0x6bd879 */
    }
    uint32_t c = NR32(eng + 0x91deu);                 /* 0x6bd880 */
    *ecx = c;
    if (c == a) return 0xffffffffu;                     /* 0x6bd88b */
    if (c == b) return 1;                               /* 0x6bd895 */
    int32_t s = (int32_t)(int8_t)NR8(b + 0x105u) + (int32_t)(int8_t)NR8(b + 0x104u);  /* 0x6bd89c..0x6bd8aa */
    int32_t w = (int32_t)(int16_t)NR16(b + 0x3bu);                      /* 0x6bd8b0 */
    NW32(sp + 4u, (uint32_t)s);                       /* 0x6bd8ac */
    NW32(sp + 4u, (uint32_t)w);                       /* 0x6bd8b8 */
    double t = (double)w * NRF64(0x968ef0u);          /* 0x6bd8c0 */
    t = t + NRF64(0x968968u);                         /* 0x6bd8c6 */
    double v = (double)s * t;                           /* 0x6bd8d0 fmulp: st1 * st0 */
    v = v * NRF32(b + 0x4du);                         /* 0x6bd8d2 */
    uint32_t vb = ftol_at(sp - 0xcu, 0x6bd8dau, q->ebp, v, NULL);   /* 0x6bd8d5 */
    int32_t c4 = (int32_t)(int8_t)NR8(a + 0x104u);                     /* 0x6bd8da */
    s = (int32_t)(int8_t)NR8(a + 0x105u) + c4;                         /* 0x6bd8e7, 0x6bd8ee */
    w = (int32_t)(int16_t)NR16(a + 0x3bu);                              /* 0x6bd8e1 */
    NW32(sp + 4u, (uint32_t)s);                       /* 0x6bd8f0 */
    NW32(sp + 4u, (uint32_t)w);                       /* 0x6bd8f8 */
    t = (double)w * NRF64(0x968ef0u);                 /* 0x6bd900 */
    t = t + NRF64(0x968968u);                         /* 0x6bd906 */
    v = (double)s * t;                                  /* 0x6bd910 */
    v = v * NRF32(a + 0x4du);                         /* 0x6bd912 */
    uint32_t va = ftol_at(sp - 0xcu, 0x6bd91au, q->ebp, v, edx);    /* 0x6bd915 */
    *ecx = (uint32_t)c4;
    return vb - va;                                     /* 0x6bd91a */
}

/* ---- the swap 0x9454d5 (cdecl: a, b, width) of the CRT's qsort ----
 * eax = a, ecx = b (0x9454d5, 0x9454d9); push esi (0x9454df). a = b: done (0x9454e0). Else edx = width - 1 and,
 * when the width is not 0, push ebx and swap the rows byte by byte (0x9454ed..0x9454fc): eax and ecx end after the
 * rows, dl holds the last byte of row a as it was. sp: the esp at entry. */
static void swap_9454d5(uint32_t sp, NmRegs *r)
{
    uint32_t a = NR32(sp + 4u), b = NR32(sp + 8u), w = NR32(sp + 0xcu);
    r->eax = a;
    r->ecx = b;
    NW32(sp - 4u, r->esi);
    if (a == b) return;
    r->edx = w - 1u;
    if (!w) return;
    NW32(sp - 8u, r->ebx);
    uint8_t *pa = g_mem + a, *pb = g_mem + b, dl = 0;
    for (uint32_t i = 0; i < w; i++) {
        dl = pa[i];
        pa[i] = pb[i];
        pb[i] = dl;
    }
    r->eax = a + w;
    r->ecx = b + w;
    r->edx = (r->edx & ~0xffu) | dl;
}

/* A call of the compare: the caller pushed the two rows at sp + 4 and sp + 8 and the return address ra at sp. The
 * compare is the native 0x6bd840. Then two pop ecx (0x9453db and 0x9453dc, and the same after the other calls): ecx
 * is the second row. */
static int32_t call_cmp(uint32_t sp, uint32_t ra, NmRegs *r)
{
    NW32(sp, ra);
    r->eax = cmp_6bd840(sp, r, &r->ecx, &r->edx);
    r->ecx = NR32(sp + 8u);
    return (int32_t)r->eax;
}

/* ---- the short sort 0x945487 (cdecl: lo, hi, width, compare) ----
 * push ebp; ebp = esp; eax = lo; push edi; edi = hi (0x945487..0x94548e). hi <= lo: done (0x945493). Else ecx =
 * width, push ebx, push esi, [ebp + 0xc] = lo + width (0x945495..0x94549c). Each pass (0x94549f): ebx = lo, esi =
 * [ebp + 0xc]; for esi up to edi: compare (esi, ebx), and above 0 ebx = esi (0x9454a5..0x9454b9); swap (ebx, edi)
 * (0x9454bb..0x9454c0); edi -= width; again while edi > lo (0x9454c5..0x9454ce). sp: the esp at entry. */
static void short_945487(uint32_t sp, NmRegs *r)
{
    uint32_t ebp = sp - 4u, ebx0 = r->ebx, esi0 = r->esi, edi0 = r->edi;
    NW32(ebp, r->ebp);                                /* push ebp */
    r->eax = NR32(ebp + 8u);
    NW32(ebp - 4u, r->edi);                           /* push edi */
    r->edi = NR32(ebp + 0xcu);
    if (r->edi > r->eax) {                              /* 0x945493 jbe */
        r->ecx = NR32(ebp + 0x10u);
        NW32(ebp - 8u, r->ebx);                       /* push ebx */
        r->eax += r->ecx;
        NW32(ebp - 0xcu, r->esi);                     /* push esi */
        NW32(ebp + 0xcu, r->eax);
        NmRegs in = *r;
        in.ebp = ebp;
        do {
            in.ebx = NR32(ebp + 8u);
            in.esi = NR32(ebp + 0xcu);
            while (in.esi <= in.edi) {                  /* 0x9454a5 ja */
                NW32(ebp - 0x10u, in.ebx);            /* push ebx */
                NW32(ebp - 0x14u, in.esi);            /* push esi */
                if (call_cmp(ebp - 0x18u, 0x9454aeu, &in) > 0) in.ebx = in.esi;
                in.esi += NR32(ebp + 0x10u);
            }
            NW32(ebp - 0x10u, NR32(ebp + 0x10u));   /* 0x9454bb push width */
            NW32(ebp - 0x14u, in.edi);                /* push edi */
            NW32(ebp - 0x18u, in.ebx);                /* push ebx */
            NW32(ebp - 0x1cu, 0x9454c5u);             /* call 0x9454d5 */
            swap_9454d5(ebp - 0x1cu, &in);
            in.edi -= NR32(ebp + 0x10u);              /* 0x9454c5 */
        } while (in.edi > NR32(ebp + 8u));            /* 0x9454ce ja */
        r->eax = in.eax;
        r->ecx = in.ecx;
        r->edx = in.edx;
    }
    r->ebx = ebx0;                                      /* the pops at 0x9454d0..0x9454d3 */
    r->esi = esi0;
    r->edi = edi0;
}

/* ---- qsort 0x945333 (cdecl: base, num, width, compare), the CRT of MSVC 6, step by step ----
 * Its variables are on the game stack as in the original: [ebp - 4] the depth, [ebp - 8] the up pointer, the stacks
 * of the parts at ebp - 0x80 and ebp - 0xf8 with their pointers in the argument words [ebp + 8] and [ebp + 0xc].
 * sp: the esp at entry (the return address at [sp]). r: the registers at the call; at the return eax, ecx and edx
 * as the original leaves them, and the kept registers as they were. Only for the compare 0x6bd840. */
static void qsort_945333(uint32_t sp, NmRegs *r)
{
    const uint32_t ebp = sp - 4u;
    NmRegs in = *r;
    NW32(ebp, r->ebp);                                /* 0x945333 push ebp */
    NW32(ebp - 0xfcu, r->ebx);                        /* 0x94533c push ebx */
    NW32(ebp - 0x100u, r->esi);                       /* 0x94533d push esi */
    NW32(ebp - 0x104u, r->edi);                       /* 0x945341 push edi */
    in.ebp = ebp;
    in.esi = NR32(ebp + 0xcu);
    if (in.esi < 2u || !NR32(ebp + 0x10u)) goto out;  /* 0x945342, 0x94534b */
    NW32(ebp - 4u, 0);                                /* 0x945355 and [ebp - 4], 0 */
    in.esi = (in.esi - 1u) * NR32(ebp + 0x10u);       /* 0x945359, 0x94535a */
    in.ebx = NR32(ebp + 8u);
    NW32(ebp + 8u, ebp - 0x80u);                      /* 0x945361, 0x945364 */
    NW32(ebp + 0xcu, ebp - 0xf8u);                    /* 0x945367, 0x94536f */
    in.esi += in.ebx;                                   /* 0x94536d */
    for (;;) {
    part:                                               /* 0x945372 */
        in.edi = NR32(ebp + 0x10u);
        in.eax = in.esi - in.ebx;
        in.edx = in.eax % in.edi;                       /* 0x945379 xor edx, edx; div edi */
        in.eax = in.eax / in.edi + 1u;
        if (in.eax <= 8u) {                             /* 0x945381 ja */
            NW32(ebp - 0x108u, NR32(ebp + 0x14u));  /* 0x945383 push the compare */
            NW32(ebp - 0x10cu, in.edi);
            NW32(ebp - 0x110u, in.esi);
            NW32(ebp - 0x114u, in.ebx);
            NW32(ebp - 0x118u, 0x94538eu);            /* 0x945389 call 0x945487 */
            short_945487(ebp - 0x118u, &in);
        } else {
            in.eax = (in.eax >> 1) * in.edi;            /* 0x9453b2, 0x9453b4 */
            NW32(ebp - 0x108u, in.edi);               /* 0x9453b7 push edi */
            in.eax += in.ebx;
            NW32(ebp - 0x10cu, in.ebx);               /* 0x9453ba push ebx */
            NW32(ebp - 0x110u, in.eax);               /* 0x9453bb push eax */
            NW32(ebp - 0x114u, 0x9453c1u);            /* 0x9453bc call 0x9454d5 */
            swap_9454d5(ebp - 0x114u, &in);
            NW32(ebp - 8u, in.ebx);                   /* 0x9453c4 */
            in.edi += in.esi;                           /* 0x9453c7 */
            for (;;) {
                for (;;) {                              /* 0x9453c9 */
                    in.eax = NR32(ebp - 8u) + NR32(ebp + 0x10u);
                    NW32(ebp - 8u, in.eax);
                    if (in.eax > in.esi) break;         /* 0x9453d4 ja */
                    NW32(ebp - 0x108u, in.ebx);       /* 0x9453d6 push ebx */
                    NW32(ebp - 0x10cu, in.eax);       /* 0x9453d7 push eax */
                    if (call_cmp(ebp - 0x110u, 0x9453dbu, &in) > 0) break;    /* 0x9453df jle */
                }
                for (;;) {                              /* 0x9453e1 */
                    in.edi -= NR32(ebp + 0x10u);
                    if (in.edi <= in.ebx) break;        /* 0x9453e6 jbe */
                    NW32(ebp - 0x108u, in.ebx);       /* 0x9453e8 push ebx */
                    NW32(ebp - 0x10cu, in.edi);       /* 0x9453e9 push edi */
                    if (call_cmp(ebp - 0x110u, 0x9453edu, &in) < 0) break;    /* 0x9453f1 jge */
                }
                NW32(ebp - 0x108u, NR32(ebp + 0x10u));  /* 0x9453f3 push width */
                NW32(ebp - 0x10cu, in.edi);           /* 0x9453f9 push edi */
                if (in.edi < NR32(ebp - 8u)) break;   /* 0x9453fa jb */
                NW32(ebp - 0x110u, NR32(ebp - 8u)); /* 0x9453fc push [ebp - 8] */
                NW32(ebp - 0x114u, 0x945404u);        /* 0x9453ff call 0x9454d5 */
                swap_9454d5(ebp - 0x114u, &in);
            }
            NW32(ebp - 0x110u, in.ebx);               /* 0x945409 push ebx */
            NW32(ebp - 0x114u, 0x94540fu);            /* 0x94540a call 0x9454d5 */
            swap_9454d5(ebp - 0x114u, &in);
            in.eax = NR32(ebp - 8u);                  /* 0x94540f */
            in.ecx = in.edi - in.ebx - 1u;              /* 0x945412, 0x945414, 0x94541b */
            in.edx = in.esi - in.eax;                   /* 0x945416, 0x94541c */
            uint32_t w = NR32(ebp + 0x10u);
            if (!((int32_t)in.ecx < (int32_t)in.edx)) { /* 0x945420 jl */
                in.ecx = w;                             /* 0x945422 */
                in.edx = in.ebx + w;                    /* 0x945425 */
                if (in.edx < in.edi) {                  /* 0x945428 jae */
                    in.edx = NR32(ebp + 0xcu);        /* 0x94542c */
                    NW32(ebp + 0xcu, in.edx + 4u);
                    in.edi -= w;                        /* 0x945433 */
                    in.ecx = NR32(ebp + 8u);          /* 0x945435 */
                    NW32(ebp - 4u, NR32(ebp - 4u) + 1u);
                    NW32(ebp + 8u, in.ecx + 4u);
                    NW32(in.edx, in.ebx);             /* 0x94543f */
                    NW32(in.ecx, in.edi);             /* 0x945441 */
                }
                if (in.eax < in.esi) {                  /* 0x945443 jae */
                    in.ebx = in.eax;                    /* 0x94544b */
                    goto part;
                }
            } else {
                if (in.eax < in.esi) {                  /* 0x945452 jae */
                    in.ecx = NR32(ebp + 0xcu);        /* 0x945456 */
                    NW32(ebp - 4u, NR32(ebp - 4u) + 1u);
                    NW32(ebp + 0xcu, in.ecx + 4u);
                    NW32(in.ecx, in.eax);             /* 0x945460 */
                    in.eax = NR32(ebp + 8u);          /* 0x945462 */
                    NW32(ebp + 8u, in.eax + 4u);
                    NW32(in.eax, in.esi);             /* 0x945469 */
                }
                in.eax = w + in.ebx;                    /* 0x94546b */
                if (in.eax < in.edi) {                  /* 0x945470 jae */
                    in.edi -= w;                        /* 0x945478 */
                    in.esi = in.edi;                    /* 0x94547b */
                    goto part;
                }
            }
        }
        /* 0x945391: the next part from the stacks. */
        NW32(ebp - 4u, NR32(ebp - 4u) - 1u);
        NW32(ebp + 0xcu, NR32(ebp + 0xcu) - 4u);
        NW32(ebp + 8u, NR32(ebp + 8u) - 4u);
        if ((int32_t)NR32(ebp - 4u) < 0) goto out;    /* 0x9453a0 jl */
        in.eax = NR32(ebp + 0xcu);                    /* 0x9453a6 */
        in.ebx = NR32(in.eax);
        in.eax = NR32(ebp + 8u);
        in.esi = NR32(in.eax);
    }
out:                                                    /* 0x945482: pop edi, esi, ebx; leave; ret */
    r->eax = in.eax;
    r->ecx = in.ecx;
    r->edx = in.edx;
}

/* ---- CM3_MATCH_ENGINE::build_action_order 0x6bd760 (thiscall, the engine, no arguments) ----
 * push ebx, push esi; esi = this; push edi; edi = 0; ebx = 20; the count [this + 0x8eb8] = 0 (0x6bd760..0x6bd76c).
 * For each of the 20 slots i (0x6bd773..0x6bd80f): r = random(2) (0x6bd773, 0x6bd775); the player of side (signed
 * al) and slot i, at this + 0x4796 + (side * 20 + i) * 0x1be, goes to the list [this + 0x8f7e + 4 * count] when its
 * byte at +0x19 is not below 0 (0x6bd77a..0x6bd807); then the player of the other side (al = 0 gives side 1, else
 * side 0, 0x6bd7c2..0x6bd807). [0xb67a64] = this (0x6bd815); qsort(this + 0x8f7e, count, 4, 0x6bd840)
 * (0x6bd81b..0x6bd831); pop edi, esi, ebx; ret. eax, ecx and edx are those of the qsort. */
NATIVE_IMPL(006bd760);

uint32_t n_006bd760(uint32_t sp, uint32_t ra, uint32_t ecx)
{
    (void)ra;
    NmRegs r = {cpu.eax, ecx, cpu.edx, cpu.ebx, cpu.esi, cpu.edi, cpu.ebp};
    const uint32_t ebx0 = r.ebx, esi0 = r.esi, edi0 = r.edi;
    NW32(sp - 4u, r.ebx);                             /* 0x6bd760 push ebx */
    NW32(sp - 8u, r.esi);                             /* 0x6bd761 push esi */
    const uint32_t eng = ecx;
    r.esi = eng;
    NW32(sp - 0xcu, r.edi);                           /* 0x6bd764 push edi */
    r.edi = 0;
    r.ebx = 20;
    NW8(eng + 0x8eb8u, 0);
    do {
        kept_regs(r.ebx, r.esi, r.edi, r.ebp);            /* 0x90cfc0 pushes ecx and esi */
        NW32(sp - 0x10u, 2);                            /* 0x6bd773 push 2 */
        NW32(sp - 0x14u, 0x6bd77au);                    /* 0x6bd775 call 0x90cfc0 */
        r.eax = c_0090cfc0(sp - 0x14u, 0x6bd77au, r.ecx, 2);
        r.edx = cpu.edx;
        uint32_t c = (uint32_t)(int32_t)(int8_t)r.eax;  /* 0x6bd77a movsx ecx, al */
        c = r.edi + c * 5u * 4u;                        /* 0x6bd780, 0x6bd783 */
        r.edx = c * 0xdfu;                              /* 0x6bd786..0x6bd792: c * 8 - c, << 5, - c */
        r.ecx = eng + r.edx * 2u + 0x4796u;             /* 0x6bd794 */
        uint32_t flag = NR8(eng + r.edx * 2u + 0x47afu);  /* 0x6bd79b */
        r.edx = (r.edx & ~0xffu) | flag;
        if (!((int8_t)flag < 0)) {                      /* 0x6bd7a4 jl */
            uint32_t n = NR8(eng + 0x8eb8u);
            r.edx = (uint32_t)(int32_t)(int8_t)n;       /* 0x6bd7a6 */
            NW32(eng + r.edx * 4u + 0x8f7eu, r.ecx);  /* 0x6bd7ad */
            n = (n + 1u) & 0xffu;                       /* 0x6bd7b4, 0x6bd7ba */
            r.ecx = (r.ecx & ~0xffu) | n;
            NW8(eng + 0x8eb8u, n);                    /* 0x6bd7bc */
        }
        r.ecx = (r.eax & 0xffu) == 0;                   /* 0x6bd7c2..0x6bd7c6 */
        r.edx = r.ecx * 5u;                             /* 0x6bd7c9 mov eax, ecx; 0x6bd7cb */
        r.eax = r.edi + r.edx * 4u;                     /* 0x6bd7ce */
        r.ecx = r.eax * 0xdfu;                          /* 0x6bd7d1..0x6bd7dd */
        r.eax = eng + r.ecx * 2u + 0x4796u;             /* 0x6bd7df */
        flag = NR8(eng + r.ecx * 2u + 0x47afu);       /* 0x6bd7e6 */
        r.ecx = (r.ecx & ~0xffu) | flag;
        if (!((int8_t)flag < 0)) {                      /* 0x6bd7ef jl */
            uint32_t n = NR8(eng + 0x8eb8u);
            r.edx = (uint32_t)(int32_t)(int8_t)n;       /* 0x6bd7f1 */
            NW32(eng + r.edx * 4u + 0x8f7eu, r.eax);  /* 0x6bd7f8 */
            n = (n + 1u) & 0xffu;                       /* 0x6bd7ff, 0x6bd805 */
            r.eax = (r.eax & ~0xffu) | n;
            NW8(eng + 0x8eb8u, n);                    /* 0x6bd807 */
        }
        r.edi++;                                        /* 0x6bd80d */
    } while (--r.ebx);                                  /* 0x6bd80e, 0x6bd80f */
    NW32(0xb67a64u, eng);                             /* 0x6bd815 */
    NW32(sp - 0x10u, 0x6bd840u);                      /* 0x6bd81b push 0x6bd840 */
    r.eax = (uint32_t)(int32_t)(int8_t)NR8(eng + 0x8eb8u);             /* 0x6bd820 */
    NW32(sp - 0x14u, 4);                              /* 0x6bd827 push 4 */
    r.esi = eng + 0x8f7eu;                              /* 0x6bd829 */
    NW32(sp - 0x18u, r.eax);                          /* 0x6bd82f push eax */
    NW32(sp - 0x1cu, r.esi);                          /* 0x6bd830 push esi */
    NW32(sp - 0x20u, 0x6bd836u);                      /* 0x6bd831 call 0x945333 */
    qsort_945333(sp - 0x20u, &r);
    cpu.ecx = r.ecx;
    cpu.edx = r.edx;
    kept_regs(ebx0, esi0, edi0, r.ebp);                   /* 0x6bd839..0x6bd83b pop edi, esi, ebx */
    return r.eax;
}

/* ---- CM3_MATCH_ENGINE::update_offside_lines 0x6c3aa0 (thiscall, the engine, no arguments) ----
 * push ebx, esi, edi; edi = this; bl = 6 (0x6c3aa0..0x6c3aa5). The 20 players of the side at this + 0x6a6e (stride
 * 0x1be, 0x6c3aa7..0x6c3dd9): a player whose byte at +0x19 is not below 0 and whose get_position 0x717410 is not 1
 * gives bl = the largest of bl and its signed byte at +0x103. [this + 0x8eaf] = bl + 1 (0x6c3ddb..0x6c3de3).
 * bl = 5; the 20 players at this + 0x4796 the same way with the smallest (0x6c3de9..0x6c4114); [this + 0x8eb0] =
 * bl - 1 (0x6c4116, 0x6c4118). pop edi, esi, ebx; ret. The call of player k of the first side returns to
 * 0x6c3abe + 0x29 k, of the second to 0x6c3df9 + 0x29 k. eax, ecx and edx as the original leaves them. */
NATIVE_IMPL(006c3aa0);

static inline uint32_t offside_side(uint32_t sp, uint32_t first, uint32_t ra0, uint32_t bl, int most, NmRegs *r)
{
    uint32_t pl = first;
    for (uint32_t k = 0; k < 20; k++, pl += 0x1beu) {
        uint32_t al = NR8(pl + 0x19u);                /* 0x6c3aa7 and each mov al, [esi + 0x1d7] */
        r->eax = (r->eax & ~0xffu) | al;
        if ((int8_t)al < 0) continue;                   /* jl */
        NW32(sp - 0x10u, ra0 + 0x29u * k);              /* mov ecx, esi; call 0x717410 */
        r->eax = c_00717410(sp - 0x10u, ra0 + 0x29u * k, pl);
        r->ecx = cpu.ecx;
        r->edx = cpu.edx;
        if ((r->eax & 0xffffu) == 1) continue;          /* cmp ax, 1; je */
        al = NR8(pl + 0x103u);
        r->eax = (r->eax & ~0xffu) | al;
        if (most ? (int8_t)al > (int8_t)bl : (int8_t)al < (int8_t)bl) bl = al;   /* jle / jge */
    }
    return bl;
}

uint32_t n_006c3aa0(uint32_t sp, uint32_t ra, uint32_t ecx)
{
    (void)ra;
    NmRegs r = {cpu.eax, ecx, cpu.edx, cpu.ebx, cpu.esi, cpu.edi, cpu.ebp};
    NW32(sp - 4u, r.ebx);                             /* 0x6c3aa0 push ebx */
    NW32(sp - 8u, r.esi);                             /* 0x6c3aa1 push esi */
    NW32(sp - 0xcu, r.edi);                           /* 0x6c3aa2 push edi */
    uint32_t bl = offside_side(sp, ecx + 0x6a6eu, 0x6c3abeu, 6, 1, &r);
    NW8(ecx + 0x8eafu, bl + 1u);                      /* 0x6c3ddb inc bl; 0x6c3de3 */
    bl = offside_side(sp, ecx + 0x4796u, 0x6c3df9u, 5, 0, &r);
    NW8(ecx + 0x8eb0u, bl - 1u);                      /* 0x6c4116 dec bl; 0x6c4118 */
    cpu.ecx = r.ecx;
    cpu.edx = r.edx;
    return r.eax;
}

/* ---- CM3_MATCH_ENGINE::get_offside_margin 0x6c4130 (thiscall, the engine, one argument: a player, ret 4) ----
 * push ebx, push esi; esi = this; ecx = the player; eax = the ball holder [this + 0xf582]; bl = the player's signed
 * byte at +0x103, its line (0x6c4130..0x6c413e). The ball holder gives al = 0 (0x6c4144..0x6c414c). Else ecx = the
 * player and call 0x714d30 (0x6c414f), which gives al = its side byte at +0x27 (0x714d30, ret). Side 1: al =
 * [this + 0x8eb0] and eax -= ebx (0x6c4158..0x6c415f). Else cl = [this + 0x8eaf], al = bl, eax -= ecx
 * (0x6c4165..0x6c416e). The subtractions are on the whole registers, so eax keeps the high bytes of the ball holder
 * minus those of ebx or of the player. */
NATIVE_IMPL(006c4130);

uint32_t n_006c4130(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    (void)ra;
    uint32_t eng = ecx, pl = a1;
    NW32(sp - 4u, cpu.ebx);                           /* 0x6c4130 push ebx */
    NW32(sp - 8u, cpu.esi);                           /* 0x6c4131 push esi */
    uint32_t eax = NR32(eng + 0xf582u);
    uint32_t line = NR8(pl + 0x103u);
    uint32_t ebx = (cpu.ebx & ~0xffu) | line;           /* 0x6c413e */
    cpu.ecx = pl;
    if (pl == eax) return eax & ~0xffu;                 /* 0x6c4149 xor al, al */
    NW32(sp - 0xcu, 0x6c4154u);                       /* 0x6c414f call 0x714d30 */
    eax = (eax & ~0xffu) | NR8(pl + 0x27u);           /* 0x714d30 */
    if ((eax & 0xffu) == 1) {                           /* 0x6c4154 */
        eax = (eax & ~0xffu) | NR8(eng + 0x8eb0u);    /* 0x6c4158 */
        return eax - ebx;                               /* 0x6c415f */
    }
    uint32_t c = (pl & ~0xffu) | NR8(eng + 0x8eafu);  /* 0x6c4165 */
    cpu.ecx = c;
    eax = (eax & ~0xffu) | line;                        /* 0x6c416b mov al, bl */
    return eax - c;                                     /* 0x6c416e */
}
