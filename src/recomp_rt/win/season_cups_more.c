/* The part of slice 21c that does not touch the game's memory (season_cups.h): the four-club super cups. */
#include "season_cups.h"
#include "season_cup_forms.h"
#include "season_rules.h"

#include <stddef.h>
#include <string.h>

/* The rows of the rules table that a file reads: a class file by its comp_file, a new competition (comp_file
 * "new") by its nation and comp. */
typedef struct {
    const char *file, *nation, *comp;
} NewKey;

static const NewKey new_keys[] = {
    {"new_tur_super", "Turkey", "super cup"},
    {"new_rus_super", "Russia", "super cup"},
    {"new_nor_super", "Norway", "Norwegian Super Cup"},
    {"new_rus_lge_cup", "Russia", "league cup"},
    {"new_conf_cup", "England", "Conference League Cup"},
    {"new_all_ireland", "Northern Ireland and Republic of Ireland", "All-Ireland cup"},
    /* 0.7.4 slice 25 */
    {"new_ger_super", "Germany", "Supercup"},
    {"new_bra_super", "Brazil", "Supercopa do Brasil"},
    {"new_swe_super", "Sweden", "super cup"},
    {"new_cro_super", "Croatia", "super cup"},
    {"new_den_super", "Denmark", "super cup"},
    {"new_ita_c2_super", "Italy", "Supercoppa di Lega di Seconda Divisione"},
    {"new_arg_super", "Argentina", "Supercopa Argentina"},
    {"new_arg_trofeo", "Argentina", "Trofeo de Campeones"},
    {"new_arg_intl", "Argentina", "Supercopa Internacional"},
    /* 0.7.4 slice 26 */
    {"new_arg_cup", "Argentina", "cup"},
    {"new_arg_lge_cup", "Argentina", "league cup"},
    {"new_aus_cup", "Australia", "Australia Cup"},
    {"new_bra_nordeste", "Brazil", "Copa do Nordeste"},
    {"new_bra_verde", "Brazil", "Copa Verde"},
    {"new_bra_norte", "Brazil", "Copa Norte"},
    {"new_bra_centro", "Brazil", "Copa Centro-Oeste"},
    {"new_bra_sul", "Brazil", "Copa Sul-Sudeste"},
    {"new_bra_liga", "Brazil", "Primeira Liga"},
    {"new_por_lge_cup", "Portugal", "Ta\xc3\xa7""a da Liga"},
    {"new_fin_lge_cup", "Finland", "Finnish League Cup"},
};

static int matches(const SeasonRule *r, const char *file)
{
    for (size_t i = 0; i < sizeof new_keys / sizeof new_keys[0]; i++)
        if (!strcmp(new_keys[i].file, file))
            return !strcmp(r->comp_file, "new") && !strcmp(r->nation, new_keys[i].nation) &&
                   !strcmp(r->comp, new_keys[i].comp);
    return !strcmp(r->comp_file, file);
}

/* The latest row of the file not later than season s (Q248), or NULL. */
static const SeasonRule *row_of(const char *file, int s)
{
    const SeasonRule *best = NULL;
    for (int i = 0; i < season_rules_count(); i++) {
        const SeasonRule *r = season_rules_row(i);
        if (r->season > s || !matches(r, file)) continue;
        if (!best || r->season > best->season) best = r;
    }
    return best;
}

/* ---- Four-club super cups ----
 * The dates of the rows (rules table, column format): the Supercoppa Italiana 2023/24 (first semi-final 18
 * January 2024, final 22 January), 2024/25 (2 January 2025), 2025/26 (18 December 2025), 90 minutes then
 * penalties; the Supercopa de Espana 2019/20 to 2023/24 in January with extra time then penalties (2020: 8 and
 * 12 January), from 2024/25 a draw goes to penalties after 90 minutes, 2026/27 on 2 to 7 February 2027. The days
 * of the semi-finals and finals after the first season of a cup are the real ones where the row gives them, and
 * the January week of the row before where it does not (inference). The Turkish Super Cup of 2025/26 has no date
 * in its row: January as Spain (inference). */
static const SeasonSuperFour four_rows[] = {
    {"ita_super", 2023, CUP_PENALTIES, 18, 0, 1, 22, 0, 1},
    {"ita_super", 2024, CUP_PENALTIES, 2, 0, 1, 6, 0, 1},
    {"ita_super", 2025, CUP_PENALTIES, 18, 11, 0, 22, 11, 0},
    {"spa_super", 2019, CUP_PENALTIES | CUP_EXTRA_TIME, 8, 0, 1, 12, 0, 1},
    {"spa_super", 2020, CUP_PENALTIES | CUP_EXTRA_TIME, 13, 0, 1, 17, 0, 1},
    {"spa_super", 2021, CUP_PENALTIES | CUP_EXTRA_TIME, 12, 0, 1, 16, 0, 1},
    {"spa_super", 2022, CUP_PENALTIES | CUP_EXTRA_TIME, 11, 0, 1, 15, 0, 1},
    {"spa_super", 2023, CUP_PENALTIES | CUP_EXTRA_TIME, 10, 0, 1, 14, 0, 1},
    {"spa_super", 2024, CUP_PENALTIES, 8, 0, 1, 12, 0, 1},
    {"spa_super", 2025, CUP_PENALTIES, 7, 0, 1, 11, 0, 1},
    {"spa_super", 2026, CUP_PENALTIES, 3, 1, 1, 7, 1, 1},
    {"spa_super", 2027, CUP_PENALTIES, 12, 0, 1, 16, 0, 1},
    {"new_tur_super", 2025, CUP_PENALTIES | CUP_EXTRA_TIME, 6, 0, 1, 10, 0, 1},
};

