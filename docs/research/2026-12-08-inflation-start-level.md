# Inflation: the start level of a later season (issue 240)

Base: `docs/research/2026-12-02-inflation-0.8.0.md`. Code: `tools/recomp/inflation.py` (the first balance), test `tests/seasons/test_inflation.c` and `tests/seasons/inflation_sites_check.py`.

## The money of each season database

One new game for each start year, with inflation off and changing rules on, with the season database of the year (3.9.68 for 2001, our own database for 2002, 2004 and 2006). The state dump (`RECOMP_STATE_DUMP`) at the first human turn now holds the database wage (+0x4e), the value (+0x52), the wage of the main contract (+0xc), the database cash of the club (+0x65) and the balance (finance record +0). The clubs are those of the top division of England, Italy, Spain, Germany and France, which is the division with the highest mean reputation. Wages are weekly. All sums are in pounds.

| Start | Clubs | Players | Median wage | Top 10 wages | Median value | Top 10 values | Median cash | Top 5 cash |
|---|---|---|---|---|---|---|---|---|
| 2001 | 94 | 3,486 | 5,710 | 98,867 | 1.57m | 20.8m | 12.0m | 74.5m |
| 2002 | 96 | 3,577 | 5,457 | 98,867 | 1.46m | 19.2m | 11.5m | 74.5m |
| 2003 | 96 | 3,391 | 6,032 | 105,667 | 1.48m | 18.9m | 5.0m | 54.0m |
| 2004 | 98 | 2,861 | 8,317 | 95,500 | 1.93m | 17.3m | 4.0m | 56.3m |
| 2005 | 98 | 3,098 | 7,185 | 95,500 | 1.61m | 17.5m | 4.0m | 56.3m |
| 2006 | 98 | 3,103 | 6,500 | 108,825 | 1.77m | 17.8m | 4.0m | 41.4m |
| 2007 | 98 | 2,990 | 7,076 | 108,825 | 1.96m | 17.2m | 4.0m | 41.4m |
| 2008 | 98 | 2,797 | 6,700 | 75,000 | 1.97m | 17.6m | 5.0m | 55.0m |
| 2009 | 98 | 2,804 | 6,256 | 88,000 | 1.80m | 16.6m | 4.0m | 57.6m |
| 2010 | 98 | 2,931 | 5,910 | 98,100 | 1.82m | 18.8m | 4.75m | 60.3m |
| 2011 | 98 | 2,833 | 7,914 | 65,670 | 2.13m | 17.4m | 5.0m | 64.3m |
| 2012 | 98 | 2,936 | 9,524 | 93,000 | 2.17m | 21.3m | 5.0m | 71.8m |
| 2013 | 98 | 2,923 | 10,016 | 101,500 | 2.20m | 20.8m | 4.5m | 62.8m |
| 2014 | 98 | 2,922 | 4,800 | 92,500 | 1.95m | 20.0m | 5.0m | 78.4m |
| 2015 | 98 | 2,862 | 4,800 | 89,000 | 2.00m | 20.2m | 5.0m | 78.4m |
| 2016 | 98 | 2,933 | 4,000 | 95,300 | 2.01m | 20.6m | 5.0m | 78.4m |
| 2017 | 98 | 2,788 | 4,500 | 92,600 | 2.05m | 19.9m | 5.87m | 94.9m |
| 2018 | 98 | 2,747 | 5,000 | 100,000 | 2.16m | 22.1m | 5.37m | 94.9m |
| 2019 | 98 | 2,865 | 4,700 | 90,000 | 2.10m | 20.6m | 9.0m | 107.0m |
| 2020 | 98 | 2,861 | 5,300 | 95,700 | 1.93m | 18.0m | 9.0m | 100.8m |
| 2021 | 98 | 2,912 | 5,500 | 91,000 | 1.93m | 17.1m | 7.75m | 95.0m |
| 2022 | 98 | 3,065 | 5,000 | 88,100 | 1.80m | 20.1m | 6.64m | 91.0m |
| 2023 | 96 | 2,960 | 5,500 | 95,400 | 1.96m | 21.4m | 8.36m | 92.0m |
| 2024 | 96 | 2,830 | 5,900 | 98,200 | 2.10m | 21.3m | 6.69m | 85.0m |
| 2025 | 96 | 2,864 | 5,900 | 98,200 | 2.08m | 21.2m | 8.88m | 85.0m |
| 2026 | 96 | 2,825 | 6,700 | 98,200 | 2.13m | 23.7m | 9.67m | 82.0m |

