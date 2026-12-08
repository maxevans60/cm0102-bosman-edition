# The rows of the Brazilian state championships (0.7.4 slice 21c, item S17)

São Paulo (`sp`), Rio de Janeiro (`rj`), Minas Gerais (`mg`), Rio Grande do Sul (`rs`), Paraná (`pr`), Bahia (`ba`), Pernambuco (`pe`) and Ceará (`ce`): 26 real seasons each (2002 to 2027), 208 rows. The other 16 states, and 2028, play the form of 0.7.3. Each state has two files in `docs/research/bra-states/`:

- `<uf>-rows.tsv`: one line a season, the 26 lines in order. All start open.
- `<uf>-stages.tsv`: the stages of each row that is not open, in the order in which they are played.

Tab separated, UTF-8, `-` for an empty field, no quotes. Check: `python3 tools/seasons/check_bra_states.py <uf>` (exit 0, no fault). Only the two files of your states change. `make_bra_formats.py` reads them and makes the table of the game.

## The row file

| Column | Value |
|---|---|
| `row` | the id of the rules table (`bra-703`). It is filled in |
| `year` | the real season. It is filled in |
| `clubs` | the clubs of the real championship, 4 to 24. If it differs from the rules table, correct it and write `clubs: <why>` in the note |
| `status` | `done`: every field is read from a page. `level`: all read, but a part that the note names after `not proved:`, or the level rule of one or more ties is not (those ties have level `usual`). `part`: a side stage that decides nothing in the championship (a consolation cup) is left out, and the note says `left out: <stage>`. The game plays it, and it is never counted as done. The generator lists these rows in `not-exact-rows.txt`, with the `level` rows. `open`: any other row |
| `reason` | open rows: why (`no page opens`, `page has no places of the semi-finals`, `the form does not fit: ...`) |
| `champion` | a reference (below), or two with a comma: the second is the champion when the first one's stage was not played |
| `down` | the clubs relegated, references with commas, or `-`. If the count differs from the rules table, write `down: <why>` in the note |
| `matches` | the number of matches that the page lists for the championship (the file of the page, counted). If the page leaves out or adds matches, write `matches: <why>` in the note |
| `src` | the URLs of the pages that you opened, separated by ` ; ` |
| `note` | anything that a reader needs. A `level` row: `level rule not proved: <stages>` |

## The stage file

