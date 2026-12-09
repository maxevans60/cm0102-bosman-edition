/* Runs the original's tie result code, Cup::decide_tie_winner 0x51f2f0 (stdcall (result, fixture), ret 8), on made-up
 * two-leg results for tests/recomp/test_tie_away_goals.py (0.8.3, F414).
 *
 * Usage: tie_driver <cm0102.exe>
 * Each line of stdin: flags l1a l1b l2b l2a x2b x2a pk_b pk_a, the goals of both legs of one tie between clubs A and B:
 * the result record's +0x14 and +0x15 (leg 1: A, B), +0x1e and +0x1f (leg 2 at 90 minutes: B at home, A away), +0x22 and
 * +0x23 (leg 2 after extra time, 255 for none) and +0x24 and +0x25 (penalties: B, A). Prints "result <eax> win_a <+0x3d>
 * win_b <+0x3e>" per line. Read from the code, 0x51f4a0..0x51f4c2 (the aggregate), 0x51f702..0x51f730 (extra time goals
 * as +0x22/+0x23 less +0x1e/+0x1f) and 0x51f762 (the away goals rule compares +0x1f, the 90 minute goals, with the
 * leg 1 goals of the other club kept in bp). */
#include "rt.h"
#include "rt_host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void f_0051f2f0(void);
extern const char *rt_data_dir;
void rt_crash_site(uint32_t site) { (void)site; }

static void push(uint32_t v)
{
    cpu.esp -= 4;
    wr32(g_mem, cpu.esp, v);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s <cm0102.exe>\n", argv[0]);
        return 2;
    }
    rt_data_dir = ".";
    rt_heap_bump = 1;
    rt_init(argv[1]);
    uint32_t res = rt_alloc(0x100), fix = rt_alloc(0x100);
    unsigned fl, v[8];
    while (scanf("%x %u %u %u %u %u %u %u %u", &fl, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) == 9) {
        memset(g_mem + res, 0, 0x100);
        memset(g_mem + fix, 0, 0x100);
        g_mem[res + 0x33] = 1;
        g_mem[res + 0x14] = (uint8_t)v[0], g_mem[res + 0x15] = (uint8_t)v[1];
        g_mem[res + 0x1e] = (uint8_t)v[2], g_mem[res + 0x1f] = (uint8_t)v[3];
        g_mem[res + 0x22] = (uint8_t)v[4], g_mem[res + 0x23] = (uint8_t)v[5];
        g_mem[res + 0x24] = (uint8_t)v[6], g_mem[res + 0x25] = (uint8_t)v[7];
        wr16(g_mem, fix + 0x38, (uint16_t)fl);
        cpu.esp = RT_STACK_TOP;
        push(fix);
        push(res);
        push(RT_RETURN_ADDR);
        f_0051f2f0();
        printf("result %u win_a %u win_b %u\n", cpu.eax, g_mem[fix + 0x3d], g_mem[fix + 0x3e]);
    }
    return 0;
}
