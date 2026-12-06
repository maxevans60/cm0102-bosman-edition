# Sharded season sweep (speed track H13, issue 76)

Question: does a sweep of start years get cheaper when most seasons load only a few nations (a shard), with a smaller
set of all-nations seasons for the work across nations? Evidence: `run-logs/speed-shards/` (measure, sweep-shards,
sweep-all, compare.txt). Tool: `tests/seasons/sweep.py`, plan `tests/seasons/sweep_plan.tsv`, ctest `sweep`.

## Cost of one season by nation set

One season from July 2020 (season database of 2020), seed 1, speed-all build, CPU seconds (user and system, from
`os.wait4`). England is loaded in every game, because the test manager takes Arsenal. "Make" is the new game up to
one day after its first human turn. The Mac had a 1-minute load of 24 to 40, so wall seconds are higher than CPU.

| Set | Nations | League clubs | Heap MB | Make CPU s | Turbo 5 CPU s | Turbo off CPU s |
|---|---|---|---|---|---|---|
| England | 1 | 116 | 32 | 40 | 46 | 146 |
| England, United States | 2 | 142 | 35 | 45 | 55 | 181 |
| England, Sweden | 2 | 148 | 36 | 29 | 53 | 178 |
| England, Spain | 2 | 180 | 40 | 29 | 66 | 232 |
| England, Italy | 2 | 216 | 42 | 41 | 73 | 242 |
| England, Brazil | 2 | 396 | 42 | 57 | 72 | 276 |
| England, Argentina, Brazil | 3 | 457 | 45 | 54 | 81 | 316 |
| UEFA top 16 | 16 | 793 | 90 | 81 | 265 | 1020 |
| All | 27 | 1355 | 117 | 118 | 382 | 1782 |

Fit. The heap in use at the season start (about the players and staff loaded) predicts the cost better than the
league clubs: Brazil adds 280 clubs but only 10 MB, and costs like Italy. Turbo off: CPU = -505 + 18.6 x heap MB.
Turbo 5: CPU = -92 + 4.0 x heap MB. A power fit against clubs gives an exponent of 0.95 (turbo off) and 0.82 (turbo 5).

The market grows a little faster than linearly. Above England's 32 MB, one MB costs about 10 CPU seconds in a game
of two nations, 15 in the UEFA top 16 and 19 with all nations (turbo off). A fit of extra = 10.4 x + 0.104 x^2 (x =
MB above England) puts about 750 of the 1636 extra seconds of an all-nations season in the square term. At turbo 5
the step is 2.5 to 4.0 s per MB.

The square term is smaller than the base that every game repeats: England and the world (international matches,
continental cups of the nations not loaded, the load) cost 146 s turbo off and 46 s at turbo 5, plus 30 to 120 s to
make the game. So six shards that load every nation once cost more than one all-nations game: about 1.06 times
turbo off and 1.4 to 1.5 times at turbo 5 (estimate from the fit; measured below).

## Shard design

| Shard | Nations (with England) | Years | Format rows it checks | Finds |
|---|---|---|---|---|
| uk | Scotland, Wales, Northern Ireland, Republic of Ireland | each | the five nations, the All-Ireland rows, FIFA and World rows | formats, promotion and relegation, play-offs, national cups and stalls of these leagues; international competitions |
| west | Spain, Portugal, France, Italy | each | the four nations, UEFA rows | the same for the four nations; UEFA club competition formats and the four nations' entrants |
| north | Germany, Holland, Belgium, Denmark, Sweden, Norway, Finland | each | the seven nations | the same, and the second teams (B sides) |
| east | Russia, Turkey, Greece, Croatia, Poland | each | the five nations | the same |
| americas | Brazil, Argentina, United States | each | the three nations, CONMEBOL and CONCACAF rows | state leagues, MLS and its All-Stars; CONMEBOL and CONCACAF club competitions and their places |
| asia | Japan, South Korea, Australia | each | the three nations, AFC, OFC and CAF rows | the same for the three nations and the three confederations |
| all | all 27 | every 4th year | every row | transfers and loans across nations, national squads from the whole world, clashes of club and continental dates across nations, heap size, the daily checks on the full data |

`sweep.py --coverage` proves that each year loads all 27 nations of the Select League(s) list and checks the format
rows of every row nation of the format table (46 row nations, 2016 to 2026); the ctest runs it on the plan in the repo.

