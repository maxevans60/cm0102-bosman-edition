# Manager options, 0.8.0 slice 8

Read from the disassembly of 3.9.68. Code: `src/recomp_rt/win/manager_options.c`. All three options are off by default.

| Function | Address | What it does | What we change |
|---|---|---|---|
| `score_staff_for_job` | 0x69d1b0 | Scores a person for a job. Draws no random number, writes only its stack. A foreign person loses score at 0x69e634..0x69e6cb (level of the nations), 0x69e9b0 and 0x69e9f0..0x69ea2b (world reputation), 0x69ea46 (language) and 0x69ea79..0x69eae4 (development) | Jobs abroad: a human manager at a club of another nation gets the higher of his score and his score as a manager of that nation, at the calls 0x69be55, 0x69bfc4 and 0x69cced |
| `MANAGER_MANAGER::add_job_vacancy` | 0x69ba50 | Picks the candidate of a vacancy. Leaves out a foreign manager at 0x69bdb9 (current reputation), 0x69bdc8 (region) and through 0x69f810 | Jobs abroad: human managers have the nation of the club while it runs |
| `MANAGER_MANAGER::apply_for_job` | 0x69ca00 | Adds a vacancy if there is none, scores the applicant at 0x69cced, makes him the candidate when his score is the highest | Through the score only |
| staff pass of the database load | 0x537f75..0x538005 | Ability from 1 to 100 and potential up to 200, at random, where the row has none | None |
| `game_daily_staff_update` | 0x5d341b | Changes the ability of non-players. Leaves out managers (job 5) | None |
| `appoint_human_manager_to_club` | 0x826f20 | The first club of a new manager (0x822e5e, 0x827d34) | Potential grows: ability and potential 10 |
| `MANAGER_MANAGER::update_board_after_match` | 0x695240 | Board confidence after a match, for each club with a manager | Potential grows: after it, one random draw for a human manager's competitive match |
| `club_can_be_managed` | 0x544820 | A club in a nation with +0x11c bit 2, or a national team | Any team: at 0x482cac (Apply for Job), 0x482a6a (Take Control) and 0x6b0fff (Job Information) bit 2 is not needed. A club whose nation has no bit opens too, also at every call while a human manages it and at 0x69d09b (`fix_missing_jobs`) |
| `MANAGER_MANAGER::appoint_manager_to_club` | 0x69ebc0 | 0x69f508..0x69f5ac: when a human's new club is in a background nation, that nation gets bit 2 and the nation of his old club gets bit 1 (it stays in the foreground when another human manages there) | None |

Why a club of a background league plays on:

- `key_nation_create_all_comps` 0x669180 makes the competitions of each nation with +0x11c not 0, background or not.
- Outside the setup screens, bit 2 is read by the manager screens (0x6ae1fb, 0x6b0a5d), `club_can_be_managed` (0x5448a4), the save summary (0x591faf, and bit 1 at 0x59203c), the main continent and nation when [0xae2d08] is not set (0x6695dd, 0x669616), the nation menus (0x66a2c6) and the quick match test 0x6b66a0.
- 0x6b66a0 answers no for the match of a human's club (0x6b66fc..0x6b6797) before it reads any league flag.
- After the appointment the nation is in the foreground, so the board, news and job code treat the club as any other.

The Apply for Job button still shows only at a club with no manager (0x53ca90 at 0x482c9f).
Computer clubs of a background league do not offer a job to a human without an application (0x69bd53), as in the original.

The demotion (0x69f573): when a human takes a club in a background nation and no other human manages in the nation he leaves, that nation goes to the background. Its league plays on, but as a background league. The manager can apply there again with the option on.

0x6b66a0 keeps one byte per continent at 0xb67a58, for European and other continental matches. It fills them when [0xa15704] is 1 and then clears the flag. The only other write is 0x81cff2 (the Select League(s) screen). So without more, a new continent has no byte until the program starts again. The wrap of 0x69ebc0 sets [0xa15704] after a human's appointment with the option on. The fill only adds: the continent of the nation he left keeps its byte until the program starts again.

A nation with no bit gets none at the appointment (0x69f513 tests bit 1). Job Information does not list its clubs.
When a human leaves a club of such a nation, the demotion would set bit 1 on it. The wrap of 0x69ebc0 puts its flags back.
