/* Written by tools/recomp/native_from_gen.py from the generated C of 0x6e2000. Do not edit: run the
 * script again (docs/research/2026-12-06-nm-teamsel.md). The comments are the original's instructions. */
#include "native.h"

#pragma STDC FP_CONTRACT OFF

/* The x87 stack: x0 is the register at depth 1 below the top at the entry (top0), x1 at depth 2, and so on. */
#define X87_OUT(d) do { fpu.st[(top0 - 1u) & 7u] = x0; fpu.top = (top0 - (d)) & 7u; fpu.sw = fsw; } while (0)
#define X87_IN(d) do { x0 = fpu.st[(top0 - 1u) & 7u]; fsw = fpu.sw; if (__builtin_expect(fpu.top != ((top0 - (d)) & 7u), 0)) native_fatal(0x006e2000u, "the x87 depth after a call"); } while (0)

static inline __attribute__((always_inline)) void fcmp(uint16_t *sw, double a, double b)
{
    uint16_t c = 0;
    if (a != a || b != b) c = 0x4500;
    else if (a < b) c = 0x0100;
    else if (a == b) c = 0x4000;
    *sw = (uint16_t)((*sw & ~0x4700) | c);
}

void f_005fed50(void);
void f_006e2000(void);
void f_006e2f20(void);
void f_009452ca(void);
void f_00945501(void);

NATIVE_IMPL(006e2000);

