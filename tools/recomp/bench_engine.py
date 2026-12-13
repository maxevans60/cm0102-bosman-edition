"""Bench of 15: the match engine's bank of match players moves to the end of the engine.

Each entry comes from a reading of its function in the original and a scan of every displacement into the
original bank +0x4796..+0x8d46 and marks +0x8eda..+0x8f02 in the engine (0x6b3c10..0x72b200) and the
Tactics_Screen engine reads (x2 forms at +0x4796). The
layout is in src/recomp_rt/bench_layout.h: 28 rows a side at +0xf640, marks after them, no other
field moves. With rt_bench_engine_on = 0 every expression is the original constant.

Not here, on purpose (each needs more than a constant while the bench can be over 9):
make_substitutions 0x6e1090 (0x6e10b5, 0x6e10c7: 20-entry local arrays), fill_match_record
0x72a9b0 (20-row match record), the unrolled 20-row walks 0x6c30e0 and 0x6c3aa0, pick_team
0x6dbc50's 20 row flags at [esp+0x90]. With a bench of 9 or fewer they see the same rows as before.
"""

PATCHES = {}
INSNS = {}

# Loop bounds: a loop over one side visits rt_bench_engine_loop_rows() (20 while the bench is at most 9,
# so play is unchanged: 0x6bd760 draws a random number for every row). These five walk both sides in
# one pass with one pointer and need the full stride (read in 0x6b98c0, 0x6bbf60 and 0x6ce460), as
# does 0x6c432a in 0x6c4290: 0x6B99B3, 0x6BBFFD, 0x6CE4F2, 0x6CE6CA, 0x6CE8A2.

# Engine constructor 0x6b7e50 and destructor 0x6b97a0: the bank's count. Its base is a
# displacement (0x6b7e75) or an add (0x6b9886) in the tables below.
PATCHES[0x6B7E73] = (40, '2u * rt_bench_engine_rows()')   # push 0x28
PATCHES[0x6B9884] = (40, '2u * rt_bench_engine_rows()')   # push 0x28

# get_match_player 0x6c2fe0 and count_players_on_pitch 0x6cbbb0 (read in full).
INSNS[0x6C2FFE] = ("lea eax, [ecx + edx*2 + 0x4796]",
                   "eax = rt_bench_match_player(ecx, (int8_t)R8(esp + 4u), (int8_t)R8(esp + 8u));")
INSNS[0x6CBBCF] = ("lea edx, [ecx + edx*8 + 0x4796]",
                   "edx = rt_bench_match_player(ecx, (int32_t)esi, 0);")
PATCHES[0x6CBBC0] = (20, 'rt_bench_engine_loop_rows()')

# The marks of one side are cleared as five dwords (0x6be6a5..0x6be6b0); 28 rows need seven.
INSNS[0x6BE6B0] = ("mov dword ptr [eax + 0x10], ecx",
                   "W32(eax + 0x10u, ecx); if (rt_bench_engine_on) { W32(eax + 0x14u, ecx); W32(eax + 0x18u, ecx); }")

