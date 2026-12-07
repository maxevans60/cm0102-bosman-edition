"""The profiles of human managers and the views of club chairmen (issue 233; src/recomp_rt/win/staff_attributes.c,
option staff_attributes).

staff_screens_build_profile_screen 0x870700: ebx the staff record, ecx the staff count [0xae2364], eax his id. The
two limits of the Profile tab's tests. staff_screens_draw_profile_tab 0x87a510: ebx the staff record, ecx his id, edx
the staff count; the limit of the "no profile" test. At 0x87b117 edi is the staff record and ecx + edx + 0xb the byte
of his state row. club_screens 0x460590 at 0x4617bf: ebp the staff record of a row of the Non-Playing Staff list.
"""

INSNS = {
    0x874A95: ("lea edx, [ecx - 0x10]", "edx = rt_profile_limit(eax, ecx);"),
    0x874AC1: ("lea edx, [ecx - 0x10]", "edx = rt_profile_limit(eax, ecx);"),
    0x87A65F: ("lea esi, [edx - 0x10]", "esi = rt_profile_limit(ecx, edx);"),
    0x4617BF: ("test byte ptr [ecx + edx + 0xb], 0x40",
               "t2 = rt_chairman_views(ebp, R8(ecx + edx + 0xbu), 0u) & 0x40u; SETF(K_RES | SZ1, 0, 0, t2, 0);"),
    0x87B117: ("test byte ptr [ecx + edx + 0xb], 0x40",
               "t2 = rt_chairman_views(edi, R8(ecx + edx + 0xbu), 1u) & 0x40u; SETF(K_RES | SZ1, 0, 0, t2, 0);"),
}