uint32_t n_006e2000(uint32_t sp, uint32_t ra, uint32_t ecx_in, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13, uint32_t a14, uint32_t a15)
{
    uint8_t *const M = g_mem;
    W32(sp, ra); W32(sp + 4u, a1); W32(sp + 8u, a2); W32(sp + 12u, a3); W32(sp + 16u, a4); W32(sp + 20u, a5); W32(sp + 24u, a6); W32(sp + 28u, a7); W32(sp + 32u, a8); W32(sp + 36u, a9); W32(sp + 40u, a10); W32(sp + 44u, a11); W32(sp + 48u, a12); W32(sp + 52u, a13); W32(sp + 56u, a14); W32(sp + 60u, a15);
    uint32_t eax = cpu.eax, ecx = ecx_in, edx = cpu.edx, ebx = cpu.ebx;
    uint32_t esp = sp, ebp = cpu.ebp, esi = cpu.esi, edi = cpu.edi;
    uint32_t ad = 0, t0 = 0, t1 = 0, t2 = 0, t3 = 0; uint64_t q0 = 0; double d0 = 0;
    Flags F = {K_RAW | SZ4, 0, 0, 2, 0};
    const uint32_t top0 = fpu.top;
    uint16_t fsw = fpu.sw;
    double x0 = fpu.st[(top0 - 1u) & 7u];
    (void)ad; (void)t0; (void)t1; (void)t2; (void)t3; (void)q0; (void)d0; (void)M; (void)F;
L_6e2000:
    /* 6e2000: sub esp, 0x124 */
    t0 = esp; t1 = 0x124u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2006: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e2007: mov bl, byte ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e200e: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e200f: mov ebp, dword ptr [esp + 0x15c] */
    ad = (uint32_t)(esp + 0x15cu);
    ebp = R32(ad);
    /* 6e2016: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e2017: push edi */
    t0 = edi; esp -= 4; W32(esp, t0);
    /* 6e2018: xor edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edi = t2;
    /* 6e201a: mov dword ptr [esp + 0x64], 0x2710 */
    ad = (uint32_t)(esp + 0x64u);
    W32(ad, 0x2710u);
    /* 6e2022: cmp ebp, edi */
    t0 = ebp; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2024: mov dword ptr [esp + 0x44], edi */
    ad = (uint32_t)(esp + 0x44u);
    W32(ad, edi);
    /* 6e2028: mov byte ptr [esp + 0x13], 0 */
    ad = (uint32_t)(esp + 0x13u);
    W8(ad, 0x0u);
    /* 6e202d: mov byte ptr [esp + 0x1e], 0 */
    ad = (uint32_t)(esp + 0x1eu);
    W8(ad, 0x0u);
    /* 6e2032: mov byte ptr [esp + 0x1f], 0 */
    ad = (uint32_t)(esp + 0x1fu);
    W8(ad, 0x0u);
    /* 6e2037: mov byte ptr [esp + 0x16], 0 */
    ad = (uint32_t)(esp + 0x16u);
    W8(ad, 0x0u);
    /* 6e203c: mov dword ptr [esp + 0x34], edi */
    ad = (uint32_t)(esp + 0x34u);
    W32(ad, edi);
    /* 6e2040: jne 0x6e2069 */
    if (!cc_e(F)) goto L_6e2069;
L_6e2042:
    /* 6e2042: movsx ecx, byte ptr [esp + 0x148] */
    ad = (uint32_t)(esp + 0x148u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e204a: movsx eax, bl */
    eax = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e204d: add eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e204f: cmp eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2051: je 0x6e2062 */
    if (cc_e(F)) goto L_6e2062;
L_6e2053:
    /* 6e2053: push 8 */
    t0 = 0x8u; esp -= 4; W32(esp, t0);
    /* 6e2055: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2056: call 0x945501 */
    esp -= 4; W32(esp, 0x6e205bu); X87_OUT(0); SYNC(); f_00945501(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e205b: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e205e: mov ebp, eax */
    ebp = eax;
    /* 6e2060: jmp 0x6e2064 */
    goto L_6e2064;
L_6e2062:
    /* 6e2062: xor ebp, ebp */
    t0 = ebp; t1 = ebp;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ebp = t2;
L_6e2064:
    /* 6e2064: mov byte ptr [esp + 0x1f], 1 */
    ad = (uint32_t)(esp + 0x1fu);
    W8(ad, 0x1u);
L_6e2069:
    /* 6e2069: mov esi, dword ptr [esp + 0x168] */
    ad = (uint32_t)(esp + 0x168u);
    esi = R32(ad);
    /* 6e2070: cmp esi, edi */
    t0 = esi; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2072: jne 0x6e20a2 */
    if (!cc_e(F)) goto L_6e20a2;
L_6e2074:
    /* 6e2074: movsx eax, byte ptr [esp + 0x148] */
    ad = (uint32_t)(esp + 0x148u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e207c: movsx edx, bl */
    edx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e207f: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e2081: cmp eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2083: je 0x6e2094 */
    if (cc_e(F)) goto L_6e2094;
L_6e2085:
    /* 6e2085: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e2087: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2088: call 0x945501 */
    esp -= 4; W32(esp, 0x6e208du); X87_OUT(0); SYNC(); f_00945501(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e208d: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2090: mov esi, eax */
    esi = eax;
    /* 6e2092: jmp 0x6e2096 */
    goto L_6e2096;
L_6e2094:
    /* 6e2094: xor esi, esi */
    t0 = esi; t1 = esi;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    esi = t2;
L_6e2096:
    /* 6e2096: mov dword ptr [esp + 0x168], esi */
    ad = (uint32_t)(esp + 0x168u);
    W32(ad, esi);
    /* 6e209d: mov byte ptr [esp + 0x1e], 1 */
    ad = (uint32_t)(esp + 0x1eu);
    W8(ad, 0x1u);
L_6e20a2:
    /* 6e20a2: cmp dword ptr [esp + 0x170], edi */
    ad = (uint32_t)(esp + 0x170u);
    t0 = R32(ad); t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e20a9: jne 0x6e20dd */
    if (!cc_e(F)) goto L_6e20dd;
L_6e20ab:
    /* 6e20ab: movsx edx, byte ptr [esp + 0x148] */
    ad = (uint32_t)(esp + 0x148u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e20b3: movsx ecx, bl */
    ecx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e20b6: lea eax, [ecx + edx] */
    eax = (uint32_t)(ecx + edx);
    /* 6e20b9: cmp eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e20bb: je 0x6e20d1 */
    if (cc_e(F)) goto L_6e20d1;
L_6e20bd:
    /* 6e20bd: push 2 */
    t0 = 0x2u; esp -= 4; W32(esp, t0);
    /* 6e20bf: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e20c0: call 0x945501 */
    esp -= 4; W32(esp, 0x6e20c5u); X87_OUT(0); SYNC(); f_00945501(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e20c5: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e20c8: mov dword ptr [esp + 0x170], eax */
    ad = (uint32_t)(esp + 0x170u);
    W32(ad, eax);
    /* 6e20cf: jmp 0x6e20d8 */
    goto L_6e20d8;
L_6e20d1:
    /* 6e20d1: mov dword ptr [esp + 0x170], edi */
    ad = (uint32_t)(esp + 0x170u);
    W32(ad, edi);
L_6e20d8:
    /* 6e20d8: mov byte ptr [esp + 0x16], 1 */
    ad = (uint32_t)(esp + 0x16u);
    W8(ad, 0x1u);
L_6e20dd:
    /* 6e20dd: cmp byte ptr [esp + 0x13c], 1 */
    ad = (uint32_t)(esp + 0x13cu);
    t0 = R8(ad); t1 = 0x1u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e20e5: jge 0x6e2156 */
    if (!cc_l(F)) goto L_6e2156;
L_6e20e7:
    /* 6e20e7: movsx ecx, byte ptr [esp + 0x148] */
    ad = (uint32_t)(esp + 0x148u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e20ef: movsx eax, bl */
    eax = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e20f2: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e20f4: cmp ecx, edi */
    t0 = ecx; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e20f6: je 0x6e2103 */
    if (cc_e(F)) goto L_6e2103;
L_6e20f8:
    /* 6e20f8: mov edi, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    edi = R32(ad);
    /* 6e20ff: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e2101: rep stosd dword ptr es:[edi], eax */
    rt_rep_stos(M, 4, &ecx, &edi, eax);
L_6e2103:
    /* 6e2103: mov al, byte ptr [esp + 0x1e] */
    ad = (uint32_t)(esp + 0x1eu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2107: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2109: je 0x6e2118 */
    if (cc_e(F)) goto L_6e2118;
L_6e210b:
    /* 6e210b: test esi, esi */
    t0 = esi; t1 = esi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e210d: je 0x6e2118 */
    if (cc_e(F)) goto L_6e2118;
L_6e210f:
    /* 6e210f: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e2110: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2115u); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2115: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e2118:
    /* 6e2118: mov al, byte ptr [esp + 0x1f] */
    ad = (uint32_t)(esp + 0x1fu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e211c: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e211e: je 0x6e212d */
    if (cc_e(F)) goto L_6e212d;
L_6e2120:
    /* 6e2120: test ebp, ebp */
    t0 = ebp; t1 = ebp;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2122: je 0x6e212d */
    if (cc_e(F)) goto L_6e212d;
L_6e2124:
    /* 6e2124: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e2125: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e212au); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e212a: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e212d:
    /* 6e212d: mov al, byte ptr [esp + 0x16] */
    ad = (uint32_t)(esp + 0x16u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2131: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2133: je 0x6e2149 */
    if (cc_e(F)) goto L_6e2149;
L_6e2135:
    /* 6e2135: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e213c: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e213e: je 0x6e2149 */
    if (cc_e(F)) goto L_6e2149;
L_6e2140:
    /* 6e2140: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2141: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2146u); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2146: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e2149:
    /* 6e2149: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e214a: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e214b: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e214c: xor al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e214e: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e214f: add esp, 0x124 */
    t0 = esp; t1 = 0x124u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2155: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e2156:
    /* 6e2156: movsx esi, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    esi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e215e: push 4 */
    t0 = 0x4u; esp -= 4; W32(esp, t0);
    /* 6e2160: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e2161: mov dword ptr [esp + 0x50], esi */
    ad = (uint32_t)(esp + 0x50u);
    W32(ad, esi);
    /* 6e2165: call 0x945501 */
    esp -= 4; W32(esp, 0x6e216au); X87_OUT(0); SYNC(); f_00945501(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e216a: mov ebx, dword ptr [esp + 0x160] */
    ad = (uint32_t)(esp + 0x160u);
    ebx = R32(ad);
    /* 6e2171: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2174: cmp ebx, edi */
    t0 = ebx; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2176: mov dword ptr [esp + 0x5c], eax */
    ad = (uint32_t)(esp + 0x5cu);
    W32(ad, eax);
    /* 6e217a: je 0x6e21c1 */
    if (cc_e(F)) goto L_6e21c1;
L_6e217c:
    /* 6e217c: mov cl, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2183: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2185: jle 0x6e21c1 */
    if (cc_le(F)) goto L_6e21c1;
L_6e2187:
    /* 6e2187: mov edi, dword ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    edi = R32(ad);
    /* 6e218e: mov edx, eax */
    edx = eax;
    /* 6e2190: sub edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e2192: mov dword ptr [esp + 0x18], esi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, esi);
L_6e2196:
    /* 6e2196: mov ecx, dword ptr [ebx + 0x23] */
    ad = (uint32_t)(ebx + 0x23u);
    ecx = R32(ad);
    /* 6e2199: mov esi, dword ptr [edi + edx] */
    ad = (uint32_t)(edi + edx);
    esi = R32(ad);
    /* 6e219c: xor al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
L_6e219e:
    /* 6e219e: cmp dword ptr [ecx + 0x69], esi */
    ad = (uint32_t)(ecx + 0x69u);
    t0 = R32(ad); t1 = esi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e21a1: je 0x6e21b1 */
    if (cc_e(F)) goto L_6e21b1;
L_6e21a3:
    /* 6e21a3: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e21a5: add ecx, 0x1be */
    t0 = ecx; t1 = 0x1beu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e21ab: cmp al, 0x14 */
    t0 = (eax & 0xffu); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e21ad: jl 0x6e219e */
    if (cc_l(F)) goto L_6e219e;
L_6e21af:
    /* 6e21af: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
L_6e21b1:
    /* 6e21b1: mov eax, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    eax = R32(ad);
    /* 6e21b5: mov dword ptr [edx], ecx */
    ad = (uint32_t)(edx);
    W32(ad, ecx);
    /* 6e21b7: add edx, 4 */
    t0 = edx; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e21ba: dec eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e21bb: mov dword ptr [esp + 0x18], eax */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, eax);
    /* 6e21bf: jne 0x6e2196 */
    if (!cc_e(F)) goto L_6e2196;
L_6e21c1:
    /* 6e21c1: test dword ptr [esp + 0x150], 0x400000 */
    ad = (uint32_t)(esp + 0x150u);
    t0 = R32(ad); t1 = 0x400000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e21cc: mov eax, dword ptr [esp + 0x154] */
    ad = (uint32_t)(esp + 0x154u);
    eax = R32(ad);
    /* 6e21d3: je 0x6e220d */
    if (cc_e(F)) goto L_6e220d;
L_6e21d5:
    /* 6e21d5: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e21d7: je 0x6e220d */
    if (cc_e(F)) goto L_6e220d;
L_6e21d9:
    /* 6e21d9: mov eax, dword ptr [eax + 0xcf] */
    ad = (uint32_t)(eax + 0xcfu);
    eax = R32(ad);
    /* 6e21df: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e21e1: je 0x6e220d */
    if (cc_e(F)) goto L_6e220d;
L_6e21e3:
    /* 6e21e3: mov edx, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    edx = R32(ad);
    /* 6e21e9: mov ecx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ecx = R32(ad);
    /* 6e21eb: lea esi, [edx - 0x10] */
    esi = (uint32_t)(edx + 0xfffffff0u);
    /* 6e21ee: cmp ecx, esi */
    t0 = ecx; t1 = esi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e21f0: jl 0x6e220d */
    if (cc_l(F)) goto L_6e220d;
L_6e21f2:
    /* 6e21f2: cmp ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e21f4: jge 0x6e220d */
    if (!cc_l(F)) goto L_6e220d;
L_6e21f6:
    /* 6e21f6: mov cl, byte ptr [eax + 0x5f] */
    ad = (uint32_t)(eax + 0x5fu);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e21f9: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e21fb: je 0x6e220d */
    if (cc_e(F)) goto L_6e220d;
L_6e21fd:
    /* 6e21fd: mov ecx, dword ptr [0xb63c98] */
    ad = (uint32_t)(0xb63c98u);
    ecx = R32(ad);
    /* 6e2203: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2204: call 0x5fed50 */
    esp -= 4; W32(esp, 0x6e2209u); X87_OUT(0); SYNC(); f_005fed50(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2209: mov dword ptr [esp + 0x34], eax */
    ad = (uint32_t)(esp + 0x34u);
    W32(ad, eax);
L_6e220d:
    /* 6e220d: mov edx, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    edx = R32(ad);
    /* 6e2211: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e2213: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2214: call 0x945501 */
    esp -= 4; W32(esp, 0x6e2219u); X87_OUT(0); SYNC(); f_00945501(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2219: mov bl, byte ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2220: mov esi, eax */
    esi = eax;
    /* 6e2222: movsx eax, byte ptr [esp + 0x150] */
    ad = (uint32_t)(esp + 0x150u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e222a: movsx edx, bl */
    edx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e222d: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2230: mov dword ptr [esp + 0x3c], esi */
    ad = (uint32_t)(esp + 0x3cu);
    W32(ad, esi);
    /* 6e2234: lea ecx, [eax + edx] */
    ecx = (uint32_t)(eax + edx);
    /* 6e2237: mov dword ptr [esp + 0x60], edx */
    ad = (uint32_t)(esp + 0x60u);
    W32(ad, edx);
    /* 6e223b: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e223d: mov dword ptr [esp + 0x68], ecx */
    ad = (uint32_t)(esp + 0x68u);
    W32(ad, ecx);
    /* 6e2241: je 0x6e224e */
    if (cc_e(F)) goto L_6e224e;
L_6e2243:
    /* 6e2243: mov edi, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    edi = R32(ad);
    /* 6e224a: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e224c: rep stosd dword ptr es:[edi], eax */
    rt_rep_stos(M, 4, &ecx, &edi, eax);
L_6e224e:
    /* 6e224e: test bl, bl */
    t0 = (ebx & 0xffu); t1 = (ebx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2250: jne 0x6e22cd */
    if (!cc_e(F)) goto L_6e22cd;
L_6e2252:
    /* 6e2252: mov al, byte ptr [esp + 0x148] */
    ad = (uint32_t)(esp + 0x148u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2259: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e225b: jne 0x6e22cd */
    if (!cc_e(F)) goto L_6e22cd;
L_6e225d:
    /* 6e225d: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e225e: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2263u); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2263: mov al, byte ptr [esp + 0x22] */
    ad = (uint32_t)(esp + 0x22u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2267: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e226a: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e226c: je 0x6e2282 */
    if (cc_e(F)) goto L_6e2282;
L_6e226e:
    /* 6e226e: mov eax, dword ptr [esp + 0x168] */
    ad = (uint32_t)(esp + 0x168u);
    eax = R32(ad);
    /* 6e2275: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2277: je 0x6e2282 */
    if (cc_e(F)) goto L_6e2282;
L_6e2279:
    /* 6e2279: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e227a: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e227fu); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e227f: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e2282:
    /* 6e2282: mov al, byte ptr [esp + 0x1f] */
    ad = (uint32_t)(esp + 0x1fu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2286: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2288: je 0x6e2297 */
    if (cc_e(F)) goto L_6e2297;
L_6e228a:
    /* 6e228a: test ebp, ebp */
    t0 = ebp; t1 = ebp;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e228c: je 0x6e2297 */
    if (cc_e(F)) goto L_6e2297;
L_6e228e:
    /* 6e228e: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e228f: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2294u); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2294: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e2297:
    /* 6e2297: mov al, byte ptr [esp + 0x16] */
    ad = (uint32_t)(esp + 0x16u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e229b: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e229d: je 0x6e22b3 */
    if (cc_e(F)) goto L_6e22b3;
L_6e229f:
    /* 6e229f: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e22a6: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e22a8: je 0x6e22b3 */
    if (cc_e(F)) goto L_6e22b3;
L_6e22aa:
    /* 6e22aa: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e22ab: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e22b0u); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e22b0: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e22b3:
    /* 6e22b3: mov ecx, dword ptr [esp + 0x5c] */
    ad = (uint32_t)(esp + 0x5cu);
    ecx = R32(ad);
    /* 6e22b7: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e22b8: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e22bdu); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e22bd: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e22c0: xor al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e22c2: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e22c3: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e22c4: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e22c5: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e22c6: add esp, 0x124 */
    t0 = esp; t1 = 0x124u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e22cc: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e22cd:
    /* 6e22cd: mov cl, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e22d4: mov bl, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e22db: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e22dd: cmp bl, cl */
    t0 = (ebx & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e22df: mov byte ptr [esp + 0x14], 0 */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, 0x0u);
    /* 6e22e4: jge 0x6e260f */
    if (!cc_l(F)) goto L_6e260f;
L_6e22ea:
    /* 6e22ea: mov cl, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e22f1: mov bl, byte ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e22f5: cmp bl, cl */
    t0 = (ebx & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e22f7: jge 0x6e255b */
    if (!cc_l(F)) goto L_6e255b;
L_6e22fd:
    /* 6e22fd: cmp eax, 0x2710 */
    t0 = eax; t1 = 0x2710u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2302: jge 0x6e255b */
    if (!cc_l(F)) goto L_6e255b;
L_6e2308:
    /* 6e2308: inc eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e2309: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e230b: mov dword ptr [esp + 0x50], eax */
    ad = (uint32_t)(esp + 0x50u);
    W32(ad, eax);
    /* 6e230f: jle 0x6e22ea */
    if (cc_le(F)) goto L_6e22ea;
L_6e2311:
    /* 6e2311: mov ecx, dword ptr [esp + 0x5c] */
    ad = (uint32_t)(esp + 0x5cu);
    ecx = R32(ad);
    /* 6e2315: mov eax, dword ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    eax = R32(ad);
    /* 6e231c: mov edx, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    edx = R32(ad);
    /* 6e2320: mov dword ptr [esp + 0x20], ecx */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, ecx);
    /* 6e2324: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e2326: mov ecx, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    ecx = R32(ad);
    /* 6e232a: mov dword ptr [esp + 0x28], edx */
    ad = (uint32_t)(esp + 0x28u);
    W32(ad, edx);
    /* 6e232e: mov dword ptr [esp + 0x58], eax */
    ad = (uint32_t)(esp + 0x58u);
    W32(ad, eax);
    /* 6e2332: mov dword ptr [esp + 0x18], ecx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, ecx);
    /* 6e2336: jmp 0x6e233c */
    goto L_6e233c;
L_6e2338:
    /* 6e2338: mov eax, dword ptr [esp + 0x58] */
    ad = (uint32_t)(esp + 0x58u);
    eax = R32(ad);
L_6e233c:
    /* 6e233c: mov edx, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    edx = R32(ad);
    /* 6e2340: cmp byte ptr [edx], 0 */
    ad = (uint32_t)(edx);
    t0 = R8(ad); t1 = 0x0u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2343: jne 0x6e252b */
    if (!cc_e(F)) goto L_6e252b;
L_6e2349:
    /* 6e2349: mov ecx, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    ecx = R32(ad);
    /* 6e234d: mov byte ptr [esp + 0x13], 0xff */
    ad = (uint32_t)(esp + 0x13u);
    W8(ad, 0xffu);
    /* 6e2352: mov eax, dword ptr [ecx + eax] */
    ad = (uint32_t)(ecx + eax);
    eax = R32(ad);
    /* 6e2355: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2357: mov dword ptr [esp + 0x54], eax */
    ad = (uint32_t)(esp + 0x54u);
    W32(ad, eax);
    /* 6e235b: je 0x6e252b */
    if (cc_e(F)) goto L_6e252b;
L_6e2361:
    /* 6e2361: mov eax, dword ptr [eax + 0x61] */
    ad = (uint32_t)(eax + 0x61u);
    eax = R32(ad);
    /* 6e2364: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2366: mov dword ptr [esp + 0x40], eax */
    ad = (uint32_t)(esp + 0x40u);
    W32(ad, eax);
    /* 6e236a: je 0x6e252b */
    if (cc_e(F)) goto L_6e252b;
L_6e2370:
    /* 6e2370: mov al, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2377: mov byte ptr [esp + 0x15], 0 */
    ad = (uint32_t)(esp + 0x15u);
    W8(ad, 0x0u);
    /* 6e237c: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e237e: jle 0x6e252b */
    if (cc_le(F)) goto L_6e252b;
L_6e2384:
    /* 6e2384: mov edi, dword ptr [esp + 0x140] */
    ad = (uint32_t)(esp + 0x140u);
    edi = R32(ad);
    /* 6e238b: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e2392: mov edx, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    edx = R32(ad);
    /* 6e2399: mov ebx, dword ptr [esp + 0x168] */
    ad = (uint32_t)(esp + 0x168u);
    ebx = R32(ad);
    /* 6e23a0: sub eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e23a2: mov dword ptr [esp + 0x2c], edx */
    ad = (uint32_t)(esp + 0x2cu);
    W32(ad, edx);
    /* 6e23a6: mov esi, ebp */
    esi = ebp;
    /* 6e23a8: mov dword ptr [esp + 0x24], eax */
    ad = (uint32_t)(esp + 0x24u);
    W32(ad, eax);
L_6e23ac:
    /* 6e23ac: mov ecx, dword ptr [esp + 0x24] */
    ad = (uint32_t)(esp + 0x24u);
    ecx = R32(ad);
    /* 6e23b0: mov eax, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    eax = R32(ad);
    /* 6e23b4: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e23b5: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e23bc: mov dx, word ptr [ecx + edi] */
    ad = (uint32_t)(ecx + edi);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e23c0: mov cl, byte ptr [ebx] */
    ad = (uint32_t)(ebx);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e23c2: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e23c3: mov edx, dword ptr [esi + 4] */
    ad = (uint32_t)(esi + 0x4u);
    edx = R32(ad);
    /* 6e23c6: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e23c7: mov eax, dword ptr [esi] */
    ad = (uint32_t)(esi);
    eax = R32(ad);
    /* 6e23c9: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e23ca: mov ecx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    ecx = R32(ad);
    /* 6e23d1: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e23d2: mov edx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    edx = R32(ad);
    /* 6e23d9: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e23da: mov eax, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    eax = R32(ad);
    /* 6e23e1: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e23e3: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e23e4: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e23eb: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e23ec: mov dx, word ptr [edi] */
    ad = (uint32_t)(edi);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e23ef: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e23f0: mov eax, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    eax = R32(ad);
    /* 6e23f4: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e23f5: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e23f6: mov edx, dword ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    edx = R32(ad);
    /* 6e23fa: mov ecx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ecx = R32(ad);
    /* 6e23fc: mov eax, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    eax = R32(ad);
    /* 6e2403: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2404: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2405: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2406: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e240bu); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e240b: mov dword ptr [esp + 0x74], eax */
    ad = (uint32_t)(esp + 0x74u);
    W32(ad, eax);
    /* 6e240f: mov al, byte ptr [esp + 0x4f] */
    ad = (uint32_t)(esp + 0x4fu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2413: add esp, 0x3c */
    t0 = esp; t1 = 0x3cu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2416: cmp al, 0xff */
    t0 = (eax & 0xffu); t1 = 0xffu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2418: je 0x6e2426 */
    if (cc_e(F)) goto L_6e2426;
L_6e241a:
    /* 6e241a: mov ecx, dword ptr [esp + 0x38] */
    ad = (uint32_t)(esp + 0x38u);
    ecx = R32(ad);
    /* 6e241e: mov eax, dword ptr [esp + 0x44] */
    ad = (uint32_t)(esp + 0x44u);
    eax = R32(ad);
    /* 6e2422: cmp ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2424: jle 0x6e24a2 */
    if (cc_le(F)) goto L_6e24a2;
L_6e2426:
    /* 6e2426: mov edx, dword ptr [esp + 0x2c] */
    ad = (uint32_t)(esp + 0x2cu);
    edx = R32(ad);
    /* 6e242a: mov eax, dword ptr [edx] */
    ad = (uint32_t)(edx);
    eax = R32(ad);
    /* 6e242c: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e242e: je 0x6e2492 */
    if (cc_e(F)) goto L_6e2492;
L_6e2430:
    /* 6e2430: mov ecx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    ecx = R32(ad);
    /* 6e2434: mov edx, dword ptr [esp + 0x24] */
    ad = (uint32_t)(esp + 0x24u);
    edx = R32(ad);
    /* 6e2438: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2439: mov cx, word ptr [edx + edi] */
    ad = (uint32_t)(edx + edi);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e243d: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e2444: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2445: mov cl, byte ptr [ebx] */
    ad = (uint32_t)(ebx);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2447: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2448: mov edx, dword ptr [esi + 4] */
    ad = (uint32_t)(esi + 0x4u);
    edx = R32(ad);
    /* 6e244b: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e244c: mov ecx, dword ptr [esi] */
    ad = (uint32_t)(esi);
    ecx = R32(ad);
    /* 6e244e: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e244f: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e2456: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2457: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e245e: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e2460: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2461: mov edx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    edx = R32(ad);
    /* 6e2468: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2469: mov ecx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    ecx = R32(ad);
    /* 6e2470: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2471: mov dx, word ptr [edi] */
    ad = (uint32_t)(edi);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2474: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2475: mov ecx, dword ptr [esp + 0x4c] */
    ad = (uint32_t)(esp + 0x4cu);
    ecx = R32(ad);
    /* 6e2479: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e247a: mov edx, dword ptr [ecx] */
    ad = (uint32_t)(ecx);
    edx = R32(ad);
    /* 6e247c: mov ecx, dword ptr [eax + 0x61] */
    ad = (uint32_t)(eax + 0x61u);
    ecx = R32(ad);
    /* 6e247f: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2480: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2481: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2482: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e2487u); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2487: mov ecx, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    ecx = R32(ad);
    /* 6e248b: add esp, 0x3c */
    t0 = esp; t1 = 0x3cu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e248e: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2490: jge 0x6e24a2 */
    if (!cc_l(F)) goto L_6e24a2;
L_6e2492:
    /* 6e2492: mov dl, byte ptr [esp + 0x15] */
    ad = (uint32_t)(esp + 0x15u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2496: mov eax, dword ptr [esp + 0x38] */
    ad = (uint32_t)(esp + 0x38u);
    eax = R32(ad);
    /* 6e249a: mov byte ptr [esp + 0x13], dl */
    ad = (uint32_t)(esp + 0x13u);
    W8(ad, (edx & 0xffu));
    /* 6e249e: mov dword ptr [esp + 0x44], eax */
    ad = (uint32_t)(esp + 0x44u);
    W32(ad, eax);
L_6e24a2:
    /* 6e24a2: mov al, byte ptr [esp + 0x15] */
    ad = (uint32_t)(esp + 0x15u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e24a6: mov edx, dword ptr [esp + 0x2c] */
    ad = (uint32_t)(esp + 0x2cu);
    edx = R32(ad);
    /* 6e24aa: mov cl, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e24b1: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e24b3: inc ebx */
    t3 = f_cf(F); t0 = ebx; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    ebx = t2;
    /* 6e24b4: add esi, 8 */
    t0 = esi; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esi = t2;
    /* 6e24b7: add edi, 2 */
    t0 = edi; t1 = 0x2u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e24ba: add edx, 4 */
    t0 = edx; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e24bd: cmp al, cl */
    t0 = (eax & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e24bf: mov byte ptr [esp + 0x15], al */
    ad = (uint32_t)(esp + 0x15u);
    W8(ad, (eax & 0xffu));
    /* 6e24c3: mov dword ptr [esp + 0x2c], edx */
    ad = (uint32_t)(esp + 0x2cu);
    W32(ad, edx);
    /* 6e24c7: jl 0x6e23ac */
    if (cc_l(F)) goto L_6e23ac;
L_6e24cd:
    /* 6e24cd: mov al, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e24d1: cmp al, 0xff */
    t0 = (eax & 0xffu); t1 = 0xffu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e24d3: jle 0x6e252b */
    if (cc_le(F)) goto L_6e252b;
L_6e24d5:
    /* 6e24d5: mov edx, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    edx = R32(ad);
    /* 6e24dc: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e24df: mov eax, dword ptr [edx + ecx*4] */
    ad = (uint32_t)(edx + ecx * 4u);
    eax = R32(ad);
    /* 6e24e2: lea edi, [edx + ecx*4] */
    edi = (uint32_t)(edx + ecx * 4u);
    /* 6e24e5: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e24e7: je 0x6e2514 */
    if (cc_e(F)) goto L_6e2514;
L_6e24e9:
    /* 6e24e9: mov eax, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    eax = R32(ad);
    /* 6e24ed: mov ecx, dword ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    ecx = R32(ad);
    /* 6e24f4: mov esi, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    esi = R32(ad);
L_6e24f8:
    /* 6e24f8: mov edx, dword ptr [ecx] */
    ad = (uint32_t)(ecx);
    edx = R32(ad);
    /* 6e24fa: mov ebx, dword ptr [edi] */
    ad = (uint32_t)(edi);
    ebx = R32(ad);
    /* 6e24fc: cmp edx, ebx */
    t0 = edx; t1 = ebx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e24fe: jne 0x6e250d */
    if (!cc_e(F)) goto L_6e250d;
L_6e2500:
    /* 6e2500: mov dl, byte ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2504: mov byte ptr [eax], 0 */
    ad = (uint32_t)(eax);
    W8(ad, 0x0u);
    /* 6e2507: dec dl */
    t3 = f_cf(F); t0 = (edx & 0xffu); t2 = ((t0 - 1u) & 0xffu);
    SETF(K_DEC | SZ1, t0, 1u, t2, t3);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2509: mov byte ptr [esp + 0x14], dl */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, (edx & 0xffu));
L_6e250d:
    /* 6e250d: add ecx, 4 */
    t0 = ecx; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e2510: inc eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e2511: dec esi */
    t3 = f_cf(F); t0 = esi; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    esi = t2;
    /* 6e2512: jne 0x6e24f8 */
    if (!cc_e(F)) goto L_6e24f8;
L_6e2514:
    /* 6e2514: mov eax, dword ptr [esp + 0x54] */
    ad = (uint32_t)(esp + 0x54u);
    eax = R32(ad);
    /* 6e2518: mov ecx, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    ecx = R32(ad);
    /* 6e251c: mov dword ptr [edi], eax */
    ad = (uint32_t)(edi);
    W32(ad, eax);
    /* 6e251e: mov al, byte ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2522: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2524: mov byte ptr [ecx], 1 */
    ad = (uint32_t)(ecx);
    W8(ad, 0x1u);
    /* 6e2527: mov byte ptr [esp + 0x14], al */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, (eax & 0xffu));
L_6e252b:
    /* 6e252b: mov edx, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    edx = R32(ad);
    /* 6e252f: mov ecx, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    ecx = R32(ad);
    /* 6e2533: mov eax, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    eax = R32(ad);
    /* 6e2537: add edx, 4 */
    t0 = edx; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e253a: inc ecx */
    t3 = f_cf(F); t0 = ecx; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    ecx = t2;
    /* 6e253b: dec eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e253c: mov dword ptr [esp + 0x20], edx */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, edx);
    /* 6e2540: mov dword ptr [esp + 0x28], ecx */
    ad = (uint32_t)(esp + 0x28u);
    W32(ad, ecx);
    /* 6e2544: mov dword ptr [esp + 0x18], eax */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, eax);
    /* 6e2548: jne 0x6e2338 */
    if (!cc_e(F)) goto L_6e2338;
L_6e254e:
    /* 6e254e: mov eax, dword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    eax = R32(ad);
    /* 6e2552: mov edx, dword ptr [esp + 0x60] */
    ad = (uint32_t)(esp + 0x60u);
    edx = R32(ad);
    /* 6e2556: jmp 0x6e22ea */
    goto L_6e22ea;
L_6e255b:
    /* 6e255b: mov al, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2562: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2564: jle 0x6e2a87 */
    if (cc_le(F)) goto L_6e2a87;
L_6e256a:
    /* 6e256a: mov esi, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    esi = R32(ad);
    /* 6e2571: mov edi, dword ptr [esp + 0x140] */
    ad = (uint32_t)(esp + 0x140u);
    edi = R32(ad);
    /* 6e2578: mov dword ptr [esp + 0x18], edx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edx);
L_6e257c:
    /* 6e257c: mov eax, dword ptr [esi] */
    ad = (uint32_t)(esi);
    eax = R32(ad);
    /* 6e257e: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2580: je 0x6e25f5 */
    if (cc_e(F)) goto L_6e25f5;
L_6e2582:
    /* 6e2582: test byte ptr [edi], 1 */
    ad = (uint32_t)(edi);
    t0 = R8(ad); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2585: je 0x6e25bc */
    if (cc_e(F)) goto L_6e25bc;
L_6e2587:
    /* 6e2587: mov edx, dword ptr [eax + 0x61] */
    ad = (uint32_t)(eax + 0x61u);
    edx = R32(ad);
    /* 6e258a: cmp byte ptr [edx + 0xf], 0xa */
    ad = (uint32_t)(edx + 0xfu);
    t0 = R8(ad); t1 = 0xau;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e258e: jge 0x6e25f5 */
    if (!cc_l(F)) goto L_6e25f5;
L_6e2590:
    /* 6e2590: mov al, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2597: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2599: jle 0x6e25ef */
    if (cc_le(F)) goto L_6e25ef;
L_6e259b:
    /* 6e259b: mov ecx, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    ecx = R32(ad);
    /* 6e259f: mov eax, dword ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    eax = R32(ad);
    /* 6e25a6: mov edx, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    edx = R32(ad);
L_6e25aa:
    /* 6e25aa: mov ebx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ebx = R32(ad);
    /* 6e25ac: cmp ebx, dword ptr [esi] */
    ad = (uint32_t)(esi);
    t0 = ebx; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e25ae: jne 0x6e25b3 */
    if (!cc_e(F)) goto L_6e25b3;
L_6e25b0:
    /* 6e25b0: mov byte ptr [ecx], 0 */
    ad = (uint32_t)(ecx);
    W8(ad, 0x0u);
L_6e25b3:
    /* 6e25b3: add eax, 4 */
    t0 = eax; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e25b6: inc ecx */
    t3 = f_cf(F); t0 = ecx; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    ecx = t2;
    /* 6e25b7: dec edx */
    t3 = f_cf(F); t0 = edx; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    edx = t2;
    /* 6e25b8: jne 0x6e25aa */
    if (!cc_e(F)) goto L_6e25aa;
L_6e25ba:
    /* 6e25ba: jmp 0x6e25ef */
    goto L_6e25ef;
L_6e25bc:
    /* 6e25bc: mov eax, dword ptr [eax + 0x61] */
    ad = (uint32_t)(eax + 0x61u);
    eax = R32(ad);
    /* 6e25bf: cmp byte ptr [eax + 0xf], 0x14 */
    ad = (uint32_t)(eax + 0xfu);
    t0 = R8(ad); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e25c3: jne 0x6e25f5 */
    if (!cc_e(F)) goto L_6e25f5;
L_6e25c5:
    /* 6e25c5: mov al, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e25cc: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e25ce: jle 0x6e25ef */
    if (cc_le(F)) goto L_6e25ef;
L_6e25d0:
    /* 6e25d0: mov ecx, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    ecx = R32(ad);
    /* 6e25d4: mov eax, dword ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    eax = R32(ad);
    /* 6e25db: mov edx, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    edx = R32(ad);
L_6e25df:
    /* 6e25df: mov ebx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ebx = R32(ad);
    /* 6e25e1: cmp ebx, dword ptr [esi] */
    ad = (uint32_t)(esi);
    t0 = ebx; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e25e3: jne 0x6e25e8 */
    if (!cc_e(F)) goto L_6e25e8;
L_6e25e5:
    /* 6e25e5: mov byte ptr [ecx], 0 */
    ad = (uint32_t)(ecx);
    W8(ad, 0x0u);
L_6e25e8:
    /* 6e25e8: add eax, 4 */
    t0 = eax; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e25eb: inc ecx */
    t3 = f_cf(F); t0 = ecx; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    ecx = t2;
    /* 6e25ec: dec edx */
    t3 = f_cf(F); t0 = edx; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    edx = t2;
    /* 6e25ed: jne 0x6e25df */
    if (!cc_e(F)) goto L_6e25df;
L_6e25ef:
    /* 6e25ef: mov dword ptr [esi], 0 */
    ad = (uint32_t)(esi);
    W32(ad, 0x0u);
L_6e25f5:
    /* 6e25f5: mov eax, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    eax = R32(ad);
    /* 6e25f9: add edi, 2 */
    t0 = edi; t1 = 0x2u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e25fc: add esi, 4 */
    t0 = esi; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esi = t2;
    /* 6e25ff: dec eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e2600: mov dword ptr [esp + 0x18], eax */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, eax);
    /* 6e2604: jne 0x6e257c */
    if (!cc_e(F)) goto L_6e257c;
L_6e260a:
    /* 6e260a: jmp 0x6e2a87 */
    goto L_6e2a87;
L_6e260f:
    /* 6e260f: mov al, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2616: mov ebx, dword ptr [esp + 0x140] */
    ad = (uint32_t)(esp + 0x140u);
    ebx = R32(ad);
    /* 6e261d: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e261f: jle 0x6e2789 */
    if (cc_le(F)) goto L_6e2789;
L_6e2625:
    /* 6e2625: mov eax, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    eax = R32(ad);
    /* 6e262c: mov ecx, dword ptr [esp + 0x168] */
    ad = (uint32_t)(esp + 0x168u);
    ecx = R32(ad);
    /* 6e2633: mov dword ptr [esp + 0x18], eax */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, eax);
    /* 6e2637: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e263e: sub eax, ebx */
    t0 = eax; t1 = ebx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e2640: mov dword ptr [esp + 0x2c], ecx */
    ad = (uint32_t)(esp + 0x2cu);
    W32(ad, ecx);
    /* 6e2644: mov edi, ebp */
    edi = ebp;
    /* 6e2646: mov dword ptr [esp + 0x24], eax */
    ad = (uint32_t)(esp + 0x24u);
    W32(ad, eax);
    /* 6e264a: mov dword ptr [esp + 0x38], edx */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, edx);
L_6e264e:
    /* 6e264e: mov al, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2655: mov dword ptr [esp + 0x20], 0 */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, 0x0u);
    /* 6e265d: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e265f: mov byte ptr [esp + 0x14], 0 */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, 0x0u);
    /* 6e2664: jle 0x6e275a */
    if (cc_le(F)) goto L_6e275a;
L_6e266a:
    /* 6e266a: mov ecx, dword ptr [esp + 0x5c] */
    ad = (uint32_t)(esp + 0x5cu);
    ecx = R32(ad);
    /* 6e266e: mov eax, dword ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    eax = R32(ad);
    /* 6e2675: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e2677: mov dword ptr [esp + 0x28], ecx */
    ad = (uint32_t)(esp + 0x28u);
    W32(ad, ecx);
    /* 6e267b: mov dword ptr [esp + 0x58], eax */
    ad = (uint32_t)(esp + 0x58u);
    W32(ad, eax);
L_6e267f:
    /* 6e267f: mov ecx, dword ptr [esp + 0x58] */
    ad = (uint32_t)(esp + 0x58u);
    ecx = R32(ad);
    /* 6e2683: mov edx, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    edx = R32(ad);
    /* 6e2687: mov esi, dword ptr [edx + ecx] */
    ad = (uint32_t)(edx + ecx);
    esi = R32(ad);
    /* 6e268a: test esi, esi */
    t0 = esi; t1 = esi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e268c: je 0x6e2712 */
    if (cc_e(F)) goto L_6e2712;
L_6e2692:
    /* 6e2692: mov eax, dword ptr [esi + 0x61] */
    ad = (uint32_t)(esi + 0x61u);
    eax = R32(ad);
    /* 6e2695: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2697: je 0x6e2712 */
    if (cc_e(F)) goto L_6e2712;
L_6e2699:
    /* 6e2699: mov ecx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    ecx = R32(ad);
    /* 6e269d: mov edx, dword ptr [esp + 0x24] */
    ad = (uint32_t)(esp + 0x24u);
    edx = R32(ad);
    /* 6e26a1: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e26a2: mov cx, word ptr [edx + ebx] */
    ad = (uint32_t)(edx + ebx);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e26a6: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e26ad: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e26ae: mov ecx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    ecx = R32(ad);
    /* 6e26b2: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e26b3: mov dl, byte ptr [ecx] */
    ad = (uint32_t)(ecx);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e26b5: mov ecx, dword ptr [edi + 4] */
    ad = (uint32_t)(edi + 0x4u);
    ecx = R32(ad);
    /* 6e26b8: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e26b9: mov edx, dword ptr [edi] */
    ad = (uint32_t)(edi);
    edx = R32(ad);
    /* 6e26bb: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e26bc: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e26c3: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e26c4: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e26cb: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e26cd: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e26ce: mov ecx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    ecx = R32(ad);
    /* 6e26d5: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e26d6: mov edx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    edx = R32(ad);
    /* 6e26dd: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e26de: mov cx, word ptr [ebx] */
    ad = (uint32_t)(ebx);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e26e1: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e26e2: mov edx, dword ptr [esp + 0x54] */
    ad = (uint32_t)(esp + 0x54u);
    edx = R32(ad);
    /* 6e26e6: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e26e7: mov ecx, dword ptr [edx] */
    ad = (uint32_t)(edx);
    ecx = R32(ad);
    /* 6e26e9: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e26ea: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e26eb: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e26ec: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e26f1u); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e26f1: mov ecx, dword ptr [esp + 0x5c] */
    ad = (uint32_t)(esp + 0x5cu);
    ecx = R32(ad);
    /* 6e26f5: add esp, 0x3c */
    t0 = esp; t1 = 0x3cu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e26f8: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e26fa: je 0x6e2702 */
    if (cc_e(F)) goto L_6e2702;
L_6e26fc:
    /* 6e26fc: cmp eax, dword ptr [esp + 0x44] */
    ad = (uint32_t)(esp + 0x44u);
    t0 = eax; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2700: jle 0x6e2712 */
    if (cc_le(F)) goto L_6e2712;
L_6e2702:
    /* 6e2702: mov dl, byte ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2706: mov dword ptr [esp + 0x20], esi */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, esi);
    /* 6e270a: mov dword ptr [esp + 0x44], eax */
    ad = (uint32_t)(esp + 0x44u);
    W32(ad, eax);
    /* 6e270e: mov byte ptr [esp + 0x17], dl */
    ad = (uint32_t)(esp + 0x17u);
    W8(ad, (edx & 0xffu));
L_6e2712:
    /* 6e2712: mov al, byte ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2716: mov edx, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    edx = R32(ad);
    /* 6e271a: mov cl, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2721: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2723: add edx, 4 */
    t0 = edx; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e2726: cmp al, cl */
    t0 = (eax & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2728: mov byte ptr [esp + 0x14], al */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, (eax & 0xffu));
    /* 6e272c: mov dword ptr [esp + 0x28], edx */
    ad = (uint32_t)(esp + 0x28u);
    W32(ad, edx);
    /* 6e2730: jl 0x6e267f */
    if (cc_l(F)) goto L_6e267f;
L_6e2736:
    /* 6e2736: mov eax, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    eax = R32(ad);
    /* 6e273a: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e273c: je 0x6e275a */
    if (cc_e(F)) goto L_6e275a;
L_6e273e:
    /* 6e273e: movsx eax, byte ptr [esp + 0x17] */
    ad = (uint32_t)(esp + 0x17u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e2743: mov ecx, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    ecx = R32(ad);
    /* 6e2747: add eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e2749: mov dl, byte ptr [eax] */
    ad = (uint32_t)(eax);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e274b: inc dl */
    t3 = f_cf(F); t0 = (edx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e274d: mov cl, dl */
    ecx = (ecx & 0xffffff00u) | (((edx & 0xffu)) & 0xffu);
    /* 6e274f: mov byte ptr [eax], dl */
    ad = (uint32_t)(eax);
    W8(ad, (edx & 0xffu));
    /* 6e2751: cmp cl, 1 */
    t0 = (ecx & 0xffu); t1 = 0x1u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2754: jle 0x6e275a */
    if (cc_le(F)) goto L_6e275a;
L_6e2756:
    /* 6e2756: inc byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    t3 = f_cf(F); t0 = R8(ad); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    W8(ad, t2);
L_6e275a:
    /* 6e275a: mov eax, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    eax = R32(ad);
    /* 6e275e: mov edx, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    edx = R32(ad);
    /* 6e2762: mov ecx, dword ptr [esp + 0x2c] */
    ad = (uint32_t)(esp + 0x2cu);
    ecx = R32(ad);
    /* 6e2766: add edi, 8 */
    t0 = edi; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e2769: mov dword ptr [eax], edx */
    ad = (uint32_t)(eax);
    W32(ad, edx);
    /* 6e276b: add eax, 4 */
    t0 = eax; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e276e: mov dword ptr [esp + 0x18], eax */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, eax);
    /* 6e2772: mov eax, dword ptr [esp + 0x38] */
    ad = (uint32_t)(esp + 0x38u);
    eax = R32(ad);
    /* 6e2776: inc ecx */
    t3 = f_cf(F); t0 = ecx; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    ecx = t2;
    /* 6e2777: add ebx, 2 */
    t0 = ebx; t1 = 0x2u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e277a: dec eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e277b: mov dword ptr [esp + 0x2c], ecx */
    ad = (uint32_t)(esp + 0x2cu);
    W32(ad, ecx);
    /* 6e277f: mov dword ptr [esp + 0x38], eax */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, eax);
    /* 6e2783: jne 0x6e264e */
    if (!cc_e(F)) goto L_6e264e;
L_6e2789:
    /* 6e2789: mov cl, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e278d: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e278f: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2791: jle 0x6e2a87 */
    if (cc_le(F)) goto L_6e2a87;
L_6e2797:
    /* 6e2797: cmp eax, 0x2710 */
    t0 = eax; t1 = 0x2710u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e279c: jge 0x6e2a87 */
    if (!cc_l(F)) goto L_6e2a87;
L_6e27a2:
    /* 6e27a2: mov cl, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e27a9: inc eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e27aa: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e27ac: mov byte ptr [esp + 0x17], 0xff */
    ad = (uint32_t)(esp + 0x17u);
    W8(ad, 0xffu);
    /* 6e27b1: mov byte ptr [esp + 0x33], 0xff */
    ad = (uint32_t)(esp + 0x33u);
    W8(ad, 0xffu);
    /* 6e27b6: mov dword ptr [esp + 0x50], eax */
    ad = (uint32_t)(esp + 0x50u);
    W32(ad, eax);
    /* 6e27ba: jle 0x6e2a7b */
    if (cc_le(F)) goto L_6e2a7b;
L_6e27c0:
    /* 6e27c0: mov eax, dword ptr [esp + 0x5c] */
    ad = (uint32_t)(esp + 0x5cu);
    eax = R32(ad);
    /* 6e27c4: mov edx, dword ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    edx = R32(ad);
    /* 6e27cb: mov ecx, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    ecx = R32(ad);
    /* 6e27cf: mov dword ptr [esp + 0x24], eax */
    ad = (uint32_t)(esp + 0x24u);
    W32(ad, eax);
    /* 6e27d3: sub edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e27d5: mov eax, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    eax = R32(ad);
    /* 6e27d9: mov dword ptr [esp + 0x18], ecx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, ecx);
    /* 6e27dd: mov dword ptr [esp + 0x58], edx */
    ad = (uint32_t)(esp + 0x58u);
    W32(ad, edx);
    /* 6e27e1: mov dword ptr [esp + 0x40], eax */
    ad = (uint32_t)(esp + 0x40u);
    W32(ad, eax);
    /* 6e27e5: jmp 0x6e27eb */
    goto L_6e27eb;
L_6e27e7:
    /* 6e27e7: mov edx, dword ptr [esp + 0x58] */
    ad = (uint32_t)(esp + 0x58u);
    edx = R32(ad);
L_6e27eb:
    /* 6e27eb: mov eax, dword ptr [esp + 0x24] */
    ad = (uint32_t)(esp + 0x24u);
    eax = R32(ad);
    /* 6e27ef: mov dword ptr [esp + 0x28], 0 */
    ad = (uint32_t)(esp + 0x28u);
    W32(ad, 0x0u);
    /* 6e27f7: mov byte ptr [esp + 0x15], 0 */
    ad = (uint32_t)(esp + 0x15u);
    W8(ad, 0x0u);
    /* 6e27fc: mov eax, dword ptr [edx + eax] */
    ad = (uint32_t)(edx + eax);
    eax = R32(ad);
    /* 6e27ff: mov dl, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2806: test dl, dl */
    t0 = (edx & 0xffu); t1 = (edx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2808: mov dword ptr [esp + 0x54], eax */
    ad = (uint32_t)(esp + 0x54u);
    W32(ad, eax);
    /* 6e280c: jle 0x6e2a58 */
    if (cc_le(F)) goto L_6e2a58;
L_6e2812:
    /* 6e2812: jmp 0x6e281c */
    goto L_6e281c;
L_6e2814:
    /* 6e2814: mov eax, dword ptr [esp + 0x54] */
    ad = (uint32_t)(esp + 0x54u);
    eax = R32(ad);
    /* 6e2818: mov ecx, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    ecx = R32(ad);
L_6e281c:
    /* 6e281c: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e281e: je 0x6e2a17 */
    if (cc_e(F)) goto L_6e2a17;
L_6e2824:
    /* 6e2824: cmp byte ptr [ecx], 1 */
    ad = (uint32_t)(ecx);
    t0 = R8(ad); t1 = 0x1u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2827: jle 0x6e2a17 */
    if (cc_le(F)) goto L_6e2a17;
L_6e282d:
    /* 6e282d: movsx esi, byte ptr [esp + 0x15] */
    ad = (uint32_t)(esp + 0x15u);
    esi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e2832: mov ecx, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    ecx = R32(ad);
    /* 6e2839: cmp eax, dword ptr [ecx + esi*4] */
    ad = (uint32_t)(ecx + esi * 4u);
    t0 = eax; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e283c: jne 0x6e29fa */
    if (!cc_e(F)) goto L_6e29fa;
L_6e2842:
    /* 6e2842: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e2849: mov edx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    edx = R32(ad);
    /* 6e284d: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e284e: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e2855: mov cx, word ptr [eax + esi*2] */
    ad = (uint32_t)(eax + esi * 2u);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2859: mov eax, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    eax = R32(ad);
    /* 6e2860: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2861: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2862: mov cl, byte ptr [esi + eax] */
    ad = (uint32_t)(esi + eax);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2865: mov edx, dword ptr [ebp + esi*8 + 4] */
    ad = (uint32_t)(ebp + esi * 8u + 0x4u);
    edx = R32(ad);
    /* 6e2869: mov eax, dword ptr [ebp + esi*8] */
    ad = (uint32_t)(ebp + esi * 8u);
    eax = R32(ad);
    /* 6e286d: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e286e: mov ecx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    ecx = R32(ad);
    /* 6e2875: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2876: mov edx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    edx = R32(ad);
    /* 6e287d: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e287e: mov eax, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    eax = R32(ad);
    /* 6e2885: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e2887: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2888: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e288f: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2890: mov edx, dword ptr [esp + 0x164] */
    ad = (uint32_t)(esp + 0x164u);
    edx = R32(ad);
    /* 6e2897: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2898: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2899: mov ax, word ptr [edx + esi*2] */
    ad = (uint32_t)(edx + esi * 2u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e289d: mov ecx, dword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    ecx = R32(ad);
    /* 6e28a1: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e28a2: mov eax, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    eax = R32(ad);
    /* 6e28a9: mov edx, dword ptr [ecx] */
    ad = (uint32_t)(ecx);
    edx = R32(ad);
    /* 6e28ab: mov ecx, dword ptr [eax + 0x61] */
    ad = (uint32_t)(eax + 0x61u);
    ecx = R32(ad);
    /* 6e28ae: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e28af: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e28b0: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e28b1: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e28b6u); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e28b6: mov edx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    edx = R32(ad);
    /* 6e28ba: mov ebx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    ebx = R32(ad);
    /* 6e28c1: add esp, 0x3c */
    t0 = esp; t1 = 0x3cu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e28c4: mov dword ptr [esp + 0x38], eax */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, eax);
    /* 6e28c8: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e28ca: mov dword ptr [esp + 0x2c], edx */
    ad = (uint32_t)(esp + 0x2cu);
    W32(ad, edx);
    /* 6e28ce: mov dword ptr [esp + 0x20], eax */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, eax);
    /* 6e28d2: mov dword ptr [esp + 0x44], eax */
    ad = (uint32_t)(esp + 0x44u);
    W32(ad, eax);
    /* 6e28d6: mov byte ptr [esp + 0x14], al */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, (eax & 0xffu));
L_6e28da:
    /* 6e28da: mov eax, dword ptr [esp + 0x58] */
    ad = (uint32_t)(esp + 0x58u);
    eax = R32(ad);
    /* 6e28de: mov edi, dword ptr [eax + ebx] */
    ad = (uint32_t)(eax + ebx);
    edi = R32(ad);
    /* 6e28e1: test edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e28e3: je 0x6e2994 */
    if (cc_e(F)) goto L_6e2994;
L_6e28e9:
    /* 6e28e9: mov eax, dword ptr [edi + 0x61] */
    ad = (uint32_t)(edi + 0x61u);
    eax = R32(ad);
    /* 6e28ec: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e28ee: je 0x6e2994 */
    if (cc_e(F)) goto L_6e2994;
L_6e28f4:
    /* 6e28f4: cmp edi, dword ptr [esp + 0x54] */
    ad = (uint32_t)(esp + 0x54u);
    t0 = edi; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e28f8: je 0x6e2994 */
    if (cc_e(F)) goto L_6e2994;
L_6e28fe:
    /* 6e28fe: mov ecx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    ecx = R32(ad);
    /* 6e2902: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e2909: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e290a: mov cx, word ptr [edx + esi*2] */
    ad = (uint32_t)(edx + esi * 2u);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e290e: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e2915: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2916: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e291d: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e291e: mov dl, byte ptr [esi + ecx] */
    ad = (uint32_t)(esi + ecx);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2921: mov ecx, dword ptr [ebp + esi*8 + 4] */
    ad = (uint32_t)(ebp + esi * 8u + 0x4u);
    ecx = R32(ad);
    /* 6e2925: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2926: mov edx, dword ptr [ebp + esi*8] */
    ad = (uint32_t)(ebp + esi * 8u);
    edx = R32(ad);
    /* 6e292a: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e292b: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e2932: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2933: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e293a: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e293c: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e293d: mov ecx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    ecx = R32(ad);
    /* 6e2944: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2945: mov edx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    edx = R32(ad);
    /* 6e294c: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e294d: mov ecx, dword ptr [esp + 0x168] */
    ad = (uint32_t)(esp + 0x168u);
    ecx = R32(ad);
    /* 6e2954: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2955: mov dx, word ptr [ecx + esi*2] */
    ad = (uint32_t)(ecx + esi * 2u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2959: mov ecx, dword ptr [ebx] */
    ad = (uint32_t)(ebx);
    ecx = R32(ad);
    /* 6e295b: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e295c: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e295d: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e295e: push edi */
    t0 = edi; esp -= 4; W32(esp, t0);
    /* 6e295f: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e2964u); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2964: mov ecx, dword ptr [esp + 0x5c] */
    ad = (uint32_t)(esp + 0x5cu);
    ecx = R32(ad);
    /* 6e2968: add esp, 0x3c */
    t0 = esp; t1 = 0x3cu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e296b: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e296d: je 0x6e2975 */
    if (cc_e(F)) goto L_6e2975;
L_6e296f:
    /* 6e296f: cmp eax, dword ptr [esp + 0x44] */
    ad = (uint32_t)(esp + 0x44u);
    t0 = eax; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2973: jle 0x6e2994 */
    if (cc_le(F)) goto L_6e2994;
L_6e2975:
    /* 6e2975: cmp eax, dword ptr [esp + 0x38] */
    ad = (uint32_t)(esp + 0x38u);
    t0 = eax; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2979: jl 0x6e2984 */
    if (cc_l(F)) goto L_6e2984;
L_6e297b:
    /* 6e297b: mov edx, dword ptr [esp + 0x2c] */
    ad = (uint32_t)(esp + 0x2cu);
    edx = R32(ad);
    /* 6e297f: cmp byte ptr [edx], 0 */
    ad = (uint32_t)(edx);
    t0 = R8(ad); t1 = 0x0u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2982: jne 0x6e2994 */
    if (!cc_e(F)) goto L_6e2994;
L_6e2984:
    /* 6e2984: mov dword ptr [esp + 0x44], eax */
    ad = (uint32_t)(esp + 0x44u);
    W32(ad, eax);
    /* 6e2988: mov al, byte ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e298c: mov dword ptr [esp + 0x20], edi */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, edi);
    /* 6e2990: mov byte ptr [esp + 0x4f], al */
    ad = (uint32_t)(esp + 0x4fu);
    W8(ad, (eax & 0xffu));
L_6e2994:
    /* 6e2994: mov al, byte ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2998: mov edx, dword ptr [esp + 0x2c] */
    ad = (uint32_t)(esp + 0x2cu);
    edx = R32(ad);
    /* 6e299c: mov cl, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e29a3: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e29a5: add ebx, 4 */
    t0 = ebx; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e29a8: inc edx */
    t3 = f_cf(F); t0 = edx; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    edx = t2;
    /* 6e29a9: cmp al, cl */
    t0 = (eax & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e29ab: mov byte ptr [esp + 0x14], al */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, (eax & 0xffu));
    /* 6e29af: mov dword ptr [esp + 0x2c], edx */
    ad = (uint32_t)(esp + 0x2cu);
    W32(ad, edx);
    /* 6e29b3: jl 0x6e28da */
    if (cc_l(F)) goto L_6e28da;
L_6e29b9:
    /* 6e29b9: mov eax, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    eax = R32(ad);
    /* 6e29bd: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e29bf: mov eax, dword ptr [esp + 0x38] */
    ad = (uint32_t)(esp + 0x38u);
    eax = R32(ad);
    /* 6e29c3: je 0x6e29d5 */
    if (cc_e(F)) goto L_6e29d5;
L_6e29c5:
    /* 6e29c5: mov esi, dword ptr [esp + 0x44] */
    ad = (uint32_t)(esp + 0x44u);
    esi = R32(ad);
    /* 6e29c9: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
    /* 6e29cd: mov ecx, eax */
    ecx = eax;
    /* 6e29cf: sub ecx, esi */
    t0 = ecx; t1 = esi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e29d1: cmp ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e29d3: jge 0x6e29fa */
    if (!cc_l(F)) goto L_6e29fa;
L_6e29d5:
    /* 6e29d5: mov cl, byte ptr [esp + 0x15] */
    ad = (uint32_t)(esp + 0x15u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e29d9: mov edx, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    edx = R32(ad);
    /* 6e29dd: mov byte ptr [esp + 0x17], cl */
    ad = (uint32_t)(esp + 0x17u);
    W8(ad, (ecx & 0xffu));
    /* 6e29e1: mov ecx, dword ptr [esp + 0x44] */
    ad = (uint32_t)(esp + 0x44u);
    ecx = R32(ad);
    /* 6e29e5: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e29e7: mov dword ptr [esp + 0x28], edx */
    ad = (uint32_t)(esp + 0x28u);
    W32(ad, edx);
    /* 6e29eb: mov dl, byte ptr [esp + 0x4f] */
    ad = (uint32_t)(esp + 0x4fu);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e29ef: movsx eax, ax */
    eax = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e29f2: mov byte ptr [esp + 0x33], dl */
    ad = (uint32_t)(esp + 0x33u);
    W8(ad, (edx & 0xffu));
    /* 6e29f6: mov dword ptr [esp + 0x64], eax */
    ad = (uint32_t)(esp + 0x64u);
    W32(ad, eax);
L_6e29fa:
    /* 6e29fa: mov al, byte ptr [esp + 0x15] */
    ad = (uint32_t)(esp + 0x15u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e29fe: mov cl, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2a05: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2a07: cmp al, cl */
    t0 = (eax & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2a09: mov byte ptr [esp + 0x15], al */
    ad = (uint32_t)(esp + 0x15u);
    W8(ad, (eax & 0xffu));
    /* 6e2a0d: jl 0x6e2814 */
    if (cc_l(F)) goto L_6e2814;
L_6e2a13:
    /* 6e2a13: mov ecx, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    ecx = R32(ad);
L_6e2a17:
    /* 6e2a17: mov edx, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    edx = R32(ad);
    /* 6e2a1b: test edx, edx */
    t0 = edx; t1 = edx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2a1d: je 0x6e2a58 */
    if (cc_e(F)) goto L_6e2a58;
L_6e2a1f:
    /* 6e2a1f: movsx eax, byte ptr [esp + 0x33] */
    ad = (uint32_t)(esp + 0x33u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e2a24: mov esi, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    esi = R32(ad);
    /* 6e2a28: add eax, esi */
    t0 = eax; t1 = esi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e2a2a: mov bl, byte ptr [eax] */
    ad = (uint32_t)(eax);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2a2c: inc bl */
    t3 = f_cf(F); t0 = (ebx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    ebx = (ebx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2a2e: cmp bl, 1 */
    t0 = (ebx & 0xffu); t1 = 0x1u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2a31: mov byte ptr [eax], bl */
    ad = (uint32_t)(eax);
    W8(ad, (ebx & 0xffu));
    /* 6e2a33: jle 0x6e2a39 */
    if (cc_le(F)) goto L_6e2a39;
L_6e2a35:
    /* 6e2a35: inc byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    t3 = f_cf(F); t0 = R8(ad); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    W8(ad, t2);
L_6e2a39:
    /* 6e2a39: movsx eax, byte ptr [esp + 0x17] */
    ad = (uint32_t)(esp + 0x17u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e2a3e: mov esi, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    esi = R32(ad);
    /* 6e2a45: mov dword ptr [esi + eax*4], edx */
    ad = (uint32_t)(esi + eax * 4u);
    W32(ad, edx);
    /* 6e2a48: mov dl, byte ptr [ecx] */
    ad = (uint32_t)(ecx);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2a4a: mov al, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2a4e: dec dl */
    t3 = f_cf(F); t0 = (edx & 0xffu); t2 = ((t0 - 1u) & 0xffu);
    SETF(K_DEC | SZ1, t0, 1u, t2, t3);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2a50: dec al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 - 1u) & 0xffu);
    SETF(K_DEC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2a52: mov byte ptr [ecx], dl */
    ad = (uint32_t)(ecx);
    W8(ad, (edx & 0xffu));
    /* 6e2a54: mov byte ptr [esp + 0x13], al */
    ad = (uint32_t)(esp + 0x13u);
    W8(ad, (eax & 0xffu));
L_6e2a58:
    /* 6e2a58: mov esi, dword ptr [esp + 0x24] */
    ad = (uint32_t)(esp + 0x24u);
    esi = R32(ad);
    /* 6e2a5c: mov eax, dword ptr [esp + 0x40] */
    ad = (uint32_t)(esp + 0x40u);
    eax = R32(ad);
    /* 6e2a60: add esi, 4 */
    t0 = esi; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esi = t2;
    /* 6e2a63: inc ecx */
    t3 = f_cf(F); t0 = ecx; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    ecx = t2;
    /* 6e2a64: dec eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e2a65: mov dword ptr [esp + 0x24], esi */
    ad = (uint32_t)(esp + 0x24u);
    W32(ad, esi);
    /* 6e2a69: mov dword ptr [esp + 0x18], ecx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, ecx);
    /* 6e2a6d: mov dword ptr [esp + 0x40], eax */
    ad = (uint32_t)(esp + 0x40u);
    W32(ad, eax);
    /* 6e2a71: jne 0x6e27e7 */
    if (!cc_e(F)) goto L_6e27e7;
L_6e2a77:
    /* 6e2a77: mov eax, dword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    eax = R32(ad);
L_6e2a7b:
    /* 6e2a7b: mov cl, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2a7f: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2a81: jg 0x6e2797 */
    if (!cc_le(F)) goto L_6e2797;
L_6e2a87:
    /* 6e2a87: mov al, byte ptr [esp + 0x148] */
    ad = (uint32_t)(esp + 0x148u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2a8e: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2a90: je 0x6e2b58 */
    if (cc_e(F)) goto L_6e2b58;
L_6e2a96:
    /* 6e2a96: mov ecx, 0x32 */
    ecx = 0x32u;
    /* 6e2a9b: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e2a9d: lea edi, [esp + 0x6c] */
    edi = (uint32_t)(esp + 0x6cu);
    /* 6e2aa1: xor dl, dl */
    t0 = (edx & 0xffu); t1 = (edx & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2aa3: rep stosd dword ptr es:[edi], eax */
    rt_rep_stos(M, 4, &ecx, &edi, eax);
    /* 6e2aa5: mov al, byte ptr [esp + 0x13c] */
    ad = (uint32_t)(esp + 0x13cu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2aac: mov byte ptr [esp + 0x40], dl */
    ad = (uint32_t)(esp + 0x40u);
    W8(ad, (edx & 0xffu));
    /* 6e2ab0: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2ab2: jle 0x6e2ade */
    if (cc_le(F)) goto L_6e2ade;
L_6e2ab4:
    /* 6e2ab4: mov eax, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    eax = R32(ad);
    /* 6e2ab8: mov ecx, dword ptr [esp + 0x138] */
    ad = (uint32_t)(esp + 0x138u);
    ecx = R32(ad);
    /* 6e2abf: mov esi, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    esi = R32(ad);
L_6e2ac3:
    /* 6e2ac3: cmp byte ptr [eax], 0 */
    ad = (uint32_t)(eax);
    t0 = R8(ad); t1 = 0x0u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2ac6: jne 0x6e2ad3 */
    if (!cc_e(F)) goto L_6e2ad3;
L_6e2ac8:
    /* 6e2ac8: mov ebx, dword ptr [ecx] */
    ad = (uint32_t)(ecx);
    ebx = R32(ad);
    /* 6e2aca: movsx edi, dl */
    edi = (uint32_t)(int32_t)(int8_t)((edx & 0xffu));
    /* 6e2acd: inc dl */
    t3 = f_cf(F); t0 = (edx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2acf: mov dword ptr [esp + edi*4 + 0x6c], ebx */
    ad = (uint32_t)(esp + edi * 4u + 0x6cu);
    W32(ad, ebx);
L_6e2ad3:
    /* 6e2ad3: inc eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e2ad4: add ecx, 4 */
    t0 = ecx; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e2ad7: dec esi */
    t3 = f_cf(F); t0 = esi; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    esi = t2;
    /* 6e2ad8: jne 0x6e2ac3 */
    if (!cc_e(F)) goto L_6e2ac3;
L_6e2ada:
    /* 6e2ada: mov byte ptr [esp + 0x40], dl */
    ad = (uint32_t)(esp + 0x40u);
    W8(ad, (edx & 0xffu));
L_6e2ade:
    /* 6e2ade: mov eax, dword ptr [esp + 0x60] */
    ad = (uint32_t)(esp + 0x60u);
    eax = R32(ad);
    /* 6e2ae2: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e2ae9: lea edx, [ecx + eax*2] */
    edx = (uint32_t)(ecx + eax * 2u);
    /* 6e2aec: mov ecx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    ecx = R32(ad);
    /* 6e2af3: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2af4: mov edx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    edx = R32(ad);
    /* 6e2afb: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2afc: mov ecx, dword ptr [esp + 0x164] */
    ad = (uint32_t)(esp + 0x164u);
    ecx = R32(ad);
    /* 6e2b03: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2b04: mov edx, dword ptr [esp + 0x164] */
    ad = (uint32_t)(esp + 0x164u);
    edx = R32(ad);
    /* 6e2b0b: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e2b0c: push 0 */
    t0 = 0x0u; esp -= 4; W32(esp, t0);
    /* 6e2b0e: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2b0f: mov ecx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    ecx = R32(ad);
    /* 6e2b16: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2b17: mov edx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    edx = R32(ad);
    /* 6e2b1e: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2b1f: mov ecx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    ecx = R32(ad);
    /* 6e2b26: or dh, 2 */
    t0 = ((edx >> 8) & 0xffu); t1 = 0x2u;
    t2 = t0 | t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    edx = (edx & 0xffff00ffu) | (((t2) & 0xffu) << 8);
    /* 6e2b29: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2b2a: lea edx, [ecx + eax*4] */
    edx = (uint32_t)(ecx + eax * 4u);
    /* 6e2b2d: mov ecx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    ecx = R32(ad);
    /* 6e2b34: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2b35: mov edx, dword ptr [esp + 0x168] */
    ad = (uint32_t)(esp + 0x168u);
    edx = R32(ad);
    /* 6e2b3c: push 0 */
    t0 = 0x0u; esp -= 4; W32(esp, t0);
    /* 6e2b3e: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2b3f: mov ecx, dword ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    ecx = R32(ad);
    /* 6e2b43: lea eax, [edx + eax*2] */
    eax = (uint32_t)(edx + eax * 2u);
    /* 6e2b46: lea edx, [esp + 0x9c] */
    edx = (uint32_t)(esp + 0x9cu);
    /* 6e2b4d: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2b4e: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2b4f: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2b50: call 0x6e2000 */
    esp -= 4; W32(esp, 0x6e2b55u); X87_OUT(0); SYNC(); eax = c_006e2000(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2b55: add esp, 0x3c */
    t0 = esp; t1 = 0x3cu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e2b58:
    /* 6e2b58: mov dword ptr [esp + 0x50], 0 */
    ad = (uint32_t)(esp + 0x50u);
    W32(ad, 0x0u);
L_6e2b60:
    /* 6e2b60: mov cl, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2b67: xor al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2b69: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2b6b: mov byte ptr [esp + 0x13], 0 */
    ad = (uint32_t)(esp + 0x13u);
    W8(ad, 0x0u);
    /* 6e2b70: mov byte ptr [esp + 0x15], al */
    ad = (uint32_t)(esp + 0x15u);
    W8(ad, (eax & 0xffu));
    /* 6e2b74: jle 0x6e2e92 */
    if (cc_le(F)) goto L_6e2e92;
L_6e2b7a:
    /* 6e2b7a: mov cl, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2b7e: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2b80: jne 0x6e2e92 */
    if (!cc_e(F)) goto L_6e2e92;
L_6e2b86:
    /* 6e2b86: movsx edi, al */
    edi = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e2b89: mov eax, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    eax = R32(ad);
    /* 6e2b90: mov eax, dword ptr [eax + edi*4] */
    ad = (uint32_t)(eax + edi * 4u);
    eax = R32(ad);
    /* 6e2b93: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2b95: mov dword ptr [esp + 0x64], eax */
    ad = (uint32_t)(esp + 0x64u);
    W32(ad, eax);
    /* 6e2b99: je 0x6e2e79 */
    if (cc_e(F)) goto L_6e2e79;
L_6e2b9f:
    /* 6e2b9f: mov esi, dword ptr [eax + 0x61] */
    ad = (uint32_t)(eax + 0x61u);
    esi = R32(ad);
    /* 6e2ba2: test esi, esi */
    t0 = esi; t1 = esi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2ba4: je 0x6e2e79 */
    if (cc_e(F)) goto L_6e2e79;
L_6e2baa:
    /* 6e2baa: mov ebx, dword ptr [esp + 0x158] */
    ad = (uint32_t)(esp + 0x158u);
    ebx = R32(ad);
    /* 6e2bb1: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2bb3: je 0x6e2bcc */
    if (cc_e(F)) goto L_6e2bcc;
L_6e2bb5:
    /* 6e2bb5: mov ecx, dword ptr [ebx + 0x23] */
    ad = (uint32_t)(ebx + 0x23u);
    ecx = R32(ad);
    /* 6e2bb8: xor dl, dl */
    t0 = (edx & 0xffu); t1 = (edx & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
L_6e2bba:
    /* 6e2bba: cmp dword ptr [ecx + 0x69], eax */
    ad = (uint32_t)(ecx + 0x69u);
    t0 = R32(ad); t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2bbd: je 0x6e2bce */
    if (cc_e(F)) goto L_6e2bce;
L_6e2bbf:
    /* 6e2bbf: inc dl */
    t3 = f_cf(F); t0 = (edx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2bc1: add ecx, 0x1be */
    t0 = ecx; t1 = 0x1beu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e2bc7: cmp dl, 0x14 */
    t0 = (edx & 0xffu); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2bca: jl 0x6e2bba */
    if (cc_l(F)) goto L_6e2bba;
L_6e2bcc:
    /* 6e2bcc: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
L_6e2bce:
    /* 6e2bce: mov edx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    edx = R32(ad);
    /* 6e2bd2: mov dword ptr [esp + 0x18], ecx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, ecx);
    /* 6e2bd6: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2bd7: mov edx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    edx = R32(ad);
    /* 6e2bde: mov dx, word ptr [edx + edi*2] */
    ad = (uint32_t)(edx + edi * 2u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2be2: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2be3: mov edx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    edx = R32(ad);
    /* 6e2bea: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2beb: mov edx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    edx = R32(ad);
    /* 6e2bf2: mov dl, byte ptr [edi + edx] */
    ad = (uint32_t)(edi + edx);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2bf5: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2bf6: mov edx, dword ptr [ebp + edi*8 + 4] */
    ad = (uint32_t)(ebp + edi * 8u + 0x4u);
    edx = R32(ad);
    /* 6e2bfa: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2bfb: mov edx, dword ptr [ebp + edi*8] */
    ad = (uint32_t)(ebp + edi * 8u);
    edx = R32(ad);
    /* 6e2bff: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2c00: mov edx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    edx = R32(ad);
    /* 6e2c07: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e2c09: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2c0a: mov edx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    edx = R32(ad);
    /* 6e2c11: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e2c12: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2c13: mov edx, dword ptr [esp + 0x178] */
    ad = (uint32_t)(esp + 0x178u);
    edx = R32(ad);
    /* 6e2c1a: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2c1b: mov edx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    edx = R32(ad);
    /* 6e2c22: mov dx, word ptr [edx + edi*2] */
    ad = (uint32_t)(edx + edi * 2u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2c26: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2c27: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2c28: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e2c29: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2c2a: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e2c2fu); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2c2f: mov dword ptr [esp + 0x9c], eax */
    ad = (uint32_t)(esp + 0x9cu);
    W32(ad, eax);
    /* 6e2c36: mov al, byte ptr [esp + 0x51] */
    ad = (uint32_t)(esp + 0x51u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2c3a: add esp, 0x3c */
    t0 = esp; t1 = 0x3cu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2c3d: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2c3f: movsx esi, al */
    esi = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e2c42: mov byte ptr [esp + 0x14], al */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, (eax & 0xffu));
    /* 6e2c46: mov eax, dword ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    eax = R32(ad);
    /* 6e2c4a: cmp esi, eax */
    t0 = esi; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2c4c: jge 0x6e2e79 */
    if (!cc_l(F)) goto L_6e2e79;
L_6e2c52:
    /* 6e2c52: mov al, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2c56: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2c58: jne 0x6e2e79 */
    if (!cc_e(F)) goto L_6e2e79;
L_6e2c5e:
    /* 6e2c5e: mov eax, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    eax = R32(ad);
    /* 6e2c65: mov ebx, dword ptr [eax + esi*4] */
    ad = (uint32_t)(eax + esi * 4u);
    ebx = R32(ad);
    /* 6e2c68: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2c6a: je 0x6e2e60 */
    if (cc_e(F)) goto L_6e2e60;
L_6e2c70:
    /* 6e2c70: mov edx, dword ptr [ebx + 0x61] */
    ad = (uint32_t)(ebx + 0x61u);
    edx = R32(ad);
    /* 6e2c73: test edx, edx */
    t0 = edx; t1 = edx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2c75: je 0x6e2e60 */
    if (cc_e(F)) goto L_6e2e60;
L_6e2c7b:
    /* 6e2c7b: mov eax, dword ptr [esp + 0x158] */
    ad = (uint32_t)(esp + 0x158u);
    eax = R32(ad);
    /* 6e2c82: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2c84: je 0x6e2ca0 */
    if (cc_e(F)) goto L_6e2ca0;
L_6e2c86:
    /* 6e2c86: mov ecx, dword ptr [eax + 0x23] */
    ad = (uint32_t)(eax + 0x23u);
    ecx = R32(ad);
    /* 6e2c89: xor al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
L_6e2c8b:
    /* 6e2c8b: cmp dword ptr [ecx + 0x69], ebx */
    ad = (uint32_t)(ecx + 0x69u);
    t0 = R32(ad); t1 = ebx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2c8e: je 0x6e2d3b */
    if (cc_e(F)) goto L_6e2d3b;
L_6e2c94:
    /* 6e2c94: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2c96: add ecx, 0x1be */
    t0 = ecx; t1 = 0x1beu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e2c9c: cmp al, 0x14 */
    t0 = (eax & 0xffu); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2c9e: jl 0x6e2c8b */
    if (cc_l(F)) goto L_6e2c8b;
L_6e2ca0:
    /* 6e2ca0: mov dword ptr [esp + 0x24], 0 */
    ad = (uint32_t)(esp + 0x24u);
    W32(ad, 0x0u);
L_6e2ca8:
    /* 6e2ca8: mov ecx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    ecx = R32(ad);
    /* 6e2cac: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e2cb3: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2cb4: mov cx, word ptr [eax + edi*2] */
    ad = (uint32_t)(eax + edi * 2u);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2cb8: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e2cbf: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2cc0: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e2cc7: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2cc8: mov al, byte ptr [edi + ecx] */
    ad = (uint32_t)(edi + ecx);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2ccb: mov ecx, dword ptr [ebp + edi*8 + 4] */
    ad = (uint32_t)(ebp + edi * 8u + 0x4u);
    ecx = R32(ad);
    /* 6e2ccf: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2cd0: mov eax, dword ptr [ebp + edi*8] */
    ad = (uint32_t)(ebp + edi * 8u);
    eax = R32(ad);
    /* 6e2cd4: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2cd5: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e2cdc: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2cdd: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e2ce4: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e2ce6: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2ce7: mov ecx, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    ecx = R32(ad);
    /* 6e2cee: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2cef: mov eax, dword ptr [esp + 0x174] */
    ad = (uint32_t)(esp + 0x174u);
    eax = R32(ad);
    /* 6e2cf6: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2cf7: mov ecx, dword ptr [esp + 0x168] */
    ad = (uint32_t)(esp + 0x168u);
    ecx = R32(ad);
    /* 6e2cfe: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2cff: mov ax, word ptr [ecx + edi*2] */
    ad = (uint32_t)(ecx + edi * 2u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2d03: mov ecx, dword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    ecx = R32(ad);
    /* 6e2d07: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2d08: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2d09: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2d0a: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e2d0b: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e2d10u); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2d10: mov dl, byte ptr [esp + 0x180] */
    ad = (uint32_t)(esp + 0x180u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2d17: mov dword ptr [esp + 0x7c], eax */
    ad = (uint32_t)(esp + 0x7cu);
    W32(ad, eax);
    /* 6e2d1b: mov al, byte ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2d1f: add esp, 0x3c */
    t0 = esp; t1 = 0x3cu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2d22: cmp al, dl */
    t0 = (eax & 0xffu); t1 = (edx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2d24: jl 0x6e2d44 */
    if (cc_l(F)) goto L_6e2d44;
L_6e2d26:
    /* 6e2d26: mov eax, dword ptr [esp + 0x40] */
    ad = (uint32_t)(esp + 0x40u);
    eax = R32(ad);
    /* 6e2d2a: mov ecx, dword ptr [esp + 0x60] */
    ad = (uint32_t)(esp + 0x60u);
    ecx = R32(ad);
    /* 6e2d2e: cmp ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2d30: jge 0x6e2e60 */
    if (!cc_l(F)) goto L_6e2e60;
L_6e2d36:
    /* 6e2d36: jmp 0x6e2e48 */
    goto L_6e2e48;
L_6e2d3b:
    /* 6e2d3b: mov dword ptr [esp + 0x24], ecx */
    ad = (uint32_t)(esp + 0x24u);
    W32(ad, ecx);
    /* 6e2d3f: jmp 0x6e2ca8 */
    goto L_6e2ca8;
L_6e2d44:
    /* 6e2d44: mov edx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    edx = R32(ad);
    /* 6e2d4b: mov ecx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    ecx = R32(ad);
    /* 6e2d4f: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2d50: mov ecx, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    ecx = R32(ad);
    /* 6e2d57: mov ax, word ptr [edx + esi*2] */
    ad = (uint32_t)(edx + esi * 2u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2d5b: mov edx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    edx = R32(ad);
    /* 6e2d62: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2d63: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2d64: mov al, byte ptr [esi + edx] */
    ad = (uint32_t)(esi + edx);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2d67: mov ecx, dword ptr [ebp + esi*8 + 4] */
    ad = (uint32_t)(ebp + esi * 8u + 0x4u);
    ecx = R32(ad);
    /* 6e2d6b: mov edx, dword ptr [ebp + esi*8] */
    ad = (uint32_t)(ebp + esi * 8u);
    edx = R32(ad);
    /* 6e2d6f: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2d70: mov eax, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    eax = R32(ad);
    /* 6e2d77: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2d78: mov ecx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    ecx = R32(ad);
    /* 6e2d7f: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2d80: mov edx, dword ptr [esp + 0x16c] */
    ad = (uint32_t)(esp + 0x16cu);
    edx = R32(ad);
    /* 6e2d87: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e2d89: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2d8a: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e2d91: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2d92: mov ecx, dword ptr [esp + 0x164] */
    ad = (uint32_t)(esp + 0x164u);
    ecx = R32(ad);
    /* 6e2d99: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2d9a: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2d9b: mov dx, word ptr [ecx + esi*2] */
    ad = (uint32_t)(ecx + esi * 2u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2d9f: mov eax, dword ptr [esp + 0x44] */
    ad = (uint32_t)(esp + 0x44u);
    eax = R32(ad);
    /* 6e2da3: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2da4: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2da5: mov eax, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    eax = R32(ad);
    /* 6e2dac: mov ecx, dword ptr [eax + 0x61] */
    ad = (uint32_t)(eax + 0x61u);
    ecx = R32(ad);
    /* 6e2daf: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2db0: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2db1: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e2db6u); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2db6: mov edx, dword ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    edx = R32(ad);
    /* 6e2dba: mov dword ptr [esp + 0x68], eax */
    ad = (uint32_t)(esp + 0x68u);
    W32(ad, eax);
    /* 6e2dbe: mov eax, dword ptr [esp + 0x1ac] */
    ad = (uint32_t)(esp + 0x1acu);
    eax = R32(ad);
    /* 6e2dc5: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2dc6: mov edx, dword ptr [esp + 0x1ac] */
    ad = (uint32_t)(esp + 0x1acu);
    edx = R32(ad);
    /* 6e2dcd: mov cx, word ptr [eax + esi*2] */
    ad = (uint32_t)(eax + esi * 2u);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2dd1: mov eax, dword ptr [esp + 0x1a8] */
    ad = (uint32_t)(esp + 0x1a8u);
    eax = R32(ad);
    /* 6e2dd8: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2dd9: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2dda: mov cl, byte ptr [esi + eax] */
    ad = (uint32_t)(esi + eax);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2ddd: mov edx, dword ptr [ebp + esi*8 + 4] */
    ad = (uint32_t)(ebp + esi * 8u + 0x4u);
    edx = R32(ad);
    /* 6e2de1: mov eax, dword ptr [ebp + esi*8] */
    ad = (uint32_t)(ebp + esi * 8u);
    eax = R32(ad);
    /* 6e2de5: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2de6: mov ecx, dword ptr [esp + 0x1a8] */
    ad = (uint32_t)(esp + 0x1a8u);
    ecx = R32(ad);
    /* 6e2ded: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2dee: mov edx, dword ptr [esp + 0x1a8] */
    ad = (uint32_t)(esp + 0x1a8u);
    edx = R32(ad);
    /* 6e2df5: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2df6: mov eax, dword ptr [esp + 0x1a8] */
    ad = (uint32_t)(esp + 0x1a8u);
    eax = R32(ad);
    /* 6e2dfd: push -1 */
    t0 = 0xffffffffu; esp -= 4; W32(esp, t0);
    /* 6e2dff: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2e00: mov ecx, dword ptr [esp + 0x1ac] */
    ad = (uint32_t)(esp + 0x1acu);
    ecx = R32(ad);
    /* 6e2e07: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2e08: mov edx, dword ptr [esp + 0x1a0] */
    ad = (uint32_t)(esp + 0x1a0u);
    edx = R32(ad);
    /* 6e2e0f: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2e10: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2e11: mov ax, word ptr [edx + esi*2] */
    ad = (uint32_t)(edx + esi * 2u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e2e15: mov ecx, dword ptr [esp + 0x8c] */
    ad = (uint32_t)(esp + 0x8cu);
    ecx = R32(ad);
    /* 6e2e1c: mov edx, dword ptr [ebx + 0x61] */
    ad = (uint32_t)(ebx + 0x61u);
    edx = R32(ad);
    /* 6e2e1f: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2e20: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2e21: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2e22: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e2e23: call 0x6e2f20 */
    esp -= 4; W32(esp, 0x6e2e28u); X87_OUT(0); SYNC(); eax = c_006e2f20(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u), R32(esp + 24u), R32(esp + 28u), R32(esp + 32u), R32(esp + 36u), R32(esp + 40u), R32(esp + 44u), R32(esp + 48u), R32(esp + 52u), R32(esp + 56u), R32(esp + 60u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2e28: mov ebx, dword ptr [esp + 0xd8] */
    ad = (uint32_t)(esp + 0xd8u);
    ebx = R32(ad);
    /* 6e2e2f: mov ecx, dword ptr [esp + 0xa4] */
    ad = (uint32_t)(esp + 0xa4u);
    ecx = R32(ad);
    /* 6e2e36: mov edx, dword ptr [esp + 0xb8] */
    ad = (uint32_t)(esp + 0xb8u);
    edx = R32(ad);
    /* 6e2e3d: add eax, ebx */
    t0 = eax; t1 = ebx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e2e3f: add ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e2e41: add esp, 0x78 */
    t0 = esp; t1 = 0x78u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2e44: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2e46: jge 0x6e2e60 */
    if (!cc_l(F)) goto L_6e2e60;
L_6e2e48:
    /* 6e2e48: mov eax, dword ptr [esp + 0x14c] */
    ad = (uint32_t)(esp + 0x14cu);
    eax = R32(ad);
    /* 6e2e4f: mov byte ptr [esp + 0x13], 1 */
    ad = (uint32_t)(esp + 0x13u);
    W8(ad, 0x1u);
    /* 6e2e54: mov edx, dword ptr [eax + esi*4] */
    ad = (uint32_t)(eax + esi * 4u);
    edx = R32(ad);
    /* 6e2e57: mov ecx, dword ptr [eax + edi*4] */
    ad = (uint32_t)(eax + edi * 4u);
    ecx = R32(ad);
    /* 6e2e5a: mov dword ptr [eax + edi*4], edx */
    ad = (uint32_t)(eax + edi * 4u);
    W32(ad, edx);
    /* 6e2e5d: mov dword ptr [eax + esi*4], ecx */
    ad = (uint32_t)(eax + esi * 4u);
    W32(ad, ecx);
L_6e2e60:
    /* 6e2e60: mov al, byte ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2e64: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2e66: movsx esi, al */
    esi = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e2e69: mov byte ptr [esp + 0x14], al */
    ad = (uint32_t)(esp + 0x14u);
    W8(ad, (eax & 0xffu));
    /* 6e2e6d: mov eax, dword ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    eax = R32(ad);
    /* 6e2e71: cmp esi, eax */
    t0 = esi; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2e73: jl 0x6e2c52 */
    if (cc_l(F)) goto L_6e2c52;
L_6e2e79:
    /* 6e2e79: mov al, byte ptr [esp + 0x15] */
    ad = (uint32_t)(esp + 0x15u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2e7d: mov cl, byte ptr [esp + 0x144] */
    ad = (uint32_t)(esp + 0x144u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2e84: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e2e86: cmp al, cl */
    t0 = (eax & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e2e88: mov byte ptr [esp + 0x15], al */
    ad = (uint32_t)(esp + 0x15u);
    W8(ad, (eax & 0xffu));
    /* 6e2e8c: jl 0x6e2b7a */
    if (cc_l(F)) goto L_6e2b7a;
L_6e2e92:
    /* 6e2e92: mov ecx, dword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    ecx = R32(ad);
    /* 6e2e96: mov al, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2e9a: inc ecx */
    t3 = f_cf(F); t0 = ecx; t2 = t0 + 1u;
    SETF(K_INC | SZ4, t0, 1u, t2, t3);
    ecx = t2;
    /* 6e2e9b: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2e9d: mov dword ptr [esp + 0x50], ecx */
    ad = (uint32_t)(esp + 0x50u);
    W32(ad, ecx);
    /* 6e2ea1: je 0x6e2eae */
    if (cc_e(F)) goto L_6e2eae;
L_6e2ea3:
    /* 6e2ea3: mov eax, ecx */
    eax = ecx;
    /* 6e2ea5: cmp eax, 0x64 */
    t0 = eax; t1 = 0x64u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2ea8: jl 0x6e2b60 */
    if (cc_l(F)) goto L_6e2b60;
L_6e2eae:
    /* 6e2eae: mov eax, dword ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    eax = R32(ad);
    /* 6e2eb2: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2eb3: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2eb8u); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2eb8: mov ecx, dword ptr [esp + 0x60] */
    ad = (uint32_t)(esp + 0x60u);
    ecx = R32(ad);
    /* 6e2ebc: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e2ebd: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2ec2u); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2ec2: mov al, byte ptr [esp + 0x26] */
    ad = (uint32_t)(esp + 0x26u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2ec6: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2ec9: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2ecb: je 0x6e2ee1 */
    if (cc_e(F)) goto L_6e2ee1;
L_6e2ecd:
    /* 6e2ecd: mov eax, dword ptr [esp + 0x168] */
    ad = (uint32_t)(esp + 0x168u);
    eax = R32(ad);
    /* 6e2ed4: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2ed6: je 0x6e2ee1 */
    if (cc_e(F)) goto L_6e2ee1;
L_6e2ed8:
    /* 6e2ed8: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2ed9: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2edeu); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2ede: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e2ee1:
    /* 6e2ee1: mov al, byte ptr [esp + 0x1f] */
    ad = (uint32_t)(esp + 0x1fu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2ee5: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2ee7: je 0x6e2ef6 */
    if (cc_e(F)) goto L_6e2ef6;
L_6e2ee9:
    /* 6e2ee9: test ebp, ebp */
    t0 = ebp; t1 = ebp;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2eeb: je 0x6e2ef6 */
    if (cc_e(F)) goto L_6e2ef6;
L_6e2eed:
    /* 6e2eed: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e2eee: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2ef3u); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2ef3: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e2ef6:
    /* 6e2ef6: mov al, byte ptr [esp + 0x16] */
    ad = (uint32_t)(esp + 0x16u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2efa: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e2efc: je 0x6e2f12 */
    if (cc_e(F)) goto L_6e2f12;
L_6e2efe:
    /* 6e2efe: mov eax, dword ptr [esp + 0x170] */
    ad = (uint32_t)(esp + 0x170u);
    eax = R32(ad);
    /* 6e2f05: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2f07: je 0x6e2f12 */
    if (cc_e(F)) goto L_6e2f12;
L_6e2f09:
    /* 6e2f09: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e2f0a: call 0x9452ca */
    esp -= 4; W32(esp, 0x6e2f0fu); X87_OUT(0); SYNC(); f_009452ca(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2000u, "an unwinding passed native code");
    /* 6e2f0f: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
L_6e2f12:
    /* 6e2f12: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e2f13: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e2f14: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e2f15: mov al, 1 */
    eax = (eax & 0xffffff00u) | ((0x1u) & 0xffu);
    /* 6e2f17: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e2f18: add esp, 0x124 */
    t0 = esp; t1 = 0x124u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2f1e: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
}
