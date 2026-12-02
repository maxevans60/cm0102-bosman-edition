# The Turkish third tier by season (0.7.4 slice 17b, item S11)

Code: `src/recomp_rt/win/season_tur_b_plan.c` (the forms, ctest `season_tur_b_plan`), `season_tur_b_table.c` (the clubs of each season) and `season_tur_groups.c` (the game; its head comment gives the addresses). Read on 2 December 2026.

| Season | Form | Source |
|---|---|---|
| 2001/02, 2006/07, 2007/08 | The class's own: five groups of 10 (X09) | rows rus-tur-217, 222, 223 |
| 2002/03 to 2004/05 | Three groups (18, 17, 17, then 17 each). Winners up, last two of each down | tr.wikipedia `2002-03`, `2003-04`, `2004-05 2. Futbol Ligi B Kategorisi` |
| 2005/06 | Five groups (11, 10, 10, 10, 10). Promotion group of 10, classification groups, knockout of 16 | rsssf.org `tur06` |
| 2008/09 | Five groups (11, 11, 11, 11, 10). The same, knockout of 8 | rsssf.org `tur09` |
| 2009/10 | Four groups (11, 11, 12, 11). Promotion group of 9 (three from the group of 12), knockout of 8 in Antalya | rsssf.org `tur2010`, tr.wikipedia `2009-10 2. Lig` |
| 2010/11 to 2012/13 | Two groups. 2nd to 5th of both in one drawn knockout at one neutral ground | tr.wikipedia `2010-11 2. Lig` (Antalya), en.wikipedia `2011–12 TFF 2. Lig` (Denizli), tr.wikipedia `2012-13 2. Lig` (Konya, drawn) |
| 2013/14 to 2018/19, 2020/21, 2021/22 | 5th v 2nd, 4th v 3rd, then the winners, two legs (the winner of 4th v 3rd at home first). Neutral final | tr.wikipedia `2013-14 2. Lig` to `2018-19 2. Lig`, TFF statutes 2016/17, 2017/18, 2018/19, 2020/21, 2021/22 |
| 2019/20 | The same ties, one match each in Antalya. No relegation | tr.wikipedia `2019-20 2. Lig` |
| 2022/23 to 2024/25 | 3rd v 6th and 4th v 5th (one match at the higher place), winners over two legs (lower at home first), that winner v the 2nd over two legs (the winner at home first). Neutral final | TFF statutes of those seasons |
| 2025/26, 2026/27 | 5th v 2nd and 4th v 3rd over two legs, a neutral final of each group, both winners up | tr.wikipedia `2025-26 2. Lig`, TFF statute 2026/27 |

Away goals in the two-leg ties: yes in 2013/14 (Hatayspor v Göztepe, 3-3) and in the statutes of 2016/17 to 2020/21, no from the statute of 2021/22. The drawn knockouts and the one-match ties go to extra time and penalties (the results on the pages above). 2027/28 has no page: the form of 2026/27.

A new game takes only the clubs of the season's list (L28). Listed clubs that the season's database does not hold by name: 2003/04 Sidespor, Yeni Kırşehirspor, Osmaniyespor; 2005/06 Yeni Kırşehirspor, Ünyespor, Pazarspor, İskenderun Demir Çelik, Osmaniyespor, Alanyaspor, Giresunspor; 2008/09 Denizli Belediyespor, Altınordu, Karsspor; 2009/10 Denizli Belediyespor, Pursaklarspor, Karsspor; 2010/11 Pursaklarspor; 2018/19 Başkent Akademi. Pursaklarspor is not proved absent: the September 2009 and 2010 databases hold a Çubukspor in the Lower Division, and tr.wikipedia keeps both clubs on one page. Checked by club id and long name in the databases of the season.

The second stage's dates are the class's 18 spring dates. The knockouts take one round every 4 days from the day the groups end. The real 2006, 2009 and 2010 knockouts had 3 days between rounds.

2022/23: tr.wikipedia.org and the colours of the group tables send the last 4 of each group down (8 clubs), two of them the withdrawn Adıyaman and Diyarbekirspor, which the rule exempted. The game sends 3 of each group down, and the two clubs play: the count of 6 that went down in a match place is the same (audit J, S6).
