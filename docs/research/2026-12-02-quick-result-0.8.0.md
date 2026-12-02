# Quick result and the Faster commentary step (0.8.0 slice 14, #80, #81)

Source: the code of the original 3.9.68 (disassembly and pseudocode). No game ran. Code: `src/recomp_rt/win/quick_result.c`, `src/recomp_rt/win/commentary.c`.

## Functions

| Address | What it does | What we change |
|---|---|---|
| 0x718e90 | Builds the match screen. Left bar rows: clock 0, view arrows 1, match control 2 (0x719586), tactics 3 and 4, Commentary Speed 5 (0x719775). | Row 6 gets Quick Result before kick off. |
| 0x71a240 | Match screen input, cdecl (s16 widget). Param 1 is the state: 1 waiting, 2 before kick off, 3 before a restart, 4 running, 5 full time (labels in 0x725a70). Kick Off clears the pause of the channel and sets entry +0x67 to 1 (0x71ad0f..0x71ad54). In state 5 Continue Game returns -9. | A click on Quick Result plays the match and sets state 5. |
| 0x6b55c0 | One live step: `run_match_steps(1)`, flags, record fill 0x729ff0 (0x6b591c), day +0x34 (0x6b596e). | Not called by a quick result. |
| 0x6b98c0 | The engine, thiscall (s8 steps). Returns 1 when the steps are done, 4 at the end of a period, 2 when the match is over, 8 when it is abandoned. Extra time and the shoot-out (+0x8eb3) are inside it. | Called with -1 until 2 or 8. |
| 0x6b6970 | Drops the last viewer of a watched match and plays the started engine to the end with -1 (0x6b6b76..0x6b6ba2). | The precedent for the loop. |
| 0x6b4360 | Plays the match day. After the screens it records each watched match (0x7293f0, then 0x6b5f00 for all). | Nothing. A quick result goes through it as any watched match. |
| 0x6d6f70 | Adds a commentary event: a ring of 12 lines, and the report of at most 700. It overwrites old lines when nobody reads them. | Nothing. |
| 0x5fd210 | "Is this manager on holiday?", thiscall on the human managers (manager), `ret 4`. | During a quick result, yes at eight call sites. |

## Who makes the changes of the human's side

The engine makes the changes of a side when its manager is not a human, or is on holiday. The tests are inline, with 0x5fd210 at these calls:

| Call | Function | During a quick result |
|---|---|---|
| 0x6be5be | shoot-out takers 0x6be520 | yes: the engine picks the takers. A human picks them on the tactics screen when the shoot-out starts (0x71a9e2), and a quick result never opens it. |
| 0x6c57dc, 0x6c5985 | substitutions at a stoppage 0x6c54a0 | yes |
| 0x6c5a61 | the computer's changes of style at a stoppage 0x6c54a0 | real answer: the tactic stays |
| 0x6cdb2b | a player is sent off 0x6cda20 | yes |
| 0x6cded7 | a player leaves the pitch 0x6cdd50: who fills his place | yes |
| 0x6cf059 | restart takers 0x6ceb90 | real answer: the human's set piece takers stay |
| 0x6d0dcf | injured players 0x6d0b60 | yes |
| 0x6d15dd | fouls and cards 0x6d1210 | yes |
| 0x6e38cf | the score of a player for a role 0x6e2f20: a human's side takes 2000 from a starter | yes |
| 0x6ddb26 | the computer's instructions 0x6ddab0, with holiday option 2 | not reached: 0x6e0230 is skipped |
| 0x6e02f6 | the computer's choice of a tactic 0x6e0230, with option 2 | not reached |
| 0x6e1399 | substitutions 0x6e1090, with option 3 (the saved selection) | real answer |
| 0x6e1be6 | positions 0x6e1aa0, with option 3 | real answer |
| 0x6dc96b, 0x6dd2fa | the team pick 0x6dbc50, with option 3 | not reached: the team is picked at the start |

The substitutions left (+0x17 of the side's record at engine +0x9032 + side * 0xd0) are set for a human's side too (end of 0x6db500). `make_substitutions` 0x6e1090 reads the side's staff record only behind a test for 0. It calls 0x897760, which writes the captain of the club's saved row (0x8982b0, +0x52).

## The tactic

Each substitution ends in 0x6e1aa0 (0x6e192e), which with eleven players calls 0x6e0230 (0x6e1ae8). 0x6e0230 writes a preset to word 0 of the saved row (0x8967d0 at 0x6e0be9), copies the tactic of 0x896660 into the match and gives it the computer's instructions (0x6ddab0). A yes at 0x6e02f6 and 0x6ddb26 with option 2 (0x5fea50) would stop that for a first team only: both tests ask +0x19 first. So a quick result skips 0x6e0230 for a side that a human controls (its manager, +0x1b, is a human's record) and returns 0, as it does at its end. 0x6e1aa0 then uses the formation of the match, which is his. After the match, word 0 and +0x52..+0x90 of his saved row are as before. The players at +2 are left to the original (0x896fe0).

## Where it is not offered

- A network game (0xb77c90 is set). The input of every channel runs on the host, so it may work, but no run has shown it.
- A match that more than one human watches (live +0x105).

## The Faster step

Data 15 in the speed popup, between Very Fast (20) and Fastest (10). It uses the path of Fastest: the delay of a line is 15 % (0x6d8bc7), and the extra pause that Very Fast skips (0x6b5686) is skipped too. Its text goes through the buffer 0xde1f64, because one more block on the game's heap changes the save.
