# The engine rows of slice 23: Danish, Russian, Turkish and Japanese cups (0.7.4, items C05, C07 to C12)

The rows are in `tools/seasons/cup_formats/den.tsv`, `rus.tsv`, `tur.tsv` and `jap.tsv`. The engine and the row format: `2026-12-01-format-shapes.md`, section "The cup engine". The facts come from the `format` column of the cup rows of the rules table (`docs/research/rules-0.6.0/den.tsv`, `rus.tsv`, `tur.tsv`, `jap.tsv`) and from the per-season tables of the 0.7.2 research, which name a Wikipedia season page for each row (`lead-notes/sizes-gaps.md`, appendix "Real cup formats of slice 6", and rows 14 and 15, read 15 November 2026).

## The classes

All five classes are Cup classes. In the first part of the slice the engine kept each class's entrant count; since the second part the entrant list follows the row (below). The counts are the new clubs (+0x1c) of the class's own round table, read in the original 3.9.68:

| Class | create_round_table | Vtable | Rounds of the class | New clubs per round | Count |
|---|---|---|---|---|---|
| DenCup | 0x550c70 | 0x969590 | 8 | 64, 8, 8, 6, 6 (0x550d7f to 0x550f54) | 92 |
| RusCup | 0x7e9530 | 0x96f124 | 6 | 32, 16 | 48 |
| TurCup | 0x8fc670 | 0x97048c | 7 | 36, 10, 18 | 64 |
| JapEmpCup | 0x661ff0 | 0x96c9a0 | 7 | 64, 0, 16 | 80 |
| JapJCup | 0x665640 | 0x96cba8 | 5 | 24, 4 (two legs to the semi-finals) | 28 |

TurCup and RusCup were wrapped in 0.6.0 (slice 21b). The wraps of DenCup, JapEmpCup and JapJCup are new in `season_kind_cups.c`. Each function returns no table for a stage other than 0xff (0x550c81, 0x662001, 0x665651).

The real cups hold more clubs than these classes. The missing clubs are of divisions that the game does not hold: the Danish series and the regional clubs (Danmarksserien and below), the Russian Second Division zones and the amateur leagues (PFL, LFL), the Turkish Third League and the regional amateur leagues, and the Japanese J3, JFL, university and prefectural clubs. So C05, C08, C10 and C11 have the status "accepted: outside the game" (L5), as C02 and C04 of slice 5. The rows still give the real round count, the type of each round and, where the count allows, the round in which the top flight enters. The check compares the rounds.

A row with a real count far above the class count cannot keep every round of entry. A knockout of N rounds that ends in a round of 32 with the top flight entering needs the clubs before it to fill that round. The splits below are the knockouts of the class count that come closest. Each split is an inference from the round count and the class count, marked "(inference)".

A season with no row of its own takes the latest row before it (Q248). The table has no row before 2002: a game of 2001/02 keeps the class's rounds (Q152).

## Danish Cup (`den_cup`, C05)

The class's 8 rounds and 92 clubs are the real cup of 2001/02 to 2005/06 (den-swe-5 to den-swe-29), so these seasons have no row.

| Row | Rules rows | Text | Rounds | Entry |
|---|---|---|---|---|
| 2006 | den-swe-35 to den-swe-89 | rounds 1 to 4, quarter-finals, two-legged semi-finals, single final; 104 to 108 clubs | 7 | 68, 18, 6: the 6 strongest in round 3, 18 in round 2 (inference: the 2020/21 entry rounds of the Superliga) |
| 2016 | den-swe-95 to den-swe-113 | as 2006, every round a single match; Superliga in rounds 2 and 3 | 7 | as 2006 |
| 2020 | den-swe-119 to den-swe-149 | quarter-finals and semi-finals two legs; 104 clubs: 92 in round 1, Superliga 7th to 12th in round 2, top 6 in round 3 | 7 | as 2006 |

The real round 1 of 92 clubs needs 104 in all. With 92 the first round holds 68 and round 2 takes 12 lower clubs besides the 6 Superliga clubs (inference). 2026/27 and 2027/28 have no text: they play the 2020 row.

## Russian Cup (`rus_cup`, C07 and C08)

The real cup starts in the round of 512 or 256 (1/256 or 1/128 final in Russian naming) and the Premier League enters in the round of 32 (1/16 final). The class holds 48 clubs, so the early rounds are small: a round of 32 with 19 new clubs needs 26 clubs in the round of 64 and 6 before it (inference). The strongest 19 clubs (the Premier League and 3 First Division clubs) enter in the round of 32.

