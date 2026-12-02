#!/usr/bin/env python3
"""The schedules of the original: no function may write a match day or a round past the block it allocates (0.7.4).

Usage: python3 -I tests/recomp/schedule_records_check.py <cm0102.exe>

A create_schedule or create_round_table allocates N records (0x944e46; 0x41 bytes a match day, 0x68 a round) and fills
them with 0x68a160 or 0x68a1c0 (match days), 0x521e60, 0x521eb0 or 0x521f10 (rounds), the index of the record as the
second argument. The check reads the exe in order and lists each call whose constant index is not below N of the
allocation before it. Each such allocation must be an instruction that tools/recomp/league_sizes.py replaces (a larger
block), so the recompiled program cannot write past it. It sees constant indexes only (no loop counter)."""
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools", "recomp"))
from capstone import CS_ARCH_X86, CS_MODE_32, Cs  # noqa: E402

import league_sizes  # noqa: E402

RECORD = {0x68A160: 0x41, 0x68A1C0: 0x41, 0x521E60: 0x68, 0x521EB0: 0x68, 0x521F10: 0x68}
NUMBER = re.compile(r"(0x[0-9a-f]+|\d+)$")


def code(path):
    data = open(path, "rb").read()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    sec = pe + 24 + struct.unpack_from("<H", data, pe + 20)[0]
    size, va, raw, at = struct.unpack_from("<IIII", data, sec + 8)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.skipdata = True
    base = struct.unpack_from("<I", data, pe + 52)[0]
    return [(a, m, o) for a, _, m, o in md.disasm_lite(data[at:at + min(size, raw)], base + va)]


def overruns(insns):
    """[(push address, bytes, index, call address)]"""
    out, alloc = [], None
    for k, (a, m, o) in enumerate(insns):
        if m != "call" or not o.startswith("0x"):
            continue
        target = int(o, 16)
        if target == 0x944E46:
            alloc = None
            for j in range(k - 1, max(k - 8, 0), -1):
                if insns[j][1] == "push":
                    if NUMBER.match(insns[j][2]):
                        alloc = (insns[j][0], int(insns[j][2], 0))
                    break
        elif target in RECORD and alloc and alloc[1] % RECORD[target] == 0:
            pushes = []
            for j in range(k - 1, max(k - 30, 0), -1):
                if insns[j][1] == "call" or len(pushes) == 2:
                    break
                if insns[j][1] == "push":
                    pushes.append(insns[j][2])
            if len(pushes) == 2 and NUMBER.match(pushes[1]):
                index = int(pushes[1], 0)
                if index >= alloc[1] // RECORD[target]:
                    out.append((alloc[0], alloc[1], index, a))
    return out


def main(argv):
    found = overruns(code(argv[1]))
    # The replaced instruction must give another size than the original's: a row that still pushes it is no fix.
    bad = [f for f in found if f[0] not in league_sizes.INSNS or f"W32(esp, {f[1]:#x})" in league_sizes.INSNS[f[0]][1]
           or f"W32(esp, {f[1]})" in league_sizes.INSNS[f[0]][1] or league_sizes.INSNS[f[0]][0] == league_sizes.INSNS[f[0]][1]]
    for push, size, index, call in bad:
        print(f"FAIL record {index} written at {call:#x} into the block of {size:#x} bytes of {push:#x}")
    print(f"{len(found)} writes past a block in the original, {len(bad)} with the original's block")
    # The one known in 3.9.68: RusPrm::create_schedule 0x7ead50. None means that the check reads nothing.
    if [f[0] for f in found] != [0x7EAD88]:
        print("FAIL the writes past a block are not the known one (0x7ead88):", [hex(f[0]) for f in found])
        return 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
