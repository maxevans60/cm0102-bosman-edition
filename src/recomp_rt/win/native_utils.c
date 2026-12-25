/* Native utils.cpp (native.h): utils_random 0x90cfc0 and the C library's rand() 0x946a04 that it calls.
 *
 * 0x90cfc0 utils_random, cdecl (int range): 0 when range is 0 (0x90cfc6..0x90cfce). Else the pool pointer
 * [0xde1f60] moves on by 4 (0x90cfcf..0x90cfdf); past the end [0xde2798] (unsigned, 0x90cfe5) it goes back to
 * 0xaa2454 and the offset [0xde1f5c] becomes rand() & 0xffff (0x90cfe7..0x90d001), else eax = the offset (0x90d008).
 * A range within -0xffff..0xffff (0x90d00d..0x90d01b): (offset + [pointer]) % range by idiv, negated when range is
 * not above 0 (0x90d01d..0x90d028). A larger range (0x90d02d..0x90d097): r = (offset + [pointer]) % 0xffff;
 * edi = _ftol(r * (range * [0x970a70])) by the x87 (0x90d03a..0x90d04e); t = range * 10 / 0xffff by the multiply
 * at 0x90d053..0x90d06b; edi += (random(t) + 5) / 10 (0x90d06e..0x90d08f); at most range - 1 (0x90d091..0x90d095).
 * The runtime wrapper (user32.c) also notes game work and ticks the window pump; this function does the same, and
 * stops when the hook of the UEFA draw is set (native code cannot give it the caller's edi).
 * 0x946a04 rand: [0xad6c30] = [0xad6c30] * 0x343fd + 0x269ec3; gives (seed >> 16) & 0x7fff (arithmetic shift). */
#include "native.h"

#define RND_PTR 0xde1f60u
#define RND_OFF 0xde1f5cu
#define RND_END 0xde2798u
#define RND_POOL 0xaa2454u
#define CRT_SEED 0xad6c30u

NATIVE_IMPL(0090cfc0);

static inline uint32_t crt_rand(void)
{
    uint32_t s = NR32(CRT_SEED) * 0x343fdu + 0x269ec3u;
    NW32(CRT_SEED, s);
    return (uint32_t)((int32_t)s >> 16) & 0x7fffu;
}

/* Any call: the end of the pool, a range out of 1..0xffff, the pump's turn, the log of a check. */
static __attribute__((noinline)) uint32_t random_any(uint32_t sp, uint32_t a1)
{
    if (win_work_ticks >= win_work_limit) win_work_pump();
    if (__builtin_expect(win_random_hook != NULL, 0)) native_fatal(0x90cfc0u, "the random hook is set");
    int32_t n = (int32_t)a1;
    uint32_t r;
    if (!n)
        r = 0;
    else {
        uint32_t p = NR32(RND_PTR) + 4u, off;
        NW32(RND_PTR, p);
        if (p > NR32(RND_END)) {
            NW32(RND_PTR, RND_POOL);
            p = RND_POOL;
            off = crt_rand() & 0xffffu;
            NW32(RND_OFF, off);
        } else
            off = NR32(RND_OFF);
        int32_t s = (int32_t)(off + NR32(p));
        if (n <= 0xffff && n >= -0xffff) {
            int32_t m = n == -1 ? 0 : s % n;         /* idiv: the remainder has the sign of the dividend */
            r = (uint32_t)(n > 0 ? m : -m);
            cpu.edx = r;                              /* 0x90d020 idiv, 0x90d026 neg edx: edx is the result */
        } else {
            int32_t m = s % 0xffff;
            double k;
            memcpy(&k, g_mem + 0x970a70u, 8);
            uint32_t esi0 = cpu.esi, edi0 = cpu.edi;
            NW32(sp - 0xcu, edi0);                    /* 0x90d02d push edi */
            NW32(sp - 4u, (uint32_t)m);               /* 0x90d03a mov [esp + 8], edx */
            /* 0x90d03e..0x90d04c on the x87 itself, so that its registers keep the original's values. */
            fpush((double)m);
            fpush((double)n);
            ST(0) = ST(0) * k;
            ST(1) = ST(1) * ST(0);
            fpop();
            int64_t f = n_ftol64(ST(0));
            fpop();
            /* 0x90d04e call _ftol at esp sp - 0x10: its push ebp, fnstcw, the control word with truncation and the
             * fistp qword (crt.c ftol_host). */
            NW32(sp - 0x10u, 0x90d053u);
            NW32(sp - 0x14u, cpu.ebp);
            NW16(sp - 0x16u, fpu.cw);
            NW16(sp - 0x18u, fpu.cw | 0x0c00u);
            wr64(g_mem, sp - 0x20u, (uint64_t)f);
            int32_t edi = (int32_t)(uint32_t)(uint64_t)f;
            int32_t c = (int32_t)((uint32_t)n * 10u);  /* lea ecx, [esi + esi*4]; shl ecx, 1 */
            int64_t prod = (int64_t)(int32_t)0x80008001 * (int64_t)c;
            int32_t edx = (int32_t)(prod >> 32) + c;
            edx >>= 15;
            edx += (int32_t)((uint32_t)edx >> 31);
            /* 0x90d06d: push edx; call 0x90cfc0 at esp0 - 0x10 (push ecx, esi, edi, edx, then the return address). */
            cpu.esi = (uint32_t)n;                    /* the registers of the original at the inner call */
            cpu.edi = (uint32_t)edi;
            NW32(sp - 0x10u, (uint32_t)edx);          /* 0x90d06d push edx */
            NW32(sp - 0x14u, 0x90d073u);              /* 0x90d06e call: the return address */
            int32_t q = (int32_t)c_0090cfc0(sp - 0x14u, 0x90d073u, (uint32_t)c, (uint32_t)edx) + 5;
            cpu.esi = esi0;                           /* 0x90d099..0x90d09a pop edi, pop esi */
            cpu.edi = edi0;
            int64_t p2 = (int64_t)0x66666667 * (int64_t)q;
            int32_t d = (int32_t)(p2 >> 32) >> 2;
            d += (int32_t)((uint32_t)d >> 31);
            edi += d;
            if (edi > n - 1) edi = n - 1;
            r = (uint32_t)edi;
            cpu.edx = (uint32_t)d;
        }
    }
    native_rand_log(a1, r);
    return r;
}

/* The match engine draws several hundred thousand numbers a match, so the usual call is a leaf of its own. */
uint32_t n_0090cfc0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    (void)ra;
    /* The stack words of the original: the game reads leftover stack bytes later, so they stay. 0x90cfc0 push ecx,
     * 0x90cfc1 push esi. ecx is the caller's ecx (the adapter gives cpu.ecx; a native caller passes the original's). */
    NW32(sp - 4u, ecx);
    NW32(sp - 8u, cpu.esi);
    win_game_work();
    uint32_t p = NR32(RND_PTR) + 4u;
    if (__builtin_expect(++win_work_ticks >= win_work_limit || a1 - 1u >= 0xffffu || p > NR32(RND_END) ||
                         win_random_hook || native_rand_rec, 0))
        return random_any(sp, a1);
    NW32(RND_PTR, p);
    uint32_t r = (uint32_t)((int32_t)(NR32(RND_OFF) + NR32(p)) % (int32_t)a1);
    cpu.edx = r;
    return r;
}
