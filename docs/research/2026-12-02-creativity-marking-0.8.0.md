# Creativity and Marking in the match engine (0.8.0 slice 11)

Read in the disassembly of `clean-3968/cm0102.exe`. Code: `src/recomp_rt/win/creativity_marking.c`, `tools/recomp/creativity_marking.py`.

## Creativity

`MATCH_PLAYER::calc_match_attributes` 0x6ec010 reads the Creativity byte +0x43 at 0x6eda08 and keeps a value in [esp+0x28], which 0x6edab5 uses for the match value +0xf1.

- Byte of 10 or less: stored as it is (0x6eda57).
- Above 10 with a CA under 80: 10 + 0.75 (byte - 10). CA of 80 to 124: 10 + 0.85 (byte - 10).
- Above 10 with a CA of 125 or more: 0x6eda39 jumps to 0x6eda66, after the store. The local still holds Reflexes +0x3a from 0x6ed95f..0x6ed96f.

With the rule option on, the last case goes to 0x6eda57 and uses Creativity as it is.

## Marking and Positioning

`MATCH_PLAYER::calc_ratings` 0x6eecb0 stores trunc(max(2, pen/3 + value + 4)) in one byte, with no upper limit: Positioning +0xcd in +0x110 (0x6ef604..0x6ef644) and Marking +0xb5 in +0x112 (0x6ef698..0x6ef6d8). Both values are 1 + 0.05 v^2.2 and can pass 123. 0x6f44a0 reads the bytes as signed limits of a random draw (0x6f44f9, 0x6f4506, 0x6f4537). A sum of 128 or more is negative there.

With the rule option on, a sum above 127 is stored as 127, the most that the byte can hold. Smaller sums do not change.

The byte +0x111 at 0x6ef692 is Off The Ball (+0xb9, player byte +0x33), not Marking. Off The Ball is 0.65 v + 7 (0x6ed310..0x6ed3cc) and stays well under 127, so it has no limit here.
