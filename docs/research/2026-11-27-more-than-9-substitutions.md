# More than 9 substitutions

What stops a match from using more than 9 substitutions with a bench of 15, and which readers of a played match
must change for it. Read in the clean 3.9.68 cm0102.exe. The rule option `substitutes_used` is built on these
findings (docs/specs/2026-12-13-bench-15-spec.md).

## Where the 9 comes from

| Part | Read | Cost to raise to 15 |
|---|---|---|
| Fixture `+0x4d`: low nibble named substitutes, high nibble substitutions allowed. | `MATCH_MAN` init caps the high nibble at 9 (`0x6b8006..0x6b802a`, `cmp edx, 0x90`). The low nibble cap `0x6b7feb` is already patched for the bench of 15. | Small. A nibble holds 15; one patch like `0x6b7feb`. Older builds cap it back to 9 on their own. |
| Substitutions left, `MATCH_MAN +0x17`. | `MATCH_MAN::init` 0x6db500 sets min(allowed, named substitutes) (`0x6dbac0..0x6dbaed`). Decreased by the tactics screen at `0x8ac530` and by AI `make_substitutions` 0x6e1090 (called at `0x6d0e3f`, `0x6d1647`). Engine reads `+0x9049` at `0x6cdba2`, `0x6d0bff`, `0x6d0e2d`, `0x6d163b`. | None found. A byte that only needs to be above 0. |
| Tactics screen queue: off `+0x4a0d`, on `+0x4a16`, count `+0x4a1f`, 9 bytes each. | `queue_substitution` 0x8ac100 appends at `0x8ac18b..0x8ac1a8` without a bound; the drag check `0x89cdf5..0x89ce09` allows a drag while `+0x17` minus the count is above 0. Applied on return to the match in 0x8a8630 (`0x8a8657..0x8a8927`) and 0x8a80d0. | Small. Also require count < 9 at `0x89ce05`: at most 9 per visit to the screen, more over several visits. |
| Match record: 20 rows a side, 11 starters + 9 who came on. | `fill_match_record` 0x729ff0 puts the starters, then substitutes who came on, then unused ones in rows 0..19 (`src/recomp_rt/win/bench_record.c`). | **Large**, see below. |

## The match record is the cost

With 10 or more substitutions, players who played would go to the extension rows past row 19. Most readers
skip those rows today because they assume only unused substitutes are there (`tools/recomp/bench_record.py`,
"Other readers"). Already read through the extension rows: contracts 0x4ca6d0, injuries 0x62c080, cup final
honours 0x86a800/0x86b0b0/0x86b710, squad tab 0x456900, Player Ratings 0x722ed0, Team Stats 0x7217a0/0x721cd0,
saved-match tactics, scout pass 0x7b5be0.

Readers after a played match (`match_day_apply_match_result` 0x6b5f00). The only skip is for an abandoned
match (fixture `+0x47 == 0xfd`, `0x6b6021`, `0x6b60eb`, `0x6b610f`), not for a friendly:

| Reader | Runs for friendlies | Friendly test inside (`Friendly::is_friendly_competition` 0x5c6710) |
|---|---|---|
| `match_day_apply_post_match_player_changes` 0x6b6cc0 → fog of war 0x5afe00 | yes | no |
| `CONTRACT_MANAGER::update_after_match` 0x4ca6d0 | yes | partial (`0x4ca94c`, `0x4cab02`); already reads extension rows |
| `Discipline::process_match` 0x55ca00 → `RulingBody::process_match` 0x7e7ff0 | yes, through each club's ruling body (`0x55ca47..0x55cad5`) | `0x7e8013` |
| `NationalTeams::record_international_result` 0x76b600 | yes (national sides only) | no |
| `Injury::apply_match_effects` 0x62c080 | yes | no; already reads extension rows |
| `PlayerStats::record_match` 0x7c0d70 (`0x6b613a`) | yes | `0x7c0e75` |
| `update_appearance_clauses_after_match` 0x8c39f0 (`0x6b6147`) | yes | `0x8c3a5b` |
| `Club_Records::update_records_for_match` 0x444930 (`0x6b6154`) | yes | `0x444b3e`, `0x445f69`, `0x4473e1` |
| `Staff_Records::record_match_result` 0x868830, awards 0x4134c0, board 0x6951e0 → 0x695240 | yes | board `0x6952c4`, `0x695868` |
| `Comp_Stats` 0x49f570 / 0x4a25f0 (both walk 20 rows: 0x4a197a, 0x4a27dc) | no: only from `Cup::process_fixture` 0x51a150 and `League::add_result` 0x685d30 | |

