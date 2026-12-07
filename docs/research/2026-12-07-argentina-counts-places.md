# Argentina: club counts and places (0.8.3 research R6, sub-agent A1, issue 158)

Pages read on 6 and 7 December 2026 with `curl` (raw wikitext and raw HTML). No game run. The row is the rules row of
`docs/research/rules-0.6.0/arg.tsv`: calendar-year seasons hold the real year (row 2014/15 is the 2015 season).

Publishers:

- W: Wikipedia. en.wikipedia season pages (the `all=` source of each row), es.wikipedia "Campeonato de Primera B
  Nacional YYYY-YY" and "Campeonato de Primera Nacional YYYY" pages. One publisher.
- R: RSSSF. Primera: `tablesa/arg02.html` to `arg09.html`, `arg2010.html` to `arg2026.html` (`arg2015.html` is the 2014
  transition, `arg2015a.html` the 2015 season). Second division: `arg2-02.html` to `arg2-09.html`, `arg2-2010.html`, then
  the second-level section of the season page. Where RSSSF has no page, the second publisher is named in the row.

## 1. The rules table against two publishers

A: agrees. D: disagrees (corrected in arg.tsv, see below). n: the field is n/a. The `playoffs` check is of the kind and
places of the ties, not every detail of the text.

### Primera División (arg_prm)

| Row | Real | clubs | up | down | playoffs | Notes |
|---|---|---|---|---|---|---|
| arg-usa-1 | 2001/02 | 20 W A, R A | n | 2 W A, R A | promoción 17th, 18th: W A, R A | R: both promoción ties kept the Primera clubs |
| arg-usa-2 to -11 | 2002/03 to 2011/12 | 20 W A, R A | n | 2 W A, R A | promoción 17th, 18th: W A, R A | W infoboxes of 2009/10 to 2010/11 list the promoción losers too (3 and 4 in all). 2010/11: Gimnasia v Huracán level on the average, one match (R) |
| arg-usa-12 | 2012/13 | 20 W A, R A | n | 3 W A, R A | Superfinal: W A, R A | |
| arg-usa-13 | 2013/14 | 20 W A, R A | n | 3 W A, R A | Superfinal; decider Colón v Rafaela: W A, R A | R: 19th, 20th down, 18th by the decider |
| arg-usa-13b | 2014 transition | 20 W A, R A | n | 0 W A, R A | none: W A, R A | |
| arg-usa-14 | 2015 | 30 W A, R A | n | 2 W A, R A | Liguillas: W A, R A | |
| arg-usa-15 | 2016 | 30 W A, R A | n | 1 W A, R A | zone final: W A, R A | |
| arg-usa-16 | 2016/17 | 30 W A, R A | n | 4 W A, R A | none: W A, R A | |
| arg-usa-17 | 2017/18 | 28 W A, R A | n | 4 W A, R A | none: W A, R A | |
| arg-usa-18 | 2018/19 | 26 W A, R A | n | 4 W A, R A | none: W A, R A | |
| arg-usa-19 | 2019/20 | 24 W A, R A | n | 0 W A, R A | none: W A, R A | R: "AFA ended the season and annulled the relegations on April 27". 0 is the real end rule under L22 ("play in full, then apply that season's real end rules") |
| arg-usa-20 | 2021 | 26 W A, R A | n | 0 W A, R A | none: W A, R A | |
| arg-usa-21 | 2022 | 28 W A, R A | n | 2 W A, R A | none: W A, R A | |
| arg-usa-22 | 2023 | 28 W A, R A | n | 2 W A, R A | annual-table decider: W A, R A | R: "Desempate por el segundo descenso" |
| arg-usa-23 | 2024 | 28 W A, R A | n | 0 W A, R A | none: W A, R A | R: "Relegation was cancelled". See decision 3 |
| arg-usa-24 | 2025 | 30 W A, R A | n | 2 W A, R A | knockouts, decider: W A, R A | |
| arg-usa-25 | 2026 | 30 W A, R A | n | 2 W A, R A | knockouts, decider: W A, R A | R arg2026: first by the averages, second by the annual table |
| arg-usa-26 | 2027 | 30, news A | n | 2, news A | top 16 knockouts: news A | No W or R page yet. Sources in section 3 |
| arg-usa-27 | 2028 | inference | n | inference | inference | Note corrected, see below |

### Second division (arg_second)

