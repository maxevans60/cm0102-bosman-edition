"""The test turbo, level 4 (src/recomp_rt/win/turbo.c, "Level 4, the staff pass"): tests before instructions of the
daily staff pass game_daily_staff_update 0x5ce2d0, in the form of crashguards.py (instruction text, test, C code when
the test is true). Each test sits on a branch of the original that already skips the same block, and its exit is
that branch's own target, so a skipped block leaves the state the original leaves when it skips it. Off (RECOMP_TURBO
below 4) each test is false and the code runs as before. turbo.c cites each block and why it may run weekly.
"""

GUARDS = {
    # Block A, 0x5ce4e7..0x5cf391: the original skips it when the byte +0xa of the staff's static row is 50 or more
    # (jae 0x5cf391). esp is the frame's; [esp+0x6c] is the staff row (0x5ce31c, 0x5d5870), its id at +0.
    0x5CE4E1: ("jae 0x5cf391", "rt_turbo_skip_staff_block(R32(R32(esp + 0x6cu)))", "goto L_5cf391;"),
    # Block D, 0x5d379e..0x5d38f9: the original skips it when edi (the club, [esp+0x1c]) is 0 (je 0x5d38f9).
    0x5D3798: ("je 0x5d38f9", "rt_turbo_skip_staff_block(R32(R32(esp + 0x6cu)))", "goto L_5d38f9;"),
    # Block E, 0x5d578d..0x5d5864: the original ends the row at 0x5d5864 from 0x5d5838, 0x5d583f and 0x5d584d, with
    # ebp the staff row, reloaded from [esp+0x6c] (0x5d57b2, 0x5d57cc) for the add at 0x5d586b.
    0x5D578D: ("push 0xbb8", "rt_turbo_skip_staff_block(R32(R32(esp + 0x6cu)))", "ebp = R32(esp + 0x6cu); goto L_5d5864;"),
}