The friendly tests skip parts of each function, not the whole function. So a friendly reaches almost every
reader a league match does. Friendly-only saves only the competition statistics and cup honours.

Events are a second cost. An event names its player by record row (event log at record `+0x57`, 50 entries
of side, row, type, minute; `fill_match_record` maps the slot to the row at `0x72a2e6`). Today the row is
always below 20. A goal or card by substitute 10..15 would carry a row of 20 or more. A rough scan (functions
with a displacement 0x57..0x5a, `cmp .., 0x32` and the row size 0x49) gives 21 candidates. The likely event
readers include `draw_match_overview_panel` 0x71c270, `match_screens_tally_live_score` 0x728e90,
`match_day_post_player_reaction_news` 0x6b79a0, `Media::create_player_media_story` 0x72c1f0,
`nation_awards_build_team_of_the_week` 0x769c70 and `Comp_Stats::record_match_result` 0x49f570. Four of these six
do not read the log, and the log cannot overflow from substitutions (see "Event readers" below).

## Event readers

### The log as fill_match_record writes it

`fill_match_record` 0x729ff0 walks the engine's commentary events (14-byte entries at +0x720 of the list,
0x72a269..0x72a489) and writes one 4-byte entry per logged event from record +0x57:

| Byte | Content | Written at |
|---|---|---|
| +0 | side (0 or 1); during the fill also `(index + 1) * 2`, a sort key, masked to the side bit after the sort | 0x72a2d4..0x72a2e4, mask 0x72a4b6..0x72a4c2 |
| +1 | the record row of the player: engine slot event +5 through `rt_bench_record_row` (bench_engine.py, 8 sites from 0x72a2e6) | 0x72a2e6..0x72a2e9 and the 7 matching stores |
| +2 | type, from the engine event code (jump table 0x72a9dc / 0x72a9f4) | 0x72a2eb etc. |
| +3 | minute (event +4); for types 7 and 8 the entry index instead | 0x72a459, 0x72a3f7, 0x72a42d |

Types, from the overview strings (0xa16670..0xa1656c) and the live tally 0x728e90: 1 goal (codes 0x1fcc,
0x2013..0x201b, 0x2114), 2 own goal (0x1fcd, "og"), 3 penalty goal (0x1fcf, "pen"), 4 missed penalty (0x1fce,
"m/pen"), 5 sent off (0x1ff5..0x1ff8), 6 injured (0x1f56, 0x1f57), 7 shoot-out kick scored (0x2000), 8 shoot-out
kick missed (0x2008). Types 7 and 8 also set record +0x53 = 1 (0x72a3d1, 0x72a407). **Substitutions and bookings
are not logged.**

When the log is full: each case tests `cmp ebx, 0x32; je 0x72a473` first, so events after the 50th are dropped.
Then the entries are sorted (qsort 0x945333, comparator 0x72b160, 0x72a49a..0x72a4a6), and an end marker 0xff
is written only when fewer than 50 are used (0x72a4c4..0x72a4d0). Every reader stops at 50 or at 0xff.

**Capacity.** More substitutes used add no entries: substitutions are not logged. A substitute who came on can
score, miss a penalty, be sent off or be injured like any player on the pitch, and at most 11 players a side
are on the pitch at once. The log fills only in a match with very many goals or a long shoot-out, as in the
original.

### Readers

Found from the record holders: the live record of a match (MATCH_DAY_ENTRY +0x5f, filled at 0x6b55ae,
0x6b591c and 0x7294b6), the callers of `read_match_record` 0x729600 (0x456900, 0x5a69b0, 0x6ab670, 0x71b4a0,
0x769c70, 0x7d742b, 0x8a7440), the simulated match record 0xdd7168 (0x84c40a), the copies, and a scan for
+0x57..+0x5a used as `[reg + reg*4 + d]` or `lea reg, [base + d]`. Each reader below was read.

The row is read signed (`movsx`). Row r of side s is at record + s*0x625 + 0x190 + r*0x49. A row of 20 or more
on side 0 reads side 1's team block. On side 1, row 20 is at +0xd69 (the 13 bytes after the blocks) and runs past
the 0xd7a bytes of the record; rows 21 and up are entirely past it. Row 0xff (-1) reads the side's 0x71-byte
header. The row's +8, +0xc and +0x10 are the first, second and common name ids. `database_format_name_from_ids`
0x53e140 tests them only against -1 (0x53e16e, 0x53e194, 0x53e222), with no upper bound. So a wrong row gives a
wrong name, or with an id past the name tables a garbage name or a crash.

