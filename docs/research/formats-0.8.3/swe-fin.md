# 0.8.3 research: Sweden (issue 183) and Finland (issue 179)

Research agent R4, 6 December 2026. Pages read on that day. Base `claude/release-0.8.2` (ce1eb148d).

The rules rows of these competitions were researched, checked and reconciled for 0.6.0
(`docs/research/rules-0.6.0/den-swe.*`, `nor-fin.*`), and 0.7.4 slices 16, 24, 25 and 26 built most of the
formats. The issue tables were written from the 0.7.3 check, before those slices. This pass checked each format
against a second publisher again, with the seasons of 2026 now played, and read the code to say what the game
plays now.

The proposed row changes are in `swe-fin.rows.tsv` (12 rows, full columns). They are not in
`docs/research/rules-0.6.0/`, because the build compiles that folder into the game. The build round applies them.

## Sweden

### Superettan and Division 1 relegation play-off (P39)

- Seasons: 2005/06 and 2007/08 to 2027/28 (real 2006, 2008 to 2028). The 13th and 14th of Superettan play the two
  Division 1 (Ettan) runners-up over two legs. No ties in 2007 (Allsvenskan grew to 16).
- Rows den-swe-189, 201 to 321. Agree with the issue.
- Second publisher: rsssf.org zwed2016, 2019 to 2022, 2025, 2026 ("Promotion/Relegation Playoff 2nd/3rd level").
  2026: Enköping v Örebro and Lund v Norrby, 21 and 28 November, Division 1 club at home first.
- The game: built (`season_swe_playoffs.c`, 0.7.4 slice 16). The pairs of each season are an inference (detail file
  of 0.7.4).

### Superettan promotion play-off (P40)

- Seasons: 2025/26 to 2027/28 (real 2026 to 2028). The 3rd and 4th play over two legs, the 4th at home first. The
  winner plays the Allsvenskan 14th over two legs, the Superettan club at home first.
- Rows den-swe-308, 309, 314, 315, 320, 321. Agree with the issue.
- 2026 is now played and agrees: Östersund (4th) v Varberg (3rd) 0-2 and 4-1, then Varberg v Örgryte (14th) on
  3 and 6 December (rsssf.org zwed2026, en.wikipedia "2026 Superettan"). 2027 and 2028: the rule of the
  representatives' meeting of 28 November 2025 says "from 2026" and no later change was found (inference that it
  holds).
- The game: built (`season_swe_playoffs.c`).

### Svenska Supercupen (O08)

- Seasons: 2006/07 to 2014/15 (editions 2007 to 2015). One match: Allsvenskan champions v Svenska Cupen winners,
  the league runners-up when one club won both. March before the season to 2012, November after the season from
  2013. No edition for the 2012 champions. Not held before 2007 or after 2015.
- Rows den-swe-168 to 324. Agree with en.wikipedia "Svenska Supercupen" (finals list read) and with the 0.6.0 check
  against rsssf.org zwedsupcuphist.
- The game: built (`season_new_cups.c`, `season_def_swe_super`, slice 25).

### Division 1 relegation play-off (P74)

- Seasons: 2015/16 and 2017/18 to 2027/28, except 2020/21 (real 2016, 2018 to 2020, 2022 to 2028). The 11th (the 13th
  from the groups of 16) of each group plays a Division 2 club over two legs. In 2020 the two 13ths met. In 2021 the
  federation cancelled it (svenskfotboll.se, October 2021). None in 2017 and before 2016 (en.wikipedia "2010", "2014",
  "2015", "2017 Division 1 (Swedish football)": no relegation play-off zone).
- The issue table lists 2017/18 to 2027/28 in one range. Real life had no play-off in 2021. The rows are right
  (den-swe-280).
- Second publisher: rsssf.org marks the 13th of each group "Relegation Playoff" in 2019, 2020, 2022, 2025 and 2026,
  and marks none in 2021.
- The game: built (`season_swe_playoffs.c`). The Division 2 opponents are clubs below the game's tiers, picked by
  strength (L5).

## Finland

### Veikkausliiga European play-off (P31)

- Seasons: 2018/19 and 2021/22 to 2023/24 (real 2019, 2022 to 2024). The 2020 play-off was cancelled with the split
  (en.wikipedia "2020 Veikkausliiga": "this was cancelled and the spot would be awarded based on regular season
  position"). None in 2021, 2025 or 2026: places by the table (en.wikipedia 2021, 2025, 2026 Veikkausliiga; rsssf.org
  fin2021 and fin2025 show no play-off).
