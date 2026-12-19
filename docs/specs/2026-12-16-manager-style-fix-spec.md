# Manager style fix (issue 289)
Status: Ready

## Problem
In a long game, goals in the English leagues fall from about 2.9 a match to about 2.65 even with `regen_fixes` and
`regen_fresh_skills` on. Part of the first fall, about 0.2 a match from 2001 to 2013, comes from managers. The
managers of English league clubs in 2001 have an Attacking style of about 12. As they leave, the clubs hire people
with an Attacking style of about 10, and the style stays there for the rest of the game. A less attacking manager
makes a computer-run club give fewer Forward Runs, Run With Ball, Long Shots and attacking-midfield roles, so its
team scores less.

The cause: most staff in the database have no researched style. The game fills a blank style once, when it loads
the database, from the standing of the club the person works at that day. A big club's manager gets an attacking
style. The game never fills the style again when a person moves to another club, or when it reuses a retired
person's record for someone new.

## Solution
A new rule option, the manager style fix, off by default. With it on, a computer-run club that appoints a manager
gives him the Attacking, Directness and Pressing that the game gives a manager of that club on the first day, unless
the value is researched.
The Repair button of a running game can do the same for every computer-run club's current manager, once.

## User stories
1. As a player of a long game, I want big clubs to keep attacking managers, so that goals stay near the level of 2001.
2. As a player, I want a manager with a researched style to keep it, so that real people keep their real style.
3. As a player, I want the option off by default, so that my game stays the original game unless I choose otherwise.
4. As a player of a game that started before this option, I want to switch it on in my running game, so that new
   appointments get a fitting style from then on.
5. As a player of a 2035 save, I want to give the current managers a fitting style once, so that I do not wait years
   for every club to change manager.
6. As the human manager, I want my own style left alone, so that my profile does not change under me.
7. As a player, I want national team managers left alone, so that national teams play as before.
8. As a player, I want a club that has risen to get the style of a big club, and one that has fallen not to.
9. As a player of a save from an older build, I want the game to know which styles are researched, so that the fix
   does not overwrite them.
10. As a player who never switches the option on, I want the same game as before, decision for decision.

## Decisions
Settled in the interview Q670 to Q692. Q690 to Q692 change the decisions of the interview: where they differ, they win.
- Rule option `manager_style_fix`, rule id 90, off by default. Options box row "Managers keep a style that fits
  their club", a settings.txt line and a description in the same form as the other rule options. A running game can
  switch it on at any time (Q687). It acts only from then on.
- Styles covered: Attacking +0x0e, Directness +0x13 and Pressing +0x1f (Q692). Motivating +0x1b is out: the load
  rescales it by ability (0x53a8b0), so its value in a running game is on another scale. Tactical Knowledge and ability
  are not touched.
- Researched style: a style value that the database gives for the person. A new save part keeps one mark per person
  and attribute. A new game sets the marks from the database. Reusing a retired person's record for a new person
  (player_regen_regenerate_as_non_player 0x7ab340) clears the marks of that record. A save with no part takes the
  marks from the game's database files by person. A record reused before then counts as its old person (Q681, Q682).
  A person with no name and birthday match in the database files has no marks, so his values count as not researched
  (Q690).