PATCHES.update({
    0x6B4A48: (0xf63b, 'rt_bench_engine_alloc()'),  # 6b4360 push 0xf63b
    0x6B52FE: (0xf63b, 'rt_bench_engine_alloc()'),  # 6b5260 push 0xf63b
    0x6B5BC6: (0xf63b, 'rt_bench_engine_alloc()'),  # 6b5a70 push 0xf63b
    0x6B6B00: (0xf63b, 'rt_bench_engine_alloc()'),  # 6b6970 push 0xf63b
    0x6B7E75: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b7e50 lea eax, [esi + 0x4796]
    0x6B8849: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b7f20 lea edx, [ebx + 0x4796]
    0x6B899B: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6b7f20 lea edx, [ebx + 0x6a6e]
    0x6B8C15: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b7f20 lea eax, [ebx + ecx*2 + 0x4796]
    0x6B8C54: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b7f20 mov dl, byte ptr [ebx + ecx*2 + 0x4796]
    0x6B8C5B: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b7f20 lea eax, [ebx + ecx*2 + 0x4796]
    0x6B8CA5: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6b7f20 lea eax, [ebx + ecx*2 + 0x6a6e]
    0x6B8CE4: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6b7f20 mov dl, byte ptr [ebx + ecx*2 + 0x6a6e]
    0x6B8CEB: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6b7f20 lea eax, [ebx + ecx*2 + 0x6a6e]
    0x6B8DC6: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6b7f20 lea edx, [ebx + ecx*8 + 0x4796]
    0x6B929E: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b7f20 lea edx, [ebx + ecx*2 + 0x4796]
    0x6B95C8: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b7f20 lea edx, [ebx + ecx*2 + 0x4796]
    0x6B96F6: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b7f20 lea edx, [ebx + ecx*2 + 0x4796]
    0x6B9725: (0x14, 'rt_bench_engine_loop_rows()'),  # 6b7f20 cmp eax, 0x14
    0x6B9886: (0x4796, 'rt_bench_engine_bank()'),  # 6b97a0 add r, 0x4796: bank base
    0x6B99A8: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6b98c0 lea eax, [esi + 0x47af]
    0x6B99B3: (0x14, 'rt_bench_engine_rows()'),  # 6b98c0 mov ecx, 0x14
    0x6B9BF7: (0x14, 'rt_bench_engine_loop_rows()'),  # 6b98c0 push 0x14
    0x6B9C30: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6b98c0 mov cl, byte ptr [esi + ecx*2 + 0x47af]
    0x6B9C46: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b98c0 lea ecx, [eax + 0x4796]
    0x6B9C7B: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6b98c0 mov cl, byte ptr [esi + ecx*2 + 0x47af]
    0x6B9C86: (0x4796, 'rt_bench_engine_bank()'),  # 6b98c0 add r, 0x4796: bank base
    0x6B9F00: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b98c0 lea edi, [esi + 0x4796]
    0x6B9F06: (0x14, 'rt_bench_engine_loop_rows()'),  # 6b98c0 mov ebx, 0x14
    0x6B9F22: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6b98c0 lea edi, [esi + 0x6a6e]
    0x6B9F28: (0x14, 'rt_bench_engine_loop_rows()'),  # 6b98c0 mov ebx, 0x14
    0x6B9FD8: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6b98c0 lea edi, [esi + 0x4796]
    0x6B9FDE: (0x14, 'rt_bench_engine_loop_rows()'),  # 6b98c0 mov ebx, 0x14
    0x6B9FFA: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6b98c0 lea edi, [esi + 0x6a6e]
    0x6BA000: (0x14, 'rt_bench_engine_loop_rows()'),  # 6b98c0 mov ebx, 0x14
    0x6BB0D9: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bac40 mov ebx, 0x14
    0x6BB0F3: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6bac40 lea edi, [esi + ecx*8 + 0x4796]
    0x6BB6A9: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bac40 mov ebx, 0x14
    0x6BB6C3: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6bac40 lea edi, [esi + ecx*8 + 0x4796]
    0x6BB8E7: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bb8d0 mov edi, 0x14
    0x6BB8F6: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6bb8d0 lea esi, [ecx + eax*8 + 0x4796]
    0x6BB96A: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bb950 mov edi, 0x14
    0x6BB972: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6bb950 lea esi, [ecx + eax*8 + 0x4796]
    0x6BBB6E: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bbb60 mov dword ptr [esp + 0x18], 0x14
    0x6BBB9C: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6bbb60 lea ebp, [edi + eax*8 + 0x4796]
    0x6BBD17: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bbb60 lea edx, [edi + ecx*2 + 0x4796]
    0x6BBDD4: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bbb60 lea edx, [edi + ecx*2 + 0x4796]
    0x6BBE0B: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bbb60 mov edi, 0x14
    0x6BBF75: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6bbf60 lea esi, [ebp + 0x47af]
    0x6BBFE1: (0x47ff, 'rt_bench_bank_disp(0x47ffu)'),  # 6bbf60 mov edx, dword ptr [ebp + ecx*2 + 0x47ff]
    0x6BBFFD: (0x14, 'rt_bench_engine_rows()'),  # 6bbf60 cmp al, 0x14
    0x6BC234: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bc030 mov edi, 0x14
    0x6BC23C: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6bc030 lea esi, [ebp + eax*8 + 0x4796]
    0x6BC636: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bc030 mov dword ptr [esp + 0x30], 0x14
    0x6BC646: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6bc030 lea esi, [ebp + ecx*8 + 0x4796]
    0x6BD310: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6bce80 lea esi, [edx + ecx*8 + 0x4796]
    0x6BD362: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bce80 cmp bl, 0x14
    0x6BD630: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6bd5b0 lea esi, [edi + edx*8 + 0x4796]
    0x6BD698: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd5b0 cmp edi, 0x14
    0x6BD767: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd760 mov ebx, 0x14
    0x6BD794: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd760 lea ecx, [esi + edx*2 + 0x4796]
    0x6BD79B: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6bd760 mov dl, byte ptr [esi + edx*2 + 0x47af]
    0x6BD7DF: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd760 lea eax, [esi + ecx*2 + 0x4796]
    0x6BD7E6: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6bd760 mov cl, byte ptr [esi + ecx*2 + 0x47af]
    0x6BD9EB: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd930 lea edi, [esi + 0x4796]
    0x6BD9F1: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDA08: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6bd930 lea edi, [esi + 0x6a6e]
    0x6BDA0E: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDB45: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd930 lea edi, [esi + 0x4796]
    0x6BDB4B: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDB62: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6bd930 lea edi, [esi + 0x6a6e]
    0x6BDB68: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDC0B: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd930 lea edi, [esi + 0x4796]
    0x6BDC11: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDC28: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6bd930 lea edi, [esi + 0x6a6e]
    0x6BDC2E: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDCF9: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd930 lea edi, [esi + 0x4796]
    0x6BDCFF: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDD16: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6bd930 lea edi, [esi + 0x6a6e]
    0x6BDD1C: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDDEC: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd930 lea edi, [esi + 0x4796]
    0x6BDDF2: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDE09: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6bd930 lea edi, [esi + 0x6a6e]
    0x6BDE0F: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebp, 0x14
    0x6BDFA2: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd930 lea edi, [esi + 0x4796]
    0x6BDFA8: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebx, 0x14
    0x6BDFBF: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6bd930 lea edi, [esi + 0x6a6e]
    0x6BDFC5: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebx, 0x14
    0x6BE042: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6bd930 lea edi, [esi + 0x4796]
    0x6BE048: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebx, 0x14
    0x6BE05F: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6bd930 lea edi, [esi + 0x6a6e]
    0x6BE065: (0x14, 'rt_bench_engine_loop_rows()'),  # 6bd930 mov ebx, 0x14
    0x6BE2B7: (0x47b1, 'rt_bench_bank_disp_x8(ecx, 0x47b1u)'),  # 6be120 lea eax, [esi + ecx*8 + 0x47b1]
    0x6BE2E5: (0x14, 'rt_bench_engine_loop_rows()'),  # 6be120 cmp dl, 0x14
    0x6BE529: (0xa, 'rt_bench_engine_rows() / 2u'),  # 6be520 mov ecx, 0xa (two sides of marks, in dwords)
    0x6BE52E: (0x8eda, 'rt_bench_engine_marks()'),  # 6be520 lea edi, [ebp + 0x8eda]
    0x6BE674: (0x8eda, 'rt_bench_marks_disp_x4(edx)'),  # 6be520 mov byte ptr [ecx + edx*4 + 0x8eda], 1
    0x6BE682: (0x8eda, 'rt_bench_engine_marks()'),  # 6be520 lea eax, [ebp + 0x8eda]
    0x6BE69E: (0x8eda, 'rt_bench_marks_disp_x4(eax)'),  # 6be520 lea eax, [ebp + eax*4 + 0x8eda]
    0x6BE6D4: (0x8eda, 'rt_bench_marks_disp_x4(ecx)'),  # 6be520 mov byte ptr [eax + ecx*4 + 0x8eda], 1
    0x6BE96A: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6be710 lea edi, [esi + ecx*2 + 0x4796]
    0x6BE9BB: (0x8eda, 'rt_bench_marks_disp_x4(ecx)'),  # 6be710 mov byte ptr [eax + ecx*4 + 0x8eda], 1
    0x6BEB79: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6be710 lea ebp, [esi + 0x4796]
    0x6BEB7F: (0x14, 'rt_bench_engine_loop_rows()'),  # 6be710 mov dword ptr [esp + 0x18], 0x14
    0x6BEBAC: (0x22d8, 'rt_bench_side_stride()'),  # 6be710 lea ebx, [ebp + 0x22d8]
    0x6BEBBC: (0x22f1, 'rt_bench_side_stride() + 25u'),  # 6be710 mov al, byte ptr [ebp + 0x22f1]
    0x6BEC49: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6be710 lea ebp, [esi + 0x4796]
    0x6BEC4F: (0x14, 'rt_bench_engine_loop_rows()'),  # 6be710 mov dword ptr [esp + 0x18], 0x14
    0x6BEC7C: (0x22d8, 'rt_bench_side_stride()'),  # 6be710 lea ebx, [ebp + 0x22d8]
    0x6BEC8C: (0x22f1, 'rt_bench_side_stride() + 25u'),  # 6be710 mov al, byte ptr [ebp + 0x22f1]
    0x6BF120: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 push 0x14
    0x6BF13F: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6beeb0 mov cl, byte ptr [esi + edx*2 + 0x47af]
    0x6BF18C: (0x485b, 'rt_bench_bank_disp(0x485bu)'),  # 6beeb0 fld dword ptr [edi + 0x485b]
    0x6BF1D1: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [edi + 0x47cb], 0x28
    0x6BF1DB: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [edi + 0x47cb], -0x1e
    0x6BF29C: (0x4873, 'rt_bench_bank_disp(0x4873u)'),  # 6beeb0 fld dword ptr [ebx + 0x4873]
    0x6BF2D7: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [ebx + 0x47cb], 0x28
    0x6BF2E8: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [ebx + 0x47cb], -0xa
    0x6BF34D: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 push 0x14
    0x6BF374: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6beeb0 mov cl, byte ptr [esi + edx*2 + 0x47af]
    0x6BF3BA: (0x4843, 'rt_bench_bank_disp(0x4843u)'),  # 6beeb0 fld dword ptr [ebx + 0x4843]
    0x6BF402: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [ebx + 0x47cb], 0x14
    0x6BF40C: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [ebx + 0x47cb], -8
    0x6BF463: (0x484f, 'rt_bench_bank_disp(0x484fu)'),  # 6beeb0 fld dword ptr [esi + ecx*2 + 0x484f]
    0x6BF496: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [eax + 0x47cb], -0xf
    0x6BF557: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [esi + ecx*2 + 0x47cb], 0xff06
    0x6BF561: (0x47b9, 'rt_bench_bank_disp(0x47b9u)'),  # 6beeb0 mov dl, byte ptr [esi + ecx*2 + 0x47b9]
    0x6BF56D: (0x47b9, 'rt_bench_bank_disp(0x47b9u)'),  # 6beeb0 mov byte ptr [eax + 0x47b9], dl
    0x6BF57B: (0x4796, 'rt_bench_engine_bank()'),  # 6beeb0 add r, 0x4796: bank base
    0x6BF618: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [esi + ecx*2 + 0x47cb], -0x32
    0x6BF621: (0x47ba, 'rt_bench_bank_disp(0x47bau)'),  # 6beeb0 mov bl, byte ptr [esi + ecx*2 + 0x47ba]
    0x6BF62D: (0x47ba, 'rt_bench_bank_disp(0x47bau)'),  # 6beeb0 mov byte ptr [eax + 0x47ba], bl
    0x6BF645: (0x47ba, 'rt_bench_bank_disp(0x47bau)'),  # 6beeb0 mov cl, byte ptr [eax + 0x47ba]
    0x6BF650: (0x47b9, 'rt_bench_bank_disp(0x47b9u)'),  # 6beeb0 mov dl, byte ptr [eax + 0x47b9]
    0x6BF656: (0x4796, 'rt_bench_engine_bank()'),  # 6beeb0 add r, 0x4796: bank base
    0x6BFA7C: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 mov dword ptr [esp + 0x3c], 0x14
    0x6BFA92: (0x47a2, 'rt_bench_bank_disp(0x47a2u)'),  # 6beeb0 mov al, byte ptr [esi + ecx*2 + 0x47a2]
    0x6BFA9E: (0x47a2, 'rt_bench_bank_disp(0x47a2u)'),  # 6beeb0 mov byte ptr [ebx + 0x47a2], al
    0x6BFAA4: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [ebx + 0x47cb], 0x1db
    0x6BFABE: (0x47a5, 'rt_bench_bank_disp_x8(edx, 0x47a5u)'),  # 6beeb0 lea eax, [esi + edx*8 + 0x47a5]
    0x6BFB40: (0x47a3, 'rt_bench_bank_disp(0x47a3u)'),  # 6beeb0 mov cl, byte ptr [ebx + 0x47a3]
    0x6BFB48: (0x47a3, 'rt_bench_bank_disp(0x47a3u)'),  # 6beeb0 mov byte ptr [ebx + 0x47a3], cl
    0x6BFB4E: (0x47a4, 'rt_bench_bank_disp(0x47a4u)'),  # 6beeb0 mov al, byte ptr [ebx + 0x47a4]
    0x6BFB56: (0x47a4, 'rt_bench_bank_disp(0x47a4u)'),  # 6beeb0 mov byte ptr [ebx + 0x47a4], al
    0x6BFB7F: (0x47a6, 'rt_bench_bank_disp(0x47a6u)'),  # 6beeb0 mov bl, byte ptr [esi + edx*2 + 0x47a6]
    0x6BFB8B: (0x47a6, 'rt_bench_bank_disp(0x47a6u)'),  # 6beeb0 mov byte ptr [eax + 0x47a6], bl
    0x6BFB91: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [eax + 0x47cb], 0x15e
    0x6BFBD3: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6beeb0 lea eax, [esi + ecx*8 + 0x4796]
    0x6BFBDA: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 mov ecx, 0x14
    0x6BFC08: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 mov ecx, 0x14
    0x6BFC10: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6beeb0 lea eax, [esi + edx*8 + 0x4796]
    0x6BFD08: (0x47a3, 'rt_bench_bank_disp(0x47a3u)'),  # 6beeb0 mov dl, byte ptr [esi + ecx*2 + 0x47a3]
    0x6BFD14: (0x47a3, 'rt_bench_bank_disp(0x47a3u)'),  # 6beeb0 mov byte ptr [eax + 0x47a3], dl
    0x6BFD1A: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [eax + 0x47cb], 0xfe0c
    0x6C025F: (0x6a7d, 'rt_bench_bank_disp(0x6a7du)'),  # 6beeb0 lea edi, [esi + 0x6a7d]
    0x6C0268: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 mov ebx, 0x14
    0x6C027B: (0x47a2, 'rt_bench_bank_disp(0x47a2u)'),  # 6beeb0 mov dl, byte ptr [esi + ecx*2 + 0x47a2]
    0x6C0287: (0x47a2, 'rt_bench_bank_disp(0x47a2u)'),  # 6beeb0 mov byte ptr [eax + 0x47a2], dl
    0x6C028D: (0x47cb, 'rt_bench_bank_disp(0x47cbu)'),  # 6beeb0 add word ptr [eax + 0x47cb], 0x1db
    0x6C02F7: (0x47a5, 'rt_bench_bank_disp(0x47a5u)'),  # 6beeb0 lea edi, [esi + 0x47a5]
    0x6C0300: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 mov ebx, 0x14
    0x6C0313: (0x6a7a, 'rt_bench_bank_disp(0x6a7au)'),  # 6beeb0 mov dl, byte ptr [esi + ecx*2 + 0x6a7a]
    0x6C031F: (0x6a7a, 'rt_bench_bank_disp(0x6a7au)'),  # 6beeb0 mov byte ptr [eax + 0x6a7a], dl
    0x6C0325: (0x6aa3, 'rt_bench_bank_disp(0x6aa3u)'),  # 6beeb0 add word ptr [eax + 0x6aa3], 0x1db
    0x6C038F: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 mov dword ptr [esp + 0x44], 0x14
    0x6C03A1: (0x4803, 'rt_bench_bank_disp_x8(ecx, 0x4803u)'),  # 6beeb0 lea edi, [esi + ecx*8 + 0x4803]
    0x6C04E0: (0x47cb, 'rt_bench_bank_disp_x8(ecx, 0x47cbu)'),  # 6beeb0 lea edi, [esi + ecx*8 + 0x47cb]
    0x6C05CA: (0x14, 'rt_bench_engine_loop_rows()'),  # 6beeb0 cmp bl, 0x14
    0x6C06CB: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c06b0 mov ebx, 0x14
    0x6C06D3: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c06b0 lea esi, [ecx + eax*8 + 0x4796]
    0x6C07BA: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c07a0 mov ebx, 0x14
    0x6C07C2: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c07a0 lea esi, [ecx + eax*8 + 0x4796]
    0x6C08AB: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c0890 mov ebx, 0x14
    0x6C08B3: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c0890 lea esi, [ecx + eax*8 + 0x4796]
    0x6C099B: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c0980 mov ebx, 0x14
    0x6C09A3: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c0980 lea esi, [ecx + eax*8 + 0x4796]
    0x6C0A8B: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c0a70 mov ebx, 0x14
    0x6C0A93: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c0a70 lea esi, [ecx + eax*8 + 0x4796]
    0x6C0B8B: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c0b70 mov ebx, 0x14
    0x6C0B93: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c0b70 lea esi, [ecx + eax*8 + 0x4796]
    0x6C0CC4: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c0c60 lea esi, [edi + eax*8 + 0x4796]
    0x6C1AAE: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c0c60 cmp al, 0x14
    0x6C207B: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c2050 lea esi, [ecx + eax*8 + 0x4796]
    0x6C22EE: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c2050 cmp bl, 0x14
    0x6C233A: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c2310 lea esi, [ecx + eax*8 + 0x4796]
    0x6C23D7: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c2310 cmp bl, 0x14
    0x6C241B: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c23f0 lea esi, [ecx + eax*8 + 0x4796]
    0x6C271B: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c23f0 cmp bl, 0x14
    0x6C277A: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c2750 lea esi, [ecx + eax*8 + 0x4796]
    0x6C2863: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c2750 cmp bl, 0x14
    0x6C28AA: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c2880 lea esi, [ecx + eax*8 + 0x4796]
    0x6C2A22: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c2880 cmp bl, 0x14
    0x6C3068: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c3010 lea esi, [esi + ecx*8 + 0x4796]
    0x6C30C1: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c3010 cmp bl, 0x14
    0x6C310D: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c30e0 lea esi, [ecx + eax*8 + 0x4796]
    0x6C3114: (0x47af, 'rt_bench_bank_disp_x8(eax, 0x47afu)'),  # 6c30e0 mov al, byte ptr [ecx + eax*8 + 0x47af]
    0x6C397D: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c3950 lea esi, [ecx + eax*8 + 0x4796]
    0x6C39D6: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c3950 cmp bl, 0x14
    0x6C3A1D: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c3a00 mov edi, 0x14
    0x6C3A25: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c3a00 lea esi, [ecx + eax*8 + 0x4796]
    0x6C3AA7: (0x6a87, 'rt_bench_bank_disp(0x6a87u)'),  # 6c3aa0 mov al, byte ptr [edi + 0x6a87]
    0x6C3AAD: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6c3aa0 lea esi, [edi + 0x6a6e]
    0x6C3DDD: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6c3aa0 lea esi, [edi + 0x4796]
    0x6C41F8: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c41b0 lea esi, [ecx + eax*8 + 0x4796]
    0x6C4274: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c41b0 cmp edi, 0x14
    0x6C431C: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6c4290 lea esi, [edi + 0x4796]
    0x6C44DC: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6c4470 lea edi, [esi + edx*8 + 0x4796]
    0x6C46C0: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c4470 cmp eax, 0x14
    0x6C48A4: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6c4820 lea edx, [esi + 0x4796]
    0x6C48BE: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c4820 mov dword ptr [esp + 0x20], 0x14
    0x6C49BC: (0x22d8, 'rt_bench_side_stride()'),  # 6c4820 add ecx, 0x22d8
    0x6C4B69: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c4820 lea edi, [esi + ecx*8 + 0x4796]
    0x6C4E2C: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c4820 cmp eax, 0x14
    0x6C4F1F: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6c4ec0 lea esi, [edi + 0x4796]
    0x6C4F33: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c4ec0 mov dword ptr [esp + 0x1c], 0x14
    0x6C4FEA: (0x22d8, 'rt_bench_side_stride()'),  # 6c4ec0 add esi, 0x22d8
    0x6C5119: (0x4899, 'rt_bench_bank_disp(0x4899u)'),  # 6c50d0 lea esi, [edi + 0x4899]
    0x6C511F: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c50d0 mov ebx, 0x14
    0x6C5176: (0x21ee, 'rt_bench_side_stride() - 234u'),  # 6c50d0 mov al, byte ptr [esi + 0x21ee]
    0x6C5180: (0x21d5, 'rt_bench_side_stride() - 259u'),  # 6c50d0 lea ecx, [esi + 0x21d5]
    0x6C5198: (0x22d8, 'rt_bench_side_stride()'),  # 6c50d0 mov al, byte ptr [esi + 0x22d8]
    0x6C51A2: (0x22d7, 'rt_bench_side_stride() - 1u'),  # 6c50d0 mov al, byte ptr [esi + 0x22d7]
    0x6C51B1: (0x22d7, 'rt_bench_side_stride() - 1u'),  # 6c50d0 mov dl, byte ptr [esi + 0x22d7]
    0x6C51C1: (0x21d5, 'rt_bench_side_stride() - 259u'),  # 6c50d0 lea ecx, [esi + 0x21d5]
    0x6C523C: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6c51e0 lea eax, [ebp + 0x4796]
    0x6C5242: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c51e0 mov dword ptr [esp + 0x28], 0x14
    0x6C525F: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c51e0 lea edx, [ebp + ecx*8 + 0x4796]
    0x6C5376: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c51e0 mov edi, 0x14
    0x6C538C: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6c51e0 lea esi, [ebp + edx*8 + 0x4796]
    0x6C5613: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c54a0 lea esi, [edi + eax*8 + 0x4796]
    0x6C567C: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c54a0 cmp bl, 0x14
    0x6C5769: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c54a0 mov ebp, 0x14
    0x6C577F: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c54a0 lea esi, [edi + ecx*8 + 0x4796]
    0x6C5DEA: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c54a0 mov ebx, 0x14
    0x6C5DF9: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6c54a0 lea eax, [edi + edx*8 + 0x4796]
    0x6C5F7E: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c54a0 mov ebx, 0x14
    0x6C5F8D: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c54a0 lea eax, [edi + ecx*8 + 0x4796]
    0x6C60D8: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c54a0 mov ebx, 0x14
    0x6C60E7: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c54a0 lea eax, [edi + ecx*8 + 0x4796]
    0x6C6221: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c54a0 mov ebx, 0x14
    0x6C6230: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c54a0 lea eax, [edi + eax*8 + 0x4796]
    0x6C6BF7: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6c6a30 lea edi, [esi + edx*8 + 0x4796]
    0x6C6C49: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c6a30 cmp bl, 0x14
    0x6C6C73: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6c6a30 lea eax, [esi + edx*8 + 0x4796]
    0x6C6D3C: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c6a30 lea edi, [esi + ecx*8 + 0x4796]
    0x6C6DA1: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c6a30 cmp bl, 0x14
    0x6C735A: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6c6a30 lea edi, [esi + edx*8 + 0x4796]
    0x6C73AC: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c6a30 cmp bl, 0x14
    0x6C75ED: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c6a30 mov ebp, 0x14
    0x6C7603: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6c6a30 lea edi, [esi + edx*8 + 0x4796]
    0x6C7E85: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c6a30 mov edi, 0x14
    0x6C7E9B: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c6a30 lea eax, [esi + ecx*8 + 0x4796]
    0x6C873E: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c6a30 cmp al, 0x14
    0x6C8D2D: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c87e0 lea ecx, [edi + ecx*8 + 0x4796]
    0x6C8D34: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c87e0 mov edi, 0x14
    0x6CA62C: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c9cd0 mov ebx, 0x14
    0x6CA64A: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c9cd0 lea esi, [esi + ecx*8 + 0x4796]
    0x6CACDA: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c9cd0 mov edi, 0x14
    0x6CACF6: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6c9cd0 lea esi, [esi + eax*8 + 0x4796]
    0x6CB0E7: (0x14, 'rt_bench_engine_loop_rows()'),  # 6c9cd0 mov ebx, 0x14
    0x6CB105: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6c9cd0 lea esi, [esi + ecx*8 + 0x4796]
    0x6CB71D: (0x14, 'rt_bench_engine_loop_rows()'),  # 6cb700 mov esi, 0x14
    0x6CB725: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6cb700 lea edx, [ecx + eax*8 + 0x4796]
    0x6CB817: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6cb780 lea esi, [ebp + edx*8 + 0x4796]
    0x6CB877: (0x14, 'rt_bench_engine_loop_rows()'),  # 6cb780 cmp bl, 0x14
    0x6CB893: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6cb780 lea esi, [ebp + eax*8 + 0x4796]
    0x6CB8EB: (0x14, 'rt_bench_engine_loop_rows()'),  # 6cb780 cmp bl, 0x14
    0x6CD66B: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6cd660 lea eax, [esi + 0x4796]
    0x6CD671: (0x14, 'rt_bench_engine_loop_rows()'),  # 6cd660 mov edi, 0x14
    0x6CD6EB: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6cd660 lea eax, [esi + 0x6a6e]
    0x6CD6F1: (0x14, 'rt_bench_engine_loop_rows()'),  # 6cd660 mov edi, 0x14
    0x6CD938: (0x14, 'rt_bench_engine_loop_rows()'),  # 6cd770 mov ebp, 0x14
    0x6CD94E: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6cd770 lea edi, [esi + eax*8 + 0x4796]
    0x6CDC53: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6cda20 lea edx, [esi + ecx*2 + 0x4796]
    0x6CDF3E: (0x14, 'rt_bench_engine_loop_rows()'),  # 6cdd50 mov ebx, 0x14
    0x6CDF5B: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6cdd50 lea edi, [ebp + edx*8 + 0x4796]
    0x6CE139: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6ce110 lea esi, [ecx + 0x4796]
    0x6CE13F: (0x14, 'rt_bench_engine_loop_rows()'),  # 6ce110 mov edi, 0x14
    0x6CE1CB: (0x14, 'rt_bench_engine_loop_rows()'),  # 6ce110 cmp dl, 0x14
    0x6CE222: (0x6a6e, 'rt_bench_bank_disp(0x6a6eu)'),  # 6ce110 lea esi, [ecx + 0x6a6e]
    0x6CE228: (0x14, 'rt_bench_engine_loop_rows()'),  # 6ce110 mov edi, 0x14
    0x6CE2B4: (0x14, 'rt_bench_engine_loop_rows()'),  # 6ce110 cmp dl, 0x14
    0x6CE4AD: (0x47b1, 'rt_bench_bank_disp(0x47b1u)'),  # 6ce460 lea esi, [edi + 0x47b1]
    0x6CE4F2: (0x14, 'rt_bench_engine_rows()'),  # 6ce460 mov edi, 0x14
    0x6CE67B: (0x47b1, 'rt_bench_bank_disp(0x47b1u)'),  # 6ce460 lea esi, [edi + 0x47b1]
    0x6CE6CA: (0x14, 'rt_bench_engine_rows()'),  # 6ce460 mov edi, 0x14
    0x6CE853: (0x47b1, 'rt_bench_bank_disp(0x47b1u)'),  # 6ce460 lea esi, [edi + 0x47b1]
    0x6CE8A2: (0x14, 'rt_bench_engine_rows()'),  # 6ce460 mov edi, 0x14
    0x6CEBEE: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6ceb90 mov al, byte ptr [ebp + edi*2 + 0x47af]
    0x6CEBF8: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6ceb90 lea edi, [ebp + edi*2 + 0x4796]
    0x6CF5C8: (0x14, 'rt_bench_engine_loop_rows()'),  # 6ceb90 cmp edx, 0x14
    0x6CF72B: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6cf710 lea eax, [ecx + eax*8 + 0x4796]
    0x6CF732: (0x14, 'rt_bench_engine_loop_rows()'),  # 6cf710 mov ecx, 0x14
    0x6D0B8D: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d0b60 lea esi, [edi + eax*8 + 0x4796]
    0x6D0EB9: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6d0b60 mov cl, byte ptr [edi + edx*2 + 0x47af]
    0x6D0EC0: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6d0b60 lea eax, [edi + edx*2 + 0x4796]
    0x6D0F93: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6d0f80 lea esi, [ecx + 0x4796]
    0x6D106C: (0x22d8, 'rt_bench_side_stride()'),  # 6d0f80 add esi, 0x22d8
    0x6D10AC: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d10a0 mov dword ptr [esp + 0x18], 0x14
    0x6D10C5: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d10a0 lea esi, [ebp + eax*8 + 0x4796]
    0x6D14A2: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d1210 mov dword ptr [esp + 0x18], 0x14
    0x6D14BF: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 6d1210 lea ebp, [esi + ecx*8 + 0x4796]
    0x6D1F84: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6d1cc0 lea ecx, [ebp + 0x47af]
    0x6D1F9C: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d1cc0 cmp al, 0x14
    0x6D1FAA: (0x6a87, 'rt_bench_bank_disp(0x6a87u)'),  # 6d1cc0 lea ecx, [ebp + 0x6a87]
    0x6D1FC2: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d1cc0 cmp al, 0x14
    0x6D1FF4: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6d1cc0 lea eax, [ebp + ecx*2 + 0x4796]
    0x6D20AA: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6d1cc0 lea esi, [ebx + ecx*2 + 0x4796]
    0x6D25B2: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d1cc0 cmp dl, 0x14
    0x6D4359: (0x47af, 'rt_bench_bank_disp(0x47afu)'),  # 6d4330 mov al, byte ptr [edi + edx*2 + 0x47af]
    0x6D4362: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6d4330 lea esi, [edi + edx*2 + 0x4796]
    0x6D4398: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d4330 lea ebp, [edi + eax*8 + 0x4796]
    0x6D44F6: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4330 cmp bl, 0x14
    0x6D46F8: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4330 cmp al, 0x14
    0x6D4D2A: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6d4b70 lea ecx, [esi + edx*8 + 0x4796]
    0x6D4D31: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D4DA2: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D4DAF: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d4b70 lea ecx, [esi + eax*8 + 0x4796]
    0x6D4E30: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6d4b70 lea ecx, [esi + edx*8 + 0x4796]
    0x6D4E3C: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D4F1B: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6d4b70 lea ecx, [esi + edx*8 + 0x4796]
    0x6D4F27: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D4FF7: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6d4b70 lea ecx, [esi + edx*8 + 0x4796]
    0x6D5003: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D5101: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D5110: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d4b70 lea ecx, [esi + eax*8 + 0x4796]
    0x6D529A: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D52A9: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d4b70 lea ecx, [esi + eax*8 + 0x4796]
    0x6D5394: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6d4b70 lea ecx, [esi + edx*8 + 0x4796]
    0x6D53A0: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D54B7: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D54C6: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d4b70 lea ecx, [esi + eax*8 + 0x4796]
    0x6D5600: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d4b70 mov edx, 0x14
    0x6D560F: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d4b70 lea ecx, [esi + eax*8 + 0x4796]
    0x6D59C5: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d59b0 mov edi, 0x14
    0x6D59E0: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d59b0 lea esi, [esi + eax*8 + 0x4796]
    0x6D5A3A: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d5a10 lea esi, [esi + eax*8 + 0x4796]
    0x6D5A5B: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d5a10 cmp bl, 0x14
    0x6D5A94: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6d5a70 lea esi, [edi + eax*8 + 0x4796]
    0x6D5AD3: (0x14, 'rt_bench_engine_loop_rows()'),  # 6d5a70 cmp bl, 0x14
    0x6DDCA4: (0x14, 'rt_bench_engine_loop_rows()'),  # 6ddab0 mov ebp, 0x14
    0x6DDCBD: (0x4796, 'rt_bench_bank_disp_x8(edx, 0x4796u)'),  # 6ddab0 lea ebx, [eax + edx*8 + 0x4796]
    0x6DDD57: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6ddab0 lea esi, [ecx + eax*8 + 0x4796]
    0x6DE39B: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6ddab0 lea ebp, [edx + ecx*2 + 0x4796]
    0x6DF442: (0x14, 'rt_bench_engine_loop_rows()'),  # 6ddab0 cmp eax, 0x14
    0x6DF4B1: (0x14, 'rt_bench_engine_loop_rows()'),  # 6df460 mov dword ptr [esp + 0x24], 0x14
    0x6DF4CD: (0x4796, 'rt_bench_bank_disp_x8(eax, 0x4796u)'),  # 6df460 lea edi, [ecx + eax*8 + 0x4796]
    0x6E0D0F: (0x13, 'rt_bench_engine_loop_rows() - 1u'),  # 6e0d00 cmp al, 0x13
    0x6E1448: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e1090 cmp al, 0x14
    0x6E190E: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e1090 cmp bl, 0x14
    0x6E1A85: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e1a40 cmp bl, 0x14
    0x6E1AA6: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e1aa0 mov edx, 0x14
    0x6E1B19: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e1aa0 mov ebx, 0x14
    0x6E1C83: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e1aa0 cmp al, 0x14
    0x6E1CE5: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e1cd0 cmp cl, 0x14
    0x6E21AB: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e2000 cmp al, 0x14
    0x6E2BC7: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e2000 cmp dl, 0x14
    0x6E2C9C: (0x14, 'rt_bench_engine_loop_rows()'),  # 6e2000 cmp al, 0x14
    0x6EA813: (0x4796, 'rt_bench_engine_bank()'),  # 6ea760 add r, 0x4796: bank base
    0x6EAB05: (0x14, 'rt_bench_engine_loop_rows()'),  # 6ea760 cmp ebp, 0x14
    0x6EC0A6: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6ec010 lea edi, [edi + ecx*2 + 0x4796]
    0x6EC146: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6ec010 lea eax, [ebx + ecx*2 + 0x4796]
    0x6EEAD5: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6ec010 lea eax, [edi + ecx*2 + 0x4796]
    0x6EEADC: (0x47ff, 'rt_bench_bank_disp(0x47ffu)'),  # 6ec010 mov eax, dword ptr [edi + ecx*2 + 0x47ff]
    0x6EEB9B: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 6ec010 lea eax, [edi + ecx*2 + 0x4796]
    0x6EEBA2: (0x47ff, 'rt_bench_bank_disp(0x47ffu)'),  # 6ec010 mov eax, dword ptr [edi + ecx*2 + 0x47ff]
    0x703E68: (0x14, 'rt_bench_engine_loop_rows()'),  # 702050 mov ebp, 0x14
    0x703EA2: (0x22d8, 'rt_bench_side_stride()'),  # 702050 add ecx, 0x22d8
    0x716172: (0x4796, 'rt_bench_bank_disp_x8(ecx, 0x4796u)'),  # 7160f0 lea edi, [ebp + ecx*8 + 0x4796]
    0x71618F: (0x14, 'rt_bench_engine_loop_rows()'),  # 7160f0 cmp cl, 0x14
    0x716AAD: (0x14, 'rt_bench_engine_loop_rows()'),  # 716630 mov ebp, 0x14
    0x716AFF: (0x22d8, 'rt_bench_side_stride()'),  # 716630 add ebx, 0x22d8
    0x72A6D2: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 729ff0 mov dl, byte ptr [ebp + ecx*2 + 0x4796]
    0x72A6D9: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 729ff0 lea eax, [ebp + ecx*2 + 0x4796]
    0x72A7CF: (0x47ff, 'rt_bench_bank_disp_x8(edx, 0x47ffu)'),  # 729ff0 lea edi, [edi + edx*8 + 0x47ff]
    0x84C33E: (0xf63b, 'rt_bench_engine_alloc()'),  # 84be20 push 0xf63b
    0x8A7866: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8a7440 lea esi, [eax + ecx*2 + 0x4796]
    0x8AA318: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8aa200 lea eax, [ecx + edx*2 + 0x4796]
    0x8AAA25: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8aa9d0 lea ecx, [esi + edx*2 + 0x4796]
    0x8AAB01: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8aaaa0 lea eax, [edx + ecx*2 + 0x4796]
    0x8AAC0D: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8aabb0 lea eax, [edx + ecx*2 + 0x4796]
    0x8AAD0D: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8aacb0 lea eax, [edx + ecx*2 + 0x4796]
    0x8AAE4E: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8aadb0 lea eax, [edx + ecx*2 + 0x4796]
    0x8AB02E: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8aafd0 lea eax, [esi + edx*2 + 0x4796]
    0x8AB1B5: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ab150 lea eax, [edx + ecx*2 + 0x4796]
    0x8AB2BD: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ab260 lea eax, [edx + ecx*2 + 0x4796]
    0x8AB3C2: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ab360 lea eax, [esi + edx*2 + 0x4796]
    0x8AB594: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ab480 lea eax, [esi + edx*2 + 0x4796]
    0x8AB6F1: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ab670 lea edx, [edi + ecx*2 + 0x4796]
    0x8AB86B: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ab7e0 lea ebp, [esi + edi*2 + 0x4796]
    0x8AB880: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ab7e0 lea eax, [esi + ecx*2 + 0x4796]
    0x8AC26D: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ac100 lea esi, [edx + esi*2 + 0x4796]
    0x8AC2B7: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ac100 lea esi, [edx + esi*2 + 0x4796]
    0x8AC43D: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ac3d0 lea edi, [ecx + edi*2 + 0x4796]
    0x8AC453: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 8ac3d0 lea ebp, [ecx + edx*2 + 0x4796]
    0x95D2A5: (0x28, '2u * rt_bench_engine_rows()'),  # 95d2a0 push 0x28
    0x95D2AF: (0x4796, 'rt_bench_engine_bank()'),  # 95d2a0 add r, 0x4796: bank base
    0x95D365: (0x28, '2u * rt_bench_engine_rows()'),  # 95d360 push 0x28
    0x95D36F: (0x4796, 'rt_bench_engine_bank()'),  # 95d360 add r, 0x4796: bank base
})

