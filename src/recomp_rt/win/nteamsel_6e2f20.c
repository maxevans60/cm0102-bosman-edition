/* Written by tools/recomp/native_from_gen.py from the generated C of 0x6e2f20. Do not edit: run the
 * script again (docs/research/2026-12-06-nm-teamsel.md). The comments are the original's instructions. */
#include "native.h"

#pragma STDC FP_CONTRACT OFF

/* The x87 stack: x0 is the register at depth 1 below the top at the entry (top0), x1 at depth 2, and so on. */
#define X87_OUT(d) do { fpu.st[(top0 - 1u) & 7u] = x0; fpu.st[(top0 - 2u) & 7u] = x1; fpu.st[(top0 - 3u) & 7u] = x2; fpu.top = (top0 - (d)) & 7u; fpu.sw = fsw; } while (0)
#define X87_IN(d) do { x0 = fpu.st[(top0 - 1u) & 7u]; x1 = fpu.st[(top0 - 2u) & 7u]; x2 = fpu.st[(top0 - 3u) & 7u]; fsw = fpu.sw; if (__builtin_expect(fpu.top != ((top0 - (d)) & 7u), 0)) native_fatal(0x006e2f20u, "the x87 depth after a call"); } while (0)

static inline __attribute__((always_inline)) void fcmp(uint16_t *sw, double a, double b)
{
    uint16_t c = 0;
    if (a != a || b != b) c = 0x4500;
    else if (a < b) c = 0x0100;
    else if (a == b) c = 0x4000;
    *sw = (uint16_t)((*sw & ~0x4700) | c);
}

void f_004cf5a0(void);
void f_004cf5f0(void);
void f_0053b900(void);
void f_005407e0(void);
void f_005444a0(void);
void f_00547810(void);
void f_00547840(void);
void f_00547d30(void);
void f_00547d60(void);
void f_0054c8e0(void);
void f_0054cdb0(void);
void f_005b7d20(void);
void f_005fd210(void);
void f_005fd480(void);
void f_005fea50(void);
void f_0062c3d0(void);
void f_0062c590(void);
void f_0062ed70(void);
void f_006e86d0(void);
void f_007c1950(void);
void f_007c1e30(void);
void f_007c6830(void);
void f_008c7260(void);
void f_008c7560(void);

NATIVE_IMPL(006e2f20);

uint32_t n_006e2f20(uint32_t sp, uint32_t ra, uint32_t ecx_in, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13, uint32_t a14, uint32_t a15)
{
    uint8_t *const M = g_mem;
    W32(sp, ra); W32(sp + 4u, a1); W32(sp + 8u, a2); W32(sp + 12u, a3); W32(sp + 16u, a4); W32(sp + 20u, a5); W32(sp + 24u, a6); W32(sp + 28u, a7); W32(sp + 32u, a8); W32(sp + 36u, a9); W32(sp + 40u, a10); W32(sp + 44u, a11); W32(sp + 48u, a12); W32(sp + 52u, a13); W32(sp + 56u, a14); W32(sp + 60u, a15);
    uint32_t eax = cpu.eax, ecx = ecx_in, edx = cpu.edx, ebx = cpu.ebx;
    uint32_t esp = sp, ebp = cpu.ebp, esi = cpu.esi, edi = cpu.edi;
    uint32_t ad = 0, t0 = 0, t1 = 0, t2 = 0, t3 = 0; uint64_t q0 = 0; double d0 = 0;
    Flags F = {K_RAW | SZ4, 0, 0, 2, 0};
    const uint32_t top0 = fpu.top;
    uint16_t fsw = fpu.sw;
    double x0 = fpu.st[(top0 - 1u) & 7u], x1 = fpu.st[(top0 - 2u) & 7u], x2 = fpu.st[(top0 - 3u) & 7u];
    (void)ad; (void)t0; (void)t1; (void)t2; (void)t3; (void)q0; (void)d0; (void)M; (void)F;
L_6e2f20:
    /* 6e2f20: sub esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2f23: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e2f24: mov ebx, dword ptr [esp + 0x58] */
    ad = (uint32_t)(esp + 0x58u);
    ebx = R32(ad);
    /* 6e2f28: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e2f29: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e2f2a: push edi */
    t0 = edi; esp -= 4; W32(esp, t0);
    /* 6e2f2b: xor edx, edx */
    t0 = edx; t1 = edx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e2f2d: xor edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edi = t2;
    /* 6e2f2f: xor ebp, ebp */
    t0 = ebp; t1 = ebp;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ebp = t2;
    /* 6e2f31: cmp ebx, edx */
    t0 = ebx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2f33: mov dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edx);
    /* 6e2f37: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
    /* 6e2f3b: mov byte ptr [esp + 0x12], 0 */
    ad = (uint32_t)(esp + 0x12u);
    W8(ad, 0x0u);
    /* 6e2f40: mov dword ptr [esp + 0x1c], edx */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edx);
    /* 6e2f44: mov dword ptr [esp + 0x34], 0xffffffff */
    ad = (uint32_t)(esp + 0x34u);
    W32(ad, 0xffffffffu);
    /* 6e2f4c: mov byte ptr [esp + 0x13], 0 */
    ad = (uint32_t)(esp + 0x13u);
    W8(ad, 0x0u);
    /* 6e2f51: mov dword ptr [esp + 0x44], 0x2710 */
    ad = (uint32_t)(esp + 0x44u);
    W32(ad, 0x2710u);
    /* 6e2f59: mov dword ptr [esp + 0x3c], 0x64 */
    ad = (uint32_t)(esp + 0x3cu);
    W32(ad, 0x64u);
    /* 6e2f61: jne 0x6e2f70 */
    if (!cc_e(F)) goto L_6e2f70;
L_6e2f63:
    /* 6e2f63: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e2f64: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e2f65: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e2f66: mov eax, 0xffffd8f0 */
    eax = 0xffffd8f0u;
    /* 6e2f6b: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e2f6c: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2f6f: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e2f70:
    /* 6e2f70: mov esi, dword ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    esi = R32(ad);
    /* 6e2f74: cmp esi, edx */
    t0 = esi; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2f76: jne 0x6e2f85 */
    if (!cc_e(F)) goto L_6e2f85;
L_6e2f78:
    /* 6e2f78: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e2f79: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e2f7a: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e2f7b: mov eax, 0xffffd8f0 */
    eax = 0xffffd8f0u;
    /* 6e2f80: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e2f81: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e2f84: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e2f85:
    /* 6e2f85: mov ecx, dword ptr [0xae1050] */
    ad = (uint32_t)(0xae1050u);
    ecx = R32(ad);
    /* 6e2f8b: mov al, byte ptr [ebx + 0x18] */
    ad = (uint32_t)(ebx + 0x18u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e2f8e: cmp ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2f90: mov byte ptr [esp + 0x68], al */
    ad = (uint32_t)(esp + 0x68u);
    W8(ad, (eax & 0xffu));
    /* 6e2f94: je 0x6e2fa9 */
    if (cc_e(F)) goto L_6e2fa9;
L_6e2f96:
    /* 6e2f96: mov edx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    edx = R32(ad);
    /* 6e2f9a: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2f9b: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e2f9c: call 0x4cf5f0 */
    esp -= 4; W32(esp, 0x6e2fa1u); X87_OUT(0); SYNC(); eax = c_004cf5f0(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u)); ecx = cpu.ecx; edx = cpu.edx; esp += 12u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e2fa1: mov dword ptr [esp + 0x30], eax */
    ad = (uint32_t)(esp + 0x30u);
    W32(ad, eax);
    /* 6e2fa5: xor edx, edx */
    t0 = edx; t1 = edx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e2fa7: jmp 0x6e2fad */
    goto L_6e2fad;
L_6e2fa9:
    /* 6e2fa9: mov dword ptr [esp + 0x30], edx */
    ad = (uint32_t)(esp + 0x30u);
    W32(ad, edx);
L_6e2fad:
    /* 6e2fad: mov ecx, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    ecx = R32(ad);
    /* 6e2fb1: mov eax, ecx */
    eax = ecx;
    /* 6e2fb3: and eax, 0x800 */
    t0 = eax; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e2fb8: mov dword ptr [esp + 0x40], eax */
    ad = (uint32_t)(esp + 0x40u);
    W32(ad, eax);
    /* 6e2fbc: je 0x6e2fc6 */
    if (cc_e(F)) goto L_6e2fc6;
L_6e2fbe:
    /* 6e2fbe: test ecx, 0x210000 */
    t0 = ecx; t1 = 0x210000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e2fc4: je 0x6e2ff1 */
    if (cc_e(F)) goto L_6e2ff1;
L_6e2fc6:
    /* 6e2fc6: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e2fcc: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e2fcd: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e2fce: call 0x62c590 */
    esp -= 4; W32(esp, 0x6e2fd3u); X87_OUT(0); SYNC(); f_0062c590(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e2fd3: movsx ecx, ax */
    ecx = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e2fd6: mov dword ptr [esp + 0x44], eax */
    ad = (uint32_t)(esp + 0x44u);
    W32(ad, eax);
    /* 6e2fda: mov eax, 0x51eb851f */
    eax = 0x51eb851fu;
    /* 6e2fdf: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e2fe1: sar edx, 5 */
    t1 = 5u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e2fe4: mov eax, edx */
    eax = edx;
    /* 6e2fe6: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e2fe9: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e2feb: mov dword ptr [esp + 0x3c], edx */
    ad = (uint32_t)(esp + 0x3cu);
    W32(ad, edx);
    /* 6e2fef: xor edx, edx */
    t0 = edx; t1 = edx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
L_6e2ff1:
    /* 6e2ff1: cmp dword ptr [esp + 0x9c], edx */
    ad = (uint32_t)(esp + 0x9cu);
    t0 = R32(ad); t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e2ff8: je 0x6e3003 */
    if (cc_e(F)) goto L_6e3003;
L_6e2ffa:
    /* 6e2ffa: mov dword ptr [esp + 0x84], edx */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, edx);
    /* 6e3001: jmp 0x6e300d */
    goto L_6e300d;
L_6e3003:
    /* 6e3003: cmp dword ptr [esp + 0x84], -1 */
    ad = (uint32_t)(esp + 0x84u);
    t0 = R32(ad); t1 = 0xffffffffu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e300b: jle 0x6e3012 */
    if (cc_le(F)) goto L_6e3012;
L_6e300d:
    /* 6e300d: mov byte ptr [esp + 0x13], 1 */
    ad = (uint32_t)(esp + 0x13u);
    W8(ad, 0x1u);
L_6e3012:
    /* 6e3012: mov eax, dword ptr [esp + 0x7c] */
    ad = (uint32_t)(esp + 0x7cu);
    eax = R32(ad);
    /* 6e3016: mov ecx, dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    ecx = R32(ad);
    /* 6e301d: cmp eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e301f: je 0x6e302d */
    if (cc_e(F)) goto L_6e302d;
L_6e3021:
    /* 6e3021: mov ecx, dword ptr [eax + 0x1f] */
    ad = (uint32_t)(eax + 0x1fu);
    ecx = R32(ad);
    /* 6e3024: mov eax, dword ptr [eax + 0x1b] */
    ad = (uint32_t)(eax + 0x1bu);
    eax = R32(ad);
    /* 6e3027: mov dword ptr [esp + 0x20], ecx */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, ecx);
    /* 6e302b: jmp 0x6e305d */
    goto L_6e305d;
L_6e302d:
    /* 6e302d: cmp ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e302f: je 0x6e303c */
    if (cc_e(F)) goto L_6e303c;
L_6e3031:
    /* 6e3031: mov eax, dword ptr [ecx + 0x69] */
    ad = (uint32_t)(ecx + 0x69u);
    eax = R32(ad);
    /* 6e3034: mov dword ptr [esp + 0x20], eax */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, eax);
    /* 6e3038: mov eax, ecx */
    eax = ecx;
    /* 6e303a: jmp 0x6e305d */
    goto L_6e305d;
L_6e303c:
    /* 6e303c: mov eax, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    eax = R32(ad);
    /* 6e3040: cmp eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3042: je 0x6e3057 */
    if (cc_e(F)) goto L_6e3057;
L_6e3044:
    /* 6e3044: mov eax, dword ptr [eax + 0xcf] */
    ad = (uint32_t)(eax + 0xcfu);
    eax = R32(ad);
    /* 6e304a: cmp eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e304c: je 0x6e3057 */
    if (cc_e(F)) goto L_6e3057;
L_6e304e:
    /* 6e304e: mov ecx, dword ptr [eax + 0x69] */
    ad = (uint32_t)(eax + 0x69u);
    ecx = R32(ad);
    /* 6e3051: mov dword ptr [esp + 0x20], ecx */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, ecx);
    /* 6e3055: jmp 0x6e305d */
    goto L_6e305d;