| Row | Real | clubs | up | down | playoffs | Notes |
|---|---|---|---|---|---|---|
| arg-usa-28 | 2001/02 | 25 W A, R A | 2 W A, R A | 7 W A, R A | W A, R A | R: 2 per affiliation table plus the "worst 3 averages" of the general table |
| arg-usa-29 | 2002/03 | 20 W A, R A | 2 W A, R A | 2 W A, R A | W A, R A | R: one relegation table per affiliation |
| arg-usa-30 | 2003/04 | 20 W A, R A | 2 W A, R A | 2 W A, R A | W A, R A | R and es.wikipedia: the promoción place is a two-club tie (3rd v 5th, "Third Promotion Playoff Qualifying"), not a Reducido. The text says "Torneo Reducido"; the game form `next2.2b` is right |
| arg-usa-31 | 2004/05 | 20 W A, R A | 2 W A, R A | 2 W A, R A | Reducido 4th to 7th: W A, R A | es: "sin importar su zona de origen" |
| arg-usa-32 | 2005/06 | 20 W A, R A | 2 W A, R A | 2 count A; method D (W, R) | Reducido 3rd to 6th: W A, R A | Corrected: one table per affiliation |
| arg-usa-33 | 2006/07 | 20 W A, R A | 2 W A, R A | 2 W A, R A | Reducido 4th to 7th: W A, R A | |
| arg-usa-34 to -38 | 2007/08 to 2011/12 | 20 W A, R A | 2 W A, R A | 2 direct W A, R A | 3rd, 4th promoción: W A, R A | 2011/12: R from arg2012.html |
| arg-usa-39 | 2012/13 | 20 W A, R A | 3 W A, R A | 2 W A, R A | none: W A, R A | R: "worst average" |
| arg-usa-40 | 2013/14 | 22 W A, R A | 3 W A, R A | 4 count A; method D (W, R) | tie-breaker for 3rd: W A, R A | Corrected: last four of the average table |
| arg-usa-40b | 2014 transition | 22 W A, R A | 10 W A, R A | 0 W A, R A | none: W A, R A | |
| arg-usa-41 | 2015 | 22 W A, R A | 2 W A, R A | 4 count A; method D (W, R) | Reducido 2nd to 5th: W A, R A | Corrected: last four of the average table, with a play-off of two level clubs |
| arg-usa-42 | 2016 | 22 W A, R A | 1 W A, R A | 1 W A, R A | none: W A, R A | |
| arg-usa-43 | 2016/17 | 23 W A, R A | 2 W A, R A | 4 W A, R A | none: W A, R A | |
| arg-usa-44 | 2017/18 | 25 W A, R A | 2 W A, R A | 6 W A, R A | Reducido 2nd to 9th: W A, R A | R: a title play-off (Aldosivi v Almagro, level on points) came first |
| arg-usa-45 | 2018/19 | 25 W A, R A | 2 W A, R A | 2 W A, R A | Reducido: W A, R A | R: one average table per affiliation, the last of each down. The title play-off loser (Sarmiento) took the "2nd" place in the Reducido |
| arg-usa-46 | 2019/20 | 32 W A, R A | 2 W A, R A | 0 W A, R A | W A, R A | Relegation annulled 27 April 2020 (R); 0 under L22 |
| arg-usa-47 | 2021 | 35 W A, R A | 2 W A, R A | 0 W A, R A | W A, R A | zones of 17 and 18 (R: 32 and 34 matches) |
| arg-usa-48 | 2022 | 37 W A, R A | 2 W A, R A | 2 W A, R A | Reducido 2nd to 13th: W A, R A | |
| arg-usa-49 | 2023 | 37 W A, R A | 2 W A, R A | 2 W A, R A | W A, R A | zones of 19 and 18 |
| arg-usa-50 | 2024 | 38 W A, R A | 2 W A, R A | 3 W A, R A | W A, R A | R: Brown and Rafaela level for 19th of zone B played off; Rafaela lost the "third relegation match" to Talleres |
| arg-usa-51 | 2025 | 36 W A, R A | 2 W A, R A | 4 W A, R A | W A, R A | |
| arg-usa-52 | 2026 | 36 W A, AFA A | 2 W A, AFA A | 4 W A, AFA A | W A, AFA A | AFA Boletín Especial 6823 (reglamento 2026): 36 clubs, final of the zone winners, Reducido, "DESCENSOS (CUATRO)". Season not finished |
| arg-usa-53, -54 | 2027, 2028 | unknown | unknown | unknown | unknown | See section 3 and decision 4 |

### Corrections made in arg.tsv

Each has the old value as `was:` in `notes` and the URLs added to `sources`.

