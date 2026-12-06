/* Host copies of hot functions outside the shortlist search (issue 76, speed track D, 5 December 2026). Research:
 * docs/research/2026-12-05-speed-hotspots.md. Each copy gives the same registers, stack bytes and memory as the
 * recompiled code, so the game stays the same. RECOMP_HOT=original runs the recompiled code; RECOMP_HOT=check runs
 * both on each call from the same state and stops at the first difference.
 *
 * database_get_reputation_scope 0x5408c0, cdecl (viewer, person), with database_is_staff_foreign 0x53d980,
 * cdecl (person, nation, flag), on its two calls (0x540910, 0x54092f). value_player_for_club 0x840d80 and
 * database_get_staff_reputation_for_viewer 0x5407e0 call 0x5408c0 about 100 million times in 12 game days of
 * October with all nations, and 0x5408c0 makes almost all of the 150 million calls of 0x53d980. Both only read
 * game memory. The copy runs the code of both in one host function, with each push, the return addresses 0x540915
 * and 0x540934 and the argument word that 0x53d980 overwrites (0x53d9a5). The rule wrapper of 0x53d980
 * (foreign_limits.c) acts only at other return addresses. One path of 0x53d980 calls other functions: the nation
 * of [0x9cf434] (0x53daae), with calls of 0x53d740, 0x4cf5a0 and 0x549f70. The copy finds that before it writes,
 * and then runs the recompiled 0x5408c0. */
#include "win.h"
#include "native.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void o_005408c0(void);

static int spot_mode = -1;         /* 0 host, 1 check, 2 original */
static unsigned long long spot_checked, spot_fallback;

static void spot_mode_read(void)
{
    if (spot_mode < 0) {
        const char *v = getenv("RECOMP_HOT");
        spot_mode = !v ? 0 : !strcmp(v, "check") ? 1 : !strcmp(v, "original") ? 2 : 0;
    }
}

/* 0x53d980 from its entry with esp = s (the return address at s, the arguments above it) and the registers r (eax ecx
 * edx ebx ebp esi edi). Gives 0 or 1 in r[0], ecx and edx in r[1] and r[2]; ebx, ebp, esi and edi are as at entry.
 * The caller has made sure that the path with calls (0x53daae) is not taken. */
static void foreign_host(uint32_t s, uint32_t r[7])
{
    const uint8_t *m = g_mem;
    uint32_t eax = rd32(m, s + 8), ecx = r[1], edx = r[2], ebx = r[3], ebp = r[4], esi = r[5], edi = r[6];
    wr32(g_mem, s - 0x14, ebx);                               /* 0x53d989..0x53d98c, below sub esp, 0x10 */
    wr32(g_mem, s - 0x18, ebp);
    wr32(g_mem, s - 0x1c, esi);
    wr32(g_mem, s - 0x20, edi);
    uint32_t res;
    if (!eax) { res = 1; goto out; }                          /* 0x53d98d */
    ecx = rd32(m, s + 4);                                     /* 0x53d99c: the person */
    ebp = rd32(m, ecx + 0x1a);
    wr32(g_mem, s + 8, ebp);                                  /* 0x53d9a5 */
    if (ebp == eax) { res = 0; goto out; }
    esi = rd32(m, ecx + 0x1e);
    if (esi == eax) { res = 0; goto out; }                    /* 0x53d9b4 */
    ecx = rd32(m, s + 0xc);
    if (!ecx) { res = 1; goto out; }                          /* 0x53d9c0 */
    eax = rd32(m, eax);                                       /* 0x53d9cf */
    edx = rd32(m, 0x9cf2e4u);
    edi = rd32(m, 0x9cf45cu);
    ebx = rd32(m, 0x9cf510u);
    if (eax == edx || eax == edi || eax == ebx || eax == rd32(m, 0x9cf3e4u) || eax == rd32(m, 0x9cf2dcu)) {
        ecx = rd32(m, ebp);                                   /* 0x53d9ff */
        if (ecx == edx || ecx == edi || ecx == ebx || ecx == rd32(m, 0x9cf2dcu)) { res = 0; goto out; }
        ebp = rd32(m, 0x9cf3e4u);
        if (ecx == ebp) { res = 0; goto out; }                /* 0x53da2e */
        if (esi) {
            ecx = rd32(m, esi);                               /* 0x53da38 */
            if (ecx == edx || ecx == edi || ecx == ebx || ecx == rd32(m, 0x9cf2dcu) || ecx == ebp) {
                res = 0;
                goto out;
            }
        }
        ebp = rd32(m, s + 8);                                 /* 0x53da66 */
    }
    if (ebp) {                                                /* 0x53da6a */
        edx = rd32(m, 0x9cf224u);
        esi = rd32(m, 0x9cf3f4u);
        if (eax == edx || eax == esi) {
            ecx = rd32(m, ebp);                               /* 0x53da82 */
            if (ecx == edx || ecx == esi) { res = 0; goto out; }
        }
    }
    if (eax == rd32(m, 0x9cf360u) && ebp) {                   /* 0x53da95 */
        ecx = rd32(m, ebp);
        edx = rd32(m, 0x9cf4f0u);
        if (ecx == edx) { res = 0; goto out; }
    }
    res = 1;                                                  /* 0x53db1d */
out:
    r[0] = res, r[1] = ecx, r[2] = edx;
}

