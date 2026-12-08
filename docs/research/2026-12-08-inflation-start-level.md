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

The real fees of 2026 are a question of the fee series, not of the start level. A top value of about 23.7m in 2001 pounds is about 200m at the fee factor of 2026/27 (8.43). The fee series stays as researched in 0.8.0.

## The code

`Finance::init_for_club` 0x5961d0 (thiscall, the club at [ebp+8]) sets the first balance of a club at a new game. Its one caller is the club loop of the FinanceTable set-up (0x59a57a); a loaded save reads its records at 0x59b2a0 instead.

- 0x5962be: the database cash +0x65. When it is not 0, 0x5962c9 to 0x5962f1 compare it with 1.5 x the reputation squared (0x968940 holds 1.5).
- 0x5962f3 to 0x59633c: a cash above that line gives the cash plus random(cash / 10) less random(cash / 10) (0x90cfc0 twice), then jumps to the store at 0x596582.
- 0x596347 to 0x5963b1: a club named "Rushden" (0x9c877c) takes its cash the same way.
- Every other club takes the reputation table 0x9c8290 at 0x596509. That site already gives the income factor.

The two `fadd qword ptr [esp + 0x10]` at 0x59633c and 0x5963b1 add the cash to the random part. Each site now gives the sum through `rt_infl_income_d`. The comparison with the reputation and the random numbers stay as they are, so a club takes the same route and the game draws the same numbers. With the option off, or in 2001/02, the factor is 1.0 and the balance is the original's.