| Row | Rules rows | Text | Rounds | Entry |
|---|---|---|---|---|
| 2002 | rus-tur-56 | 9 rounds from 1/256 (sizes-gaps, 2002/03), single matches | 9 | 2, 1, 1, 25, 19 |
| 2003 | rus-tur-57 to rus-tur-60 | from 1/512 (2003/04, 2005/06, 2006/07; 2004/05 presumed); round of 32 to the semi-finals two legs | 10 | 2, 1, 1, 1, 23, 20 |
| 2007 | rus-tur-61 to rus-tur-65 | single matches; from 1/512 in 2008/09 and 2011/12 (2007/08, 2009/10 and 2010/11 not stated: inference) | 10 | as 2003 |
| 2012 | rus-tur-66 to rus-tur-71 | single matches; from 1/256 (2012/13 to 2014/15 stated, later seasons the same: inference) | 9 | as 2002 |
| 2018 | rus-tur-72 | quarter-finals and semi-finals two legs | 9 | as 2002 |
| 2019 | rus-tur-73 | single matches from 1/256 | 9 | as 2002 |
| 2020 | rus-tur-74 to rus-tur-80 | a type row on the class's 6 rounds: single matches with penalties and no extra time (2020/21 and 2021/22) | 6 | the class's |

2001/02 (9 rounds, rus-tur-55) keeps the class's 6 rounds: the table has no row before 2002.

C07 (2020/21 on): the second part of the slice, below. The type row of 2020 above is replaced by the engine rows of 2020, 2021 and 2022.

## Turkish Cup (`tur_cup`, C09 and C10)

| Row | Rules rows | Text | Rounds | Entry |
|---|---|---|---|---|
| (none) | rus-tur-244 | 2001/02: 64 clubs, rounds 1 to 4, quarter-finals, semi-finals, final; round 1 of 36 | 7 | the class's: 36, 10, 18 |
| 2002 | rus-tur-245 to rus-tur-247 | 2002/03: rounds 1 to 3, quarter-finals, semi-finals, final; 2003/04 and 2004/05: a qualifying round, rounds 1 and 2, quarter-finals, semi-finals, final | 6 | 64: six rounds of 64 clubs take every club in round 1 |
| 2005 | rus-tur-248 to rus-tur-253 | type row of 0.6.0: the group seasons (season_cup_groups.c) | 7 | the class's |
| 2011 | rus-tur-254 | type row of 0.6.0: 57 clubs, R1 22, R2 17, R3 18 Super Lig, R4, QF, SF, F; the class's rounds are the real ones | 7 | the class's |
| 2012, 2014 | rus-tur-255 to rus-tur-259 | type rows of 0.6.0: the group seasons | 7 | the class's |
| 2017 | rus-tur-260 to rus-tur-262 | rounds 1 to 5, round 5 two legs; round of 16, quarter-finals and semi-finals two legs; single final; Super Lig clubs in rounds 3, 4 and 5 | 9 | 8, 4, 4, 36, 12: the 12 strongest in round 5 (inference) |
| 2020 | rus-tur-263 | 9 rounds, all single matches | 9 | as 2017 |
| 2021 | rus-tur-264, rus-tur-265 | single matches; semi-finals two legs | 9 | as 2017 |
| 2023 | rus-tur-266 | as 2021 with a preliminary round (sizes-gaps: preliminary 28 amateur clubs) | 10 | 6, 3, 3, 3, 37, 12 (inference) |
| 2024 | rus-tur-267, rus-tur-268 | type row of 0.6.0: the group seasons | 7 | the class's |
| 2026 | rus-tur-269 | no groups: rounds 1 to 5, round of 16, quarter-finals single; semi-finals two legs; single final | 9 | as 2017 |

C09 (the group seasons of 2005/06 to 2010/11, 2024/25 and 2025/26): the second part of the slice, below. Its rows replace the rows of 2002, 2005, 2011 and 2024 above.

## Emperor's Cup (`jap_emp_cup`, C11)

The rules season 2001/02 is the 2002 edition (aus-jap-kor-136). The class's 7 rounds of 80 clubs, with J1 in round 3, are the editions of 2002 and 2003, so the seasons 2001 and 2002 have no row.

