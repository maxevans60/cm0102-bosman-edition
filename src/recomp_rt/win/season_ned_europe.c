/* The Eredivisie's European play-offs by season (0.7.4 item P26), on the European play-off shape (season_europe_po.h).
 *
 * Real life (the season pages of en.wikipedia.org "20xx-yy Eredivisie" and nl.wikipedia.org "Eredivisie 20xx/yy",
 * section play-offs; the KNVB rules of 1 August 2026, art. 2, for 2026/27):
 * - 2005/06 and 2006/07: places 2 to 5 played for a Champions League place (the losers took UEFA Cup places), 6 to 9
 *   for a UEFA Cup place, and 10 to 13 in two rounds for a final against the loser of the UEFA Cup final, for an
 *   Intertoto Cup place. All ties two legs. The cup winner (Ajax both years) played: no club was left out.
 * - 2007/08: places 2 to 5 for the Champions League place; the two losing semi-finalists played for a UEFA Cup place
 *   (Heerenveen beat NAC); places 6 to 10 less the cup winner (Feyenoord, 6th, not replaced) played two rounds, and their
 *   winner (NEC) met the loser of the semi-finalists' tie (NAC) for the last UEFA Cup place. Two legs.
 * - 2008/09 to 2018/19: four clubs below the direct European places for one Europa League place (6 to 9, 5 to 8 or
 *   4 to 7 by season), semi-finals best v 4th and 2nd v 3rd, two legs, the better placed club at home in the second leg;
 *   a cup winner among them does not play and the next club does (2016/17: 4, 6, 8 and 9 played). In 2008/09 the
 *   semi-finals and the final are best of three (season_best_of_three.h).
 * - 2019/20: abandoned, no play-off.
 * - 2020/21: as before, one match a round at the better placed club, for a Conference League place.
 * - 2021/22 and 2022/23: two legs.
 * - From 2023/24: one match a round. 2026/27 (KNVB): places 4 to 7, or 5 to 8 when the cup winner finishes 1st to 3rd;
 *   a cup winner 4th to 7th does not play and the 8th does.
 *
 * Lead decisions (0.7.4 slice 3):
 * - From 2008/09 the first entrant is the club after the direct league places of the coming access list (first 0), so
 *   the play-off decides the Netherlands' last league place in the game's own access list: the real rule of every
 *   season, while the real places (5 to 8 or 6 to 9) moved with the real coefficient rank.
 * - 2005/06 to 2007/08 keep the real places and ties, and their prizes (0.6.2 open item 306). The seeding of those
 *   years is the original's (no access list) and its counts come from the game's own rank, so the Netherlands takes its
 *   real rank in those seedings (real_rank): 7th in the ranking of 2005 and of 2006, 8th in that of 2007
 *   (kassiesa.net/uefa/data/method3/crank2005.html, crank2006.html, crank2007.html), which the access lists of 2006/07
 *   to 2008/09 use. Ranks 7 and 8 have two Champions League places (the champion in the group stage, the next club in
 *   the third qualifying round) and four UEFA Cup places, the cup winner's among
 *   them (en.wikipedia.org "2006-07 UEFA Champions League", "2006-07 UEFA Cup" and the pages of 2007/08 and 2008/09,
 *   section Distribution), the places that the brackets play for: in 2006/07 PSV and Ajax (Champions League), AZ,
 *   Feyenoord, Groningen and Heerenveen (UEFA Cup) and Twente (Intertoto Cup). The original's rank brackets give ranks
 *   7 and 8 the same counts (set_place_counts 0x903cc0: index 6 to 7 two and four).
 * - The order of the prizes (prize). In 2005/06 and 2006/07 the four clubs of 2 to 5 were sure of the UEFA Cup because
 *   both cup finalists were among the first five and the cup's ticket came to the play-offs, and the winner of 6 to 9
 *   had one ticket in any case (nl.wikipedia.org "Play-offs Nederlands voetbal 2006" and 2007). So the winner of 6 to 9
 *   ranks above the third loser of 2 to 5: with the ticket at a club outside, that loser has no UEFA Cup place (the order of the
 *   losers then is the table's, an inference) and the Intertoto place stays with the tie's winner (ticket_prize). The
 *   Netherlands had one Intertoto place (Twente 2006, Utrecht 2007, NAC 2008); the original gives two (0x903ed0). In 2007/08 the final's loser, the winner of the semi-final losers' tie
 *   and the winner of the last tie took the UEFA Cup places and the last tie's loser the Intertoto place.
 * - A fair play place that the original draws for the Netherlands does not go to the winner of the Intertoto tie
 *   (season_europe_po_fair_play, item 306).
 * - The final of each bracket: the better placed club has the second leg, or the one match, at home (en.wikipedia
 *   "2020-21 Eredivisie": "The team with the best seed will get the home advantage"; nl.wikipedia "Play-offs Nederlands
 *   voetbal 2007": Ajax 2nd v AZ 3rd, Groningen 8th v Utrecht 9th; en.wikipedia 2009-10 to 2018-19 and 2021-22). Away goals:
 *   tie_rules.tsv, hol_prm.
 * - 2007/08: the cup winner plays the Champions League bracket when it finishes 2nd to 5th (the research names the skip
 *   for places 6 to 10 only). */