const SeasonSuperFour *season_super_four(const char *file, int season)
{
    const SeasonRule *r = file ? row_of(file, season) : NULL;
    if (!r || r->clubs != 4) return NULL;
    const SeasonSuperFour *best = NULL;
    for (size_t i = 0; i < sizeof four_rows / sizeof four_rows[0]; i++) {
        const SeasonSuperFour *f = &four_rows[i];
        if (strcmp(f->file, file) || f->season > season) continue;
        if (!best || f->season > best->season) best = f;
    }
    return best;
}

static int in_list(const uint32_t *list, int n, uint32_t club)
{
    for (int i = 0; i < n; i++)
        if (list[i] == club) return 1;
    return 0;
}

int season_super_four_pick(const uint32_t *league, int count, uint32_t cw, uint32_t cru, uint32_t out[4])
{
    if (count < 2 || !league[0] || !league[1] || league[0] == league[1]) return 0;
    uint32_t got[4] = {league[0], league[1], 0, 0};
    int n = 2, next = 2;
    const uint32_t cup[2] = {cw, cru};
    for (int c = 0; c < 2; c++) {
        uint32_t club = cup[c];
        if (!club || in_list(got, n, club)) {
            /* The best league club with no place yet. A club named twice in the league list counts once. */
            club = 0;
            while (next < count && league[next] && in_list(got, n, league[next])) next++;
            if (next < count && league[next]) club = league[next++];
            if (!club) return 0;
        }
        got[n++] = club;
    }
    out[0] = got[0], out[1] = got[3], out[2] = got[2], out[3] = got[1];
    return 1;
}

/* ---- New cups ----
 * The formats (rules table rows, columns format and notes; dates marked "inference" are not in the row):
 * - Turkish Super Cup (rus-tur.tsv): one match at a neutral venue from 2006/07, cancelled in 2011/12; the game plays it
 *   in early August (inference: the real dates are late July to mid August). Four clubs from 2025/26
 *   (season_super_four).
 * - Russian Super Cup (rus-tur.tsv): one match, the league champions v the cup winners. Editions 2003 to 2011 in March
 *   before the season (the row of the season before), from 2012 in July (its own row); days 8 March and 14 July are an
 *   inference.
 * - Norwegian Super Cup (nor-fin.tsv): one match in March before the season, editions 2009, 2010, 2017 and 2018 (the
 *   row of the season before); 15 March is an inference.
 * - Russian Premier League Cup (rus-tur.tsv): 2003 only, the 16 Premier League clubs, every round over two legs,
 *   played on national-team dates (the dates of the Euro 2004 qualifiers of 2003 are an inference).
 * - Conference League Cup (eng.tsv): 2004/05, 2007/08 and 2008/09, a knockout of the Conference clubs with extra time
 *   and penalties (the game holds one Conference division; the months are an inference). From 2024/25 the National
 *   League Cup has 16 Premier League 2 under-21 sides (0.7.4 slice 24, C19). A game with
 *   changing rules off plays every edition in its start season's format (season_new_cup_played, open item 131).
 * - All-Ireland cup (wal-nir-irl.tsv): 2010/11 to 2012/13 12 clubs (two-legged first round, quarter-finals and
 *   semi-finals, one-match final), 2013/14 8 clubs (4 from each league). Item 148: in each of these editions every
 *   tie of the first round drawn paired a League of Ireland club with an Irish League club (the 2011 and 2013 rule in
 *   two sources each, the 2012 and 2014 ties in two sources each; docs/research/2026-11-05-setanta-cup.md), so these
 *   rows have NEW_CUP_PAIRED. The later rounds were open draws. Item 145: the group editions of 2004/05
 *   (the Setanta Cup of 2005) to 2007/08 and 2009/10, with the groups in group_formats below; none in 2008/09 (the
 *   2009 draw was put back and made on 28 July 2009 for the edition of 2009/10). Their rows give the clubs (picks,
 *   extra) and the rounds of the class's table, which a group season does not play (Cup::update_for_date 0x51f890
 *   draws no base round once +0xb1 is set, 0x51fa01): the final, the semi-finals and the group days. The clubs, by
 *   the rules of each edition (docs/research/2026-11-05-setanta-cup.md):
 *   - 2005: the top two of each league and the two national cup winners (Shelbourne, Cork City and FAI Cup winners
 *     Longford Town; Linfield, Portadown and Irish Cup winners Glentoran), 3 from each league.
 *   - 2006 to 2008: 4 from each league. The sources name the champions and the FAI Cup holders but no rule for the
 *     other places (a gap): the top four of each league is the closest rule.
 *   - 2009/10: the top four of each league and the holders (Cork City), 9 clubs (one source for the rule). Gaps: the
 *     Irish League sent its 1st, 2nd, 5th and 6th of 2008/09 (Glentoran, Linfield, Coleraine, Cliftonville), for a
 *     reason not found; and the draw of 28 July 2009 took the 2008 League of Ireland table, while the game's draw,
 *     after its season change, takes the season just ended (row 2008/09, the 2009 season). */
