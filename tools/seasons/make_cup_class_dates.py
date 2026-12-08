#!/usr/bin/env python3
"""Makes tests/seasons/cup_class_dates.h: the round dates of the cup classes of the original, by year (0.7.4 slice 24).

Usage: python make_cup_class_dates.py <cm0102.exe of 3.9.68>     (needs unicorn and pefile)

It runs the class's own create_round_table or create_schedule (the functions of season_kind_cups.c and season_cup_engine.c) in
an emulator, with malloc 0x944e46 and atexit 0x94627a replaced and the year at +0x40 set, and reads the rounds: +0 the draw day and +2 its
year, +3 the first match day and +5 its year, +0x21 the legs, +0x22 the days to the second leg (0x68 bytes a round).
The host test season_cups plans every row of the cup table on these dates, so a row that does not fit its class fails."""
import os
import struct
import sys

import pefile
from unicorn import UC_ARCH_X86, UC_MODE_32, Uc, UcError
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EIP, UC_X86_REG_ESP

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests", "seasons", "cup_class_dates.h")
# file, function, the stage asked for
CLASSES = [("bel_fa_cup", 0x41D310, 0xFF), ("den_cup", 0x550C70, 0xFF), ("fin_cup", 0x592510, 0xFF),
           ("gre_cup", 0x5E8BF0, 0xA), ("hol_cup", 0x5F36E0, 0x13), ("ita_c_cup", 0x63CF90, 0xF),
           ("ita_cup", 0x63EC50, 7), ("jap_emp_cup", 0x661FF0, 0xFF), ("jap_j_cup", 0x665640, 0xFF),
           ("kor_league_cup", 0x66C240, 1), ("nir_cup", 0x78A870, 0xFF), ("pol_lge_cup", 0x7CA7A0, 0xFF),
           ("rus_cup", 0x7E9530, 0xFF), ("sco_chal_cup", 0x7ECC40, 0xFF), ("sco_fa_cup", 0x7ED5D0, 0xFF),
           ("spa_cup", 0x84D220, 0xFF), ("tur_cup", 0x8FC670, 0xFF), ("wel_lge_cup", 0x9261E0, 5),
           # 0.8.3 (G7, issue 142): the Cup classes whose create_round_table season_kind_cups.c wraps for engine rows
           ("bra_cup", 0x427700, 0xFF), ("cro_cup", 0x517740, 0xFF), ("eng_cc_cup", 0x56C570, 0xFF),
           ("eng_fa_cup", 0x56F320, 0xFF), ("eng_fa_trophy", 0x570EC0, 0xFF), ("fra_cup", 0x5BA3F0, 0xFF),
           ("fra_lge_cup", 0x5BCC40, 0xFF), ("ger_lge_cup", 0x5DC3A0, 0xFF), ("ire_chal_cup", 0x634360, 0xFF),
           ("ire_pres_cup", 0x639530, 0xFF), ("kor_fa_cup", 0x66A720, 0xFF), ("pol_cup", 0x7C8040, 0xFF),
           ("por_cup", 0x7CDC40, 0xFF), ("sco_lge_cup", 0x7EFCB0, 0xFF), ("usa_open_cup", 0x90B170, 0xFF),
           ("wel_cup", 0x9246E0, 0xFF)]
FIRST, LAST = 2002, 2032
OBJ, BUF, HEAP, STACK, END = 0x20000000, 0x20010000, 0x21000000, 0x22000000, 0x23000000


def rounds(uc, func, stage, year):
    uc.mem_write(OBJ, b"\0" * 0x400)
    uc.mem_write(OBJ + 0x40, struct.pack("<h", year))
    uc.mem_write(BUF, b"\0" * 64)
    uc.mem_write(HEAP, b"\0" * 0x10000)
    esp = STACK + 0x80000
    # the fs:[0] frames of some functions: segment 0 maps to linear 0
    uc.mem_write(esp, struct.pack("<IIIII", END, stage | 0xFFFFFF00 if stage == 0xFF else stage, BUF, BUF + 16, BUF + 32))
    uc.reg_write(UC_X86_REG_ESP, esp)
    uc.reg_write(UC_X86_REG_ECX, OBJ)
    uc.emu_start(func, END, count=2000000)
    count = struct.unpack("<h", uc.mem_read(BUF, 2))[0]
    table = uc.reg_read(UC_X86_REG_EAX)
    out = []
    for r in range(count):
        rec = uc.mem_read(table + 0x68 * r, 0x68)
        draw, dy, match, my = struct.unpack("<hbhb", rec[0:6])
        out.append((draw, dy, match, my, rec[0x22] if rec[0x21] == 2 else 0))
    return out


def main(argv):
    pe = pefile.PE(argv[1])
    base = pe.OPTIONAL_HEADER.ImageBase
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    size = (pe.OPTIONAL_HEADER.SizeOfImage + 0xFFFF) & ~0xFFFF
    uc.mem_map(0, 0x10000)
    uc.mem_map(base, size)
    uc.mem_write(base, pe.get_memory_mapped_image())
    for at in (OBJ, HEAP, STACK):
        uc.mem_map(at, 0x100000)
    uc.mem_map(END, 0x1000)

    uc.mem_write(0x944E46, b"\xb8" + struct.pack("<I", HEAP) + b"\xc3")     # malloc: one block (mov eax, HEAP; ret)
    uc.mem_write(0x94627A, b"\x31\xc0\xc3")     # atexit of a static of the date code (0x54c924)
    lines = ["/* The round dates of the cup classes of the original by year. Made by tools/seasons/make_cup_class_dates.py from",
             " * the 3.9.68 executable: do not edit by hand. Each round: the draw day of the year and its year after the season,",
             " * the first match day and its year, the days to the second leg (0 for one match). */",
             "typedef struct { short draw; signed char dy; short match; signed char my; unsigned char gap; } ClassRound;",
             "typedef struct { const char *file; int year, rounds; ClassRound r[12]; } ClassDates;",
             "static const ClassDates class_dates[] = {"]
    for file, func, stage in CLASSES:
        for year in range(FIRST, LAST + 1):
            try:
                t = rounds(uc, func, stage, year)
            except UcError as e:
                raise SystemExit(f"{file} {year}: {e} at {uc.reg_read(UC_X86_REG_EIP):#x}")
            lines.append(f'    {{"{file}", {year}, {len(t)}, {{' + ", ".join("{%d, %d, %d, %d, %d}" % x for x in t) + "}},")
    lines += ["};", ""]
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    print("wrote", OUT, len(lines))


if __name__ == "__main__":
    main(sys.argv)
