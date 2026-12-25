/* The Eredivisie's European play-offs by season (0.7.4 item P26), on the European play-off shape
 * (season_europe_po.h). */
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