Evidence: `run-logs/083-g8-inflation/off/` and `levels.tsv` (outside the repo), made by `money_levels.py` there.

What the figures show:

- Every season database holds its wages at the level of 2001. The top 10 wages stay between 65,670 and 108,825 a week, and the median between 4,000 and 10,016. They do not rise with the years. Real wages rose about seven times over the same seasons. The database makers keep the scale of the 2001 game, whose wage formulas (0x864550, 0x5968d0) are fixed sums of 2001.
- The 2006 database is no exception. Its top 10 wages are 1.10 times those of 2001 and its median 1.14 times. Real wages of 2006 were about 1.4 times those of 2001. The issue's view that the 2006 data already holds 2006 wages does not hold. The rise of 1.38 at a 2006 start is right, and the wages are not scaled twice.
- Player values do not come from the database. At the load every value (+0x52) is 0, and the game works them out from the fixed bases of 0x4d0c60. They stay near the level of 2001 too (top 10 values 16.6m to 23.7m). The fee factor already brings them to the level of the start season.
- The database cash (+0x65) of every season is at the level of 2001 too (top 5 clubs 41.4m to 107.0m against 74.5m). With inflation on it kept its value while wages, values and income rose, so clubs could not pay for players.

## The target

Decision (Max's rule of 13 November: the recommended answer): each start season begins at the level that the inflation option would have reached by that year from 2001. A game that starts later matches a game that someone has played on from 2001. In the original's own terms: every sum that the code sees in 2001 pounds (inside a frame) is the same as in the game with the option off. So the wealth band (0x5986b0), the asking price bands (0x4d1600) and the transfer budget (0x598800) give the same answers as with the option off.

- Wages: no change. The database wage goes from the level of 2001 to the wage factor once (0x4c7560). The measurement confirms Max's decision of 3 December 2026 for every season database, not only 2026.
- Values and fees: no change. They follow the fee factor.
- Club cash: new. The first balance from the database cash goes to the club income level of the start season, as the first balance from the reputation table already did (0x596509).

The new rule replaces this line of the 0.8.0 note: "The balance from the database cash keeps its value (0x5961d0)."

The growth table itself was corrected after this measurement, in the section "Real money and the growth table" below.

## The code

`Finance::init_for_club` 0x5961d0 (thiscall, the club at [ebp+8]) sets the first balance of a club at a new game. Its one caller is the club loop of the FinanceTable set-up (0x59a57a); a loaded save reads its records at 0x59b2a0 instead.

- 0x5962be: the database cash +0x65. When it is not 0, 0x5962c9 to 0x5962f1 compare it with 1.5 x the reputation squared (0x968940 holds 1.5).
- 0x5962f3 to 0x59633c: a cash above that line gives the cash plus random(cash / 10) less random(cash / 10) (0x90cfc0 twice), then jumps to the store at 0x596582.
- 0x596347 to 0x5963b1: a club named "Rushden" (0x9c877c) takes its cash the same way.
- Every other club takes the reputation table 0x9c8290 at 0x596509. That site already gives the income factor.

The two `fadd qword ptr [esp + 0x10]` at 0x59633c and 0x5963b1 add the cash to the random part. Each site now gives the sum through `rt_infl_income_d`. The comparison with the reputation and the random numbers stay as they are, so a club takes the same route and the game draws the same numbers. With the option off, or in 2001/02, the factor is 1.0 and the balance is the original's.

## Real money and the growth table (0.8.3, Max: "we need to get the inflation right")

The 0.8.0 table took Premier League totals: the wage bill for wages and the gross transfer spend for fees. Totals grow with the number of deals and the size of squads and staff. The game keeps its squads and its deals, so a factor from totals puts too much on each player. At a 2026 start the top 10 values were 201m (real top 10 fees 98m) and the top 10 English wages 670,000 a week (real 338,000).

### Real figures

Every sum is in pounds. Read with curl on 8 and 9 December 2026. Raw pages: `run-logs/083-g8-inflation/web/` (outside the repo).

- Exchange rates: ECB reference rate, pounds per euro, annual mean (2001 0.6219, 2006 0.6817, 2011 0.8679, 2016 0.8195, 2021 0.8596, 2025 0.8568; 2026 uses 2025). https://data-api.ecb.europa.eu/service/data/EXR/A.GBP.EUR.SP00.A?format=csvdata
- Transfer fees: the 10 highest fees of each season, worldwide, Transfermarkt transfer records by season (`https://www.transfermarkt.com/transfers/transferrekorde/statistik/top/plus/0/galerie/0?saison_id=<year>`), in pounds at the ECB rate of the summer. 2001: Zidane, Buffon, Mendieta, Nedved, Veron and five more, mean €44.65m (£27.8m). 2026/27: Enzo Fernández, Morgan Rogers, Elliot Anderson and seven more, mean €114.5m (£98.1m).
- Wages: Premier League player pay, Spotrac (`https://www.spotrac.com/epl/rankings/player/_/year/<year>/sort/cash_total`), the annual gross pay of every listed player divided by 52. Spotrac lists 624 to 802 players a season from 2016/17, and only 29 to 367 before. Capology refused curl (403). No complete public list of player wages before 2016 was found, and none for the other four nations.
- Wage bill and club income of the Premier League: Deloitte Annual Review of Football Finance, as cited in the 0.8.0 research (`git show 3111b706d:docs/research/2026-10-21-money-inflation.md`, section 2).
- Top club income: Deloitte Football Money League, the club ranked first, in euros (Wikipedia list of the editions, `https://en.wikipedia.org/w/index.php?title=Deloitte_Football_Money_League&action=raw`), in pounds at the ECB rate of the year the season ends.
- Market values of players: Transfermarkt shows today's values only on pages that curl reads, so the top 10 fees stand for the top values.

| Season | Top 10 fees | PL top 10 wage a week | PL median wage a week | Top club income | PL wage bill index | PL income index |
|---|---|---|---|---|---|---|
| 2001/02 | 27.8m | no list | no list | 143.7m (Manchester United, €228.5m) | 1.00 | 1.00 |
| 2006/07 | 16.7m | no list | no list | 240.2m (Real Madrid, €351.0m) | 1.38 | 1.35 |
| 2011/12 | 28.1m | 138,233 (29 players only) | 60,000 (29 players only) | 415.7m (Real Madrid, €512.6m) | 2.36 | 2.08 |
| 2016/17 | 48.5m | 218,000 | 30,000 | 592.9m (Manchester United, €676.3m) | 3.56 | 3.98 |
| 2021/22 | 62.2m | 340,738 | 33,038 | 623.4m (Manchester City, €731.0m) | 5.19 | 4.86 |
| 2026/27 | 98.1m | 337,500 | 50,000 | 994.7m (Real Madrid 2024/25, €1,161.0m, the latest edition) | 6.82 (forecast) | 6.51 (forecast) |

What they show:

- One top player's fee grew 3.5 times from 2001 to 2026, not 8.5 times. Fees fell after the summer of 2001 and passed it again only in 2009.
- One player's pay grew more slowly than the wage bill after 2016: the top 10 wage by 1.55 and the median by 1.67 from 2016/17 to 2026/27, while the bill grew by 1.9. Before 2016 only the bill is known.
- The top club's income grew about as fast as Premier League income.

### The new table

`src/recomp_rt/win/inflation_table.c`, 2001/02 = 1.00. No series falls.

- Wages: the 0.8.0 rises to 2015/16 (the wage bill, the only series before 2016). From 2016/17 the factor at which the English top division of the season database gets the real Premier League pay: the geometric mean of the top 10 ratio and the median ratio (game over real) is 1.00 in 2016/17, 2021/22 and 2026/27, with even yearly steps between. The factor is the square root of (real top 10 x real median) over (database top 10 x database median): 3.77 in 2016, 3.89 in 2021, 4.03 in 2026 (was 7.08). The 2011 point is left out: Spotrac lists 29 players for 2011/12. 1.38 in 2006 and 2.36 in 2011 as before. A first fit (the pay of one player from the 2016 bill level) gave 5.69 in 2026 and ran high in both measures (lead review of 496e90ce3).
- Fees: the mean of the top 10 fees of three summers (the summer before, the summer, the summer after), over the same mean for 2001, never below 1 and never falling. 1.00 to 2007/08, 1.47 in 2011, 2.61 in 2016, 3.64 in 2021, 3.93 in 2026 (was 8.45).
- Club income: Premier League income to 2015/16, and at least the wage level. From 2016/17 it follows the wage level (lead decision, 9 December 2026): in the game the balance of income against wages counts more than the real income level, because real clubs spent the rest of their growth on squads and staff that the game does not have. 1.38 in 2006, 2.36 in 2011, 3.77 in 2016, 3.89 in 2021, 4.03 in 2026 (was 6.56).
- From 2002/03 to 2007/08 fees stay at 1.00 while wages and income rise, so the frames now open when any factor is above 1 (`infl_on`, inflation_frame.c). Before, they opened only on the fee factor.

### Real against game

The game: a new game for each start year with inflation on and the new table (`run-logs/083-g8-inflation/on2/`, wages of 2016 to 2026 from `on3/`; 2001 is the game with the option off, `off/`). Values: the top 10 of the five big nations' top divisions. Wages: the main contracts of the English top division. Game sums are the game's own, real sums as above.

| Season | Top 10 fees, real | Top 10 values, game | Ratio | PL top 10 wage, real | Game | Ratio | PL median wage, real | Game | Ratio | Top club income index, real | Game income factor | Ratio |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 2001/02 | 27.8m | 20.8m | 0.75 | no list | 62,400 | | no list | 5,000 | | 1.00 | 1.00 | 1.00 |
| 2006/07 | 16.7m | 17.8m | 1.07 | no list | 140,000 | | no list | 6,900 | | 1.67 | 1.38 | 0.83 |
| 2011/12 | 28.1m | 25.5m | 0.91 | 138,233 (partial) | 118,000 | 0.85 | 60,000 (partial) | 24,600 | 0.41 | 2.89 | 2.36 | 0.82 |
| 2016/17 | 48.5m | 53.9m | 1.11 | 218,000 | 289,000 | 1.33 | 30,000 | 22,600 | 0.75 | 4.13 | 3.77 | 0.91 |
| 2021/22 | 62.2m | 62.1m | 1.00 | 340,738 | 341,000 | 1.00 | 33,038 | 33,000 | 1.00 | 4.34 | 3.89 | 0.90 |
| 2026/27 | 98.1m | 93.2m | 0.95 | 337,500 | 381,000 | 1.13 | 50,000 | 44,300 | 0.89 | 6.92 | 4.03 | 0.58 |

With the 0.8.0 table the 2026/27 row was 200.8m against 98.1m (2.05), 670,000 against 337,500 (1.98) and 77,900 against 50,000 (1.56).

Where a ratio is more than 25% away from 1, the reason:

- Values in 2001 (0.75): the original's own level, which the option cannot change (factor 1.00 in 2001/02). A value is below the fee: the asking price is 1.5 to 2 times the value (0x4d1600), so the fees that the game pays are near the real ones.
- Top 10 wage and median in 2016 (1.33, 0.75) and the 2011 median (0.41): the season databases. They all hold wages at the 2001 level, but each differs: the English top 10 is 76,700 in the 2016 data and 94,600 in the 2026 data, and the English median is 5,000 to 13,412. The growth table is one series for every database, so it cannot correct one database. The 2011 real figures cover 29 players only.
- Top club income in 2006 and 2011 (0.83, 0.82, inside 25%): the top clubs grew faster than the Premier League then. The table follows the league, because one series serves every club.
- Top club income in 2026 (0.58): club income follows the wage level from 2016/17 (above), so that income and wages stay in balance. The balance check below measures it.

A game that starts later and a game played on from 2001 stay in step: both take the same factor of the season, and the start of a later season applies it once (F430).

### Balance check (9 December 2026)

One turbo 6 chain from a new 2016/17 game to the end of 2026/27 with inflation on and one with it off, each from its own new 2016 checkpoint (`run-logs/083-g8-inflation/bal-on`, `bal-off`, `balance_cmp.py`; the first pair, before F432 and F433, is `bal1-on`, `bal1-off`). The measure: each club's balance over its yearly wage bill (52 x the weekly wages of its contracts), clubs of the top divisions of the five big nations, at 1 June. The finance lines of the year (finance record +0x110) are compared with `finance_cmp.py`.

Two faults were found and fixed:

- F432: the signing-on fee (contract +0x08) that `set_to_desired_contract` 0x85fc50 sets inside its frame stayed in 2001 pounds. In 2016/17 the clubs paid 251m with the option on and 261m with it off. Now 631m: the fee factor of 2016/17 (2.61) times the sum with the option off, within 10%.
- F433 (test tool): each fan-out leg wrote its first dump as start-<start year> and an end-<Y> dump of the season before in July, over the dumps of the leg that played it. The first pair's end-<Y> dumps held July of Y + 1.

After the fixes:

| End of | Median, on / off | Ratio | Top 10, on / off | Ratio |
|---|---|---|---|---|
| 2016/17 | 0.60 / 0.39 | 1.55 | 1.80 / 1.86 | 0.97 |
| 2017/18 | 1.25 / 1.07 | 1.16 | 3.50 / 2.68 | 1.30 |
| 2021/22 | 1.53 / 1.44 | 1.06 | 4.74 / 4.21 | 1.13 |
| 2024/25 | 1.78 / 1.64 | 1.09 | 7.29 / 5.83 | 1.25 |
| 2025/26 | 1.98 / 1.74 | 1.14 | 8.48 / 5.50 | 1.54 |
| 2026/27 | 2.10 / 1.94 | 1.08 | 10.10 / 6.31 | 1.60 |

- The median stays within 16% from 2017/18. In 2016/17 the median with the option off is small (0.39), so a few million make a large ratio. The fee factor of 2016/17 (2.61) is below the wage factor (3.77), so transfers and signing-on fees cost less against wages in that season.
- The top 10 is within 25% to 2024/25 and 1.54 to 1.60 after. Every finance line of 2025/26 is within 10% of the off sum times the wage factor, but wages paid are 6% lower (0.94), as in every season. The richest clubs differ between the two chains (Arsenal 18.9 years of wages with the option on, not in the top 10 with it off), so the two games have drifted apart. One chain each cannot tell this from a cause. Not resolved: a second pair of chains, or a look at the wage floor of 55 (0x8626e0) and the amateur regen cap of 5,000 (0x7a6fb3), which are not scaled and lower the wages paid.

## Wage demands (0.8.12, 19 December 2026)

A report: in a 2026/27 game players ask for about 1,000,000 a week. Measured on a new 2026 game (October 2026 data) with a log of every call of `set_to_desired_contract` 0x85fc50 over one season:

| | Inflation off | Inflation on, before |
|---|---|---|
| Highest usual demand | 250,000 | 1,007,233 |
| People who ask it (of about 40,000 asked for) | 479 | 480 |

The 250,000 is the original's own ceiling (0x860f10 to 0x861492: a demand above 200,000 becomes 250,000), 2.5 times the top wage of its database. The option scaled it by 4.03. The highest real wages of 2026/27 are about 525,000 a week (Haaland) and 515,000 (Mbappe), estimates based on Capology, read by web search on 19 December 2026. The Premier League top 10 mean is 337,500 (Spotrac, above).

With the option on, a demand is now at most 600,000 a week at today's level. The ceiling acts from about 2012, when 250,000 times the wage factor passes it. With the option off nothing changes. The option `players_ask_wanted_wage` only shows the demand on the screen and does not change it.

### Staff, and a lower league club (20 December 2026)

A second report: a new game with a lower league club and `players_ask_wanted_wage` on shows many players and staff who ask 1,000,000 a week. The contract screen 0x4deac0 builds every demand, of players and staff, with 0x85fc50 (0x4decca), so the ceiling above covers both. Measured: the demand of each of 69,577 players and 35,019 staff of a new 2026 game for Accrington Stanley (a direct call of 0x85fc50 with the person's job, not through the screen).

| | Staff asking the highest sum | Players asking the highest sum | Highest sum |
|---|---|---|---|
| Inflation off | 26,930 | 9,346 | 250,000 |
| Inflation on | 27,552 | 12,236 | 600,000 (before the ceiling: 1,007,233) |

The original asks its ceiling of a club that is too small for the person, and the screen does not name a wage of 175,000 or more (0x4e0f30). `players_ask_wanted_wage` names it. So with the option on, most staff show the ceiling at a small club, also with inflation off (250,000). With inflation off no demand is above 250,000.
