# The fields of the engine's cups (0.7.4, L33)

The cups: Belgian, Danish, Greek, Dutch and Russian cups, Turkish Cup, Emperor's Cup and J.League Cup, each season with an engine row in `tools/seasons/cup_formats/`. The Coppa Italia and the Coppa Italia Serie C have no field here. The code: `season_cup_engine_field` in `season_cup_engine.c` (Cup classes, League classes and rows with groups). The tables: `tools/seasons/cup_fields.tsv`, `cup_field_names.tsv`, `cup_field_clubs.tsv` (`make_cup_fields.py`).

## The rule

1. Every club of the divisions that really enter (`full`), by the division that the club has in the game.
2. The clubs that the page of the edition names, when the game holds a club of the same nation with that long name. A season after the last page takes the names of the last page.
3. The missing places: the other clubs of the nation, the divisions of `near` first (parallel divisions are one level), then the division of the highest level.

The two clubs with no top-up (0x90db40, 0x90db54) do not enter. A second team enters only when the page of the edition names it: the Russian Cup names second teams in 2002/03 to 2013/14 (Zenit-2, Rubin-2, Rotor-2, Baltika-2 and others). Elsewhere a name with a second team's number in it (Rubin-2 Kazan, Rotor 2 Volgograd, a short name such as Lokomotiv-2) does not enter. The first team Willem II enters. With more clubs of steps 1 and 2 than places, the weakest of step 2 and then of step 1 stay out. When the first round is made smaller, the list is cut by the same steps. Another name of a real club that is in comes after every other fill. The list is in the order of the divisions, then of strength, so the strongest enter last. The page's round of entry of a lower club is not used.

The Emperor's Cup of 2020 keeps its entrant rule (`who`). Its 48 amateur places go to the named clubs first.

## How the names were read

The season pages in `cup_field_names.tsv` (column `pages`) were read on 2 December 2026. A program took the two sides of each match, the groups and the brackets of each page, and compared them with the clubs of the nation in each season database: the same name without accents, legal forms (FC, SK and so on) and word order. Where no name was the same, it took a name that differs by at most two letters. It took no name that fits two clubs of a database. The names that one club of a page has in the databases are one real club. One of them has the place of the club. Another record of the same club enters only as the last fill, when the nation has too few clubs. Some clubs of the databases have another name (a sponsor, a new name) and were not found, so some real clubs have no place by name. A wrong match is possible, so a count can also be too high by a few.

The matches were read again on 2 December 2026 (audit N). A club name with no city, a short name of a database and the legal forms gave one number to different clubs, for example Zvezda of Serpukhov, Perm, Ryazan, Irkutsk and St. Petersburg, Volga of three cities, KV and KRC Mechelen, Manisa FK and Manisaspor, Ajax and its amateurs. Each entrant of a page is now read by its own link and its shown text, so two clubs that share a shown name stay two. A link to the city of a club in brackets is not read as a club. Clubs with one name in a page and two pages of their own were read there. Two examples are Pskov-747 (founded 2006, not Pskov-2000) and RFC Wetteren (matricule 95 of RRC Wetteren, not Standaard Wetteren). KFC Poperinge and KBS Poperinge, Zonguldakspor and Zonguldak Kömürspor, and Mardinspor and Mardin 1969 are two clubs each. So are the old and the new clubs of Mons (2015), Roeselare, Lierse (2018), Lokeren (2025) and Beveren (SK Beveren is Waasland-Beveren of the same record, not KSK Beveren), KV and KFC Turnhout, and 1461 Trabzon and 1461 Trabzon FK (before that Hekimoğlu Trabzon and Düzyurtspor). "KSC Lokeren" and "K Lierse SK" are long names of both the old and the new club in the databases, so a start of an old database can enter the old club in 2025/26. `cup_field_same.tsv` holds each set of names that stayed one club. `make_cup_fields.py` fails when a pair of one number stands apart in another edition, and when a pair is in no row of that file.

