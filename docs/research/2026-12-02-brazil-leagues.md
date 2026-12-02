# Brazil: the play-offs of Série A and Série B, and the small states (0.7.4 slice 21)

Spec: `docs/specs/2026-12-01-release-0.7.4-spec.md`, slice 21, issue 191. Pages read on 2 December 2026.

## Real forms

| Item | Seasons | Form | Source |
|---|---|---|---|
| P71 | Série A 2002 (row 2001/02) | 26 clubs, one round robin. The top 8 play 1 v 8, 2 v 7, 3 v 6 and 4 v 5, then semi-finals and a final, all over two legs. The club with the better first stage has the second leg and goes through on a level aggregate. Semi-finals 8th v 5th and 3rd v 7th, so 1/8 meets 4/5 and 2/7 meets 3/6. | pt.wikipedia.org "Campeonato Brasileiro de Futebol de 2002" ; en.wikipedia.org "2002 Campeonato Brasileiro Série A" |
| S15 | Série B 2003 to 2005 (rows 2002/03 to 2004/05) | The top 8 of one round robin in two groups of 4 (home and away), the top 2 of each in a final group of 4 (home and away). The winner is champion, the top 2 go up. Group A held the 1st, 4th, 5th and 8th in all three seasons. | pt.wikipedia.org "Campeonato Brasileiro de Futebol de 2003 - Série B", 2004, 2005 ; en.wikipedia.org "2003 Campeonato Brasileiro Série B", 2004, 2005 (tables) |
| P70 | Série B 2026 on (rows 2025/26 on) | 3rd v 6th and 4th v 5th, two legs, the better place has the second leg. No extra time and no penalties: the better place goes up on a level aggregate. | pt.wikipedia.org "Campeonato Brasileiro de Futebol de 2026 - Série B" (Regulamento and the playoffs section, with the CBF regulation) |

The code and its evidence: the head comments of `src/recomp_rt/win/season_sizes_bra.c` and `season_bra_stage.h`.

An edition of a Brazilian league plays the row of the real season of its year (`season_league_edition_row`), so edition 2026 plays row 2025/26. A 2001 start plays row 2001/02 in editions 2001 and 2002.

Shape keys: Série A 2002 `table title:8`. Série B 2003 to 2005 `table final:4 group:4 ladder:8` (the encoder gives po_other `final:4+group:4`, so a knockout of the top 8 fails the check). Série B 2026 on `table ladder:4`. The key does not hold the legs and the level rule of P70. The run log gives them ("two legs, the better place up on a level aggregate").

## The small states (O32)

A club's state comes from its city or its name (Q600). The databases of 2010, 2016 and December 2025 held 45 to 53 Brazilian clubs with no state, so they played in no state championship. `tools/seasons/make_bra_states.py` (HAND_CITIES, HAND_CLUBS) now gives 87 of these cities and clubs their state. A state with fewer than 4 clubs in the database plays no championship: no real form has 2 or 3 clubs (slice 21c).

Real participants (rsssfbrasil.com: ac2017, ac2018, ac2026, pi2017, pi2018, pi2026, to2017, to2018, to2026), and those that the database does not hold:

| State | Database | In the database | Real clubs that the database does not hold |
|---|---|---|---|
| Acre | October 2016 | Plácido de Castro, Rio Branco | Alto Acre (2017), Andirá, Atlético Acreano, Galvez, Humaitá, São Francisco (2018), Vasco da Gama-AC |
| Acre | December 2025 | Atlético Acreano, Galvez, Plácido de Castro, Rio Branco | ADESG, Humaitá, Independência, Santa Cruz-AC, Vasco da Gama-AC |
| Piauí | October 2016 | River | 4 de Julho, Altos, Flamengo-PI, Parnahyba, Piauí, Picos (2017) |
| Piauí | December 2025 | 4 de Julho, Altos, Fluminense-PI, River | Atlético Piauiense, Corisabbá, Oeirense, Parnahyba, Piauí, Teresina |
| Tocantins | October 2016 | Palmas, Tocantinópolis | Araguaína (2018), Capital (2017), Colinas (2017), Gurupi, Interporto, Paraíso, Sparta, Tocantins de Miracema (2017) |
| Tocantins | December 2025 | Palmas, Tocantinópolis | Araguaína, Bela Vista, Capital-TO (the Capital CF of the database is of Brasília), Guaraí, Gurupi, União-TO |

Acre and Tocantins from the 2016 database (2 clubs), Piauí from the 2016 database (1) and Tocantins from the 2025 database (2) play no championship.