| Column | Table stage | Ties stage |
|---|---|---|
| `year` | the year of the row | the same |
| `stage` | an id: a capital letter, up to 3 more letters or digits (`A`, `S`, `F`, `T1`) | the same |
| `kind` | `table` | `ties` |
| `from` | `all`, or references with commas. Groups: the first group's clubs, then the second's | the clubs, the two of a tie side by side (`A.1,A.4,A.2,A.3`). The order of the ties gives their numbers |
| `groups` | the sizes: `12`, `6+6`, `4+4+4+4` | `-` |
| `in` | meetings of two clubs of one group, 0 to 4 | `-` |
| `out` | meetings of two clubs of different groups, 0 to 4 | `-` |
| `carry` | points that go in from earlier stages: `-`, `all`, or stage ids with `+` | `-` |
| `bonus` | bonus points: `A.1:2,B.1:1`, or `-` | `-` |
| `legs` | `-` | `1` or `2` |
| `pair` | `-` | `listed`: the ties as they stand in `from`. `best`: the clubs of `from` are put in order by `rank`, then best v last, second v last but one |
| `home` | `-` | one leg: `better` (the better ranked club), `first` (the first named), `lot`, `neutral`. Two legs, the side at home in the SECOND leg: `better`, `second` (the second named), `first`, `lot` |
| `level` | `-` | `better` (the better ranked club goes through), `pens`, `et-pens`, `et-better` (extra time first), `away-pens`, `away-better` (away goals first), `usual` (no source: the game's usual rule) |
| `rank` | `-` | what "better ranked" counts: `*` (all matches so far, knockouts too), a stage (`A`), stages with `+` (`A+B`), or `A^`: the place in the group of A first, then its points |
| `when` | `-`, or a condition: `A.1!=B.1` (played only when the two are different clubs), `A.1==B.1` | the same |
| `ev` | the words or figures of the page that prove the stage, at most 15 words | the same |

A first stage is always a table, in most rows of `all`. When clubs enter later, the first stage names its clubs as `@.5-12`, the later stage names the others as `@.1-4`, and each club of the field enters once. The note says by what rule the exempt clubs are exempt (`@.1` is the first of them). A stage with groups has one table order a group. Clubs that are not in a later stage keep their place.

The game plays the stages in the order of the file, except that stages which can share no club and need nothing of each other start together (F122, `season_bra_form_wave` in `season_bra_form.h`): in the Carioca from 2021 the Taça Rio (`T` of `A.5-8`) starts with the semi-finals (`S` of `A.1-4`), and the two finals start together. A stage needs every stage that its `from`, `when`, `carry`, `bonus` and `rank` read, and `*` reads every stage before it. Write the stages in the order in which they were played, and for a stage that ran alongside another one, use references that keep the clubs of the two apart (`A.1-4` and `A.5-8`).

## Named groups (0.8.3, issue 191)

When the page names the clubs of each group of the first stage and gives no rule for them, write the stage as usual
(a table of `all` with `groups` such as `5+5`) and add the groups to `<uf>-groups.tsv`:

| Column | Value |
|---|---|
| `year` | the year of the row |
| `stage` | the first stage's id |
| `group` | `a` for the first group, `b`, ... |
| `clubs` | the club names as the page gives them, separated by ` ; ` |

The row's note says `groups named by the page`. The game puts each club of its field whose name meets a name of the
list in that group, and deals the other clubs of the field over the free places as it does for any group stage. A
name meets a game name when its words (ASCII, lower case, without words such as EC, FC, Esporte, Clube, de and a state
code in brackets) stand in the same order in the game's name. Only the first stage can have named groups.

## References

| Reference | Meaning |
|---|---|
| `A.3` | 3rd of the table stage A. With groups: 3rd of all its clubs, all groups together |
| `A.b2` | 2nd of group b of A |
| `A.r2.1` | the best of the clubs placed 2nd in their groups of A, `A.r2.2` the second best |
| `A.last1` | the last of A, `A.last2` the last but one |
| `S.w1`, `S.l1` | winner and loser of tie 1 of the ties stage S |
| `A+B.3`, `A+B.last2` | 3rd and last but one by the matches of A and B together, of the clubs of A or B (table stages) |
| `*.2` | 2nd by all matches of the season so far |
| `*.last1` | the last by all matches of the season so far |
| `*.next` | the best by all matches so far that the list does not hold yet |
| `@.3` | the 3rd club of the field in entry order, the exempt clubs first |
| `A.1-4` | A.1, A.2, A.3, A.4 (also `A.a1-2`, `S.w1-4`) |

## Rules for a row

- Open the page yourself and read it. The stages that the script reads in the match lists (`forms.py`) are a help, and no source.
- Places, pairings and home sides can come from the results on the page: work out the table and see which place each club of a tie had. One season's results prove that season only.
- The level rule needs a sentence of a page, or a level tie of that season whose winner shows it. The rule of the season next to it counts only when a source says that it did not change. Otherwise `usual`, and the row is `level`.
- Relegation needs the page, or the field of the next season.
- A row that needs a block outside this format (three legs, a group with unequal numbers of matches, a club that plays in two groups) stays open with the reason. Do not bend the format.
- A play-off for a place in another competition (a cup, Série D) is a stage only when it decides nothing else and the format holds it. Otherwise leave it out and say so in the note.
- A season that was cut short (2020, 2021) is the form that was decided before it. Say so in the note.
- Rows of 2027 with no source stay open.

The fallback of an open row is the form of 0.7.3: the club count of the row, the meetings of the class and the later stages of the class.

## Example

Row of Campeonato Mineiro with one table, semi-finals and a final (values for the layout only):

```
bra-607	2014	12	level	-	F.w1	A.11-12	72	http://...	level rule not proved: F
2014	A	table	all	12	1	0	-	-	-	-	-	-	-	-	66 matches, 12 clubs
2014	S	ties	A.1,A.4,A.2,A.3	-	-	-	-	-	2	listed	better	better	A	-	1st and 2nd at home in the second leg
2014	F	ties	S.w1,S.w2	-	-	-	-	-	2	best	better	usual	A	-	two matches
```

Two turns and a final that is not played when one club won both: `T1` table all, `T2` table all, `F` ties `T1.1,T2.1` with `when` `T1.1!=T2.1`, champion `F.w1,T1.1`.