# Two counters whose value equals their stack displacement: a patch would change both.
INSNS[0x6C432A] = ("mov dword ptr [esp + 0x14], 0x14", "W32(esp + 0x14u, rt_bench_engine_rows());")  # 6c4290, both sides in one walk
INSNS[0x6D0B74] = ("mov dword ptr [esp + 0x14], 0x14", "W32(esp + 0x14u, rt_bench_engine_loop_rows());")  # 6d0b60, per side

INSNS.update({
    0x6B928D: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6b7f20 lea eax, [ecx + edx*4]
    0x6B95B7: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6b7f20 lea eax, [ecx + edx*4]
    0x6B96E5: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6b7f20 lea eax, [ecx + edx*4]
    0x6B9C1C: ('lea eax, [eax + edx*4]',
        'eax = eax + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6b98c0 lea eax, [eax + edx*4]
    0x6B9C67: ('lea eax, [eax + edx*4]',
        'eax = eax + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6b98c0 lea eax, [eax + edx*4]
    0x6BBD06: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6bbb60 lea eax, [ecx + edx*4]
    0x6BBDC3: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6bbb60 lea eax, [ecx + edx*4]
    0x6BBFCE: ('lea eax, [eax + edx*4]',
        'eax = eax + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6bbf60 lea eax, [eax + edx*4]
    0x6BD783: ('lea ecx, [edi + ecx*4]',
        'ecx = edi + (int32_t)ecx/5 * rt_bench_engine_rows();'),  # 6bd760 lea ecx, [edi + ecx*4]
    0x6BD7CE: ('lea eax, [edi + edx*4]',
        'eax = edi + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6bd760 lea eax, [edi + edx*4]
    0x6BE954: ('lea eax, [edx + eax*4]',
        'eax = edx + (int32_t)eax/5 * rt_bench_engine_rows();'),  # 6be710 lea eax, [edx + eax*4]
    0x6BF10C: ('lea edi, [edi + edi*4]',
        'edi = edi * (rt_bench_engine_rows() / 4u);'),  # 6beeb0 lea edi, [edi + edi*4] (then shl 2: side*rows)
    0x6BF27B: ('lea eax, [eax + edx*4]',
        'eax = eax + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6beeb0 lea eax, [eax + edx*4]
    0x6BF330: ('lea ebx, [edi + edi*4]',
        'ebx = edi * (rt_bench_engine_rows() / 4u);'),  # 6beeb0 lea ebx, [edi + edi*4] (then shl 2: side*rows)
    0x6BF446: ('lea ecx, [edi + edi*4]',
        'ecx = edi * (rt_bench_engine_rows() / 4u);'),  # 6beeb0 lea ecx, [edi + edi*4] (then shl 2: side*rows)
    0x6BF546: ('lea eax, [edx + ecx*4]',
        'eax = edx + (int32_t)ecx/5 * rt_bench_engine_rows();'),  # 6beeb0 lea eax, [edx + ecx*4]
    0x6BF607: ('lea eax, [edx + ecx*4]',
        'eax = edx + (int32_t)ecx/5 * rt_bench_engine_rows();'),  # 6beeb0 lea eax, [edx + ecx*4]
    0x6CDC42: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6cda20 lea eax, [ecx + edx*4]
    0x6CEBA6: ('lea ecx, [esi + esi*4]',
        'ecx = esi * (rt_bench_engine_rows() / 4u);'),  # 6ceb90 lea ecx, [esi + esi*4] (then shl 2: side*rows)
    0x6D0EA8: ('lea eax, [eax + ecx*4]',
        'eax = eax + (int32_t)ecx/5 * rt_bench_engine_rows();'),  # 6d0b60 lea eax, [eax + ecx*4]
    0x6D1FE3: ('lea eax, [eax + edx*4]',
        'eax = eax + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6d1cc0 lea eax, [eax + edx*4]
    0x6D2084: ('lea ecx, [eax + eax*4]',
        'ecx = eax * (rt_bench_engine_rows() / 4u);'),  # 6d1cc0 lea ecx, [eax + eax*4] (then shl 2: side*rows)
    0x6D4348: ('lea eax, [ecx + eax*4]',
        'eax = ecx + (int32_t)eax/5 * rt_bench_engine_rows();'),  # 6d4330 lea eax, [ecx + eax*4]
    0x6DE387: ('lea eax, [edx + ecx*4]',
        'eax = edx + (int32_t)ecx/5 * rt_bench_engine_rows();'),  # 6ddab0 lea eax, [edx + ecx*4]
    0x6EA89C: ('lea esi, [edx + eax*8]',
        'esi = edx + (uint32_t)((int32_t)eax / 1115) * rt_bench_side_stride();'),  # 6ea760 lea esi, [edx + eax*8]
    0x6EC095: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6ec010 lea eax, [ecx + edx*4]
    0x6EC132: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6ec010 lea eax, [ecx + edx*4]
    0x6EEAC0: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6ec010 lea eax, [ecx + edx*4]
    0x6EEB86: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 6ec010 lea eax, [ecx + edx*4]
    0x72A6C1: ('lea eax, [ecx + edx*4]',
        'eax = ecx + (int32_t)edx/5 * rt_bench_engine_rows();'),  # 729ff0 lea eax, [ecx + edx*4]
})

# [engine + side offset + 0x4796] with scale-1 index: the side offset is advanced by the patched
# add r, 0x22d8 (0x703ea2, 0x716aff), so only the displacement moves. Read in 0x702050 and 0x716630.
PATCHES.update({
    0x703E6D: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 702050 lea edi, [ecx + eax + 0x4796]
    0x716AB2: (0x4796, 'rt_bench_bank_disp(0x4796u)'),  # 716630 lea esi, [ebx + edx + 0x4796]
})

# A bench over 9 (docs/research/2026-11-26-bench-15-over-9-design.md, items 1, 2, 5 and 6; helpers in
# src/recomp_rt/win/bench_engine.c). Each helper gives the original value or address while
# rt_bench_engine_loop_rows() is 20, so a bench of 9 or fewer plays as before.

# 1. init_match 0x6b7f20 (read 0x6b7f20..0x6b802e): the named substitutes of the fixture (+0x4d bits 0..3)
# are cut to the cap, not to 9. `and ecx, 0xfff9` then `or ecx, 9` makes the nibble 9; for the cap the
# nibble is cleared (0xfff0) and set to the cap. The flags of the and/or are not read (0x6b8009 sets them).
PATCHES.update({
    0x6B7FEB: (9, '(rt_bench_engine_loop_rows() - 11u)'),                           # cmp al, 9
    0x6B7FF9: (0xfff9, '(rt_bench_engine_loop_rows() > 20u ? 0xfff0u : 0xfff9u)'),  # and ecx, 0xfff9
    0x6B7FFF: (9, '(rt_bench_engine_loop_rows() - 11u)'),                           # or ecx, 9
})
# The substitutions allowed (+0x4d bits 4..7, read 0x6b8006..0x6b802a) are cut to the same cap (up to 15 substitutes
# can come on, docs/research/2026-11-27-more-than-9-substitutions.md). `and ecx, 0xff9f` then `or cl, 0x90` makes the nibble
# 9; for the cap it is cleared (0xff0f) and set. With 20 rows (layouts off, or a bench of 9) the original's values.
PATCHES.update({
    0x6B800F: (0x90, '((rt_bench_engine_loop_rows() - 11u) << 4)'),                    # cmp edx, 0x90
    0x6B8021: (0xff9f, '(rt_bench_engine_loop_rows() > 20u ? 0xff0fu : 0xff9fu)'),     # and ecx, 0xff9f
    0x6B8027: (0x90, '((rt_bench_engine_loop_rows() - 11u) << 4)'),                    # or cl, 0x90
})

# The substitutes who came on: MATCH_MAN::bring_on 0x6cdd00 (thiscall engine, match player; from make_substitutions
# 0x6e150c and the tactics screen 0x8ac45a) stores the player at engine +0x453a + (side*11 + count)*4 (0x6cdd18..
# 0x6cdd29, edx = side*11, esi = edx + count) and his index in player +0x28 (0x6cdd3e), count byte +0x4592 + side.
# Nothing in the original reads the list (only 0x6cdd29 uses +0x453a); bench_engine.c came_on does. 11 a side: from the
# 12th substitute on, rt_bench_came_on_at puts the entry in the old bank region (unused with the engine layout on).
INSNS[0x6CDD29] = ("mov dword ptr [ecx + esi*4 + 0x453a], eax", "W32(rt_bench_came_on_at(ecx, edx, esi), eax);")

# The tactics screen in a match: a drag from the bench is allowed while the side's substitutions left (engine side
# +0x17 = engine +0x9049 + side*0xd0) minus the queued count (+0x4a1f) is above 0 (0x89cdf5..0x89ce09). The queues
# off +0x4a0d, on +0x4a16 and the count are 9 bytes each, and queue_substitution 0x8ac100 appends without a bound
# (0x8ac188..0x8ac1a8). So at most 9 are queued in one visit to the screen: al = 0 when 9 are queued (more come in a
# later visit). With 9 or fewer left the original's result.
INSNS[0x89CE05] = ("sub al, dl", "eax = (eax & 0xffffff00u) | ((edx & 0xffu) >= 9u ? 0u : (uint8_t)(eax - edx));")

# Test switch RECOMP_TEST_SUBS_FORCE=n (tests/smoke/bench_subs_run.py; not a player setting): the computer makes up to n
# substitutions at each call of make_substitutions, for the human's club too. The callers 0x6d0e3f and 0x6d1647 skip a
# human's club (0x53b900 at 0x6d0e03 and 0x6d1611, result tested at 0x6d0e0b and 0x6d1619); with the switch the
# result reads 0. The picks are changed in the wrap of 0x6e2000 (call_up_news.c -> rt_bench_test_force_picks).
INSNS[0x6D0E08] = ("add esp, 4", "esp += 4; if (rt_bench_test_force()) eax = 0;")
INSNS[0x6D1616] = ("add esp, 4", "esp += 4; if (rt_bench_test_force()) eax = 0;")

# pick_team 0x6dbc50 (frame 0x73c): 20 row flags at [esp+0x90] (cleared as five dwords 0x6dbd6f..0x6dbd9c,
# written at 0x6dcd10 for slot < 11 + named, read at 0x6dd08d, walked from 0x6dd643 for 11 + named rows);
# [esp+0xa4] is a live object (0x6dbe15). With a bench over 9 the flags go to a 28-byte runtime buffer.
INSNS.update({
    0x6DBD6F: ("mov dword ptr [esp + 0x90], edx", "W32(esp + 0x90u, edx); rt_bench_pick_flags_clear();"),
    0x6DCD10: ("mov byte ptr [esp + ecx + 0x90], bl", "W8(rt_bench_pick_flags(esp + 0x90u) + ecx, ebx);"),
    0x6DD08D: ("mov al, byte ptr [esp + esi + 0x90]",
               "eax = (eax & 0xffffff00u) | R8(rt_bench_pick_flags(esp + 0x90u) + esi);"),
    0x6DD643: ("lea edi, [esp + 0x90]", "edi = rt_bench_pick_flags(esp + 0x90u);"),
})

# 2. make_substitutions 0x6e1090 (frame 0x4d4, read 0x6e1090..0x6e1933). List A at [esp+0x40] (20 dwords):
# the players on the pitch or off with +0x1e = 0 (loop 0x6e10cc over the rows), sorted by 0x945333, cut to k =
# min(MATCH_MAN+0x17, count) <= 9, then the unused bench (+0x19 = 0xff, 0x6e1217): k + named entries, up to
# 24. List B at [esp+0x194] (20 dwords, up to 0x1e4 where 0x6e2000 writes its k picks) holds their staff
# (0x6e124e). Both go to 28-dword runtime buffers. Offsets after pushes: 0x6e10ff/0x6e1111 two pushes
# (0x48 = 0x40), 0x6e140c 13 pushes (0x1c8 = 0x194, first argument of 0x6e2000).
PATCHES.update({
    0x6E10B5: (0x14, '(rt_bench_engine_loop_rows() > 20u ? 28u : 20u)'),   # mov ecx, 0x14 (rep stosd of list A)
    0x6E10C7: (0x14, 'rt_bench_engine_loop_rows()'),                       # mov edx, 0x14 (rows walked)
})
INSNS.update({
    0x6E10BC: ("lea edi, [esp + 0x40]", "edi = rt_bench_subs_list_a(esp + 0x40u);"),
    0x6E10E4: ("mov dword ptr [esp + ecx*4 + 0x40], eax", "W32(rt_bench_subs_list_a(esp + 0x40u) + ecx * 4u, eax);"),
    0x6E10FF: ("lea eax, [esp + 0x48]", "eax = rt_bench_subs_list_a(esp + 0x48u);"),
    0x6E1111: ("lea edx, [esp + 0x48]", "edx = rt_bench_subs_list_a(esp + 0x48u);"),
    0x6E1146: ("mov ecx, dword ptr [esp + edi*4 + 0x40]", "ecx = R32(rt_bench_subs_list_a(esp + 0x40u) + edi * 4u);"),
    0x6E116C: ("mov ecx, dword ptr [esp + edi*4 + 0x40]", "ecx = R32(rt_bench_subs_list_a(esp + 0x40u) + edi * 4u);"),
    0x6E119A: ("mov eax, dword ptr [esp + edi*4 + 0x40]", "eax = R32(rt_bench_subs_list_a(esp + 0x40u) + edi * 4u);"),
    0x6E1226: ("mov dword ptr [esp + edx*4 + 0x40], eax", "W32(rt_bench_subs_list_a(esp + 0x40u) + edx * 4u, eax);"),
    0x6E124E: ("mov edx, dword ptr [esp + eax + 0x40]", "edx = R32(rt_bench_subs_list_a(esp + 0x40u) + eax);"),
    0x6E1259: ("mov dword ptr [esp + eax + 0x190], edx", "W32(rt_bench_subs_list_b(esp + 0x194u) + eax - 4u, edx);"),
    0x6E140C: ("lea eax, [esp + 0x1c8]", "eax = rt_bench_subs_list_b(esp + 0x1c8u);"),
    0x6E1428: ("lea ebp, [esp + 0x194]", "ebp = rt_bench_subs_list_b(esp + 0x194u);"),
})

# 5. fill_match_record 0x729ff0 (stdcall engine, record, flag; read 0x729ff0..0x72a9d6). The record keeps 20
# rows a side. With a bench over 9 a row shows engine slot rt_bench_record_slot (the starters, the substitutes
# who came on, then unused named players), and the slots in the record go through rt_bench_record_row: event
# byte [1] (event +5, side = event +6 != 0), the captain +0x34 (0x72a6e0 from bank[side][0x897590], 0x72a6e8
# from engine +0xf5cd + side*0x36). The loop head 0x72a7d6 (the jl at 0x72a9b3, ebp = side, ebx = row, engine
# = [esp+0x22c] at four pushes) sets edi to the row's +0x69, so 0x72a7cf and 0x72a9a7 no longer decide the
# row. +0x33 (0x72a672) is the kit (0x6b862c), not a slot. The shirt number without squad numbers is slot + 1.
_ENGINE = "R32(esp + 0x22cu)"
INSNS.update({
    0x72A7D6: ("mov al, byte ptr [esp + 0x17]",
               f"edi = rt_bench_match_player({_ENGINE}, (int32_t)ebp, (int32_t)rt_bench_record_slot({_ENGINE}, ebp, ebx)) "
               "+ 0x69u; eax = (eax & 0xffffff00u) | R8(esp + 0x17u);"),
    0x72A83D: ("mov al, bl", f"eax = (eax & 0xffffff00u) | rt_bench_record_slot({_ENGINE}, ebp, ebx);"),
    0x72A6E0: ("mov byte ptr [esi + 0x34], dl", "W8(esi + 0x34u, rt_bench_record_row(ebp, ebx & 0xffu, edx & 0xffu));"),
    0x72A6E8: ("mov byte ptr [esi + 0x34], al", "W8(esi + 0x34u, rt_bench_record_row(ebp, ebx & 0xffu, eax & 0xffu));"),
})
for _at, _reg in ((0x72A2E6, "cl"), (0x72A30F, "cl"), (0x72A338, "cl"), (0x72A361, "cl"), (0x72A38A, "cl"),
                  (0x72A3EA, "dl"), (0x72A420, "dl"), (0x72A450, "cl")):
    _full = "e" + _reg[0] + "x"
    INSNS[_at] = (f"mov {_reg}, byte ptr [eax + 5]",
                  f"{_full} = ({_full} & 0xffffff00u) | "
                  f"rt_bench_record_event_row({_ENGINE}, R8(eax + 6u) != 0, R8(eax + 5u));")

# 6. The unrolled 20-row walks find_nearest_outfield_player 0x6c30e0 and update_offside_lines 0x6c3aa0 are
# RT_WRAPs in bench_engine.c (a C loop over the rows in play while the bench is over 9).