What a shard cannot find:

- A fault that needs two shards' nations in one game: a transfer or loan between them, a clash between a German club
  date and an Italian stadium move (F015), a UEFA cup tie between clubs of two shards.
- A fault of the size of the data: the heap faults (F088, F090, F096, the 0.8.0-joint heap full boxes), the staff
  reserve, national squads drawn from the whole world (F005 to F008, F016, F022).
- Save and load faults (F030, F047, F107, F116): a sweep leg loads a start checkpoint and makes no save.
- Long-run faults (F035, F036, F041, F042): no sweep finds them, sharded or not.

The past faults of the register (docs/faults/faults.tsv, 118 rows) and the box report of 5 December
(run-logs/speed-boxreport/report.md, 11 groups) fall into these groups:

- Formats, promotion and relegation, stalls and national cups of one nation (F024 to F040, F043 to F046, F049 to F059,
  F085 to F087, F097 to F099, F105, F109 to F112; the usa_mls_all_stars 476 box): found by the shard of that nation.
  The play-off and cup entrant faults read only their own nation's divisions.
- Continental club competitions (F011, F013, F014, F065, F069, F073, F081, F091 to F094): found by the shard that
  owns the confederation for the format and its own nations' places; F015 needs the all-nations set.
- Squads, contracts and loans inside one club pair (F001, F002, F009, F010, F012, F017, F018, F023, F084, F106, F117,
  F118; the match_man 1225 box): any shard that loads the club; across nations only the all-nations set.
- International competitions (F019 to F021, F070, F075 to F080, F100): every game plays them, but the squads come
  from the loaded players, so the all-nations set stays the reference.
- No rules table (the 0x6848fb and 0x51f968 call-to-0 groups): every leg (rules_report_check.rules_table stops it).

## Measured sweep, 2017 to 2020, turbo 5, daily checks on

Build claude/speed-shards (speed-all with the H4 checks), RECOMP_TURBO=5, RECOMP_CHECKS=1, 3 games at once, every leg
loads a start checkpoint (all-nations from speed-all/ckpt, shards from `sweep.py --make-checkpoints`).

| Sweep | Legs | Wall s | Sum of legs s | CPU s | Format rows failed | Check names |
|---|---|---|---|---|---|---|
| Sharded: 6 shards each year, all nations in 2017 | 25 | 973 | 2761 | 2307 | 57 | 9 |
| All nations each year | 4 | 779 | 1650 | 1339 | 56 | 9 |

The shards cost 1.25 times the wall time and 1.72 times the CPU. One year of six shards took 485 CPU seconds against
302 to 362 for one all-nations season. Making the 24 shard checkpoints took another 1,080 CPU seconds. No box, net
line or stall in either sweep.

Findings: the shards found all 56 failed format rows of the all-nations sweep, and the same check names in each
year (contract_no_club, loan_own_club, squad_twice: F117 and F118). They found one more: in the americas shard of
2020 the Campeonato Paranaense (bra_reg_parana, row bra-695) ended 2020/21 as a plain table and named no champion,
while the all-nations game built its form `g12m66-t4x2w5-t2x2w5-t1x2w5` and the line "brazil states: pr 2021:
champion". The measure games showed the same kind of difference: England and Brazil alone failed bra_reg_sp (row
bra-722), which the all-nations game passed. The Brazilian state forms depend on the nations loaded. This is a
new fault for the register; its cause is not known (run-logs/speed-shards/sweep-shards/americas-2020).

## Result

Sharding by nation does not halve a sweep. The market cost is close to linear in the data loaded, and each shard
repeats the base cost of England, the world and the game make. A full-coverage sharded sweep costs about 1.7 times the
CPU of the all-nations fan-out at turbo 5.

Where shards pay:

- A targeted run of one nation over many years, for example after a fix: Italy costs 73 CPU seconds a season against
  382 for all nations, so 25 years cost 30 minutes of CPU in place of 2 hours 40 minutes. `sweep.py --shards west`.
- A second nation set finds faults that depend on the set, as the Paraná and São Paulo forms show. A weekly sharded
  sweep next to the all-nations fan-out adds that variety at about 1.7 times its cost.

The changing-nations idea (load in each year only the nations whose rules rows change) does not help much: 14 to 25
of the 27 nations change rows each year from 2016 to 2027.
