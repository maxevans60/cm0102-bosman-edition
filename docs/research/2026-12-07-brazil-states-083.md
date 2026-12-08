# Brazil for 0.8.3 (issue 191): the state championship rows

Research of 6 and 7 December 2026. No game code changes. The row format is in `2026-12-02-brazil-states-rows.md`.

## What the game already plays

The issue table comes from the 0.7.3 check. 0.7.4 built most of it (`2026-12-01-format-items.tsv`):

| Item | Competition | State |
|---|---|---|
| P70 | Série B promotion ties 2026 to 2028 | done in 0.7.4 |
| P71 | Série A knockout 2002 | done in 0.7.4 |
| S15 | Série B group stages 2003 to 2005 | done in 0.7.4 |
| S16 | Série C stages | done in 0.7.4 |
| O05, O06, O07 | regional cups, Primeira Liga, Supercopa do Brasil | done in 0.7.4 |
| S17 | state championships | open: 8 states built in part, 16 states in the 0.7.3 form |
| O32 | Acriano, Piauiense and Tocantinense in the 2016 and 2025 databases | open |

So the research of this round covers S17 and O32 only.

## The rows

Files: `bra-states/<uf>-rows.tsv` and `<uf>-stages.tsv`. Check: `python3 tools/seasons/check_bra_states.py --counts` (0 faults).

- The eight states of 0.7.4 (sp, rj, mg, rs, pr, ba, pe, ce): 89 done, 54 level, 65 open (before: 83, 57, 68).
- The other 16 states, new this round: 70 done, 191 level, 4 part, 151 open.
- All 24 states: 159 done, 245 level, 4 part, 216 open of 624 rows.

The 16 new states are in `MORE_STATES` of the checker. `make_bra_formats.py` reads `STATES` only, so these rows do not reach the game until the build round moves them. `not-exact-rows.txt` is not made again for the same reason.

Most `level` rows have a semi-final or final with no level tie in that season and no regulation found, so the level rule is `usual`.

## O32: real club counts

| State | 2016 | 2017 | 2025 | 2026 |
|---|---|---|---|---|
| Piauiense | 8 | 7 | 8 | 8 |
| Acriano | 8 | 8 | 8 | 8 |
| Tocantinense | 8 | 8 | 8 | 8 |

Sources are in the row files (RSSSF Brasil, the FFP and FFAC regulations, Conexão Tocantins). A second publisher agrees with each count (`bra-states/check-083.tsv`). The databases of those years hold 1 to 3 clubs of each state, so the real count needs clubs that the database does not place in the state.

## Rules table values the pages contradict

Each row has a `clubs:` or `down:` note. The second-source check agrees with all of them (pa 2013 has Wikipedia only).

- Clubs: mt 2011 12, mt 2024 10, pa 2006 14, pa 2013 14, go 2004, pi 2003 10, pi 2006 10, pi 2011 9, ma 2011 10, df 2005 12, es 2004 9, ms 2007 11, mg 2011 12.
- Down: mt 2006 2, mt 2009 4, mt 2010 4, pa 2013 2, pa 2022 2, df 2017 2, ms 2010 4, ms 2014 4, to 2008 2, mg 2011 2, se 2020 2 and am 2020 2 (the form before the COVID stop; no club went down).

## Open rows by missing block

| Block | Rows |
|---|---|
| Groups named by club list, no rule | about 38 (ac, ma, am, pi, ba 2003 to 2005, rs 2002) |
| Two-leg tie decided by points or wins, then extra time or penalties | about 22 (sc, go, pi, ac, am, al, pr, pe, ce) |
| Final or tie of up to three matches | 8 (go 2002, pi 2002, 2003, ma 2006, ms 2002, 2003, ce 2017, pe 2013) |
| Best loser or lucky loser goes on | 8 (to 2002, 2003, 2006, 2019, mt 2003 to 2005, pb 2016) |
| Side cup that decides national places (Troféu Inconfidência) | 8 (mg 2020 to 2027) |
| Relegation over both turns with protected clubs | 5 (rs 2009 to 2013) |
| Neutral semi-finals and final | 4 (rj 2009, 2010, 2012, rn 2017) |
| Rio turn rules, more than 10 stages | 4 (rj 2017 to 2020) |
| Better club goes through but plays the first leg at home | 3 (pr 2008, ba 2010, 2011) |
| Other blocks, one or two rows each | about 20 |
| No page or page incomplete (rsssfbrasil.com refused connections all session) | about 75, with the 2027 rows |

## Decisions for Max

1. Side cups. rs 2025 and 2026 leave out the Troféu Farroupilha and are done. mg 2020 to 2026 keep the Troféu Inconfidência rows open. Recommended: leave the side cup out in both states, as the rule for national play-offs does.
2. Groups drawn by lot or named with no rule. Recommended: one new block that takes the groups by club name, since it opens about 38 rows.
3. Santa Catarina 2004 to 2006: no club goes down by the rules of the top division itself. Recommended: keep `-`.
4. Home side of the final by all matches (`*`) in pb 2023, 2024 and 2026. Recommended: yes, the rows move to done.
5. A second pass on the rows with no page when rsssfbrasil.com answers again. Recommended: yes.
6. Third-place matches that give only a Copa do Brasil place (se 2026, sc 2026): leave them out. Recommended: yes.

## Build of 8 December 2026 (G5)

- The 16 states reach the game: `make_bra_formats.py` reads `ALL_STATES` and `season_bra_champ.c` knows all 24 (fault F415).
- Second pass (decision 5) with rsssfbrasil.com answering again: al, se, rn, pb, mt, ms, ma, es, df, rs, ac and to.
- Named groups (decision 2, recommended answer taken): `<uf>-groups.tsv`, the format in `2026-12-02-brazil-states-rows.md`.
  The game puts the clubs whose names meet the list in their groups (`season_bra_form_deal`).
- Nine rows that the research read but the engine cannot play are open with the engine reason; their stages are in
  `bra-states/engine-blocked.tsv`: sc 2026 bonus points; rn 2016, pi 2013, pi 2015 level et-better; ms 2011 better club
  through with the second leg drawn by lot; es 2003, 2005 a fourth place with no rule when one club wins both turns;
  rn 2013, ms 2009 more match days than the game's state season. es 2006, 2007 now name the first final's winner as the
  champion when the last final is not played.
- All 24 states before: 159 done, 245 level, 4 part, 216 open. After: 171 done, 284 level, 4 part, 165 open of 624.
