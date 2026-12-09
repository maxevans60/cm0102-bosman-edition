# R7 part afc: AFC Champions League (Elite) and ACL Two (issue 193, C24 and C25)

## Scope

- AFC Champions League qualifying ties of 2009 to 2023-24: the pairs, the home club and the rule of each edition.
- ACL Elite and ACL Two preliminary stages of 2024-25 to 2026-27, and the format of 2027-28.
- Japanese places of the ACL Elite 2026-27.
- Quarter-final draw rules of 2009 to 2013.
- Files: `r7-afc.tsv` (23 rows), `r7-afc.check.tsv` (50 facts), `r7-afc-ties.tsv` (182 ties).
- All pages read on 6 December 2026.

## Game now

- `docs/research/2026-12-02-afc-conmebol-cups.md` section 4: the game draws the pairs and the home side of every AFC qualifying tie.
- Same file, section 8: the 2027-28 row takes 14 direct and 4 preliminary places per region, because the page contradicted itself.
- Same file, Audit J: the JPN places of 2026-27 come from the last final places (the transition season). The J1 2025 order is lost.
- `src/recomp_rt/win/season_club_chain_rows.c` (ACL 2008 to 2027, AC2 2024 to 2026): the quarter-finals of 2010 to 2013 use rule `n`.
- `src/recomp_rt/win/season_club_chain.c` line 443: rule `n` bars every tie of two clubs of one nation.
- ACL Two 2027-28 keeps the 2026-27 form.

## Real format by season

| Editions | Qualifying pairs | Home side |
|---|---|---|
| 2009, 2010 | AFC draw (18 Dec 2008, 7 Dec 2009) | not known (inference: the draw) |
| 2011 | draw, zones apart, Al-Ain moved to East by a second draw | first club drawn (AFC draw paper) |
| 2012 | draw, no association protection (Esteghlal v Zob Ahan) | not known (inference: the draw) |
| 2013 | pairing by lots (regulations art. 22) | by the draw. Brisbane v Buriram moved to Buriram by agreement |
| 2014 to 2020 | fixed bracket by association ranking, higher ranks enter later, no tie of one association | higher-ranked association |
| 2021 | bracket by ranking and seed in the association | West: higher-ranked. East: one venue in Thailand |
| 2022, 2023-24 | bracket by ranking and seed, highest against lowest | higher-ranked association |
| 2024-25, 2025-26 (Elite and Two) | no draw, bracket by association ranking | higher-ranked association |
| 2026-27 (Elite and Two) | regulations art. 7.1 (below) | higher seed |

Art. 7.1 of the 2026-27 regulations:

- The first indirect club of each association is seeded by association rank. Second indirect clubs follow. The ACL Two holder is the lowest seed.
- The top seed gets any bye.
- The highest seed meets the lowest possible seed. Two clubs of one association do not meet.
- The higher seed hosts.

In 2026-27 each region had 5 preliminary clubs. Seed 1 had a bye to the league stage: the Saudi fourth place and Kyoto Sanga. Seed 2 hosted seed 5, and seed 3 hosted seed 4. Results: Al Jazira 1-4 Al-Ittihad, Pakhtakor 3-0 Al-Hussein, Gangwon 0-1 Gamba Osaka (aet), Adelaide United 0-2 Cong An Ha Noi.

The Wikipedia and RSSSF pages agree on the home and away nation of all 152 ties of 2009 to 2022. The AFC pairing paper agrees on all 13 ties of 2023-24.

Quarter-final draws:

- 2009: no restriction. Kawasaki met Nagoya.
- 2010 to 2013: country protection. Exactly two clubs of one association may not meet. Three or more may meet.
- In 2010 Seongnam met Suwon (four Korean clubs), and the two Saudi clubs were kept apart.
- The rule text is from Wikipedia (it cites AFC news). The RSSSF pairs of each year fit it. No second publisher gives the rule text.

ACL Elite 2027-28 is settled by the AFC slot allocation paper and the entry regulations (edition 2026). The Wikipedia page of 21 November 2026 now agrees.

- West: KSA 3+2, UAE 3+1, IRN 3, QAT 2, UZB 1+1, JOR 1, IRQ 0+1.
- East: JPN 3+2, KOR 3+1, THA 3, CHN 2, AUS 1+1, MAS 1, SGP 0+1.
- Each region has 13 direct and 5 preliminary clubs, 36 in all and 32 in the league stage.
- The four losers go to ACL Two.
- Inference: the preliminary stage plays as in 2026-27. Seed 1 has a bye, seed 2 hosts seed 5 and seed 3 hosts seed 4.

