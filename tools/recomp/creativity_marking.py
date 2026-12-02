"""The rule option "Creativity and marking fixes" (0.8.0 slice 11; src/recomp_rt/win/creativity_marking.c). The doc is
docs/research/2026-12-02-creativity-marking-0.8.0.md.

Creativity. MATCH_PLAYER::calc_match_attributes 0x6ec010 takes a player's Creativity byte +0x43 (0x6eda08) into the
local [esp + 0x28]. A byte of 10 or less goes in as it is (0x6eda0d to 0x6eda57). Above 10, a CA under 80 gives
10 + 0.75 (byte - 10) and a CA of 80 to 124 gives 10 + 0.85 (byte - 10). A CA of 125 or more jumps past the store
(0x6eda39 to 0x6eda66), so the local still holds the Reflexes byte +0x3a of 0x6ed95f..0x6ed96f. With the option on
the jump goes to 0x6eda57, which stores the byte as it is.

Marking and Positioning. MATCH_PLAYER::calc_ratings 0x6eecb0 stores the truncated sums of Positioning (+0xcd, at
0x6ef644 into +0x110) and Marking (+0xb5, at 0x6ef6d8 into +0x112) in one byte, with a lower limit of 2 and no upper
limit. 0x6f44a0 reads them as signed random limits (0x6f44f9, 0x6f4537), so a sum of 128 or more is a negative number.
With the option on a sum above 127 is stored as 127. The instruction that follows each store sets eax again or leaves
it unread (0x6ef64a, 0x6ef727).
"""

INSNS = {
    0x6EDA39: ("jge 0x6eda66", "if (!cc_l(F)) { if (rt_creativity_fix()) goto L_6eda57; goto L_6eda66; }"),
    0x6EF644: ("mov byte ptr [esi + 0x110], al", "W8(esi + 0x110u, rt_marking_byte(eax));"),
    0x6EF6D8: ("mov byte ptr [esi + 0x112], al", "W8(esi + 0x112u, rt_marking_byte(eax));"),
}
