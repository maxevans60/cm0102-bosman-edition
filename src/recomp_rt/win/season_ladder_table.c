/* The divisions that play a play-off ladder or a play-out (0.7.4 slice 2, season_ladder.h), one row a line. A nation
 * slice adds its rows here, each on a line of its own, with the rules table rows and sources that give the form.
 *
 * Columns: file, first and last season of the rules rows (last 0: every later row), a part of the playoffs text,
 * clubs, first place, semi-final legs, final, level rule of the preliminary ties, semi-finals and final, points gap,
 * points window, direct relegation places below the play-out (0: none), a part of the down text, play-out points gap,
 * re-seeding of each round by place (1) or a fixed bracket (0), one tie with the division above in place of a ladder
 * (1), extra time and penalties in a two-leg final or play-out of two clubs level on points (1), the days between the
 * legs of a two-leg final (0: EngFirst's 4). */
#include "season_ladder.h"

#include <stddef.h>

#define PEN LADDER_PENALTIES
#define HIGH LADDER_HIGHER_PLACE
#define ETH LADDER_ET_HIGHER
#define SPA_PO "3rd to 6th (reserve teams excluded, next club moves up) play off for 1 place"

const SeasonLadder season_ladder_rows[] = {
    /* P01. EFL Championship from 2026/27 (rows eng-279, eng-289): 3rd to 8th, one-match eliminators 5th v 8th and 6th v
     * 7th at the higher place, semi-finals of two legs with the 3rd and the 4th (the second leg at the higher place), a
     * one-match final at Wembley. The semi-finals re-seed: the 3rd plays the lowest-placed club left, the 4th the other
     * (en.wikipedia "EFL Championship play-offs", a link of the rows). Level ties: extra time and penalties, as the 0.7.3
     * semi-finals and final; the page gives no rule for the eliminators, so they take the same (inference). Audit A, S11, 2 December 2026: that page and
     * "2026-27 EFL Championship" (bracket reseed=y) both give the re-seeding; the EFL regulations did not open. The
     * level rule of the eliminators has no source. */
    {"eng_first", 2026, 0, "5v8 and 6v7 single-leg eliminators", 6, 3, 2, LADDER_NEUTRAL, PEN, PEN, PEN, 0, 0, 0, NULL,
     -1, 1, 0, 0, 0},
    /* P08 and the play-out of 2003/04 (P12). Serie B 2003/04 (row ita-37; Serie A row ita-36): 5 up directly, the 6th
     * plays one tie of two legs with Serie A's 15th for a place in Serie A (no ladder; it.wikipedia "Serie A 2003-2004":
     * "uno spareggio tra la quartultima del massimo torneo e la sesta classificata"; "Serie B 2003-2004": Perugia 0-1
     * Fiorentina at Perugia, Fiorentina 1-1 Perugia at Florence, Fiorentina up). The Serie A club is at home first, as
     * in 2004. The level rule of the tie: no source (the tie was won 2-1); extra time and penalties, as the other ties
     * between two divisions (season_playoffs.c, lead decision of slice 9b). The play-out: the 20th v the 21st of 24
     * over two legs above 3 direct places (22nd to 24th), the better place at home second ("Serie B 2003-2004": Bari
     * 1-0 Venezia, Venezia 2-0 Bari, Venezia the 20th), held only with a gap of 5 points or less ("un margine pari o
     * inferiore a 5 punti"; the rows of 2004/05 on say 4). */
    {"ita_ser_b", 2003, 2003, "6th v Serie A 15th", 1, 6, 2, LADDER_TWO_LEGS, PEN, PEN, PEN, 0, 0, 3,
     "relegation play-out 20th v 21st", 5, 0, 1, 0, 0},
    /* P09. Serie B 2004/05 to 2012/13 (rows ita-54 to ita-190): 3rd to 6th, semi-finals 3rd v 6th and 4th v 5th and a
     * final, all of two legs. A level aggregate sends the better place through, in the final after extra time
     * (it.wikipedia "Serie B 2004-2005": goal difference, extra time in the final, then the better-placed club;
     * "Serie B 2010-2011": a semi-final won on the better place after 2-2; the final's extra time in the later seasons
     * is an inference from 2004/05). Not held when the 3rd leads the 4th by more than 9 points (the 3rd goes up). The
     * play-out of the same rows (item P12 in these seasons): the 4th-last v the 5th-last over two legs, the better place
     * stays on a level aggregate ("Serie B 2010-2011": the play-out loser down on the worse place after 0-0 and 2-2), not
     * held over a 4-point gap (the 4th-last goes down), with 3 direct places below it. */
    {"ita_ser_b", 2004, 2012, "3rd to 6th, semi-finals and final over two legs", 4, 3, 2, LADDER_TWO_LEGS, HIGH, HIGH,
     ETH, 9, 0, 3, "play-out 4th-last v 5th-last (two legs; not held if gap over 4 points)", 4, 0, 0, 0, 0},
    /* P10, P12. Serie B 2013/14 and 2014/15 (rows ita-207, ita-224): 3rd to 8th, but only the clubs within 14 points
     * of the 3rd; one-match preliminary ties 5th v 8th and 6th v 7th at the higher place, then two-leg semi-finals with
     * the 3rd and the 4th and a two-leg final. Not held when the 3rd leads the 4th by more than 9 points. Level ties as
     * the rows of 2017/18 on (it.wikipedia "Serie B 2019-2020", Spareggi: the preliminary tie extra time, then the
     * better place with no penalties; the semi-finals and the final the better place on a level aggregate, with no
     * extra time; inference for these seasons from the rows' "aggregate tie goes to the better-placed club"). The
     * play-out as P09's. */
    {"ita_ser_b", 2013, 2014, "only clubs within 14 points of the 3rd", 6, 3, 2, LADDER_TWO_LEGS, ETH, HIGH, HIGH, 9,
     14, 3, "play-out 4th-last v 5th-last (two legs; not held if gap over 4 points)", 4, 0, 0, 0, 0},
    /* P10, P12. Serie B 2015/16 and 2016/17 (rows ita-241, ita-258): as 2013/14, and from 2015/16 a final or play-out
     * of two clubs level on points goes to extra time and penalties on a level aggregate, in place of the better place
     * (it.wikipedia "Serie B 2015-2016": "si procederà ai tempi supplementari e se necessario ai rigori", for the final
     * and "nel doppio confronto play-out"). 2016/17: no source states it; held, as in the seasons before and after
     * (inference). */
    {"ita_ser_b", 2015, 2016, "only clubs within 14 points of the 3rd", 6, 3, 2, LADDER_TWO_LEGS, ETH, HIGH, HIGH, 9,
     14, 3, "play-out 4th-last v 5th-last (two legs; not held if gap over 4 points)", 4, 0, 0, 1, 0},
    /* P11, P12. Serie B from 2017/18 (rows ita-275 to ita-445): 3rd to 8th whatever the points, the same rounds and
     * level ties (it.wikipedia "Serie B 2019-2020": the final Frosinone 0-1 Spezia, Spezia 0-1 Frosinone, Spezia up as
     * the better place with no extra time). Not held when the 3rd leads the 4th by more than 14 points ("15 or more").
     * The play-out: the 4th-last v the 5th-last over two legs, the better place stays on a level aggregate ("Serie B
     * 2019-2020": the 16th at home in the second leg, "si salva la squadra ... miglior piazzamento"), 3 direct places
     * below it (2018/19: the 15th v the 16th of 19). The rows give the gap of 4 points; the row of 2018/19 names none
     * and keeps it (inference). The texts of the down column differ by season; each holds "+ play-out". The final and
     * the play-out of two clubs level on points: extra time and penalties, every season (it.wikipedia "Serie B
     * 2017-2018" to "Serie B 2023-2024": "a pari punti ... tempi supplementari"; "Serie B 2019-2020": the play-out
     * Pescara v Perugia, 2-1 and 2-1, Pescara on penalties; FIGC C.U. 57/A 2024/25, 39/A 2025/26, 25/A of 28 July 2026
     * for 2026/27: "solo nel caso ... parità di punti, la gara di ritorno prevederà anche i tempi supplementari";
     * 2027/28 as 2026/27, inference). */
    {"ita_ser_b", 2017, 0, "3rd to 8th regardless of the points gap", 6, 3, 2, LADDER_TWO_LEGS, ETH, HIGH, HIGH, 14, 0,
     3, "+ play-out", 4, 0, 0, 1, 0},
    /* P18. Segunda División from 2010/11 (rows spa-75 to spa-211): 3rd to 6th (a reserve side passed over), semi-finals
     * 3rd v 6th and 4th v 5th and a final, all of two legs, the higher place at home in the second leg.
     * The level rule. 2010/11: away goals, extra time and penalties (en.wikipedia "2011 Segunda División play-offs": the
     * final Granada v Elche 0-0 and 1-1, Granada on away goals; the semi-final Granada v Celta on penalties). From
     * 2011/12: away goals, extra time (away goals count in it), then the club higher in the table, no penalties
     * (marca.com 6 July 2011: "se decidirá el equipo clasificado por su mejor posición"; RFEF circular 4 of 2015/16,
     * disposición séptima: "no se resolverán por el sistema de lanzamientos desde el punto de penal"; the 2014 final
     * Córdoba over Las Palmas on away goals). From 2021/22 no away goals and no penalties: extra time, then the higher
     * place (RFEF normas 2021/22 of Primera and Segunda; es.wikipedia "Promoción de ascenso a Primera División": "Desde
     * la temporada 2021-22 no se aplica la regla del gol de visitante ni existe la tanda de penaltis"). The away goals
     * rule of each season is a row of tools/seasons/tie_rules.tsv (spa_second 2010 yes, 2021 no), which the play-off's
     * stage takes (season_ties.c).
     * The days between the legs of the final (en.wikipedia "2011 Segunda División play-offs" to "2020 ...", the match
     * listings): 3 in 2010/11 to 2013/14 (15 and 18 June 2011, 13 and 16 June 2012, 19 and 22 June 2013, 19 and 22 June
     * 2014), 4 in 2014/15 (17 and 21 June 2015), 3 in 2015/16 to 2019/20 (15 and 18 June 2016, 21 and 24 June 2017, 13
     * and 16 June 2018 (laliga.com; the page's lead says 17), 20 and 23 June 2019, 20 and 23 August 2020), then 13 and
     * 20 June 2021 (7), 11 and 19 June 2022 (8, es.wikipedia "Segunda División de España 2021-22"), 11 and 17 June 2023
     * (6), 16 and 23 June 2024 (7), 15 and 21 June 2025 (6), 14 and 20
     * June 2026 (6; es.wikipedia "Promoción de ascenso a Primera División de España" and the season pages); from 2026/27
     * 6 (inference). The semi-finals keep EngFirst's 4 days (real: 3 or 4). */
    {"spa_second", 2010, 2010, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, PEN, PEN, PEN, 0, 0, 0, NULL, -1, 0, 0, 0, 3},
    {"spa_second", 2011, 2013, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 3},
    {"spa_second", 2014, 2014, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 4},
    {"spa_second", 2015, 2019, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 3},
    {"spa_second", 2020, 2020, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 7},
    {"spa_second", 2021, 2021, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 8},
    {"spa_second", 2022, 2022, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 6},
    {"spa_second", 2023, 2023, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 7},
    {"spa_second", 2024, 0, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 6},
    /* P53. J2 2012 to 2015 (rows aus-jap-kor-227 to -230, seasons 2011/12 to 2014/15): 3rd to 6th, one-match
     * semi-finals 3rd v 6th and 4th v 5th at the higher place, a one-match final at a neutral ground (National Stadium
     * 2012 and 2013, Ajinomoto Stadium 2014, Yanmar Stadium Nagai 2015, the ground of the 4th, not of the 3rd); a level
     * match sends the higher place through with no extra time (en.wikipedia "2012 J.League Division 2", "2013 J.League
     * Division 2", "2014 J.League Division 2", "2015 J2 League"). */
    {"jap_j2", 2011, 2014, "3rd to 6th: single-match semi-finals", 4, 3, 1, LADDER_NEUTRAL, HIGH, HIGH, HIGH, 0, 0, 0,
     NULL, -1, 0, 0, 0, 0},
    /* P53. J2 2016 and 2017 (rows aus-jap-kor-231, -232, seasons 2015/16, 2016/17): the same, the final at the higher
     * place (the rows' text; the 2016 final was at Cerezo Osaka, 4th, against Fagiano Okayama, 6th). */
    {"jap_j2", 2015, 2016, "3rd to 6th: single-match semi-finals", 4, 3, 1, LADDER_AT_HIGHER, HIGH, HIGH, HIGH, 0, 0,
     0, NULL, -1, 0, 0, 0, 0},
    /* J2 2023 (row aus-jap-kor-238, season 2022/23, item X19, issue 188): the J.League rules of 20 December 2022 put
     * the semi-finals and the final at the higher place. Tokyo Verdy, 3rd, chose the Japan National Stadium as its own
     * ground (club notice of 14 November 2023), so the final is still at the higher place and not at a neutral ground.
     * J1 sends 1 down and takes 3 up that year (it grows to 20): season_ladder_rules has that exception. */
    {"jap_j2", 2022, 2022, "3rd to 6th play-off, single matches", 4, 3, 1, LADDER_AT_HIGHER, HIGH, HIGH, HIGH, 0, 0, 0,
     NULL, -1, 0, 0, 0, 0},
    /* P53. J2 2024, 2025 and 2026/27 (rows aus-jap-kor-239, -240, -242): the final at the higher place (2024 Okayama,
     * 5th, hosted Sendai, 6th; 2025 at JEF United, 3rd; "2024 J2 League", "2025 J2 League"). The 2025/26 row (the
     * special season, S05) has another text and plays no ladder; the 2027/28 row's texts are unknown. */
    {"jap_j2", 2023, 2024, "3rd to 6th play-off, single matches", 4, 3, 1, LADDER_AT_HIGHER, HIGH,
     HIGH, HIGH, 0, 0, 0, NULL, -1, 0, 0, 0, 0},
    {"jap_j2", 2026, 2026, "3rd to 6th play-off, single matches", 4, 3, 1, LADDER_AT_HIGHER, HIGH,
     HIGH, HIGH, 0, 0, 0, NULL, -1, 0, 0, 0, 0},
};

const int season_ladder_row_count = (int)(sizeof season_ladder_rows / sizeof season_ladder_rows[0]);