| Row | Rules rows | Text | Rounds | Entry |
|---|---|---|---|---|
| 2003 | aus-jap-kor-138 | 2004: 80 clubs, 24 in round 1, 28 more in round 2, the 12 J2 clubs in round 3, the 16 J1 clubs in round 4 | 8 | 24, 28, 12, 16 (the text's) |
| 2004 | aus-jap-kor-139 to aus-jap-kor-141 | 2005 to 2007: 80 clubs, 47 prefectural winners and the student champion in rounds 1 and 2 (39 and 8 in 2006), JFL and J2 in round 3, 18 J1 in round 4 | 8 | 40, 8, 14, 18 |
| 2007 | aus-jap-kor-142 | 2008: 82 clubs, 48 in round 1, 15 J2 and 1 JFL in round 3, 18 J1 in round 4 | 8 | 44, 2, 16, 18 (80 clubs: 4 fewer in round 1, inference) |
| 2008 | aus-jap-kor-143 to aus-jap-kor-148 | 2009 to 2014: 88 clubs, 48 in round 1, J1 and J2 in round 2 (sizes-gaps: 64 in round 2, 32 in round 3, 16 in round 4) | 7 | 32, 48 (80 clubs: 16 fewer in round 1) |
| 2014 | aus-jap-kor-149, aus-jap-kor-150 | 2015, 2016: J2 and 2 promoted clubs in round 1 with the 48, 12 J1 in round 2, the 4 ACL clubs in round 4 | 7 | 64, 8, 4, 4 (inference: 80 clubs) |
| 2016 | aus-jap-kor-151 to aus-jap-kor-153 | 2017 to 2019: as 2008 | 7 | 32, 48 |
| 2019 | aus-jap-kor-154 | 2020: 52 clubs (COVID-19), the amateur sides in rounds 1 to 5, J2 and J3 champions in the quarter-finals, the top two of J1 in the semi-finals | 8 | 24, 28, 12, 16 (inference: 80 clubs in 8 rounds cannot keep the late entries) |
| 2020 | aus-jap-kor-155 | 2021: 90 clubs, 52 in round 1, 38 in round 2 | 7 | 32, 48 |
| 2024 | aus-jap-kor-159 | 2025: 54 in round 1, 33 in round 2, 1 J1 club later (round 4) | 7 | 38, 41, 0, 1 |
| 2025 | aus-jap-kor-160, aus-jap-kor-161 | 2026 and 2026/27: as 2008 | 7 | 32, 48 |

2027/28 has no text (aus-jap-kor-162): it plays the 2025 row. The rounds are single matches with extra time and penalties.

## J.League Cup (`jap_j_cup`, C12)

The class plays a knockout of 28 clubs in 5 rounds, two legs to the semi-finals. The real cup plays a group stage in every season but the 2011 edition (aus-jap-kor-172: a knockout of five rounds after the earthquake; round 1 and round 2 two legs, quarter-finals and semi-finals single matches, one-match final).

| Row | Rules rows | Rounds | Types |
|---|---|---|---|
| 2010 | aus-jap-kor-172 | 5 (a type row on the class's rounds) | L L E E E |
| 2011 | aus-jap-kor-173 | 5 | the class's again |

C12: the second part of the slice, below. Its rows replace the two rows above.

## The format table

The Danish Cup rows have the tier `n/a` in the rules table, so `make_format_table.py` gave them the shape `comp`, which no engine row can match. A row whose comp_file has rows in the cup table now takes the cup shape. Of the format table's rows, this rule changes only the 27 Danish Cup rows; the new cup table rows change the rows of the Russian, Turkish and Japanese cups, and no row of any other competition changes. The Greek Cup rows have the tier `0` and no rows in the cup table, so they stay `comp` until a slice adds Greek rows.

## Two changes of the engine's dates (`season_cup_engine_when`, `season_cups.c`)

JapEmpCup::create_round_table 0x661ff0 plays its 7 rounds from 29 November to 2 January: rounds a week apart, then the quarter-finals 3 days after round 4, the semi-finals 4 days later (day 0x1b of December, 0x6623bc) and the final 6 days later (day 2 of January of the next year, 0x66245c..0x66245f). Slice 5's check wanted a week between any two rounds, so no Emperor's Cup row was applied ("not applied: 7 rounds do not fit the class's dates" in every edition of the first run, `run-logs/0.7.4-s23/formats1`).

- Two engine rounds that copy two class rounds in a row now keep the class's own gap. Any other pair still needs a week, and a second leg or a draw still may not reach the next round.
- An extra round with no gap of two weeks or more to go into (the Emperor's Cup of 8 rounds) now goes a week before the class's first round and is drawn on the class's first draw day (1 November), so no draw comes before the class's own first draw. Before, such a row was not applied.

Both act only on engine rows; the rows of slice 5 (Belgian Cup, Coppa Italia, KNVB Cup) were all applied before, and a row that was applied before takes the same dates now. These are changes of slice 5's shape: the lead decides.

## The second part of slice 23: phases, League classes and the entrant list (C03, C06, C07, C09, C12, X17)

The engine plays group stages (phases, `docs/research/2026-12-01-format-shapes.md`, "Group stages: the phases"), the League classes ItaCCup and GreCup, and an entrant list that follows the row (lead, 2 December 2026). The rows below are in `ita.tsv`, `gre.tsv`, `rus.tsv`, `tur.tsv` and `jap.tsv`. The facts come from the `format` column of the rules rows and from the season pages of each edition, read on 2 December 2026: Italian Wikipedia (Coppa Italia Serie C, "Coppa Italia Lega Pro 2008-2009" and so on), English Wikipedia (J.League Cup, Greek Football Cup, Russian Cup, Turkish Cup from 2008/09), Turkish Wikipedia (Turkish Cup 2005/06 to 2007/08) and Russian Wikipedia (Russian Cup 2022/23 and 2025/26).

The dates follow the class's dates: an extra round or match day goes into the largest gap between the class's rounds, or, when that does not fit, before the class's first round (`season_cup_engine_when`). So the match days are not the real ones: the Greek groups of 2016/17 play from 28 December to 18 January, the Russian RPL groups of 2025/26 from 29 November to 28 February and after the regions path, not beside it.

A group stage of the game is a round robin: a club meets each club of its group once (`m=1`) or twice (`m=2`). Where the real stage is a league phase in which each club plays only some of the others (the Turkish Cup of 2024/25 and 2025/26, the Greek Cup from 2025/26), the row takes the groups whose round robin comes closest; slice 24 adds the league phase (shapes doc, "What slice 24 adds").

### Coppa Italia Serie C (`ita_c_cup`, C03), a League class

ItaCCup (vtable 0x96c264) plays 16 groups: its own group of 5 (ItaCCup::init_first_group 0x63d5e0), the groups 0 to 14 (create_group_stage 0x63d9e0) and the knockout in slot 15 (advance_stage 0x63d950, create_knockout_stage 0x63dc10). The seasons 2001/02 to 2006/07 have no row: the rules rows give no round format (ita-14 to ita-99).

| Row | Rules rows | Real format | Words | Entry | Groups |
|---|---|---|---|---|---|
| 2007 | ita-116 | 110 clubs (90 Serie C1 and C2, 20 Serie D) in 22 groups of 5, the winners and 10 best runners-up to a knockout of 32, all ties two legs | G L L L L L | 90 32 0 0 0 0 | g=22 m=1 p=1 x=10 |
| 2008 | ita-133 | 75 clubs in 15 groups of 5 (12 of Serie D), 15 winners and 6 best runners-up; round 1 of 48 with the 27 clubs of the Coppa Italia, round 2 of 24, round 3 four groups of 3, semi-finals and final two legs | G E E G L L | 63 48 0 0 4 0 | g=15 m=1 p=1 x=6; g=4 m=1 p=1 |
| 2009 | ita-150 | as 2008, 63 clubs in 13 groups (12 of 5, 1 of 3), 13 winners and 8 runners-up | G E E G L L | 63 48 0 0 4 0 | g=13 m=1 p=1 x=8; g=4 m=1 p=1 |
| 2010 | ita-167 | 58 clubs in 12 groups (11 of 5, 1 of 3), 12 winners and 9 runners-up | G E E G L L | 58 48 0 0 4 0 | g=12 m=1 p=1 x=9; g=4 m=1 p=1 |
| 2011 | ita-184 | 50 clubs in 10 groups of 5, 10 winners, 10 runners-up and the best third | G E E G L L | 50 48 0 0 4 0 | g=10 m=1 p=2 x=1; g=4 m=1 p=1 |
| 2012 | ita-201, ita-218 | 42 clubs in 14 groups of 3, 14 winners and 7 runners-up | G E E G L L | 42 48 0 0 4 0 | g=14 m=1 p=1 x=7; g=4 m=1 p=1 |
| 2014 | ita-235 | 32 clubs in 11 groups (10 of 3, 1 of 2), the winners and 27 clubs of the Coppa Italia: round 1 of 12, round of 32, 16, quarter-finals one match, semi-finals and final two legs | G E E E E L L | 32 12 26 0 0 0 0 | g=11 m=1 p=1 |
| 2015 | ita-252 | 26 clubs in 9 groups, 9 winners and 27: preliminary round of 8 | G E E E E L L | 26 8 28 0 0 0 0 | g=9 m=1 p=1 |
| 2016 | ita-269 | 33 clubs in 11 groups of 3, 11 winners and 27: round 1 of 12 | G E E E E L L | 33 12 26 0 0 0 0 | g=11 m=1 p=1 |
| 2017 | ita-286 | 30 clubs in 10 groups of 3, 10 winners and 27: round 1 of 10 | G E E E E L L | 30 10 27 0 0 0 0 | g=10 m=1 p=1 |
| 2018 | ita-303 | 29 clubs in 11 groups (7 of 3, 4 of 2), 11 winners and 30: preliminary round of 18 | G E E E E L L | 29 18 23 0 0 0 0 | g=11 m=1 p=1 |
| 2019 | ita-320 | 31 clubs in 11 groups (9 of 3, 2 of 2), 11 winners and 29: round 1 of 16; one-match final (COVID-19) | G E E E E L E | 31 16 24 0 0 0 0 | g=11 m=1 p=1 |
| 2021 | ita-354 to ita-456 | the 60 Serie C clubs: round 1 of 56, round 2 adds the 4 in the Coppa Italia; semi-finals and final two legs | E E E E L L | 56 4 0 0 0 0 | - |

The groups of 2 of 2014/15, 2018/19 and 2019/20 played two legs; a group of 2 of the game plays one match (`m=1` for the stage, inference). 2020/21 was not held (ita-337), and the game does not play it ("ita_c_cup is not held in 2020" in the log of the 2016 start, `season_cup_breaks.c`; a cup the table does not hold in a season is slice 21b's, not this slice's). The real counts of 2007/08 and 2008/09 hold Serie D clubs, a division that the game does not hold: the row of 2007 holds the 90 clubs of Serie C, the row of 2008 its 63 (L5).

### Greek Cup (`gre_cup`, C06), a League class

GreCup (vtable 0x96b4b4) plays 11 groups of 4 (its own group, GreCup::create_table 0x5e9260, and the groups 0 to 9, create_group_stage 0x5e9650) and the knockout in slot 10 (advance_stage 0x5e95c0, create_knockout_stage 0x5e9850): the real cup of 2001/02 (gre-pol-cro-1), which has no row.

| Row | Rules rows | Words | Entry | Groups | Notes |
|---|---|---|---|---|---|
| 2002 | gre-pol-cro-2, 3 | L L L L L E | 40 12 0 0 0 0 | - | 52 clubs; the 12 that enter in round 2 (inference) |
| 2004 | gre-pol-cro-4 | L L L L L L E | 36 14 16 0 0 0 0 | - | 66 clubs; the Super League in the round of 32 (inference) |
| 2005 | gre-pol-cro-5 | E E E E R L L E | 4 28 17 16 0 0 0 0 | - | 65 clubs (split inference) |
| 2006 | gre-pol-cro-6 | E E E E R L L E | 6 29 16 16 0 0 0 0 | - | 67 clubs (split inference) |
| 2007 | gre-pol-cro-7 | E E E E R L L E | 10 27 16 16 0 0 0 0 | - | 69 clubs |
| 2008 | gre-pol-cro-8 | E E E E R L L E | 12 26 16 16 0 0 0 0 | - | 70 clubs |
| 2009 | gre-pol-cro-9 | E E E E E R L E | 12 26 16 16 0 0 0 0 | - | 70 clubs; quarter-finals with a replay |
| 2010 | gre-pol-cro-10 | E E E E R L L E | 6 29 16 16 0 0 0 0 | - | 67 clubs |
| 2011 | gre-pol-cro-11 | E E E E E E L E | 4 12 25 16 0 0 0 0 | - | 57 clubs |
| 2012 | gre-pol-cro-12 | E E L L L L E | 28 18 16 0 0 0 0 | - | 62 clubs |
| 2013 | gre-pol-cro-13 | E L L L L E | 28 18 0 0 0 0 | - | 46 clubs |
| 2014 | gre-pol-cro-14 | L G L L L E | 28 18 16 0 0 0 | g=8 m=1 p=2 | 46 clubs: 28 in the preliminary round, the 18 of the Super League at the groups |
| 2015 | gre-pol-cro-15, 16 | L G L L L E | 4 30 16 0 0 0 | g=8 m=1 p=2 | 34 clubs |
| 2017 | gre-pol-cro-17 | L G L L L E | 2 31 16 0 0 0 | g=8 m=1 p=2 | 33 clubs |
| 2018 | gre-pol-cro-18 | E E E G L L L E | 20 20 17 16 16 0 0 0 | g=8 m=1 p=2 | 73 clubs with the local (FCA) cup winners; split inference |
| 2019 | gre-pol-cro-19 | E E E E L L L L E | 8 28 16 16 16 0 0 0 0 | - | 84 clubs; Super League in round 5 (inference) |
| 2020 | gre-pol-cro-20 | L L L E | 12 2 0 0 | - | 14 Super League clubs, two byes (COVID-19) |
| 2021 | gre-pol-cro-21 | E E E E E L L L E | 64 32 0 16 16 0 0 0 0 | - | 128 clubs (split inference) |
| 2022 | gre-pol-cro-22 | E E E E E L L L E | 10 27 16 16 16 0 0 0 0 | - | 85 clubs |
| 2023 | gre-pol-cro-23 | E E E E E L L L E | 4 24 19 16 16 0 0 0 0 | - | 79 clubs |
| 2024 | gre-pol-cro-24 | E E E E L L L E | 32 16 16 16 0 0 0 0 | - | 80 clubs |
| 2025 | gre-pol-cro-25 | P G P P L E | 22 9 8 4 0 0 | g=4 m=1 p=3 | 31 clubs; the league phase of 20 (4 matches each) as four groups of five (4 matches each); 1st to the quarter-finals, 2nd and 3rd to the play-offs (the real 1st to 4th and 5th to 12th of one table); no extra time before the semi-finals |
| 2026 | gre-pol-cro-26, 27 | P P G P P L E | 2 21 5 8 4 0 0 | g=4 m=1 p=3 | 28 clubs; the league phase of 16 as four groups of four (3 matches, the real 4) |

The rows of 2018/19 to 2024/25 hold local cup winners and amateur clubs (Gamma Ethniki and the FCA cups) that the game holds only in part: a first round with fewer clubs plays then (the log line "the first round smaller for want of clubs").

### Russian Cup (`rus_cup`, C07)

| Row | Rules rows | Words | Entry | Groups | Notes |
|---|---|---|---|---|---|
| 2020 | rus-tur-74 | P P P G P P P P | 28 26 20 10 16 0 0 0 | g=10 m=1 p=1 | 90 clubs: the 1/256 and 1/128 finals of the PFL path, the 1/64 with the 20 FNL clubs (20 winners), ten groups of three with 10 RPL clubs, the winners and six RPL clubs in the last 16 (the six byes: inference from 10 + 6 = 16) |
| 2021 | rus-tur-75 | P P P G P P P P | 42 23 14 15 16 0 0 0 | g=11 m=1 p=1 | 99 clubs: rounds of 42, 44 and 36, then 18 winners and 15 new clubs in eleven groups of three, the winners and five byes in the last 16 |
| 2022 | rus-tur-76 to rus-tur-80 | E E E E E E G E L L E | 34 39 0 18 0 0 16 16 0 0 0 | g=4 m=2 p=3 pass=1 | 107 clubs (2023/24 and 2024/25; 2025/26 104): the regions path of six rounds (34, 56, 28, 32 with the 18 First League clubs, 16, 8) to 4 clubs; the RPL path of four groups of four home and away; the 12 clubs placed 1st to 3rd and the 4 of the regions path in a last 16 |

The real paths meet as a double-elimination bracket (the 1st and 2nd of each group in the upper bracket, the 3rd in the lower) and end in a superfinal. The game plays one knockout of the 16 (a choice of this slice that nobody approved: a straight knockout of the same clubs, with the two-leg rounds of the RPL path for the quarter-finals and semi-finals). The group matches of 2020/21 and 2021/22 that end level go to penalties for a bonus point: slice 24 adds it (`pens=1`). The class holds 48 clubs; the rows hold the real 90 to 107 and the list takes the nation's other clubs with a squad. The game does not hold the Second League zones and the amateur clubs (C08), so the first rounds are smaller (the log line "the first round smaller for want of clubs"); the rounds from the 1/64 final (2020/21) and the round of 32 of the regions path (2022/23 on) keep their size.

### Turkish Cup (`tur_cup`, C09 and X17)

| Row | Rules rows | Words | Entry | Groups | Notes |
|---|---|---|---|---|---|
| 2002 | rus-tur-245 | E E E E E E | 32 16 0 0 0 0 | - | X17: 48 clubs, the strongest 16 in round 2 (split inference) |
| 2003 | rus-tur-246, 247 | E E E E E E | 64 0 0 0 0 0 | - | the row of 2002 of slice 23 for 2003/04 and 2004/05 |
| 2005 | rus-tur-248 to 251 | E E G L L E | 36 14 4 8 0 0 | g=4 m=1 p=2 | 54 clubs (Turkish Wikipedia: round 1 of 36, round 2 of 32 with 14 Super Lig clubs, four groups of five with the top four seeded); English Wikipedia gives 72, its rounds do not add up to it |
| 2009 | rus-tur-252, 253 | E E E G L L E | 36 18 14 4 8 0 0 | g=4 m=1 p=2 | 72 clubs with a play-off round |
| 2011 | rus-tur-254 | E E E E E E E | 22 17 18 0 0 0 0 | - | X17: 57 clubs, the real 22, 17 and 18 |
| 2024 | rus-tur-267 | E E E E E G E E E | 32 48 38 23 9 5 8 0 0 | g=4 m=1 p=2 | 155 clubs: rounds of 32, 64, 70, 58 and 38, four groups of six (each club plays 3 matches in real life, 5 here: X27, slice 24), the holders and four European clubs at the groups |
| 2025 | rus-tur-268 | E E E E G E E E | 90 33 17 10 5 8 0 0 | g=3 m=1 p=2 x=2 | 155 clubs: rounds of 90, 78, 56 and 38, three groups of eight (4 matches each in real life, 7 here: X27), the top two and the two best thirds |

The 0.6.0 group rows of 2005 and 2024 (`season_cups_more.c`) end: the engine plays those seasons. 2012/13 to 2016/17 stay on the 0.6.0 group code.

### J.League Cup (`jap_j_cup`, C12)

The rules season Y holds the edition of Y + 1 (aus-jap-kor-163: the 2001/02 season is the 2002 edition). The 2002 edition (season 2001/02) keeps the class form: the table has no row before 2002.

| Row | Edition | Words | Entry | Groups | Notes |
|---|---|---|---|---|---|
| 2002 | 2003 | G L L E | 14 8 0 0 | g=4 m=2 p=1 x=2 | 14 J1 clubs in groups of 4, 4, 3 and 3; the 4 winners and 2 runners-up with 2 clubs in Asia in the quarter-finals |
| 2003 | 2004 | G E E E | 16 8 0 0 | g=4 m=2 p=2 | the top two to single-match ties |
| 2004 | 2005 | G L L E | 16 8 0 0 | g=4 m=2 p=1 x=2 | 18 clubs, 2 byes |
| 2005 | 2006 | G L L E | 17 8 0 0 | g=4 m=2 p=1 x=3 | one bye |
| 2006 | 2007, 2008 | G L L E | 16 8 0 0 | g=4 m=2 p=1 x=2 | two byes |
| 2008 | 2009, 2010 | G L L E | 14 8 0 0 | g=2 m=1 p=2 | two groups of seven, four byes |
| 2010 | 2011 | L L E E E | 12 2 4 0 0 | - | the knockout after the earthquake: round 1 of 12, round 2 with 2 more, four byes to the quarter-finals |
| 2011 | 2012 to 2016 | G L L E | 14 8 0 0 | g=2 m=1 p=2 | as 2008 |
| 2016 | 2017 | G L L L E | 14 4 6 0 0 | g=2 m=1 p=3 | the winners to the quarter-finals, the 2nd and 3rd to the play-off stage, four byes |
| 2017 | 2018, 2019 | G L L L E | 16 8 4 0 0 | g=4 m=2 p=2 | J1 and two J2 clubs: four groups of four, a play-off of 8, four byes |
| 2019 | 2020 | G E E E | 16 8 0 0 | g=4 m=1 p=1 x=1 | COVID-19: single round robin, the winners and the best runner-up, three byes |
| 2020 | 2021, 2022 | G L L L E | 16 8 4 0 0 | g=4 m=2 p=2 | as 2017 |
| 2022 | 2023 | G L L E | 20 8 0 0 | g=5 m=2 p=1 x=3 | five groups of four, no byes |
| 2023 | 2024 | E E E L L L E | 34 23 0 0 3 0 0 | - | all 60 clubs: the first round's brackets as three knockout rounds to 10 winners, a play-off round of 10, the prime round with 3 byes |
| 2024 | 2025 on | E E E L L L E | 54 1 0 1 4 0 0 | - | 55 clubs in 7 brackets as three rounds to 7 winners, the club in the AFC Champions League Two in the play-off round of 8, four byes to the prime round. The edition of 2026/27 (rules season 2026, aus-jap-kor-188) has two sources that differ (54 clubs in 4 groups, or 58 in 6) and plays this row (inference) |

The 2024 and 2025 editions play their first round in brackets of 5 to 8 clubs (single-elimination "groups"): a knockout, so the row has no `G`. The game holds J1 and J2 (and J3 where a database has it): a first round with fewer clubs plays when the clubs are not there.

## What stays open

- The league phases (one table, each club plays some of the others) of the Turkish Cup of 2024/25 and 2025/26 and the Greek Cup from 2025/26 play as groups; the bonus point of a level group match won on penalties (the Russian Cup of 2020/21 and 2021/22) is not played. Slice 24 adds both (shapes doc, "What slice 24 adds").
- The double-elimination bracket of the Russian Cup from 2022/23 plays as a straight knockout of the same 16 clubs (a choice of this slice that nobody approved; X29).
- New items for slice 24 (open): X27 the Turkish Cup's league-phase groups of 2024/25 and 2025/26, X28 the Greek Cup's league phase from 2025/26, X29 the Russian Cup's bonus point (2020/21, 2021/22) and double-elimination bracket (2022/23 on). The lead renumbers them at the merge.
- The season 2001/02 keeps the class form of every cup (the cup table has no row before 2002, Q152). The real J.League Cup of that season (aus-jap-kor-163: 16 J1 clubs in four groups) and the real Russian Cup (rus-tur-55: nine rounds) differ from it, and no division outside the game explains that, so L5 does not cover them: item X30 (open, the lead decides between Q152 and L1).

## Not settled (L27 and "no cuts", 2 December 2026)

No field of this file was checked against a start's database by club name, so the items C03, C05 to C12 and X17 are open.

- A first round "smaller for want of clubs" counts only clubs with 15 players or more (`season_cup_engine_more`). Clubs of the nation with fewer players are in the databases and are left out. Short fields in the runs: Greek Cup 50 to 60 clubs for 65 to 128, Russian Cup 50 to 56 (October 2016 database) for 90 to 107 and 101 to 106 (December 2025) for 107, Turkish Cup 70 for 155 (2024/25) and 144 for 155 (2025/26), J.League Cup 49 for 60.
- The list takes the strongest clubs of the nation, not the clubs that entered. The Emperor's Cup of 2020 (52 clubs: 48 amateur clubs, the J2 and J3 champions and two J1 clubs) needs a rule for which clubs enter: 52 of the strongest clubs would be J1 and J2 clubs that did not play. It still plays 80 clubs.
- The Russian rows of 2002 to 2019 (three early rounds of one tie each) are not compared with the real rounds.
- Every split marked inference, and the Greek splits, are arithmetic from a total and a round count, not read on a season page.
- `season_cup_phases_advance` cannot play a league phase, a bonus point or a second bracket: X27 to X29.

## The third part: real entries, byes and short squads

This part replaces the rows of the tables above where they differ. `tools/seasons/cup_ties.tsv` gives the matches of each round of 113 cup seasons with the season page, read on 2 December 2026 (English Wikipedia, for Russia 2002/03 to 2019/20 Russian Wikipedia, for Italy Italian Wikipedia). The ctest `season_cup_ties` compares each with the row, so a wrong entry fails. Its list UNCHECKED names the rows with no such line and the reason.

### Short squads

The limit of 15 players of the engine was a misreading. `VIRTUAL_STAFF::fill_fixture_squads` 0x90d2f0 tops up both clubs of a fixture (`top_up_club_squad` 0x90dae0, calls at 0x90d3bd and 0x90d3f4) and only then counts 15 players (0x90d43a to 0x90d469). The top-up makes virtual players up to 20 (0x90df2b, 0x90df68) or 25 in the squad (0x90ddbc). It gives none to a club with no nation (0x90db33 to 0x90db38) or with one of two fixed ids (0x90db40, 0x90db54), and has more refusals for national sides only (0x90dc77, 0x90dd0f to 0x90dd30, behind the test 0x90dc56). So a club of the database with a nation plays with any squad, as the 86 of HolCup do (44 to 48 Dutch squads of 15). The engine adds no second team: a name that `season_clubs_reserve_name` knows, or a division whose name starts with Reserve.

### Byes

- A club of the list with a bye in a round is a new club of the round after it, so it needs no code.
- Winners with byes: a number below 0 in the entry. `Cup::map_fixture_tree` 0x518790 has this rule itself. When the next round has no free place, it links the winner of a tie to the round after the next (0x518fb1 to 0x5190f1, tie +0x12), and it shuffles the ties first when the next round holds fewer than half as many (0x518d22 to 0x518da1). `Cup::process_fixture` 0x51a150 reads +0x12 at 0x51a472, and `Cup::randomize_round_teams` 0x51e220 keeps the tie's feeder round (+0xe, +0x10). A round with byes takes no new club, as the winners would take its places.
- An odd round is played as the page plays it: the club with the bye enters in the next round. Where the page does not say which club, the row gives the bye to a new club of that round (Greek Cup 2006/07, 2019/20 and 2023/24). The ties are the page's.

### What is not real yet

- KNVB Cup 2003/04: 41 ties, then 20. One winner (the second team of Heerenveen) did not play round 2. The engine has no withdrawal. The row of 2003 is still wrong.
- KNVB Cup 2016/17: the page gives no preliminary rounds. KNVB Cup 2020/21: the byes of the excluded amateur clubs in round 2 are not played.
- Greek Cup 2018/19 (round 2 of 5 ties before the groups: byes in a row with groups) and 2022/23 (the page's rounds do not add up).
- Russian Cup 2015/16: 19, 20 and 12 ties, then two ties of four losers of the 1/64 final for a place in the round of 32. The row of 2014 plays it. The engine has no second chance for a loser.
- Emperor's Cup of 2020: the entrant rule `2@1 1@2 1@3 48@3+` takes the J1 and J2 clubs by the place of their last finished season. The real clubs were the top two and the champions of the 2020 seasons, which end after the list is made. The databases of 2016 and 2025 hold no J3: their clubs sit in the Administrative Division and their rank 3 is the JFL record.
- Greek Cup 2023/24: three winners of round 4 have a bye past round 5, in which nine Super League clubs enter. The engine has no byes of winners in a round with new clubs, so three Super League clubs skip round 5 in place of them. The ties are the page's.
- Second teams: the Dutch cup of 2003/04 to 2006/07 had second teams (Young Ajax and others). The class's own list holds some (0x5f4820). The engine adds none.
- A field of the real size can hold clubs of the nation that did not enter that season, because the databases hold only a part of the real entrants.
- The Danish Cup of 2017/18 to 2019/20 has 102 clubs by its ties. The page of 2017/18 says 101. The Turkish Cup of 2003/04 and 2004/05 has 47 and 48 clubs by its ties. The pages say 72. The Russian Cup of 2002/03 has 144 clubs by its ties (the page: 145) and that of 2005/06 has 115 (the page: 117).