/* 0x5408c0 with esp = cpu.esp at entry. 0: done; -1: nothing written, run the original. */
static int scope_host(void)
{
    const uint8_t *m = g_mem;
    uint32_t e = cpu.esp, eax = cpu.eax, ecx = cpu.ecx, edx = cpu.edx;
    uint32_t a = rd32(m, e + 4), b = rd32(m, e + 8), r[7];
    /* 0x53daae: the path with calls, for the nation id [0x9cf434]. Run the original when a nation that 0x53d980 can
     * get has that id, before anything is written. */
    uint32_t id = rd32(m, 0x9cf434u), n1 = b ? rd32(m, a + 0x1a) : 0, c1 = b ? rd32(m, a + 0x39) : 0;
    uint32_t n2 = c1 ? rd32(m, c1 + 0x53) : 0;
    if ((n1 && rd32(m, n1) == id) || (n2 && rd32(m, n2) == id)) return -1;
    wr32(g_mem, e - 4, cpu.esi);                              /* 0x5408c0 */
    wr32(g_mem, e - 8, cpu.edi);                              /* 0x5408c7 */
    uint8_t al;
    if (!b) { al = 4; goto out; }                             /* 0x5408c8 */
    eax = rd32(m, a + 0x39);
    if (eax) {
        if (eax == rd32(m, b + 0x39)) { al = 0; goto out; }   /* 0x5408d9 */
        ecx = rd32(m, b + 0x39);
        if (ecx) {
            eax = rd32(m, eax + 0x53);                        /* 0x5408ee */
            edx = rd32(m, ecx + 0x53);
            if (eax == edx) { al = 0; goto out; }
        }
    }
    eax = rd32(m, a + 0x1a);                                  /* 0x5408fd */
    ecx = rd32(m, b + 0x1a);
    if (eax == ecx) { al = 2; goto out; }
    wr32(g_mem, e - 0xc, 1);                                  /* 0x54090c */
    wr32(g_mem, e - 0x10, eax);
    wr32(g_mem, e - 0x14, b);
    wr32(g_mem, e - 0x18, 0x540915u);
    r[0] = eax, r[1] = ecx, r[2] = edx, r[3] = cpu.ebx, r[4] = cpu.ebp, r[5] = b, r[6] = a;
    foreign_host(e - 0x18, r);
    eax = r[0], ecx = r[1], edx = r[2];
    if (!eax) { al = 2; goto out; }                           /* 0x540918 */
    eax = rd32(m, a + 0x39);                                  /* 0x540921 */
    if (eax) {
        ecx = rd32(m, eax + 0x53);                            /* 0x540928 */
        wr32(g_mem, e - 0xc, 1);
        wr32(g_mem, e - 0x10, ecx);
        wr32(g_mem, e - 0x14, b);
        wr32(g_mem, e - 0x18, 0x540934u);
        r[0] = eax, r[1] = ecx, r[2] = edx, r[3] = cpu.ebx, r[4] = cpu.ebp, r[5] = b, r[6] = a;
        foreign_host(e - 0x18, r);
        eax = r[0], ecx = r[1], edx = r[2];
        if (!eax) { al = 3; goto out; }                       /* 0x540937 */
    }
    edx = rd32(m, 0xae2364u) - 0x10u;                         /* 0x540940 */
    eax = rd32(m, b);
    if ((int32_t)eax >= (int32_t)edx) { al = 4; goto out; }
    eax = rd32(m, a + 0x61);                                  /* 0x54094f */
    if (!eax) { al = 4; goto out; }
    uint32_t p = rd32(m, b + 0x39);                           /* 0x540956: esi, restored at the end */
    if (!p) { al = 4; goto out; }
    ecx = (uint32_t)(int32_t)(int16_t)rd16(m, p + 0x80);      /* 0x540961 */
    eax = (uint32_t)(int32_t)(int16_t)rd16(m, eax + 9) + ecx;
    al = (int32_t)eax >= 0x36b0 ? 3 : 4;                      /* 0x54096a */
out:
    cpu.eax = (eax & 0xffffff00u) | al;
    cpu.ecx = ecx, cpu.edx = edx;
    cpu.esp = e + 4;                                          /* pop edi; pop esi; ret */
    return 0;
}

