# Bench of 15: engine paths for a bench over 9 (design)

Read in the original (clean 3.9.68 cm0102.exe, capstone) and the generated code. Esp offsets are corrected for pushes. Every change below is active only when `rt_bench_engine_loop_rows() > 20` (bench cap over 9); with a bench of 9 each helper returns the original address or value, so play stays the same.

Shared helper: buffers that exist only in expanded play return their original address while loop rows are 20, else a buffer from `win_static_alloc` (`XB(original)`).

## 1. Bench cap and filling rows (init_match 0x6b7f20)

- `PATCHES[0x6B7FEB] = (9, 'rt_bench_engine_loop_rows() - 11u')` (`cmp al, 9`); `PATCHES[0x6B7FF9] = (0xfff9, 'rt_bench_engine_loop_rows() > 20u ? 0xfff0u : 0xfff9u')` (`and ecx, 0xfff9`); `PATCHES[0x6B7FFF] = (9, 'rt_bench_engine_loop_rows() - 11u')` (`or ecx, 9`). No flags read before `and edx, 0xf0` at 0x6b8009. Keep the substitutions-allowed clamp 0x6b800f.
- 0x6dbac0: MATCH_MAN+0x17 = min(allowed, selected - 11), stays <= 9.
- place_selected_players 0x6dbb80 walks slots 0..10+named via 0x8968f0 and places each with 0x6e0d00 (bound 0x6e0d0f already patched) into bank[side][slot] (MATCH_MAN+0x23 + slot*0x1be).
- Prerequisite: 0x6dbb80 (0x8968f0), pick_team (0x8972c0 at 0x6dccfa, 0x897760 at 0x6dd71f) and make_substitutions (0x897760 at 0x6e1927) pass slots up to 25 to the selection store: the selection layout must be on whenever the cap is over 9.
- pick_team 0x6dbc50: all slot arrays in its frame are large enough (bytes 0xb4: 52; words 0xe8: 50; dwords 0x14c: 50; words 0x214: 50; 0x36c: >140; 8-byte 0x5bc: 48) except the row flags at [esp+0x90] (20 bytes; live locals at 0xa4..0xb4, 0x6dbe15 builds an object at 0xa4). Sites: clear 0x6dbd6f..0x6dbd9c (five dword stores 0x90..0xa0), write 0x6dcd10, read 0x6dd08d, walk 0x6dd643 (0x6dd651, `inc edi` 0x6dd68f). Redirect to a 28-byte buffer PF(original):
  - `INSNS[0x6DBD6F] = ("mov dword ptr [esp + 0x90], edx", "W32(esp + 0x90u, edx); rt_bench_pick_flags_clear();")`
  - `INSNS[0x6DCD10] = ("mov byte ptr [esp + ecx + 0x90], bl", "W8(PF(esp + 0x90u) + ecx, ebx);")`
  - `INSNS[0x6DD08D] = ("mov al, byte ptr [esp + esi + 0x90]", "eax = (eax & 0xffffff00u) | R8(PF(esp + 0x90u) + esi);")`
  - `INSNS[0x6DD643] = ("lea edi, [esp + 0x90]", "edi = PF(esp + 0x90u);")`
- Computer picker 0x6e8910: 50-entry local arrays; named + extras bounded by the squad (not read in full).

## 2. make_substitutions 0x6e1090 (frame 0x4d4)

- List A at [esp+0x40] holds k + unused bench, k = min(MATCH_MAN+0x17, count) <= 9: up to 24 entries; 20..23 would overwrite 0x90 and the 0x6e2000 output at 0x1e4. Other arrays (0x2c, 0x90, 0xa4, 0xcc, 0x1e4, 0x234, 0xf4, 0x144) are indexed below k or by players on/off (<= k): fine. 0x6e2000 mallocs by count; its local list at 0x6c holds 50.
- Array A sites: 0x6e10b5 (count), 0x6e10bc, 0x6e10e4, 0x6e10ff and 0x6e1111 (`lea [esp+0x48]` after two pushes), 0x6e1146, 0x6e116c, 0x6e119a, 0x6e1226, 0x6e124e. Array B ([esp+0x194]): 0x6e1259 (`[esp+eax+0x190]` after `add eax,4`), 0x6e140c (`lea eax,[esp+0x1c8]` at 13 pushes, first argument of 0x6e2000), 0x6e1428.
- Fix with two 28-dword buffers SA/SB:
  - `PATCHES[0x6E10B5] = (0x14, 'rt_bench_engine_loop_rows() > 20u ? 28u : 20u')`; `PATCHES[0x6E10C7] = (0x14, 'rt_bench_engine_loop_rows()')`
  - `INSNS[0x6E10BC] = ("lea edi, [esp + 0x40]", "edi = SA(esp + 0x40u);")`; `INSNS[0x6E10FF] = ("lea eax, [esp + 0x48]", "eax = SA(esp + 0x48u);")`; 0x6E1111 the same with edx
  - `INSNS[0x6E10E4] = ("mov dword ptr [esp + ecx*4 + 0x40], eax", "W32(SA(esp + 0x40u) + ecx * 4u, eax);")`; 0x6E1226 the same with edx
  - `INSNS[0x6E1146] = ("mov ecx, dword ptr [esp + edi*4 + 0x40]", "ecx = R32(SA(esp + 0x40u) + edi * 4u);")`; 0x6E116C the same; 0x6E119A into eax
  - `INSNS[0x6E124E] = ("mov edx, dword ptr [esp + eax + 0x40]", "edx = R32(SA(esp + 0x40u) + eax);")`
  - `INSNS[0x6E1259] = ("mov dword ptr [esp + eax + 0x190], edx", "W32(SB(esp + 0x194u) + eax - 4u, edx);")`
  - `INSNS[0x6E140C] = ("lea eax, [esp + 0x1c8]", "eax = SB(esp + 0x1c8u);")`; `INSNS[0x6E1428] = ("lea ebp, [esp + 0x194]", "ebp = SB(esp + 0x194u);")`
  - SA/SB ignore their argument when expanded (the function is not re-entered). Loops 0x6e1448, 0x6e190e, 0x6e1aa0 already patched; 0x6e1aa0's lists are bounded by players on the pitch.