#define ET_PENS (CUP_PENALTIES | CUP_EXTRA_TIME)
#define CUP_GOLDEN_GOAL 0x0080u          /* the match flag of 0x6d4269 (docs/research/2026-12-01-tie-rules.md) */
static const SeasonNewCup new_cups[] = {
    {"new_tur_super", 2006, 0, 2, {{1, ET_PENS, 7, 7, 0, 0}}},
    {"new_rus_super", 2003, 1, 2, {{1, ET_PENS, 8, 2, 0, 0}}},
    {"new_rus_super", 2012, 0, 2, {{1, ET_PENS, 14, 6, 0, 0}}},
    {"new_nor_super", 2009, 1, 2, {{1, ET_PENS, 15, 2, 0, 0}}},
    {"new_rus_lge_cup", 2003, 1, 0, {{2, ET_PENS, 11, 9, 0, 4}, {2, ET_PENS, 6, 8, 0, 4}, {2, ET_PENS, 7, 5, 0, 4},
                                     {2, ET_PENS, 29, 2, 0, 4}}},
    {"new_conf_cup", 2004, 0, 0, {{1, ET_PENS, 22, 2, 1, 0}, {1, ET_PENS, 18, 0, 1, 0}, {1, ET_PENS, 14, 11, 0, 0},
                                  {1, ET_PENS, 16, 10, 0, 0}, {1, ET_PENS, 19, 9, 0, 0}}},
    /* 0.7.4 slice 24 (C19): the 16 National League clubs; the 16 under-21 sides join at the group draw (the group
     * formats below). A group season plays no round of this table. */
    {"new_conf_cup", 2024, 0, 16, {{1, CUP_PENALTIES, 29, 3, 1, 0}, {1, CUP_PENALTIES, 1, 3, 1, 0},
                                   {1, CUP_PENALTIES, 25, 1, 1, 0}, {1, CUP_PENALTIES, 21, 0, 1, 0}}},
    {"new_all_ireland", 2004, 0, 6, {{1, ET_PENS, 21, 4, 1, 0}, {1, ET_PENS, 16, 4, 1, 0}, {1, ET_PENS, 15, 2, 1, 0}},
     {2, 2}, NEW_CUP_CUP_WINNERS},
    {"new_all_ireland", 2005, 0, 8, {{1, ET_PENS, 22, 3, 1, 0}, {1, ET_PENS, 10, 3, 1, 0}, {1, ET_PENS, 20, 1, 1, 0}},
     {4, 4}, 0},
    {"new_all_ireland", 2006, 0, 8, {{1, ET_PENS, 12, 4, 1, 0}, {1, ET_PENS, 23, 3, 1, 0}, {1, ET_PENS, 26, 1, 1, 0}},
     {4, 4}, 0},
    {"new_all_ireland", 2007, 0, 8, {{1, ET_PENS, 10, 4, 1, 0}, {1, ET_PENS, 28, 3, 1, 0}, {1, ET_PENS, 26, 1, 1, 0}},
     {4, 4}, 0},
    {"new_all_ireland", 2009, 0, 9, {{1, ET_PENS, 15, 4, 1, 0}, {2, ET_PENS, 3, 3, 1, 14}, {1, ET_PENS, 13, 2, 1, 0},
                                     {1, ET_PENS, 29, 7, 0, 0}}, {4, 4}, NEW_CUP_HOLDERS},
    {"new_all_ireland", 2010, 0, 12, {{1, ET_PENS, 21, 4, 1, 0}, {2, ET_PENS, 9, 3, 1, 7}, {2, ET_PENS, 7, 2, 1, 7},
                                      {2, ET_PENS, 14, 1, 1, 7}}, {0, 0}, NEW_CUP_PAIRED},
    {"new_all_ireland", 2013, 0, 8, {{1, ET_PENS, 17, 4, 1, 0}, {2, ET_PENS, 5, 3, 1, 7}, {2, ET_PENS, 1, 2, 1, 7}},
     {0, 0}, NEW_CUP_PAIRED},
    /* 0.7.4 slice 25: the super cups (docs/research/2026-12-02-super-cups.md). */
    {"new_ger_super", 2008, 0, 2, {{1, CUP_PENALTIES, 23, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_CUP_RU | NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2009, 0, 2, {{1, CUP_PENALTIES, 20, 6, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_ger_super", 2010, 0, 2, {{1, CUP_PENALTIES, 7, 7, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_ger_super", 2011, 0, 2, {{1, CUP_PENALTIES, 23, 6, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2012, 0, 2, {{1, CUP_PENALTIES, 12, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2013, 0, 2, {{1, CUP_PENALTIES, 27, 6, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2014, 0, 2, {{1, CUP_PENALTIES, 13, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2015, 0, 2, {{1, CUP_PENALTIES, 1, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2016, 0, 2, {{1, CUP_PENALTIES, 14, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2017, 0, 2, {{1, CUP_PENALTIES, 5, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2018, 0, 2, {{1, CUP_PENALTIES, 12, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2019, 0, 2, {{1, CUP_PENALTIES, 3, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2020, 0, 2, {{1, CUP_PENALTIES, 30, 8, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_ger_super", 2021, 0, 2, {{1, CUP_PENALTIES, 17, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2022, 0, 2, {{1, CUP_PENALTIES, 30, 6, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2023, 0, 2, {{1, CUP_PENALTIES, 12, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_ger_super", 2024, 0, 2, {{1, CUP_PENALTIES, 17, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_ger_super", 2025, 0, 2, {{1, CUP_PENALTIES, 16, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_ger_super", 2026, 0, 2, {{1, CUP_PENALTIES, 22, 7, 0, 0}}, {0, 0}, NEW_CUP_HOME_SECOND},
    {"new_bra_super", 2020, 1, 2, {{1, CUP_PENALTIES, 16, 1, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_bra_super", 2021, 1, 2, {{1, CUP_PENALTIES, 11, 3, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_bra_super", 2022, 1, 2, {{1, CUP_PENALTIES, 20, 1, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_bra_super", 2023, 1, 2, {{1, CUP_PENALTIES, 28, 0, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_bra_super", 2024, 1, 2, {{1, CUP_PENALTIES, 4, 1, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_bra_super", 2025, 1, 2, {{1, CUP_PENALTIES, 2, 1, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_bra_super", 2026, 1, 2, {{1, CUP_PENALTIES, 1, 1, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_bra_super", 2027, 1, 2, {{1, CUP_PENALTIES, 24, 0, 0, 0}}, {0, 0}, NEW_CUP_NEUTRAL},
    {"new_swe_super", 2007, 1, 2, {{1, ET_PENS, 31, 2, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_swe_super", 2008, 1, 2, {{1, ET_PENS, 22, 2, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_swe_super", 2009, 1, 2, {{1, ET_PENS, 21, 2, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_swe_super", 2010, 1, 2, {{1, ET_PENS, 6, 2, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_swe_super", 2011, 1, 2, {{1, ET_PENS, 19, 2, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_swe_super", 2012, 1, 2, {{1, ET_PENS, 24, 2, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST},
    {"new_swe_super", 2013, 1, 2, {{1, ET_PENS, 17, 10, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST | NEW_CUP_DRAW_LATE},
    {"new_swe_super", 2014, 1, 2, {{1, ET_PENS, 16, 10, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST | NEW_CUP_DRAW_LATE},
    {"new_swe_super", 2015, 1, 2, {{1, ET_PENS, 15, 10, 0, 0}}, {0, 0}, NEW_CUP_HOME_FIRST | NEW_CUP_DRAW_LATE},
    {"new_cro_super", 2001, 0, -1, {{0}}},
    {"new_cro_super", 2002, 0, 2, {{1, ET_PENS | CUP_GOLDEN_GOAL, 20, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2003, 0, 2, {{1, ET_PENS, 20, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2004, 0, 2, {{1, ET_PENS, 17, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2005, 0, 2, {{1, ET_PENS, 16, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2006, 0, 2, {{1, ET_PENS, 19, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2007, 0, 2, {{1, ET_PENS, 14, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2010, 0, 2, {{1, ET_PENS, 17, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2011, 0, 2, {{1, ET_PENS, 14, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2013, 0, 2, {{1, ET_PENS, 6, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2014, 0, 2, {{1, ET_PENS, 11, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_SECOND},
    {"new_cro_super", 2015, 0, 2, {{1, ET_PENS, 14, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2019, 0, 2, {{1, ET_PENS, 13, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2020, 0, -1, {{0}}},
    {"new_cro_super", 2021, 0, 2, {{1, ET_PENS, 14, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2022, 0, 2, {{1, ET_PENS, 9, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2023, 0, 2, {{1, ET_PENS, 15, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_cro_super", 2024, 0, 2, {{1, ET_PENS, 14, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_NOT_PLAYED | NEW_CUP_HOME_FIRST},
    {"new_den_super", 2001, 0, 2, {{1, ET_PENS, 7, 9, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_CUP_RU | NEW_CUP_HOME_FIRST},
    {"new_den_super", 2002, 0, 2, {{1, ET_PENS, 23, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_CUP_RU | NEW_CUP_HOME_FIRST},
    {"new_den_super", 2004, 0, 2, {{1, ET_PENS, 20, 6, 0, 0}}, {0, 0}, NEW_CUP_DOUBLE_CUP_RU | NEW_CUP_HOME_FIRST},
    {"new_ita_c2_super", 2005, 0, 3, {{1, ET_PENS, 21, 4, 1, 0}, {1, ET_PENS, 17, 4, 1, 0}}},
    {"new_ita_c2_super", 2006, 0, 3, {{1, ET_PENS, 27, 4, 1, 0}, {1, ET_PENS, 23, 4, 1, 0}}},
    {"new_ita_c2_super", 2007, 0, 3, {{1, ET_PENS, 18, 4, 1, 0}, {1, ET_PENS, 14, 4, 1, 0}}},
    {"new_ita_c2_super", 2008, 0, 3, {{1, ET_PENS, 4, 5, 1, 0}, {1, ET_PENS, 31, 4, 1, 0}}},
    {"new_ita_c2_super", 2009, 0, 3, {{1, ET_PENS, 26, 4, 1, 0}, {1, ET_PENS, 23, 4, 1, 0}}},
    {"new_ita_c2_super", 2010, 0, 3, {{1, ET_PENS, 28, 4, 1, 0}, {1, ET_PENS, 25, 4, 1, 0}}},
    {"new_ita_c2_super", 2011, 0, 2, {{2, ET_PENS, 13, 4, 1, 7}}, {0, 0}, NEW_CUP_HOME_FIRST | NEW_CUP_DRAW_LATE},
    {"new_ita_c2_super", 2012, 0, 2, {{2, ET_PENS, 19, 4, 1, 6}}, {0, 0}, NEW_CUP_HOME_FIRST | NEW_CUP_DRAW_LATE},
    {"new_ita_c2_super", 2013, 0, 2, {{2, ET_PENS, 11, 4, 1, 7}}, {0, 0}, NEW_CUP_HOME_FIRST | NEW_CUP_DRAW_LATE},
    {"new_arg_super", 2011, 0, 2, {{1, CUP_PENALTIES, 15, 1, 1, 0}}},
    {"new_arg_super", 2024, 0, 2, {{1, ET_PENS, 12, 3, 1, 0}}},
    {"new_arg_trofeo", 2018, 0, 2, {{1, CUP_PENALTIES, 1, 2, 1, 0}}},
    {"new_arg_trofeo", 2019, 0, -1, {{0}}},
    {"new_arg_trofeo", 2020, 0, 2, {{1, CUP_PENALTIES, 1, 2, 1, 0}}},
    {"new_arg_intl", 2021, 0, 2, {{1, ET_PENS, 29, 2, 1, 0}}},
};
#define NEW_CUP_COUNT ((int)(sizeof new_cups / sizeof new_cups[0]))

/* 0.7.4 slice 26: a cup of season_cup_forms.h as a new cup: its row's shift, clubs 0 (the form gives them) or -1 (not
 * played), and the year of its final. */
static const SeasonNewCup *form_cup(const char *file, int edition)
{
    static SeasonNewCup made[256];
    const CupFormRow *r = season_cup_form_row(file, edition);
    int i = r ? (int)(r - season_cup_form_rows) : -1;
    if (i < 0 || i >= 256) return NULL;
    SeasonNewCup *c = &made[i];
    if (!c->file) {
        const CupForm *f = r->form ? season_cup_form(file, edition) : NULL;
        c->from = r->from;
        c->row_shift = r->row_shift;
        c->clubs = f ? 0 : -1;
        if (f) {
            const CupFormStep *last = &f->step[f->steps - 1];
            c->round[0].legs = 1;
            c->round[0].day = last->day[last->days - 1].day;
            c->round[0].month = last->day[last->days - 1].month;
            c->round[0].year = last->day[last->days - 1].year;
        }
        c->file = r->file;
    }
    return c;
}

const SeasonNewCup *season_new_cup(const char *file, int edition)
{
    const SeasonNewCup *best = NULL;
    if (season_cup_form_is(file)) return form_cup(file, edition);
    for (int i = 0; file && i < NEW_CUP_COUNT; i++) {
        const SeasonNewCup *f = &new_cups[i];
        if (strcmp(f->file, file) || f->from > edition) continue;
        if (!best || f->from > best->from) best = f;
    }
    return best;
}

/* The row shift of an edition: its format's, or the first format's before the first. */
static int shift_of(const char *file, int edition)
{
    const SeasonNewCup *f = season_new_cup(file, edition);
    if (f) return f->row_shift;
    if (season_cup_form_is(file)) {
        for (int i = 0; i < season_cup_form_row_count; i++)
            if (!strcmp(season_cup_form_rows[i].file, file)) return season_cup_form_rows[i].row_shift;
    }
    for (int i = 0; i < NEW_CUP_COUNT; i++)
        if (!strcmp(new_cups[i].file, file)) return new_cups[i].row_shift;
    return 0;
}

int season_new_cup_row_edition(const char *file, int season)
{
    for (int e = season; e <= season + 1; e++)
        if (e - shift_of(file, e) == season) return e;
    return season;
}

int season_new_cup_held(const char *file, int edition)
{
    const SeasonRule *r = file ? row_of(file, edition - shift_of(file, edition)) : NULL;
    if (!r) return -1;
    if (r->clubs == SEASON_RULE_NOT_HELD || !strcmp(r->format, "not_held")) return 0;
    /* A row "cancelled" (the Turkish Super Cup of 2011/12) holds no edition either. */
    if (r->format_text && !strncmp(r->format_text, "cancelled", 9)) return 0;
    const SeasonNewCup *f = season_new_cup(file, edition);
    return f && f->clubs >= 0;
}

int season_super_two_pick(uint32_t a, uint32_t a_ru, uint32_t b, uint32_t b_ru, unsigned extra, uint32_t out[2])
{
    if (!a) return 0;
    if (b == a) {
        if (extra & NEW_CUP_DOUBLE_NOT_PLAYED) return 0;
        b = (extra & NEW_CUP_DOUBLE_CUP_RU) && b_ru && b_ru != a ? b_ru : a_ru;
    } else if (!b) {
        b = a_ru;
    }
    if (!b || b == a) return 0;
    out[0] = a, out[1] = b;
    return 2;
}

int season_new_cup_late(int day, int entry_day, int edition, int year, int held)
{
    return day == SEASON_NEW_CUP_LATE_DAY && entry_day != day && edition < year && held == 1;
}

const SeasonNewCup *season_new_cup_played(const char *file, int edition, int rules, int start)
{
    return season_new_cup(file, rules ? edition : season_new_cup_row_edition(file, start));
}

int season_new_cup_next(const char *file, int edition)
{
    int h = season_new_cup_held(file, edition);
    if (h < 0) return 0;
    if (h) return edition;
    int last = 0;
    for (int i = 0; i < season_rules_count(); i++) {
        const SeasonRule *r = season_rules_row(i);
        if (matches(r, file) && r->season > last) last = r->season;
    }
    for (int e = edition + 1; e <= last + 1; e++)
        if (season_new_cup_held(file, e) == 1) return e;
    return SEASON_CUPS_NEVER;
}

int season_new_cup_layout(int clubs, int *ties0, int *rounds)
{
    if (clubs < 2 || clubs > 32) return 0;
    int p = 1, n = 0;
    while (p * 2 <= clubs) p *= 2, n++;
    *rounds = clubs == p ? n : n + 1;
    *ties0 = clubs == p ? p / 2 : clubs - p;
    return 1;
}

int season_new_cup_round_code(int rounds, int r)
{
    int from_final = rounds - 1 - r;
    if (from_final == 0) return 150;
    if (from_final == 1) return 130;
    if (from_final == 2) return 120;
    return 10 * (r + 1);
}

/* ---- Group stages ----
 * The formats (rules table rows; the dates are the real weeks where the row gives them, else an inference):
 * - Scottish League Cup (sco.tsv) from 2016/17: 8 groups of 5 (the game's SPFL clubs not in Europe: the class holds
 *   42 clubs, so the groups are of 5 and 4), single round robin in July, 8 winners and the best runners-up join the
 *   European clubs in a last 16; single matches with extra time and penalties; the semi-finals in October and the
 *   final in late November (the final of 2016/17 was on 27 November). The row's bonus point for a penalty win after a
 *   draw needs a match engine change: a draw stays a draw (docs/research/2026-10-18-cups-more.md, section 4).
 * - EFL Trophy (eng.tsv) from 2016/17: 16 groups of 4 with the academy sides; the game holds no academy sides (Q336),
 *   so the class's own clubs (56 in a game of the October 2016 database) play 16 groups of 4 and 3 (August to
 *   November), the top 2 of each to a last 32; ties settled by penalties after 90 minutes, the final with extra
 *   time and penalties in April at Wembley.
 * - Turkish Cup (rus-tur.tsv): 2005/06 to 2010/11 groups of 5 after 2 rounds and 2014/15 to 2016/17 8 groups of 4
 *   after 3 rounds; the class (TurCup 0x8fc670) holds 64 clubs in 7 rounds (36, 28, 32 and 16 clubs; round 3 on 13
 *   December, round 4 on 17 January), so the groups come after its rounds 1 and 2 (32 clubs: 8 groups of 4, top 2
 *   to a last 16) for 2014/15 to 2016/17, and after its
 *   rounds 1 to 3 (16 clubs: 4 groups of 4, top 2 to the quarter-finals) for 2005/06 to 2010/11 and 2024/25 to
 *   2025/26 until 0.7.4 (slice 23: the cup engine plays those seasons with their real groups of 5, 6 and 8, rows in
 *   tools/seasons/cup_formats/tur.tsv, src/recomp_rt/win/season_cup_phases.c); 2012/13 and
 *   2013/14 2 groups of 4 after its rounds 1 to 4, top 2 to the semi-finals. Quarter-finals and semi-finals over two
 *   legs where the row says so.
 * - All-Ireland cup (item 145, wal-nir-irl.tsv, docs/research/2026-11-05-setanta-cup.md), home and away groups:
 *   - 2004/05 (Setanta Cup 2005): 2 groups of 3, the winners meet in the final (21 May 2005). Group days 15 and 28
 *     March, 11 and 25 April, 2 and 16 May 2005 (6 of the 10 real dates of the two groups). The draw kept the two
 *     league winners apart (one source): the pots by strength put them in the first pot. Draw date not found: 13
 *     December 2004, as the editions after it (inference).
 *   - 2005/06 to 2007/08: 2 groups of 4, two clubs of each league in each group (all four sources show it, the 2008
 *     rules say so), the top 2 to one-match semi-finals (winner v runner-up of the other group, the winner at home)
 *     with extra time and penalties, then the final. 2006: group days of group A, 20 February to 27 March, semi-finals
 *     10 April, final 22 April, draw 12 December 2005. 2007: 26 February to 16 April (6 of the 7 real days; the
 *     last of group 1 was on 17 April), semi-finals 23 April, final 12 May, draw 7 December 2006. 2008: the draw of
 *     17 January 2008 set three match days to mid-April and three in September, the semi-finals and the final in
 *     October (played 13 and 14 October and 1 November 2008). The game plays one edition a season: the season
 *     change of 2008 starts the cup's next season (with changing rules off a 2007 game plays an edition every
 *     season), so an edition cannot run on to the autumn. A gap: the days after 14 April and the knockout dates
 *     are an inference from 2007 (21 April, 28 April, 10 May).
 *   - 2009/10: 3 groups of 3, the 3 winners and the best runner-up to two-legged semi-finals (first legs 3 April 2010,
 *     14 days), final 15 May 2010. Group days of the draw's schedule (28 July 2009): 29 August, 19 September,
 *     3 October and 9 November 2009, 27 February and 13 March 2010. The pots by strength (the mix was 2+1 and 1+2;
 *     they keep the two champions apart, which the real draw did not: a gap, the draw rule is not found). */
/* 0.7.4 slice 24, the words after draw: pens, guests, regions, ko_regions, plain_order, bye_seeds. Sources (read
 * 2 December 2026): en.wikipedia.org, the season pages of the Scottish League Cup, the EFL Trophy and the National
 * League Cup; the EFL Trophy rules of 2025/26 (images.gc.eflservices.co.uk 4cbb6d70-57ee-11f0-93d9-a7065137c85a.pdf:
 * level clubs by goal difference, goals, wins; a group winner at home to a runner-up of another group). */
static const SeasonCupGroups group_formats[] = {
    {"sco_lge_cup", 2016, 8, 0, 1, 1, 1, 16, {{15, 6, 0}, {18, 6, 0}, {22, 6, 0}, {25, 6, 0}, {29, 6, 0}},
     {{1, ET_PENS, 26, 10, 0, 0}, {1, ET_PENS, 22, 9, 0, 0}, {1, ET_PENS, 20, 8, 0, 0}, {1, ET_PENS, 9, 7, 0, 0}},
     0, {0, 0, 0}, 1, 0, 1, 0, 1, 1},
    /* 2022/23 on: the groups are not regional ("this season the group stage was not regionalised"). */
    {"sco_lge_cup", 2022, 8, 0, 1, 1, 1, 16, {{9, 6, 0}, {12, 6, 0}, {16, 6, 0}, {19, 6, 0}, {23, 6, 0}},
     {{1, ET_PENS, 26, 10, 0, 0}, {1, ET_PENS, 22, 9, 0, 0}, {1, ET_PENS, 20, 8, 0, 0}, {1, ET_PENS, 9, 7, 0, 0}},
     0, {0, 0, 0}, 1, 0, 0, 0, 1, 1},
    /* The regional knockout rounds, by the sections of the season pages: the last 32 in 2016/17, the last 16 too from
     * 2017/18, the quarter-finals too from 2023/24. */
    {"eng_auto_cup", 2016, 16, 0, 1, 2, 0, 32, {{30, 7, 0}, {4, 9, 0}, {8, 10, 0}},
     {{1, ET_PENS, 2, 3, 1, 0}, {1, CUP_PENALTIES, 20, 1, 1, 0}, {1, CUP_PENALTIES, 23, 0, 1, 0},
      {1, CUP_PENALTIES, 9, 0, 1, 0}, {1, CUP_PENALTIES, 3, 11, 0, 0}},
     0, {0, 0, 0}, 1, 1, 1, 1, 1, 0},
    {"eng_auto_cup", 2017, 16, 0, 1, 2, 0, 32, {{30, 7, 0}, {4, 9, 0}, {8, 10, 0}},
     {{1, ET_PENS, 2, 3, 1, 0}, {1, CUP_PENALTIES, 20, 1, 1, 0}, {1, CUP_PENALTIES, 23, 0, 1, 0},
      {1, CUP_PENALTIES, 9, 0, 1, 0}, {1, CUP_PENALTIES, 3, 11, 0, 0}},
     0, {0, 0, 0}, 1, 1, 1, 2, 1, 0},
    {"eng_auto_cup", 2023, 16, 0, 1, 2, 0, 32, {{30, 7, 0}, {4, 9, 0}, {8, 10, 0}},
     {{1, ET_PENS, 2, 3, 1, 0}, {1, CUP_PENALTIES, 20, 1, 1, 0}, {1, CUP_PENALTIES, 23, 0, 1, 0},
      {1, CUP_PENALTIES, 9, 0, 1, 0}, {1, CUP_PENALTIES, 3, 11, 0, 0}},
     0, {0, 0, 0}, 1, 1, 1, 3, 1, 0},
    /* The National League Cup (C19): four groups of four National League clubs and four under-21 sides. The days are the
     * day of most matches of each match day and the rounds' days of the season pages; 2026/27 has no knockout days yet,
     * those of 2025/26 stand (inference). */
    {"new_conf_cup", 2024, 4, 0, 1, 2, 0, 8, {{1, 9, 0}, {5, 10, 0}, {3, 11, 0}, {21, 0, 1}},
     {{1, CUP_PENALTIES, 29, 3, 1, 0}, {1, CUP_PENALTIES, 1, 3, 1, 0}, {1, CUP_PENALTIES, 25, 1, 1, 0}},
     0, {19, 8, 0}, 1, 2, 0, 0, 1, 0},
    {"new_conf_cup", 2025, 4, 0, 1, 2, 0, 8, {{12, 7, 0}, {16, 8, 0}, {21, 9, 0}, {25, 10, 0}},
     {{1, CUP_PENALTIES, 17, 2, 1, 0}, {1, CUP_PENALTIES, 17, 1, 1, 0}, {1, CUP_PENALTIES, 27, 0, 1, 0}},
     0, {14, 6, 0}, 1, 2, 0, 0, 1, 0},
    {"new_conf_cup", 2026, 4, 0, 1, 2, 0, 8, {{18, 7, 0}, {8, 8, 0}, {13, 9, 0}, {3, 10, 0}},
     {{1, CUP_PENALTIES, 17, 2, 1, 0}, {1, CUP_PENALTIES, 17, 1, 1, 0}, {1, CUP_PENALTIES, 27, 0, 1, 0}},
     0, {5, 7, 0}, 1, 2, 0, 0, 1, 0},
    {"tur_cup", 2005, 0},   /* 0.7.4 slice 23: the cup engine plays the groups of 2005/06 to 2010/11 (tur.tsv) */
    {"tur_cup", 2011, 0},
    {"tur_cup", 2012, 2, 4, 2, 2, 0, 4, {{30, 0, 1}, {6, 1, 1}, {13, 1, 1}, {27, 1, 1}, {6, 2, 1}, {13, 2, 1}},
     {{1, ET_PENS, 22, 4, 1, 0}, {2, ET_PENS, 3, 3, 1, 14}}},
    {"tur_cup", 2014, 8, 2, 2, 2, 0, 16,
     {{2, 11, 0}, {16, 11, 0}, {6, 0, 1}, {13, 0, 1}, {20, 0, 1}, {27, 0, 1}},
     {{1, ET_PENS, 26, 4, 1, 0}, {2, ET_PENS, 1, 3, 1, 21}, {2, ET_PENS, 1, 2, 1, 7}, {2, ET_PENS, 3, 1, 1, 7}}},
    {"tur_cup", 2017, 0},
    {"tur_cup", 2024, 0},   /* 0.7.4 slice 23: the cup engine plays the groups of 2024/25 and 2025/26 (tur.tsv) */
    {"tur_cup", 2026, 0},
    {"new_all_ireland", 2004, 2, 0, 2, 1, 0, 2, {{15, 2, 1}, {28, 2, 1}, {11, 3, 1}, {25, 3, 1}, {2, 4, 1}, {16, 4, 1}},
     {{1, ET_PENS, 21, 4, 1, 0}}, 0, {13, 11, 0}},
    {"new_all_ireland", 2005, 2, 0, 2, 2, 0, 4, {{20, 1, 1}, {27, 1, 1}, {6, 2, 1}, {14, 2, 1}, {21, 2, 1}, {27, 2, 1}},
     {{1, ET_PENS, 22, 3, 1, 0}, {1, ET_PENS, 10, 3, 1, 0}}, 1, {12, 11, 0}},
    {"new_all_ireland", 2006, 2, 0, 2, 2, 0, 4, {{26, 1, 1}, {5, 2, 1}, {12, 2, 1}, {19, 2, 1}, {2, 3, 1}, {16, 3, 1}},
     {{1, ET_PENS, 12, 4, 1, 0}, {1, ET_PENS, 23, 3, 1, 0}}, 1, {7, 11, 0}},
    {"new_all_ireland", 2007, 2, 0, 2, 2, 0, 4, {{26, 1, 1}, {10, 2, 1}, {18, 2, 1}, {7, 3, 1}, {14, 3, 1}, {21, 3, 1}},
     {{1, ET_PENS, 10, 4, 1, 0}, {1, ET_PENS, 28, 3, 1, 0}}, 1, {17, 0, 1}},
    {"new_all_ireland", 2008, 0},
    {"new_all_ireland", 2009, 3, 0, 2, 1, 0, 4, {{29, 7, 0}, {19, 8, 0}, {3, 9, 0}, {9, 10, 0}, {27, 1, 1}, {13, 2, 1}},
     {{1, ET_PENS, 15, 4, 1, 0}, {2, ET_PENS, 3, 3, 1, 14}}, 0, {28, 6, 0}},
    {"new_all_ireland", 2010, 0},
    /* 0.7.4 slice 25: the Supercoppa di Lega di Seconda Divisione of 2005/06 to 2010/11, a triangular of the three
     * group winners, each pair once; ko_clubs 1: the group's first wins the cup. */
    {"new_ita_c2_super", 2005, 1, 0, 1, 1, 0, 1, {{14, 4, 1}, {17, 4, 1}, {21, 4, 1}}, {{0}}, 0, {12, 4, 1}},
    {"new_ita_c2_super", 2006, 1, 0, 1, 1, 0, 1, {{20, 4, 1}, {23, 4, 1}, {27, 4, 1}}, {{0}}, 0, {18, 4, 1}},
    {"new_ita_c2_super", 2007, 1, 0, 1, 1, 0, 1, {{11, 4, 1}, {14, 4, 1}, {18, 4, 1}}, {{0}}, 0, {9, 4, 1}},
    {"new_ita_c2_super", 2008, 1, 0, 1, 1, 0, 1, {{24, 4, 1}, {31, 4, 1}, {4, 5, 1}}, {{0}}, 0, {22, 4, 1}},
    {"new_ita_c2_super", 2009, 1, 0, 1, 1, 0, 1, {{16, 4, 1}, {23, 4, 1}, {26, 4, 1}}, {{0}}, 0, {14, 4, 1}},
    {"new_ita_c2_super", 2010, 1, 0, 1, 1, 0, 1, {{15, 4, 1}, {25, 4, 1}, {28, 4, 1}}, {{0}}, 0, {13, 4, 1}},
    {"new_ita_c2_super", 2011, 0},
    /* Test only (RECOMP_CUP_GROUPS_TEST=1, season_cup_groups.c): the League Cup with 16 groups of 5 and 6 and a last
     * 32, so a run with England alone plays the path of the Scottish League Cup (the same Cup base slots). */
    {"test_eng_cc_cup", 2001, 16, 0, 1, 2, 0, 32, {{13, 7, 0}, {27, 7, 0}, {10, 8, 0}, {24, 8, 0}, {8, 9, 0}},
     {{1, ET_PENS, 25, 1, 1, 0}, {1, ET_PENS, 21, 0, 1, 0}, {1, ET_PENS, 17, 11, 0, 0}, {1, ET_PENS, 26, 10, 0, 0},
      {1, ET_PENS, 29, 9, 0, 0}}},
};
#define GROUP_FORMAT_COUNT ((int)(sizeof group_formats / sizeof group_formats[0]))

const SeasonCupGroups *season_cup_groups(const char *file, int season)
{
    const SeasonCupGroups *best = NULL;
    for (int i = 0; file && i < GROUP_FORMAT_COUNT; i++) {
        const SeasonCupGroups *g = &group_formats[i];
        if (strcmp(g->file, file) || g->from > season) continue;
        if (!best || g->from > best->from) best = g;
    }
    return best && best->groups > 0 ? best : NULL;
}

/* season_cup_group_sizes and season_cup_group_days are in season_cups.c (0.7.4 slice 23: the cup engine's group
 * stages use them, and season_cups.c links in the host tests that have no rules table). */

/* ---- The academy sides of the EFL Trophy (0.7.4 slice 24, C18) ---- */

int season_academy_clubs(int season, const char *out[16])
{
    int year = 0, n = 0;
    for (int i = 0; i < season_academy_row_count; i++)
        if (season_academy_rows[i].season <= season && season_academy_rows[i].season > year)
            year = season_academy_rows[i].season;
    for (int i = 0; year && i < season_academy_row_count && n < 16; i++)
        if (season_academy_rows[i].season == year) out[n++] = season_academy_rows[i].club;
    return n == 16 ? 16 : 0;
}

/* The under-21 sides of the National League Cup (en.wikipedia.org, "2024-25 National League Cup", "2025-26 National League
 * Cup" and "2026-27 National League Cup", read 2 December 2026; Derby County took Reading's place in 2024/25). */
static const char *const nlc_sides[3][16] = {
    {"Blackburn Rovers", "Brighton & Hove Albion", "Derby County", "Fulham", "Leeds United", "Manchester United",
     "Middlesbrough", "Newcastle United", "Nottingham Forest", "Southampton", "Stoke City", "Sunderland",
     "Tottenham Hotspur", "West Bromwich Albion", "West Ham United", "Wolverhampton Wanderers"},
    {"Blackburn Rovers", "Brighton & Hove Albion", "Burnley", "Everton", "Fulham", "Leeds United", "Leicester City",
     "Manchester United", "Middlesbrough", "Newcastle United", "Nottingham Forest", "Southampton", "Sunderland",
     "West Bromwich Albion", "West Ham United", "Wolverhampton Wanderers"},
    {"Birmingham City", "Derby County", "Everton", "Fulham", "Ipswich Town", "Leeds United", "Leicester City",
     "Middlesbrough", "Newcastle United", "Norwich City", "Nottingham Forest", "Southampton", "Stoke City",
     "West Bromwich Albion", "West Ham United", "Wolverhampton Wanderers"},
};

int season_nlc_academy_clubs(int season, const char *out[16])
{
    if (season < 2024) return 0;
    for (int i = 0; i < 16; i++) out[i] = nlc_sides[season > 2026 ? 2 : season - 2024][i];
    return 16;
}

/* The letters of a name in small letters and single spaces, "fc", "afc" and "and" left out ("&" is no letter). */
static void academy_plain(const char *name, char *out, size_t size)
{
    size_t n = 0, word = 0;
    for (const char *p = name;; p++) {
        char c = *p >= 'A' && *p <= 'Z' ? (char)(*p + 32) : *p;
        int letter = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (letter && n + 2 < size) out[n++] = c;
        if (!letter && n > word) {
            if ((n - word == 2 && !memcmp(out + word, "fc", 2)) || (n - word == 3 && (!memcmp(out + word, "and", 3) || !memcmp(out + word, "afc", 3))))
                n = word;
            else
                out[n++] = ' ';
            word = n;
        }
        if (!*p || n + 2 >= size) break;
    }
    while (n && out[n - 1] == ' ') n--;
    out[n] = 0;
}

int season_academy_side(const char *name, const char *club)
{
    char a[96], b[96];
    academy_plain(name, a, sizeof a);
    academy_plain(club, b, sizeof b);
    size_t n = strlen(b);
    if (!n || strncmp(a, b, n) || a[n] != ' ') return 0;
    const char *t = a + n + 1;
    return !strcmp(t, "reserves") || !strcmp(t, "reserve") || !strcmp(t, "ii") || !strcmp(t, "b") ||
           (t[0] == 'u' && t[1] == '2' && t[2] >= '0' && t[2] <= '9' && !t[3]);
}