Not settled, left as one club: the old and the new club of one town where no page names both. These are Adıyaman 1954 and Adıyaman FK, Uşakspor and Uşak Spor, Kütahyaspor, Veria, Ryazan, Beerschot and İskenderunspor. The databases hold two records for Eendracht Wervik, Tamines, VVSB, Eindhoven, Haarlem, Agia Paraskevi, Tochigi SC and Ehime FC: one of them is named, the other is the last fill. Split by season and not by a page: Antalya Kepezspor and Kepez Belediyespor, Aydınspor and Aydınspor 1923, Akçaabat Sebatspor and Sebat Gençlik, Tokatspor and Tokat Belediye, Yalovaspor and Yalova FK, Kırşehirspor and Kırşehir Belediye, Körfez Belediyespor and Körfez SK, Çankırıspor and 1074 Çankırı.

The generator cannot read the pages (they are not in the repo). A false pair of two clubs that no page names together is found by the reading of `cup_field_same.tsv` only.

- The Danish page of 2010/11 and the Belgian pages of 2012/13 to 2015/16 name some clubs only by text. Some Russian pages of 2003/04 to 2011/12 give the early rounds by name in one column.
- The Dutch page of 2016/17 names no preliminary rounds: 41 of its 103 places are filled.
- The Russian page of 2026/27 holds the first rounds only: the names of 2025/26 join its names. The Danish Cup of 2026/27 and the Japanese cups of the 2026 and 2027 editions (the seasons 2025/26 and 2026/27) have no page: the names of the edition before stay.
- The divisions of `full`: the source column of `cup_fields.tsv`. The Russian second division enters in real life but its zones hold 108 clubs in the databases for about 50 to 80 real ones, so it is in `near` and its real clubs are named.
- The second tier of Turkey before 2009/10: no page read says that all its clubs enter. Its named clubs enter, then it fills. From 2017/18 its third tier enters whole: the game holds 50 clubs there for 36 to 39 real ones.

## Not covered

- Seasons that play the class's own form: Danish Cup to 2005/06, Belgian Cup to 2011/12, the Turkish Cup of 2012/13 to 2016/17 (the 0.6.0 group code) and every cup in 2001/02.
- In a game the club moves and the results of the seasons change the divisions, so the counts of a played season differ from the table. No game has run.

## The count of each edition

Computed from the season database of the edition (the latest one at or before it), before the club moves. Real clubs: the row's clubs. Found by name: the clubs of the page that the database holds. Whole divisions, by name and filled: the places of steps 1, 2 and 3. Clubs in the game below the real clubs: every club of the nation that can enter is in the field.