## 3. Action list +0x8f7e: no change

0x6bd760 adds only players on the pitch (+0x19 >= 0; 0x6bd7a2, 0x6bd7ed), at most 22; 0x6ba589 re-appends only while the index is below 22 (0x6ba57b). At most 44 of 45 slots whatever the bench. Readers 0x6ba138..0x6ba18d, 0x6ba335..0x6ba364, 0x6ba582..0x6ba598, 0x6ba699, 0x6bd76c..0x6bd831. Optional guard at 0x6bd7ad, 0x6bd7f8, 0x6ba589.

## 4. Other fixed-size engine arrays: none besides the marks

+0x453a (11 dwords a side, count +0x4592+side): substitutes who came on, writer 0x6cdd00 (from 0x6e150c, 0x8ac45a), at most 9. Not indexed by row: +0x8f02..+0x8f66, +0xf5bc, +0x8ebc/+0x8ec4/+0x476a/+0xf56e/+0x8d46, +0xf5e2. Stack arrays in row-loop functions: 0x6c54a0 by side, 0x6e1aa0 by players on the pitch, 0x6e2000 50, 0x6e8910 50.

## 5. fill_match_record 0x729ff0 (record keeps 20 rows)

- +0x33 (0x72a672) is the kit (0x6d47e0, +0x8d4f/+0x8d50 by 0x6b862c), not a row: leave it.
- +0x34 is the captain's slot (match player byte 0 = slot, 0x6eaece): 0x72a6e0 via bank[side][0x897590 slot], 0x72a6e8 via engine +0xf5cd + side*0x36 (0x6b8c62). Event byte [1] is event +5 (slot), side = +6 != 0: loads 0x72a2e6, 0x72a30f, 0x72a338, 0x72a361, 0x72a38a (cl), 0x72a3ea, 0x72a420 (dl), 0x72a450 (cl). Fallback shirt number = row+1 (`mov al, bl` 0x72a83d): make it slot+1.
- Helpers (stateless, rescan the side's rows): RS(eng, side, row): identity unless some slot >= 20 of the side has staff; then slots 0..10, slots >= 11 that came on (+0x19 not 0xff; 0xfe needs checking, 0x6eb061 sets 0xfe for unavailable players), then unused named players (those with events first); rows past the count -> empty slot 27. RR(eng, side, slot): inverse, 0xff if unmapped.
  - `INSNS[0x72A7D6] = ("mov al, byte ptr [esp + 0x17]", "edi = rt_bench_match_player(R32(esp + 0x22cu), (int32_t)ebp, RS(R32(esp + 0x22cu), ebp, ebx)) + 0x69u; eax = (eax & 0xffffff00u) | R8(esp + 0x17u);")` (loop head, `jl` at 0x72a9b3, ebp = side; makes 0x72a7cf and `add edi, 0x1be` 0x72a9a7 moot; keep 0x72a9b0 at 20)
  - `INSNS[0x72A83D] = ("mov al, bl", "eax = (eax & 0xffffff00u) | RS(R32(esp + 0x22cu), ebp, ebx);")`
  - `INSNS[0x72A2E6] = ("mov cl, byte ptr [eax + 5]", "ecx = (ecx & 0xffffff00u) | RR(R32(esp + 0x22cu), R8(eax + 6u) != 0, R8(eax + 5u));")` and the same for the other seven loads
  - `INSNS[0x72A6E0] = ("mov byte ptr [esi + 0x34], dl", "W8(esi + 0x34u, RR(ebp, (int8_t)ebx, edx & 0xffu));")`; 0x72A6E8 the same with al (ebp = engine, bl = side)

## 6. Unrolled walks

- 0x6c30e0 find_nearest_outfield_player (thiscall side, col, row, ignore_delay; ret 0x10): per row skip if +0x19 < 0, if 0x717410 returns ax == 1 (goalkeeper), or if !ignore and (int8)+0x2b > 1; return at once on distance 0.0, else first d < best (float, starts 5000.0 = [0x968db0]); return player or 0. Callees pure: 0x717410 -> 0x6c38c0 reads [[eng + side*4 + 0x8ebc] + pos*2] for pos 0..10, else 0, 0 if +0x19e is 0; 0x6f09b0 reads float[0xa15e44 + 4*(|+0x103 - row|*9 + |+0x102 - col|)]. RT_WRAP: o_ when loop rows are 20, else a C loop over loop rows, rt_ret_stdcall(p, 4), keep the float rounding.
- 0x6c3aa0 update_offside_lines (ecx = engine, plain ret): side 1 from bl = 6, max of (int8)+0x103 over players with +0x19 >= 0 and role != 1, [+0x8eaf] = bl+1; side 0 from bl = 5, min, [+0x8eb0] = bl-1. Same wrap.
