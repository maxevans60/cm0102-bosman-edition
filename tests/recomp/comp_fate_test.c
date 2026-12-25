/* The wrap of Comp::build_fate_news_text (src/recomp_rt/win/comp_fate.c). */
#include "win.h"

#include <stdio.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;

static int originals, groups;
static uint32_t named;          /* the competition whose names the group text takes */
static uint32_t group_args[6];
static int failures;

uint32_t season_round_name_enter(uint32_t comp) { uint32_t saved = named; named = comp; return saved; }
void season_round_name_leave(uint32_t saved) { named = saved; }

void o_0048c6d0(void) { originals++; rt_ret_stdcall(0, 10); }

uint32_t rt_callback(uint32_t addr, int nargs, const uint32_t *args)
{
    if (addr != 0x004b4590u || nargs != 6) failures++;
    else
        for (int i = 0; i < 6; i++) group_args[i] = args[i];
    groups++;
    if (named != 0x1000) failures++;
    cpu.eax = 0xdeadu, cpu.ecx = 0xdeadu;
    return 0;
}

void f_0048c6d0(void);

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static void call(int status, uint32_t fixture)
{
    uint32_t a[10] = {0x111, (uint32_t)status & 0xffu, 0, 0x2041f, fixture, 0, 5, 0, 1, 0x222};
    cpu.ecx = 0x1000;
    cpu.esp = 0x8000;
    wr32(g_mem, 0x1004, 0x333);
    for (int i = 0; i < 10; i++) wr32(g_mem, cpu.esp + 4u + 4u * (uint32_t)i, a[i]);
    originals = groups = 0;
    f_0048c6d0();
    CHECK(cpu.esp == 0x8000 + 44, "status %d: the stack is not popped", status);
}

int main(void)
{
    g_mem = calloc(1, 0x10000);
    static const int group_statuses[] = {6, 7, -2};
    for (int i = 0; i < 3; i++) {
        call(group_statuses[i], 0);
        CHECK(groups == 1 && !originals, "status %d does not take the group text", group_statuses[i]);
        CHECK(!named, "status %d: the names of the competition stay set", group_statuses[i]);
        CHECK(group_args[0] == 0x111 && group_args[1] == 0x41f && group_args[2] == 0x333 &&
              (int32_t)group_args[3] == group_statuses[i] && group_args[4] == 1 && group_args[5] == 0x222,
              "status %d: wrong arguments of the group text", group_statuses[i]);
    }
    static const int base_statuses[] = {0, 1, 2, 3, 4, 5};
    for (int i = 0; i < 6; i++) {
        call(base_statuses[i], 0);
        CHECK(originals == 1 && !groups, "status %d left the original", base_statuses[i]);
    }
    call(7, 0x444);
    CHECK(originals == 1 && !groups, "a match item left the original");
    printf("%s\n", failures ? "FAIL" : "PASS");
    return failures ? 1 : 0;
}
