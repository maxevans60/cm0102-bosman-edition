/* Test of the tie rules table (0.7.4 slice 7, issues 223 and 224; src/recomp_rt/win/season_tie_rules.c).
 *
 * The checks: the golden goal of the Champions League by season (golden goal to 2001/02, silver goal in 2002/03 and
 * 2003/04, none from 2004/05), the IFAB end of 2004 for a competition with no row of its own and for one whose own
 * row says golden before it, no rule before 2004 for a competition with no row; the away goals rule of the Belgian
 * Cup (on to 2020/21, off from 2021/22) and of the Copa Libertadores (off, on from the 2005 edition, off from 2022, each held as the year before);
 * the bench and substitutes of the Belgian Cup in 2026/27 (5 and 12, before the clamp of the substitutes rule) and a
 * count that an unknown row carries; and the flag words of a round after the rules (golden goal bit 0x80, no away
 * goals bit 0x4, League Cup bit 0x4000, a single match that keeps its away goals bits). */
#include "season_tie_rules.h"

#include <stdio.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static void round_case(int golden, int away, int legs, int second_used, uint16_t f, uint16_t d, uint16_t s, uint16_t wf, uint16_t wd,
                       uint16_t ws, int want_changed)
{
    uint16_t a = f, b = d, c = s;
    int changed = season_tie_round(golden, away, legs, second_used, &a, &b, &c);
    CHECK(a == wf && b == wd && c == ws && changed == want_changed,
          "round %d %d %d %04x %04x %04x: got %04x %04x %04x changed %d, want %04x %04x %04x changed %d", golden, away,
          legs, f, d, s, a, b, c, changed, wf, wd, ws, want_changed);
}