| Function | What it does with the log | Uses the row | Row of 20 or more |
|---|---|---|---|
| `match_events_format_player_name` 0x6db2d0 | The shared helper (record, row, side, ...): the name from row +8/+0xc/+0x10 (0x6db2f4..0x6db354, 0x6db367..0x6db3c8). The clash check compares other rows of both squads. | yes | wrong name or crash; past the record on side 1 |
| `draw_match_overview_panel` 0x71c270 | Match Overview: scorers, og, pen, m/pen, sent off, injured (event loop 0x71cd21..0x71d3c6, 50 at 0x71d3bb), then the shoot-out list (0x71d50d..). Reads the row's name ids itself (0x71cd4d..0x71cd8c, 0x71d525..) and calls the helper 7 times (0x71cde1 .. 0x71d61a). | yes | wrong name or crash |
| `refresh_latest_scores_rows` 0x724520 | Latest Scores: scorers and cards of each match of the day (live records, loop 0x724d1f..). In one display mode (local byte [esp+0x15] = 2, 0x724d86..0x724d94) it reads the row's ids itself (0x724d80..0x724ddb), and it calls the helper (0x724e73 .. 0x725183). | yes | wrong name or crash |
| `printouts_write_club_fixtures` 0x7d69f0 | The club fixtures printout: the scorers of each stored match (read_match_record 0x7d742b; loop from 0x7d759c). It counts the goals of each scorer by comparing rows (0x7d7602..0x7d7634) and names him through the helper (0x7d7654, 0x7d7837). Not in functions.txt, which lists this code under 0x7d60c0. | yes | wrong name or crash |
| `match_screens_tally_live_score` 0x728e90 | The score up to the current minute: goals, own goals, shoot-out goals (0x728ef2..0x728fee). | no (side, type, minute) | harmless |
| `match_stats_record_assign` 0x8a5010 and the inlined copies in `refresh_possession_bar` 0x71d9e0 (0x71dcea), `refresh_match_stats_values` 0x71e750 (0x71f172), `refresh_player_ratings_rows` 0x723350 (0x72399b) | Copy the 50 entries as they are. | no | harmless (the copy has no extension rows: bench_record.c keys them by address) |
| `Match_Stats::fill_match_record` 0x729ff0 | The writer (above). | writes it | `rt_bench_record_row` gives 0xff today for a slot with no row |

Not event readers, though the earlier list named some of them: `match_day_post_player_reaction_news` 0x6b79a0
and `Media::create_player_media_story` 0x72c1f0 read Staff fields at +0x57..+0x5a. `nation_awards_build_team_of_the_week`
0x769c70 and `Comp_Stats::record_match_result` 0x49f570 read rows and dates. But
0x6b79a0 also walks 20 rows of the record (row + 0x3e from 0x6b7b9d, step 0x6b7c7c, bound 0x6b7c7f) for the player
who gets a reaction story, and 0x49f570 walks 20 rows (from the index at 0x4a0b32, bound 0x4a197a) for the
competition's player stats, so both are row readers (tools/recomp/bench_record.py patches them). `PlayerStats::record_match`
0x7c0d70, `RulingBody::process_match` 0x7e7ff0, `update_appearance_clauses_after_match` 0x8c39f0,
`Club_Records::update_records_for_match` 0x444930, board 0x695240, fog of war 0x5afe00, 0x4a25f0, 0x767ee0,
0x76b600, 0x9315d0, `AWARD_MANAGER::process_fixture` 0x4134c0 and the screens of read_match_record callers
(0x456900, 0x5a69b0, 0x6ab670, 0x8a7440) do not read +0x57..+0x5a of the record. News, top scorers and
discipline count goals and cards from the rows (tools/recomp/bench_record.py).

### The commentary names a slot, not a row (bench of 15, already)

`Match_Events::show_event_text` 0x6d7b00 (the commentary line of the match screen, `open_match_screen`
0x718aa0 at 0x71a0f3 and 0x71a5c3 with the live record [entry +0x5f], 0x718fc2; and the last line on the
overview, 0x71c86f) and `Match_Events::build_report_text` 0x6d8d10 (`draw_match_report_panel` 0x721000 at
0x721436, record [entry +0x5f] 0x7212a7) pass the commentary event's own bytes to the helper 0x6db2d0: the
engine slot +5 with side +6 (0x6d7da3, 0x6d8e29) and +7 with +8 (0x6d7f1e, 0x6d8f39). The live record shows its
rows in `record_order` (bench_engine.c): starters, then substitutes who came on, then unused. With more than 9
named substitutes that order is on, and a substitute in slot s is in another row. So a commentary line about a
substitute who came on gets the name of the player in row s. That player is often an unused substitute, and a
slot of 20 or more reads past the 20 rows. This is in today's bench-of-15 build, with 9 or fewer substitutes
used. bench_record.c maps the slot to the record row (below).