- arg-usa-32 (2005/06) `down`: was "2 direct (bottom two of the average table)". Now "2 direct (the worst average of each
  affiliation ...)". RSSSF arg2-06 shows a Metropolitana and an Interior relegation table, the last of each relegated.
  es.wikipedia (section Descensos): "Descendieron los 2 equipos con peor promedio, uno por cada zona de origen". The
  general paragraph higher on the same es page says "los dos últimos de la tabla", so audit H read that paragraph. The
  clubs that went down are the same under both readings. The game method differs (section 2, item D).
- arg-usa-40 (2013/14) `down`: was "4 (infobox; bottom two of the table faced relegation by affiliation)". Now "4 (the
  last four of the three-season average table)". RSSSF arg2014 (19th to 22nd of the relegation table); es.wikipedia
  "Los cuatro últimos de dicha tabla descendieron".
- arg-usa-41 (2015) `down`: was "4 (bottom four of the table, by affiliation)". Now the last four of the average table,
  with a one-match play-off of two clubs level on the average at the line (RSSSF arg2015a; es.wikipedia tabla de
  promedios).
- arg-usa-27 (2028) `notes`: said "The reports say the format repeats in 2028". Neither report says it (eleconomista.com.ar
  n99315 and diariopanorama.com 571199 name 2028 only for a proposed Primera v Primera Nacional promoción). Now marked
  as an inference.

### tests/reference/league_sizes.tsv

No mismatch of clubs, up or down with arg.tsv after the corrections (the corrections change no count). The file ends at
season 2026, so rows arg-usa-27 and arg-usa-54 have no line, as for every nation. The `reference_clubs` and `check`
columns are empty for every arg_second row and for arg_prm 2026. Not edited.

## 2. What the game plays now, item by item

Evidence of the game: the comp records (clubs, up, up play-off, down) and the format lines of the release 0.8.1 sweep
(`run-logs/release-0.8.1/sweep/t6`, `final`, RECOMP_CHECKS=1, result PASS) and of the 0.8.0 regression lanes
(`run-logs/0.8.0-rg/t2003` to `t2022`). These show the places that the code sets. They do not count the clubs that moved:
the logs of the Primera relegation (`RECOMP_SIZE_LOG`) are off in those runs. I counted no club moves.

| Item of the issue | Status | Evidence |
|---|---|---|
| Primera 2013/14: 3 down | Played | `season_arg_down_places` (season_arg_plan.c line 13: rows to 2013 give 3); the Primera relegates by its averages in `relegated()` and `arg_record_honours` (season_sizes_arg.c); ctest `arg_prm_plan` checks the counts. Comp record of edition 2013: down 3 (0.8.1 sweep, 0.8.0-rg t2013) |
| Primera 2016/17, 2017/18, 2018/19: 4 down | Played | season_arg_plan.c line 16; comp records of editions 2016, 2017, 2018: down 4 |
| Primera 2019/20 | Played as 0 down | The rules row is now 0 (L22); season_arg_plan.c line 17; comp record down 0. The issue's "3 or 4" was the row of 0.7.2 |
| Second 2021/22 to 2024/25 counts | Played | Comp records (0.8.1 sweep): row 2021 37 clubs, row 2022 37, row 2023 38, row 2024 36. All four agree with the rows |
| Second 2001/02 places | Played | Comp record of 2001: 25 clubs, 2 up, 7 down (0.8.1 sweep t6 leg2001; 0.7.4-arg/a2001). The class's own form (X03, `form_of` in season_sizes_arg_second.c) |
| Second 2015/16 places | Played | Edition 2016 (the short season): 22 clubs, 1 up, 1 down |
| Second 2018/19 places and Reducido | Played | 25 clubs, 1 up plus 8 Reducido places, 2 down; format line `form:2-9,8.2b,4.2b,2.2e ladder:8` (0.8.0-rg t2018); `season_arg_reducido_of` row 2018 |
| Second 2023/24 places | Played | 38 clubs, 2 up, 3 down; form `down.1en` (the relegation play-off) in `tools/seasons/play_off_forms.tsv` line 73 |
| Inter-zone derby matches of 2023 and 2025 | Built; the fixture is not provable without a game run | `season_arg_second_derbies` (season_arg_po_plan.c line 110: rows 2023 and 2025, equal zones), `season_arg_second_zone_plan` (season_arg_plan.c line 110, derby rounds 7 and 25). The 0.8.0-rg log has "format 2023/24 arg_second ... derbies.rest". No log I found lists a derby fixture |
| Reducido of 2004 to 2006 | Played | play_off_forms.tsv line 64 (`next4.2b,17vR.2b`); 0.8.0-rg logs: "arg_second 2004: Reducido final ...", the same for 2005 and 2006 |

Further differences found by reading the code (no game run):