| Cup | Season | Database | Real clubs | Found by name | Of the whole divisions | By name | Filled | Clubs in the game |
|---|---|---|---|---|---|---|---|---|
| `bel_fa_cup` | 2012/13 | September 2012 | 292 | 127 | 68 | 66 | 75 | 209 |
| `bel_fa_cup` | 2013/14 | Autumn 2013 | 286 | 132 | 68 | 68 | 75 | 211 |
| `bel_fa_cup` | 2014/15 | October 2014 | 293 | 114 | 68 | 52 | 29 | 149 |
| `bel_fa_cup` | 2015/16 | October 2015 | 294 | 122 | 68 | 59 | 41 | 168 |
| `bel_fa_cup` | 2016/17 | October 2016 | 312 | 123 | 68 | 60 | 42 | 170 |
| `bel_fa_cup` | 2017/18 | October 2017 | 312 | 132 | 68 | 66 | 43 | 177 |
| `bel_fa_cup` | 2018/19 | October 2018 | 312 | 115 | 68 | 52 | 53 | 173 |
| `bel_fa_cup` | 2019/20 | October 2019 | 311 | 120 | 68 | 59 | 48 | 175 |
| `bel_fa_cup` | 2020/21 | November 2020 | 312 | 124 | 67 | 65 | 42 | 174 |
| `bel_fa_cup` | 2021/22 | October 2021 | 312 | 139 | 68 | 74 | 13 | 155 |
| `bel_fa_cup` | 2022/23 | October 2022 | 314 | 136 | 56 | 83 | 24 | 163 |
| `bel_fa_cup` | 2023/24 | October 2023 | 358 | 142 | 59 | 88 | 19 | 166 |
| `bel_fa_cup` | 2024/25 | October 2024 | 296 | 136 | 59 | 83 | 22 | 164 |
| `bel_fa_cup` | 2025/26 | December 2025 | 301 | 147 | 58 | 91 | 23 | 172 |
| `bel_fa_cup` | 2026/27 | October 2026 | 277 | 144 | 58 | 88 | 28 | 174 |
| `den_cup` | 2006/07 | September 2005 | 102 | 55 | 44 | 22 | 36 | 102 |
| `den_cup` | 2007/08 | November 2007 | 104 | 62 | 44 | 20 | 40 | 104 |
| `den_cup` | 2008/09 | September 2008 | 108 | 62 | 44 | 24 | 40 | 108 |
| `den_cup` | 2009/10 | September 2009 | 107 | 69 | 44 | 30 | 33 | 107 |
| `den_cup` | 2010/11 | September 2010 | 108 | 69 | 44 | 27 | 37 | 108 |
| `den_cup` | 2011/12 | September 2011 | 106 | 68 | 44 | 26 | 36 | 106 |
| `den_cup` | 2012/13 | September 2012 | 108 | 74 | 44 | 34 | 30 | 108 |
| `den_cup` | 2013/14 | Autumn 2013 | 107 | 73 | 44 | 31 | 32 | 107 |
| `den_cup` | 2014/15 | October 2014 | 108 | 76 | 44 | 33 | 19 | 96 |
| `den_cup` | 2015/16 | October 2015 | 108 | 70 | 44 | 27 | 26 | 97 |
| `den_cup` | 2016/17 | October 2016 | 108 | 68 | 44 | 25 | 29 | 98 |
| `den_cup` | 2017/18 | October 2017 | 102 | 67 | 44 | 25 | 33 | 102 |
| `den_cup` | 2018/19 | October 2018 | 102 | 70 | 44 | 27 | 30 | 101 |
| `den_cup` | 2019/20 | October 2019 | 102 | 67 | 43 | 25 | 34 | 102 |
| `den_cup` | 2020/21 | November 2020 | 104 | 67 | 44 | 24 | 22 | 90 |
| `den_cup` | 2021/22 | October 2021 | 104 | 66 | 44 | 23 | 23 | 90 |
| `den_cup` | 2022/23 | October 2022 | 104 | 66 | 44 | 26 | 20 | 90 |
| `den_cup` | 2023/24 | October 2023 | 104 | 68 | 44 | 27 | 29 | 100 |
| `den_cup` | 2024/25 | October 2024 | 104 | 66 | 44 | 24 | 32 | 100 |
| `den_cup` | 2025/26 | December 2025 | 104 | 60 | 44 | 19 | 37 | 100 |
| `den_cup` | 2026/27 | October 2026 | 104 | 62 | 44 | 21 | 35 | 100 |
| `gre_cup` | 2002/03 | Original 3.9.68 | 52 | 45 | 32 | 15 | 5 | 52 |
| `gre_cup` | 2003/04 | October 2003 | 52 | 42 | 32 | 14 | 6 | 52 |
| `gre_cup` | 2004/05 | October 2003 | 66 | 46 | 32 | 21 | 13 | 66 |
| `gre_cup` | 2005/06 | September 2005 | 65 | 46 | 32 | 22 | 11 | 65 |
| `gre_cup` | 2006/07 | September 2005 | 67 | 44 | 32 | 20 | 15 | 67 |
| `gre_cup` | 2007/08 | November 2007 | 69 | 60 | 30 | 33 | 6 | 69 |
| `gre_cup` | 2008/09 | September 2008 | 70 | 63 | 30 | 37 | 3 | 70 |
| `gre_cup` | 2009/10 | September 2009 | 70 | 66 | 30 | 39 | 1 | 70 |
| `gre_cup` | 2010/11 | September 2010 | 67 | 57 | 30 | 30 | 7 | 67 |
| `gre_cup` | 2011/12 | September 2011 | 57 | 43 | 30 | 14 | 13 | 57 |
| `gre_cup` | 2012/13 | September 2012 | 62 | 53 | 30 | 26 | 6 | 62 |
| `gre_cup` | 2013/14 | Autumn 2013 | 46 | 45 | 30 | 16 | 0 | 46 |
| `gre_cup` | 2014/15 | October 2014 | 46 | 45 | 30 | 16 | 0 | 46 |
| `gre_cup` | 2015/16 | October 2015 | 34 | 33 | 30 | 4 | 0 | 34 |
| `gre_cup` | 2016/17 | October 2016 | 34 | 31 | 30 | 4 | 0 | 34 |
| `gre_cup` | 2017/18 | October 2017 | 33 | 30 | 30 | 3 | 0 | 33 |
| `gre_cup` | 2018/19 | October 2018 | 73 | 55 | 30 | 28 | 15 | 73 |
| `gre_cup` | 2019/20 | October 2019 | 84 | 71 | 30 | 44 | 10 | 84 |
| `gre_cup` | 2020/21 | November 2020 | 14 | 13 | 14 | 0 | 0 | 14 |
| `gre_cup` | 2021/22 | October 2021 | 119 | 78 | 30 | 51 | 38 | 119 |
| `gre_cup` | 2022/23 | October 2022 | 85 | 50 | 30 | 23 | 32 | 85 |
| `gre_cup` | 2023/24 | October 2023 | 79 | 49 | 30 | 24 | 25 | 79 |
| `gre_cup` | 2024/25 | October 2024 | 80 | 52 | 30 | 27 | 23 | 80 |
| `gre_cup` | 2025/26 | December 2025 | 31 | 26 | 30 | 1 | 0 | 31 |
| `gre_cup` | 2026/27 | October 2026 | 28 | 25 | 27 | 1 | 0 | 28 |
| `hol_cup` | 2003/04 | October 2003 | 88 | 69 | 36 | 38 | 14 | 88 |
| `hol_cup` | 2004/05 | October 2003 | 85 | 63 | 36 | 33 | 16 | 85 |
| `hol_cup` | 2005/06 | September 2005 | 87 | 57 | 36 | 28 | 23 | 87 |
| `hol_cup` | 2006/07 | September 2005 | 88 | 65 | 36 | 34 | 18 | 88 |
| `hol_cup` | 2007/08 | November 2007 | 87 | 73 | 36 | 39 | 12 | 87 |
| `hol_cup` | 2008/09 | September 2008 | 88 | 73 | 36 | 40 | 12 | 88 |
| `hol_cup` | 2009/10 | September 2009 | 88 | 74 | 36 | 41 | 11 | 88 |
| `hol_cup` | 2010/11 | September 2010 | 93 | 82 | 36 | 49 | 8 | 93 |
| `hol_cup` | 2011/12 | September 2011 | 92 | 73 | 36 | 42 | 14 | 92 |
| `hol_cup` | 2012/13 | September 2012 | 92 | 73 | 36 | 42 | 14 | 92 |
| `hol_cup` | 2013/14 | Autumn 2013 | 82 | 66 | 35 | 34 | 13 | 82 |
| `hol_cup` | 2014/15 | October 2014 | 85 | 62 | 35 | 30 | 20 | 85 |
| `hol_cup` | 2015/16 | October 2015 | 85 | 72 | 35 | 39 | 11 | 85 |
| `hol_cup` | 2016/17 | October 2016 | 103 | 61 | 35 | 28 | 40 | 103 |
| `hol_cup` | 2017/18 | October 2017 | 105 | 89 | 34 | 58 | 13 | 105 |
| `hol_cup` | 2018/19 | October 2018 | 107 | 85 | 34 | 53 | 20 | 107 |
| `hol_cup` | 2019/20 | October 2019 | 106 | 85 | 34 | 54 | 18 | 106 |
| `hol_cup` | 2020/21 | November 2020 | 110 | 90 | 34 | 58 | 18 | 110 |
| `hol_cup` | 2021/22 | October 2021 | 90 | 84 | 34 | 52 | 4 | 90 |
| `hol_cup` | 2022/23 | October 2022 | 86 | 82 | 34 | 50 | 2 | 86 |
| `hol_cup` | 2023/24 | October 2023 | 110 | 88 | 34 | 56 | 20 | 110 |
| `hol_cup` | 2024/25 | October 2024 | 110 | 92 | 34 | 60 | 16 | 110 |
| `hol_cup` | 2025/26 | December 2025 | 110 | 94 | 34 | 62 | 14 | 110 |
| `hol_cup` | 2026/27 | October 2026 | 110 | 90 | 34 | 57 | 19 | 110 |
| `jap_emp_cup` | 2003/04 | October 2003 | 80 | 41 | 28 | 16 | 36 | 80 |
| `jap_emp_cup` | 2004/05 | October 2003 | 80 | 42 | 28 | 17 | 35 | 80 |
| `jap_emp_cup` | 2005/06 | September 2005 | 80 | 42 | 28 | 17 | 35 | 80 |
| `jap_emp_cup` | 2006/07 | September 2005 | 80 | 36 | 28 | 13 | 39 | 80 |
| `jap_emp_cup` | 2007/08 | November 2007 | 82 | 38 | 28 | 13 | 41 | 82 |
| `jap_emp_cup` | 2008/09 | September 2008 | 88 | 47 | 28 | 21 | 39 | 88 |
| `jap_emp_cup` | 2009/10 | September 2009 | 88 | 44 | 28 | 18 | 42 | 88 |
| `jap_emp_cup` | 2010/11 | September 2010 | 88 | 48 | 28 | 21 | 39 | 88 |
| `jap_emp_cup` | 2011/12 | September 2011 | 88 | 46 | 28 | 18 | 42 | 88 |
| `jap_emp_cup` | 2012/13 | September 2012 | 88 | 54 | 28 | 27 | 33 | 88 |
| `jap_emp_cup` | 2013/14 | Autumn 2013 | 88 | 60 | 28 | 33 | 27 | 88 |
| `jap_emp_cup` | 2014/15 | October 2014 | 88 | 61 | 28 | 35 | 25 | 88 |
| `jap_emp_cup` | 2015/16 | October 2015 | 88 | 54 | 28 | 28 | 32 | 88 |
| `jap_emp_cup` | 2016/17 | October 2016 | 88 | 54 | 28 | 28 | 32 | 88 |
| `jap_emp_cup` | 2017/18 | October 2017 | 88 | 63 | 28 | 36 | 24 | 88 |
| `jap_emp_cup` | 2018/19 | October 2018 | 88 | 65 | 28 | 37 | 23 | 88 |
| `jap_emp_cup` | 2019/20 | October 2019 | 52 | 21 | 4 (rule) | 19 | 29 | 52 |
| `jap_emp_cup` | 2020/21 | November 2020 | 90 | 69 | 28 | 41 | 21 | 90 |
| `jap_emp_cup` | 2021/22 | October 2021 | 88 | 79 | 28 | 51 | 9 | 88 |
| `jap_emp_cup` | 2022/23 | October 2022 | 88 | 76 | 28 | 48 | 12 | 88 |
| `jap_emp_cup` | 2023/24 | October 2023 | 88 | 74 | 28 | 47 | 13 | 88 |
| `jap_emp_cup` | 2024/25 | October 2024 | 88 | 72 | 28 | 45 | 15 | 88 |
| `jap_emp_cup` | 2025/26 | December 2025 | 88 | 73 | 28 | 45 | 15 | 88 |
| `jap_emp_cup` | 2026/27 | October 2026 | 88 | 77 | 28 | 49 | 11 | 88 |
| `jap_j_cup` | 2002/03 | Original 3.9.68 | 16 | 16 | 16 | 0 | 0 | 16 |
| `jap_j_cup` | 2003/04 | October 2003 | 16 | 16 | 16 | 0 | 0 | 16 |
| `jap_j_cup` | 2004/05 | October 2003 | 18 | 17 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2005/06 | September 2005 | 18 | 16 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2006/07 | September 2005 | 18 | 16 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2007/08 | November 2007 | 18 | 15 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2008/09 | September 2008 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2009/10 | September 2009 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2010/11 | September 2010 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2011/12 | September 2011 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2012/13 | September 2012 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2013/14 | Autumn 2013 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2014/15 | October 2014 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2015/16 | October 2015 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2016/17 | October 2016 | 18 | 18 | 16 | 2 | 0 | 18 |
| `jap_j_cup` | 2017/18 | October 2017 | 20 | 19 | 16 | 4 | 0 | 20 |
| `jap_j_cup` | 2018/19 | October 2018 | 20 | 20 | 16 | 4 | 0 | 20 |
| `jap_j_cup` | 2019/20 | October 2019 | 19 | 19 | 16 | 3 | 0 | 19 |
| `jap_j_cup` | 2020/21 | November 2020 | 20 | 20 | 16 | 4 | 0 | 20 |
| `jap_j_cup` | 2021/22 | October 2021 | 20 | 20 | 16 | 4 | 0 | 20 |
| `jap_j_cup` | 2022/23 | October 2022 | 20 | 20 | 16 | 4 | 0 | 20 |
| `jap_j_cup` | 2023/24 | October 2023 | 60 | 57 | 28 | 29 | 3 | 60 |
| `jap_j_cup` | 2024/25 | October 2024 | 60 | 58 | 28 | 31 | 1 | 60 |
| `jap_j_cup` | 2025/26 | December 2025 | 60 | 59 | 28 | 31 | 1 | 60 |
| `jap_j_cup` | 2026/27 | October 2026 | 60 | 59 | 28 | 31 | 1 | 60 |
| `rus_cup` | 2002/03 | Original 3.9.68 | 144 | 139 | 34 | 106 | 4 | 144 |
| `rus_cup` | 2003/04 | October 2003 | 132 | 103 | 34 | 83 | 15 | 132 |
| `rus_cup` | 2004/05 | October 2003 | 119 | 97 | 34 | 67 | 18 | 119 |
| `rus_cup` | 2005/06 | September 2005 | 115 | 84 | 34 | 65 | 16 | 115 |
| `rus_cup` | 2006/07 | September 2005 | 119 | 86 | 34 | 59 | 26 | 119 |
| `rus_cup` | 2007/08 | November 2007 | 114 | 80 | 34 | 47 | 33 | 114 |
| `rus_cup` | 2008/09 | September 2008 | 123 | 82 | 34 | 49 | 40 | 123 |
| `rus_cup` | 2009/10 | September 2009 | 120 | 82 | 34 | 49 | 37 | 120 |
| `rus_cup` | 2010/11 | September 2010 | 116 | 77 | 33 | 45 | 38 | 116 |
| `rus_cup` | 2011/12 | September 2011 | 114 | 74 | 34 | 41 | 39 | 114 |
| `rus_cup` | 2012/13 | September 2012 | 108 | 96 | 34 | 63 | 11 | 108 |
| `rus_cup` | 2013/14 | Autumn 2013 | 110 | 96 | 34 | 63 | 13 | 110 |
| `rus_cup` | 2014/15 | October 2014 | 105 | 91 | 34 | 58 | 13 | 105 |
| `rus_cup` | 2015/16 | October 2015 | 105 | 87 | 34 | 54 | 17 | 105 |
| `rus_cup` | 2016/17 | October 2016 | 96 | 90 | 34 | 56 | 6 | 96 |
| `rus_cup` | 2017/18 | October 2017 | 96 | 90 | 34 | 58 | 4 | 96 |
| `rus_cup` | 2018/19 | October 2018 | 92 | 85 | 33 | 53 | 6 | 92 |
| `rus_cup` | 2019/20 | October 2019 | 96 | 91 | 34 | 58 | 4 | 96 |
| `rus_cup` | 2020/21 | November 2020 | 90 | 88 | 34 | 54 | 2 | 90 |
| `rus_cup` | 2021/22 | October 2021 | 99 | 95 | 34 | 61 | 4 | 99 |
| `rus_cup` | 2022/23 | October 2022 | 107 | 94 | 33 | 62 | 12 | 107 |
| `rus_cup` | 2023/24 | October 2023 | 107 | 94 | 34 | 60 | 13 | 107 |
| `rus_cup` | 2024/25 | October 2024 | 107 | 92 | 34 | 58 | 15 | 107 |
| `rus_cup` | 2025/26 | December 2025 | 107 | 87 | 34 | 53 | 20 | 107 |
| `rus_cup` | 2026/27 | October 2026 | 107 | 88 | 34 | 54 | 19 | 107 |
| `tur_cup` | 2002/03 | Original 3.9.68 | 48 | 46 | 18 | 28 | 2 | 48 |
| `tur_cup` | 2003/04 | October 2003 | 47 | 44 | 18 | 26 | 3 | 47 |
| `tur_cup` | 2004/05 | October 2003 | 48 | 47 | 18 | 29 | 1 | 48 |
| `tur_cup` | 2005/06 | September 2005 | 54 | 46 | 18 | 28 | 8 | 54 |
| `tur_cup` | 2006/07 | September 2005 | 54 | 49 | 18 | 31 | 5 | 54 |
| `tur_cup` | 2007/08 | November 2007 | 54 | 47 | 18 | 30 | 6 | 54 |
| `tur_cup` | 2008/09 | September 2008 | 54 | 50 | 18 | 33 | 3 | 54 |
| `tur_cup` | 2009/10 | September 2009 | 72 | 64 | 38 | 30 | 4 | 72 |
| `tur_cup` | 2010/11 | September 2010 | 72 | 62 | 38 | 28 | 6 | 72 |
| `tur_cup` | 2011/12 | September 2011 | 57 | 57 | 38 | 19 | 0 | 57 |
| `tur_cup` | 2017/18 | October 2017 | 159 | 135 | 88 | 52 | 19 | 159 |
| `tur_cup` | 2018/19 | October 2018 | 166 | 133 | 88 | 50 | 28 | 166 |
| `tur_cup` | 2019/20 | October 2019 | 160 | 142 | 88 | 59 | 13 | 160 |
| `tur_cup` | 2020/21 | November 2020 | 145 | 143 | 88 | 56 | 1 | 145 |
| `tur_cup` | 2021/22 | October 2021 | 133 | 128 | 88 | 42 | 3 | 133 |
| `tur_cup` | 2022/23 | October 2022 | 148 | 125 | 88 | 41 | 19 | 148 |
| `tur_cup` | 2023/24 | October 2023 | 164 | 131 | 88 | 48 | 28 | 164 |
| `tur_cup` | 2024/25 | October 2024 | 155 | 136 | 88 | 53 | 14 | 155 |
| `tur_cup` | 2025/26 | December 2025 | 155 | 133 | 88 | 50 | 17 | 155 |
| `tur_cup` | 2026/27 | October 2026 | 146 | 118 | 88 | 44 | 14 | 146 |