#include "season_europe_po.h"

static SeasonEuropeBracket table4(int legs, int prize)
{
    return (SeasonEuropeBracket){4, legs, legs, !prize, {{SEASON_EUROPE_TABLE, 0}, {SEASON_EUROPE_TABLE, 0}}};
}

static void prize(SeasonEuropeForm *f, int what, int n)
{
    f->prize[f->prizes++] = (SeasonEuropeFrom){what, n};
}

static SeasonEuropeBracket tie(int legs, SeasonEuropeFrom a, SeasonEuropeFrom b)
{
    return (SeasonEuropeBracket){2, 0, legs, 0, {a, b}};
}

static int ned_europe_form(int season, SeasonEuropeForm *f)
{
    if (season < 2005 || season == 2019) return 0;
    *f = (SeasonEuropeForm){0};
    int legs = season <= 2018 || season == 2021 || season == 2022 ? 2 : 1;
    if (season <= 2007) f->real_rank = season == 2007 ? 8 : 7, f->intertoto = 1;
    if (season <= 2006) {
        f->brackets = 4;
        f->first = 2;
        f->b[0] = table4(2, 1);                         /* 2 to 5: the Champions League place */
        f->b[1] = table4(2, 1);                         /* 6 to 9: the UEFA Cup place */
        f->b[2] = table4(2, 0);                         /* 10 to 13: two rounds */
        f->b[3] = tie(2, (SeasonEuropeFrom){SEASON_EUROPE_WINNER, 2}, (SeasonEuropeFrom){SEASON_EUROPE_FINALIST, 1});
        prize(f, SEASON_EUROPE_WINNER, 0);                          /* Champions League */
        prize(f, SEASON_EUROPE_LOSERS, SEASON_EUROPE_LOSER(0, 0));  /* UEFA Cup */
        prize(f, SEASON_EUROPE_LOSERS, SEASON_EUROPE_LOSER(0, 1));
        prize(f, SEASON_EUROPE_WINNER, 1);
        prize(f, SEASON_EUROPE_LOSERS, SEASON_EUROPE_LOSER(0, 2));  /* with the ticket of a cup finalist of 1 to 5 */
        prize(f, SEASON_EUROPE_WINNER, 3);                          /* Intertoto Cup */
        f->ticket_prize = 4;
        return 1;
    }
    f->skip_cup_winner = 1;
    if (season == 2007) {
        f->brackets = 4;
        f->first = 2;
        f->b[0] = table4(2, 1);                         /* 2 to 5: the Champions League place, the cup winner too */
        f->b[0].cup_plays = 1;
        f->b[1] = table4(2, 0);                         /* 6 to 10 less the cup winner: two rounds */
        f->b[2] = tie(2, (SeasonEuropeFrom){SEASON_EUROPE_SEMI_LOSERS, 0}, (SeasonEuropeFrom){SEASON_EUROPE_TABLE, 0});
        f->b[3] = tie(2, (SeasonEuropeFrom){SEASON_EUROPE_WINNER, 1}, (SeasonEuropeFrom){SEASON_EUROPE_FINALIST, 2});
        prize(f, SEASON_EUROPE_WINNER, 0);                          /* Champions League */
        prize(f, SEASON_EUROPE_FINALIST, 0);                        /* UEFA Cup */
        prize(f, SEASON_EUROPE_WINNER, 2);
        prize(f, SEASON_EUROPE_WINNER, 3);
        prize(f, SEASON_EUROPE_FINALIST, 3);                        /* Intertoto Cup */
        return 1;
    }
    f->brackets = 1;
    f->first = 0;
    f->b[0] = table4(legs, 1);
    f->best_of_three = season == 2008;              /* rules table row hol-bel-93 */
    return 1;
}

SEASON_EUROPE_PO("hol_prm", ned_europe_form)
