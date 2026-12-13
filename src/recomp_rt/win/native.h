/* Native AI transfer search (issue 76, docs/research/2026-12-06-native-shortlist-plan.md).
 *
 * Host C versions of the functions of the shortlist search, reading and writing g_mem at the original's addresses.
 * RECOMP_NATIVE=on (default since 0.8.2) runs the native code; off runs the recompiled code; check runs, at each entry from
 * recompiled code into a native function (a root), the native code in this process and the recompiled function in
 * a forked child from the same state, and compares every byte of g_mem that either wrote, the random calls in order,
 * eax (st0 for a float result) and the kept registers (native_check.c). RECOMP_NATIVE_ONLY=<hex,hex,...> limits the
 * native set to those addresses; RECOMP_NATIVE_SKIP=<hex,...> leaves those out. RECOMP_NATIVE_EVERY=<n> checks one
 * root call in n (the others run native).
 *
 * The calling rule of every native function (native_set.h lists them):
 *   RET n_XXXXXXXX(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, ..., uint32_t ak)
 * sp is the esp that the original has at the entry of the function (the return address at [sp], a1 at [sp + 4]);
 * ra is that return address (some runtime wrappers decide by it); ecx is this for thiscall and 0 for the others.
 * RET is uint32_t (eax) or double (st0, for the float results).
 *
 * Native code calls a function of the set with c_XXXXXXXX (same arguments). It goes to the native function directly,
 * or through the recompiled code (f_XXXXXXXX with its runtime wrapper) when another runtime file wraps the function
 * and n_ does not give the wrapper's result (column 5 of native_set.h is 1), the function has no native version yet,
 * or ONLY or SKIP leave it out.
 * Native code calls a function outside the set with nx_call(f_XXXXXXXX, ...). Always pass the sp and ra that the
 * original has at that call, so that the callee's stack bytes land where the original puts them.
 *
 * Rules (the brief, "native AI transfer search"):
 * - Every utils_random 0x90cfc0 call in the same order with the same argument: c_0090cfc0.
 * - The same writes outside the stack. Stack bytes below the esp after the root's return may differ.
 * - x87: compute in double, in the original's order (precision control 53 bits); _ftol 0x945640 is n_ftol.
 * - Read each instruction of the original and cite its address in comments. */
#ifndef NATIVE_H
#define NATIVE_H

#include "win.h"

#include <math.h>
#include <stdint.h>

/* The x87 rounds each operation: no fused multiply-add in native code (clang on arm64 fuses a * b + c). */
#pragma STDC FP_CONTRACT OFF

extern int native_mode;                 /* 0 off, 1 on, 2 check */
extern int native_in_child;             /* the child of a check: all recompiled */
extern int native_depth;                /* > 0 while native code of a root runs */

/* The x87 _ftol 0x945640: truncation to int64, low word in eax. Out of range and NaN give 0x8000000000000000. */
static inline int64_t n_ftol64(double v)
{
    double r = trunc(v);
    return (r != r || r >= 9223372036854775808.0 || r < -9223372036854775808.0) ? INT64_MIN : (int64_t)r;
}
static inline uint32_t n_ftol(double v) { return (uint32_t)(uint64_t)n_ftol64(v); }

/* Memory of the game. */
#define NR8(a) rd8(g_mem, (a))
#define NR16(a) rd16(g_mem, (a))
#define NR32(a) rd32(g_mem, (a))
#define NW8(a, v) wr8(g_mem, (a), (v))
#define NW16(a, v) wr16(g_mem, (a), (v))
#define NW32(a, v) wr32(g_mem, (a), (v))
#define NRF32(a) rdf32(g_mem, (a))
#define NRF64(a) rdf64(g_mem, (a))
#define NWF32(a, v) wrf32(g_mem, (a), (v))
#define NWF64(a, v) wrf64(g_mem, (a), (v))

/* The random log of a check (native_check.c): each utils_random call, native or recompiled, while a check runs. */
extern int native_rand_rec;
void native_rand_log(uint32_t n, uint32_t r);

/* A fatal stop of native code (an unwinding, a case that the native code does not cover). */
void native_fatal(uint32_t addr, const char *why) __attribute__((noreturn));

/* Calls a recompiled function from native code. sp: the esp at the callee's entry, as the original has it; ra: the
 * original's return address (written at [sp]); the k arguments go to [sp + 4] up. Sets cpu.ecx, cpu.esp and
 * calls f. Gives eax; cpu.edx and the x87 state are as the callee left them. */
static inline uint32_t nx_call(RtFn f, uint32_t sp, uint32_t ra, uint32_t ecx, int k, const uint32_t *args)
{
    for (int i = 0; i < k; i++) wr32(g_mem, sp + 4u + 4u * (uint32_t)i, args[i]);
    wr32(g_mem, sp, ra);
    cpu.ecx = ecx;
    cpu.esp = sp;
    f();
    if (__builtin_expect(rt_unwinding, 0)) native_fatal(ra, "an unwinding passed native code");
    return cpu.eax;
}
/* The same for a callee with a float result: gives st0 and pops it. */
static inline double nx_call_f(RtFn f, uint32_t sp, uint32_t ra, uint32_t ecx, int k, const uint32_t *args)
{
    nx_call(f, sp, ra, ecx, k, args);
    double v = ST(0);
    fpop();
    return v;
}

