# Staff attributes and the scout role, 0.8.4 (issues 233 and 234)

Read from the disassembly of 3.9.68. Code: `src/recomp_rt/win/staff_attributes.c`, `tools/recomp/staff_attributes.py`
and `src/recomp_rt/win/scout_role.c`. Both options are off by default.

## Staff attributes (issue 233, option `staff_attributes`)

| Function | Address | What it does | What we change |
|---|---|---|---|
| `staff_screens_build_profile_screen` | 0x870700 | At 0x874a89..0x874ad5 a human manager (one of the last 16 staff rows, count at 0xae2364) or a managing director (job 2) gets a grey Profile tab, and the next tab takes its place | 0x874a95 and 0x874ac1: a human row passes the test |
| `staff_screens_draw_profile_tab` | 0x87a510 | 0x87a64d..0x87a670: the same staff get "There is no profile available." (0x87ccf2) | 0x87a65f: a human row passes the test |
| the same | 0x87ad57 | A chairman (job 1) skips the twelve non-player attributes | None |
| the same | 0x87b0f8..0x87b843 | The chairman's views (Business Acumen, Discipline, Interference, Man Handling, Patience, Resources, Ambition) from +0xf to +0x20 of his non-player record, only when bit 0x40 of byte +0xb of his row of the staff state table [0xae2d0c] is set (0x87b117) | 0x87b117: the bit reads as set for a chairman |
| the same | 0x87b854 | The second test of the bit: a chairman without it ends the tab here | None, so his tab ends after his views |
| club information | 0x460590 | 0x4617bf: in the Non-Playing Staff list a chairman without the bit is a plain label; with it his name links to his profile | 0x4617bf: the bit reads as set for a chairman |
| `regenerate_as_youth_player` | 0x7abac0 | Sets bit 0x40 at 0x7abb53 (a new young player), the one setter that a search of the readers of [0xae2d0c] finds. A new game clears the bit (0x828554) | None |

So the original shows no Profile tab for a human manager, and a chairman has no profile that a player can open. The managing director
keeps the original's outcome. A human manager's Profile tab shows the twelve attributes of 0x543fd0, his coaching
style and his preferred formation and style, all from his non-player record. Ability and potential (+0x04, +0x06) stay
hidden. The Transfer tab of a human manager stays grey (0x874c03).

## Scout role (issue 234, rule option `scout_role_offers`)

The fan patcher's "Scout Role Offer" (in its default patches since v2.27) lets a player offer the scout role to any
staff member except a physio. Max confirmed on 7 December that issue 234 is that patch. Our code is our own: one
branch of `staff_can_take_job` 0x4cb990 (stdcall job, staff; ret 8).

| Function | Address | What it does | What we change |
|---|---|---|---|
| `staff_can_take_job` | 0x4cb990 | Case of job 9 (0x4cba47, table 0x4cbaf4): yes only for a scout (+0x3d of 9) with a non-player record (+0x69). It compares the age +0x18 with 28 at 0x4cba5e, but both branches end in the same job test (0x4cba64, and 0x4cbae2 to 0x4cb9f3), so the original has no age limit for the role | Yes for every person with a non-player record, except a physio: club job +0x3d or nation job +0x28 of 10, the two fields that the physio case 0x4cbabf reads (`scout_role_rule.c`) |
| Offer Contract screens | 0x4dd0f0, 0x4dd6c0, 0x4e2280 | Ask 0x4cb990 for each job from 0 to 15 to make the Job Description list | None |
| `contract_manager_get_offer_job` | 0x4d44e0 | Asks only about a person's own club and nation jobs | None: never asks about the scout role of a non-scout |
| 0x7ab340 | 0x7ab9f2 | Passes no person, so the scout case says no (0x4cba4d) | None |

The first build of this branch allowed only assistant managers and coaches of 28 or older. The 28 came from the
compare at 0x4cba5e, which decides nothing, so the limit is gone. ctest `scout_role` checks a physio (no Scout row),
a coach who is his nation's physio (none), and a coach, an assistant manager, a managing director, a player and staff
member, a scout and a staff member out of work (a Scout row each).

## Checks

- `tests/smoke/same_save_views.py --check staff`: the manager's profile with the option on, off and on again, and the
  chairman's profile with the option on and with `RECOMP_TEST_CHAIRMAN_VIEWS=link` (his name a link, no views drawn).
  Opening any staff profile changes later days of the game, so both chairman runs open his profile. Only the five
  layout parts may differ.
- `smoke_run.py --same-save` runs `staff-attributes-on`, `staff-attributes-off`, `scout-role-on` (a new game with it on
  has only the part `bosman_rules.dat` more) and `scout-role-off`, and the match check runs `staff-attributes-on` and
  `staff-attributes-off`.