ACL Two 2027-28:

- 32 clubs in the group stage, 4 groups in each region.
- Direct places: one for each association ranked 1 to 10 in each region.
- Preliminary clubs: West BHR, OMA, KUW, TKM, TJK. East VIE, CAM, IDN, HKG, PHI.
- The Challenge League runner-up has a preliminary place and the Challenge League winner a direct place.
- Elite losers: inference, 2 in each region.
- The preliminary pairings and the knockout are not known.

Japan, ACL Elite 2026-27 (J.League article of 12 June 2026, Wikipedia):

- League stage: Kashima Antlers (J1 2025 champions), Kashiwa Reysol (runners-up) and Vissel Kobe (J1 100 Year Vision League champions, the special season of 2026).
- Kyoto Sanga (J1 2025 third) had an indirect place and a bye.
- Gamba Osaka (ACL Two 2025-26 holder) played the preliminary stage.
- ACL Two: Machida Zelvia (Emperor's Cup 2025).
- JFA rule (December 2024): when the special-season champion or the Emperor's Cup winner already has a place, the J1 2025 third takes the free place.

## Where the game differs (build list)

1. 2014 to 2023-24 qualifying: replace the drawn pairs and home sides with the fixed bracket. Seed by association rank (and the place in the league in 2021 to 2023-24). Use highest against lowest, no tie of one association, and the higher-ranked association at home. The real ties are in `r7-afc-ties.tsv` for a check.
2. 2021 East qualifying: one neutral venue (Q277 may keep home grounds, see Decisions).
3. 2024-25 to 2026-27 Elite and ACL Two preliminary stages: the same fixed rule. From 2026-27 use art. 7.1 with the ACL Two holder as lowest seed.
4. 2026-27 and 2027-28 Elite: the bye club is the highest-seeded indirect club (KSA fourth, JPN third in 2026-27, by the league order). The tie clubs are seeds 2 to 5. The game's place counts (14 direct and 4 preliminary) give the same clubs in the league if the bye club is the nation's first indirect club. Check that the order of the places makes this true.
5. 2027-28 Elite: remove the "not settled" comment in `season_club_chain_rows.c`. The form stays, and the notes now have sources.
6. 2027-28 ACL Two: the preliminary nations change to BHR, OMA, KUW, TKM, TJK (West) and VIE, CAM, IDN, HKG, PHI (East). The direct places change to the ten top associations of each region. The 2026-27 form is wrong for this year.
7. 2010 to 2013 quarter-finals: rule `n` must bar only a nation with exactly two clubs in the round. Today it bars every same-nation tie, so Seongnam v Suwon (2010) cannot happen.
8. 2026-27 JPN places: keep the J1 2025 order for places 1, 2 and 3, the special-season champion for place 4 and the ACL Two holder for the preliminary place. The Emperor's Cup winner goes to ACL Two.
9. 2009, 2010, 2012 qualifying: no change. The draw stays, because the real home rule is not known.

## Inferences

- The home side of the 2009, 2010 and 2012 qualifying ties came from the draw. Only the 2011 AFC paper and the 2013 regulations state it.
- The 2027-28 Elite preliminary stage repeats the 2026-27 shape: 5 clubs in each region, one bye and two ties. This follows from art. 7.1.3, from the 36 entrants for 32 places and from 2026-27.
- ACL Two 2027-28 takes 2 Elite losers in each region.

## Decisions for Max

1. Should the game copy the 2021 East single venue? Recommended: no. The game plays home grounds by Q277, as for the other 2020 and 2021 changes.
2. Should the game follow the 2009, 2010 and 2012 home sides by the draw? Recommended: yes. Keep the draw.
3. Should the game make ACL Two 2027-28 from the slot allocation with the inferred preliminary stage (top seeds bye until 16 clubs in each region)? Recommended: yes. Mark it as an inference in the row notes, and check again when the AFC publishes the 2027-28 regulations.
4. The ACL Two holder's extra indirect place (entry regulations 3.13.2) can make a sixth preliminary club in a region. Recommended: play it as a round 1 tie of seeds 5 and 6, and mark it as an inference.
