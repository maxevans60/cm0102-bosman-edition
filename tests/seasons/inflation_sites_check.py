#!/usr/bin/env python3
"""Issue 240: the first balance from a club's database cash goes through the income factor at both routes of
Finance::init_for_club 0x5961d0 (0x59633c and 0x5963b1), as the table balance at 0x596509 does. The recompiler
checks the instruction text of each site against the original when it builds."""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "recomp"))
import inflation  # noqa: E402

failed = 0
for at in (0x59633C, 0x5963B1, 0x596509):
    text, code = inflation.INSNS.get(at, ("", ""))
    if "rt_infl_income_d" not in code:
        print("FAIL 0x%x: no income factor (%s)" % (at, code))
        failed += 1
for at in (0x59633C, 0x5963B1):
    text, code = inflation.INSNS[at]
    if text != "fadd qword ptr [esp + 0x10]" or "ST(0) + rdf64(M, (uint32_t)(esp + 0x10u))" not in code:
        print("FAIL 0x%x: not the cash plus its random part" % at)
        failed += 1
print("inflation sites: ok" if not failed else "inflation sites: %d failed" % failed)
sys.exit(1 if failed else 0)