- A. Rows 2012 to 2018 of the second division relegate by the places of the table. Real life used the average table
  (RSSSF: 2012/13 "worst average", 2013/14, 2015, 2016, 2016/17, 2017/18 average tables) and in 2018/19 one average
  table per affiliation. `season_arg_second_avg_of` returns 0 for rows after 2011, so the averages mode is off. The
  counts are right; the clubs can differ.
- B. Row 2005 (2005/06) relegates the two worst averages of one table (mode 1). Real: the worst of each affiliation
  (mode 2, as rows 2002 and 2003). The 0.8.0-rg run sent two Interior clubs down in 2005.
- C. Row 2003/04's promoción qualifier is a two-club tie in the game and in real life; only the rules text said Reducido.
- D. The Primera relegation of 2024 (row 2023/24) is 0 in the game and the rules row, by the AFA decision of 17 October
  2024. See decision 3.

## 3. Real 2027 (row 2026/27) and 2028 (row 2027/28)

### Liga Profesional

Announced (LPF executive committee, 29 October 2026; eleconomista.com.ar n99315, diariopanorama.com 571199):

- 30 clubs, no zones. 30 rounds: each club meets the other 29 once and its derby rival a second time.
- Apertura (rounds 1 to 15) and Clausura (rounds 16 to 30), each with the top 16 of the shared table in knockouts from
  the round of 16 (1st v 16th). Semi-finals and finals at neutral grounds. A league champion is the leader of the 30
  rounds. The annual table gives the continental places.
- 2 down: one by the averages, one by the annual table. 442.perfil.com (22 October 2026) also says the LPF kept this
  regime. Start 24 January 2027.

Inferred: the tie-breaker for a level relegation place is that of 2026 (no 2027 regulation text found). Rules row
arg-usa-26 agrees with all of this.

2028: nothing is announced. A Primera v Primera Nacional promoción was proposed and "quedó pendiente de análisis para
una eventual implementación a partir de 2028" (eleconomista). Row arg-usa-27 is an inference that 2027 repeats.

### Primera Nacional

Announced (AFA executive committee, 22 October 2026; 442.perfil.com and derechadiario.com.ar, both citing earlier
reports):

- The promoción returns from 2027, from the Primera Nacional down. It does not touch the Liga Profesional.
- The last two of each zone go down directly, as in 2026 (4 direct).
- One club of each zone plays a promoción of two legs against a club of the third level: one against a Primera B
  Metropolitana club, one against a Federal A club. The lower club is at home first. A level aggregate keeps the higher
  club up (no extra time, no penalties).
- Perfil: "Esto no modificará la cantidad de equipos" in the divisions.

The two reports differ on which club plays it. Perfil says the third-last of the direct affiliates and of the indirect
affiliates (it also says "penúltimos" in one sentence). La Derecha Diario says the 16th of each zone, zone A against
Federal A and zone B against Primera B. In zones of 18 the 16th is the third-last. No AFA bulletin for 2027 was found.

Inferred: 36 clubs in two zones of 18, and the up places of 2026 (final of the zone winners, Reducido). No page states
them for 2027. 2028: nothing announced.

What the game does now: row 2026/27 has no format, so it plays the form of row 2025 (`season_arg_second_form_row`, Q248).
The 0.8.1 sweep shows edition 2027 with 36 clubs, 2 up, 4 down. The promoción opponents are clubs of divisions the game
does not hold (as rows 2007 to 2011, P69 under L5, Q337).

## Decisions for Max

1. Second division rows 2012 to 2018: relegate by the average table (and per affiliation in 2018/19), as real life?
   Recommended: yes, in a later build slice. The counts already agree, so issue 158 can close without it. Open it as a new
   item.
2. Row 2005/06: relegate the worst average of each affiliation (mode 2)? Recommended: yes. It is a one-line change of
   `season_arg_second_avg_of` with a ctest, and it can ride with item 1.
3. Primera 2024 (row 2023/24): keep 0 down? AFA cancelled the two relegations on 17 October 2024, before the end, to grow
   to 30. Recommended: keep 0. It is the rule at the season's end, and 2 down would need 4 up for 30 clubs.
4. Primera Nacional 2027 (row arg-usa-53): fill the row from the two news reports? Recommended: fill `down` "4 direct
   (last two of each zone); the 16th of each zone plays a promoción against a third-level club, not held by the game
   (L5)", and leave `clubs` and `up` as inferences (36, 2) marked as such. Leave row arg-usa-54 unknown. The game
   already plays 36, 2 up, 4 down there, so no code change follows.
5. Issue 158: close it? Recommended: yes. Every listed item is played. The derby fixtures need one look at a 2023 or 2025
   fixture list in the next run that reaches those seasons.
