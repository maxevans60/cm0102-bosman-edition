/* Rule option "No unprotected contracts" (0.8.0 slice 6, GitHub issue 107). */
#include "win.h"
#include "rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void o_00868210(void);
void o_0058a890(void);

/* RECOMP_RULE_LOG=1 (a test aid, tests/smoke/contracts_option_run.py): one line for each news of the regulations that
 * the original would post and for each test that writes regulation text, with the answer. */
static int test_log(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_RULE_LOG");
        on = v && !strcmp(v, "1");
    }
    return on;
}

/* 1 with the option on: the code of the original that tells of the regulations is skipped
 * (tools/recomp/no_unprotected.py). site is the address of the test. */
uint32_t rt_no_regulation_text(uint32_t site)
{
    uint32_t hidden = (uint32_t)rule_on(RULE_NO_UNPROTECTED);
    if (test_log()) fprintf(stderr, "recomp: regulation text 0x%x hidden %u\n", site, hidden);
    return hidden;
}

RT_WRAP(0058a890, news_post_transfer_system_change)
{
    int skip = rule_on(RULE_NO_UNPROTECTED);
    if (test_log()) fprintf(stderr, "recomp: regulation news announced %u %s\n", rd32(g_mem, cpu.esp + 4), skip ? "skipped" : "posted");
    if (skip) {
        rt_ret_cdecl(cpu.eax);      /* no news, no register changes the callers read */
        return;
    }
    o_0058a890();
}

RT_WRAP(00868210, check_fifa_protected_period)
{
    if (!rule_on(RULE_NO_UNPROTECTED)) {
        o_00868210();
        return;
    }
    uint32_t at_boundary = rt_arg(1);
    if (at_boundary) wr32(g_mem, at_boundary, 0);
    rt_ret_stdcall(1, 3);
}