- The issue table says 2018/19 to 2019/20. That is wrong. The rows and format item P31 are right.
- Form: five clubs below the direct European places. The best of them waits for the final. The other four play one
  match each at the better place, then the two winners, then the final over two legs. 2019: 3rd waits, 5th to 8th
  play (4th Ilves were cup winners). 2022: 4th to 8th. 2023: 3rd to 7th. 2024: 4th to 8th.
- New: the 2019 matches are on rsssf.org fin2019 (HJK 2-2 Lahti and Mariehamn 0-0 HIFK on 23 October, HJK 1-2
  Mariehamn, then Mariehamn 1-2 and 0-1 Honka). The 0.7.4 build played 2019 in the form of 2022 by inference. The
  matches confirm it.
- Rows nor-fin-177, 207, 217, 227 said "places 3 to 8". `swe-fin.rows.tsv` states the form and adds rsssf.org
  fin2019, 2022, 2023 and 2024.
- The game: built (`season_fin_first.c`, `season_fin_first_plan.h`, P31).

### Ykkönen (S01)

- Seasons: 2002/03 to 2027/28 (real 2003 to 2028), one table. 14 clubs to 2010, 13 in 2011, 10 from 2012 to 2019 and
  from 2024, 12 from 2020 to 2023. A split (top 6, bottom 6, 5 more matches) in 2021 to 2023 only.
- The issue table says the split was 2020 to 2022. That is wrong. In 2020 the split was planned and not played: the
  season ended after 22 matches (en.wikipedia "2020 Ykkönen"; rsssf.org fin2020). en.wikipedia "2021 Ykkönen" to "2023
  Ykkönen" show the Promotion and Relegation Rounds. The rows are right (nor-fin-188 to 218).
- The game: built (`season_fin_first.c`, slice 16). Open, not in the issue: the two zones of 2001/02 (real 2002, X06).

### Finnish Cup groups (C20)

- Seasons: 2016/17 to 2020/21 (editions 2016-17, 2017-18, 2019, 2020, 2021). 2016-17 and 2017-18: 30 clubs in 5
  groups of 6, January to March (en.wikipedia "2016-17 Finnish Cup", "2017-18 Finnish Cup"). 2019 and 2020:
  Veikkausliiga, Ykkönen and Kakkonen groups. 2021: 3 Veikkausliiga and 3 Ykkönen groups in February. 2022: knockout
  again, "for the first time since 2016" (en.wikipedia "2022 Finnish Cup").
- Second publisher: rsssf.org fin2019 (Veikkausliiga groups, top 4 of both qualify). Rows nor-fin-159 to 199 agree.
- The game: built for 2016-17 and 2019 to 2021. Open: the 2017-18 edition (row 2017/18). Its knockout rounds bring in
  new clubs beside the byes, and the cup engine has no bye in a round with new clubs (X20-s24).

### Liigacup (O11)

- Seasons held: 2003/04 to 2015/16 and 2021/22 to 2027/28 (editions 2004 to 2016 and 2022 on). Not held 2001 to 2003
  and 2017 to 2021 (en.wikipedia "Finnish League Cup", finals list; fi.wikipedia "Liigacup"; veikkausliiga.com,
  27 November 2021, "edellisen kerran pelattiin vuonna 2016").
- The issue range 2003/04 to 2027/28 includes the five seasons with no edition. The rows are right (nor-fin-160 to 200
  "not held").
- 2026: 12 Veikkausliiga clubs in 2 groups of 6, top 2 to the semi-finals (veikkausliiga.com, 16 December 2025). 2027
  and 2028: no draw published yet. The rows carry the 2026 form (inference).
- The game: built (`season_new_cups.c`, slice 26). The groups follow the real geographic groups of 2022 to 2024
  (`real_groups`, `season_cup_forms_game.c`).

## Decisions for Max

1. Issue tables. The tables of issues 179 and 183 are wrong in four places: P31 seasons, the Ykkönen split years,
   P74 in 2021 and the Liigacup gap of 2017 to 2021. Recommended: the release slice corrects the tables when it
   closes the issues. The rules rows are already right.
2. Scope of the 0.8.3 build for these issues. Recommended: build only the Finnish Cup 2017-18 (the bye with new
   clubs), apply `swe-fin.rows.tsv`, and prove each item with one season run. Leave the 2002 Ykkönen zones (X06)
   and the 2005 Swedish Division 2 groups (X21) out, because the issues do not list them.
3. Rows nor-fin-177, 207, 217, 227. Recommended: the build agent first checks that no reader parses the
   Veikkausliiga playoffs text (the P31 seasons are fixed in `season_fin_europe_season`). If none does, apply the new
   text. If one does, apply only the sources and the note.

## Not checked

- Superettan and Liigacup rows of 2027 and 2028: future seasons, no source.
- The P39 pairs of each season stay an inference of 0.7.4.