#define SCOPE_LOW 0x40u            /* the stack bytes below esp that the check compares */

static void print_spot_checked(void)
{
    fprintf(stderr, "recomp: hot spots check: %llu calls of 0x5408c0 equal, %llu ran the original\n", spot_checked,
            spot_fallback);
}

/* Both versions from the same state; the original's result stays. 0 when equal. */
static int scope_check(void)
{
    Cpu c0 = cpu;
    uint32_t low = cpu.esp - SCOPE_LOW;
    uint8_t before[SCOPE_LOW + 16], host[SCOPE_LOW + 16];
    memcpy(before, g_mem + low, sizeof before);
    if (scope_host()) {
        spot_fallback++;
        o_005408c0();
        return 0;
    }
    Cpu c1 = cpu;
    memcpy(host, g_mem + low, sizeof host);
    cpu = c0;
    memcpy(g_mem + low, before, sizeof before);
    o_005408c0();
    int bad = c1.eax != cpu.eax || c1.ecx != cpu.ecx || c1.edx != cpu.edx || c1.ebx != cpu.ebx ||
              c1.ebp != cpu.ebp || c1.esi != cpu.esi || c1.edi != cpu.edi || c1.esp != cpu.esp ? 1 :
              memcmp(host, g_mem + low, sizeof host) ? 2 : 0;
    if (bad) {
        fprintf(stderr, "recomp: hot spots check: 0x5408c0 differs in %s (eax 0x%x host 0x%x, ecx 0x%x host 0x%x, "
                "edx 0x%x host 0x%x)\n", bad == 1 ? "a register" : "the stack", cpu.eax, c1.eax, cpu.ecx, c1.ecx,
                cpu.edx, c1.edx);
        uint32_t a = rd32(g_mem, c0.esp + 4), b = rd32(g_mem, c0.esp + 8);
        fprintf(stderr, "recomp: hot spots check: viewer 0x%x person 0x%x, nations 0x%x 0x%x 0x%x, clubs 0x%x 0x%x\n",
                a, b, rd32(g_mem, a + 0x1a), rd32(g_mem, b + 0x1a), rd32(g_mem, b + 0x1e), rd32(g_mem, a + 0x39),
                rd32(g_mem, b + 0x39));
        for (uint32_t i = 0; i < sizeof host; i += 4)
            if (memcmp(host + i, g_mem + low + i, 4))
                fprintf(stderr, "recomp: hot spots check: esp-0x%x: 0x%08x host 0x%08x\n", SCOPE_LOW - i,
                        rd32(g_mem, low + i), rd32(host, i));
    }
    return bad;
}

RT_WRAP(005408c0, reputation_scope)
{
    spot_mode_read();
    if (spot_mode == 2) { NATIVE_OR(005408c0); return; }
    if (spot_mode == 1) {
        if (scope_check()) abort();
        if (!spot_checked++) atexit(print_spot_checked);
        return;
    }
    if (scope_host()) NATIVE_OR(005408c0);
}