/* The set: an index per function, the prototypes, and the callers c_XXXXXXXX. */
enum {
#define NFN(hex, k, pops, kind, wrapped) NI_##hex,
#include "native_set.h"
#undef NFN
    NI_COUNT
};
extern uint8_t native_ok[NI_COUNT];           /* 1: the native function exists and ONLY and SKIP allow it */
extern uint8_t native_direct[NI_COUNT];       /* 1: c_ calls the native function directly (ok, and column 5 not 1) */
uint32_t native_index_of(uint32_t addr);       /* NI_COUNT when not in the set */
void native_hold_bench(int on);   /* native_check.c: 1 runs the match engine and team selection recompiled (bench of 15) */

#define NATIVE_U32 uint32_t
#define NATIVE_F64 double
#define NX_CALL_U32 nx_call
#define NX_CALL_F64 nx_call_f
#define NFN_P0
#define NFN_P1 , uint32_t a1
#define NFN_P2 NFN_P1, uint32_t a2
#define NFN_P3 NFN_P2, uint32_t a3
#define NFN_P4 NFN_P3, uint32_t a4
#define NFN_P5 NFN_P4, uint32_t a5
#define NFN_P6 NFN_P5, uint32_t a6
#define NFN_P7 NFN_P6, uint32_t a7
#define NFN_P8 NFN_P7, uint32_t a8
#define NFN_P9 NFN_P8, uint32_t a9
#define NFN_P10 NFN_P9, uint32_t a10
#define NFN_P11 NFN_P10, uint32_t a11
#define NFN_P12 NFN_P11, uint32_t a12
#define NFN_P13 NFN_P12, uint32_t a13
#define NFN_P14 NFN_P13, uint32_t a14
#define NFN_P15 NFN_P14, uint32_t a15
#define NFN_A0
#define NFN_A1 , a1
#define NFN_A2 NFN_A1, a2
#define NFN_A3 NFN_A2, a3
#define NFN_A4 NFN_A3, a4
#define NFN_A5 NFN_A4, a5
#define NFN_A6 NFN_A5, a6
#define NFN_A7 NFN_A6, a7
#define NFN_A8 NFN_A7, a8
#define NFN_A9 NFN_A8, a9
#define NFN_A10 NFN_A9, a10
#define NFN_A11 NFN_A10, a11
#define NFN_A12 NFN_A11, a12
#define NFN_A13 NFN_A12, a13
#define NFN_A14 NFN_A13, a14
#define NFN_A15 NFN_A14, a15
#define NFN_V0 0
#define NFN_V1 a1
#define NFN_V2 NFN_V1, a2
#define NFN_V3 NFN_V2, a3
#define NFN_V4 NFN_V3, a4
#define NFN_V5 NFN_V4, a5
#define NFN_V6 NFN_V5, a6
#define NFN_V7 NFN_V6, a7
#define NFN_V8 NFN_V7, a8
#define NFN_V9 NFN_V8, a9
#define NFN_V10 NFN_V9, a10
#define NFN_V11 NFN_V10, a11
#define NFN_V12 NFN_V11, a12
#define NFN_V13 NFN_V12, a13
#define NFN_V14 NFN_V13, a14
#define NFN_V15 NFN_V14, a15
#define NFN(hex, k, pops, kind, wrapped)                                                                       \
    NATIVE_##kind n_##hex(uint32_t sp, uint32_t ra, uint32_t ecx NFN_P##k);                                    \
    void f_##hex(void);                                                                                        \
    void o_##hex(void);                                                                                        \
    void a_##hex(void);                                                                                        \
    extern const int n_has_##hex;                                                                              \
    static inline NATIVE_##kind c_##hex(uint32_t sp, uint32_t ra, uint32_t ecx NFN_P##k)                       \
    {                                                                                                          \
        if (native_direct[NI_##hex]) return n_##hex(sp, ra, ecx NFN_A##k);                                     \
        const uint32_t args_[] = {NFN_V##k};                                                                   \
        return NX_CALL_##kind(f_##hex, sp, ra, ecx, k, args_);                                                 \
    }
#include "native_set.h"
#undef NFN

/* An implementation file marks each function it writes, so that the wrapper takes the native path. */
#define NATIVE_IMPL(hex) const int n_has_##hex = 1

/* The entry from recompiled code: native, checked, or the recompiled function. Wrappers of other runtime files
 * (the fifth column) call NATIVE_OR(hex) where they called o_hex(). */
void native_run(uint32_t idx, RtFn orig, RtFn adapter);
#define NATIVE_OR(hex) do {                                                                                    \
        if (!native_ok[NI_##hex] || native_in_child)                                                           \
            o_##hex();                                                                                         \
        else if (native_mode == 1)                                                                             \
            a_##hex();                                                                                         \
        else                                                                                                   \
            native_run(NI_##hex, o_##hex, a_##hex);                                                            \
    } while (0)

#endif