- A non-player record of two staff rows (Shortlist_Manager::value_player_for_club 0x840d80 gives a manager with no
  record another person's record: 8 in start.sav) is left alone (Q691).
- The refill rule is the game's own load rule (database_player_initialisation 0x535a80, code 0x537fe0..0x538549), by
  the club's reputation on the day (Q679, Q680). Each covered value that is not researched counts as blank (0):
  - Directness when blank, for a person with a nation: 13 - r(14) + r(8) for six nations, else 5 - r(5) + r(7).
  - A manager at a club of reputation over 6250 gets, for each blank: Attacking 12 to 20 (13 to 20 over 7750, 13 to
    16 for the one nation that the load treats apart), Directness 7 to 20 (1 to 16 for that nation), Pressing 8 to 20.
  - Then the most alike of 250 random staff, alike in ability and in his values with those of the step before. Each
    blank gets that person's value + (ability - his ability) / 10 + r(6) - 3, kept in 1 to 20. Slice 2 found in the
    code that this step overwrites the values of the step before (they go into the record, the copy goes into a list
    taken before them, and the list goes back into the record). So a big club's values only steer the choice of the
    most alike person. The fix does the same.
  - The likeness counts the first 13 values of the list of 0x53a8b0, the group that 0x53a8b0 counts in its 4th
    argument. The other 8 are rescaled after the load (mean -28.8 for +0x11 among the English league managers of
    start.sav), so in a running game they are left out of the score.
  - It uses the game's own random numbers (Q684), in the order of the load, for the covered values only.
  The rule is in src/recomp_rt/win/style_fix.h and style_fix_rule.c.
- When it acts: when a person becomes the manager of a computer-run club while a game runs (Q671). Not for the
  human's club (Q674), not for national teams (Q686). Slice 2 read every function that stores to club +0xcf. Three
  appoint a manager in a running game, and each is hooked (Q688): database_add_staff_to_club 0x53bd10,
  MANAGER_MANAGER::appoint_manager_to_club 0x69ebc0 (stores it itself, at Ghidra line 302) and
  MANAGER_MANAGER::daily_update 0x68f9c0 (stores it itself for an appointment that reaches its start date, line 475).
  0x6a4f80 sets it and puts it back for the news of a job offer, 0x68f130 puts back a staff row's link at a new game,
  and the others clear it.
- A running game switches the option on with a Turn on button in the game column of the Rules tab, after a confirm (Q687).
  It stays on in that game.
- Repair: the Repair button shows while either repair has not run in this save. It runs the Positioning repair if
  that has not run, and the style refill if `manager_style_fix` is on and the refill has not run. A mark in the
  rules part records each (Q689).

### Round 4 (17 December, Q694 to Q701): the first-day rule
Slice 4's long games showed no change in goals. The 2001 level of about 12 comes from researched real managers, and
the load rule copies the mean of all staff, about 10 (run-logs/087-drift3/FINDINGS.md part 5). These decisions replace
the refill rule above, and win where they differ.
- The first-day list: a new game records, after its load, the reputation band of each club and the Attacking,
  Directness and Pressing of its manager, researched or filled, from all nations (Q696). A band is 1000 of club
  reputation (+0x80): the reputation / 1000, with 9000 and over in band 9 and under 0 in band 0. National teams and
  the human's manager are not on the list. The list is kept in the style marks save part, whose form goes to 2, so a
  build of slices 1 to 3 loads the save and takes its marks from the database files (Q698).
- A save without the list builds it from the database files: each manager (staff job 5 or 12) of a club of club.dat
  whose three values are researched, in the band of his club's reputation in club.dat (Q698).
  The database files are those whose people match the save, not those of settings.txt, which name the next new
  game's database (0.8.11 review, style_marks.h `style_db_choose`): a save does not record its database.
- The rule: each of Attacking +0x0e, Directness +0x13 and Pressing +0x1f that is not researched gets the value of one
  person of the list, drawn with the game's own random numbers from the band of the club's reputation of the day. All
  three come from the same person (Q696). No ability term, no other draw (Q697). An empty band takes the nearest band
  with people, the lower one on a tie. With an empty list the rule changes nothing.
- When it acts: the same three hooks of slice 2 and Repair (Q700). The hook also leaves a manager who manages a
  national team, or whose record a national team's manager shares, as Repair does (Q694).
- While the style refill is due and the Positioning repair has run, the Repair row's label reads "Long game repair
  (Positioning done)" (Q695).
- Same option `manager_style_fix`, id 90 (Q699).

## Testing
- Unit seam: a ctest of the refill rule, in the form of the `regen_rules` test. Given a club's reputation, the
  person's values and his marks, it checks the ranges, that a researched value stays, and that the human's manager
  and a national team manager are not touched.
- Same-save seam: a new run in the same-save list with `manager_style_fix` off proves the same game (Q152). A run
  with it on must load and play.
- Game seam: 4 long games from 2001 to 2050 at turbo 6 with `regen_fixes`, `regen_fresh_skills` and the new option on,
  against 4 with the regen fixes only, yearly saves kept (Q676). Measure goals a match in the four English leagues by
  decade and the mean Attacking of their managers by year. A good result keeps the managers' Attacking near 12 and
  gives back part of the 0.2 fall to 2013.
- Proof that every appointment passes the hook: a test-only count in slice 2 of every change of a club's manager,
  against the hook's count.

## Out of scope
- The fall of managers' ability (CA) with time. It raises goals, so it hides part of the dip.
- The drop in goals after 2037. Its evidence comes from the yearly saves of the Testing runs.
- National team managers.
- Changing the AI instructions code itself.

## Open decisions
None.

## Slices
### 1. Researched style marks
Blocked by: none
Delivers: every save knows, per person and style attribute, whether the value is researched. A new game sets the
marks, a reused record clears them, an old save gets them from the database files. Nothing in the game changes yet.
Merge danger: one-way door for saves, as a new save part is written. Blast radius: a damaged part must not stop a
load; an old build must load a save that has it.
- [ ] ctest: marks of a new game equal the database's blanks
- [ ] ctest: a reused record has no marks
- [ ] A save with the part loads in the 0.8.7 build, and a 0.8.7 save loads with marks from the database
- [ ] Same-save check PASS

### 2. The option and the refill at appointment
Blocked by: 1
Delivers: with the option on, every new manager of a computer-run club whose style is not researched gets the load
rule's style for that club. With it off, nothing changes.
Merge danger: two-way door. Blast radius: with it on, the AI's tactics of every computer club; with it off, none
(same-save proves it). Touches rules_list.h, options.c, options_screen.c (merge danger with other option slices).
- [x] Unit test of the rule (ranges, researched kept, human and national teams untouched)
- [x] Test-only count: hook count equals the number of changes of a computer club's manager in a season
- [x] Options box row, settings.txt line, description
- [x] Same-save check PASS with the option off

### 3. Repair for running games
Blocked by: 2
Delivers: the Repair button gives every computer-run club's current manager a fitting style once, as settled in Q689.
Merge danger: two-way door. Blast radius: a running game's managers, once, only on the player's Yes.
- [ ] A 2035 save: after Repair, the English league managers' mean Attacking is near the 2001 level and researched
      styles are unchanged. Not met: 9.68 to 10.05 (2001: 12.16); researched styles unchanged. The rule copies the
      values of a random staff record, whose mean is 10.2 in 2001 and in 2035; the 2001 level comes from researched
      managers. Open for a decision.
- [x] The button follows Q689 in a save that already ran the Positioning repair

### 4. Long games, note and changelog
Blocked by: 2 (3 for the repair check)
Delivers: the 4 against 4 long games, the research note `docs/research/2026-12-1x-long-game-drift3.md`, the CHANGELOG
line and the glossary entries.
Merge danger: two-way door. Blast radius: documents only.
- [x] Goals and managers' Attacking by decade in the note
- [x] Turbo 6 fan-out PASS (slice 5 head 2702210b2: 26 legs from 2001 to 2026 ok, no box, no failed check)

### 5. The first-day rule (round 4)
Blocked by: 3
Delivers: the refill copies a first-day manager of the same reputation band (Q694 to Q700). The rule of slice 2 goes.
Merge danger: one-way door for saves (the style marks part goes to form 2). Blast radius: with the option on, the
style of every new computer club manager; with it off, the list is only recorded and saved.
- [x] Unit test: one person for all three values, band choice, nearest band, researched kept, no ability term
- [x] Unit test: the part of form 2 keeps the list; a part of form 1 loads with no list; the database list by band
- [x] 2035 save of slice 3: after Repair, the English league managers' mean Attacking near 12, each band near its
      first-day mean. 9.68 to 12.22 (2001: 12.16). The save has no list, so it comes from the 527 researched managers
      of the database files; the refilled managers of each band are within sampling error of its list mean (8 to 21
      people a band). 10 managers who also manage a national team stay.
- [x] The Repair row shows the Positioning repair done while the refill is due
- [x] Same-save check PASS with the option off against the slice 3 build: new, start.sav, prematch.sav. Only the
      ref-build pairs differ, only in bosman_style_marks.dat (form 2 against 1, the marks bytes equal)
- [x] 4 long games against slice 4's base (Q701): managers' Attacking 11.7 to 12.2 in every decade (base 10.1 to
      11.6); goals +0.074 a match over 2010 to 2049 (se 0.016), about 40% of the fall to the 2010s back. Goals still
      fall after 2037 (-0.118, se 0.028). Evidence run-logs/088-style-longgames2/SUMMARY.md