### Row readers with their own walks

They walk 20 rows of a stored record, so a substitute in an extension row who came on is not found:
`get_player_match_rating_verdict` 0x6ab670 (0x6ab6f6..0x6ab740, `cmp ecx, 0x14` 0x6ab729),
`nation_awards_build_team_of_the_week` 0x769c70 (0x769f16..0x76a060, `cmp bl, 0x14` 0x76a051; it skips rows above
10 with +0x32 = 0xff), `Fine::is_fine_justified` 0x5a69b0, one walk by reason (jump table 0x5a7388):
Unprofessional Behaviour (0x5a6d3b..0x5a6de0, `cmp esi, 0x14`), Dismissal in prior match (0x5a6f43..0x5a6fd8,
`cmp edx, 0x14` 0x5a6fd5) and Violent Behaviour (0x5a7105..0x5a7164, `cmp edx, 0x14` 0x5a7161); Poor performance
reads no record (0x5a71d4).

`get_player_match_rating_verdict` 0x6ab670 matches the player only in rows 0..10 (0x6ab719,
0x6ab720 both take the row only below 11), so a substitute is never found there, in any row; it needs no change. The
other two walk the extension rows (tools/recomp/bench_record.py).

### Second reading

- The helper 0x6db2d0 has two row sites: eax at 0x6db323 (no clash check) and esi at 0x6db3a4 (the name at
  0x6db3a7, the compare with the club's squad 0x541f90 at 0x6db41d..0x6db44b, the last name 0x6db4b1). The clash
  check compares with the club's squad list, not with other rows.
- The overview 0x71c270 reads rows itself at five places, not two: 0x71cd6e (name ids), 0x71d028 (scorer's staff and
  +0x14 for 0x53e990), 0x71d1d3 (the later entries of the same scorer), 0x71d546 and 0x71d66e (shoot-out). Its
  record is MATCH_DAY_ENTRY +0x5f (0x71c594).
- Latest Scores 0x724520 reads rows itself at three places: 0x724db4..0x724ddb (display mode 2), 0x725228 (scorer's
  staff and +0x14), 0x7252d0 (the later entries of the same scorer; record [esp+0x54]).
- The commentary record: 0x6d7b00 reloads ebp = arg 1 each pass (0x6d7c42, 0x6d887c), 0x6d8d10 at 0x6d8d2f and
  0x6d97b6, so ebp is the record at the four helper calls.
- The match report of a stored match (match details, `draw_match_report_panel` 0x721000 -> 0x6d8d10 at 0x721436)
  builds its text from the events stored with the match, which hold engine slots. So the slot map is needed for
  stored records too: bench_record.c keeps it with each stored slot and in the save part (version 2).
- The engine's event list holds every commentary event, not only the logged ones. In a 14-day run of tests/smoke/bench_subs_run.py the
  players in extension rows had 776 events of code 0x1f5b and 777 of them came on, so 0x1f5b is almost surely the
  substitution line (not read in the code). `has_event` (bench_engine.c) counted any event of the list, so every substitute who came on counted as "with an
  event", and scorers in extension rows are common (39 goals in the same run).
- So `has_event` counts only the codes that `fill_match_record` logs, read at 0x72a292..0x72a437: the word at event +0 in 0x1ff5..0x1ff8 (0x72a2a1), 0x2013..0x201b (0x72a3a4), 0x2000 and 0x2008 (0x72a3b0),
  0x2114 (0x72a431), and through the byte table 0x72a9f4 and the jump table 0x72a9dc 0x1f56 and 0x1f57 (case
  0x72a346), 0x1fcc (0x72a439), 0x1fcd (0x72a31d), 0x1fce (0x72a2cb), 0x1fcf (0x72a2f4); the other 116 codes of
  0x1f56..0x1fcf go to 0x72a473 (not logged). `record_order` now keeps every substitute who came on in rows
  11..19 when 9 or fewer came on (the bench of 15's order: came on, named with any event, the rest, each in bench
  order); with more than 9 the last on the bench give up their rows, those without a logged event first, and
  rows 11..19 stay in bench order. Moving a player to another row during a match is safe: the row loop of the
  fill (0x72a7d6..0x72a9b3) writes every field of each row from the engine player and reads none back, and the
  log is rewritten from the event list at the same fill.