int main(void)
{
    /* Issue 223: the Champions League final. */
    CHECK(season_tie_golden("european_cup", 2001) == SEASON_TIE_GOLDEN, "CL 2001");
    CHECK(season_tie_golden("european_cup", 2002) == SEASON_TIE_SILVER, "CL 2002");
    CHECK(season_tie_golden("european_cup", 2003) == SEASON_TIE_SILVER, "CL 2003");
    CHECK(season_tie_golden("european_cup", 2004) == SEASON_TIE_NONE, "CL 2004");
    CHECK(season_tie_golden("european_cup", 2026) == SEASON_TIE_NONE, "CL 2026");
    CHECK(season_tie_golden("eur_super_cup", 2005) == SEASON_TIE_NONE, "Super Cup 2005");
    /* The IFAB end for every competition: a file with no row, and the Turkish Cup whose own row of 2002 says golden. */
    CHECK(season_tie_golden("no_such_cup", 2003) == SEASON_TIE_KEEP, "no row 2003");
    CHECK(season_tie_golden("no_such_cup", 2004) == SEASON_TIE_NONE, "no row 2004");
    CHECK(season_tie_golden("tur_cup", 2003) == SEASON_TIE_GOLDEN, "Turkish Cup 2003");
    CHECK(season_tie_golden("tur_cup", 2010) == SEASON_TIE_NONE, "Turkish Cup 2010");
    CHECK(season_tie_golden(NULL, 2010) == SEASON_TIE_KEEP, "NULL file");
    /* Away goals. */
    /* Audit J, M8: the golden goals of the Gold Cups of 2002 and 2003 and of the Champions Cup of 2003 (held as 2002). */
    CHECK(season_tie_golden("new_concacaf_gold_cup", 2002) == SEASON_TIE_SET, "Gold Cup 2002");
    CHECK(season_tie_golden("new_concacaf_gold_cup", 2003) == SEASON_TIE_SET, "Gold Cup 2003");
    CHECK(season_tie_golden("new_concacaf_gold_cup", 2005) == SEASON_TIE_NONE, "Gold Cup 2005");
    CHECK(season_tie_golden("con_champ", 2001) == SEASON_TIE_KEEP, "Champions Cup 2002");
    CHECK(season_tie_golden("con_champ", 2002) == SEASON_TIE_SET, "Champions Cup 2003");
    CHECK(season_tie_golden("con_champ", 2003) == SEASON_TIE_NONE, "Champions Cup 2004");
    round_case(SEASON_TIE_SET, SEASON_TIE_KEEP, 1, 0, 0x103, 0, 0, 0x183, 0, 0, 1);      /* the Copa class 0x5e0cfd */
    round_case(SEASON_TIE_SET, SEASON_TIE_KEEP, 1, 0, 0x101, 0x3, 0, 0x101, 0x3, 0, 0);  /* no extra time */
    round_case(SEASON_TIE_SET, SEASON_TIE_KEEP, 2, 0, 0x204, 0x7, 0, 0x204, 0x87, 0, 1); /* the chain, two legs */
    /* Audit J, S5: the 1. Lig play-off ties from 2021/22. */
    CHECK(season_tie_away("tur_second", 2020) == SEASON_TIE_KEEP, "1. Lig 2020");
    CHECK(season_tie_away("tur_second", 2021) == SEASON_TIE_AWAY_NO, "1. Lig 2021");
    CHECK(season_tie_away("bel_fa_cup", 2020) == SEASON_TIE_AWAY_YES, "Belgian Cup 2020");
    CHECK(season_tie_away("bel_fa_cup", 2021) == SEASON_TIE_AWAY_NO, "Belgian Cup 2021");
    CHECK(season_tie_away("bel_fa_cup", 2040) == SEASON_TIE_AWAY_NO, "Belgian Cup 2040 (the last row stays)");
    /* The Segunda's promotion play-off (0.7.4 item P18): away goals 2010/11 to 2020/21, none from 2021/22. */
    CHECK(season_tie_away("spa_second", 2009) == SEASON_TIE_KEEP, "Segunda 2009");
    CHECK(season_tie_away("spa_second", 2010) == SEASON_TIE_AWAY_YES, "Segunda 2010");
    CHECK(season_tie_away("spa_second", 2020) == SEASON_TIE_AWAY_YES, "Segunda 2020");
    CHECK(season_tie_away("spa_second", 2021) == SEASON_TIE_AWAY_NO, "Segunda 2021");
    /* P26, the Eredivisie's European play-offs: away goals 2005/06 to 2018/19, none from 2021/22 (audit H, M4). */
    CHECK(season_tie_away("hol_prm", 2004) == SEASON_TIE_KEEP, "Eredivisie 2004");
    CHECK(season_tie_away("hol_prm", 2005) == SEASON_TIE_AWAY_YES, "Eredivisie 2005");
    CHECK(season_tie_away("hol_prm", 2018) == SEASON_TIE_AWAY_YES, "Eredivisie 2018");
    CHECK(season_tie_away("hol_prm", 2021) == SEASON_TIE_AWAY_NO, "Eredivisie 2021");
    CHECK(season_tie_away("hol_prm", 2022) == SEASON_TIE_AWAY_NO, "Eredivisie 2022");
    /* The Libertadores object holds edition Y as year Y - 1 (its constructor takes the game year, 0x831a96). */
    CHECK(season_tie_away("conmebol_liber", 2003) == SEASON_TIE_AWAY_NO, "Libertadores 2003");
    CHECK(season_tie_away("conmebol_liber", 2004) == SEASON_TIE_AWAY_YES, "Libertadores 2004 (the 2005 edition)");
    CHECK(season_tie_away("conmebol_liber", 2021) == SEASON_TIE_AWAY_NO, "Libertadores 2021 (the 2022 edition)");
    /* Audit B, M1 and M2: the German and French ties between divisions. */
    static const char *const tie[4] = {"ger_second", "ger_regional", "fra_second", "fra_third"};
    for (int i = 0; i < 4; i++) {
        CHECK(season_tie_away(tie[i], 2007) == SEASON_TIE_KEEP, "%s 2007", tie[i]);
        CHECK(season_tie_away(tie[i], 2016) == SEASON_TIE_AWAY_YES, "%s 2016", tie[i]);
        CHECK(season_tie_away(tie[i], 2020) == SEASON_TIE_AWAY_YES, "%s 2020", tie[i]);
        CHECK(season_tie_away(tie[i], 2021) == SEASON_TIE_AWAY_NO, "%s 2021", tie[i]);
        CHECK(season_tie_away(tie[i], 2027) == SEASON_TIE_AWAY_NO, "%s 2027", tie[i]);
    }
    CHECK(season_tie_away("ger_second", 2008) == SEASON_TIE_AWAY_YES, "German tie 2008");
    /* EngFirst's semi-final words 0x204 and 0x3 (0x572af3, 0x572b0f). */
    round_case(SEASON_TIE_KEEP, SEASON_TIE_AWAY_YES, 2, 0, 0x204, 0x3, 0, 0x200, 0x3, 0, 1);
    round_case(SEASON_TIE_KEEP, SEASON_TIE_AWAY_NO, 2, 0, 0x204, 0x3, 0, 0x204, 0x7, 0, 1);
    /* M3: Ligue 2's one-match rounds. */
    CHECK(!season_tie_single_no_et("fra_second", 2021), "Ligue 2 2021/22: extra time");
    CHECK(season_tie_single_no_et("fra_second", 2023), "Ligue 2 2023/24: penalties after 90 minutes");
    CHECK(season_tie_single_no_et("fra_second", 2026), "Ligue 2 2026/27");
    CHECK(!season_tie_single_no_et("fra_third", 2026) && !season_tie_single_no_et(NULL, 2026), "no other file");
    CHECK(season_tie_away("no_such_cup", 2022) == SEASON_TIE_KEEP, "no row away");
    /* The Copa Sudamericana is the new competition new_sudamericana (season_club_cups.c), held by its edition year. */
    CHECK(season_tie_away("new_sudamericana", 2004) == SEASON_TIE_AWAY_NO, "Sudamericana 2004");
    CHECK(season_tie_away("new_sudamericana", 2005) == SEASON_TIE_AWAY_YES, "Sudamericana 2005");
    CHECK(season_tie_away("new_sudamericana", 2022) == SEASON_TIE_AWAY_NO, "Sudamericana 2022");
    /* Audit A, M8: the finals of two legs. */
    CHECK(season_tie_final("conmebol_liber", 2003) == SEASON_TIE_FINAL_AS_ROUNDS, "Libertadores final 2004 edition");
    CHECK(season_tie_final("conmebol_liber", 2004) == SEASON_TIE_FINAL_NO_AWAY, "Libertadores final 2005 edition");
    CHECK(season_tie_final("conmebol_liber", 2007) == SEASON_TIE_FINAL_NO_AWAY_ET, "Libertadores final 2008 edition");
    CHECK(season_tie_final("conmebol_liber", 2017) == SEASON_TIE_FINAL_NO_AWAY_ET, "Libertadores final 2018 edition");
    CHECK(season_tie_final("new_sudamericana", 2005) == SEASON_TIE_FINAL_AS_ROUNDS, "Sudamericana final 2005");
    CHECK(season_tie_final("new_sudamericana", 2006) == SEASON_TIE_FINAL_NO_AWAY_ET, "Sudamericana final 2006");
    CHECK(season_tie_final("new_sudamericana", 2007) == SEASON_TIE_FINAL_AS_ROUNDS, "Sudamericana final 2007 (away goals)");
    CHECK(season_tie_final("new_sudamericana", 2009) == SEASON_TIE_FINAL_NO_AWAY_ET, "Sudamericana final 2009");
    CHECK(season_tie_final("bra_cup", 2014) == SEASON_TIE_FINAL_AS_ROUNDS, "Copa do Brasil final 2014");
    CHECK(season_tie_final("bra_cup", 2016) == SEASON_TIE_FINAL_NO_AWAY, "Copa do Brasil final 2016");
    CHECK(season_tie_final("bra_cup", 2018) == SEASON_TIE_FINAL_AS_ROUNDS, "Copa do Brasil final 2018");
    CHECK(season_tie_final("ita_cup", 2006) == SEASON_TIE_FINAL_AS_ROUNDS, "Coppa Italia final: no exception");
    for (int rule = 0; rule <= 2; rule++) {
        int away = SEASON_TIE_AWAY_YES;
        uint16_t a = 0x4, b = 0x1, c = 0;           /* the Libertadores final, 0004 0001 */
        season_tie_final_rule(rule, &away, &b);
        season_tie_round(SEASON_TIE_KEEP, away, 2, 0, &a, &b, &c);
        CHECK(a == (rule ? 0x4 : 0x0) && b == (rule == 0 ? 0x1 : rule == 1 ? 0x5 : 0x7), "final rule %d: %04x %04x", rule, a, b);
    }
    CHECK(season_tie_final("new_sudamericana", 2008) == SEASON_TIE_FINAL_NO_AWAY_ET, "Sudamericana final 2008");
    /* World Cup qualifying, not the club cups of the same confederations. */
    CHECK(season_tie_away("wc_concacaf_cup", 2004) == SEASON_TIE_AWAY_YES, "CONCACAF qualifying, 2006 cycle");
    CHECK(season_tie_away("wc_concacaf_cup", 2024) == SEASON_TIE_AWAY_NO, "CONCACAF qualifying, 2026 cycle");
    /* Issue 224: the Belgian Cup bench and substitutes. */
    int used = -1, bench = -1, uf = -1, bf = -1;
    int m = season_tie_counts("bel_fa_cup", 2026, &used, &bench, &uf, &bf);
    CHECK(m == 3 && used == 5 && bench == 12 && uf == 2026 && bf == 2026, "Belgian Cup 2026: %d %d %d %d %d", m, used,
          bench, uf, bf);
    used = bench = -1;
    m = season_tie_counts("bel_fa_cup", 2027, &used, &bench, &uf, &bf);
    CHECK(m == 3 && used == 5 && bench == 12 && uf == 2026, "Belgian Cup 2027 (unknown carries): %d %d %d", m, used,
          bench);
    used = bench = -1;
    m = season_tie_counts("bel_fa_cup", 2003, &used, &bench, NULL, NULL);
    CHECK(m == 0 && used == -1 && bench == -1, "Belgian Cup 2003 has no count: %d", m);
    m = season_tie_counts("bel_fa_cup", 2010, NULL, &bench, NULL, &bf);
    CHECK(m == 2 && bench == 7 && bf == 2008, "Belgian Cup 2010 bench: %d %d %d", m, bench, bf);
    /* Round words. */
    round_case(SEASON_TIE_NONE, SEASON_TIE_KEEP, 1, 0, 0x83, 0, 0, 0x03, 0, 0, 1);         /* the CL final, 0x5844e5 */
    round_case(SEASON_TIE_SILVER, SEASON_TIE_KEEP, 1, 1, 0x383, 0x83, 0x83, 0x303, 0x03, 0x03, 1);
    /* +0x11 of a round with no second replay and no play-off stays (heap bytes, as the 0.7.4 log showed 00f5). */
    round_case(SEASON_TIE_NONE, SEASON_TIE_KEEP, 1, 0, 0x03, 0, 0xf5, 0x03, 0, 0xf5, 0);
    round_case(SEASON_TIE_GOLDEN, SEASON_TIE_KEEP, 1, 0, 0x83, 0, 0, 0x83, 0, 0, 0);
    round_case(SEASON_TIE_KEEP, SEASON_TIE_AWAY_NO, 2, 0, 0, 3, 0, 0, 7, 0, 1);              /* Belgian Cup semi-final */
    round_case(SEASON_TIE_KEEP, SEASON_TIE_AWAY_NO, 2, 0, 0x4200, 0x4003, 0, 0x200, 0x7, 0, 1);  /* League Cup rule */
    round_case(SEASON_TIE_KEEP, SEASON_TIE_AWAY_NO, 1, 0, 0x3, 0, 0, 0x3, 0, 0, 0);          /* one match: kept */
    round_case(SEASON_TIE_KEEP, SEASON_TIE_AWAY_YES, 2, 1, 0x4, 0x1, 0, 0, 0x1, 0, 1);       /* the Libertadores */
    round_case(SEASON_TIE_KEEP, SEASON_TIE_AWAY_YES, 2, 0, 0, 0x3, 0, 0, 0x3, 0, 0);
    round_case(SEASON_TIE_NONE, SEASON_TIE_AWAY_NO, 2, 0, 0x80, 0x83, 0, 0, 0x7, 0, 1);
    if (failures) {
        fprintf(stderr, "season_ties: %d failures\n", failures);
        return 1;
    }
    printf("season_ties: all checks passed (%d rows)\n", season_tie_row_count);
    return 0;
}