L_6e3057:
    /* 6e3057: mov dword ptr [esp + 0x20], edx */
    ad = (uint32_t)(esp + 0x20u);
    W32(ad, edx);
    /* 6e305b: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
L_6e305d:
    /* 6e305d: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e305e: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e305f: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e3060: mov dword ptr [esp + 0x38], eax */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, eax);
    /* 6e3064: call 0x5407e0 */
    esp -= 4; W32(esp, 0x6e3069u); X87_OUT(0); SYNC(); eax = c_005407e0(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3069: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e306a: mov dword ptr [esp + 0x38], eax */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, eax);
    /* 6e306e: call 0x5b7d20 */
    esp -= 4; W32(esp, 0x6e3073u); X87_OUT(0); SYNC(); f_005b7d20(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3073: add esp, 0x10 */
    t0 = esp; t1 = 0x10u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e3076: mov dword ptr [esp + 0x24], eax */
    ad = (uint32_t)(esp + 0x24u);
    W32(ad, eax);
    /* 6e307a: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e307d: jne 0x6e3088 */
    if (!cc_e(F)) goto L_6e3088;
L_6e307f:
    /* 6e307f: mov edi, 0xffffff9c */
    edi = 0xffffff9cu;
    /* 6e3084: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
L_6e3088:
    /* 6e3088: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e308c: mov ebx, dword ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    ebx = R32(ad);
    /* 6e3090: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e3097: test ah, 4 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x4u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e309a: jne 0x6e341f */
    if (!cc_e(F)) goto L_6e341f;
L_6e30a0:
    /* 6e30a0: test bl, 1 */
    t0 = (ebx & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e30a3: je 0x6e30ba */
    if (cc_e(F)) goto L_6e30ba;
L_6e30a5:
    /* 6e30a5: movsx eax, byte ptr [esi + 0xf] */
    ad = (uint32_t)(esi + 0xfu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e30a9: mov ecx, eax */
    ecx = eax;
    /* 6e30ab: imul ecx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(ecx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    ecx = t2;
    /* 6e30ae: lea edi, [edi + ecx - 0x12c] */
    edi = (uint32_t)(edi + ecx + 0xfffffed4u);
    /* 6e30b5: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e30ba:
    /* 6e30ba: test byte ptr [esp + 0x24], 1 */
    ad = (uint32_t)(esp + 0x24u);
    t0 = R8(ad); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e30bf: je 0x6e30cc */
    if (cc_e(F)) goto L_6e30cc;
L_6e30c1:
    /* 6e30c1: sub edi, 0xc8 */
    t0 = edi; t1 = 0xc8u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e30c7: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e30cc:
    /* 6e30cc: test bl, 2 */
    t0 = (ebx & 0xffu); t1 = 0x2u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e30cf: je 0x6e30e1 */
    if (cc_e(F)) goto L_6e30e1;
L_6e30d1:
    /* 6e30d1: movsx eax, byte ptr [esi + 0x10] */
    ad = (uint32_t)(esi + 0x10u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e30d5: add edi, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e30dc: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e30e1:
    /* 6e30e1: test bl, 4 */
    t0 = (ebx & 0xffu); t1 = 0x4u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e30e4: je 0x6e30f6 */
    if (cc_e(F)) goto L_6e30f6;
L_6e30e6:
    /* 6e30e6: movsx ecx, byte ptr [esi + 0x11] */
    ad = (uint32_t)(esi + 0x11u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e30ea: add edi, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e30f1: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e30f6:
    /* 6e30f6: cmp bx, 8 */
    t0 = (ebx & 0xffffu); t1 = 0x8u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e30fa: jne 0x6e3129 */
    if (!cc_e(F)) goto L_6e3129;
L_6e30fc:
    /* 6e30fc: mov al, byte ptr [esi + 0x16] */
    ad = (uint32_t)(esi + 0x16u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e30ff: mov cl, byte ptr [esi + 0x11] */
    ad = (uint32_t)(esi + 0x11u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3102: cmp cl, al */
    t0 = (ecx & 0xffu); t1 = (eax & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3104: jle 0x6e3108 */
    if (cc_le(F)) goto L_6e3108;
L_6e3106:
    /* 6e3106: mov al, cl */
    eax = (eax & 0xffffff00u) | (((ecx & 0xffu)) & 0xffu);
L_6e3108:
    /* 6e3108: mov cl, byte ptr [esi + 0x12] */
    ad = (uint32_t)(esi + 0x12u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e310b: cmp cl, al */
    t0 = (ecx & 0xffu); t1 = (eax & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e310d: jle 0x6e3111 */
    if (cc_le(F)) goto L_6e3111;
L_6e310f:
    /* 6e310f: mov al, cl */
    eax = (eax & 0xffffff00u) | (((ecx & 0xffu)) & 0xffu);
L_6e3111:
    /* 6e3111: mov cl, byte ptr [esi + 0x13] */
    ad = (uint32_t)(esi + 0x13u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3114: cmp cl, al */
    t0 = (ecx & 0xffu); t1 = (eax & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3116: jle 0x6e311a */
    if (cc_le(F)) goto L_6e311a;
L_6e3118:
    /* 6e3118: mov al, cl */
    eax = (eax & 0xffffff00u) | (((ecx & 0xffu)) & 0xffu);
L_6e311a:
    /* 6e311a: movsx eax, al */
    eax = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e311d: add edi, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e3124: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e3129:
    /* 6e3129: test bl, 8 */
    t0 = (ebx & 0xffu); t1 = 0x8u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e312c: je 0x6e3160 */
    if (cc_e(F)) goto L_6e3160;
L_6e312e:
    /* 6e312e: mov ecx, ebx */
    ecx = ebx;
    /* 6e3130: and ecx, 0x800 */
    t0 = ecx; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e3136: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e3139: jne 0x6e3150 */
    if (!cc_e(F)) goto L_6e3150;
L_6e313b:
    /* 6e313b: test bl, 0x80 */
    t0 = (ebx & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e313e: jne 0x6e3150 */
    if (!cc_e(F)) goto L_6e3150;
L_6e3140:
    /* 6e3140: movsx eax, byte ptr [esi + 0x12] */
    ad = (uint32_t)(esi + 0x12u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3144: add edi, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e314b: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e3150:
    /* 6e3150: movsx ecx, byte ptr [esi + 0x16] */
    ad = (uint32_t)(esi + 0x16u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3154: add edi, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e315b: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e3160:
    /* 6e3160: test bl, 0x10 */
    t0 = (ebx & 0xffu); t1 = 0x10u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3163: je 0x6e322a */
    if (cc_e(F)) goto L_6e322a;
L_6e3169:
    /* 6e3169: mov eax, ebx */
    eax = ebx;
    /* 6e316b: and eax, 0x800 */
    t0 = eax; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3170: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e3173: jne 0x6e320f */
    if (!cc_e(F)) goto L_6e320f;
L_6e3179:
    /* 6e3179: test bl, 0x80 */
    t0 = (ebx & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e317c: jne 0x6e320f */
    if (!cc_e(F)) goto L_6e320f;
L_6e3182:
    /* 6e3182: cmp bx, 0x10 */
    t0 = (ebx & 0xffffu); t1 = 0x10u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3186: jne 0x6e31c5 */
    if (!cc_e(F)) goto L_6e31c5;
L_6e3188:
    /* 6e3188: mov al, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e318b: mov cl, byte ptr [esi + 0x12] */
    ad = (uint32_t)(esi + 0x12u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e318e: cmp al, cl */
    t0 = (eax & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3190: mov bl, al */
    ebx = (ebx & 0xffffff00u) | (((eax & 0xffu)) & 0xffu);
    /* 6e3192: jg 0x6e3196 */
    if (!cc_le(F)) goto L_6e3196;
L_6e3194:
    /* 6e3194: mov bl, cl */
    ebx = (ebx & 0xffffff00u) | (((ecx & 0xffu)) & 0xffu);
L_6e3196:
    /* 6e3196: mov dl, byte ptr [esi + 0x13] */
    ad = (uint32_t)(esi + 0x13u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3199: cmp bl, dl */
    t0 = (ebx & 0xffu); t1 = (edx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e319b: jle 0x6e31a5 */
    if (cc_le(F)) goto L_6e31a5;
L_6e319d:
    /* 6e319d: cmp al, cl */
    t0 = (eax & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e319f: jg 0x6e31a7 */
    if (!cc_le(F)) goto L_6e31a7;
L_6e31a1:
    /* 6e31a1: mov al, cl */
    eax = (eax & 0xffffff00u) | (((ecx & 0xffu)) & 0xffu);
    /* 6e31a3: jmp 0x6e31a7 */
    goto L_6e31a7;
L_6e31a5:
    /* 6e31a5: mov al, dl */
    eax = (eax & 0xffffff00u) | (((edx & 0xffu)) & 0xffu);
L_6e31a7:
    /* 6e31a7: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e31aa: mov ebx, dword ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    ebx = R32(ad);
    /* 6e31ae: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e31b5: add edi, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e31bc: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
    /* 6e31c0: jmp 0x6e32b6 */
    goto L_6e32b6;
L_6e31c5:
    /* 6e31c5: movsx eax, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e31c9: movsx ecx, byte ptr [esi + 0x13] */
    ad = (uint32_t)(esi + 0x13u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e31cd: add eax, -5 */
    t0 = eax; t1 = 0xfffffffbu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e31d0: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e31d2: mov edi, eax */
    edi = eax;
    /* 6e31d4: jg 0x6e31d8 */
    if (!cc_le(F)) goto L_6e31d8;
L_6e31d6:
    /* 6e31d6: mov edi, ecx */
    edi = ecx;
L_6e31d8:
    /* 6e31d8: movsx edx, byte ptr [esi + 0x12] */
    ad = (uint32_t)(esi + 0x12u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e31dc: add edx, -5 */
    t0 = edx; t1 = 0xfffffffbu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e31df: cmp edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e31e1: jle 0x6e31eb */
    if (cc_le(F)) goto L_6e31eb;
L_6e31e3:
    /* 6e31e3: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e31e5: jg 0x6e31ed */
    if (!cc_le(F)) goto L_6e31ed;
L_6e31e7:
    /* 6e31e7: mov al, cl */
    eax = (eax & 0xffffff00u) | (((ecx & 0xffu)) & 0xffu);
    /* 6e31e9: jmp 0x6e31ed */
    goto L_6e31ed;
L_6e31eb:
    /* 6e31eb: mov al, dl */
    eax = (eax & 0xffffff00u) | (((edx & 0xffu)) & 0xffu);
L_6e31ed:
    /* 6e31ed: mov ecx, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    ecx = R32(ad);
    /* 6e31f1: movsx edx, al */
    edx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e31f4: mov eax, dword ptr [edx*4 + 0xa15cfc] */
    ad = (uint32_t)(edx * 4u + 0xa15cfcu);
    eax = R32(ad);
    /* 6e31fb: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e3202: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e3204: mov dword ptr [esp + 0x18], ecx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, ecx);
    /* 6e3208: mov edi, ecx */
    edi = ecx;
    /* 6e320a: jmp 0x6e32b6 */
    goto L_6e32b6;
L_6e320f:
    /* 6e320f: mov al, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3212: mov cl, byte ptr [esi + 0x13] */
    ad = (uint32_t)(esi + 0x13u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3215: cmp al, cl */
    t0 = (eax & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3217: jg 0x6e321b */
    if (!cc_le(F)) goto L_6e321b;
L_6e3219:
    /* 6e3219: mov al, cl */
    eax = (eax & 0xffffff00u) | (((ecx & 0xffu)) & 0xffu);
L_6e321b:
    /* 6e321b: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e321e: add edi, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e3225: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e322a:
    /* 6e322a: test bl, 0x20 */
    t0 = (ebx & 0xffu); t1 = 0x20u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e322d: je 0x6e329d */
    if (cc_e(F)) goto L_6e329d;
L_6e322f:
    /* 6e322f: mov eax, ebx */
    eax = ebx;
    /* 6e3231: and eax, 0x800 */
    t0 = eax; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3236: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e3239: jne 0x6e3290 */
    if (!cc_e(F)) goto L_6e3290;
L_6e323b:
    /* 6e323b: test bl, 0x80 */
    t0 = (ebx & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e323e: jne 0x6e3290 */
    if (!cc_e(F)) goto L_6e3290;
L_6e3240:
    /* 6e3240: movsx eax, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3244: movsx ecx, byte ptr [esi + 0x1a] */
    ad = (uint32_t)(esi + 0x1au);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3248: mov dword ptr [esp + 0x18], eax */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, eax);
    /* 6e324c: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e324e: fild dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e3252: mov dword ptr [esp + 0x18], ecx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, ecx);
    /* 6e3256: fild dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e325a: fmul qword ptr [0x968968] */
    ad = (uint32_t)(0x968968u);
    x1 = x1 * rdf64(M, ad);
    /* 6e3260: fstp qword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e3264: fcom qword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e3268: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e326a: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e326d: je 0x6e3275 */
    if (cc_e(F)) goto L_6e3275;
L_6e326f:
    /* 6e326f: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e3271: fld qword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    x0 = (rdf64(M, ad));
L_6e3275:
    /* 6e3275: call 0x945640 */
    esp -= 4; W32(esp, 0x6e327au); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e327a: mov ecx, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    ecx = R32(ad);
    /* 6e3281: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e3288: add edi, ecx */
    t0 = edi; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e328a: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
    /* 6e328e: jmp 0x6e32b6 */
    goto L_6e32b6;
L_6e3290:
    /* 6e3290: movsx eax, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3294: add edi, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e329b: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e329d:
    /* 6e329d: test bl, 0x40 */
    t0 = (ebx & 0xffu); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e32a0: je 0x6e32af */
    if (cc_e(F)) goto L_6e32af;
L_6e32a2:
    /* 6e32a2: movsx ecx, byte ptr [esi + 0x15] */
    ad = (uint32_t)(esi + 0x15u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e32a6: add edi, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    t0 = edi; t1 = R32(ad);
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e32ad: jmp 0x6e32b2 */
    goto L_6e32b2;
L_6e32af:
    /* 6e32af: add edi, 0x64 */
    t0 = edi; t1 = 0x64u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
L_6e32b2:
    /* 6e32b2: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
L_6e32b6:
    /* 6e32b6: test dx, dx */
    t0 = (edx & 0xffffu); t1 = (edx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e32b9: je 0x6e3422 */
    if (cc_e(F)) goto L_6e3422;
L_6e32bf:
    /* 6e32bf: cmp dx, bx */
    t0 = (edx & 0xffffu); t1 = (ebx & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e32c2: je 0x6e3422 */
    if (cc_e(F)) goto L_6e3422;
L_6e32c8:
    /* 6e32c8: test dl, 1 */
    t0 = (edx & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e32cb: je 0x6e32e1 */
    if (cc_e(F)) goto L_6e32e1;
L_6e32cd:
    /* 6e32cd: movsx eax, byte ptr [esi + 0xf] */
    ad = (uint32_t)(esi + 0xfu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e32d1: mov ebp, eax */
    ebp = eax;
    /* 6e32d3: imul ebp, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(ebp) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    ebp = t2;
    /* 6e32d6: sub ebp, 0x12c */
    t0 = ebp; t1 = 0x12cu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e32dc: jmp 0x6e3422 */
    goto L_6e3422;
L_6e32e1:
    /* 6e32e1: test byte ptr [esp + 0x24], 1 */
    ad = (uint32_t)(esp + 0x24u);
    t0 = R8(ad); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e32e6: je 0x6e32f2 */
    if (cc_e(F)) goto L_6e32f2;
L_6e32e8:
    /* 6e32e8: mov ebp, 0xffffff38 */
    ebp = 0xffffff38u;
    /* 6e32ed: jmp 0x6e3422 */
    goto L_6e3422;
L_6e32f2:
    /* 6e32f2: test dl, 2 */
    t0 = (edx & 0xffu); t1 = 0x2u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e32f5: je 0x6e3307 */
    if (cc_e(F)) goto L_6e3307;
L_6e32f7:
    /* 6e32f7: movsx eax, byte ptr [esi + 0x10] */
    ad = (uint32_t)(esi + 0x10u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e32fb: mov ebp, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    ebp = R32(ad);
    /* 6e3302: jmp 0x6e3422 */
    goto L_6e3422;
L_6e3307:
    /* 6e3307: test dl, 4 */
    t0 = (edx & 0xffu); t1 = 0x4u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e330a: je 0x6e331c */
    if (cc_e(F)) goto L_6e331c;
L_6e330c:
    /* 6e330c: movsx ecx, byte ptr [esi + 0x11] */
    ad = (uint32_t)(esi + 0x11u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3310: mov ebp, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    ebp = R32(ad);
    /* 6e3317: jmp 0x6e3422 */
    goto L_6e3422;
L_6e331c:
    /* 6e331c: test dl, 8 */
    t0 = (edx & 0xffu); t1 = 0x8u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e331f: je 0x6e3352 */
    if (cc_e(F)) goto L_6e3352;
L_6e3321:
    /* 6e3321: mov eax, edx */
    eax = edx;
    /* 6e3323: and eax, 0x800 */
    t0 = eax; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3328: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e332b: jne 0x6e3342 */
    if (!cc_e(F)) goto L_6e3342;
L_6e332d:
    /* 6e332d: test dl, 0x80 */
    t0 = (edx & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3330: jne 0x6e3342 */
    if (!cc_e(F)) goto L_6e3342;
L_6e3332:
    /* 6e3332: movsx ecx, byte ptr [esi + 0x12] */
    ad = (uint32_t)(esi + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3336: mov ebp, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    ebp = R32(ad);
    /* 6e333d: jmp 0x6e3422 */
    goto L_6e3422;
L_6e3342:
    /* 6e3342: movsx eax, byte ptr [esi + 0x16] */
    ad = (uint32_t)(esi + 0x16u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3346: mov ebp, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    ebp = R32(ad);
    /* 6e334d: jmp 0x6e3422 */
    goto L_6e3422;
L_6e3352:
    /* 6e3352: test dl, 0x10 */
    t0 = (edx & 0xffu); t1 = 0x10u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3355: je 0x6e3399 */
    if (cc_e(F)) goto L_6e3399;
L_6e3357:
    /* 6e3357: movsx eax, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e335b: movsx ecx, byte ptr [esi + 0x13] */
    ad = (uint32_t)(esi + 0x13u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e335f: add eax, -5 */
    t0 = eax; t1 = 0xfffffffbu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3362: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3364: mov edi, eax */
    edi = eax;
    /* 6e3366: jg 0x6e336a */
    if (!cc_le(F)) goto L_6e336a;
L_6e3368:
    /* 6e3368: mov edi, ecx */
    edi = ecx;
L_6e336a:
    /* 6e336a: movsx edx, byte ptr [esi + 0x12] */
    ad = (uint32_t)(esi + 0x12u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e336e: add edx, -5 */
    t0 = edx; t1 = 0xfffffffbu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e3371: cmp edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3373: jle 0x6e337d */
    if (cc_le(F)) goto L_6e337d;
L_6e3375:
    /* 6e3375: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3377: jg 0x6e337f */
    if (!cc_le(F)) goto L_6e337f;
L_6e3379:
    /* 6e3379: mov al, cl */
    eax = (eax & 0xffffff00u) | (((ecx & 0xffu)) & 0xffu);
    /* 6e337b: jmp 0x6e337f */
    goto L_6e337f;
L_6e337d:
    /* 6e337d: mov al, dl */
    eax = (eax & 0xffffff00u) | (((edx & 0xffu)) & 0xffu);
L_6e337f:
    /* 6e337f: mov edi, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    edi = R32(ad);
    /* 6e3383: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e338a: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e338d: mov ebp, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    ebp = R32(ad);
    /* 6e3394: jmp 0x6e3422 */
    goto L_6e3422;
L_6e3399:
    /* 6e3399: test dl, 0x20 */
    t0 = (edx & 0xffu); t1 = 0x20u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e339c: je 0x6e3406 */
    if (cc_e(F)) goto L_6e3406;
L_6e339e:
    /* 6e339e: mov eax, edx */
    eax = edx;
    /* 6e33a0: and eax, 0x800 */
    t0 = eax; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e33a5: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e33a8: jne 0x6e33f9 */
    if (!cc_e(F)) goto L_6e33f9;
L_6e33aa:
    /* 6e33aa: test dl, 0x80 */
    t0 = (edx & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e33ad: jne 0x6e33f9 */
    if (!cc_e(F)) goto L_6e33f9;
L_6e33af:
    /* 6e33af: movsx eax, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e33b3: movsx ecx, byte ptr [esi + 0x1a] */
    ad = (uint32_t)(esi + 0x1au);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e33b7: mov dword ptr [esp + 0x18], eax */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, eax);
    /* 6e33bb: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e33bd: fild dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e33c1: mov dword ptr [esp + 0x18], ecx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, ecx);
    /* 6e33c5: fild dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e33c9: fmul qword ptr [0x968968] */
    ad = (uint32_t)(0x968968u);
    x1 = x1 * rdf64(M, ad);
    /* 6e33cf: fstp qword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e33d3: fcom qword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e33d7: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e33d9: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e33dc: je 0x6e33e4 */
    if (cc_e(F)) goto L_6e33e4;
L_6e33de:
    /* 6e33de: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e33e0: fld qword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    x0 = (rdf64(M, ad));
L_6e33e4:
    /* 6e33e4: call 0x945640 */
    esp -= 4; W32(esp, 0x6e33e9u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e33e9: mov ebp, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    ebp = R32(ad);
    /* 6e33f0: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e33f7: jmp 0x6e3422 */
    goto L_6e3422;
L_6e33f9:
    /* 6e33f9: movsx eax, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e33fd: mov ebp, dword ptr [eax*4 + 0xa15cfc] */
    ad = (uint32_t)(eax * 4u + 0xa15cfcu);
    ebp = R32(ad);
    /* 6e3404: jmp 0x6e3422 */
    goto L_6e3422;
L_6e3406:
    /* 6e3406: test dl, 0x40 */
    t0 = (edx & 0xffu); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3409: je 0x6e3418 */
    if (cc_e(F)) goto L_6e3418;
L_6e340b:
    /* 6e340b: movsx ecx, byte ptr [esi + 0x15] */
    ad = (uint32_t)(esi + 0x15u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e340f: mov ebp, dword ptr [ecx*4 + 0xa15cfc] */
    ad = (uint32_t)(ecx * 4u + 0xa15cfcu);
    ebp = R32(ad);
    /* 6e3416: jmp 0x6e3422 */
    goto L_6e3422;
L_6e3418:
    /* 6e3418: mov ebp, 0x64 */
    ebp = 0x64u;
    /* 6e341d: jmp 0x6e3422 */
    goto L_6e3422;
L_6e341f:
    /* 6e341f: add edi, 0x64 */
    t0 = edi; t1 = 0x64u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
L_6e3422:
    /* 6e3422: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e3426: test ah, 2 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x2u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3429: jne 0x6e361c */
    if (!cc_e(F)) goto L_6e361c;
L_6e342f:
    /* 6e342f: mov eax, ebx */
    eax = ebx;
    /* 6e3431: and eax, 0x1000 */
    t0 = eax; t1 = 0x1000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3436: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e3439: je 0x6e344d */
    if (cc_e(F)) goto L_6e344d;
L_6e343b:
    /* 6e343b: movsx eax, byte ptr [esi + 0x1a] */
    ad = (uint32_t)(esi + 0x1au);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e343f: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3442: lea ecx, [eax + eax*4] */
    ecx = (uint32_t)(eax + eax * 4u);
    /* 6e3445: lea edi, [edi + ecx*2] */
    edi = (uint32_t)(edi + ecx * 2u);
    /* 6e3448: jmp 0x6e3513 */
    goto L_6e3513;
L_6e344d:
    /* 6e344d: test bl, 0x80 */
    t0 = (ebx & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3450: je 0x6e3464 */
    if (cc_e(F)) goto L_6e3464;
L_6e3452:
    /* 6e3452: movsx eax, byte ptr [esi + 0x18] */
    ad = (uint32_t)(esi + 0x18u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3456: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3459: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e345c: lea edi, [edi + eax*2] */
    edi = (uint32_t)(edi + eax * 2u);
    /* 6e345f: jmp 0x6e3513 */
    goto L_6e3513;
L_6e3464:
    /* 6e3464: mov ecx, ebx */
    ecx = ebx;
    /* 6e3466: and ecx, 0x100 */
    t0 = ecx; t1 = 0x100u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e346c: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e346f: je 0x6e349e */
    if (cc_e(F)) goto L_6e349e;
L_6e3471:
    /* 6e3471: movsx eax, byte ptr [esi + 0x18] */
    ad = (uint32_t)(esi + 0x18u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3475: movsx ecx, byte ptr [esi + 0x19] */
    ad = (uint32_t)(esi + 0x19u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3479: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e347a: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e347c: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e347e: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3480: jg 0x6e3484 */
    if (!cc_le(F)) goto L_6e3484;
L_6e3482:
    /* 6e3482: mov eax, ecx */
    eax = ecx;
L_6e3484:
    /* 6e3484: lea edx, [eax + eax*4 - 0x3c] */
    edx = (uint32_t)(eax + eax * 4u + 0xffffffc4u);
    /* 6e3488: movsx eax, byte ptr [esi + 0x30] */
    ad = (uint32_t)(esi + 0x30u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e348c: add eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e348e: lea edi, [eax + edx*2] */
    edi = (uint32_t)(eax + edx * 2u);
    /* 6e3491: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e3498: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
    /* 6e349c: jmp 0x6e3517 */
    goto L_6e3517;
L_6e349e:
    /* 6e349e: mov ecx, ebx */
    ecx = ebx;
    /* 6e34a0: and ecx, 0x200 */
    t0 = ecx; t1 = 0x200u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e34a6: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e34a9: je 0x6e34ba */
    if (cc_e(F)) goto L_6e34ba;
L_6e34ab:
    /* 6e34ab: movsx eax, byte ptr [esi + 0x19] */
    ad = (uint32_t)(esi + 0x19u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e34af: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e34b2: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e34b5: lea edi, [edi + eax*2] */
    edi = (uint32_t)(edi + eax * 2u);
    /* 6e34b8: jmp 0x6e3513 */
    goto L_6e3513;
L_6e34ba:
    /* 6e34ba: mov ecx, ebx */
    ecx = ebx;
    /* 6e34bc: and ecx, 0x400 */
    t0 = ecx; t1 = 0x400u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e34c2: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e34c5: je 0x6e34f4 */
    if (cc_e(F)) goto L_6e34f4;
L_6e34c7:
    /* 6e34c7: movsx eax, byte ptr [esi + 0x17] */
    ad = (uint32_t)(esi + 0x17u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e34cb: movsx ecx, byte ptr [esi + 0x19] */
    ad = (uint32_t)(esi + 0x19u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e34cf: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e34d0: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e34d2: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e34d4: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e34d6: jg 0x6e34da */
    if (!cc_le(F)) goto L_6e34da;
L_6e34d8:
    /* 6e34d8: mov eax, ecx */
    eax = ecx;
L_6e34da:
    /* 6e34da: lea edx, [eax + eax*4 - 0x3c] */
    edx = (uint32_t)(eax + eax * 4u + 0xffffffc4u);
    /* 6e34de: movsx eax, byte ptr [esi + 0x3b] */
    ad = (uint32_t)(esi + 0x3bu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e34e2: add eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e34e4: lea edi, [eax + edx*2] */
    edi = (uint32_t)(eax + edx * 2u);
    /* 6e34e7: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e34ee: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
    /* 6e34f2: jmp 0x6e3517 */
    goto L_6e3517;
L_6e34f4:
    /* 6e34f4: mov ecx, ebx */
    ecx = ebx;
    /* 6e34f6: and ecx, 0x800 */
    t0 = ecx; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e34fc: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e34ff: je 0x6e3510 */
    if (cc_e(F)) goto L_6e3510;
L_6e3501:
    /* 6e3501: movsx eax, byte ptr [esi + 0x17] */
    ad = (uint32_t)(esi + 0x17u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3505: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3508: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e350b: lea edi, [edi + eax*2] */
    edi = (uint32_t)(edi + eax * 2u);
    /* 6e350e: jmp 0x6e3513 */
    goto L_6e3513;
L_6e3510:
    /* 6e3510: add edi, 0x64 */
    t0 = edi; t1 = 0x64u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
L_6e3513:
    /* 6e3513: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
L_6e3517:
    /* 6e3517: test dx, dx */
    t0 = (edx & 0xffffu); t1 = (edx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e351a: je 0x6e3623 */
    if (cc_e(F)) goto L_6e3623;
L_6e3520:
    /* 6e3520: cmp word ptr [esp + 0x98], bx */
    ad = (uint32_t)(esp + 0x98u);
    t0 = R16(ad); t1 = (ebx & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3528: je 0x6e3623 */
    if (cc_e(F)) goto L_6e3623;
L_6e352e:
    /* 6e352e: mov eax, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    eax = R32(ad);
    /* 6e3535: mov ecx, eax */
    ecx = eax;
    /* 6e3537: and ecx, 0x1000 */
    t0 = ecx; t1 = 0x1000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e353d: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e3540: je 0x6e3555 */
    if (cc_e(F)) goto L_6e3555;
L_6e3542:
    /* 6e3542: movsx eax, byte ptr [esi + 0x1a] */
    ad = (uint32_t)(esi + 0x1au);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3546: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3549: lea edx, [eax + eax*4] */
    edx = (uint32_t)(eax + eax * 4u);
    /* 6e354c: lea ebp, [ebp + edx*2] */
    ebp = (uint32_t)(ebp + edx * 2u);
    /* 6e3550: jmp 0x6e3604 */
    goto L_6e3604;
L_6e3555:
    /* 6e3555: test al, 0x80 */
    t0 = (eax & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3557: je 0x6e356c */
    if (cc_e(F)) goto L_6e356c;
L_6e3559:
    /* 6e3559: movsx eax, byte ptr [esi + 0x18] */
    ad = (uint32_t)(esi + 0x18u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e355d: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3560: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3563: lea ebp, [ebp + eax*2] */
    ebp = (uint32_t)(ebp + eax * 2u);
    /* 6e3567: jmp 0x6e3604 */
    goto L_6e3604;
L_6e356c:
    /* 6e356c: mov ecx, eax */
    ecx = eax;
    /* 6e356e: and ecx, 0x100 */
    t0 = ecx; t1 = 0x100u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e3574: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e3577: je 0x6e359b */
    if (cc_e(F)) goto L_6e359b;
L_6e3579:
    /* 6e3579: movsx eax, byte ptr [esi + 0x18] */
    ad = (uint32_t)(esi + 0x18u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e357d: movsx ecx, byte ptr [esi + 0x19] */
    ad = (uint32_t)(esi + 0x19u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3581: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e3582: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3584: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3586: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3588: jg 0x6e358c */
    if (!cc_le(F)) goto L_6e358c;
L_6e358a:
    /* 6e358a: mov eax, ecx */
    eax = ecx;
L_6e358c:
    /* 6e358c: lea edx, [eax + eax*4 - 0x3c] */
    edx = (uint32_t)(eax + eax * 4u + 0xffffffc4u);
    /* 6e3590: movsx eax, byte ptr [esi + 0x30] */
    ad = (uint32_t)(esi + 0x30u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3594: add eax, ebp */
    t0 = eax; t1 = ebp;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3596: lea ebp, [eax + edx*2] */
    ebp = (uint32_t)(eax + edx * 2u);
    /* 6e3599: jmp 0x6e3604 */
    goto L_6e3604;
L_6e359b:
    /* 6e359b: mov ecx, eax */
    ecx = eax;
    /* 6e359d: and ecx, 0x200 */
    t0 = ecx; t1 = 0x200u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e35a3: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e35a6: je 0x6e35b8 */
    if (cc_e(F)) goto L_6e35b8;
L_6e35a8:
    /* 6e35a8: movsx eax, byte ptr [esi + 0x19] */
    ad = (uint32_t)(esi + 0x19u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e35ac: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e35af: lea edx, [eax + eax*4] */
    edx = (uint32_t)(eax + eax * 4u);
    /* 6e35b2: lea ebp, [ebp + edx*2] */
    ebp = (uint32_t)(ebp + edx * 2u);
    /* 6e35b6: jmp 0x6e3604 */
    goto L_6e3604;
L_6e35b8:
    /* 6e35b8: mov ecx, eax */
    ecx = eax;
    /* 6e35ba: and ecx, 0x400 */
    t0 = ecx; t1 = 0x400u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e35c0: test cx, cx */
    t0 = (ecx & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e35c3: je 0x6e35e7 */
    if (cc_e(F)) goto L_6e35e7;
L_6e35c5:
    /* 6e35c5: movsx eax, byte ptr [esi + 0x17] */
    ad = (uint32_t)(esi + 0x17u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e35c9: movsx ecx, byte ptr [esi + 0x19] */
    ad = (uint32_t)(esi + 0x19u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e35cd: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e35ce: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e35d0: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e35d2: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e35d4: jg 0x6e35d8 */
    if (!cc_le(F)) goto L_6e35d8;
L_6e35d6:
    /* 6e35d6: mov eax, ecx */
    eax = ecx;
L_6e35d8:
    /* 6e35d8: lea edx, [eax + eax*4 - 0x3c] */
    edx = (uint32_t)(eax + eax * 4u + 0xffffffc4u);
    /* 6e35dc: movsx eax, byte ptr [esi + 0x3b] */
    ad = (uint32_t)(esi + 0x3bu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e35e0: add eax, ebp */
    t0 = eax; t1 = ebp;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e35e2: lea ebp, [eax + edx*2] */
    ebp = (uint32_t)(eax + edx * 2u);
    /* 6e35e5: jmp 0x6e3604 */
    goto L_6e3604;
L_6e35e7:
    /* 6e35e7: and eax, 0x800 */
    t0 = eax; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e35ec: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e35ef: je 0x6e3601 */
    if (cc_e(F)) goto L_6e3601;
L_6e35f1:
    /* 6e35f1: movsx eax, byte ptr [esi + 0x17] */
    ad = (uint32_t)(esi + 0x17u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e35f5: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e35f8: lea ecx, [eax + eax*4] */
    ecx = (uint32_t)(eax + eax * 4u);
    /* 6e35fb: lea ebp, [ebp + ecx*2] */
    ebp = (uint32_t)(ebp + ecx * 2u);
    /* 6e35ff: jmp 0x6e3604 */
    goto L_6e3604;
L_6e3601:
    /* 6e3601: add ebp, 0x64 */
    t0 = ebp; t1 = 0x64u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
L_6e3604:
    /* 6e3604: lea ecx, [ebp + edi*2] */
    ecx = (uint32_t)(ebp + edi * 2u);
    /* 6e3608: mov eax, 0x55555556 */
    eax = 0x55555556u;
    /* 6e360d: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e360f: mov eax, edx */
    eax = edx;
    /* 6e3611: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3614: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e3616: mov dword ptr [esp + 0x18], edx */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edx);
    /* 6e361a: jmp 0x6e3623 */
    goto L_6e3623;
L_6e361c:
    /* 6e361c: add edi, 0x64 */
    t0 = edi; t1 = 0x64u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e361f: mov dword ptr [esp + 0x18], edi */
    ad = (uint32_t)(esp + 0x18u);
    W32(ad, edi);
L_6e3623:
    /* 6e3623: test byte ptr [esp + 0x74], 0x40 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R8(ad); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3628: je 0x6e375d */
    if (cc_e(F)) goto L_6e375d;
L_6e362e:
    /* 6e362e: movsx ecx, word ptr [esi + 0xb] */
    ad = (uint32_t)(esi + 0xbu);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3632: mov eax, 0x51eb851f */
    eax = 0x51eb851fu;
    /* 6e3637: mov ebp, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebp = R32(ad);
    /* 6e363b: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e363d: sar edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e3640: mov eax, dword ptr [ebp + 0x39] */
    ad = (uint32_t)(ebp + 0x39u);
    eax = R32(ad);
    /* 6e3643: mov ecx, edx */
    ecx = edx;
    /* 6e3645: shr ecx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ecx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e3648: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e364a: mov byte ptr [esp + 0x12], 1 */
    ad = (uint32_t)(esp + 0x12u);
    W8(ad, 0x1u);
    /* 6e364f: mov edi, edx */
    edi = edx;
    /* 6e3651: mov edx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    edx = R32(ad);
    /* 6e3655: cmp edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3657: mov dword ptr [esp + 0x1c], edi */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edi);
    /* 6e365b: jne 0x6e3734 */
    if (!cc_e(F)) goto L_6e3734;
L_6e3661:
    /* 6e3661: mov eax, dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    eax = R32(ad);
    /* 6e3668: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e366a: je 0x6e3734 */
    if (cc_e(F)) goto L_6e3734;
L_6e3670:
    /* 6e3670: mov ecx, dword ptr [eax + 0x3e] */
    ad = (uint32_t)(eax + 0x3eu);
    ecx = R32(ad);
    /* 6e3673: mov eax, dword ptr [eax + 0x42] */
    ad = (uint32_t)(eax + 0x42u);
    eax = R32(ad);
    /* 6e3676: mov dword ptr [esp + 0x50], ecx */
    ad = (uint32_t)(esp + 0x50u);
    W32(ad, ecx);
    /* 6e367a: mov dx, word ptr [esp + 0x52] */
    ad = (uint32_t)(esp + 0x52u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e367f: mov dword ptr [esp + 0x54], eax */
    ad = (uint32_t)(esp + 0x54u);
    W32(ad, eax);
    /* 6e3683: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3687: cmp dx, ax */
    t0 = (edx & 0xffffu); t1 = (eax & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e368a: jb 0x6e36a3 */
    if (cc_b(F)) goto L_6e36a3;
L_6e368c:
    /* 6e368c: ja 0x6e3734 */
    if (!cc_be(F)) goto L_6e3734;
L_6e3692:
    /* 6e3692: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3694: cmp cx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    t0 = (ecx & 0xffffu); t1 = R16(ad);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3698: setl al */
    eax = (eax & 0xffffff00u) | (((uint32_t)cc_l(F)) & 0xffu);
    /* 6e369b: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e369d: je 0x6e3734 */
    if (cc_e(F)) goto L_6e3734;
L_6e36a3:
    /* 6e36a3: lea ecx, [esp + 0x48] */
    ecx = (uint32_t)(esp + 0x48u);
    /* 6e36a7: push 0x16d */
    t0 = 0x16du; esp -= 4; W32(esp, t0);
    /* 6e36ac: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e36ad: mov ecx, 0xae2c90 */
    ecx = 0xae2c90u;
    /* 6e36b2: call 0x54c8e0 */
    esp -= 4; W32(esp, 0x6e36b7u); X87_OUT(0); SYNC(); eax = c_0054c8e0(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u)); ecx = cpu.ecx; edx = cpu.edx; esp += 12u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e36b7: mov ecx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ecx = R32(ad);
    /* 6e36b9: mov edx, dword ptr [eax + 4] */
    ad = (uint32_t)(eax + 0x4u);
    edx = R32(ad);
    /* 6e36bc: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e36c0: mov dword ptr [esp + 0x50], ecx */
    ad = (uint32_t)(esp + 0x50u);
    W32(ad, ecx);
    /* 6e36c4: mov dword ptr [esp + 0x54], edx */
    ad = (uint32_t)(esp + 0x54u);
    W32(ad, edx);
    /* 6e36c8: mov dx, word ptr [esp + 0x52] */
    ad = (uint32_t)(esp + 0x52u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e36cd: cmp dx, ax */
    t0 = (edx & 0xffffu); t1 = (eax & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e36d0: jb 0x6e36e1 */
    if (cc_b(F)) goto L_6e36e1;
L_6e36d2:
    /* 6e36d2: ja 0x6e3734 */
    if (!cc_be(F)) goto L_6e3734;
L_6e36d4:
    /* 6e36d4: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e36d6: cmp cx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    t0 = (ecx & 0xffffu); t1 = R16(ad);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e36da: setl al */
    eax = (eax & 0xffffff00u) | (((uint32_t)cc_l(F)) & 0xffu);
    /* 6e36dd: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e36df: je 0x6e3734 */
    if (cc_e(F)) goto L_6e3734;
L_6e36e1:
    /* 6e36e1: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e36e3: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e36e7: mov ecx, eax */
    ecx = eax;
    /* 6e36e9: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e36eb: mov ax, word ptr [0xae2c92] */
    ad = (uint32_t)(0xae2c92u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e36f1: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e36f3: movsx ecx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e36f7: lea edx, [eax + eax*8] */
    edx = (uint32_t)(eax + eax * 8u);
    /* 6e36fa: lea eax, [eax + edx*8] */
    eax = (uint32_t)(eax + edx * 8u);
    /* 6e36fd: movsx edx, word ptr [0xae2c90] */
    ad = (uint32_t)(0xae2c90u);
    edx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3704: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3707: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3709: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e370b: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e3712: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e3719: fmul qword ptr [0x96a350] */
    ad = (uint32_t)(0x96a350u);
    x0 = x0 * rdf64(M, ad);
    /* 6e371f: fsubr qword ptr [0x968fa8] */
    ad = (uint32_t)(0x968fa8u);
    x0 = rdf64(M, ad) - x0;
    /* 6e3725: fimul dword ptr [esp + 0x1c] */
    ad = (uint32_t)(esp + 0x1cu);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e3729: call 0x945640 */
    esp -= 4; W32(esp, 0x6e372eu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e372e: mov edi, eax */
    edi = eax;
    /* 6e3730: mov dword ptr [esp + 0x1c], edi */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edi);
L_6e3734:
    /* 6e3734: mov bl, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3738: test bl, bl */
    t0 = (ebx & 0xffu); t1 = (ebx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e373a: je 0x6e3769 */
    if (cc_e(F)) goto L_6e3769;
L_6e373c:
    /* 6e373c: mov ecx, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    ecx = R32(ad);
    /* 6e3743: lea eax, [edi + edi*4] */
    eax = (uint32_t)(edi + edi * 4u);
    /* 6e3746: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3749: shl eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e374c: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e374e: jge 0x6e3769 */
    if (!cc_l(F)) goto L_6e3769;
L_6e3750:
    /* 6e3750: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e3751: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e3752: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e3753: mov eax, 0xffffd8f0 */
    eax = 0xffffd8f0u;
    /* 6e3758: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e3759: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e375c: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e375d:
    /* 6e375d: mov bl, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3761: mov ebp, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebp = R32(ad);
    /* 6e3765: mov edi, dword ptr [esp + 0x1c] */
    ad = (uint32_t)(esp + 0x1cu);
    edi = R32(ad);
L_6e3769:
    /* 6e3769: test byte ptr [esp + 0x74], 0x10 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R8(ad); t1 = 0x10u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e376e: je 0x6e37ee */
    if (cc_e(F)) goto L_6e37ee;
L_6e3770:
    /* 6e3770: mov dl, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3774: movsx ecx, word ptr [esi + 9] */
    ad = (uint32_t)(esi + 0x9u);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3778: inc dl */
    t3 = f_cf(F); t0 = (edx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e377a: mov dword ptr [esp + 0x98], ecx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, ecx);
    /* 6e3781: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e3788: mov byte ptr [esp + 0x12], dl */
    ad = (uint32_t)(esp + 0x12u);
    W8(ad, (edx & 0xffu));
    /* 6e378c: mov edx, dword ptr [ebp + 0x1a] */
    ad = (uint32_t)(ebp + 0x1au);
    edx = R32(ad);
    /* 6e378f: movsx eax, word ptr [edx + 0x8e] */
    ad = (uint32_t)(edx + 0x8eu);
    eax = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3796: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e379d: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e37a4: fmul qword ptr [0x96a5c0] */
    ad = (uint32_t)(0x96a5c0u);
    x1 = x1 * rdf64(M, ad);
    /* 6e37aa: fsubr qword ptr [0x968950] */
    ad = (uint32_t)(0x968950u);
    x1 = rdf64(M, ad) - x1;
    /* 6e37b0: fmul qword ptr [0x968ff8] */
    ad = (uint32_t)(0x968ff8u);
    x1 = x1 * rdf64(M, ad);
    /* 6e37b6: fdivp st(1) */
    x0 = x0 / x1;
    (void)0;
    /* 6e37b8: call 0x945640 */
    esp -= 4; W32(esp, 0x6e37bdu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e37bd: add edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e37bf: test bl, bl */
    t0 = (ebx & 0xffu); t1 = (ebx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e37c1: mov dword ptr [esp + 0x1c], edi */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edi);
    /* 6e37c5: je 0x6e37ee */
    if (cc_e(F)) goto L_6e37ee;
L_6e37c7:
    /* 6e37c7: movsx ecx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e37cc: lea eax, [edi + edi*4] */
    eax = (uint32_t)(edi + edi * 4u);
    /* 6e37cf: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e37d2: shl eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e37d5: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e37d6: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e37d6u, &eax, &edx, t1);
    /* 6e37d8: cmp eax, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    t0 = eax; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e37df: jge 0x6e37ee */
    if (!cc_l(F)) goto L_6e37ee;
L_6e37e1:
    /* 6e37e1: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e37e2: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e37e3: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e37e4: mov eax, 0xffffd8f0 */
    eax = 0xffffd8f0u;
    /* 6e37e9: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e37ea: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e37ed: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e37ee:
    /* 6e37ee: test byte ptr [esp + 0x74], 0x20 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R8(ad); t1 = 0x20u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e37f3: je 0x6e3845 */
    if (cc_e(F)) goto L_6e3845;
L_6e37f5:
    /* 6e37f5: mov cl, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e37f9: mov eax, 0x51eb851f */
    eax = 0x51eb851fu;
    /* 6e37fe: inc cl */
    t3 = f_cf(F); t0 = (ecx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    ecx = (ecx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e3800: mov byte ptr [esp + 0x12], cl */
    ad = (uint32_t)(esp + 0x12u);
    W8(ad, (ecx & 0xffu));
    /* 6e3804: movsx ecx, word ptr [esi + 0xd] */
    ad = (uint32_t)(esi + 0xdu);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3808: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e380a: sar edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e380d: mov eax, edx */
    eax = edx;
    /* 6e380f: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3812: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e3814: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e3816: test bl, bl */
    t0 = (ebx & 0xffu); t1 = (ebx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3818: mov dword ptr [esp + 0x1c], edi */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edi);
    /* 6e381c: je 0x6e3845 */
    if (cc_e(F)) goto L_6e3845;
L_6e381e:
    /* 6e381e: movsx ecx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3823: lea eax, [edi + edi*4] */
    eax = (uint32_t)(edi + edi * 4u);
    /* 6e3826: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3829: shl eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e382c: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e382d: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e382du, &eax, &edx, t1);
    /* 6e382f: cmp eax, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    t0 = eax; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3836: jge 0x6e3845 */
    if (!cc_l(F)) goto L_6e3845;
L_6e3838:
    /* 6e3838: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e3839: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e383a: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e383b: mov eax, 0xffffd8f0 */
    eax = 0xffffd8f0u;
    /* 6e3840: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e3841: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e3844: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e3845:
    /* 6e3845: test byte ptr [esp + 0x74], 1 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R8(ad); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e384a: mov eax, dword ptr [esp + 0x6c] */
    ad = (uint32_t)(esp + 0x6cu);
    eax = R32(ad);
    /* 6e384e: je 0x6e3a17 */
    if (cc_e(F)) goto L_6e3a17;
L_6e3854:
    /* 6e3854: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3856: je 0x6e3a17 */
    if (cc_e(F)) goto L_6e3a17;
L_6e385c:
    /* 6e385c: test byte ptr [esp + 0x24], 1 */
    ad = (uint32_t)(esp + 0x24u);
    t0 = R8(ad); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3861: jne 0x6e3a17 */
    if (!cc_e(F)) goto L_6e3a17;
L_6e3867:
    /* 6e3867: mov edi, dword ptr [eax + 0x19e] */
    ad = (uint32_t)(eax + 0x19eu);
    edi = R32(ad);
    /* 6e386d: mov dword ptr [esp + 0x98], 0 */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, 0x0u);
    /* 6e3878: cmp word ptr [edi + 0x8ed4], 0x1ef */
    ad = (uint32_t)(edi + 0x8ed4u);
    t0 = R16(ad); t1 = 0x1efu;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3881: je 0x6e391d */
    if (cc_e(F)) goto L_6e391d;
L_6e3887:
    /* 6e3887: mov edx, eax */
    edx = eax;
    /* 6e3889: mov bl, byte ptr [edx + 0x27] */
    ad = (uint32_t)(edx + 0x27u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e388c: movsx eax, bl */
    eax = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e388f: lea ecx, [eax + eax*2] */
    ecx = (uint32_t)(eax + eax * 2u);
    /* 6e3892: lea edx, [eax + ecx*4] */
    edx = (uint32_t)(eax + ecx * 4u);
    /* 6e3895: shl edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e3898: mov eax, dword ptr [edx + edi + 0x904d] */
    ad = (uint32_t)(edx + edi + 0x904du);
    eax = R32(ad);
    /* 6e389f: lea ebp, [edx + edi] */
    ebp = (uint32_t)(edx + edi);
    /* 6e38a2: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e38a4: je 0x6e3931 */
    if (cc_e(F)) goto L_6e3931;
L_6e38aa:
    /* 6e38aa: mov edx, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    edx = R32(ad);
    /* 6e38b0: mov ecx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ecx = R32(ad);
    /* 6e38b2: add edx, -0x10 */
    t0 = edx; t1 = 0xfffffff0u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e38b5: cmp ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e38b7: jl 0x6e3931 */
    if (cc_l(F)) goto L_6e3931;
L_6e38b9:
    /* 6e38b9: cmp ecx, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    t0 = ecx; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e38bf: jge 0x6e3931 */
    if (!cc_l(F)) goto L_6e3931;
L_6e38c1:
    /* 6e38c1: mov cl, byte ptr [eax + 0x5f] */
    ad = (uint32_t)(eax + 0x5fu);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e38c4: test cl, cl */
    t0 = (ecx & 0xffu); t1 = (ecx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e38c6: je 0x6e3931 */
    if (cc_e(F)) goto L_6e3931;
L_6e38c8:
    /* 6e38c8: mov ecx, dword ptr [0xb63c98] */
    ad = (uint32_t)(0xb63c98u);
    ecx = R32(ad);
    /* 6e38ce: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e38cf: call 0x5fd210 */
    esp -= 4; W32(esp, 0x6e38d4u); X87_OUT(0); SYNC(); eax = c_005fd210(esp, R32(esp), ecx, R32(esp + 4u)); ecx = cpu.ecx; edx = cpu.edx; esp += 8u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e38d4: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e38d6: jne 0x6e3931 */
    if (!cc_e(F)) goto L_6e3931;
L_6e38d8:
    /* 6e38d8: mov al, byte ptr [ebp + 0x904b] */
    ad = (uint32_t)(ebp + 0x904bu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e38de: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e38e0: je 0x6e391d */
    if (cc_e(F)) goto L_6e391d;
L_6e38e2:
    /* 6e38e2: test bl, bl */
    t0 = (ebx & 0xffu); t1 = (ebx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e38e4: jne 0x6e38f1 */
    if (!cc_e(F)) goto L_6e38f1;
L_6e38e6:
    /* 6e38e6: mov eax, dword ptr [edi + 0x4792] */
    ad = (uint32_t)(edi + 0x4792u);
    eax = R32(ad);
    /* 6e38ec: mov eax, dword ptr [eax + 0x1c] */
    ad = (uint32_t)(eax + 0x1cu);
    eax = R32(ad);
    /* 6e38ef: jmp 0x6e38fa */
    goto L_6e38fa;
L_6e38f1:
    /* 6e38f1: mov ecx, dword ptr [edi + 0x4792] */
    ad = (uint32_t)(edi + 0x4792u);
    ecx = R32(ad);
    /* 6e38f7: mov eax, dword ptr [ecx + 0x20] */
    ad = (uint32_t)(ecx + 0x20u);
    eax = R32(ad);
L_6e38fa:
    /* 6e38fa: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e38fb: call 0x53b900 */
    esp -= 4; W32(esp, 0x6e3900u); X87_OUT(0); SYNC(); eax = c_0053b900(esp, R32(esp), ecx, R32(esp + 4u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3900: add esp, 4 */
    t0 = esp; t1 = 0x4u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e3903: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3905: jne 0x6e391d */
    if (!cc_e(F)) goto L_6e391d;
L_6e3907:
    /* 6e3907: mov ebp, dword ptr [ebp + 0x904d] */
    ad = (uint32_t)(ebp + 0x904du);
    ebp = R32(ad);
    /* 6e390d: mov ecx, dword ptr [0xb63c98] */
    ad = (uint32_t)(0xb63c98u);
    ecx = R32(ad);
    /* 6e3913: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e3914: call 0x5fd480 */
    esp -= 4; W32(esp, 0x6e3919u); X87_OUT(0); SYNC(); f_005fd480(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3919: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e391b: je 0x6e3931 */
    if (cc_e(F)) goto L_6e3931;
L_6e391d:
    /* 6e391d: mov edx, dword ptr [esp + 0x6c] */
    ad = (uint32_t)(esp + 0x6cu);
    edx = R32(ad);
    /* 6e3921: cmp byte ptr [edx], 0xb */
    ad = (uint32_t)(edx);
    t0 = R8(ad); t1 = 0xbu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3924: jge 0x6e3931 */
    if (!cc_l(F)) goto L_6e3931;
L_6e3926:
    /* 6e3926: mov dword ptr [esp + 0x98], 0xfffff830 */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, 0xfffff830u);
L_6e3931:
    /* 6e3931: mov edi, dword ptr [esp + 0x6c] */
    ad = (uint32_t)(esp + 0x6cu);
    edi = R32(ad);
    /* 6e3935: mov al, byte ptr [edi + 0x19] */
    ad = (uint32_t)(edi + 0x19u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3938: cmp al, 0xff */
    t0 = (eax & 0xffu); t1 = 0xffu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e393a: jne 0x6e399f */
    if (!cc_e(F)) goto L_6e399f;
L_6e393c:
    /* 6e393c: mov eax, dword ptr [edi + 0x19e] */
    ad = (uint32_t)(edi + 0x19eu);
    eax = R32(ad);
    /* 6e3942: movsx ecx, word ptr [eax + 0x8ed0] */
    ad = (uint32_t)(eax + 0x8ed0u);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3949: mov eax, 0x2e8ba2e9 */
    eax = 0x2e8ba2e9u;
    /* 6e394e: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e3950: sar edx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e3952: mov ecx, edx */
    ecx = edx;
    /* 6e3954: shr ecx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ecx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e3957: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e3959: mov ecx, 0x3c */
    ecx = 0x3cu;
    /* 6e395e: sub ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e3960: mov eax, ecx */
    eax = ecx;
    /* 6e3962: shl eax, 4 */
    t1 = 4u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3965: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3967: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e396a: shl eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e396c: cmp eax, 0xbb8 */
    t0 = eax; t1 = 0xbb8u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3971: jl 0x6e3978 */
    if (cc_l(F)) goto L_6e3978;
L_6e3973:
    /* 6e3973: mov eax, 0xbb8 */
    eax = 0xbb8u;
L_6e3978:
    /* 6e3978: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e397f: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e3981: mov al, byte ptr [esi + 0xf] */
    ad = (uint32_t)(esi + 0xfu);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3984: cmp al, 1 */
    t0 = (eax & 0xffu); t1 = 0x1u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3986: jle 0x6e3990 */
    if (cc_le(F)) goto L_6e3990;
L_6e3988:
    /* 6e3988: add edx, 0xdac */
    t0 = edx; t1 = 0xdacu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e398e: jmp 0x6e39e6 */
    goto L_6e39e6;
L_6e3990:
    /* 6e3990: cmp edx, 0xfffff830 */
    t0 = edx; t1 = 0xfffff830u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3996: jge 0x6e39e6 */
    if (!cc_l(F)) goto L_6e39e6;
L_6e3998:
    /* 6e3998: mov edx, 0xfffff830 */
    edx = 0xfffff830u;
    /* 6e399d: jmp 0x6e39e6 */
    goto L_6e39e6;
L_6e399f:
    /* 6e399f: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e39a1: jl 0x6e39df */
    if (cc_l(F)) goto L_6e39df;
L_6e39a3:
    /* 6e39a3: mov edx, dword ptr [edi + 0x19e] */
    ad = (uint32_t)(edi + 0x19eu);
    edx = R32(ad);
    /* 6e39a9: mov eax, 0x2e8ba2e9 */
    eax = 0x2e8ba2e9u;
    /* 6e39ae: movsx ecx, word ptr [edx + 0x8ed0] */
    ad = (uint32_t)(edx + 0x8ed0u);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e39b5: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e39b7: mov cl, byte ptr [edi + 0x1f] */
    ad = (uint32_t)(edi + 0x1fu);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e39ba: sar edx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e39bc: mov eax, edx */
    eax = edx;
    /* 6e39be: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e39c1: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e39c3: sub dl, cl */
    t0 = (edx & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e39c5: cmp dl, 0x3c */
    t0 = (edx & 0xffu); t1 = 0x3cu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e39c8: jge 0x6e39df */
    if (!cc_l(F)) goto L_6e39df;
L_6e39ca:
    /* 6e39ca: movsx eax, dl */
    eax = (uint32_t)(int32_t)(int8_t)((edx & 0xffu));
    /* 6e39cd: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e39d4: sub eax, 0x3c */
    t0 = eax; t1 = 0x3cu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e39d7: lea ecx, [eax + eax*4] */
    ecx = (uint32_t)(eax + eax * 4u);
    /* 6e39da: lea edx, [edx + ecx*8] */
    edx = (uint32_t)(edx + ecx * 8u);
    /* 6e39dd: jmp 0x6e39e6 */
    goto L_6e39e6;
L_6e39df:
    /* 6e39df: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
L_6e39e6:
    /* 6e39e6: mov al, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e39ea: mov ebp, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebp = R32(ad);
    /* 6e39ee: movsx ecx, word ptr [edi + 0x35] */
    ad = (uint32_t)(edi + 0x35u);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e39f2: inc al */
    t3 = f_cf(F); t0 = (eax & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e39f4: sub ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e39f6: mov byte ptr [esp + 0x12], al */
    ad = (uint32_t)(esp + 0x12u);
    W8(ad, (eax & 0xffu));
    /* 6e39fa: mov eax, 0x51eb851f */
    eax = 0x51eb851fu;
    /* 6e39ff: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e3a01: sar edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e3a04: mov eax, edx */
    eax = edx;
    /* 6e3a06: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3a09: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e3a0b: mov eax, dword ptr [esp + 0x1c] */
    ad = (uint32_t)(esp + 0x1cu);
    eax = R32(ad);
    /* 6e3a0f: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3a11: mov dword ptr [esp + 0x1c], eax */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, eax);
    /* 6e3a15: mov edi, eax */
    edi = eax;
L_6e3a17:
    /* 6e3a17: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e3a1b: and eax, 4 */
    t0 = eax; t1 = 0x4u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3a1e: mov dword ptr [esp + 0x50], eax */
    ad = (uint32_t)(esp + 0x50u);
    W32(ad, eax);
    /* 6e3a22: je 0x6e3a64 */
    if (cc_e(F)) goto L_6e3a64;
L_6e3a24:
    /* 6e3a24: mov ecx, dword ptr [ebp] */
    ad = (uint32_t)(ebp);
    ecx = R32(ad);
    /* 6e3a27: mov eax, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    eax = R32(ad);
    /* 6e3a2c: cmp ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3a2e: jge 0x6e3a64 */
    if (!cc_l(F)) goto L_6e3a64;
L_6e3a30:
    /* 6e3a30: mov ecx, dword ptr [0xb74350] */
    ad = (uint32_t)(0xb74350u);
    ecx = R32(ad);
    /* 6e3a36: push 0x40d00000 */
    t0 = 0x40d00000u; esp -= 4; W32(esp, t0);
    /* 6e3a3b: push 0x12 */
    t0 = 0x12u; esp -= 4; W32(esp, t0);
    /* 6e3a3d: push 5 */
    t0 = 0x5u; esp -= 4; W32(esp, t0);
    /* 6e3a3f: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e3a40: call 0x7c1e30 */
    esp -= 4; W32(esp, 0x6e3a45u); X87_OUT(0); SYNC(); f_007c1e30(); LOAD(); X87_IN(1); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3a45: fmul qword ptr [0x968ea8] */
    ad = (uint32_t)(0x968ea8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e3a4b: call 0x945640 */
    esp -= 4; W32(esp, 0x6e3a50u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e3a50: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3a52: je 0x6e3a64 */
    if (cc_e(F)) goto L_6e3a64;
L_6e3a54:
    /* 6e3a54: mov dl, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3a58: inc dl */
    t3 = f_cf(F); t0 = (edx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e3a5a: add edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e3a5c: mov byte ptr [esp + 0x12], dl */
    ad = (uint32_t)(esp + 0x12u);
    W8(ad, (edx & 0xffu));
    /* 6e3a60: mov dword ptr [esp + 0x1c], edi */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edi);
L_6e3a64:
    /* 6e3a64: test byte ptr [esp + 0x74], 0x80 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R8(ad); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3a69: je 0x6e3aef */
    if (cc_e(F)) goto L_6e3aef;
L_6e3a6f:
    /* 6e3a6f: mov al, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3a73: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3a75: je 0x6e3a8f */
    if (cc_e(F)) goto L_6e3a8f;
L_6e3a77:
    /* 6e3a77: movsx ecx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3a7c: lea eax, [edi + edi*4] */
    eax = (uint32_t)(edi + edi * 4u);
    /* 6e3a7f: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3a82: shl eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3a84: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e3a85: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e3a85u, &eax, &edx, t1);
    /* 6e3a87: mov ebx, eax */
    ebx = eax;
    /* 6e3a89: mov dword ptr [esp + 0x28], ebx */
    ad = (uint32_t)(esp + 0x28u);
    W32(ad, ebx);
    /* 6e3a8d: jmp 0x6e3a93 */
    goto L_6e3a93;
L_6e3a8f:
    /* 6e3a8f: mov ebx, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    ebx = R32(ad);
L_6e3a93:
    /* 6e3a93: mov edx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    edx = R32(ad);
    /* 6e3a97: mov eax, dword ptr [esp + 0x2c] */
    ad = (uint32_t)(esp + 0x2cu);
    eax = R32(ad);
    /* 6e3a9b: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e3a9c: push 2 */
    t0 = 0x2u; esp -= 4; W32(esp, t0);
    /* 6e3a9e: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e3a9f: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e3aa0: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e3aa1: call 0x6e86d0 */
    esp -= 4; W32(esp, 0x6e3aa6u); X87_OUT(0); SYNC(); eax = c_006e86d0(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3aa6: mov cl, byte ptr [esp + 0x26] */
    ad = (uint32_t)(esp + 0x26u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3aaa: add esp, 0x14 */
    t0 = esp; t1 = 0x14u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e3aad: inc cl */
    t3 = f_cf(F); t0 = (ecx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    ecx = (ecx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e3aaf: mov dword ptr [esp + 0x34], eax */
    ad = (uint32_t)(esp + 0x34u);
    W32(ad, eax);
    /* 6e3ab3: mov byte ptr [esp + 0x12], cl */
    ad = (uint32_t)(esp + 0x12u);
    W8(ad, (ecx & 0xffu));
    /* 6e3ab7: movsx ecx, ax */
    ecx = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e3aba: mov al, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3abe: add edi, ecx */
    t0 = edi; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e3ac0: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3ac2: mov dword ptr [esp + 0x1c], edi */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edi);
    /* 6e3ac6: je 0x6e3af3 */
    if (cc_e(F)) goto L_6e3af3;
L_6e3ac8:
    /* 6e3ac8: movsx ecx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3acd: lea eax, [edi + edi*4] */
    eax = (uint32_t)(edi + edi * 4u);
    /* 6e3ad0: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3ad3: shl eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3ad6: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e3ad7: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e3ad7u, &eax, &edx, t1);
    /* 6e3ad9: cmp eax, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    t0 = eax; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3ae0: jge 0x6e3af3 */
    if (!cc_l(F)) goto L_6e3af3;
L_6e3ae2:
    /* 6e3ae2: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e3ae3: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e3ae4: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e3ae5: mov eax, 0xffffd8f0 */
    eax = 0xffffd8f0u;
    /* 6e3aea: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e3aeb: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e3aee: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e3aef:
    /* 6e3aef: mov ebx, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    ebx = R32(ad);
L_6e3af3:
    /* 6e3af3: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e3af7: and eax, 0x100 */
    t0 = eax; t1 = 0x100u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3afc: mov dword ptr [esp + 0x48], eax */
    ad = (uint32_t)(esp + 0x48u);
    W32(ad, eax);
    /* 6e3b00: je 0x6e3c0e */
    if (cc_e(F)) goto L_6e3c0e;
L_6e3b06:
    /* 6e3b06: mov al, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3b0a: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3b0c: je 0x6e3b74 */
    if (cc_e(F)) goto L_6e3b74;
L_6e3b0e:
    /* 6e3b0e: mov ecx, dword ptr [0xae1050] */
    ad = (uint32_t)(0xae1050u);
    ecx = R32(ad);
    /* 6e3b14: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e3b15: call 0x4cf5a0 */
    esp -= 4; W32(esp, 0x6e3b1au); X87_OUT(0); SYNC(); eax = c_004cf5a0(esp, R32(esp), ecx, R32(esp + 4u)); ecx = cpu.ecx; edx = cpu.edx; esp += 8u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3b1a: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3b1c: mov dword ptr [0xae1080], eax */
    ad = (uint32_t)(0xae1080u);
    W32(ad, eax);
    /* 6e3b21: je 0x6e3b3b */
    if (cc_e(F)) goto L_6e3b3b;
L_6e3b23:
    /* 6e3b23: mov eax, dword ptr [eax + 4] */
    ad = (uint32_t)(eax + 0x4u);
    eax = R32(ad);
    /* 6e3b26: mov ecx, dword ptr [0xae23b4] */
    ad = (uint32_t)(0xae23b4u);
    ecx = R32(ad);
    /* 6e3b2c: lea edx, [eax + eax*8] */
    edx = (uint32_t)(eax + eax * 8u);
    /* 6e3b2f: shl edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e3b32: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e3b34: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e3b36: lea eax, [ecx + edx*4] */
    eax = (uint32_t)(ecx + edx * 4u);
    /* 6e3b39: jmp 0x6e3b3d */
    goto L_6e3b3d;
L_6e3b3b:
    /* 6e3b3b: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
L_6e3b3d:
    /* 6e3b3d: mov ecx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    ecx = R32(ad);
    /* 6e3b41: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3b43: lea eax, [edi + edi*4] */
    eax = (uint32_t)(edi + edi * 4u);
    /* 6e3b46: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3b49: jne 0x6e3b64 */
    if (!cc_e(F)) goto L_6e3b64;
L_6e3b4b:
    /* 6e3b4b: movsx ecx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3b50: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e3b51: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e3b51u, &eax, &edx, t1);
    /* 6e3b53: mov edx, dword ptr [ebp + 0x61] */
    ad = (uint32_t)(ebp + 0x61u);
    edx = R32(ad);
    /* 6e3b56: mov ebx, eax */
    ebx = eax;
    /* 6e3b58: mov ax, word ptr [edx + 7] */
    ad = (uint32_t)(edx + 0x7u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3b5c: imul ax, ax, 0x19 */
    q0 = (uint64_t)((int64_t)(int16_t)((eax & 0xffffu)) * (int64_t)(int16_t)(0x19u));
    t2 = (((uint32_t)q0) & 0xffffu);
    SETF(K_RES | SZ2, 0, 0, t2, ((int64_t)q0 != (int64_t)(int16_t)q0) ? 3u : 0u);
    eax = (eax & 0xffff0000u) | ((t2) & 0xffffu);
    /* 6e3b60: add ebx, eax */
    t0 = ebx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e3b62: jmp 0x6e3b70 */
    goto L_6e3b70;
L_6e3b64:
    /* 6e3b64: movsx ecx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3b69: shl eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3b6b: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e3b6c: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e3b6cu, &eax, &edx, t1);
    /* 6e3b6e: mov ebx, eax */
    ebx = eax;
L_6e3b70:
    /* 6e3b70: mov dword ptr [esp + 0x28], ebx */
    ad = (uint32_t)(esp + 0x28u);
    W32(ad, ebx);
L_6e3b74:
    /* 6e3b74: mov edx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    edx = R32(ad);
    /* 6e3b78: mov eax, dword ptr [esp + 0x2c] */
    ad = (uint32_t)(esp + 0x2cu);
    eax = R32(ad);
    /* 6e3b7c: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e3b7d: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e3b7f: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e3b80: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e3b81: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e3b82: call 0x6e86d0 */
    esp -= 4; W32(esp, 0x6e3b87u); X87_OUT(0); SYNC(); eax = c_006e86d0(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u), R32(esp + 20u)); ecx = cpu.ecx; edx = cpu.edx; esp += 4u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3b87: add esp, 0x14 */
    t0 = esp; t1 = 0x14u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e3b8a: cmp word ptr [esp + 0x34], -1 */
    ad = (uint32_t)(esp + 0x34u);
    t0 = R16(ad); t1 = 0xffffu;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3b90: jle 0x6e3b9d */
    if (cc_le(F)) goto L_6e3b9d;
L_6e3b92:
    /* 6e3b92: mov ecx, dword ptr [esp + 0x34] */
    ad = (uint32_t)(esp + 0x34u);
    ecx = R32(ad);
    /* 6e3b96: cmp ax, cx */
    t0 = (eax & 0xffffu); t1 = (ecx & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3b99: jge 0x6e3b9d */
    if (!cc_l(F)) goto L_6e3b9d;
L_6e3b9b:
    /* 6e3b9b: mov eax, ecx */
    eax = ecx;
L_6e3b9d:
    /* 6e3b9d: mov ecx, dword ptr [ebp + 0x61] */
    ad = (uint32_t)(ebp + 0x61u);
    ecx = R32(ad);
    /* 6e3ba0: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3ba2: je 0x6e3bce */
    if (cc_e(F)) goto L_6e3bce;
L_6e3ba4:
    /* 6e3ba4: mov dl, byte ptr [ecx + 0x1b] */
    ad = (uint32_t)(ecx + 0x1bu);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3ba7: cmp dl, 6 */
    t0 = (edx & 0xffu); t1 = 0x6u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3baa: jge 0x6e3bb1 */
    if (!cc_l(F)) goto L_6e3bb1;
L_6e3bac:
    /* 6e3bac: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3baf: jmp 0x6e3bb9 */
    goto L_6e3bb9;
L_6e3bb1:
    /* 6e3bb1: cmp dl, 0xa */
    t0 = (edx & 0xffu); t1 = 0xau;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3bb4: jge 0x6e3bb9 */
    if (!cc_l(F)) goto L_6e3bb9;
L_6e3bb6:
    /* 6e3bb6: sub eax, 5 */
    t0 = eax; t1 = 0x5u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
L_6e3bb9:
    /* 6e3bb9: mov cl, byte ptr [ecx + 0x36] */
    ad = (uint32_t)(ecx + 0x36u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3bbc: cmp cl, 6 */
    t0 = (ecx & 0xffu); t1 = 0x6u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3bbf: jge 0x6e3bc6 */
    if (!cc_l(F)) goto L_6e3bc6;
L_6e3bc1:
    /* 6e3bc1: sub eax, 0xf */
    t0 = eax; t1 = 0xfu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3bc4: jmp 0x6e3bce */
    goto L_6e3bce;
L_6e3bc6:
    /* 6e3bc6: cmp cl, 0xa */
    t0 = (ecx & 0xffu); t1 = 0xau;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3bc9: jge 0x6e3bce */
    if (!cc_l(F)) goto L_6e3bce;
L_6e3bcb:
    /* 6e3bcb: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
L_6e3bce:
    /* 6e3bce: mov bl, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3bd2: movsx ecx, ax */
    ecx = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e3bd5: mov al, byte ptr [esp + 0x13] */
    ad = (uint32_t)(esp + 0x13u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3bd9: inc bl */
    t3 = f_cf(F); t0 = (ebx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    ebx = (ebx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e3bdb: add edi, ecx */
    t0 = edi; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e3bdd: mov byte ptr [esp + 0x12], bl */
    ad = (uint32_t)(esp + 0x12u);
    W8(ad, (ebx & 0xffu));
    /* 6e3be1: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3be3: mov dword ptr [esp + 0x1c], edi */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edi);
    /* 6e3be7: je 0x6e3c0e */
    if (cc_e(F)) goto L_6e3c0e;
L_6e3be9:
    /* 6e3be9: lea eax, [edi + edi*4] */
    eax = (uint32_t)(edi + edi * 4u);
    /* 6e3bec: movsx ecx, bl */
    ecx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e3bef: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3bf2: shl eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e3bf5: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e3bf6: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e3bf6u, &eax, &edx, t1);
    /* 6e3bf8: cmp eax, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    t0 = eax; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3bff: jge 0x6e3c0e */
    if (!cc_l(F)) goto L_6e3c0e;
L_6e3c01:
    /* 6e3c01: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e3c02: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e3c03: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e3c04: mov eax, 0xffffd8f0 */
    eax = 0xffffd8f0u;
    /* 6e3c09: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e3c0a: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e3c0d: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e3c0e:
    /* 6e3c0e: mov ebx, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    ebx = R32(ad);
    /* 6e3c12: test ebx, 0x40000 */
    t0 = ebx; t1 = 0x40000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3c18: je 0x6e3dcf */
    if (cc_e(F)) goto L_6e3dcf;
L_6e3c1e:
    /* 6e3c1e: mov edx, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    edx = R32(ad);
    /* 6e3c24: mov eax, dword ptr [ebp] */
    ad = (uint32_t)(ebp);
    eax = R32(ad);
    /* 6e3c27: cmp eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3c29: jge 0x6e3dcf */
    if (!cc_l(F)) goto L_6e3dcf;
L_6e3c2f:
    /* 6e3c2f: mov ecx, dword ptr [0xb74350] */
    ad = (uint32_t)(0xb74350u);
    ecx = R32(ad);
    /* 6e3c35: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e3c36: call 0x7c1950 */
    esp -= 4; W32(esp, 0x6e3c3bu); X87_OUT(0); SYNC(); f_007c1950(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3c3b: movsx eax, al */
    eax = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e3c3e: mov ecx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    ecx = R32(ad);
    /* 6e3c42: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e3c49: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e3c50: cmp ecx, dword ptr [ebp + 0x39] */
    ad = (uint32_t)(ebp + 0x39u);
    t0 = ecx; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3c53: fmul qword ptr [0x968918] */
    ad = (uint32_t)(0x968918u);
    x0 = x0 * rdf64(M, ad);
    /* 6e3c59: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x0);
    (void)0;
    /* 6e3c60: jne 0x6e3d44 */
    if (!cc_e(F)) goto L_6e3d44;
L_6e3c66:
    /* 6e3c66: mov eax, dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    eax = R32(ad);
    /* 6e3c6d: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3c6f: je 0x6e3d44 */
    if (cc_e(F)) goto L_6e3d44;
L_6e3c75:
    /* 6e3c75: mov ecx, dword ptr [eax + 0x3e] */
    ad = (uint32_t)(eax + 0x3eu);
    ecx = R32(ad);
    /* 6e3c78: mov edx, dword ptr [eax + 0x42] */
    ad = (uint32_t)(eax + 0x42u);
    edx = R32(ad);
    /* 6e3c7b: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3c7f: mov dword ptr [esp + 0x34], ecx */
    ad = (uint32_t)(esp + 0x34u);
    W32(ad, ecx);
    /* 6e3c83: mov dword ptr [esp + 0x38], edx */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, edx);
    /* 6e3c87: mov dx, word ptr [esp + 0x36] */
    ad = (uint32_t)(esp + 0x36u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3c8c: cmp dx, ax */
    t0 = (edx & 0xffffu); t1 = (eax & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3c8f: jb 0x6e3ca8 */
    if (cc_b(F)) goto L_6e3ca8;
L_6e3c91:
    /* 6e3c91: ja 0x6e3d44 */
    if (!cc_be(F)) goto L_6e3d44;
L_6e3c97:
    /* 6e3c97: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3c99: cmp cx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    t0 = (ecx & 0xffffu); t1 = R16(ad);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3c9d: setl al */
    eax = (eax & 0xffffff00u) | (((uint32_t)cc_l(F)) & 0xffu);
    /* 6e3ca0: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3ca2: je 0x6e3d44 */
    if (cc_e(F)) goto L_6e3d44;
L_6e3ca8:
    /* 6e3ca8: lea eax, [esp + 0x58] */
    eax = (uint32_t)(esp + 0x58u);
    /* 6e3cac: push 0x16d */
    t0 = 0x16du; esp -= 4; W32(esp, t0);
    /* 6e3cb1: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e3cb2: mov ecx, 0xae2c90 */
    ecx = 0xae2c90u;
    /* 6e3cb7: call 0x54c8e0 */
    esp -= 4; W32(esp, 0x6e3cbcu); X87_OUT(0); SYNC(); eax = c_0054c8e0(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u)); ecx = cpu.ecx; edx = cpu.edx; esp += 12u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3cbc: mov ecx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ecx = R32(ad);
    /* 6e3cbe: mov edx, dword ptr [eax + 4] */
    ad = (uint32_t)(eax + 0x4u);
    edx = R32(ad);
    /* 6e3cc1: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3cc5: mov dword ptr [esp + 0x34], ecx */
    ad = (uint32_t)(esp + 0x34u);
    W32(ad, ecx);
    /* 6e3cc9: mov dword ptr [esp + 0x38], edx */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, edx);
    /* 6e3ccd: mov dx, word ptr [esp + 0x36] */
    ad = (uint32_t)(esp + 0x36u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3cd2: cmp dx, ax */
    t0 = (edx & 0xffffu); t1 = (eax & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3cd5: jb 0x6e3ce6 */
    if (cc_b(F)) goto L_6e3ce6;
L_6e3cd7:
    /* 6e3cd7: ja 0x6e3d44 */
    if (!cc_be(F)) goto L_6e3d44;
L_6e3cd9:
    /* 6e3cd9: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3cdb: cmp cx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    t0 = (ecx & 0xffffu); t1 = R16(ad);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3cdf: setl al */
    eax = (eax & 0xffffff00u) | (((uint32_t)cc_l(F)) & 0xffu);
    /* 6e3ce2: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3ce4: je 0x6e3d44 */
    if (cc_e(F)) goto L_6e3d44;
L_6e3ce6:
    /* 6e3ce6: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3ce8: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3cec: mov ecx, eax */
    ecx = eax;
    /* 6e3cee: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3cf0: mov ax, word ptr [0xae2c92] */
    ad = (uint32_t)(0xae2c92u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3cf6: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3cf8: movsx ecx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3cfc: lea edx, [eax + eax*8] */
    edx = (uint32_t)(eax + eax * 8u);
    /* 6e3cff: lea eax, [eax + edx*8] */
    eax = (uint32_t)(eax + edx * 8u);
    /* 6e3d02: movsx edx, word ptr [0xae2c90] */
    ad = (uint32_t)(0xae2c90u);
    edx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3d09: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3d0c: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3d0e: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3d10: mov dword ptr [esp + 0x84], eax */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, eax);
    /* 6e3d17: fild dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e3d1e: fld st(0) */
    d0 = x0; x1 = (d0);
    /* 6e3d20: fsubr qword ptr [0x969070] */
    ad = (uint32_t)(0x969070u);
    x1 = rdf64(M, ad) - x1;
    /* 6e3d26: fmul qword ptr [0x968eb0] */
    ad = (uint32_t)(0x968eb0u);
    x1 = x1 * rdf64(M, ad);
    /* 6e3d2c: fxch st(1) */
    d0 = x1; x1 = x0; x0 = d0;
    /* 6e3d2e: fmul dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x1 = x1 * rdf32(M, ad);
    /* 6e3d35: faddp st(1) */
    x0 = x0 + x1;
    (void)0;
    /* 6e3d37: fmul qword ptr [0x968e10] */
    ad = (uint32_t)(0x968e10u);
    x0 = x0 * rdf64(M, ad);
    /* 6e3d3d: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x0);
    (void)0;
L_6e3d44:
    /* 6e3d44: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e3d4b: fcomp qword ptr [0x968998] */
    ad = (uint32_t)(0x968998u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e3d51: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e3d58: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e3d5a: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3d5d: jne 0x6e3d8c */
    if (!cc_e(F)) goto L_6e3d8c;
L_6e3d5f:
    /* 6e3d5f: movsx eax, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3d64: fmul qword ptr [0x96d638] */
    ad = (uint32_t)(0x96d638u);
    x0 = x0 * rdf64(M, ad);
    /* 6e3d6a: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e3d71: fsub qword ptr [0x96d630] */
    ad = (uint32_t)(0x96d630u);
    x0 = x0 - rdf64(M, ad);
    /* 6e3d77: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e3d7e: fmulp st(1) */
    x0 = x0 * x1;
    (void)0;
    /* 6e3d80: call 0x945640 */
    esp -= 4; W32(esp, 0x6e3d85u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e3d85: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e3d88: add edi, ecx */
    t0 = edi; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e3d8a: jmp 0x6e3dcb */
    goto L_6e3dcb;
L_6e3d8c:
    /* 6e3d8c: fcomp qword ptr [0x9689a0] */
    ad = (uint32_t)(0x9689a0u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e3d92: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 0u) & 7u) << 11));
    /* 6e3d94: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3d97: jne 0x6e3dcf */
    if (!cc_e(F)) goto L_6e3dcf;
L_6e3d99:
    /* 6e3d99: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e3da0: movsx edx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3da5: fmul qword ptr [0x96d628] */
    ad = (uint32_t)(0x96d628u);
    x0 = x0 * rdf64(M, ad);
    /* 6e3dab: mov dword ptr [esp + 0x98], edx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edx);
    /* 6e3db2: fsub qword ptr [0x96d620] */
    ad = (uint32_t)(0x96d620u);
    x0 = x0 - rdf64(M, ad);
    /* 6e3db8: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e3dbf: fmulp st(1) */
    x0 = x0 * x1;
    (void)0;
    /* 6e3dc1: call 0x945640 */
    esp -= 4; W32(esp, 0x6e3dc6u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e3dc6: movsx eax, al */
    eax = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e3dc9: add edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
L_6e3dcb:
    /* 6e3dcb: mov dword ptr [esp + 0x1c], edi */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, edi);
L_6e3dcf:
    /* 6e3dcf: test bl, 2 */
    t0 = (ebx & 0xffu); t1 = 0x2u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3dd2: je 0x6e42a1 */
    if (cc_e(F)) goto L_6e42a1;
L_6e3dd8:
    /* 6e3dd8: mov ecx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ecx = R32(ad);
    /* 6e3ddc: mov edx, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    edx = R32(ad);
    /* 6e3de2: cmp dword ptr [ecx], edx */
    ad = (uint32_t)(ecx);
    t0 = R32(ad); t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3de4: jge 0x6e42a1 */
    if (!cc_l(F)) goto L_6e42a1;
L_6e3dea:
    /* 6e3dea: mov al, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3dee: mov dword ptr [esp + 0x98], 0x40d9999a */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, 0x40d9999au);
    /* 6e3df9: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3dfb: je 0x6e3e3e */
    if (cc_e(F)) goto L_6e3e3e;
L_6e3dfd:
    /* 6e3dfd: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e3e00: mov eax, dword ptr [esp + 0x1c] */
    ad = (uint32_t)(esp + 0x1cu);
    eax = R32(ad);
    /* 6e3e04: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e3e05: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e3e05u, &eax, &edx, t1);
    /* 6e3e07: cmp eax, 0x96 */
    t0 = eax; t1 = 0x96u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3e0c: jle 0x6e3e3e */
    if (cc_le(F)) goto L_6e3e3e;
L_6e3e0e:
    /* 6e3e0e: add eax, 0xffffff6a */
    t0 = eax; t1 = 0xffffff6au;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3e13: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e3e1a: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e3e21: fmul dword ptr [0x96d61c] */
    ad = (uint32_t)(0x96d61cu);
    x0 = x0 * rdf32(M, ad);
    /* 6e3e27: fadd dword ptr [0x96d618] */
    ad = (uint32_t)(0x96d618u);
    x0 = x0 + rdf32(M, ad);
    /* 6e3e2d: fld st(0) */
    d0 = x0; x1 = (d0);
    /* 6e3e2f: fcomp qword ptr [0x96d610] */
    ad = (uint32_t)(0x96d610u);
    fcmp(&fsw, x1, rdf64(M, ad));
    (void)0;
    /* 6e3e35: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e3e37: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3e3a: jne 0x6e3e82 */
    if (!cc_e(F)) goto L_6e3e82;
L_6e3e3c:
    /* 6e3e3c: jmp 0x6e3e7a */
    goto L_6e3e7a;
L_6e3e3e:
    /* 6e3e3e: mov eax, dword ptr [esp + 0x28] */
    ad = (uint32_t)(esp + 0x28u);
    eax = R32(ad);
    /* 6e3e42: cmp ax, 0x96 */
    t0 = (eax & 0xffffu); t1 = 0x96u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3e46: jle 0x6e3e89 */
    if (cc_le(F)) goto L_6e3e89;
L_6e3e48:
    /* 6e3e48: movsx edx, ax */
    edx = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e3e4b: sub edx, 0x96 */
    t0 = edx; t1 = 0x96u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e3e51: mov dword ptr [esp + 0x98], edx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edx);
    /* 6e3e58: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e3e5f: fmul dword ptr [0x96d61c] */
    ad = (uint32_t)(0x96d61cu);
    x0 = x0 * rdf32(M, ad);
    /* 6e3e65: fadd dword ptr [0x96d618] */
    ad = (uint32_t)(0x96d618u);
    x0 = x0 + rdf32(M, ad);
    /* 6e3e6b: fld st(0) */
    d0 = x0; x1 = (d0);
    /* 6e3e6d: fcomp qword ptr [0x96d610] */
    ad = (uint32_t)(0x96d610u);
    fcmp(&fsw, x1, rdf64(M, ad));
    (void)0;
    /* 6e3e73: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e3e75: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3e78: jne 0x6e3e82 */
    if (!cc_e(F)) goto L_6e3e82;
L_6e3e7a:
    /* 6e3e7a: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e3e7c: fld qword ptr [0x96d610] */
    ad = (uint32_t)(0x96d610u);
    x0 = (rdf64(M, ad));
L_6e3e82:
    /* 6e3e82: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x0);
    (void)0;
L_6e3e89:
    /* 6e3e89: mov eax, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    eax = R32(ad);
    /* 6e3e90: mov ecx, dword ptr [0xb74350] */
    ad = (uint32_t)(0xb74350u);
    ecx = R32(ad);
    /* 6e3e96: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e3e97: push 0x12 */
    t0 = 0x12u; esp -= 4; W32(esp, t0);
    /* 6e3e99: push 6 */
    t0 = 0x6u; esp -= 4; W32(esp, t0);
    /* 6e3e9b: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e3e9c: call 0x7c1e30 */
    esp -= 4; W32(esp, 0x6e3ea1u); X87_OUT(0); SYNC(); f_007c1e30(); LOAD(); X87_IN(1); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3ea1: mov al, byte ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e3ea5: mov edi, dword ptr [0xb74350] */
    ad = (uint32_t)(0xb74350u);
    edi = R32(ad);
    /* 6e3eab: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x0);
    (void)0;
    /* 6e3eb2: cmp al, 0x21 */
    t0 = (eax & 0xffu); t1 = 0x21u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e3eb4: jle 0x6e3f17 */
    if (cc_le(F)) goto L_6e3f17;
L_6e3eb6:
    /* 6e3eb6: fld qword ptr [edi + 0x18] */
    ad = (uint32_t)(edi + 0x18u);
    x0 = (rdf64(M, ad));
    /* 6e3eb9: fcomp qword ptr [0x9689a0] */
    ad = (uint32_t)(0x9689a0u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e3ebf: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 0u) & 7u) << 11));
    /* 6e3ec1: test ah, 0x40 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3ec4: jne 0x6e3ece */
    if (!cc_e(F)) goto L_6e3ece;
L_6e3ec6:
    /* 6e3ec6: fld qword ptr [edi + 0x10] */
    ad = (uint32_t)(edi + 0x10u);
    x0 = (rdf64(M, ad));
    /* 6e3ec9: fdiv qword ptr [edi + 0x18] */
    ad = (uint32_t)(edi + 0x18u);
    x0 = x0 / rdf64(M, ad);
    /* 6e3ecc: jmp 0x6e3ed4 */
    goto L_6e3ed4;
L_6e3ece:
    /* 6e3ece: fld qword ptr [0x968998] */
    ad = (uint32_t)(0x968998u);
    x0 = (rdf64(M, ad));
L_6e3ed4:
    /* 6e3ed4: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x1 = (rdf32(M, ad));
    /* 6e3edb: fxch st(1) */
    d0 = x1; x1 = x0; x0 = d0;
    /* 6e3edd: fadd qword ptr [0x968fd0] */
    ad = (uint32_t)(0x968fd0u);
    x1 = x1 + rdf64(M, ad);
    /* 6e3ee3: fcompp */
    fcmp(&fsw, x1, x0); (void)0; (void)0;
    /* 6e3ee5: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 0u) & 7u) << 11));
    /* 6e3ee7: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3eea: je 0x6e3f17 */
    if (cc_e(F)) goto L_6e3f17;
L_6e3eec:
    /* 6e3eec: fld qword ptr [edi + 0x18] */
    ad = (uint32_t)(edi + 0x18u);
    x0 = (rdf64(M, ad));
    /* 6e3eef: fcomp qword ptr [0x9689a0] */
    ad = (uint32_t)(0x9689a0u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e3ef5: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 0u) & 7u) << 11));
    /* 6e3ef7: test ah, 0x40 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e3efa: jne 0x6e3f04 */
    if (!cc_e(F)) goto L_6e3f04;
L_6e3efc:
    /* 6e3efc: fld qword ptr [edi + 0x10] */
    ad = (uint32_t)(edi + 0x10u);
    x0 = (rdf64(M, ad));
    /* 6e3eff: fdiv qword ptr [edi + 0x18] */
    ad = (uint32_t)(edi + 0x18u);
    x0 = x0 / rdf64(M, ad);
    /* 6e3f02: jmp 0x6e3f0a */
    goto L_6e3f0a;
L_6e3f04:
    /* 6e3f04: fld qword ptr [0x968998] */
    ad = (uint32_t)(0x968998u);
    x0 = (rdf64(M, ad));
L_6e3f0a:
    /* 6e3f0a: fadd qword ptr [0x968fd0] */
    ad = (uint32_t)(0x968fd0u);
    x0 = x0 + rdf64(M, ad);
    /* 6e3f10: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x0);
    (void)0;
L_6e3f17:
    /* 6e3f17: mov ebp, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebp = R32(ad);
    /* 6e3f1b: mov ebx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    ebx = R32(ad);
    /* 6e3f1f: cmp ebx, dword ptr [ebp + 0x39] */
    ad = (uint32_t)(ebp + 0x39u);
    t0 = ebx; t1 = R32(ad);
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e3f22: jne 0x6e40b7 */
    if (!cc_e(F)) goto L_6e40b7;
L_6e3f28:
    /* 6e3f28: mov eax, dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    eax = R32(ad);
    /* 6e3f2f: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3f31: je 0x6e40b7 */
    if (cc_e(F)) goto L_6e40b7;
L_6e3f37:
    /* 6e3f37: mov ecx, dword ptr [eax + 0x3e] */
    ad = (uint32_t)(eax + 0x3eu);
    ecx = R32(ad);
    /* 6e3f3a: mov edx, dword ptr [eax + 0x42] */
    ad = (uint32_t)(eax + 0x42u);
    edx = R32(ad);
    /* 6e3f3d: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3f41: mov dword ptr [esp + 0x34], ecx */
    ad = (uint32_t)(esp + 0x34u);
    W32(ad, ecx);
    /* 6e3f45: mov dword ptr [esp + 0x38], edx */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, edx);
    /* 6e3f49: mov dx, word ptr [esp + 0x36] */
    ad = (uint32_t)(esp + 0x36u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3f4e: cmp dx, ax */
    t0 = (edx & 0xffffu); t1 = (eax & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3f51: jb 0x6e3f6a */
    if (cc_b(F)) goto L_6e3f6a;
L_6e3f53:
    /* 6e3f53: ja 0x6e40b7 */
    if (!cc_be(F)) goto L_6e40b7;
L_6e3f59:
    /* 6e3f59: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3f5b: cmp cx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    t0 = (ecx & 0xffffu); t1 = R16(ad);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3f5f: setl al */
    eax = (eax & 0xffffff00u) | (((uint32_t)cc_l(F)) & 0xffu);
    /* 6e3f62: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3f64: je 0x6e40b7 */
    if (cc_e(F)) goto L_6e40b7;
L_6e3f6a:
    /* 6e3f6a: lea eax, [esp + 0x58] */
    eax = (uint32_t)(esp + 0x58u);
    /* 6e3f6e: push 0x16d */
    t0 = 0x16du; esp -= 4; W32(esp, t0);
    /* 6e3f73: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e3f74: mov ecx, 0xae2c90 */
    ecx = 0xae2c90u;
    /* 6e3f79: call 0x54c8e0 */
    esp -= 4; W32(esp, 0x6e3f7eu); X87_OUT(0); SYNC(); eax = c_0054c8e0(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u)); ecx = cpu.ecx; edx = cpu.edx; esp += 12u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e3f7e: mov ecx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ecx = R32(ad);
    /* 6e3f80: mov edx, dword ptr [eax + 4] */
    ad = (uint32_t)(eax + 0x4u);
    edx = R32(ad);
    /* 6e3f83: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3f87: mov dword ptr [esp + 0x34], ecx */
    ad = (uint32_t)(esp + 0x34u);
    W32(ad, ecx);
    /* 6e3f8b: mov dword ptr [esp + 0x38], edx */
    ad = (uint32_t)(esp + 0x38u);
    W32(ad, edx);
    /* 6e3f8f: mov dx, word ptr [esp + 0x36] */
    ad = (uint32_t)(esp + 0x36u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3f94: cmp dx, ax */
    t0 = (edx & 0xffffu); t1 = (eax & 0xffffu);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3f97: jb 0x6e3fb0 */
    if (cc_b(F)) goto L_6e3fb0;
L_6e3f99:
    /* 6e3f99: ja 0x6e40b1 */
    if (!cc_be(F)) goto L_6e40b1;
L_6e3f9f:
    /* 6e3f9f: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3fa1: cmp cx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    t0 = (ecx & 0xffffu); t1 = R16(ad);
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e3fa5: setl al */
    eax = (eax & 0xffffff00u) | (((uint32_t)cc_l(F)) & 0xffu);
    /* 6e3fa8: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e3faa: je 0x6e40b1 */
    if (cc_e(F)) goto L_6e40b1;
L_6e3fb0:
    /* 6e3fb0: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3fb2: mov ax, word ptr [ebp + 0x40] */
    ad = (uint32_t)(ebp + 0x40u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3fb6: mov ecx, eax */
    ecx = eax;
    /* 6e3fb8: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e3fba: mov ax, word ptr [0xae2c92] */
    ad = (uint32_t)(0xae2c92u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e3fc0: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3fc2: movsx ecx, word ptr [ebp + 0x3e] */
    ad = (uint32_t)(ebp + 0x3eu);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3fc6: lea edx, [eax + eax*8] */
    edx = (uint32_t)(eax + eax * 8u);
    /* 6e3fc9: lea eax, [eax + edx*8] */
    eax = (uint32_t)(eax + edx * 8u);
    /* 6e3fcc: movsx edx, word ptr [0xae2c90] */
    ad = (uint32_t)(0xae2c90u);
    edx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e3fd3: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e3fd6: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3fd8: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e3fda: mov dword ptr [esp + 0x84], eax */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, eax);
    /* 6e3fe1: mov eax, dword ptr [ebp + 0x61] */
    ad = (uint32_t)(ebp + 0x61u);
    eax = R32(ad);
    /* 6e3fe4: fild dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e3feb: movsx ecx, byte ptr [eax + 0xf] */
    ad = (uint32_t)(eax + 0xfu);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e3fef: fld st(0) */
    d0 = x0; x1 = (d0);
    /* 6e3ff1: fsubr qword ptr [0x969070] */
    ad = (uint32_t)(0x969070u);
    x1 = rdf64(M, ad) - x1;
    /* 6e3ff7: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e3ffc: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e3ffe: fmul qword ptr [0x968eb0] */
    ad = (uint32_t)(0x968eb0u);
    x1 = x1 * rdf64(M, ad);
    /* 6e4004: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x2 = (rdf32(M, ad));
    /* 6e400b: fmul st(2) */
    x2 = x2 * x0;
    /* 6e400d: movsx eax, byte ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4012: faddp st(1) */
    x1 = x1 + x2;
    (void)0;
    /* 6e4014: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e4017: mov ecx, edx */
    ecx = edx;
    /* 6e4019: shr ecx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ecx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e401c: fmul qword ptr [0x968e10] */
    ad = (uint32_t)(0x968e10u);
    x1 = x1 * rdf64(M, ad);
    /* 6e4022: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x1);
    (void)0;
    /* 6e4029: lea edx, [edx + ecx + 0x22] */
    edx = (uint32_t)(edx + ecx + 0x22u);
    /* 6e402d: cmp eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e402f: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4031: jle 0x6e40b1 */
    if (cc_le(F)) goto L_6e40b1;
L_6e4033:
    /* 6e4033: mov edi, dword ptr [0xb74350] */
    ad = (uint32_t)(0xb74350u);
    edi = R32(ad);
    /* 6e4039: fld qword ptr [edi + 0x18] */
    ad = (uint32_t)(edi + 0x18u);
    x0 = (rdf64(M, ad));
    /* 6e403c: fcomp qword ptr [0x9689a0] */
    ad = (uint32_t)(0x9689a0u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e4042: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 0u) & 7u) << 11));
    /* 6e4044: test ah, 0x40 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4047: jne 0x6e4051 */
    if (!cc_e(F)) goto L_6e4051;
L_6e4049:
    /* 6e4049: fld qword ptr [edi + 0x10] */
    ad = (uint32_t)(edi + 0x10u);
    x0 = (rdf64(M, ad));
    /* 6e404c: fdiv qword ptr [edi + 0x18] */
    ad = (uint32_t)(edi + 0x18u);
    x0 = x0 / rdf64(M, ad);
    /* 6e404f: jmp 0x6e4057 */
    goto L_6e4057;
L_6e4051:
    /* 6e4051: fld qword ptr [0x968998] */
    ad = (uint32_t)(0x968998u);
    x0 = (rdf64(M, ad));
L_6e4057:
    /* 6e4057: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x1 = (rdf32(M, ad));
    /* 6e405e: fcomp st(1) */
    fcmp(&fsw, x1, x0);
    (void)0;
    /* 6e4060: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e4062: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4065: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4067: jne 0x6e40b7 */
    if (!cc_e(F)) goto L_6e40b7;
L_6e4069:
    /* 6e4069: fld qword ptr [edi + 0x18] */
    ad = (uint32_t)(edi + 0x18u);
    x0 = (rdf64(M, ad));
    /* 6e406c: fcomp qword ptr [0x9689a0] */
    ad = (uint32_t)(0x9689a0u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e4072: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 0u) & 7u) << 11));
    /* 6e4074: test ah, 0x40 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4077: jne 0x6e4095 */
    if (!cc_e(F)) goto L_6e4095;
L_6e4079:
    /* 6e4079: fld qword ptr [edi + 0x10] */
    ad = (uint32_t)(edi + 0x10u);
    x0 = (rdf64(M, ad));
    /* 6e407c: fdiv qword ptr [edi + 0x18] */
    ad = (uint32_t)(edi + 0x18u);
    x0 = x0 / rdf64(M, ad);
    /* 6e407f: fadd dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = x0 + rdf32(M, ad);
    /* 6e4086: fmul dword ptr [0x968f18] */
    ad = (uint32_t)(0x968f18u);
    x0 = x0 * rdf32(M, ad);
    /* 6e408c: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x0);
    (void)0;
    /* 6e4093: jmp 0x6e40b7 */
    goto L_6e40b7;
L_6e4095:
    /* 6e4095: fld qword ptr [0x968998] */
    ad = (uint32_t)(0x968998u);
    x0 = (rdf64(M, ad));
    /* 6e409b: fadd dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = x0 + rdf32(M, ad);
    /* 6e40a2: fmul dword ptr [0x968f18] */
    ad = (uint32_t)(0x968f18u);
    x0 = x0 * rdf32(M, ad);
    /* 6e40a8: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x0);
    (void)0;
    /* 6e40af: jmp 0x6e40b7 */
    goto L_6e40b7;
L_6e40b1:
    /* 6e40b1: mov edi, dword ptr [0xb74350] */
    ad = (uint32_t)(0xb74350u);
    edi = R32(ad);
L_6e40b7:
    /* 6e40b7: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e40be: fcomp qword ptr [0x968f10] */
    ad = (uint32_t)(0x968f10u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e40c4: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 0u) & 7u) << 11));
    /* 6e40c6: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e40c9: jne 0x6e4102 */
    if (!cc_e(F)) goto L_6e4102;
L_6e40cb:
    /* 6e40cb: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e40d2: movsx ecx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e40d7: fmul dword ptr [0x96af88] */
    ad = (uint32_t)(0x96af88u);
    x0 = x0 * rdf32(M, ad);
    /* 6e40dd: mov dword ptr [esp + 0x84], ecx */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, ecx);
    /* 6e40e4: fsub dword ptr [0x96d608] */
    ad = (uint32_t)(0x96d608u);
    x0 = x0 - rdf32(M, ad);
    /* 6e40ea: fimul dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e40f1: call 0x945640 */
    esp -= 4; W32(esp, 0x6e40f6u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e40f6: movsx edx, al */
    edx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e40f9: add dword ptr [esp + 0x1c], edx */
    ad = (uint32_t)(esp + 0x1cu);
    t0 = R32(ad); t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
    /* 6e40fd: jmp 0x6e4191 */
    goto L_6e4191;
L_6e4102:
    /* 6e4102: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e4109: fcomp qword ptr [0x968998] */
    ad = (uint32_t)(0x968998u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e410f: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e4116: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e4118: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e411b: jne 0x6e414c */
    if (!cc_e(F)) goto L_6e414c;
L_6e411d:
    /* 6e411d: movsx eax, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4122: fmul qword ptr [0x96afc8] */
    ad = (uint32_t)(0x96afc8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4128: mov dword ptr [esp + 0x84], eax */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, eax);
    /* 6e412f: fsub qword ptr [0x96d510] */
    ad = (uint32_t)(0x96d510u);
    x0 = x0 - rdf64(M, ad);
    /* 6e4135: fild dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e413c: fmulp st(1) */
    x0 = x0 * x1;
    (void)0;
    /* 6e413e: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4143u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4143: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e4146: add dword ptr [esp + 0x1c], ecx */
    ad = (uint32_t)(esp + 0x1cu);
    t0 = R32(ad); t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
    /* 6e414a: jmp 0x6e4191 */
    goto L_6e4191;
L_6e414c:
    /* 6e414c: fcomp qword ptr [0x9689a0] */
    ad = (uint32_t)(0x9689a0u);
    fcmp(&fsw, x0, rdf64(M, ad));
    (void)0;
    /* 6e4152: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 0u) & 7u) << 11));
    /* 6e4154: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4157: jne 0x6e4191 */
    if (!cc_e(F)) goto L_6e4191;
L_6e4159:
    /* 6e4159: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e4160: movsx edx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4165: fmul dword ptr [0x96af88] */
    ad = (uint32_t)(0x96af88u);
    x0 = x0 * rdf32(M, ad);
    /* 6e416b: mov dword ptr [esp + 0x84], edx */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, edx);
    /* 6e4172: fsub dword ptr [0x96d608] */
    ad = (uint32_t)(0x96d608u);
    x0 = x0 - rdf32(M, ad);
    /* 6e4178: fimul dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e417f: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4184u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4184: mov ecx, dword ptr [esp + 0x1c] */
    ad = (uint32_t)(esp + 0x1cu);
    ecx = R32(ad);
    /* 6e4188: movsx eax, al */
    eax = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e418b: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e418d: mov dword ptr [esp + 0x1c], ecx */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, ecx);
L_6e4191:
    /* 6e4191: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e4193: je 0x6e42a1 */
    if (cc_e(F)) goto L_6e42a1;
L_6e4199:
    /* 6e4199: mov eax, dword ptr [ebp + 0x39] */
    ad = (uint32_t)(ebp + 0x39u);
    eax = R32(ad);
    /* 6e419c: cmp ebx, eax */
    t0 = ebx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e419e: je 0x6e41b6 */
    if (cc_e(F)) goto L_6e41b6;
L_6e41a0:
    /* 6e41a0: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e41a2: je 0x6e42a1 */
    if (cc_e(F)) goto L_6e42a1;
L_6e41a8:
    /* 6e41a8: mov ecx, dword ptr [ebx + 0x53] */
    ad = (uint32_t)(ebx + 0x53u);
    ecx = R32(ad);
    /* 6e41ab: mov edx, dword ptr [eax + 0x53] */
    ad = (uint32_t)(eax + 0x53u);
    edx = R32(ad);
    /* 6e41ae: cmp ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e41b0: jne 0x6e42a1 */
    if (!cc_e(F)) goto L_6e42a1;
L_6e41b6:
    /* 6e41b6: fld dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = (rdf32(M, ad));
    /* 6e41bd: fmul qword ptr [0x9689d8] */
    ad = (uint32_t)(0x9689d8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e41c3: fstp dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    wrf32(M, ad, x0);
    (void)0;
    /* 6e41ca: mov edx, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    edx = R32(ad);
    /* 6e41d1: mov ecx, edi */
    ecx = edi;
    /* 6e41d3: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e41d4: push 0x12 */
    t0 = 0x12u; esp -= 4; W32(esp, t0);
    /* 6e41d6: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e41d8: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e41d9: call 0x7c1e30 */
    esp -= 4; W32(esp, 0x6e41deu); X87_OUT(0); SYNC(); f_007c1e30(); LOAD(); X87_IN(1); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e41de: fcom qword ptr [0x968998] */
    ad = (uint32_t)(0x968998u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e41e4: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e41e6: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e41e9: jne 0x6e421a */
    if (!cc_e(F)) goto L_6e421a;
L_6e41eb:
    /* 6e41eb: movsx eax, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e41f0: fmul qword ptr [0x96d628] */
    ad = (uint32_t)(0x96d628u);
    x0 = x0 * rdf64(M, ad);
    /* 6e41f6: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e41fd: fsub qword ptr [0x96d600] */
    ad = (uint32_t)(0x96d600u);
    x0 = x0 - rdf64(M, ad);
    /* 6e4203: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e420a: fmulp st(1) */
    x0 = x0 * x1;
    (void)0;
    /* 6e420c: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4211u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4211: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e4214: add dword ptr [esp + 0x1c], ecx */
    ad = (uint32_t)(esp + 0x1cu);
    t0 = R32(ad); t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
    /* 6e4218: jmp 0x6e4264 */
    goto L_6e4264;
L_6e421a:
    /* 6e421a: fcom dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    fcmp(&fsw, x0, rdf32(M, ad));
    /* 6e4221: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e4223: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4226: je 0x6e4262 */
    if (cc_e(F)) goto L_6e4262;
L_6e4228:
    /* 6e4228: fmul dword ptr [0x96d5f8] */
    ad = (uint32_t)(0x96d5f8u);
    x0 = x0 * rdf32(M, ad);
    /* 6e422e: movsx edx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4233: fdiv dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = x0 / rdf32(M, ad);
    /* 6e423a: mov dword ptr [esp + 0x98], edx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edx);
    /* 6e4241: fsub dword ptr [0x96d5f8] */
    ad = (uint32_t)(0x96d5f8u);
    x0 = x0 - rdf32(M, ad);
    /* 6e4247: fimul dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e424e: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4253u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4253: mov ecx, dword ptr [esp + 0x1c] */
    ad = (uint32_t)(esp + 0x1cu);
    ecx = R32(ad);
    /* 6e4257: movsx eax, al */
    eax = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e425a: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e425c: mov dword ptr [esp + 0x1c], ecx */
    ad = (uint32_t)(esp + 0x1cu);
    W32(ad, ecx);
    /* 6e4260: jmp 0x6e4264 */
    goto L_6e4264;
L_6e4262:
    /* 6e4262: fstp st(0) */
    x0 = x0; (void)0;
L_6e4264:
    /* 6e4264: mov ecx, dword ptr [0xb74350] */
    ad = (uint32_t)(0xb74350u);
    ecx = R32(ad);
    /* 6e426a: push 0x3faccccd */
    t0 = 0x3faccccdu; esp -= 4; W32(esp, t0);
    /* 6e426f: push 0x14 */
    t0 = 0x14u; esp -= 4; W32(esp, t0);
    /* 6e4271: push 6 */
    t0 = 0x6u; esp -= 4; W32(esp, t0);
    /* 6e4273: push esi */
    t0 = esi; esp -= 4; W32(esp, t0);
    /* 6e4274: call 0x7c1e30 */
    esp -= 4; W32(esp, 0x6e4279u); X87_OUT(0); SYNC(); f_007c1e30(); LOAD(); X87_IN(1); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e4279: movsx ecx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e427e: fmul qword ptr [0x968e30] */
    ad = (uint32_t)(0x968e30u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4284: mov dword ptr [esp + 0x98], ecx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, ecx);
    /* 6e428b: fsub qword ptr [0x96d5f0] */
    ad = (uint32_t)(0x96d5f0u);
    x0 = x0 - rdf64(M, ad);
    /* 6e4291: fimul dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e4298: call 0x945640 */
    esp -= 4; W32(esp, 0x6e429du); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e429d: add dword ptr [esp + 0x1c], eax */
    ad = (uint32_t)(esp + 0x1cu);
    t0 = R32(ad); t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e42a1:
    /* 6e42a1: mov al, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e42a5: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e42a7: je 0x6e42e9 */
    if (cc_e(F)) goto L_6e42e9;
L_6e42a9:
    /* 6e42a9: movsx ecx, al */
    ecx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e42ac: mov eax, dword ptr [esp + 0x1c] */
    ad = (uint32_t)(esp + 0x1cu);
    eax = R32(ad);
    /* 6e42b0: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e42b1: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e42b1u, &eax, &edx, t1);
    /* 6e42b3: cmp eax, 0x96 */
    t0 = eax; t1 = 0x96u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e42b8: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e42bc: jle 0x6e42e9 */
    if (cc_le(F)) goto L_6e42e9;
L_6e42be:
    /* 6e42be: mov edx, eax */
    edx = eax;
    /* 6e42c0: add edx, 0xffffff6a */
    t0 = edx; t1 = 0xffffff6au;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e42c6: mov dword ptr [esp + 0x98], edx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edx);
    /* 6e42cd: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e42d4: fmul qword ptr [0x968940] */
    ad = (uint32_t)(0x968940u);
    x0 = x0 * rdf64(M, ad);
    /* 6e42da: fadd qword ptr [0x968f50] */
    ad = (uint32_t)(0x968f50u);
    x0 = x0 + rdf64(M, ad);
    /* 6e42e0: call 0x945640 */
    esp -= 4; W32(esp, 0x6e42e5u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e42e5: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e42e9:
    /* 6e42e9: test byte ptr [esp + 0x74], 8 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R8(ad); t1 = 0x8u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e42ee: je 0x6e4321 */
    if (cc_e(F)) goto L_6e4321;
L_6e42f0:
    /* 6e42f0: mov ecx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ecx = R32(ad);
    /* 6e42f4: mov eax, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    eax = R32(ad);
    /* 6e42f9: cmp dword ptr [ecx], eax */
    ad = (uint32_t)(ecx);
    t0 = R32(ad); t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e42fb: jge 0x6e4321 */
    if (!cc_l(F)) goto L_6e4321;
L_6e42fd:
    /* 6e42fd: movsx edx, byte ptr [esi + 0x45] */
    ad = (uint32_t)(esi + 0x45u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4301: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4304: mov dword ptr [esp + 0x98], edx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edx);
    /* 6e430b: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4312: fmul qword ptr [0x9689b0] */
    ad = (uint32_t)(0x9689b0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4318: call 0x945640 */
    esp -= 4; W32(esp, 0x6e431du); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e431d: add dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e4321:
    /* 6e4321: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e4325: mov ebp, dword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    ebp = R32(ad);
    /* 6e432c: test ah, 0x80 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e432f: je 0x6e4860 */
    if (cc_e(F)) goto L_6e4860;
L_6e4335:
    /* 6e4335: mov eax, ebp */
    eax = ebp;
    /* 6e4337: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e4339: and eax, 4 */
    t0 = eax; t1 = 0x4u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e433c: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e433e: jne 0x6e447e */
    if (!cc_e(F)) goto L_6e447e;
L_6e4344:
    /* 6e4344: mov bl, byte ptr [esp + 0x94] */
    ad = (uint32_t)(esp + 0x94u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e434b: mov ecx, ebp */
    ecx = ebp;
    /* 6e434d: and ecx, 1 */
    t0 = ecx; t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e4350: xor edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edi = t2;
    /* 6e4352: mov eax, ecx */
    eax = ecx;
    /* 6e4354: or eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4356: je 0x6e4361 */
    if (cc_e(F)) goto L_6e4361;
L_6e4358:
    /* 6e4358: test bl, 2 */
    t0 = (ebx & 0xffu); t1 = 0x2u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e435b: jne 0x6e447e */
    if (!cc_e(F)) goto L_6e447e;
L_6e4361:
    /* 6e4361: mov eax, ebp */
    eax = ebp;
    /* 6e4363: xor edx, edx */
    t0 = edx; t1 = edx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e4365: and eax, 8 */
    t0 = eax; t1 = 0x8u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4368: or eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e436a: jne 0x6e440e */
    if (!cc_e(F)) goto L_6e440e;
L_6e4370:
    /* 6e4370: mov edx, ecx */
    edx = ecx;
    /* 6e4372: or edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e4374: je 0x6e437f */
    if (cc_e(F)) goto L_6e437f;
L_6e4376:
    /* 6e4376: test bl, 4 */
    t0 = (ebx & 0xffu); t1 = 0x4u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4379: jne 0x6e440e */
    if (!cc_e(F)) goto L_6e440e;
L_6e437f:
    /* 6e437f: mov eax, ebp */
    eax = ebp;
    /* 6e4381: xor edx, edx */
    t0 = edx; t1 = edx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e4383: and eax, 0x10 */
    t0 = eax; t1 = 0x10u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4386: or eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4388: jne 0x6e439b */
    if (!cc_e(F)) goto L_6e439b;
L_6e438a:
    /* 6e438a: or ecx, edi */
    t0 = ecx; t1 = edi;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e438c: je 0x6e44c3 */
    if (cc_e(F)) goto L_6e44c3;
L_6e4392:
    /* 6e4392: test bl, 8 */
    t0 = (ebx & 0xffu); t1 = 0x8u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4395: je 0x6e44c3 */
    if (cc_e(F)) goto L_6e44c3;
L_6e439b:
    /* 6e439b: movsx eax, byte ptr [esi + 0x3c] */
    ad = (uint32_t)(esi + 0x3cu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e439f: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e43a2: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e43a9: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e43b0: fmul qword ptr [0x96d5e8] */
    ad = (uint32_t)(0x96d5e8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e43b6: call 0x945640 */
    esp -= 4; W32(esp, 0x6e43bbu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e43bb: movsx ecx, byte ptr [esi + 0x36] */
    ad = (uint32_t)(esi + 0x36u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e43bf: sub ecx, 0xa */
    t0 = ecx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e43c2: mov edi, eax */
    edi = eax;
    /* 6e43c4: mov dword ptr [esp + 0x98], ecx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, ecx);
    /* 6e43cb: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e43d2: fmul qword ptr [0x96a670] */
    ad = (uint32_t)(0x96a670u);
    x0 = x0 * rdf64(M, ad);
    /* 6e43d8: call 0x945640 */
    esp -= 4; W32(esp, 0x6e43ddu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e43dd: movsx edx, byte ptr [esi + 0x2e] */
    ad = (uint32_t)(esi + 0x2eu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e43e1: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e43e4: mov ebx, eax */
    ebx = eax;
    /* 6e43e6: mov dword ptr [esp + 0x98], edx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edx);
    /* 6e43ed: sub ebx, edi */
    t0 = ebx; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e43ef: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e43f6: fmul qword ptr [0x96d5e8] */
    ad = (uint32_t)(0x96d5e8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e43fc: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4401u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4401: sub ebx, eax */
    t0 = ebx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e4403: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e4407: add eax, ebx */
    t0 = eax; t1 = ebx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4409: jmp 0x6e44bf */
    goto L_6e44bf;
L_6e440e:
    /* 6e440e: movsx eax, byte ptr [esi + 0x3c] */
    ad = (uint32_t)(esi + 0x3cu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4412: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4415: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e441c: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4423: fmul qword ptr [0x968fe8] */
    ad = (uint32_t)(0x968fe8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4429: call 0x945640 */
    esp -= 4; W32(esp, 0x6e442eu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e442e: movsx ecx, byte ptr [esi + 0x36] */
    ad = (uint32_t)(esi + 0x36u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4432: sub ecx, 0xa */
    t0 = ecx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4435: mov edi, eax */
    edi = eax;
    /* 6e4437: mov dword ptr [esp + 0x98], ecx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, ecx);
    /* 6e443e: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4445: fmul qword ptr [0x968e00] */
    ad = (uint32_t)(0x968e00u);
    x0 = x0 * rdf64(M, ad);
    /* 6e444b: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4450u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4450: movsx edx, byte ptr [esi + 0x2e] */
    ad = (uint32_t)(esi + 0x2eu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4454: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4457: mov ebx, eax */
    ebx = eax;
    /* 6e4459: mov dword ptr [esp + 0x98], edx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edx);
    /* 6e4460: sub ebx, edi */
    t0 = ebx; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e4462: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4469: fmul qword ptr [0x968fe8] */
    ad = (uint32_t)(0x968fe8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e446f: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4474u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4474: sub ebx, eax */
    t0 = ebx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e4476: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e447a: add eax, ebx */
    t0 = eax; t1 = ebx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e447c: jmp 0x6e44bf */
    goto L_6e44bf;
L_6e447e:
    /* 6e447e: movsx eax, byte ptr [esi + 0x40] */
    ad = (uint32_t)(esi + 0x40u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4482: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4485: mov dword ptr [esp + 0x98], eax */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, eax);
    /* 6e448c: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4493: fmul qword ptr [0x96d5e8] */
    ad = (uint32_t)(0x96d5e8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4499: call 0x945640 */
    esp -= 4; W32(esp, 0x6e449eu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e449e: movsx ecx, byte ptr [esi + 0x37] */
    ad = (uint32_t)(esi + 0x37u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e44a2: mov edi, eax */
    edi = eax;
    /* 6e44a4: mov eax, 0x92492493 */
    eax = 0x92492493u;
    /* 6e44a9: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e44ab: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e44ad: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e44b1: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e44b4: mov ecx, edx */
    ecx = edx;
    /* 6e44b6: shr ecx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ecx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e44b9: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e44bb: sub edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e44bd: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
L_6e44bf:
    /* 6e44bf: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e44c3:
    /* 6e44c3: mov bl, byte ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e44ca: mov eax, ebp */
    eax = ebp;
    /* 6e44cc: and eax, 0x8000 */
    t0 = eax; t1 = 0x8000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e44d1: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e44d3: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e44d5: jne 0x6e4562 */
    if (!cc_e(F)) goto L_6e4562;
L_6e44db:
    /* 6e44db: mov eax, ebp */
    eax = ebp;
    /* 6e44dd: and eax, 0x2000 */
    t0 = eax; t1 = 0x2000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e44e2: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e44e4: je 0x6e44f2 */
    if (cc_e(F)) goto L_6e44f2;
L_6e44e6:
    /* 6e44e6: mov eax, dword ptr [esp + 0x94] */
    ad = (uint32_t)(esp + 0x94u);
    eax = R32(ad);
    /* 6e44ed: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e44f0: jne 0x6e4562 */
    if (!cc_e(F)) goto L_6e4562;
L_6e44f2:
    /* 6e44f2: test bl, 1 */
    t0 = (ebx & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e44f5: je 0x6e45eb */
    if (cc_e(F)) goto L_6e45eb;
L_6e44fb:
    /* 6e44fb: movsx edx, byte ptr [esi + 0x28] */
    ad = (uint32_t)(esi + 0x28u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e44ff: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4502: mov dword ptr [esp + 0x90], edx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, edx);
    /* 6e4509: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4510: fmul qword ptr [0x96d5e8] */
    ad = (uint32_t)(0x96d5e8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4516: call 0x945640 */
    esp -= 4; W32(esp, 0x6e451bu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e451b: movsx ecx, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e451f: mov edi, eax */
    edi = eax;
    /* 6e4521: mov eax, 0x2aaaaaab */
    eax = 0x2aaaaaabu;
    /* 6e4526: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e4528: movsx ecx, byte ptr [esi + 0x33] */
    ad = (uint32_t)(esi + 0x33u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e452c: sar edx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e452e: mov eax, edx */
    eax = edx;
    /* 6e4530: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4533: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4535: mov eax, 0x2aaaaaab */
    eax = 0x2aaaaaabu;
    /* 6e453a: sub edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e453c: mov dword ptr [esp + 0x90], edx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, edx);
    /* 6e4543: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e4545: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e4549: sar edx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e454b: mov ecx, edx */
    ecx = edx;
    /* 6e454d: shr ecx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ecx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e4550: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4552: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4554: mov eax, dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    eax = R32(ad);
    /* 6e455b: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e455d: jmp 0x6e45e7 */
    goto L_6e45e7;
L_6e4562:
    /* 6e4562: movsx ecx, byte ptr [esi + 0x3c] */
    ad = (uint32_t)(esi + 0x3cu);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4566: add ecx, -0xf */
    t0 = ecx; t1 = 0xfffffff1u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4569: mov eax, ecx */
    eax = ecx;
    /* 6e456b: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e456c: xor eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e456e: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4570: imul eax, ecx */
    q0 = (uint64_t)((int64_t)(int32_t)(eax) * (int64_t)(int32_t)(ecx));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    eax = t2;
    /* 6e4573: movsx edi, byte ptr [esi + 0x44] */
    ad = (uint32_t)(esi + 0x44u);
    edi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4577: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e457e: add edi, -0xf */
    t0 = edi; t1 = 0xfffffff1u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e4581: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4588: fmul qword ptr [0x968fe8] */
    ad = (uint32_t)(0x968fe8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e458e: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4593u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4593: mov ecx, eax */
    ecx = eax;
    /* 6e4595: mov eax, edi */
    eax = edi;
    /* 6e4597: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4598: xor eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e459a: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e459c: imul eax, edi */
    q0 = (uint64_t)((int64_t)(int32_t)(eax) * (int64_t)(int32_t)(edi));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    eax = t2;
    /* 6e459f: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e45a6: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e45ad: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e45b4: fmul qword ptr [0x968e00] */
    ad = (uint32_t)(0x968e00u);
    x0 = x0 * rdf64(M, ad);
    /* 6e45ba: call 0x945640 */
    esp -= 4; W32(esp, 0x6e45bfu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e45bf: mov ecx, dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    ecx = R32(ad);
    /* 6e45c6: mov edi, eax */
    edi = eax;
    /* 6e45c8: sub edi, ecx */
    t0 = edi; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e45ca: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e45cf: movsx ecx, byte ptr [esi + 0x1e] */
    ad = (uint32_t)(esi + 0x1eu);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e45d3: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e45d5: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e45d8: mov eax, edx */
    eax = edx;
    /* 6e45da: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e45dd: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e45df: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e45e3: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e45e5: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
L_6e45e7:
    /* 6e45e7: mov dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edx);
L_6e45eb:
    /* 6e45eb: test bl, 2 */
    t0 = (ebx & 0xffu); t1 = 0x2u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e45ee: je 0x6e4609 */
    if (cc_e(F)) goto L_6e4609;
L_6e45f0:
    /* 6e45f0: movsx ecx, byte ptr [esi + 0x39] */
    ad = (uint32_t)(esi + 0x39u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e45f4: mov eax, 0x92492493 */
    eax = 0x92492493u;
    /* 6e45f9: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e45fb: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e45fd: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e4600: mov ecx, edx */
    ecx = edx;
    /* 6e4602: shr ecx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ecx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e4605: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4607: jmp 0x6e4625 */
    goto L_6e4625;
L_6e4609:
    /* 6e4609: test bl, 4 */
    t0 = (ebx & 0xffu); t1 = 0x4u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e460c: je 0x6e4629 */
    if (cc_e(F)) goto L_6e4629;
L_6e460e:
    /* 6e460e: movsx ecx, byte ptr [esi + 0x32] */
    ad = (uint32_t)(esi + 0x32u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4612: mov eax, 0x92492493 */
    eax = 0x92492493u;
    /* 6e4617: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e4619: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e461b: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e461e: mov eax, edx */
    eax = edx;
    /* 6e4620: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4623: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
L_6e4625:
    /* 6e4625: add dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e4629:
    /* 6e4629: mov eax, ebp */
    eax = ebp;
    /* 6e462b: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e462d: and eax, 0x40 */
    t0 = eax; t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4630: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4632: je 0x6e464b */
    if (cc_e(F)) goto L_6e464b;
L_6e4634:
    /* 6e4634: movsx ecx, byte ptr [esi + 0x3b] */
    ad = (uint32_t)(esi + 0x3bu);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4638: sub ecx, 0x14 */
    t0 = ecx; t1 = 0x14u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e463b: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e4642: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4649: jmp 0x6e466d */
    goto L_6e466d;
L_6e464b:
    /* 6e464b: mov eax, ebp */
    eax = ebp;
    /* 6e464d: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e464f: and eax, 0x100 */
    t0 = eax; t1 = 0x100u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4654: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4656: je 0x6e467c */
    if (cc_e(F)) goto L_6e467c;
L_6e4658:
    /* 6e4658: movsx edx, byte ptr [esi + 0x30] */
    ad = (uint32_t)(esi + 0x30u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e465c: sub edx, 0x14 */
    t0 = edx; t1 = 0x14u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e465f: mov dword ptr [esp + 0x90], edx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, edx);
    /* 6e4666: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
L_6e466d:
    /* 6e466d: fmul qword ptr [0x96d5e0] */
    ad = (uint32_t)(0x96d5e0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4673: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4678u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4678: add dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e467c:
    /* 6e467c: mov eax, ebp */
    eax = ebp;
    /* 6e467e: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e4680: and eax, 0x200000 */
    t0 = eax; t1 = 0x200000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4685: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4687: je 0x6e46c8 */
    if (cc_e(F)) goto L_6e46c8;
L_6e4689:
    /* 6e4689: movsx ecx, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e468d: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e4692: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e4694: mov ecx, edx */
    ecx = edx;
    /* 6e4696: movsx edx, byte ptr [esi + 0x33] */
    ad = (uint32_t)(esi + 0x33u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e469a: sar ecx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = ecx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e469d: mov eax, ecx */
    eax = ecx;
    /* 6e469f: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e46a2: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e46a4: mov eax, 0x38e38e39 */
    eax = 0x38e38e39u;
    /* 6e46a9: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e46ab: sar edx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e46ad: mov eax, edx */
    eax = edx;
    /* 6e46af: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e46b1: movsx ecx, byte ptr [esi + 0x1a] */
    ad = (uint32_t)(esi + 0x1au);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e46b5: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e46b8: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e46ba: mov edx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edx = R32(ad);
    /* 6e46be: add ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e46c0: lea edx, [ecx + eax - 0x14] */
    edx = (uint32_t)(ecx + eax + 0xffffffecu);
    /* 6e46c4: mov dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edx);
L_6e46c8:
    /* 6e46c8: mov eax, ebp */
    eax = ebp;
    /* 6e46ca: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e46cc: and eax, 0x20000 */
    t0 = eax; t1 = 0x20000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e46d1: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e46d3: je 0x6e46de */
    if (cc_e(F)) goto L_6e46de;
L_6e46d5:
    /* 6e46d5: movsx eax, byte ptr [esi + 0x2e] */
    ad = (uint32_t)(esi + 0x2eu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e46d9: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e46dc: jmp 0x6e46f6 */
    goto L_6e46f6;
L_6e46de:
    /* 6e46de: mov eax, ebp */
    eax = ebp;
    /* 6e46e0: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e46e2: and eax, 0x40000000 */
    t0 = eax; t1 = 0x40000000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e46e7: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e46e9: je 0x6e4709 */
    if (cc_e(F)) goto L_6e4709;
L_6e46eb:
    /* 6e46eb: movsx ecx, byte ptr [esi + 0x2e] */
    ad = (uint32_t)(esi + 0x2eu);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e46ef: mov eax, 0xa */
    eax = 0xau;
    /* 6e46f4: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
L_6e46f6:
    /* 6e46f6: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e46fa: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e46fb: and edx, 3 */
    t0 = edx; t1 = 0x3u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e46fe: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4700: sar eax, 2 */
    t1 = 2u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4703: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4705: mov dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, ecx);
L_6e4709:
    /* 6e4709: mov eax, ebp */
    eax = ebp;
    /* 6e470b: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e470d: and eax, 0x80000000 */
    t0 = eax; t1 = 0x80000000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4712: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4714: je 0x6e4723 */
    if (cc_e(F)) goto L_6e4723;
L_6e4716:
    /* 6e4716: movsx edx, byte ptr [esi + 0x2e] */
    ad = (uint32_t)(esi + 0x2eu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e471a: mov eax, 0xa */
    eax = 0xau;
    /* 6e471f: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4721: jmp 0x6e4737 */
    goto L_6e4737;
L_6e4723:
    /* 6e4723: mov eax, ebp */
    eax = ebp;
    /* 6e4725: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e4727: and eax, 0x80000 */
    t0 = eax; t1 = 0x80000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e472c: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e472e: je 0x6e474a */
    if (cc_e(F)) goto L_6e474a;
L_6e4730:
    /* 6e4730: movsx eax, byte ptr [esi + 0x2e] */
    ad = (uint32_t)(esi + 0x2eu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4734: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
L_6e4737:
    /* 6e4737: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e473b: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e473c: and edx, 3 */
    t0 = edx; t1 = 0x3u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e473f: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4741: sar eax, 2 */
    t1 = 2u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4744: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4746: mov dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, ecx);
L_6e474a:
    /* 6e474a: mov eax, ebp */
    eax = ebp;
    /* 6e474c: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e474e: and eax, 0x800000 */
    t0 = eax; t1 = 0x800000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4753: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4755: je 0x6e47a1 */
    if (cc_e(F)) goto L_6e47a1;
L_6e4757:
    /* 6e4757: movsx eax, byte ptr [esi + 0x3c] */
    ad = (uint32_t)(esi + 0x3cu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e475b: movsx ecx, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e475f: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4762: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4763: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4765: mov edi, eax */
    edi = eax;
    /* 6e4767: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e476c: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e476e: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4770: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e4775: movsx ecx, byte ptr [esi + 0x27] */
    ad = (uint32_t)(esi + 0x27u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4779: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e477c: sar edi, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e477e: mov ebx, edx */
    ebx = edx;
    /* 6e4780: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4782: shr ebx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ebx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ebx = t2;
    }
    /* 6e4785: add ebx, edx */
    t0 = ebx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e4787: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e4789: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e478b: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e478e: mov eax, edx */
    eax = edx;
    /* 6e4790: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4793: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4795: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e4799: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e479b: add edx, ebx */
    t0 = edx; t1 = ebx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e479d: mov dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edx);
L_6e47a1:
    /* 6e47a1: mov eax, ebp */
    eax = ebp;
    /* 6e47a3: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e47a5: and eax, 0x2000000 */
    t0 = eax; t1 = 0x2000000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e47aa: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e47ac: je 0x6e47cf */
    if (cc_e(F)) goto L_6e47cf;
L_6e47ae:
    /* 6e47ae: movsx ecx, byte ptr [esi + 0x26] */
    ad = (uint32_t)(esi + 0x26u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e47b2: mov eax, 0x92492493 */
    eax = 0x92492493u;
    /* 6e47b7: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e47b9: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e47bb: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e47bf: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e47c2: mov ecx, edx */
    ecx = edx;
    /* 6e47c4: shr ecx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ecx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e47c7: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e47c9: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e47cb: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e47cf:
    /* 6e47cf: mov eax, ebp */
    eax = ebp;
    /* 6e47d1: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e47d3: and eax, 0x8000000 */
    t0 = eax; t1 = 0x8000000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e47d8: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e47da: je 0x6e4809 */
    if (cc_e(F)) goto L_6e4809;
L_6e47dc:
    /* 6e47dc: movsx ecx, byte ptr [esi + 0x40] */
    ad = (uint32_t)(esi + 0x40u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e47e0: sub ecx, 0xa */
    t0 = ecx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e47e3: mov eax, 0x55555556 */
    eax = 0x55555556u;
    /* 6e47e8: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e47ea: movsx eax, byte ptr [esi + 0x3d] */
    ad = (uint32_t)(esi + 0x3du);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e47ee: mov ecx, edx */
    ecx = edx;
    /* 6e47f0: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e47f3: shr edx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e47f6: add ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e47f8: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e47f9: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e47fb: mov edx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edx = R32(ad);
    /* 6e47ff: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4801: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4803: add eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4805: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e4809:
    /* 6e4809: mov eax, ebp */
    eax = ebp;
    /* 6e480b: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e480d: and eax, 0x20000000 */
    t0 = eax; t1 = 0x20000000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4812: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4814: je 0x6e4860 */
    if (cc_e(F)) goto L_6e4860;
L_6e4816:
    /* 6e4816: movsx eax, byte ptr [esi + 0x28] */
    ad = (uint32_t)(esi + 0x28u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e481a: movsx ecx, byte ptr [esi + 0x31] */
    ad = (uint32_t)(esi + 0x31u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e481e: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4821: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4822: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4824: mov edi, eax */
    edi = eax;
    /* 6e4826: mov eax, 0x92492493 */
    eax = 0x92492493u;
    /* 6e482b: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e482d: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e482f: mov eax, 0x92492493 */
    eax = 0x92492493u;
    /* 6e4834: movsx ecx, byte ptr [esi + 0x27] */
    ad = (uint32_t)(esi + 0x27u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4838: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e483b: sar edi, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e483d: mov ebx, edx */
    ebx = edx;
    /* 6e483f: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4841: shr ebx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ebx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ebx = t2;
    }
    /* 6e4844: add ebx, edx */
    t0 = ebx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebx = t2;
    /* 6e4846: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e4848: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e484a: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e484d: mov eax, edx */
    eax = edx;
    /* 6e484f: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4852: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4854: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e4858: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e485a: add edx, ebx */
    t0 = edx; t1 = ebx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e485c: mov dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edx);
L_6e4860:
    /* 6e4860: mov edi, dword ptr [esp + 0x30] */
    ad = (uint32_t)(esp + 0x30u);
    edi = R32(ad);
    /* 6e4864: mov ebp, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    ebp = R32(ad);
    /* 6e4868: test edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e486a: je 0x6e4c19 */
    if (cc_e(F)) goto L_6e4c19;
L_6e4870:
    /* 6e4870: test ebp, ebp */
    t0 = ebp; t1 = ebp;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e4872: je 0x6e4c19 */
    if (cc_e(F)) goto L_6e4c19;
L_6e4878:
    /* 6e4878: test dword ptr [esp + 0x74], 0x2000000 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R32(ad); t1 = 0x2000000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e4880: je 0x6e4c19 */
    if (cc_e(F)) goto L_6e4c19;
L_6e4886:
    /* 6e4886: mov ebx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebx = R32(ad);
    /* 6e488a: mov eax, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    eax = R32(ad);
    /* 6e488f: mov ecx, dword ptr [ebx] */
    ad = (uint32_t)(ebx);
    ecx = R32(ad);
    /* 6e4891: cmp ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e4893: jge 0x6e4c19 */
    if (!cc_l(F)) goto L_6e4c19;
L_6e4899:
    /* 6e4899: mov eax, dword ptr [ebx + 0x39] */
    ad = (uint32_t)(ebx + 0x39u);
    eax = R32(ad);
    /* 6e489c: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e489e: jne 0x6e48ca */
    if (!cc_e(F)) goto L_6e48ca;
L_6e48a0:
    /* 6e48a0: mov edx, dword ptr [ebx + 0x42] */
    ad = (uint32_t)(ebx + 0x42u);
    edx = R32(ad);
    /* 6e48a3: mov eax, dword ptr [ebx + 0x3e] */
    ad = (uint32_t)(ebx + 0x3eu);
    eax = R32(ad);
    /* 6e48a6: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e48a7: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e48a8: mov ecx, 0xae2c90 */
    ecx = 0xae2c90u;
    /* 6e48ad: call 0x54cdb0 */
    esp -= 4; W32(esp, 0x6e48b2u); X87_OUT(0); SYNC(); f_0054cdb0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e48b2: cmp eax, 0x3c */
    t0 = eax; t1 = 0x3cu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e48b5: jle 0x6e4a81 */
    if (cc_le(F)) goto L_6e4a81;
L_6e48bb:
    /* 6e48bb: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e48bf: fmul qword ptr [0x969040] */
    ad = (uint32_t)(0x969040u);
    x0 = x0 * rdf64(M, ad);
    /* 6e48c5: jmp 0x6e4a78 */
    goto L_6e4a78;
L_6e48ca:
    /* 6e48ca: movsx eax, word ptr [eax + 0x80] */
    ad = (uint32_t)(eax + 0x80u);
    eax = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e48d1: mov dx, word ptr [ebp + 0x80] */
    ad = (uint32_t)(ebp + 0x80u);
    edx = (edx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e48d8: add eax, 0xfffffb1e */
    t0 = eax; t1 = 0xfffffb1eu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e48dd: movsx ecx, dx */
    ecx = (uint32_t)(int32_t)(int16_t)((edx & 0xffffu));
    /* 6e48e0: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e48e7: cmp ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e48e9: movsx ax, byte ptr [edi + 0x3d] */
    ad = (uint32_t)(edi + 0x3du);
    eax = (eax & 0xffff0000u) | (((uint32_t)(int32_t)(int8_t)(R8(ad))) & 0xffffu);
    /* 6e48ee: mov dword ptr [esp + 0x98], ecx */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, ecx);
    /* 6e48f5: jle 0x6e49b8 */
    if (cc_le(F)) goto L_6e49b8;
L_6e48fb:
    /* 6e48fb: add eax, 0x64 */
    t0 = eax; t1 = 0x64u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e48fe: cmp ax, 0x7d */
    t0 = (eax & 0xffffu); t1 = 0x7du;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e4902: jge 0x6e4a5f */
    if (!cc_l(F)) goto L_6e4a5f;
L_6e4908:
    /* 6e4908: fld dword ptr [0x96d248] */
    ad = (uint32_t)(0x96d248u);
    x0 = (rdf32(M, ad));
    /* 6e490e: test dx, dx */
    t0 = (edx & 0xffffu); t1 = (edx & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e4911: je 0x6e4966 */
    if (cc_e(F)) goto L_6e4966;
L_6e4913:
    /* 6e4913: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4915: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e491c: movsx ecx, ax */
    ecx = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e491f: fidiv dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = x0 / (double)(int32_t)R32(ad);
    /* 6e4926: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e492d: fimul dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e4934: fmul dword ptr [0x96d5d8] */
    ad = (uint32_t)(0x96d5d8u);
    x0 = x0 * rdf32(M, ad);
    /* 6e493a: fcom qword ptr [0x967890] */
    ad = (uint32_t)(0x967890u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e4940: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e4942: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4945: jne 0x6e4951 */
    if (!cc_e(F)) goto L_6e4951;
L_6e4947:
    /* 6e4947: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4949: fld dword ptr [0x968e70] */
    ad = (uint32_t)(0x968e70u);
    x0 = (rdf32(M, ad));
    /* 6e494f: jmp 0x6e4966 */
    goto L_6e4966;
L_6e4951:
    /* 6e4951: fcom qword ptr [0x969040] */
    ad = (uint32_t)(0x969040u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e4957: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e4959: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e495c: je 0x6e4966 */
    if (cc_e(F)) goto L_6e4966;
L_6e495e:
    /* 6e495e: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4960: fld dword ptr [0x96d248] */
    ad = (uint32_t)(0x96d248u);
    x0 = (rdf32(M, ad));
L_6e4966:
    /* 6e4966: mov al, byte ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e496a: cmp al, 0x22 */
    t0 = (eax & 0xffu); t1 = 0x22u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e496c: jle 0x6e4976 */
    if (cc_le(F)) goto L_6e4976;
L_6e496e:
    /* 6e496e: fmul qword ptr [0x969040] */
    ad = (uint32_t)(0x969040u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4974: jmp 0x6e498c */
    goto L_6e498c;
L_6e4976:
    /* 6e4976: cmp al, 0x1e */
    t0 = (eax & 0xffu); t1 = 0x1eu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4978: jle 0x6e4982 */
    if (cc_le(F)) goto L_6e4982;
L_6e497a:
    /* 6e497a: fmul qword ptr [0x969520] */
    ad = (uint32_t)(0x969520u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4980: jmp 0x6e498c */
    goto L_6e498c;
L_6e4982:
    /* 6e4982: cmp al, 0x1b */
    t0 = (eax & 0xffu); t1 = 0x1bu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4984: jle 0x6e498c */
    if (cc_le(F)) goto L_6e498c;
L_6e4986:
    /* 6e4986: fmul qword ptr [0x9689d0] */
    ad = (uint32_t)(0x9689d0u);
    x0 = x0 * rdf64(M, ad);
L_6e498c:
    /* 6e498c: cmp byte ptr [esi + 0xf], 0x14 */
    ad = (uint32_t)(esi + 0xfu);
    t0 = R8(ad); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4990: jne 0x6e4a4e */
    if (!cc_e(F)) goto L_6e4a4e;
L_6e4996:
    /* 6e4996: cmp al, 0x12 */
    t0 = (eax & 0xffu); t1 = 0x12u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4998: jge 0x6e49a5 */
    if (!cc_l(F)) goto L_6e49a5;
L_6e499a:
    /* 6e499a: fmul qword ptr [0x969040] */
    ad = (uint32_t)(0x969040u);
    x0 = x0 * rdf64(M, ad);
    /* 6e49a0: jmp 0x6e4a4e */
    goto L_6e4a4e;
L_6e49a5:
    /* 6e49a5: cmp al, 0x14 */
    t0 = (eax & 0xffu); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e49a7: jge 0x6e4a48 */
    if (!cc_l(F)) goto L_6e4a48;
L_6e49ad:
    /* 6e49ad: fmul qword ptr [0x969520] */
    ad = (uint32_t)(0x969520u);
    x0 = x0 * rdf64(M, ad);
    /* 6e49b3: jmp 0x6e4a4e */
    goto L_6e4a4e;
L_6e49b8:
    /* 6e49b8: cmp ax, 0x19 */
    t0 = (eax & 0xffffu); t1 = 0x19u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e49bc: jge 0x6e4a5f */
    if (!cc_l(F)) goto L_6e4a5f;
L_6e49c2:
    /* 6e49c2: mov cl, byte ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e49c6: cmp cl, 0x1e */
    t0 = (ecx & 0xffu); t1 = 0x1eu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e49c9: jle 0x6e4a5f */
    if (cc_le(F)) goto L_6e4a5f;
L_6e49cf:
    /* 6e49cf: cmp cl, 0x25 */
    t0 = (ecx & 0xffu); t1 = 0x25u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e49d2: jle 0x6e49dc */
    if (cc_le(F)) goto L_6e49dc;
L_6e49d4:
    /* 6e49d4: fld dword ptr [0x968f18] */
    ad = (uint32_t)(0x968f18u);
    x0 = (rdf32(M, ad));
    /* 6e49da: jmp 0x6e49ef */
    goto L_6e49ef;
L_6e49dc:
    /* 6e49dc: cmp cl, 0x22 */
    t0 = (ecx & 0xffu); t1 = 0x22u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e49df: jle 0x6e49e9 */
    if (cc_le(F)) goto L_6e49e9;
L_6e49e1:
    /* 6e49e1: fld dword ptr [0x96d248] */
    ad = (uint32_t)(0x96d248u);
    x0 = (rdf32(M, ad));
    /* 6e49e7: jmp 0x6e49ef */
    goto L_6e49ef;
L_6e49e9:
    /* 6e49e9: fld dword ptr [0x96d364] */
    ad = (uint32_t)(0x96d364u);
    x0 = (rdf32(M, ad));
L_6e49ef:
    /* 6e49ef: cmp dx, 0x1482 */
    t0 = (edx & 0xffffu); t1 = 0x1482u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e49f4: jle 0x6e4a28 */
    if (cc_le(F)) goto L_6e4a28;
L_6e49f6:
    /* 6e49f6: cmp cl, 0x14 */
    t0 = (ecx & 0xffu); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e49f9: jge 0x6e4a28 */
    if (!cc_l(F)) goto L_6e4a28;
L_6e49fb:
    /* 6e49fb: cmp ax, 0xffb5 */
    t0 = (eax & 0xffffu); t1 = 0xffb5u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e49ff: jge 0x6e4a0b */
    if (!cc_l(F)) goto L_6e4a0b;
L_6e4a01:
    /* 6e4a01: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4a03: fld dword ptr [0x968f18] */
    ad = (uint32_t)(0x968f18u);
    x0 = (rdf32(M, ad));
    /* 6e4a09: jmp 0x6e4a28 */
    goto L_6e4a28;
L_6e4a0b:
    /* 6e4a0b: cmp ax, 0xffe7 */
    t0 = (eax & 0xffffu); t1 = 0xffe7u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e4a0f: jge 0x6e4a1b */
    if (!cc_l(F)) goto L_6e4a1b;
L_6e4a11:
    /* 6e4a11: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4a13: fld dword ptr [0x96d320] */
    ad = (uint32_t)(0x96d320u);
    x0 = (rdf32(M, ad));
    /* 6e4a19: jmp 0x6e4a28 */
    goto L_6e4a28;
L_6e4a1b:
    /* 6e4a1b: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e4a1e: jge 0x6e4a28 */
    if (!cc_l(F)) goto L_6e4a28;
L_6e4a20:
    /* 6e4a20: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4a22: fld dword ptr [0x96d364] */
    ad = (uint32_t)(0x96d364u);
    x0 = (rdf32(M, ad));
L_6e4a28:
    /* 6e4a28: cmp byte ptr [esi + 0xf], 0x14 */
    ad = (uint32_t)(esi + 0xfu);
    t0 = R8(ad); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4a2c: jne 0x6e4a4e */
    if (!cc_e(F)) goto L_6e4a4e;
L_6e4a2e:
    /* 6e4a2e: cmp cl, 0x12 */
    t0 = (ecx & 0xffu); t1 = 0x12u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4a31: jge 0x6e4a3b */
    if (!cc_l(F)) goto L_6e4a3b;
L_6e4a33:
    /* 6e4a33: fmul qword ptr [0x969040] */
    ad = (uint32_t)(0x969040u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4a39: jmp 0x6e4a4e */
    goto L_6e4a4e;
L_6e4a3b:
    /* 6e4a3b: cmp cl, 0x15 */
    t0 = (ecx & 0xffu); t1 = 0x15u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4a3e: jge 0x6e4a48 */
    if (!cc_l(F)) goto L_6e4a48;
L_6e4a40:
    /* 6e4a40: fmul qword ptr [0x969520] */
    ad = (uint32_t)(0x969520u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4a46: jmp 0x6e4a4e */
    goto L_6e4a4e;
L_6e4a48:
    /* 6e4a48: fmul qword ptr [0x9689d0] */
    ad = (uint32_t)(0x9689d0u);
    x0 = x0 * rdf64(M, ad);
L_6e4a4e:
    /* 6e4a4e: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e4a52: fmul st(1) */
    x1 = x1 * x0;
    /* 6e4a54: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4a59u); { int64_t v_ = n_ftol64(x1); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4a59: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4a5b: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e4a5f:
    /* 6e4a5f: push 0 */
    t0 = 0x0u; esp -= 4; W32(esp, t0);
    /* 6e4a61: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e4a62: call 0x5444a0 */
    esp -= 4; W32(esp, 0x6e4a67u); X87_OUT(0); SYNC(); f_005444a0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e4a67: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e4a6a: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e4a6c: je 0x6e4a81 */
    if (cc_e(F)) goto L_6e4a81;
L_6e4a6e:
    /* 6e4a6e: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4a72: fmul qword ptr [0x9689d0] */
    ad = (uint32_t)(0x9689d0u);
    x0 = x0 * rdf64(M, ad);
L_6e4a78:
    /* 6e4a78: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4a7du); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4a7d: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e4a81:
    /* 6e4a81: mov cl, byte ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    ecx = (ecx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4a85: cmp cl, 0x22 */
    t0 = (ecx & 0xffu); t1 = 0x22u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4a88: jle 0x6e4b13 */
    if (cc_le(F)) goto L_6e4b13;
L_6e4a8e:
    /* 6e4a8e: mov al, byte ptr [ebx + 0x22] */
    ad = (uint32_t)(ebx + 0x22u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4a91: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4a93: jne 0x6e4aad */
    if (!cc_e(F)) goto L_6e4aad;
L_6e4a95:
    /* 6e4a95: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4a99: fmul qword ptr [0x9689e0] */
    ad = (uint32_t)(0x9689e0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4a9f: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4aa4u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4aa4: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4aa8: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4aad:
    /* 6e4aad: cmp al, 8 */
    t0 = (eax & 0xffu); t1 = 0x8u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4aaf: jae 0x6e4ac9 */
    if (!cc_b(F)) goto L_6e4ac9;
L_6e4ab1:
    /* 6e4ab1: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4ab5: fmul qword ptr [0x968968] */
    ad = (uint32_t)(0x968968u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4abb: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4ac0u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4ac0: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4ac4: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4ac9:
    /* 6e4ac9: cmp cl, 0x23 */
    t0 = (ecx & 0xffu); t1 = 0x23u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4acc: jle 0x6e4aea */
    if (cc_le(F)) goto L_6e4aea;
L_6e4ace:
    /* 6e4ace: cmp al, 0x19 */
    t0 = (eax & 0xffu); t1 = 0x19u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4ad0: jae 0x6e4aea */
    if (!cc_b(F)) goto L_6e4aea;
L_6e4ad2:
    /* 6e4ad2: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4ad6: fmul qword ptr [0x96a5d0] */
    ad = (uint32_t)(0x96a5d0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4adc: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4ae1u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4ae1: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4ae5: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4aea:
    /* 6e4aea: cmp al, 0xf */
    t0 = (eax & 0xffu); t1 = 0xfu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4aec: jae 0x6e4b06 */
    if (!cc_b(F)) goto L_6e4b06;
L_6e4aee:
    /* 6e4aee: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4af2: fmul qword ptr [0x969040] */
    ad = (uint32_t)(0x969040u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4af8: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4afdu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4afd: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4b01: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4b06:
    /* 6e4b06: cmp al, 0x23 */
    t0 = (eax & 0xffu); t1 = 0x23u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4b08: jae 0x6e4c19 */
    if (!cc_b(F)) goto L_6e4c19;
L_6e4b0e:
    /* 6e4b0e: jmp 0x6e4bc6 */
    goto L_6e4bc6;
L_6e4b13:
    /* 6e4b13: cmp cl, 0x1b */
    t0 = (ecx & 0xffu); t1 = 0x1bu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4b16: jle 0x6e4b73 */
    if (cc_le(F)) goto L_6e4b73;
L_6e4b18:
    /* 6e4b18: mov al, byte ptr [ebx + 0x22] */
    ad = (uint32_t)(ebx + 0x22u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4b1b: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4b1d: jne 0x6e4b37 */
    if (!cc_e(F)) goto L_6e4b37;
L_6e4b1f:
    /* 6e4b1f: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4b23: fmul qword ptr [0x968968] */
    ad = (uint32_t)(0x968968u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4b29: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4b2eu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4b2e: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4b32: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4b37:
    /* 6e4b37: cmp al, 8 */
    t0 = (eax & 0xffu); t1 = 0x8u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4b39: jae 0x6e4b53 */
    if (!cc_b(F)) goto L_6e4b53;
L_6e4b3b:
    /* 6e4b3b: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4b3f: fmul qword ptr [0x96a5d0] */
    ad = (uint32_t)(0x96a5d0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4b45: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4b4au); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4b4a: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4b4e: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4b53:
    /* 6e4b53: cmp al, 0xf */
    t0 = (eax & 0xffu); t1 = 0xfu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4b55: jae 0x6e4c19 */
    if (!cc_b(F)) goto L_6e4c19;
L_6e4b5b:
    /* 6e4b5b: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4b5f: fmul qword ptr [0x9689b0] */
    ad = (uint32_t)(0x9689b0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4b65: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4b6au); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4b6a: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4b6e: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4b73:
    /* 6e4b73: cmp cl, 0x18 */
    t0 = (ecx & 0xffu); t1 = 0x18u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4b76: jle 0x6e4bba */
    if (cc_le(F)) goto L_6e4bba;
L_6e4b78:
    /* 6e4b78: mov al, byte ptr [ebx + 0x22] */
    ad = (uint32_t)(ebx + 0x22u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4b7b: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4b7d: jne 0x6e4b97 */
    if (!cc_e(F)) goto L_6e4b97;
L_6e4b7f:
    /* 6e4b7f: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4b83: fmul qword ptr [0x96a5d0] */
    ad = (uint32_t)(0x96a5d0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4b89: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4b8eu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4b8e: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4b92: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4b97:
    /* 6e4b97: cmp al, 8 */
    t0 = (eax & 0xffu); t1 = 0x8u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4b99: jae 0x6e4bb0 */
    if (!cc_b(F)) goto L_6e4bb0;
L_6e4b9b:
    /* 6e4b9b: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4b9f: fmul qword ptr [0x969040] */
    ad = (uint32_t)(0x969040u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4ba5: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4baau); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4baa: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4bae: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4bb0:
    /* 6e4bb0: cmp al, 0xf */
    t0 = (eax & 0xffu); t1 = 0xfu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4bb2: jb 0x6e4bc6 */
    if (cc_b(F)) goto L_6e4bc6;
L_6e4bb4:
    /* 6e4bb4: cmp al, 0x14 */
    t0 = (eax & 0xffu); t1 = 0x14u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4bb6: jbe 0x6e4c19 */
    if (cc_be(F)) goto L_6e4c19;
L_6e4bb8:
    /* 6e4bb8: jmp 0x6e4c11 */
    goto L_6e4c11;
L_6e4bba:
    /* 6e4bba: mov al, byte ptr [ebx + 0x22] */
    ad = (uint32_t)(ebx + 0x22u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4bbd: cmp cl, 0x15 */
    t0 = (ecx & 0xffu); t1 = 0x15u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4bc0: jle 0x6e4c0d */
    if (cc_le(F)) goto L_6e4c0d;
L_6e4bc2:
    /* 6e4bc2: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4bc4: jne 0x6e4bdb */
    if (!cc_e(F)) goto L_6e4bdb;
L_6e4bc6:
    /* 6e4bc6: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4bca: fmul qword ptr [0x969520] */
    ad = (uint32_t)(0x969520u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4bd0: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4bd5u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4bd5: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4bd9: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4bdb:
    /* 6e4bdb: cmp al, 6 */
    t0 = (eax & 0xffu); t1 = 0x6u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4bdd: jae 0x6e4bf4 */
    if (!cc_b(F)) goto L_6e4bf4;
L_6e4bdf:
    /* 6e4bdf: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4be3: fmul qword ptr [0x9689d8] */
    ad = (uint32_t)(0x9689d8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4be9: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4beeu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4bee: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4bf2: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4bf4:
    /* 6e4bf4: cmp al, 0xa */
    t0 = (eax & 0xffu); t1 = 0xau;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4bf6: jae 0x6e4bb4 */
    if (!cc_b(F)) goto L_6e4bb4;
L_6e4bf8:
    /* 6e4bf8: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4bfc: fmul qword ptr [0x9689d0] */
    ad = (uint32_t)(0x9689d0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4c02: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4c07u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4c07: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4c0b: jmp 0x6e4c19 */
    goto L_6e4c19;
L_6e4c0d:
    /* 6e4c0d: cmp al, 0xa */
    t0 = (eax & 0xffu); t1 = 0xau;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4c0f: jbe 0x6e4c19 */
    if (cc_be(F)) goto L_6e4c19;
L_6e4c11:
    /* 6e4c11: mov dword ptr [esp + 0x14], 5 */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, 0x5u);
L_6e4c19:
    /* 6e4c19: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e4c1d: test ah, 0x40 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4c20: je 0x6e50a9 */
    if (cc_e(F)) goto L_6e50a9;
L_6e4c26:
    /* 6e4c26: mov ebx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebx = R32(ad);
    /* 6e4c2a: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e4c30: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e4c31: call 0x62ed70 */
    esp -= 4; W32(esp, 0x6e4c36u); X87_OUT(0); SYNC(); eax = c_0062ed70(esp, R32(esp), ecx, R32(esp + 4u)); ecx = cpu.ecx; edx = cpu.edx; esp += 8u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e4c36: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e4c38: je 0x6e4c4a */
    if (cc_e(F)) goto L_6e4c4a;
L_6e4c3a:
    /* 6e4c3a: movsx edx, word ptr [eax + 0x2c] */
    ad = (uint32_t)(eax + 0x2cu);
    edx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e4c3e: mov edi, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edi = R32(ad);
    /* 6e4c42: sub edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e4c44: mov dword ptr [esp + 0x14], edi */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edi);
    /* 6e4c48: jmp 0x6e4c4e */
    goto L_6e4c4e;
L_6e4c4a:
    /* 6e4c4a: mov edi, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edi = R32(ad);
L_6e4c4e:
    /* 6e4c4e: mov eax, dword ptr [ebx] */
    ad = (uint32_t)(ebx);
    eax = R32(ad);
    /* 6e4c50: mov edx, dword ptr [0xae2d0c] */
    ad = (uint32_t)(0xae2d0cu);
    edx = R32(ad);
    /* 6e4c56: mov bl, byte ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4c5a: lea ecx, [eax + eax*4] */
    ecx = (uint32_t)(eax + eax * 4u);
    /* 6e4c5d: shl ecx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = ecx;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e4c60: sub ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4c62: test byte ptr [ecx + edx + 0xb], 0x30 */
    ad = (uint32_t)(ecx + edx + 0xbu);
    t0 = R8(ad); t1 = 0x30u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4c67: je 0x6e4ca0 */
    if (cc_e(F)) goto L_6e4ca0;
L_6e4c69:
    /* 6e4c69: cmp bl, 0x28 */
    t0 = (ebx & 0xffu); t1 = 0x28u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4c6c: jle 0x6e4c7b */
    if (cc_le(F)) goto L_6e4c7b;
L_6e4c6e:
    /* 6e4c6e: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e4c6f: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e4c70: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e4c71: mov eax, 0xfff0bdc0 */
    eax = 0xfff0bdc0u;
    /* 6e4c76: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e4c77: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e4c7a: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e4c7b:
    /* 6e4c7b: cmp bl, 0x22 */
    t0 = (ebx & 0xffu); t1 = 0x22u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4c7e: jle 0x6e4c85 */
    if (cc_le(F)) goto L_6e4c85;
L_6e4c80:
    /* 6e4c80: sub edi, 0x4b */
    t0 = edi; t1 = 0x4bu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e4c83: jmp 0x6e4c88 */
    goto L_6e4c88;
L_6e4c85:
    /* 6e4c85: sub edi, 0x19 */
    t0 = edi; t1 = 0x19u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
L_6e4c88:
    /* 6e4c88: mov eax, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    eax = R32(ad);
    /* 6e4c8c: mov dword ptr [esp + 0x14], edi */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edi);
    /* 6e4c90: mov ecx, dword ptr [eax + 0x61] */
    ad = (uint32_t)(eax + 0x61u);
    ecx = R32(ad);
    /* 6e4c93: cmp byte ptr [ecx + 0x3c], 0xa */
    ad = (uint32_t)(ecx + 0x3cu);
    t0 = R8(ad); t1 = 0xau;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4c97: jge 0x6e4ca0 */
    if (!cc_l(F)) goto L_6e4ca0;
L_6e4c99:
    /* 6e4c99: sub edi, 0x32 */
    t0 = edi; t1 = 0x32u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e4c9c: mov dword ptr [esp + 0x14], edi */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edi);
L_6e4ca0:
    /* 6e4ca0: cmp bl, 0x2a */
    t0 = (ebx & 0xffu); t1 = 0x2au;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4ca3: jle 0x6e4cb2 */
    if (cc_le(F)) goto L_6e4cb2;
L_6e4ca5:
    /* 6e4ca5: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e4ca6: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e4ca7: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e4ca8: mov eax, 0xfff0bdc0 */
    eax = 0xfff0bdc0u;
    /* 6e4cad: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e4cae: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e4cb1: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e4cb2:
    /* 6e4cb2: mov dl, byte ptr [esp + 0x24] */
    ad = (uint32_t)(esp + 0x24u);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4cb6: cmp bl, 0x22 */
    t0 = (ebx & 0xffu); t1 = 0x22u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4cb9: jle 0x6e4cd6 */
    if (cc_le(F)) goto L_6e4cd6;
L_6e4cbb:
    /* 6e4cbb: test dl, 1 */
    t0 = (edx & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4cbe: jne 0x6e4cd6 */
    if (!cc_e(F)) goto L_6e4cd6;
L_6e4cc0:
    /* 6e4cc0: movsx ecx, bl */
    ecx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e4cc3: mov eax, 0x22 */
    eax = 0x22u;
    /* 6e4cc8: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4cca: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e4ccd: lea ecx, [edi + eax*2] */
    ecx = (uint32_t)(edi + eax * 2u);
    /* 6e4cd0: mov dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, ecx);
    /* 6e4cd4: jmp 0x6e4d12 */
    goto L_6e4d12;
L_6e4cd6:
    /* 6e4cd6: cmp bl, 0x17 */
    t0 = (ebx & 0xffu); t1 = 0x17u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4cd9: jge 0x6e4cf2 */
    if (!cc_l(F)) goto L_6e4cf2;
L_6e4cdb:
    /* 6e4cdb: test dl, 1 */
    t0 = (edx & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4cde: je 0x6e4cf2 */
    if (cc_e(F)) goto L_6e4cf2;
L_6e4ce0:
    /* 6e4ce0: movsx eax, bl */
    eax = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e4ce3: sub eax, 0x17 */
    t0 = eax; t1 = 0x17u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4ce6: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e4ce9: lea ecx, [edi + eax*2] */
    ecx = (uint32_t)(edi + eax * 2u);
    /* 6e4cec: mov dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, ecx);
    /* 6e4cf0: jmp 0x6e4d12 */
    goto L_6e4d12;
L_6e4cf2:
    /* 6e4cf2: cmp bl, 0x20 */
    t0 = (ebx & 0xffu); t1 = 0x20u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4cf5: jle 0x6e4d12 */
    if (cc_le(F)) goto L_6e4d12;
L_6e4cf7:
    /* 6e4cf7: test byte ptr [esp + 0x70], 0x40 */
    ad = (uint32_t)(esp + 0x70u);
    t0 = R8(ad); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4cfc: je 0x6e4d12 */
    if (cc_e(F)) goto L_6e4d12;
L_6e4cfe:
    /* 6e4cfe: movsx ecx, bl */
    ecx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e4d01: mov eax, 0x20 */
    eax = 0x20u;
    /* 6e4d06: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4d08: lea ecx, [eax + edi] */
    ecx = (uint32_t)(eax + edi);
    /* 6e4d0b: lea eax, [ecx + eax*4] */
    eax = (uint32_t)(ecx + eax * 4u);
    /* 6e4d0e: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e4d12:
    /* 6e4d12: mov edi, dword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    edi = R32(ad);
    /* 6e4d16: test edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e4d18: je 0x6e4d80 */
    if (cc_e(F)) goto L_6e4d80;
L_6e4d1a:
    /* 6e4d1a: test dl, 1 */
    t0 = (edx & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4d1d: mov cl, 0x19 */
    ecx = (ecx & 0xffffff00u) | ((0x19u) & 0xffu);
    /* 6e4d1f: je 0x6e4d23 */
    if (cc_e(F)) goto L_6e4d23;
L_6e4d21:
    /* 6e4d21: mov cl, 0x1d */
    ecx = (ecx & 0xffffff00u) | ((0x1du) & 0xffu);
L_6e4d23:
    /* 6e4d23: movsx edx, byte ptr [esp + 0x12] */
    ad = (uint32_t)(esp + 0x12u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4d28: mov dword ptr [esp + 0x90], edx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, edx);
    /* 6e4d2f: cmp bl, cl */
    t0 = (ebx & 0xffu); t1 = (ecx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4d31: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4d38: fmul qword ptr [0x968f80] */
    ad = (uint32_t)(0x968f80u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4d3e: fsubr qword ptr [0x968e38] */
    ad = (uint32_t)(0x968e38u);
    x0 = rdf64(M, ad) - x0;
    /* 6e4d44: jle 0x6e4d7e */
    if (cc_le(F)) goto L_6e4d7e;
L_6e4d46:
    /* 6e4d46: fcom qword ptr [0x9689a0] */
    ad = (uint32_t)(0x9689a0u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e4d4c: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e4d4e: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4d51: jne 0x6e4d7e */
    if (!cc_e(F)) goto L_6e4d7e;
L_6e4d53:
    /* 6e4d53: movsx eax, cl */
    eax = (uint32_t)(int32_t)(int8_t)((ecx & 0xffu));
    /* 6e4d56: movsx ecx, bl */
    ecx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e4d59: sub ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4d5b: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e4d62: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e4d69: fmul st(1) */
    x1 = x1 * x0;
    /* 6e4d6b: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4d70u); { int64_t v_ = n_ftol64(x1); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4d70: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e4d74: sub ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4d76: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4d78: mov dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, ecx);
    /* 6e4d7c: jmp 0x6e4d80 */
    goto L_6e4d80;
L_6e4d7e:
    /* 6e4d7e: fstp st(0) */
    x0 = x0; (void)0;
L_6e4d80:
    /* 6e4d80: test byte ptr [esp + 0x70], 1 */
    ad = (uint32_t)(esp + 0x70u);
    t0 = R8(ad); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4d85: jne 0x6e4e1f */
    if (!cc_e(F)) goto L_6e4e1f;
L_6e4d8b:
    /* 6e4d8b: movsx eax, byte ptr [esi + 0x19] */
    ad = (uint32_t)(esi + 0x19u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4d8f: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4d90: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4d92: mov ecx, eax */
    ecx = eax;
    /* 6e4d94: movsx eax, byte ptr [esi + 0x18] */
    ad = (uint32_t)(esi + 0x18u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4d98: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4d99: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4d9b: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4d9d: sar ecx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = ecx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e4d9f: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4da1: movsx eax, byte ptr [esi + 0x17] */
    ad = (uint32_t)(esi + 0x17u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4da5: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4da6: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4da8: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4daa: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4dac: movsx eax, byte ptr [esi + 0x16] */
    ad = (uint32_t)(esi + 0x16u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4db0: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4db1: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4db3: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4db5: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4db7: movsx eax, byte ptr [esi + 0x15] */
    ad = (uint32_t)(esi + 0x15u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4dbb: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4dbc: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4dbe: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4dc0: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4dc2: movsx eax, byte ptr [esi + 0x14] */
    ad = (uint32_t)(esi + 0x14u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4dc6: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4dc7: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4dc9: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4dcb: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4dcd: movsx eax, byte ptr [esi + 0x13] */
    ad = (uint32_t)(esi + 0x13u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4dd1: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4dd2: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4dd4: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4dd6: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4dd8: movsx eax, byte ptr [esi + 0x12] */
    ad = (uint32_t)(esi + 0x12u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4ddc: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4ddd: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4ddf: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4de1: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4de3: movsx eax, byte ptr [esi + 0x11] */
    ad = (uint32_t)(esi + 0x11u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4de7: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4de8: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4dea: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4dec: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4dee: movsx eax, byte ptr [esi + 0x10] */
    ad = (uint32_t)(esi + 0x10u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4df2: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4df3: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4df5: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4df7: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4df9: cmp ecx, 0x23 */
    t0 = ecx; t1 = 0x23u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e4dfc: jle 0x6e4e1f */
    if (cc_le(F)) goto L_6e4e1f;
L_6e4dfe:
    /* 6e4dfe: add ecx, -0x14 */
    t0 = ecx; t1 = 0xffffffecu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4e01: mov eax, 0x10624dd3 */
    eax = 0x10624dd3u;
    /* 6e4e06: imul ecx, ecx */
    q0 = (uint64_t)((int64_t)(int32_t)(ecx) * (int64_t)(int32_t)(ecx));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    ecx = t2;
    /* 6e4e09: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e4e0b: sar edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e4e0e: mov eax, edx */
    eax = edx;
    /* 6e4e10: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e4e13: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4e15: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e4e19: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4e1b: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e4e1f:
    /* 6e4e1f: movsx ecx, byte ptr [esi + 0x2f] */
    ad = (uint32_t)(esi + 0x2fu);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4e23: sub ecx, 0xa */
    t0 = ecx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e4e26: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e4e2d: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4e34: fmul qword ptr [0x96a670] */
    ad = (uint32_t)(0x96a670u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4e3a: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4e3fu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4e3f: mov edx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edx = R32(ad);
    /* 6e4e43: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e4e45: mov eax, dword ptr [ebp + 0x53] */
    ad = (uint32_t)(ebp + 0x53u);
    eax = R32(ad);
    /* 6e4e48: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e4e4a: mov dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edx);
    /* 6e4e4e: je 0x6e50ad */
    if (cc_e(F)) goto L_6e50ad;
L_6e4e54:
    /* 6e4e54: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
    /* 6e4e58: mov al, byte ptr [eax + 0x77] */
    ad = (uint32_t)(eax + 0x77u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4e5b: mov ecx, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    ecx = R32(ad);
    /* 6e4e5e: cmp al, byte ptr [ecx + 0x77] */
    ad = (uint32_t)(ecx + 0x77u);
    t0 = (eax & 0xffu); t1 = R8(ad);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4e61: je 0x6e50ad */
    if (cc_e(F)) goto L_6e50ad;
L_6e4e67:
    /* 6e4e67: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
    /* 6e4e6b: mov ecx, dword ptr [0xb74350] */
    ad = (uint32_t)(0xb74350u);
    ecx = R32(ad);
    /* 6e4e71: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e4e73: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e4e74: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e4e75: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e4e76: call 0x7c6830 */
    esp -= 4; W32(esp, 0x6e4e7bu); X87_OUT(0); SYNC(); eax = c_007c6830(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u), R32(esp + 16u)); ecx = cpu.ecx; edx = cpu.edx; esp += 20u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e4e7b: test edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e4e7d: mov cl, al */
    ecx = (ecx & 0xffffff00u) | (((eax & 0xffu)) & 0xffu);
    /* 6e4e7f: je 0x6e4ee2 */
    if (cc_e(F)) goto L_6e4ee2;
L_6e4e81:
    /* 6e4e81: mov eax, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    eax = R32(ad);
    /* 6e4e85: movsx ecx, cl */
    ecx = (uint32_t)(int32_t)(int8_t)((ecx & 0xffu));
    /* 6e4e88: movsx eax, byte ptr [eax + 0x56] */
    ad = (uint32_t)(eax + 0x56u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e4e8c: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e4e8d: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e4e8f: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e4e96: mov edx, eax */
    edx = eax;
    /* 6e4e98: mov al, bl */
    eax = (eax & 0xffffff00u) | (((ebx & 0xffu)) & 0xffu);
    /* 6e4e9a: sar edx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e4e9c: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4ea3: sub al, dl */
    t0 = (eax & 0xffu); t1 = (edx & 0xffu);
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e4ea5: add al, 5 */
    t0 = (eax & 0xffu); t1 = 0x5u;
    t2 = ((t0 + t1 + 0) & 0xffu);
    SETF(K_ADD | SZ1, t0, t1, t2, 0);
    eax = (eax & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e4ea7: movsx edx, al */
    edx = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e4eaa: mov dword ptr [esp + 0x90], edx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, edx);
    /* 6e4eb1: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e4eb8: fmul qword ptr [0x96d0e8] */
    ad = (uint32_t)(0x96d0e8u);
    x1 = x1 * rdf64(M, ad);
    /* 6e4ebe: fsubr qword ptr [0x96d5d0] */
    ad = (uint32_t)(0x96d5d0u);
    x1 = rdf64(M, ad) - x1;
    /* 6e4ec4: fstp qword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e4ec8: fcom qword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e4ecc: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e4ece: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4ed1: je 0x6e4ed9 */
    if (cc_e(F)) goto L_6e4ed9;
L_6e4ed3:
    /* 6e4ed3: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e4ed5: fld qword ptr [esp + 0x48] */
    ad = (uint32_t)(esp + 0x48u);
    x0 = (rdf64(M, ad));
L_6e4ed9:
    /* 6e4ed9: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4edeu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4ede: mov cl, al */
    ecx = (ecx & 0xffffff00u) | (((eax & 0xffu)) & 0xffu);
    /* 6e4ee0: jmp 0x6e4f17 */
    goto L_6e4f17;
L_6e4ee2:
    /* 6e4ee2: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4ee6: movsx eax, cl */
    eax = (uint32_t)(int32_t)(int8_t)((ecx & 0xffu));
    /* 6e4ee9: fmul qword ptr [0x96d1e0] */
    ad = (uint32_t)(0x96d1e0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4eef: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e4ef6: fsub qword ptr [0x9688a0] */
    ad = (uint32_t)(0x9688a0u);
    x0 = x0 - rdf64(M, ad);
    /* 6e4efc: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e4f03: fcomp st(1) */
    fcmp(&fsw, x1, x0);
    (void)0;
    /* 6e4f05: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e4f07: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4f0a: je 0x6e4f15 */
    if (cc_e(F)) goto L_6e4f15;
L_6e4f0c:
    /* 6e4f0c: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4f11u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4f11: mov cl, al */
    ecx = (ecx & 0xffffff00u) | (((eax & 0xffu)) & 0xffu);
    /* 6e4f13: jmp 0x6e4f17 */
    goto L_6e4f17;
L_6e4f15:
    /* 6e4f15: fstp st(0) */
    x0 = x0; (void)0;
L_6e4f17:
    /* 6e4f17: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
    /* 6e4f1b: mov al, byte ptr [edx + 0x22] */
    ad = (uint32_t)(edx + 0x22u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e4f1e: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e4f20: je 0x6e4f47 */
    if (cc_e(F)) goto L_6e4f47;
L_6e4f22:
    /* 6e4f22: and eax, 0xff */
    t0 = eax; t1 = 0xffu;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e4f27: mov edi, eax */
    edi = eax;
    /* 6e4f29: imul edi, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edi) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edi = t2;
    /* 6e4f2c: mov eax, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    eax = R32(ad);
    /* 6e4f2f: movsx eax, word ptr [eax + 0x8e] */
    ad = (uint32_t)(eax + 0x8eu);
    eax = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e4f36: add edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e4f38: cmp edi, 0x1388 */
    t0 = edi; t1 = 0x1388u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e4f3e: jle 0x6e4f47 */
    if (cc_le(F)) goto L_6e4f47;
L_6e4f40:
    /* 6e4f40: cmp cl, 5 */
    t0 = (ecx & 0xffu); t1 = 0x5u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4f43: jg 0x6e4f47 */
    if (!cc_le(F)) goto L_6e4f47;
L_6e4f45:
    /* 6e4f45: mov cl, 5 */
    ecx = (ecx & 0xffffff00u) | ((0x5u) & 0xffu);
L_6e4f47:
    /* 6e4f47: movsx eax, cl */
    eax = (uint32_t)(int32_t)(int8_t)((ecx & 0xffu));
    /* 6e4f4a: cmp eax, 9 */
    t0 = eax; t1 = 0x9u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e4f4d: ja 0x6e50ad */
    if (!cc_be(F)) goto L_6e50ad;
L_6e4f53:
    /* 6e4f53: jmp dword ptr [eax*4 + 0x6e62d8] */
    ad = (uint32_t)(eax * 4u + 0x6e62d8u);
    switch (R32(ad)) {
    case 0x6e4f5au: goto L_6e4f5a;
    case 0x6e4f8fu: goto L_6e4f8f;
    case 0x6e4fb0u: goto L_6e4fb0;
    case 0x6e4fd1u: goto L_6e4fd1;
    case 0x6e4ff2u: goto L_6e4ff2;
    case 0x6e5013u: goto L_6e5013;
    case 0x6e5031u: goto L_6e5031;
    case 0x6e504fu: goto L_6e504f;
    case 0x6e506du: goto L_6e506d;
    case 0x6e508bu: goto L_6e508b;
    default: native_fatal(0x6e4f53u, "a bad jump");
    }
L_6e4f5a:
    /* 6e4f5a: mov ecx, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    ecx = R32(ad);
    /* 6e4f5d: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4f61: cmp byte ptr [ecx + 0x76], 0xe */
    ad = (uint32_t)(ecx + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4f65: jne 0x6e4f7b */
    if (!cc_e(F)) goto L_6e4f7b;
L_6e4f67:
    /* 6e4f67: fmul qword ptr [0x96d5c8] */
    ad = (uint32_t)(0x96d5c8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4f6d: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4f72u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4f72: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4f76: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e4f7b:
    /* 6e4f7b: fmul qword ptr [0x968e50] */
    ad = (uint32_t)(0x968e50u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4f81: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4f86u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4f86: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4f8a: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e4f8f:
    /* 6e4f8f: mov edx, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    edx = R32(ad);
    /* 6e4f92: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4f96: cmp byte ptr [edx + 0x76], 0xe */
    ad = (uint32_t)(edx + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4f9a: jne 0x6e4f67 */
    if (!cc_e(F)) goto L_6e4f67;
L_6e4f9c:
    /* 6e4f9c: fmul qword ptr [0x96d5c0] */
    ad = (uint32_t)(0x96d5c0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4fa2: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4fa7u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4fa7: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4fab: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e4fb0:
    /* 6e4fb0: mov eax, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    eax = R32(ad);
    /* 6e4fb3: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4fb7: cmp byte ptr [eax + 0x76], 0xe */
    ad = (uint32_t)(eax + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4fbb: jne 0x6e4f9c */
    if (!cc_e(F)) goto L_6e4f9c;
L_6e4fbd:
    /* 6e4fbd: fmul qword ptr [0x96d5b8] */
    ad = (uint32_t)(0x96d5b8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4fc3: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4fc8u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4fc8: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4fcc: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e4fd1:
    /* 6e4fd1: mov ecx, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    ecx = R32(ad);
    /* 6e4fd4: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4fd8: cmp byte ptr [ecx + 0x76], 0xe */
    ad = (uint32_t)(ecx + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4fdc: jne 0x6e4fbd */
    if (!cc_e(F)) goto L_6e4fbd;
L_6e4fde:
    /* 6e4fde: fmul qword ptr [0x96d5b0] */
    ad = (uint32_t)(0x96d5b0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e4fe4: call 0x945640 */
    esp -= 4; W32(esp, 0x6e4fe9u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e4fe9: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e4fed: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e4ff2:
    /* 6e4ff2: mov edx, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    edx = R32(ad);
    /* 6e4ff5: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e4ff9: cmp byte ptr [edx + 0x76], 0xe */
    ad = (uint32_t)(edx + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e4ffd: jne 0x6e4fde */
    if (!cc_e(F)) goto L_6e4fde;
L_6e4fff:
    /* 6e4fff: fmul qword ptr [0x96d5a8] */
    ad = (uint32_t)(0x96d5a8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5005: call 0x945640 */
    esp -= 4; W32(esp, 0x6e500au); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e500a: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e500e: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e5013:
    /* 6e5013: mov eax, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    eax = R32(ad);
    /* 6e5016: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e501a: cmp byte ptr [eax + 0x76], 0xe */
    ad = (uint32_t)(eax + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e501e: jne 0x6e4fff */
    if (!cc_e(F)) goto L_6e4fff;
L_6e5020:
    /* 6e5020: fmul qword ptr [0x96d5a0] */
    ad = (uint32_t)(0x96d5a0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5026: call 0x945640 */
    esp -= 4; W32(esp, 0x6e502bu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e502b: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e502f: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e5031:
    /* 6e5031: mov ecx, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    ecx = R32(ad);
    /* 6e5034: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5038: cmp byte ptr [ecx + 0x76], 0xe */
    ad = (uint32_t)(ecx + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e503c: jne 0x6e5020 */
    if (!cc_e(F)) goto L_6e5020;
L_6e503e:
    /* 6e503e: fmul qword ptr [0x96d598] */
    ad = (uint32_t)(0x96d598u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5044: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5049u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5049: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e504d: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e504f:
    /* 6e504f: mov edx, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    edx = R32(ad);
    /* 6e5052: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5056: cmp byte ptr [edx + 0x76], 0xe */
    ad = (uint32_t)(edx + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e505a: jne 0x6e503e */
    if (!cc_e(F)) goto L_6e503e;
L_6e505c:
    /* 6e505c: fmul qword ptr [0x96d590] */
    ad = (uint32_t)(0x96d590u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5062: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5067u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5067: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e506b: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e506d:
    /* 6e506d: mov eax, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    eax = R32(ad);
    /* 6e5070: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5074: cmp byte ptr [eax + 0x76], 0xe */
    ad = (uint32_t)(eax + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e5078: jne 0x6e505c */
    if (!cc_e(F)) goto L_6e505c;
L_6e507a:
    /* 6e507a: fmul qword ptr [0x96d588] */
    ad = (uint32_t)(0x96d588u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5080: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5085u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5085: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e5089: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e508b:
    /* 6e508b: mov ecx, dword ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    ecx = R32(ad);
    /* 6e508e: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5092: cmp byte ptr [ecx + 0x76], 0xe */
    ad = (uint32_t)(ecx + 0x76u);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e5096: jne 0x6e507a */
    if (!cc_e(F)) goto L_6e507a;
L_6e5098:
    /* 6e5098: fmul qword ptr [0x96a6a8] */
    ad = (uint32_t)(0x96a6a8u);
    x0 = x0 * rdf64(M, ad);
    /* 6e509e: call 0x945640 */
    esp -= 4; W32(esp, 0x6e50a3u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e50a3: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e50a7: jmp 0x6e50ad */
    goto L_6e50ad;
L_6e50a9:
    /* 6e50a9: mov bl, byte ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
L_6e50ad:
    /* 6e50ad: mov eax, dword ptr [esp + 0x40] */
    ad = (uint32_t)(esp + 0x40u);
    eax = R32(ad);
    /* 6e50b1: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e50b3: jne 0x6e526f */
    if (!cc_e(F)) goto L_6e526f;
L_6e50b9:
    /* 6e50b9: mov ebx, dword ptr [esp + 0x6c] */
    ad = (uint32_t)(esp + 0x6cu);
    ebx = R32(ad);
    /* 6e50bd: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e50bf: je 0x6e5114 */
    if (cc_e(F)) goto L_6e5114;
L_6e50c1:
    /* 6e50c1: cmp byte ptr [ebx + 0x19], 0xfe */
    ad = (uint32_t)(ebx + 0x19u);
    t0 = R8(ad); t1 = 0xfeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e50c5: jne 0x6e50d4 */
    if (!cc_e(F)) goto L_6e50d4;
L_6e50c7:
    /* 6e50c7: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e50c8: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e50c9: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e50ca: mov eax, 0xfff0bdc0 */
    eax = 0xfff0bdc0u;
    /* 6e50cf: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e50d0: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e50d3: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e50d4:
    /* 6e50d4: fld dword ptr [ebx + 0x59] */
    ad = (uint32_t)(ebx + 0x59u);
    x0 = (rdf32(M, ad));
    /* 6e50d7: fadd st(0), st(0) */
    x0 = x0 + x0;
    /* 6e50d9: fadd dword ptr [ebx + 0x4d] */
    ad = (uint32_t)(ebx + 0x4du);
    x0 = x0 + rdf32(M, ad);
    /* 6e50dc: call 0x945640 */
    esp -= 4; W32(esp, 0x6e50e1u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e50e1: mov edx, dword ptr [ebx + 0x19e] */
    ad = (uint32_t)(ebx + 0x19eu);
    edx = R32(ad);
    /* 6e50e7: movsx edi, ax */
    edi = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e50ea: cmp word ptr [edx + 0x8ed4], 0x1ef */
    ad = (uint32_t)(edx + 0x8ed4u);
    t0 = R16(ad); t1 = 0x1efu;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e50f3: mov dword ptr [esp + 0x98], edi */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edi);
    /* 6e50fa: jne 0x6e5120 */
    if (!cc_e(F)) goto L_6e5120;
L_6e50fc:
    /* 6e50fc: lea eax, [edi + 0x5dc] */
    eax = (uint32_t)(edi + 0x5dcu);
    /* 6e5102: cmp eax, 0x2710 */
    t0 = eax; t1 = 0x2710u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5107: jle 0x6e5110 */
    if (cc_le(F)) goto L_6e5110;
L_6e5109:
    /* 6e5109: mov edi, 0x2710 */
    edi = 0x2710u;
    /* 6e510e: jmp 0x6e5119 */
    goto L_6e5119;
L_6e5110:
    /* 6e5110: mov edi, eax */
    edi = eax;
    /* 6e5112: jmp 0x6e5119 */
    goto L_6e5119;
L_6e5114:
    /* 6e5114: movsx edi, word ptr [esp + 0x44] */
    ad = (uint32_t)(esp + 0x44u);
    edi = (uint32_t)(int32_t)(int16_t)(R16(ad));
L_6e5119:
    /* 6e5119: mov dword ptr [esp + 0x98], edi */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edi);
L_6e5120:
    /* 6e5120: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e5124: mov ebx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebx = R32(ad);
    /* 6e5128: test eax, 0x200000 */
    t0 = eax; t1 = 0x200000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e512d: jne 0x6e5164 */
    if (!cc_e(F)) goto L_6e5164;
L_6e512f:
    /* 6e512f: mov eax, dword ptr [ebx] */
    ad = (uint32_t)(ebx);
    eax = R32(ad);
    /* 6e5131: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e5137: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e5138: call 0x62c3d0 */
    esp -= 4; W32(esp, 0x6e513du); X87_OUT(0); SYNC(); f_0062c3d0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e513d: cmp ax, 0x3e8 */
    t0 = (eax & 0xffffu); t1 = 0x3e8u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e5141: jle 0x6e5164 */
    if (cc_le(F)) goto L_6e5164;
L_6e5143:
    /* 6e5143: mov ecx, dword ptr [ebx] */
    ad = (uint32_t)(ebx);
    ecx = R32(ad);
    /* 6e5145: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e5146: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e514c: call 0x62c3d0 */
    esp -= 4; W32(esp, 0x6e5151u); X87_OUT(0); SYNC(); f_0062c3d0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5151: movsx edx, ax */
    edx = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e5154: mov eax, 0x1f4 */
    eax = 0x1f4u;
    /* 6e5159: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e515b: add edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e515d: mov dword ptr [esp + 0x98], edi */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edi);
L_6e5164:
    /* 6e5164: cmp edi, 0x1676 */
    t0 = edi; t1 = 0x1676u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e516a: jge 0x6e5196 */
    if (!cc_l(F)) goto L_6e5196;
L_6e516c:
    /* 6e516c: mov eax, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    eax = R32(ad);
    /* 6e5170: cmp edi, 0xdac */
    t0 = edi; t1 = 0xdacu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5176: lea eax, [eax + eax*4 - 0x4e2] */
    eax = (uint32_t)(eax + eax * 4u + 0xfffffb1eu);
    /* 6e517d: lea ecx, [eax + eax*4] */
    ecx = (uint32_t)(eax + eax * 4u);
    /* 6e5180: lea eax, [edi + ecx*4] */
    eax = (uint32_t)(edi + ecx * 4u);
    /* 6e5183: jge 0x6e62cd */
    if (!cc_l(F)) goto L_6e62cd;
L_6e5189:
    /* 6e5189: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e518a: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e518b: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e518c: sub eax, 0x7a120 */
    t0 = eax; t1 = 0x7a120u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5191: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e5192: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e5195: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e5196:
    /* 6e5196: mov edx, dword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    edx = R32(ad);
    /* 6e519d: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e519f: mov eax, edx */
    eax = edx;
    /* 6e51a1: and eax, 0x8000 */
    t0 = eax; t1 = 0x8000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e51a6: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e51a8: jne 0x6e51c2 */
    if (!cc_e(F)) goto L_6e51c2;
L_6e51aa:
    /* 6e51aa: and edx, 0x2000 */
    t0 = edx; t1 = 0x2000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e51b0: mov eax, edx */
    eax = edx;
    /* 6e51b2: or eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 | t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e51b4: je 0x6e51e3 */
    if (cc_e(F)) goto L_6e51e3;
L_6e51b6:
    /* 6e51b6: mov eax, dword ptr [esp + 0x94] */
    ad = (uint32_t)(esp + 0x94u);
    eax = R32(ad);
    /* 6e51bd: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e51c0: je 0x6e51e3 */
    if (cc_e(F)) goto L_6e51e3;
L_6e51c2:
    /* 6e51c2: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e51c9: fld st(0) */
    d0 = x0; x1 = (d0);
    /* 6e51cb: fmul qword ptr [0x96a5c0] */
    ad = (uint32_t)(0x96a5c0u);
    x1 = x1 * rdf64(M, ad);
    /* 6e51d1: fmul st(1) */
    x1 = x1 * x0;
    /* 6e51d3: call 0x945640 */
    esp -= 4; W32(esp, 0x6e51d8u); { int64_t v_ = n_ftol64(x1); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e51d8: mov edi, eax */
    edi = eax;
    /* 6e51da: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e51dc: mov dword ptr [esp + 0x98], edi */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edi);
L_6e51e3:
    /* 6e51e3: cmp edi, 0x2328 */
    t0 = edi; t1 = 0x2328u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e51e9: jge 0x6e5210 */
    if (!cc_l(F)) goto L_6e5210;
L_6e51eb:
    /* 6e51eb: lea ecx, [edi + edi*2] */
    ecx = (uint32_t)(edi + edi * 2u);
    /* 6e51ee: mov eax, 0x51eb851f */
    eax = 0x51eb851fu;
    /* 6e51f3: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e51f5: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e51f9: sar edx, 5 */
    t1 = 5u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e51fc: mov eax, edx */
    eax = edx;
    /* 6e51fe: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5201: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5203: lea edx, [ecx + edx - 0x118] */
    edx = (uint32_t)(ecx + edx + 0xfffffee8u);
    /* 6e520a: mov dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edx);
    /* 6e520e: jmp 0x6e5232 */
    goto L_6e5232;
L_6e5210:
    /* 6e5210: mov ecx, 0x2710 */
    ecx = 0x2710u;
    /* 6e5215: mov eax, 0xae147ae1 */
    eax = 0xae147ae1u;
    /* 6e521a: sub ecx, edi */
    t0 = ecx; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e521c: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e521e: sar edx, 5 */
    t1 = 5u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5221: mov eax, edx */
    eax = edx;
    /* 6e5223: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5226: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5228: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e522c: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e522e: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e5232:
    /* 6e5232: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e5238: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e5239: call 0x62ed70 */
    esp -= 4; W32(esp, 0x6e523eu); X87_OUT(0); SYNC(); eax = c_0062ed70(esp, R32(esp), ecx, R32(esp + 4u)); ecx = cpu.ecx; edx = cpu.edx; esp += 8u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e523e: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5240: je 0x6e526b */
    if (cc_e(F)) goto L_6e526b;
L_6e5242:
    /* 6e5242: mov ax, word ptr [eax + 0x28] */
    ad = (uint32_t)(eax + 0x28u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e5246: cmp ax, 0xa */
    t0 = (eax & 0xffffu); t1 = 0xau;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e524a: movsx ecx, ax */
    ecx = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e524d: jg 0x6e525a */
    if (!cc_le(F)) goto L_6e525a;
L_6e524f:
    /* 6e524f: mov edx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edx = R32(ad);
    /* 6e5253: neg ecx */
    t1 = ecx; t2 = 0u - t1;
    SETF(K_SUB | SZ4, 0, t1, t2, 0);
    ecx = t2;
    /* 6e5255: lea eax, [edx + ecx*2] */
    eax = (uint32_t)(edx + ecx * 2u);
    /* 6e5258: jmp 0x6e5267 */
    goto L_6e5267;
L_6e525a:
    /* 6e525a: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e525e: mov edx, 0xffffffec */
    edx = 0xffffffecu;
    /* 6e5263: sub edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5265: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
L_6e5267:
    /* 6e5267: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e526b:
    /* 6e526b: mov bl, byte ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
L_6e526f:
    /* 6e526f: test dword ptr [esp + 0x74], 0x200000 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R32(ad); t1 = 0x200000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5277: je 0x6e52ca */
    if (cc_e(F)) goto L_6e52ca;
L_6e5279:
    /* 6e5279: movsx edi, word ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    edi = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e527e: cmp edi, 0x63 */
    t0 = edi; t1 = 0x63u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5281: mov dword ptr [esp + 0x98], edi */
    ad = (uint32_t)(esp + 0x98u);
    W32(ad, edi);
    /* 6e5288: jl 0x6e52b9 */
    if (cc_l(F)) goto L_6e52b9;
L_6e528a:
    /* 6e528a: cmp byte ptr [esi + 0x3c], 0xe */
    ad = (uint32_t)(esi + 0x3cu);
    t0 = R8(ad); t1 = 0xeu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e528e: jle 0x6e52b9 */
    if (cc_le(F)) goto L_6e52b9;
L_6e5290:
    /* 6e5290: cmp byte ptr [esi + 0x2d], 8 */
    ad = (uint32_t)(esi + 0x2du);
    t0 = R8(ad); t1 = 0x8u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e5294: jge 0x6e52b9 */
    if (!cc_l(F)) goto L_6e52b9;
L_6e5296:
    /* 6e5296: mov eax, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    eax = R32(ad);
    /* 6e529a: mov ecx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    ecx = R32(ad);
    /* 6e529c: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e529d: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e52a3: call 0x62c3d0 */
    esp -= 4; W32(esp, 0x6e52a8u); X87_OUT(0); SYNC(); f_0062c3d0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e52a8: cmp ax, 0x1f4 */
    t0 = (eax & 0xffffu); t1 = 0x1f4u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e52ac: jge 0x6e52b9 */
    if (!cc_l(F)) goto L_6e52b9;
L_6e52ae:
    /* 6e52ae: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e52b2: sub eax, 0xc8 */
    t0 = eax; t1 = 0xc8u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e52b7: jmp 0x6e52c6 */
    goto L_6e52c6;
L_6e52b9:
    /* 6e52b9: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e52bd: mov edx, 0x64 */
    edx = 0x64u;
    /* 6e52c2: sub edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e52c4: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
L_6e52c6:
    /* 6e52c6: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e52ca:
    /* 6e52ca: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e52ce: test ah, 0x10 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x10u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e52d1: je 0x6e5ae8 */
    if (cc_e(F)) goto L_6e5ae8;
L_6e52d7:
    /* 6e52d7: mov eax, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    eax = R32(ad);
    /* 6e52db: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e52dd: je 0x6e5ae8 */
    if (cc_e(F)) goto L_6e5ae8;
L_6e52e3:
    /* 6e52e3: mov eax, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    eax = R32(ad);
    /* 6e52e7: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e52e9: je 0x6e5ae8 */
    if (cc_e(F)) goto L_6e5ae8;
L_6e52ef:
    /* 6e52ef: cmp dword ptr [esp + 0x18], 0x64 */
    ad = (uint32_t)(esp + 0x18u);
    t0 = R32(ad); t1 = 0x64u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e52f4: jl 0x6e5ae8 */
    if (cc_l(F)) goto L_6e5ae8;
L_6e52fa:
    /* 6e52fa: mov ebp, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    ebp = R32(ad);
    /* 6e52fe: cmp bl, 0x17 */
    t0 = (ebx & 0xffu); t1 = 0x17u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e5301: jg 0x6e5327 */
    if (!cc_le(F)) goto L_6e5327;
L_6e5303:
    /* 6e5303: movsx eax, byte ptr [ebp + 0x22] */
    ad = (uint32_t)(ebp + 0x22u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5307: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e530a: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5311: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5318: fmul qword ptr [0x96a670] */
    ad = (uint32_t)(0x96a670u);
    x0 = x0 * rdf64(M, ad);
    /* 6e531e: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5323u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5323: add dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e5327:
    /* 6e5327: mov edi, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    edi = R32(ad);
    /* 6e532b: mov ebx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebx = R32(ad);
    /* 6e532f: push edi */
    t0 = edi; esp -= 4; W32(esp, t0);
    /* 6e5330: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e5331: call 0x547d30 */
    esp -= 4; W32(esp, 0x6e5336u); X87_OUT(0); SYNC(); f_00547d30(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5336: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e5339: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e533b: je 0x6e537c */
    if (cc_e(F)) goto L_6e537c;
L_6e533d:
    /* 6e533d: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e5341: add ecx, -0xa */
    t0 = ecx; t1 = 0xfffffff6u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5344: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e534b: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5352: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e5356: fmul qword ptr [0x969040] */
    ad = (uint32_t)(0x969040u);
    x1 = x1 * rdf64(M, ad);
    /* 6e535c: fstp qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e5363: fcom qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e536a: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e536c: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e536f: jne 0x6e53c7 */
    if (!cc_e(F)) goto L_6e53c7;
L_6e5371:
    /* 6e5371: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e5373: fld qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    x0 = (rdf64(M, ad));
    /* 6e537a: jmp 0x6e53c7 */
    goto L_6e53c7;
L_6e537c:
    /* 6e537c: push edi */
    t0 = edi; esp -= 4; W32(esp, t0);
    /* 6e537d: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e537e: call 0x547d60 */
    esp -= 4; W32(esp, 0x6e5383u); X87_OUT(0); SYNC(); f_00547d60(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5383: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e5386: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5388: je 0x6e53d0 */
    if (cc_e(F)) goto L_6e53d0;
L_6e538a:
    /* 6e538a: mov edx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    edx = R32(ad);
    /* 6e538e: add edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5391: mov dword ptr [esp + 0x90], edx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, edx);
    /* 6e5398: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e539f: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e53a3: fmul qword ptr [0x9689c0] */
    ad = (uint32_t)(0x9689c0u);
    x1 = x1 * rdf64(M, ad);
    /* 6e53a9: fstp qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e53b0: fcom qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e53b7: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e53b9: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e53bc: je 0x6e53c7 */
    if (cc_e(F)) goto L_6e53c7;
L_6e53be:
    /* 6e53be: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e53c0: fld qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    x0 = (rdf64(M, ad));
L_6e53c7:
    /* 6e53c7: call 0x945640 */
    esp -= 4; W32(esp, 0x6e53ccu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e53cc: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e53d0:
    /* 6e53d0: mov edi, dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    edi = R32(ad);
    /* 6e53d7: push edi */
    t0 = edi; esp -= 4; W32(esp, t0);
    /* 6e53d8: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e53d9: call 0x547840 */
    esp -= 4; W32(esp, 0x6e53deu); X87_OUT(0); SYNC(); f_00547840(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e53de: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e53e1: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e53e3: je 0x6e53ee */
    if (cc_e(F)) goto L_6e53ee;
L_6e53e5:
    /* 6e53e5: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e53e9: sub eax, 0x32 */
    t0 = eax; t1 = 0x32u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e53ec: jmp 0x6e543e */
    goto L_6e543e;
L_6e53ee:
    /* 6e53ee: push edi */
    t0 = edi; esp -= 4; W32(esp, t0);
    /* 6e53ef: push ebx */
    t0 = ebx; esp -= 4; W32(esp, t0);
    /* 6e53f0: call 0x547810 */
    esp -= 4; W32(esp, 0x6e53f5u); X87_OUT(0); SYNC(); f_00547810(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e53f5: add esp, 8 */
    t0 = esp; t1 = 0x8u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e53f8: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e53fa: je 0x6e5442 */
    if (cc_e(F)) goto L_6e5442;
L_6e53fc:
    /* 6e53fc: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5400: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e5404: add eax, 0x14 */
    t0 = eax; t1 = 0x14u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5407: fmul qword ptr [0x968928] */
    ad = (uint32_t)(0x968928u);
    x0 = x0 * rdf64(M, ad);
    /* 6e540d: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5414: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e541b: fstp qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e5422: fcom qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e5429: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e542b: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e542e: je 0x6e5439 */
    if (cc_e(F)) goto L_6e5439;
L_6e5430:
    /* 6e5430: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e5432: fld qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    x0 = (rdf64(M, ad));
L_6e5439:
    /* 6e5439: call 0x945640 */
    esp -= 4; W32(esp, 0x6e543eu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
L_6e543e:
    /* 6e543e: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e5442:
    /* 6e5442: movsx eax, byte ptr [esi + 0x44] */
    ad = (uint32_t)(esi + 0x44u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5446: movsx edi, byte ptr [ebp + 0x14] */
    ad = (uint32_t)(ebp + 0x14u);
    edi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e544a: mov dword ptr [esp + 0x80], eax */
    ad = (uint32_t)(esp + 0x80u);
    W32(ad, eax);
    /* 6e5451: add eax, -0xa */
    t0 = eax; t1 = 0xfffffff6u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5454: mov ecx, edi */
    ecx = edi;
    /* 6e5456: mov dword ptr [esp + 0x84], eax */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, eax);
    /* 6e545d: imul ecx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(ecx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    ecx = t2;
    /* 6e5460: mov eax, 0x55555556 */
    eax = 0x55555556u;
    /* 6e5465: imul ecx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ecx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5467: mov ecx, edx */
    ecx = edx;
    /* 6e5469: shr ecx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ecx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e546c: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e546e: cmp edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5471: mov ecx, edx */
    ecx = edx;
    /* 6e5473: jl 0x6e547a */
    if (cc_l(F)) goto L_6e547a;
L_6e5475:
    /* 6e5475: mov ecx, 0xa */
    ecx = 0xau;
L_6e547a:
    /* 6e547a: movsx edx, byte ptr [ebx + 0x5b] */
    ad = (uint32_t)(ebx + 0x5bu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e547e: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5481: mov eax, 0x55555556 */
    eax = 0x55555556u;
    /* 6e5486: imul edx, edi */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(edi));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5489: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e548b: mov eax, edx */
    eax = edx;
    /* 6e548d: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5490: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5492: cmp edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5495: jl 0x6e549c */
    if (cc_l(F)) goto L_6e549c;
L_6e5497:
    /* 6e5497: mov edx, 0xa */
    edx = 0xau;
L_6e549c:
    /* 6e549c: mov eax, dword ptr [esp + 0x2c] */
    ad = (uint32_t)(esp + 0x2cu);
    eax = R32(ad);
    /* 6e54a0: add ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e54a2: movsx edx, byte ptr [ebx + 0x59] */
    ad = (uint32_t)(ebx + 0x59u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e54a6: movsx eax, byte ptr [eax + 0x59] */
    ad = (uint32_t)(eax + 0x59u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e54aa: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e54ad: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e54b0: mov eax, 0x55555556 */
    eax = 0x55555556u;
    /* 6e54b5: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e54b7: mov eax, edx */
    eax = edx;
    /* 6e54b9: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e54bc: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e54be: cmp edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e54c1: jl 0x6e54c8 */
    if (cc_l(F)) goto L_6e54c8;
L_6e54c3:
    /* 6e54c3: mov edx, 0xa */
    edx = 0xau;
L_6e54c8:
    /* 6e54c8: mov al, byte ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e54cc: add ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e54ce: test al, 1 */
    t0 = (eax & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e54d0: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e54d7: jne 0x6e5a6a */
    if (!cc_e(F)) goto L_6e5a6a;
L_6e54dd:
    /* 6e54dd: mov eax, dword ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    eax = R32(ad);
    /* 6e54e1: test al, 0x80 */
    t0 = (eax & 0xffu); t1 = 0x80u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e54e3: jne 0x6e54f6 */
    if (!cc_e(F)) goto L_6e54f6;
L_6e54e5:
    /* 6e54e5: and eax, 0x800 */
    t0 = eax; t1 = 0x800u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e54ea: test ax, ax */
    t0 = (eax & 0xffffu); t1 = (eax & 0xffffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ2, 0, 0, t2, 0);
    /* 6e54ed: jne 0x6e54f6 */
    if (!cc_e(F)) goto L_6e54f6;
L_6e54ef:
    /* 6e54ef: mov ebx, 1 */
    ebx = 0x1u;
    /* 6e54f4: jmp 0x6e54f8 */
    goto L_6e54f8;
L_6e54f6:
    /* 6e54f6: xor ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ebx = t2;
L_6e54f8:
    /* 6e54f8: mov al, byte ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e54fc: test al, 6 */
    t0 = (eax & 0xffu); t1 = 0x6u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e54fe: jne 0x6e598a */
    if (!cc_e(F)) goto L_6e598a;
L_6e5504:
    /* 6e5504: test al, 8 */
    t0 = (eax & 0xffu); t1 = 0x8u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e5506: je 0x6e55fa */
    if (cc_e(F)) goto L_6e55fa;
L_6e550c:
    /* 6e550c: movsx edx, byte ptr [ebp + 0x1a] */
    ad = (uint32_t)(ebp + 0x1au);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5510: movsx eax, byte ptr [esi + 0x32] */
    ad = (uint32_t)(esi + 0x32u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5514: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5517: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e551c: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e551e: movsx eax, byte ptr [esi + 0x28] */
    ad = (uint32_t)(esi + 0x28u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5522: mov edi, edx */
    edi = edx;
    /* 6e5524: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5527: sar edi, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e552a: mov edx, edi */
    edx = edi;
    /* 6e552c: shr edx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e552f: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5531: movsx edx, byte ptr [ebp + 0xe] */
    ad = (uint32_t)(ebp + 0xeu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5535: imul eax, edx */
    q0 = (uint64_t)((int64_t)(int32_t)(eax) * (int64_t)(int32_t)(edx));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    eax = t2;
    /* 6e5538: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e5539: and edx, 7 */
    t0 = edx; t1 = 0x7u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e553c: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e553e: movsx edx, byte ptr [esi + 0x26] */
    ad = (uint32_t)(esi + 0x26u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5542: sar eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5545: add edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5547: movsx eax, byte ptr [ebp + 0xe] */
    ad = (uint32_t)(ebp + 0xeu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e554b: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e554e: mov eax, 0x64d319ff */
    eax = 0x64d319ffu;
    /* 6e5553: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5555: sar edx, 7 */
    t1 = 7u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5558: mov eax, edx */
    eax = edx;
    /* 6e555a: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e555c: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e555f: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5561: movsx edx, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5565: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e556c: movsx eax, byte ptr [ebp + 0xe] */
    ad = (uint32_t)(ebp + 0xeu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5570: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5573: mov eax, 0x1b4e81b5 */
    eax = 0x1b4e81b5u;
    /* 6e5578: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e557a: mov eax, dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    eax = R32(ad);
    /* 6e5581: sar edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5584: mov edi, edx */
    edi = edx;
    /* 6e5586: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5588: shr edi, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edi;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e558b: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e558d: mov eax, 0x2aaaaaab */
    eax = 0x2aaaaaabu;
    /* 6e5592: movsx edx, byte ptr [ebp + 0x1f] */
    ad = (uint32_t)(ebp + 0x1fu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5596: imul edx, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(R32(ad)));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e559e: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e55a0: mov ebp, edx */
    ebp = edx;
    /* 6e55a2: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e55a4: movsx edi, byte ptr [esi + 0x27] */
    ad = (uint32_t)(esi + 0x27u);
    edi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e55a8: shr ebp, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ebp;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ebp = t2;
    }
    /* 6e55ab: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e55b0: add ebp, edx */
    t0 = ebp; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e55b2: imul edi */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edi);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e55b4: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e55b6: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e55b9: mov eax, edx */
    eax = edx;
    /* 6e55bb: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e55be: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e55c0: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e55c2: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e55c4: lea ecx, [edx + ebp - 0xa] */
    ecx = (uint32_t)(edx + ebp + 0xfffffff6u);
    /* 6e55c8: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e55cf: je 0x6e5a6a */
    if (cc_e(F)) goto L_6e5a6a;
L_6e55d5:
    /* 6e55d5: movsx edi, byte ptr [esi + 0x3e] */
    ad = (uint32_t)(esi + 0x3eu);
    edi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e55d9: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e55de: imul edi */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edi);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e55e0: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e55e2: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e55e5: mov eax, edx */
    eax = edx;
    /* 6e55e7: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e55ea: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e55ec: mov eax, dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    eax = R32(ad);
    /* 6e55f3: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e55f5: jmp 0x6e5a5f */
    goto L_6e5a5f;
L_6e55fa:
    /* 6e55fa: test al, 0x10 */
    t0 = (eax & 0xffu); t1 = 0x10u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e55fc: je 0x6e570f */
    if (cc_e(F)) goto L_6e570f;
L_6e5602:
    /* 6e5602: mov edx, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    edx = R32(ad);
    /* 6e5606: movsx eax, byte ptr [esi + 0x32] */
    ad = (uint32_t)(esi + 0x32u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e560a: movsx ebp, byte ptr [edx + 0x1a] */
    ad = (uint32_t)(edx + 0x1au);
    ebp = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e560e: imul ebp, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(ebp) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    ebp = t2;
    /* 6e5611: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e5616: imul ebp */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ebp);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5618: mov edi, edx */
    edi = edx;
    /* 6e561a: mov eax, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    eax = R32(ad);
    /* 6e561e: add edi, ebp */
    t0 = edi; t1 = ebp;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5620: sar edi, 5 */
    t1 = 5u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e5623: movsx ebp, byte ptr [eax + 0xe] */
    ad = (uint32_t)(eax + 0xeu);
    ebp = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5627: mov edx, edi */
    edx = edi;
    /* 6e5629: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e562e: shr edx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5631: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5633: movsx edx, byte ptr [esi + 0x28] */
    ad = (uint32_t)(esi + 0x28u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5637: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e563a: imul edx, ebp */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(ebp));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e563d: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e563f: sar edx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5641: mov eax, edx */
    eax = edx;
    /* 6e5643: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5645: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5648: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e564a: movsx edx, byte ptr [esi + 0x26] */
    ad = (uint32_t)(esi + 0x26u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e564e: imul edx, ebp */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(ebp));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5651: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5658: mov eax, 0x1b4e81b5 */
    eax = 0x1b4e81b5u;
    /* 6e565d: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e565f: mov eax, dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    eax = R32(ad);
    /* 6e5666: sar edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5669: mov edi, edx */
    edi = edx;
    /* 6e566b: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e566d: shr edi, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edi;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e5670: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5672: mov eax, 0x51eb851f */
    eax = 0x51eb851fu;
    /* 6e5677: movsx edx, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e567b: imul edx, ebp */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(ebp));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e567e: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5680: sar edx, 5 */
    t1 = 5u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5683: mov ebp, edx */
    ebp = edx;
    /* 6e5685: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5687: shr ebp, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ebp;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ebp = t2;
    }
    /* 6e568a: add ebp, edx */
    t0 = ebp; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e568c: mov edx, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    edx = R32(ad);
    /* 6e5690: mov eax, 0x2aaaaaab */
    eax = 0x2aaaaaabu;
    /* 6e5695: movsx edx, byte ptr [edx + 0x1f] */
    ad = (uint32_t)(edx + 0x1fu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5699: imul edx, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(R32(ad)));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e56a1: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e56a3: mov edi, edx */
    edi = edx;
    /* 6e56a5: add edx, ebp */
    t0 = edx; t1 = ebp;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e56a7: shr edi, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edi;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e56aa: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e56ac: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e56b1: movsx edx, byte ptr [esi + 0x27] */
    ad = (uint32_t)(esi + 0x27u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e56b5: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e56b7: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e56ba: mov eax, edx */
    eax = edx;
    /* 6e56bc: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e56bf: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e56c1: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e56c3: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e56c5: lea ecx, [edx + edi - 0xa] */
    ecx = (uint32_t)(edx + edi + 0xfffffff6u);
    /* 6e56c9: je 0x6e57ba */
    if (cc_e(F)) goto L_6e57ba;
L_6e56cf:
    /* 6e56cf: movsx ebx, byte ptr [esi + 0x3e] */
    ad = (uint32_t)(esi + 0x3eu);
    ebx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e56d3: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e56d8: imul ebx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ebx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e56da: mov edi, edx */
    edi = edx;
    /* 6e56dc: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e56e1: add edi, ebx */
    t0 = edi; t1 = ebx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e56e3: movsx ebx, byte ptr [esi + 0x37] */
    ad = (uint32_t)(esi + 0x37u);
    ebx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e56e7: sar edi, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e56ea: mov edx, edi */
    edx = edi;
    /* 6e56ec: shr edx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e56ef: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e56f1: imul ebx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ebx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e56f3: add edx, ebx */
    t0 = edx; t1 = ebx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e56f5: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e56f8: mov eax, edx */
    eax = edx;
    /* 6e56fa: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e56fd: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e56ff: mov eax, dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    eax = R32(ad);
    /* 6e5706: add eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5708: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e570a: jmp 0x6e5a5f */
    goto L_6e5a5f;
L_6e570f:
    /* 6e570f: test al, 0x20 */
    t0 = (eax & 0xffu); t1 = 0x20u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e5711: je 0x6e57fe */
    if (cc_e(F)) goto L_6e57fe;
L_6e5717:
    /* 6e5717: mov eax, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    eax = R32(ad);
    /* 6e571b: movsx ebp, byte ptr [eax + 0xe] */
    ad = (uint32_t)(eax + 0xeu);
    ebp = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e571f: movsx edx, byte ptr [eax + 0x1a] */
    ad = (uint32_t)(eax + 0x1au);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5723: movsx eax, byte ptr [esi + 0x32] */
    ad = (uint32_t)(esi + 0x32u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5727: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e572a: mov eax, 0x1b4e81b5 */
    eax = 0x1b4e81b5u;
    /* 6e572f: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5731: movsx eax, byte ptr [esi + 0x28] */
    ad = (uint32_t)(esi + 0x28u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5735: sub eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5738: mov edi, edx */
    edi = edx;
    /* 6e573a: imul eax, ebp */
    q0 = (uint64_t)((int64_t)(int32_t)(eax) * (int64_t)(int32_t)(ebp));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    eax = t2;
    /* 6e573d: sar edi, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e5740: mov edx, edi */
    edx = edi;
    /* 6e5742: shr edx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5745: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5747: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e5748: and edx, 3 */
    t0 = edx; t1 = 0x3u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e574b: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e574d: movsx edx, byte ptr [esi + 0x26] */
    ad = (uint32_t)(esi + 0x26u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5751: imul edx, ebp */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(ebp));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5754: sar eax, 2 */
    t1 = 2u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5757: add edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5759: mov eax, 0x1b4e81b5 */
    eax = 0x1b4e81b5u;
    /* 6e575e: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5760: sar edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5763: mov eax, edx */
    eax = edx;
    /* 6e5765: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5767: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e576a: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e576c: mov edx, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    edx = R32(ad);
    /* 6e5770: mov edi, eax */
    edi = eax;
    /* 6e5772: movsx eax, byte ptr [edx + 0x1f] */
    ad = (uint32_t)(edx + 0x1fu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5776: imul eax, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    q0 = (uint64_t)((int64_t)(int32_t)(eax) * (int64_t)(int32_t)(R32(ad)));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    eax = t2;
    /* 6e577e: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e577f: and edx, 7 */
    t0 = edx; t1 = 0x7u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e5782: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5784: sar eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5787: add edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5789: movsx eax, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e578d: imul ebp, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(ebp) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    ebp = t2;
    /* 6e5790: mov eax, 0x1b4e81b5 */
    eax = 0x1b4e81b5u;
    /* 6e5795: imul ebp */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ebp);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5797: movsx eax, byte ptr [esi + 0x27] */
    ad = (uint32_t)(esi + 0x27u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e579b: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e579e: mov ebp, edx */
    ebp = edx;
    /* 6e57a0: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e57a2: shr ebp, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ebp;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ebp = t2;
    }
    /* 6e57a5: add ebp, edx */
    t0 = ebp; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e57a7: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e57a8: and edx, 7 */
    t0 = edx; t1 = 0x7u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e57ab: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e57ad: sar eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e57b0: add eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e57b2: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e57b4: lea ecx, [eax + ebp - 0xa] */
    ecx = (uint32_t)(eax + ebp + 0xfffffff6u);
    /* 6e57b8: jne 0x6e57d8 */
    if (!cc_e(F)) goto L_6e57d8;
L_6e57ba:
    /* 6e57ba: movsx edi, byte ptr [esi + 0x23] */
    ad = (uint32_t)(esi + 0x23u);
    edi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e57be: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e57c3: imul edi */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edi);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e57c5: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e57c7: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e57ca: mov eax, edx */
    eax = edx;
    /* 6e57cc: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e57cf: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e57d1: add ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e57d3: jmp 0x6e5a63 */
    goto L_6e5a63;
L_6e57d8:
    /* 6e57d8: movsx edi, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    edi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e57dc: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e57e1: imul edi */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edi);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e57e3: movsx ebx, byte ptr [esi + 0x1a] */
    ad = (uint32_t)(esi + 0x1au);
    ebx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e57e7: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e57e9: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e57ec: mov eax, edx */
    eax = edx;
    /* 6e57ee: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e57f1: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e57f3: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e57f5: lea ecx, [edx + ebx - 0xf] */
    ecx = (uint32_t)(edx + ebx + 0xfffffff1u);
    /* 6e57f9: jmp 0x6e5a63 */
    goto L_6e5a63;
L_6e57fe:
    /* 6e57fe: test al, 0x40 */
    t0 = (eax & 0xffu); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e5800: je 0x6e5a6a */
    if (cc_e(F)) goto L_6e5a6a;
L_6e5806:
    /* 6e5806: movsx edx, byte ptr [esi + 0x26] */
    ad = (uint32_t)(esi + 0x26u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e580a: mov eax, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    eax = R32(ad);
    /* 6e580e: mov dword ptr [esp + 0x80], edx */
    ad = (uint32_t)(esp + 0x80u);
    W32(ad, edx);
    /* 6e5815: movsx ebp, byte ptr [eax + 0xe] */
    ad = (uint32_t)(eax + 0xeu);
    ebp = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5819: movsx edx, byte ptr [eax + 0x1a] */
    ad = (uint32_t)(eax + 0x1au);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e581d: movsx eax, byte ptr [esi + 0x32] */
    ad = (uint32_t)(esi + 0x32u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5821: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5824: mov eax, 0x51eb851f */
    eax = 0x51eb851fu;
    /* 6e5829: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e582b: mov edi, edx */
    edi = edx;
    /* 6e582d: mov eax, 0x55555556 */
    eax = 0x55555556u;
    /* 6e5832: sar edi, 7 */
    t1 = 7u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e5835: mov edx, edi */
    edx = edi;
    /* 6e5837: shr edx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e583a: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e583c: movsx edx, byte ptr [esi + 0x28] */
    ad = (uint32_t)(esi + 0x28u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5840: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5843: imul edx, ebp */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(ebp));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5846: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5848: mov eax, edx */
    eax = edx;
    /* 6e584a: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e584c: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e584f: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5851: movsx edx, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5855: imul edx, ebp */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(ebp));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5858: imul ebp, dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    q0 = (uint64_t)((int64_t)(int32_t)(ebp) * (int64_t)(int32_t)(R32(ad)));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    ebp = t2;
    /* 6e5860: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5867: mov eax, 0x51eb851f */
    eax = 0x51eb851fu;
    /* 6e586c: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e586e: mov eax, dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    eax = R32(ad);
    /* 6e5875: sar edx, 6 */
    t1 = 6u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5878: mov edi, edx */
    edi = edx;
    /* 6e587a: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e587c: shr edi, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edi;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e587f: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5881: mov edx, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    edx = R32(ad);
    /* 6e5885: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e588a: movsx edx, byte ptr [edx + 0x1f] */
    ad = (uint32_t)(edx + 0x1fu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e588e: imul edx, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(R32(ad)));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5896: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5898: mov eax, edi */
    eax = edi;
    /* 6e589a: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e589d: mov edi, edx */
    edi = edx;
    /* 6e589f: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e58a1: shr edi, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edi;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e58a4: mov eax, 0x5d9f7391 */
    eax = 0x5d9f7391u;
    /* 6e58a9: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e58ab: imul ebp */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ebp);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e58ad: sar edx, 6 */
    t1 = 6u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e58b0: mov ebp, edx */
    ebp = edx;
    /* 6e58b2: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e58b4: shr ebp, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = ebp;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ebp = t2;
    }
    /* 6e58b7: add ebp, edx */
    t0 = ebp; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e58b9: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e58be: movsx edx, byte ptr [esi + 0x27] */
    ad = (uint32_t)(esi + 0x27u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e58c2: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e58c4: sar edx, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e58c6: mov eax, edx */
    eax = edx;
    /* 6e58c8: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e58cb: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e58cd: add edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e58cf: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e58d1: lea ecx, [edx + ebp - 0xa] */
    ecx = (uint32_t)(edx + ebp + 0xfffffff6u);
    /* 6e58d5: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e58dc: je 0x6e5a6a */
    if (cc_e(F)) goto L_6e5a6a;
L_6e58e2:
    /* 6e58e2: movsx ebp, byte ptr [esi + 0x33] */
    ad = (uint32_t)(esi + 0x33u);
    ebp = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e58e6: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e58eb: imul ebp */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ebp);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e58ed: mov edi, edx */
    edi = edx;
    /* 6e58ef: mov eax, 0x88888889 */
    eax = 0x88888889u;
    /* 6e58f4: add edi, ebp */
    t0 = edi; t1 = ebp;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e58f6: movsx ebx, byte ptr [esi + 0x36] */
    ad = (uint32_t)(esi + 0x36u);
    ebx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e58fa: sar edi, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e58fd: mov edx, edi */
    edx = edi;
    /* 6e58ff: mov dword ptr [esp + 0x84], ebx */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, ebx);
    /* 6e5906: movsx ebp, byte ptr [esi + 0x27] */
    ad = (uint32_t)(esi + 0x27u);
    ebp = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e590a: shr edx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e590d: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e590f: movsx edx, byte ptr [esi + 0x40] */
    ad = (uint32_t)(esi + 0x40u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5913: add edx, ebx */
    t0 = edx; t1 = ebx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5915: mov dword ptr [esp + 0x90], edx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, edx);
    /* 6e591c: imul ebp */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)ebp);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e591e: add edx, ebp */
    t0 = edx; t1 = ebp;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5920: sar edx, 3 */
    t1 = 3u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5923: mov eax, edx */
    eax = edx;
    /* 6e5925: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5928: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e592a: mov eax, dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    eax = R32(ad);
    /* 6e5931: add eax, edi */
    t0 = eax; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5933: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5935: mov al, byte ptr [esi + 0x26] */
    ad = (uint32_t)(esi + 0x26u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e5938: cmp al, 0x1e */
    t0 = (eax & 0xffu); t1 = 0x1eu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e593a: lea ecx, [ecx + edx - 0x14] */
    ecx = (uint32_t)(ecx + edx + 0xffffffecu);
    /* 6e593e: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e5945: jle 0x6e5a6a */
    if (cc_le(F)) goto L_6e5a6a;
L_6e594b:
    /* 6e594b: cmp byte ptr [esi + 0x36], 0xf */
    ad = (uint32_t)(esi + 0x36u);
    t0 = R8(ad); t1 = 0xfu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e594f: jle 0x6e5a6a */
    if (cc_le(F)) goto L_6e5a6a;
L_6e5955:
    /* 6e5955: mov eax, 0x55555556 */
    eax = 0x55555556u;
    /* 6e595a: imul dword ptr [esp + 0x80] */
    ad = (uint32_t)(esp + 0x80u);
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)R32(ad));
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5961: movsx edi, byte ptr [esi + 0x1b] */
    ad = (uint32_t)(esi + 0x1bu);
    edi = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5965: mov eax, edx */
    eax = edx;
    /* 6e5967: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e596a: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e596c: mov eax, 0x57619f1 */
    eax = 0x57619f1u;
    /* 6e5971: imul edi, edx */
    q0 = (uint64_t)((int64_t)(int32_t)(edi) * (int64_t)(int32_t)(edx));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edi = t2;
    /* 6e5974: imul edi, ebx */
    q0 = (uint64_t)((int64_t)(int32_t)(edi) * (int64_t)(int32_t)(ebx));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edi = t2;
    /* 6e5977: imul edi */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edi);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5979: sar edx, 5 */
    t1 = 5u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e597c: mov eax, edx */
    eax = edx;
    /* 6e597e: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5981: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5983: add ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5985: jmp 0x6e5a63 */
    goto L_6e5a63;
L_6e598a:
    /* 6e598a: movsx edx, byte ptr [ebp + 0x1a] */
    ad = (uint32_t)(ebp + 0x1au);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e598e: movsx eax, byte ptr [esi + 0x32] */
    ad = (uint32_t)(esi + 0x32u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5992: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5995: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e599a: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e599c: mov edi, edx */
    edi = edx;
    /* 6e599e: sar edi, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e59a1: movsx eax, byte ptr [ebp + 0xe] */
    ad = (uint32_t)(ebp + 0xeu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e59a5: mov edx, edi */
    edx = edi;
    /* 6e59a7: shr edx, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edx;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e59aa: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e59ac: movsx edx, byte ptr [esi + 0x28] */
    ad = (uint32_t)(esi + 0x28u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e59b0: sub edx, 0xa */
    t0 = edx; t1 = 0xau;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e59b3: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e59b6: mov eax, 0x66666667 */
    eax = 0x66666667u;
    /* 6e59bb: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e59bd: sar edx, 2 */
    t1 = 2u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e59c0: mov eax, edx */
    eax = edx;
    /* 6e59c2: add edx, edi */
    t0 = edx; t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e59c4: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e59c7: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e59c9: movsx edx, byte ptr [esi + 0x26] */
    ad = (uint32_t)(esi + 0x26u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e59cd: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e59d4: movsx eax, byte ptr [ebp + 0xe] */
    ad = (uint32_t)(ebp + 0xeu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e59d8: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e59db: mov eax, 0x10624dd3 */
    eax = 0x10624dd3u;
    /* 6e59e0: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e59e2: mov eax, dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    eax = R32(ad);
    /* 6e59e9: sar edx, 5 */
    t1 = 5u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e59ec: mov edi, edx */
    edi = edx;
    /* 6e59ee: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e59f0: movsx eax, byte ptr [ebp + 0xe] */
    ad = (uint32_t)(ebp + 0xeu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e59f4: shr edi, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edi;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e59f7: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e59f9: movsx edx, byte ptr [esi + 0x27] */
    ad = (uint32_t)(esi + 0x27u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e59fd: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5a00: mov eax, 0x5d9f7391 */
    eax = 0x5d9f7391u;
    /* 6e5a05: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5a07: mov eax, edi */
    eax = edi;
    /* 6e5a09: sar edx, 7 */
    t1 = 7u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5a0c: mov edi, edx */
    edi = edx;
    /* 6e5a0e: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5a10: movsx eax, byte ptr [ebp + 0xe] */
    ad = (uint32_t)(ebp + 0xeu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5a14: shr edi, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edi;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e5a17: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5a19: movsx edx, byte ptr [esi + 0x43] */
    ad = (uint32_t)(esi + 0x43u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5a1d: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5a20: mov eax, 0x10624dd3 */
    eax = 0x10624dd3u;
    /* 6e5a25: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5a27: mov eax, edi */
    eax = edi;
    /* 6e5a29: sar edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5a2c: mov edi, edx */
    edi = edx;
    /* 6e5a2e: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5a30: movsx eax, byte ptr [ebp + 0x1f] */
    ad = (uint32_t)(ebp + 0x1fu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5a34: imul eax, dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    q0 = (uint64_t)((int64_t)(int32_t)(eax) * (int64_t)(int32_t)(R32(ad)));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    eax = t2;
    /* 6e5a3c: shr edi, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = edi;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e5a3f: add edi, edx */
    t0 = edi; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5a41: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e5a42: and edx, 7 */
    t0 = edx; t1 = 0x7u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edx = t2;
    /* 6e5a45: add eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5a47: sar eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5a4a: add eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5a4c: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5a4e: lea ecx, [eax + edi - 0xa] */
    ecx = (uint32_t)(eax + edi + 0xfffffff6u);
    /* 6e5a52: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e5a59: je 0x6e5a6a */
    if (cc_e(F)) goto L_6e5a6a;
L_6e5a5b:
    /* 6e5a5b: movsx edx, byte ptr [esi + 0x2e] */
    ad = (uint32_t)(esi + 0x2eu);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
L_6e5a5f:
    /* 6e5a5f: lea ecx, [ecx + edx - 0xf] */
    ecx = (uint32_t)(ecx + edx + 0xfffffff1u);
L_6e5a63:
    /* 6e5a63: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
L_6e5a6a:
    /* 6e5a6a: test byte ptr [esp + 0x24], 0x40 */
    ad = (uint32_t)(esp + 0x24u);
    t0 = R8(ad); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e5a6f: je 0x6e5aae */
    if (cc_e(F)) goto L_6e5aae;
L_6e5a71:
    /* 6e5a71: test byte ptr [esp + 0x70], 0x40 */
    ad = (uint32_t)(esp + 0x70u);
    t0 = R8(ad); t1 = 0x40u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e5a76: je 0x6e5aae */
    if (cc_e(F)) goto L_6e5aae;
L_6e5a78:
    /* 6e5a78: movsx edx, byte ptr [esi + 0x36] */
    ad = (uint32_t)(esi + 0x36u);
    edx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5a7c: movsx eax, byte ptr [esi + 0x2e] */
    ad = (uint32_t)(esi + 0x2eu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5a80: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5a83: mov eax, dword ptr [esp + 0x20] */
    ad = (uint32_t)(esp + 0x20u);
    eax = R32(ad);
    /* 6e5a87: sub edx, 0xc8 */
    t0 = edx; t1 = 0xc8u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5a8d: movsx eax, byte ptr [eax + 0x13] */
    ad = (uint32_t)(eax + 0x13u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5a91: imul edx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e5a94: mov eax, 0x10624dd3 */
    eax = 0x10624dd3u;
    /* 6e5a99: imul edx */
    q0 = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)edx);
    eax = (uint32_t)q0; edx = (uint32_t)(q0 >> 32);
    SETF(K_RES | SZ4, 0, 0, eax, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    /* 6e5a9b: sar edx, 5 */
    t1 = 5u;
    if (t1) {
        t0 = edx;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5a9e: mov eax, edx */
    eax = edx;
    /* 6e5aa0: shr eax, 0x1f */
    t1 = 31u;
    if (t1) {
        t0 = eax;
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 31) & 1u) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5aa3: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5aa5: add ecx, edx */
    t0 = ecx; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5aa7: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
L_6e5aae:
    /* 6e5aae: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5ab0: je 0x6e5ae8 */
    if (cc_e(F)) goto L_6e5ae8;
L_6e5ab2:
    /* 6e5ab2: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5ab6: fmul qword ptr [0x96d580] */
    ad = (uint32_t)(0x96d580u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5abc: fsubr qword ptr [0x967890] */
    ad = (uint32_t)(0x967890u);
    x0 = rdf64(M, ad) - x0;
    /* 6e5ac2: fimul dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e5ac9: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5aceu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5ace: cmp eax, -0x50 */
    t0 = eax; t1 = 0xffffffb0u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5ad1: jge 0x6e5ada */
    if (!cc_l(F)) goto L_6e5ada;
L_6e5ad3:
    /* 6e5ad3: mov eax, 0xffffffb0 */
    eax = 0xffffffb0u;
    /* 6e5ad8: jmp 0x6e5ae4 */
    goto L_6e5ae4;
L_6e5ada:
    /* 6e5ada: cmp eax, 0x50 */
    t0 = eax; t1 = 0x50u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5add: jle 0x6e5ae4 */
    if (cc_le(F)) goto L_6e5ae4;
L_6e5adf:
    /* 6e5adf: mov eax, 0x50 */
    eax = 0x50u;
L_6e5ae4:
    /* 6e5ae4: add dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e5ae8:
    /* 6e5ae8: mov ebx, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    ebx = R32(ad);
    /* 6e5aec: mov ecx, dword ptr [esp + 0x7c] */
    ad = (uint32_t)(esp + 0x7cu);
    ecx = R32(ad);
    /* 6e5af0: test bh, 0x20 */
    t0 = ((ebx >> 8) & 0xffu); t1 = 0x20u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e5af3: je 0x6e5b09 */
    if (cc_e(F)) goto L_6e5b09;
L_6e5af5:
    /* 6e5af5: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5af7: je 0x6e5b09 */
    if (cc_e(F)) goto L_6e5b09;
L_6e5af9:
    /* 6e5af9: mov edx, dword ptr [ecx + 0x3b] */
    ad = (uint32_t)(ecx + 0x3bu);
    edx = R32(ad);
    /* 6e5afc: mov eax, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    eax = R32(ad);
    /* 6e5b00: cmp edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5b02: jne 0x6e5b09 */
    if (!cc_e(F)) goto L_6e5b09;
L_6e5b04:
    /* 6e5b04: add dword ptr [esp + 0x14], 0x64 */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = 0x64u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e5b09:
    /* 6e5b09: test ebx, 0x1000000 */
    t0 = ebx; t1 = 0x1000000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5b0f: je 0x6e5b31 */
    if (cc_e(F)) goto L_6e5b31;
L_6e5b11:
    /* 6e5b11: mov eax, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    eax = R32(ad);
    /* 6e5b15: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5b17: je 0x6e5b31 */
    if (cc_e(F)) goto L_6e5b31;
L_6e5b19:
    /* 6e5b19: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
    /* 6e5b1d: mov eax, dword ptr [eax + 0x53] */
    ad = (uint32_t)(eax + 0x53u);
    eax = R32(ad);
    /* 6e5b20: cmp dword ptr [edx + 0x1a], eax */
    ad = (uint32_t)(edx + 0x1au);
    t0 = R32(ad); t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5b23: je 0x6e5b35 */
    if (cc_e(F)) goto L_6e5b35;
L_6e5b25:
    /* 6e5b25: cmp dword ptr [edx + 0x1e], eax */
    ad = (uint32_t)(edx + 0x1eu);
    t0 = R32(ad); t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5b28: je 0x6e5b35 */
    if (cc_e(F)) goto L_6e5b35;
L_6e5b2a:
    /* 6e5b2a: sub dword ptr [esp + 0x14], 0x32 */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = 0x32u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
    /* 6e5b2f: jmp 0x6e5b35 */
    goto L_6e5b35;
L_6e5b31:
    /* 6e5b31: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
L_6e5b35:
    /* 6e5b35: test ebx, 0x80000 */
    t0 = ebx; t1 = 0x80000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5b3b: je 0x6e5b6d */
    if (cc_e(F)) goto L_6e5b6d;
L_6e5b3d:
    /* 6e5b3d: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5b3f: je 0x6e5b6d */
    if (cc_e(F)) goto L_6e5b6d;
L_6e5b41:
    /* 6e5b41: cmp dword ptr [ecx + 6], edx */
    ad = (uint32_t)(ecx + 0x6u);
    t0 = R32(ad); t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5b44: jne 0x6e5b4f */
    if (!cc_e(F)) goto L_6e5b4f;
L_6e5b46:
    /* 6e5b46: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e5b4a: add eax, 0x1e */
    t0 = eax; t1 = 0x1eu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5b4d: jmp 0x6e5b69 */
    goto L_6e5b69;
L_6e5b4f:
    /* 6e5b4f: cmp dword ptr [ecx + 0xa], edx */
    ad = (uint32_t)(ecx + 0xau);
    t0 = R32(ad); t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5b52: jne 0x6e5b5d */
    if (!cc_e(F)) goto L_6e5b5d;
L_6e5b54:
    /* 6e5b54: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e5b58: add eax, 0x14 */
    t0 = eax; t1 = 0x14u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5b5b: jmp 0x6e5b69 */
    goto L_6e5b69;
L_6e5b5d:
    /* 6e5b5d: cmp dword ptr [ecx + 0xe], edx */
    ad = (uint32_t)(ecx + 0xeu);
    t0 = R32(ad); t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5b60: jne 0x6e5b6d */
    if (!cc_e(F)) goto L_6e5b6d;
L_6e5b62:
    /* 6e5b62: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e5b66: add eax, 0xa */
    t0 = eax; t1 = 0xau;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
L_6e5b69:
    /* 6e5b69: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e5b6d:
    /* 6e5b6d: test ebx, 0x10000 */
    t0 = ebx; t1 = 0x10000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5b73: je 0x6e5e17 */
    if (cc_e(F)) goto L_6e5e17;
L_6e5b79:
    /* 6e5b79: mov edi, dword ptr [esp + 0x30] */
    ad = (uint32_t)(esp + 0x30u);
    edi = R32(ad);
    /* 6e5b7d: xor ebp, ebp */
    t0 = ebp; t1 = ebp;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ebp = t2;
    /* 6e5b7f: xor bl, bl */
    t0 = (ebx & 0xffu); t1 = (ebx & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    ebx = (ebx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e5b81: mov dword ptr [esp + 0x90], ebp */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ebp);
    /* 6e5b88: test edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5b8a: je 0x6e6007 */
    if (cc_e(F)) goto L_6e6007;
L_6e5b90:
    /* 6e5b90: mov eax, dword ptr [edi + 0x45] */
    ad = (uint32_t)(edi + 0x45u);
    eax = R32(ad);
    /* 6e5b93: test eax, 0x2808 */
    t0 = eax; t1 = 0x2808u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5b98: je 0x6e5bcb */
    if (cc_e(F)) goto L_6e5bcb;
L_6e5b9a:
    /* 6e5b9a: movsx eax, byte ptr [edi + 0x44] */
    ad = (uint32_t)(edi + 0x44u);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5b9e: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5ba5: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5bac: fmul qword ptr [0x96a670] */
    ad = (uint32_t)(0x96a670u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5bb2: fld qword ptr [0x96d578] */
    ad = (uint32_t)(0x96d578u);
    x1 = (rdf64(M, ad));
    /* 6e5bb8: fcomp st(1) */
    fcmp(&fsw, x1, x0);
    (void)0;
    /* 6e5bba: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e5bbc: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e5bbf: je 0x6e5bfe */
    if (cc_e(F)) goto L_6e5bfe;
L_6e5bc1:
    /* 6e5bc1: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e5bc3: fld qword ptr [0x96d578] */
    ad = (uint32_t)(0x96d578u);
    x0 = (rdf64(M, ad));
    /* 6e5bc9: jmp 0x6e5bfe */
    goto L_6e5bfe;
L_6e5bcb:
    /* 6e5bcb: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5bcd: je 0x6e5c0c */
    if (cc_e(F)) goto L_6e5c0c;
L_6e5bcf:
    /* 6e5bcf: movsx ecx, byte ptr [edi + 0x44] */
    ad = (uint32_t)(edi + 0x44u);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5bd3: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e5bda: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5be1: fmul qword ptr [0x968e00] */
    ad = (uint32_t)(0x968e00u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5be7: fld qword ptr [0x96d410] */
    ad = (uint32_t)(0x96d410u);
    x1 = (rdf64(M, ad));
    /* 6e5bed: fcomp st(1) */
    fcmp(&fsw, x1, x0);
    (void)0;
    /* 6e5bef: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e5bf1: test ah, 1 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e5bf4: je 0x6e5bfe */
    if (cc_e(F)) goto L_6e5bfe;
L_6e5bf6:
    /* 6e5bf6: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e5bf8: fld qword ptr [0x96d410] */
    ad = (uint32_t)(0x96d410u);
    x0 = (rdf64(M, ad));
L_6e5bfe:
    /* 6e5bfe: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5c03u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5c03: mov ebp, eax */
    ebp = eax;
    /* 6e5c05: mov dword ptr [esp + 0x90], ebp */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ebp);
L_6e5c0c:
    /* 6e5c0c: mov dl, byte ptr [edi + 0x4f] */
    ad = (uint32_t)(edi + 0x4fu);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e5c0f: shr dl, 4 */
    t1 = 4u;
    if (t1) {
        t0 = (edx & 0xffu);
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 7) & 1u) << 1);
        SETF(K_RES | SZ1, 0, 0, t2, t3);
        edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    }
    /* 6e5c12: movsx eax, dl */
    eax = (uint32_t)(int32_t)(int8_t)((edx & 0xffu));
    /* 6e5c15: dec eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e5c16: cmp eax, 6 */
    t0 = eax; t1 = 0x6u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5c19: ja 0x6e5dab */
    if (!cc_be(F)) goto L_6e5dab;
L_6e5c1f:
    /* 6e5c1f: jmp dword ptr [eax*4 + 0x6e6300] */
    ad = (uint32_t)(eax * 4u + 0x6e6300u);
    switch (R32(ad)) {
    case 0x6e5c26u: goto L_6e5c26;
    case 0x6e5ca4u: goto L_6e5ca4;
    case 0x6e5ca9u: goto L_6e5ca9;
    case 0x6e5da1u: goto L_6e5da1;
    case 0x6e5dabu: goto L_6e5dab;
    default: native_fatal(0x6e5c1fu, "a bad jump");
    }
L_6e5c26:
    /* 6e5c26: add ebp, 0x19 */
    t0 = ebp; t1 = 0x19u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
L_6e5c29:
    /* 6e5c29: mov eax, dword ptr [esp + 0x74] */
    ad = (uint32_t)(esp + 0x74u);
    eax = R32(ad);
    /* 6e5c2d: mov dword ptr [esp + 0x90], ebp */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ebp);
    /* 6e5c34: test eax, 0x800000 */
    t0 = eax; t1 = 0x800000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5c39: jne 0x6e5dab */
    if (!cc_e(F)) goto L_6e5dab;
L_6e5c3f:
    /* 6e5c3f: mov eax, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    eax = R32(ad);
    /* 6e5c43: mov ecx, dword ptr [0xde1f54] */
    ad = (uint32_t)(0xde1f54u);
    ecx = R32(ad);
    /* 6e5c49: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e5c4a: call 0x8c7260 */
    esp -= 4; W32(esp, 0x6e5c4fu); X87_OUT(0); SYNC(); f_008c7260(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5c4f: mov edi, eax */
    edi = eax;
    /* 6e5c51: test edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5c53: je 0x6e5dab */
    if (cc_e(F)) goto L_6e5dab;
L_6e5c59:
    /* 6e5c59: mov ecx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ecx = R32(ad);
    /* 6e5c5d: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e5c5e: mov ecx, dword ptr [0xae1050] */
    ad = (uint32_t)(0xae1050u);
    ecx = R32(ad);
    /* 6e5c64: call 0x4cf5a0 */
    esp -= 4; W32(esp, 0x6e5c69u); X87_OUT(0); SYNC(); eax = c_004cf5a0(esp, R32(esp), ecx, R32(esp + 4u)); ecx = cpu.ecx; edx = cpu.edx; esp += 8u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5c69: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5c6b: mov dword ptr [0xae1080], eax */
    ad = (uint32_t)(0xae1080u);
    W32(ad, eax);
    /* 6e5c70: je 0x6e5c95 */
    if (cc_e(F)) goto L_6e5c95;
L_6e5c72:
    /* 6e5c72: mov eax, dword ptr [eax + 4] */
    ad = (uint32_t)(eax + 0x4u);
    eax = R32(ad);
    /* 6e5c75: mov ecx, dword ptr [0xae23b4] */
    ad = (uint32_t)(0xae23b4u);
    ecx = R32(ad);
    /* 6e5c7b: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e5c7d: lea edx, [eax + eax*8] */
    edx = (uint32_t)(eax + eax * 8u);
    /* 6e5c80: shl edx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = edx;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edx = t2;
    }
    /* 6e5c83: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5c85: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5c87: lea eax, [ecx + edx*4] */
    eax = (uint32_t)(ecx + edx * 4u);
    /* 6e5c8a: mov edx, dword ptr [esp + 0x68] */
    ad = (uint32_t)(esp + 0x68u);
    edx = R32(ad);
    /* 6e5c8e: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e5c8f: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e5c90: jmp 0x6e5d5a */
    goto L_6e5d5a;
L_6e5c95:
    /* 6e5c95: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
    /* 6e5c99: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e5c9b: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e5c9d: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e5c9e: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e5c9f: jmp 0x6e5d5a */
    goto L_6e5d5a;
L_6e5ca4:
    /* 6e5ca4: add ebp, 0xf */
    t0 = ebp; t1 = 0xfu;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e5ca7: jmp 0x6e5c29 */
    goto L_6e5c29;
L_6e5ca9:
    /* 6e5ca9: test dword ptr [esp + 0x74], 0x800000 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R32(ad); t1 = 0x800000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5cb1: je 0x6e5cbb */
    if (cc_e(F)) goto L_6e5cbb;
L_6e5cb3:
    /* 6e5cb3: add ebp, 0xa */
    t0 = ebp; t1 = 0xau;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e5cb6: jmp 0x6e5da4 */
    goto L_6e5da4;
L_6e5cbb:
    /* 6e5cbb: movsx ecx, byte ptr [edi + 0x3f] */
    ad = (uint32_t)(edi + 0x3fu);
    ecx = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5cbf: movsx eax, byte ptr [edi + 0x3e] */
    ad = (uint32_t)(edi + 0x3eu);
    eax = (uint32_t)(int32_t)(int8_t)(R8(ad));
    /* 6e5cc3: sub eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5cc5: lea edx, [eax + eax*4] */
    edx = (uint32_t)(eax + eax * 4u);
    /* 6e5cc8: movsx eax, word ptr [esp + 0x3c] */
    ad = (uint32_t)(esp + 0x3cu);
    eax = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e5ccd: mov dword ptr [esp + 0x90], edx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, edx);
    /* 6e5cd4: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5cdb: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5ce2: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e5ce9: fmul qword ptr [0x968e18] */
    ad = (uint32_t)(0x968e18u);
    x1 = x1 * rdf64(M, ad);
    /* 6e5cef: fsub qword ptr [0x96d570] */
    ad = (uint32_t)(0x96d570u);
    x1 = x1 - rdf64(M, ad);
    /* 6e5cf5: faddp st(1) */
    x0 = x0 + x1;
    (void)0;
    /* 6e5cf7: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5cfcu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5cfc: mov ecx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ecx = R32(ad);
    /* 6e5d00: add ebp, eax */
    t0 = ebp; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e5d02: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e5d03: mov ecx, dword ptr [0xde1f54] */
    ad = (uint32_t)(0xde1f54u);
    ecx = R32(ad);
    /* 6e5d09: mov dword ptr [esp + 0x94], ebp */
    ad = (uint32_t)(esp + 0x94u);
    W32(ad, ebp);
    /* 6e5d10: call 0x8c7260 */
    esp -= 4; W32(esp, 0x6e5d15u); X87_OUT(0); SYNC(); f_008c7260(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5d15: mov edi, eax */
    edi = eax;
    /* 6e5d17: test edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5d19: je 0x6e5dab */
    if (cc_e(F)) goto L_6e5dab;
L_6e5d1f:
    /* 6e5d1f: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
    /* 6e5d23: mov ecx, dword ptr [0xae1050] */
    ad = (uint32_t)(0xae1050u);
    ecx = R32(ad);
    /* 6e5d29: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e5d2a: call 0x4cf5a0 */
    esp -= 4; W32(esp, 0x6e5d2fu); X87_OUT(0); SYNC(); eax = c_004cf5a0(esp, R32(esp), ecx, R32(esp + 4u)); ecx = cpu.ecx; edx = cpu.edx; esp += 8u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5d2f: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5d31: mov dword ptr [0xae1080], eax */
    ad = (uint32_t)(0xae1080u);
    W32(ad, eax);
    /* 6e5d36: je 0x6e5d50 */
    if (cc_e(F)) goto L_6e5d50;
L_6e5d38:
    /* 6e5d38: mov eax, dword ptr [eax + 4] */
    ad = (uint32_t)(eax + 0x4u);
    eax = R32(ad);
    /* 6e5d3b: mov edx, dword ptr [0xae23b4] */
    ad = (uint32_t)(0xae23b4u);
    edx = R32(ad);
    /* 6e5d41: lea ecx, [eax + eax*8] */
    ecx = (uint32_t)(eax + eax * 8u);
    /* 6e5d44: shl ecx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = ecx;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e5d47: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5d49: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5d4b: lea eax, [edx + ecx*4] */
    eax = (uint32_t)(edx + ecx * 4u);
    /* 6e5d4e: jmp 0x6e5d52 */
    goto L_6e5d52;
L_6e5d50:
    /* 6e5d50: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
L_6e5d52:
    /* 6e5d52: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e5d54: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e5d55: mov eax, dword ptr [esp + 0x6c] */
    ad = (uint32_t)(esp + 0x6cu);
    eax = R32(ad);
    /* 6e5d59: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
L_6e5d5a:
    /* 6e5d5a: mov ecx, dword ptr [0xde1f54] */
    ad = (uint32_t)(0xde1f54u);
    ecx = R32(ad);
    /* 6e5d60: call 0x8c7560 */
    esp -= 4; W32(esp, 0x6e5d65u); X87_OUT(0); SYNC(); eax = c_008c7560(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u)); ecx = cpu.ecx; edx = cpu.edx; esp += 16u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5d65: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5d67: je 0x6e5dab */
    if (cc_e(F)) goto L_6e5dab;
L_6e5d69:
    /* 6e5d69: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e5d6b: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e5d6d: mov ax, word ptr [edi + 4] */
    ad = (uint32_t)(edi + 0x4u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e5d71: mov cx, word ptr [edi + 6] */
    ad = (uint32_t)(edi + 0x6u);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e5d75: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5d77: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5d79: je 0x6e5d8e */
    if (cc_e(F)) goto L_6e5d8e;
L_6e5d7b:
    /* 6e5d7b: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e5d7e: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e5d81: shl eax, 2 */
    t1 = 2u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5d84: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e5d85: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e5d85u, &eax, &edx, t1);
    /* 6e5d87: mov bl, al */
    ebx = (ebx & 0xffffff00u) | (((eax & 0xffu)) & 0xffu);
    /* 6e5d89: cmp bl, 0x46 */
    t0 = (ebx & 0xffu); t1 = 0x46u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e5d8c: jge 0x6e5dab */
    if (!cc_l(F)) goto L_6e5dab;
L_6e5d8e:
    /* 6e5d8e: movsx eax, bl */
    eax = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e5d91: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e5d92: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5d94: mov edx, 0x32 */
    edx = 0x32u;
    /* 6e5d99: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5d9b: sub edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5d9d: add ebp, edx */
    t0 = ebp; t1 = edx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ebp = t2;
    /* 6e5d9f: jmp 0x6e5da4 */
    goto L_6e5da4;
L_6e5da1:
    /* 6e5da1: sub ebp, 0x14 */
    t0 = ebp; t1 = 0x14u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ebp = t2;
L_6e5da4:
    /* 6e5da4: mov dword ptr [esp + 0x90], ebp */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ebp);
L_6e5dab:
    /* 6e5dab: mov eax, dword ptr [esp + 0x6c] */
    ad = (uint32_t)(esp + 0x6cu);
    eax = R32(ad);
    /* 6e5daf: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5db1: je 0x6e5def */
    if (cc_e(F)) goto L_6e5def;
L_6e5db3:
    /* 6e5db3: mov eax, dword ptr [eax + 0x19e] */
    ad = (uint32_t)(eax + 0x19eu);
    eax = R32(ad);
    /* 6e5db9: movsx ecx, word ptr [eax + 0x8ed0] */
    ad = (uint32_t)(eax + 0x8ed0u);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e5dc0: mov dword ptr [esp + 0x84], ecx */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, ecx);
    /* 6e5dc7: fild dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5dce: fmul qword ptr [0x96d268] */
    ad = (uint32_t)(0x96d268u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5dd4: fsubr qword ptr [0x967890] */
    ad = (uint32_t)(0x967890u);
    x0 = rdf64(M, ad) - x0;
    /* 6e5dda: fimul dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e5de1: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5de6u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5de6: mov ebp, eax */
    ebp = eax;
    /* 6e5de8: mov dword ptr [esp + 0x90], ebp */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ebp);
L_6e5def:
    /* 6e5def: mov eax, dword ptr [esp + 0x9c] */
    ad = (uint32_t)(esp + 0x9cu);
    eax = R32(ad);
    /* 6e5df6: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5df8: je 0x6e5e0e */
    if (cc_e(F)) goto L_6e5e0e;
L_6e5dfa:
    /* 6e5dfa: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5e01: fmul qword ptr [0x9689e0] */
    ad = (uint32_t)(0x9689e0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5e07: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5e0cu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5e0c: mov ebp, eax */
    ebp = eax;
L_6e5e0e:
    /* 6e5e0e: add dword ptr [esp + 0x14], ebp */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = ebp;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
    /* 6e5e12: jmp 0x6e6007 */
    goto L_6e6007;
L_6e5e17:
    /* 6e5e17: test ebx, 0x20000 */
    t0 = ebx; t1 = 0x20000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5e1d: je 0x6e6007 */
    if (cc_e(F)) goto L_6e6007;
L_6e5e23:
    /* 6e5e23: mov eax, dword ptr [esp + 0x30] */
    ad = (uint32_t)(esp + 0x30u);
    eax = R32(ad);
    /* 6e5e27: mov byte ptr [esp + 0x90], 0 */
    ad = (uint32_t)(esp + 0x90u);
    W8(ad, 0x0u);
    /* 6e5e2f: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5e31: je 0x6e5f5d */
    if (cc_e(F)) goto L_6e5f5d;
L_6e5e37:
    /* 6e5e37: mov dl, byte ptr [eax + 0x4f] */
    ad = (uint32_t)(eax + 0x4fu);
    edx = (edx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e5e3a: shr dl, 4 */
    t1 = 4u;
    if (t1) {
        t0 = (edx & 0xffu);
        t2 = t0 >> t1;
        t3 = ((t0 >> (t1 - 1u)) & 1u) | (((t0 >> 7) & 1u) << 1);
        SETF(K_RES | SZ1, 0, 0, t2, t3);
        edx = (edx & 0xffffff00u) | ((t2) & 0xffu);
    }
    /* 6e5e3d: movsx eax, dl */
    eax = (uint32_t)(int32_t)(int8_t)((edx & 0xffu));
    /* 6e5e40: dec eax */
    t3 = f_cf(F); t0 = eax; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    eax = t2;
    /* 6e5e41: cmp eax, 7 */
    t0 = eax; t1 = 0x7u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e5e44: ja 0x6e5f13 */
    if (!cc_be(F)) goto L_6e5f13;
L_6e5e4a:
    /* 6e5e4a: jmp dword ptr [eax*4 + 0x6e631c] */
    ad = (uint32_t)(eax * 4u + 0x6e631cu);
    switch (R32(ad)) {
    case 0x6e5e51u: goto L_6e5e51;
    case 0x6e5f0cu: goto L_6e5f0c;
    case 0x6e5f13u: goto L_6e5f13;
    default: native_fatal(0x6e5e4au, "a bad jump");
    }
L_6e5e51:
    /* 6e5e51: mov edi, 0xffffffe7 */
    edi = 0xffffffe7u;
    /* 6e5e56: test ebx, 0x800000 */
    t0 = ebx; t1 = 0x800000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5e5c: mov dword ptr [esp + 0x84], edi */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, edi);
    /* 6e5e63: jne 0x6e5f1c */
    if (!cc_e(F)) goto L_6e5f1c;
L_6e5e69:
    /* 6e5e69: mov ebp, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ebp = R32(ad);
    /* 6e5e6d: mov ecx, dword ptr [0xde1f54] */
    ad = (uint32_t)(0xde1f54u);
    ecx = R32(ad);
    /* 6e5e73: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e5e74: call 0x8c7260 */
    esp -= 4; W32(esp, 0x6e5e79u); X87_OUT(0); SYNC(); f_008c7260(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5e79: mov ebx, eax */
    ebx = eax;
    /* 6e5e7b: test ebx, ebx */
    t0 = ebx; t1 = ebx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5e7d: je 0x6e5f1c */
    if (cc_e(F)) goto L_6e5f1c;
L_6e5e83:
    /* 6e5e83: mov ecx, dword ptr [0xae1050] */
    ad = (uint32_t)(0xae1050u);
    ecx = R32(ad);
    /* 6e5e89: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e5e8a: call 0x4cf5a0 */
    esp -= 4; W32(esp, 0x6e5e8fu); X87_OUT(0); SYNC(); eax = c_004cf5a0(esp, R32(esp), ecx, R32(esp + 4u)); ecx = cpu.ecx; edx = cpu.edx; esp += 8u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5e8f: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5e91: mov dword ptr [0xae1080], eax */
    ad = (uint32_t)(0xae1080u);
    W32(ad, eax);
    /* 6e5e96: je 0x6e5eb0 */
    if (cc_e(F)) goto L_6e5eb0;
L_6e5e98:
    /* 6e5e98: mov eax, dword ptr [eax + 4] */
    ad = (uint32_t)(eax + 0x4u);
    eax = R32(ad);
    /* 6e5e9b: mov edx, dword ptr [0xae23b4] */
    ad = (uint32_t)(0xae23b4u);
    edx = R32(ad);
    /* 6e5ea1: lea ecx, [eax + eax*8] */
    ecx = (uint32_t)(eax + eax * 8u);
    /* 6e5ea4: shl ecx, 4 */
    t1 = 4u;
    if (t1) {
        t0 = ecx;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        ecx = t2;
    }
    /* 6e5ea7: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5ea9: add edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e5eab: lea eax, [edx + ecx*4] */
    eax = (uint32_t)(edx + ecx * 4u);
    /* 6e5eae: jmp 0x6e5eb2 */
    goto L_6e5eb2;
L_6e5eb0:
    /* 6e5eb0: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
L_6e5eb2:
    /* 6e5eb2: mov ecx, dword ptr [0xde1f54] */
    ad = (uint32_t)(0xde1f54u);
    ecx = R32(ad);
    /* 6e5eb8: push 1 */
    t0 = 0x1u; esp -= 4; W32(esp, t0);
    /* 6e5eba: push eax */
    t0 = eax; esp -= 4; W32(esp, t0);
    /* 6e5ebb: push ebp */
    t0 = ebp; esp -= 4; W32(esp, t0);
    /* 6e5ebc: call 0x8c7560 */
    esp -= 4; W32(esp, 0x6e5ec1u); X87_OUT(0); SYNC(); eax = c_008c7560(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u), R32(esp + 12u)); ecx = cpu.ecx; edx = cpu.edx; esp += 16u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5ec1: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5ec3: je 0x6e5f1c */
    if (cc_e(F)) goto L_6e5f1c;
L_6e5ec5:
    /* 6e5ec5: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e5ec7: xor ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e5ec9: mov ax, word ptr [ebx + 4] */
    ad = (uint32_t)(ebx + 0x4u);
    eax = (eax & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e5ecd: mov cx, word ptr [ebx + 6] */
    ad = (uint32_t)(ebx + 0x6u);
    ecx = (ecx & 0xffff0000u) | ((R16(ad)) & 0xffffu);
    /* 6e5ed1: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5ed3: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5ed5: je 0x6e5ef6 */
    if (cc_e(F)) goto L_6e5ef6;
L_6e5ed7:
    /* 6e5ed7: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e5eda: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e5edd: shl eax, 2 */
    t1 = 2u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e5ee0: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e5ee1: idiv ecx */
    t1 = ecx; rt_idiv32(0x6e5ee1u, &eax, &edx, t1);
    /* 6e5ee3: cmp al, 0x46 */
    t0 = (eax & 0xffu); t1 = 0x46u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e5ee5: jge 0x6e5f1c */
    if (!cc_l(F)) goto L_6e5f1c;
L_6e5ee7:
    /* 6e5ee7: movsx eax, al */
    eax = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e5eea: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e5eeb: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5eed: mov edi, eax */
    edi = eax;
    /* 6e5eef: sar edi, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e5ef1: sub edi, 0x4b */
    t0 = edi; t1 = 0x4bu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5ef4: jmp 0x6e5f15 */
    goto L_6e5f15;
L_6e5ef6:
    /* 6e5ef6: mov al, byte ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e5efd: movsx eax, al */
    eax = (uint32_t)(int32_t)(int8_t)((eax & 0xffu));
    /* 6e5f00: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e5f01: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e5f03: mov edi, eax */
    edi = eax;
    /* 6e5f05: sar edi, 1 */
    t1 = 1u;
    if (t1) {
        t0 = edi;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        edi = t2;
    }
    /* 6e5f07: sub edi, 0x4b */
    t0 = edi; t1 = 0x4bu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edi = t2;
    /* 6e5f0a: jmp 0x6e5f15 */
    goto L_6e5f15;
L_6e5f0c:
    /* 6e5f0c: mov edi, 0x19 */
    edi = 0x19u;
    /* 6e5f11: jmp 0x6e5f15 */
    goto L_6e5f15;
L_6e5f13:
    /* 6e5f13: xor edi, edi */
    t0 = edi; t1 = edi;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    edi = t2;
L_6e5f15:
    /* 6e5f15: mov dword ptr [esp + 0x84], edi */
    ad = (uint32_t)(esp + 0x84u);
    W32(ad, edi);
L_6e5f1c:
    /* 6e5f1c: mov eax, dword ptr [esp + 0x6c] */
    ad = (uint32_t)(esp + 0x6cu);
    eax = R32(ad);
    /* 6e5f20: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5f22: je 0x6e5f59 */
    if (cc_e(F)) goto L_6e5f59;
L_6e5f24:
    /* 6e5f24: mov edx, dword ptr [eax + 0x19e] */
    ad = (uint32_t)(eax + 0x19eu);
    edx = R32(ad);
    /* 6e5f2a: movsx eax, word ptr [edx + 0x8ed0] */
    ad = (uint32_t)(edx + 0x8ed0u);
    eax = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e5f31: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5f38: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5f3f: fmul qword ptr [0x96d268] */
    ad = (uint32_t)(0x96d268u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5f45: fsubr qword ptr [0x967890] */
    ad = (uint32_t)(0x967890u);
    x0 = rdf64(M, ad) - x0;
    /* 6e5f4b: fimul dword ptr [esp + 0x84] */
    ad = (uint32_t)(esp + 0x84u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e5f52: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5f57u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5f57: mov edi, eax */
    edi = eax;
L_6e5f59:
    /* 6e5f59: add dword ptr [esp + 0x14], edi */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = edi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e5f5d:
    /* 6e5f5d: mov eax, dword ptr [esp + 0x40] */
    ad = (uint32_t)(esp + 0x40u);
    eax = R32(ad);
    /* 6e5f61: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e5f63: jne 0x6e6007 */
    if (!cc_e(F)) goto L_6e6007;
L_6e5f69:
    /* 6e5f69: mov edi, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edi = R32(ad);
    /* 6e5f6d: mov ecx, dword ptr [edi] */
    ad = (uint32_t)(edi);
    ecx = R32(ad);
    /* 6e5f6f: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e5f70: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e5f76: call 0x62c3d0 */
    esp -= 4; W32(esp, 0x6e5f7bu); X87_OUT(0); SYNC(); f_0062c3d0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5f7b: cmp ax, 0xfc18 */
    t0 = (eax & 0xffffu); t1 = 0xfc18u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e5f7f: jge 0x6e5fb9 */
    if (!cc_l(F)) goto L_6e5fb9;
L_6e5f81:
    /* 6e5f81: mov edx, dword ptr [edi] */
    ad = (uint32_t)(edi);
    edx = R32(ad);
    /* 6e5f83: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e5f89: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e5f8a: call 0x62c3d0 */
    esp -= 4; W32(esp, 0x6e5f8fu); X87_OUT(0); SYNC(); f_0062c3d0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5f8f: movsx eax, ax */
    eax = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e5f92: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5f99: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5fa0: fmul qword ptr [0x96a740] */
    ad = (uint32_t)(0x96a740u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5fa6: fadd qword ptr [0x96afc8] */
    ad = (uint32_t)(0x96afc8u);
    x0 = x0 + rdf64(M, ad);
    /* 6e5fac: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5fb1u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5fb1: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e5fb5: sub ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e5fb7: jmp 0x6e6003 */
    goto L_6e6003;
L_6e5fb9:
    /* 6e5fb9: mov ecx, dword ptr [edi] */
    ad = (uint32_t)(edi);
    ecx = R32(ad);
    /* 6e5fbb: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e5fbc: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e5fc2: call 0x62c3d0 */
    esp -= 4; W32(esp, 0x6e5fc7u); X87_OUT(0); SYNC(); f_0062c3d0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5fc7: cmp ax, 0x1f4 */
    t0 = (eax & 0xffffu); t1 = 0x1f4u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e5fcb: jle 0x6e6007 */
    if (cc_le(F)) goto L_6e6007;
L_6e5fcd:
    /* 6e5fcd: mov edx, dword ptr [edi] */
    ad = (uint32_t)(edi);
    edx = R32(ad);
    /* 6e5fcf: mov ecx, dword ptr [0xb63d28] */
    ad = (uint32_t)(0xb63d28u);
    ecx = R32(ad);
    /* 6e5fd5: push edx */
    t0 = edx; esp -= 4; W32(esp, t0);
    /* 6e5fd6: call 0x62c3d0 */
    esp -= 4; W32(esp, 0x6e5fdbu); X87_OUT(0); SYNC(); f_0062c3d0(); LOAD(); X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e5fdb: movsx eax, ax */
    eax = (uint32_t)(int32_t)(int16_t)((eax & 0xffffu));
    /* 6e5fde: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e5fe5: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e5fec: fmul qword ptr [0x967888] */
    ad = (uint32_t)(0x967888u);
    x0 = x0 * rdf64(M, ad);
    /* 6e5ff2: fsubr qword ptr [0x968890] */
    ad = (uint32_t)(0x968890u);
    x0 = rdf64(M, ad) - x0;
    /* 6e5ff8: call 0x945640 */
    esp -= 4; W32(esp, 0x6e5ffdu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e5ffd: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e6001: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
L_6e6003:
    /* 6e6003: mov dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, ecx);
L_6e6007:
    /* 6e6007: test dword ptr [esp + 0x74], 0x100000 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R32(ad); t1 = 0x100000u;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e600f: je 0x6e602f */
    if (cc_e(F)) goto L_6e602f;
L_6e6011:
    /* 6e6011: mov ecx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    ecx = R32(ad);
    /* 6e6015: xor eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 ^ t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    eax = t2;
    /* 6e6017: mov al, byte ptr [ecx + 0x22] */
    ad = (uint32_t)(ecx + 0x22u);
    eax = (eax & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e601a: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e601d: cmp eax, 0x32 */
    t0 = eax; t1 = 0x32u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e6020: jl 0x6e6027 */
    if (cc_l(F)) goto L_6e6027;
L_6e6022:
    /* 6e6022: mov eax, 0x32 */
    eax = 0x32u;
L_6e6027:
    /* 6e6027: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e602b: sub ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e602d: jmp 0x6e608e */
    goto L_6e608e;
L_6e602f:
    /* 6e602f: mov eax, dword ptr [esp + 0x50] */
    ad = (uint32_t)(esp + 0x50u);
    eax = R32(ad);
    /* 6e6033: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e6035: je 0x6e6092 */
    if (cc_e(F)) goto L_6e6092;
L_6e6037:
    /* 6e6037: mov eax, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    eax = R32(ad);
    /* 6e603b: mov ecx, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    ecx = R32(ad);
    /* 6e6041: mov edx, dword ptr [eax] */
    ad = (uint32_t)(eax);
    edx = R32(ad);
    /* 6e6043: cmp edx, ecx */
    t0 = edx; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e6045: jge 0x6e6092 */
    if (!cc_l(F)) goto L_6e6092;
L_6e6047:
    /* 6e6047: mov eax, dword ptr [eax + 0x39] */
    ad = (uint32_t)(eax + 0x39u);
    eax = R32(ad);
    /* 6e604a: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e604c: jne 0x6e6061 */
    if (!cc_e(F)) goto L_6e6061;
L_6e604e:
    /* 6e604e: cmp word ptr [esi + 9], 0x1388 */
    ad = (uint32_t)(esi + 0x9u);
    t0 = R16(ad); t1 = 0x1388u;
    t2 = ((t0 - t1 - 0) & 0xffffu);
    SETF(K_SUB | SZ2, t0, t1, t2, 0);
    /* 6e6054: jge 0x6e605d */
    if (!cc_l(F)) goto L_6e605d;
L_6e6056:
    /* 6e6056: sub dword ptr [esp + 0x14], 0x1e */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = 0x1eu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
    /* 6e605b: jmp 0x6e6092 */
    goto L_6e6092;
L_6e605d:
    /* 6e605d: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e605f: je 0x6e6092 */
    if (cc_e(F)) goto L_6e6092;
L_6e6061:
    /* 6e6061: mov eax, dword ptr [eax + 0x57] */
    ad = (uint32_t)(eax + 0x57u);
    eax = R32(ad);
    /* 6e6064: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e6066: je 0x6e6092 */
    if (cc_e(F)) goto L_6e6092;
L_6e6068:
    /* 6e6068: movsx eax, word ptr [eax + 0x69] */
    ad = (uint32_t)(eax + 0x69u);
    eax = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e606c: sub eax, 0x10 */
    t0 = eax; t1 = 0x10u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e606f: mov dword ptr [esp + 0x90], eax */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, eax);
    /* 6e6076: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e607d: fmul qword ptr [0x9688a0] */
    ad = (uint32_t)(0x9688a0u);
    x0 = x0 * rdf64(M, ad);
    /* 6e6083: call 0x945640 */
    esp -= 4; W32(esp, 0x6e6088u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e6088: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e608c: add ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
L_6e608e:
    /* 6e608e: mov dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, ecx);
L_6e6092:
    /* 6e6092: mov edx, dword ptr [esp + 0x64] */
    ad = (uint32_t)(esp + 0x64u);
    edx = R32(ad);
    /* 6e6096: mov eax, dword ptr [0xae2364] */
    ad = (uint32_t)(0xae2364u);
    eax = R32(ad);
    /* 6e609b: mov ecx, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    ecx = R32(ad);
    /* 6e609f: mov edi, dword ptr [edx] */
    ad = (uint32_t)(edx);
    edi = R32(ad);
    /* 6e60a1: cmp edi, eax */
    t0 = edi; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e60a3: jl 0x6e60ce */
    if (cc_l(F)) goto L_6e60ce;
L_6e60a5:
    /* 6e60a5: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e60a7: je 0x6e60ce */
    if (cc_e(F)) goto L_6e60ce;
L_6e60a9:
    /* 6e60a9: mov eax, dword ptr [ecx + 0x53] */
    ad = (uint32_t)(ecx + 0x53u);
    eax = R32(ad);
    /* 6e60ac: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e60ae: je 0x6e60ce */
    if (cc_e(F)) goto L_6e60ce;
L_6e60b0:
    /* 6e60b0: mov bl, byte ptr [eax + 0x11c] */
    ad = (uint32_t)(eax + 0x11cu);
    ebx = (ebx & 0xffffff00u) | ((R8(ad)) & 0xffu);
    /* 6e60b6: test bl, bl */
    t0 = (ebx & 0xffu); t1 = (ebx & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e60b8: je 0x6e60ce */
    if (cc_e(F)) goto L_6e60ce;
L_6e60ba:
    /* 6e60ba: mov esi, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    esi = R32(ad);
    /* 6e60be: sub esi, 0x46 */
    t0 = esi; t1 = 0x46u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    esi = t2;
    /* 6e60c1: mov dword ptr [esp + 0x14], esi */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, esi);
    /* 6e60c5: mov esi, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    esi = R32(ad);
    /* 6e60c9: sub esi, 0x78 */
    t0 = esi; t1 = 0x78u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    esi = t2;
    /* 6e60cc: jmp 0x6e60d2 */
    goto L_6e60d2;
L_6e60ce:
    /* 6e60ce: mov esi, dword ptr [esp + 0x18] */
    ad = (uint32_t)(esp + 0x18u);
    esi = R32(ad);
L_6e60d2:
    /* 6e60d2: cmp dword ptr [edx + 0x39], ecx */
    ad = (uint32_t)(edx + 0x39u);
    t0 = R32(ad); t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e60d5: jne 0x6e611d */
    if (!cc_e(F)) goto L_6e611d;
L_6e60d7:
    /* 6e60d7: mov ecx, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    ecx = R32(ad);
    /* 6e60db: add ecx, 5 */
    t0 = ecx; t1 = 0x5u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    ecx = t2;
    /* 6e60de: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e60e5: fild dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e60ec: fild dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    x1 = ((double)(int32_t)R32(ad));
    /* 6e60f0: fmul qword ptr [0x9689b8] */
    ad = (uint32_t)(0x9689b8u);
    x1 = x1 * rdf64(M, ad);
    /* 6e60f6: fstp qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e60fd: fcom qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    fcmp(&fsw, x0, rdf64(M, ad));
    /* 6e6104: fnstsw ax */
    eax = (eax & 0xffff0000u) | ((uint32_t)(fsw & ~0x3800u) | (((top0 - 1u) & 7u) << 11));
    /* 6e6106: test ah, 0x41 */
    t0 = ((eax >> 8) & 0xffu); t1 = 0x41u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e6109: je 0x6e6114 */
    if (cc_e(F)) goto L_6e6114;
L_6e610b:
    /* 6e610b: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e610d: fld qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    x0 = (rdf64(M, ad));
L_6e6114:
    /* 6e6114: call 0x945640 */
    esp -= 4; W32(esp, 0x6e6119u); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e6119: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e611d:
    /* 6e611d: cmp dword ptr [esp + 0x74], 0x800 */
    ad = (uint32_t)(esp + 0x74u);
    t0 = R32(ad); t1 = 0x800u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e6125: jne 0x6e612d */
    if (!cc_e(F)) goto L_6e612d;
L_6e6127:
    /* 6e6127: mov dword ptr [esp + 0x14], esi */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, esi);
    /* 6e612b: jmp 0x6e615f */
    goto L_6e615f;
L_6e612d:
    /* 6e612d: test esi, esi */
    t0 = esi; t1 = esi;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e612f: jge 0x6e6145 */
    if (!cc_l(F)) goto L_6e6145;
L_6e6131:
    /* 6e6131: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e6135: mov edx, 0x1f4 */
    edx = 0x1f4u;
    /* 6e613a: sub edx, eax */
    t0 = edx; t1 = eax;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    edx = t2;
    /* 6e613c: imul edx, esi */
    q0 = (uint64_t)((int64_t)(int32_t)(edx) * (int64_t)(int32_t)(esi));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    edx = t2;
    /* 6e613f: mov dword ptr [esp + 0x14], edx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, edx);
    /* 6e6143: jmp 0x6e615f */
    goto L_6e615f;
L_6e6145:
    /* 6e6145: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e6149: cmp eax, 1 */
    t0 = eax; t1 = 0x1u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e614c: jge 0x6e6156 */
    if (!cc_l(F)) goto L_6e6156;
L_6e614e:
    /* 6e614e: add eax, esi */
    t0 = eax; t1 = esi;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e6150: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
    /* 6e6154: jmp 0x6e615f */
    goto L_6e615f;
L_6e6156:
    /* 6e6156: mov ecx, esi */
    ecx = esi;
    /* 6e6158: imul ecx, eax */
    q0 = (uint64_t)((int64_t)(int32_t)(ecx) * (int64_t)(int32_t)(eax));
    t2 = (uint32_t)q0;
    SETF(K_RES | SZ4, 0, 0, t2, ((int64_t)q0 != (int64_t)(int32_t)q0) ? 3u : 0u);
    ecx = t2;
    /* 6e615b: mov dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, ecx);
L_6e615f:
    /* 6e615f: mov eax, dword ptr [esp + 0x9c] */
    ad = (uint32_t)(esp + 0x9cu);
    eax = R32(ad);
    /* 6e6166: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e6168: je 0x6e62c9 */
    if (cc_e(F)) goto L_6e62c9;
L_6e616e:
    /* 6e616e: test byte ptr [esp + 0x70], 1 */
    ad = (uint32_t)(esp + 0x70u);
    t0 = R8(ad); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e6173: je 0x6e6180 */
    if (cc_e(F)) goto L_6e6180;
L_6e6175:
    /* 6e6175: test byte ptr [esp + 0x24], 1 */
    ad = (uint32_t)(esp + 0x24u);
    t0 = R8(ad); t1 = 0x1u;
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e617a: je 0x6e62c9 */
    if (cc_e(F)) goto L_6e62c9;
L_6e6180:
    /* 6e6180: xor bl, bl */
    t0 = (ebx & 0xffu); t1 = (ebx & 0xffu);
    t2 = t0 ^ t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    ebx = (ebx & 0xffffff00u) | ((t2) & 0xffu);
L_6e6182:
    /* 6e6182: mov ebp, dword ptr [esp + 0x9c] */
    ad = (uint32_t)(esp + 0x9cu);
    ebp = R32(ad);
    /* 6e6189: movsx edx, bl */
    edx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e618c: cmp dword ptr [ebp + edx*8], edi */
    ad = (uint32_t)(ebp + edx * 8u);
    t0 = R32(ad); t1 = edi;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e6190: je 0x6e61a5 */
    if (cc_e(F)) goto L_6e61a5;
L_6e6192:
    /* 6e6192: inc bl */
    t3 = f_cf(F); t0 = (ebx & 0xffu); t2 = ((t0 + 1u) & 0xffu);
    SETF(K_INC | SZ1, t0, 1u, t2, t3);
    ebx = (ebx & 0xffffff00u) | ((t2) & 0xffu);
    /* 6e6194: cmp bl, 0x10 */
    t0 = (ebx & 0xffu); t1 = 0x10u;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e6197: jl 0x6e6182 */
    if (cc_l(F)) goto L_6e6182;
L_6e6199:
    /* 6e6199: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e619d: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e619e: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e619f: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e61a0: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e61a1: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e61a4: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
L_6e61a5:
    /* 6e61a5: cmp bl, 0xb */
    t0 = (ebx & 0xffu); t1 = 0xbu;
    t2 = ((t0 - t1 - 0) & 0xffu);
    SETF(K_SUB | SZ1, t0, t1, t2, 0);
    /* 6e61a8: jge 0x6e620f */
    if (!cc_l(F)) goto L_6e620f;
L_6e61aa:
    /* 6e61aa: mov eax, dword ptr [esp + 0x78] */
    ad = (uint32_t)(esp + 0x78u);
    eax = R32(ad);
    /* 6e61ae: mov ecx, dword ptr [eax + 0xcf] */
    ad = (uint32_t)(eax + 0xcfu);
    ecx = R32(ad);
    /* 6e61b4: push ecx */
    t0 = ecx; esp -= 4; W32(esp, t0);
    /* 6e61b5: mov ecx, dword ptr [0xb63c98] */
    ad = (uint32_t)(0xb63c98u);
    ecx = R32(ad);
    /* 6e61bb: push 2 */
    t0 = 0x2u; esp -= 4; W32(esp, t0);
    /* 6e61bd: call 0x5fea50 */
    esp -= 4; W32(esp, 0x6e61c2u); X87_OUT(0); SYNC(); eax = c_005fea50(esp, R32(esp), ecx, R32(esp + 4u), R32(esp + 8u)); ecx = cpu.ecx; edx = cpu.edx; esp += 12u; X87_IN(0); if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x006e2f20u, "an unwinding passed native code");
    /* 6e61c2: test al, al */
    t0 = (eax & 0xffu); t1 = (eax & 0xffu);
    t2 = t0 & t1;
    SETF(K_RES | SZ1, 0, 0, t2, 0);
    /* 6e61c4: je 0x6e61db */
    if (cc_e(F)) goto L_6e61db;
L_6e61c6:
    /* 6e61c6: movsx ecx, word ptr [esp + 0x70] */
    ad = (uint32_t)(esp + 0x70u);
    ecx = (uint32_t)(int32_t)(int16_t)(R16(ad));
    /* 6e61cb: movsx edx, bl */
    edx = (uint32_t)(int32_t)(int8_t)((ebx & 0xffu));
    /* 6e61ce: mov eax, dword ptr [ebp + edx*8 + 4] */
    ad = (uint32_t)(ebp + edx * 8u + 0x4u);
    eax = R32(ad);
    /* 6e61d2: cmp eax, ecx */
    t0 = eax; t1 = ecx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e61d4: je 0x6e61db */
    if (cc_e(F)) goto L_6e61db;
L_6e61d6:
    /* 6e61d6: cmp eax, -1 */
    t0 = eax; t1 = 0xffffffffu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e61d9: jne 0x6e620f */
    if (!cc_e(F)) goto L_6e620f;
L_6e61db:
    /* 6e61db: lea eax, [esi + esi*4] */
    eax = (uint32_t)(esi + esi * 4u);
    /* 6e61de: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e61e1: shl eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e61e4: cmp eax, 0x2710 */
    t0 = eax; t1 = 0x2710u;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e61e9: jge 0x6e61f0 */
    if (!cc_l(F)) goto L_6e61f0;
L_6e61eb:
    /* 6e61eb: mov eax, 0x2710 */
    eax = 0x2710u;
L_6e61f0:
    /* 6e61f0: lea ecx, [eax + 0x9c40] */
    ecx = (uint32_t)(eax + 0x9c40u);
    /* 6e61f6: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e61fa: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e61fc: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e6203: jge 0x6e623b */
    if (!cc_l(F)) goto L_6e623b;
L_6e6205:
    /* 6e6205: mov dword ptr [esp + 0x14], 0 */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, 0x0u);
    /* 6e620d: jmp 0x6e623b */
    goto L_6e623b;
L_6e620f:
    /* 6e620f: lea eax, [esi + esi*4] */
    eax = (uint32_t)(esi + esi * 4u);
    /* 6e6212: mov ecx, 0 */
    ecx = 0x0u;
    /* 6e6217: lea eax, [eax + eax*4] */
    eax = (uint32_t)(eax + eax * 4u);
    /* 6e621a: shl eax, 3 */
    t1 = 3u;
    if (t1) {
        t0 = eax;
        t2 = t0 << t1;
        t3 = (t1 <= 32u) ? ((uint32_t)((uint64_t)t0 >> (32u - t1)) & 1u) : 0u;
        t3 |= ((((t2 >> 31) & 1u) ^ t3) << 1);
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e621d: sets cl */
    ecx = (ecx & 0xffffff00u) | (((uint32_t)cc_s(F)) & 0xffu);
    /* 6e6220: dec ecx */
    t3 = f_cf(F); t0 = ecx; t2 = t0 - 1u;
    SETF(K_DEC | SZ4, t0, 1u, t2, t3);
    ecx = t2;
    /* 6e6221: and ecx, eax */
    t0 = ecx; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    ecx = t2;
    /* 6e6223: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
    /* 6e6227: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e6229: mov dword ptr [esp + 0x90], ecx */
    ad = (uint32_t)(esp + 0x90u);
    W32(ad, ecx);
    /* 6e6230: jge 0x6e623b */
    if (!cc_l(F)) goto L_6e623b;
L_6e6232:
    /* 6e6232: cdq */
    edx = (uint32_t)((int32_t)eax >> 31);
    /* 6e6233: sub eax, edx */
    t0 = eax; t1 = edx;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    eax = t2;
    /* 6e6235: sar eax, 1 */
    t1 = 1u;
    if (t1) {
        t0 = eax;
        t2 = (uint32_t)((int32_t)(int32_t)t0 >> t1);
        t3 = (uint32_t)((int32_t)(int32_t)t0 >> (t1 - 1u)) & 1u;
        SETF(K_RES | SZ4, 0, 0, t2, t3);
        eax = t2;
    }
    /* 6e6237: mov dword ptr [esp + 0x14], eax */
    ad = (uint32_t)(esp + 0x14u);
    W32(ad, eax);
L_6e623b:
    /* 6e623b: mov eax, dword ptr [esp + 0x40] */
    ad = (uint32_t)(esp + 0x40u);
    eax = R32(ad);
    /* 6e623f: test eax, eax */
    t0 = eax; t1 = eax;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e6241: jne 0x6e62c1 */
    if (!cc_e(F)) goto L_6e62c1;
L_6e6243:
    /* 6e6243: fild dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    x0 = ((double)(int32_t)R32(ad));
    /* 6e624a: mov eax, dword ptr [esp + 0x98] */
    ad = (uint32_t)(esp + 0x98u);
    eax = R32(ad);
    /* 6e6251: cmp eax, 0x251c */
    t0 = eax; t1 = 0x251cu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e6256: fld st(0) */
    d0 = x0; x1 = (d0);
    /* 6e6258: fmul qword ptr [0x968eb8] */
    ad = (uint32_t)(0x968eb8u);
    x1 = x1 * rdf64(M, ad);
    /* 6e625e: fstp qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e6265: jge 0x6e6298 */
    if (!cc_l(F)) goto L_6e6298;
L_6e6267:
    /* 6e6267: fld qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    x1 = (rdf64(M, ad));
    /* 6e626e: fmul st(1) */
    x1 = x1 * x0;
    /* 6e6270: cmp eax, 0x222e */
    t0 = eax; t1 = 0x222eu;
    t2 = t0 - t1 - 0;
    SETF(K_SUB | SZ4, t0, t1, t2, 0);
    /* 6e6275: fstp qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    wrf64(M, ad, x1);
    (void)0;
    /* 6e627c: jge 0x6e6287 */
    if (!cc_l(F)) goto L_6e6287;
L_6e627e:
    /* 6e627e: fmul qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    x0 = x0 * rdf64(M, ad);
    /* 6e6285: jmp 0x6e62a7 */
    goto L_6e62a7;
L_6e6287:
    /* 6e6287: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e6289: fld qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    x0 = (rdf64(M, ad));
    /* 6e6290: fmul qword ptr [0x968910] */
    ad = (uint32_t)(0x968910u);
    x0 = x0 * rdf64(M, ad);
    /* 6e6296: jmp 0x6e62a7 */
    goto L_6e62a7;
L_6e6298:
    /* 6e6298: fstp st(0) */
    x0 = x0; (void)0;
    /* 6e629a: fld qword ptr [esp + 0x88] */
    ad = (uint32_t)(esp + 0x88u);
    x0 = (rdf64(M, ad));
    /* 6e62a1: fmul qword ptr [0x96d568] */
    ad = (uint32_t)(0x96d568u);
    x0 = x0 * rdf64(M, ad);
L_6e62a7:
    /* 6e62a7: fmul qword ptr [0x96a600] */
    ad = (uint32_t)(0x96a600u);
    x0 = x0 * rdf64(M, ad);
    /* 6e62ad: fsub qword ptr [0x967890] */
    ad = (uint32_t)(0x967890u);
    x0 = x0 - rdf64(M, ad);
    /* 6e62b3: fimul dword ptr [esp + 0x90] */
    ad = (uint32_t)(esp + 0x90u);
    x0 = x0 * (double)(int32_t)R32(ad);
    /* 6e62ba: call 0x945640 */
    esp -= 4; W32(esp, 0x6e62bfu); { int64_t v_ = n_ftol64(x0); uint16_t cw_ = fpu.cw; W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }
    /* 6e62bf: mov ecx, eax */
    ecx = eax;
L_6e62c1:
    /* 6e62c1: test ecx, ecx */
    t0 = ecx; t1 = ecx;
    t2 = t0 & t1;
    SETF(K_RES | SZ4, 0, 0, t2, 0);
    /* 6e62c3: jle 0x6e62c9 */
    if (cc_le(F)) goto L_6e62c9;
L_6e62c5:
    /* 6e62c5: add dword ptr [esp + 0x14], ecx */
    ad = (uint32_t)(esp + 0x14u);
    t0 = R32(ad); t1 = ecx;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    W32(ad, t2);
L_6e62c9:
    /* 6e62c9: mov eax, dword ptr [esp + 0x14] */
    ad = (uint32_t)(esp + 0x14u);
    eax = R32(ad);
L_6e62cd:
    /* 6e62cd: pop edi */
    t0 = R32(esp); esp += 4;
    edi = t0;
    /* 6e62ce: pop esi */
    t0 = R32(esp); esp += 4;
    esi = t0;
    /* 6e62cf: pop ebp */
    t0 = R32(esp); esp += 4;
    ebp = t0;
    /* 6e62d0: pop ebx */
    t0 = R32(esp); esp += 4;
    ebx = t0;
    /* 6e62d1: add esp, 0x50 */
    t0 = esp; t1 = 0x50u;
    t2 = t0 + t1 + 0;
    SETF(K_ADD | SZ4, t0, t1, t2, 0);
    esp = t2;
    /* 6e62d4: ret */
    esp += 4; X87_OUT(0); SYNC(); return eax;
}
