# Squad registration rules (issue 312)

Read on 19 December 2026. Rows R4 and U11 of `2026-10-16-season-change-points.md`.

## Premier League, 2010/11 on

- A named squad of at most 25, of whom at most 17 are not home-grown. A shortfall of home-grown players makes the squad smaller.
- Home-grown: registered with a club of the FA or the FA of Wales for three whole seasons or 36 months before the 21st birthday, or before the end of the season in which the player turns 21. Nationality does not count.
- Under-21 players (born on or after 1 January of the season's first year less 21) are unlimited and outside the 25.
- Sources: [Premier League](https://www.premierleague.com/en/news/4097471), [Sky Sports](https://www.skysports.com/football/news/5560131/home-grown-rule-introduced).

## UEFA club competitions

- Home-grown places in List A: 4 in 2006/07, 6 in 2007/08, 8 from 2008/09. Half of them are for club-trained players, so association-trained players fill at most half.
- Club-trained: three seasons or 36 months at the club between 15 and 21. Association-trained: the same at clubs of its association.
- A shortfall makes List A shorter.
- Sources: [UEFA](https://www.uefa.com/news/newsid=943393.html), [Wikipedia, foreign players in Germany](https://en.wikipedia.org/wiki/Foreign_football_players_in_Germany), [2008 regulations, art. 17](https://kassiesa.net/uefa/files/2008-uefa-cl-rules.pdf). The 2+2 and 3+3 split has one publisher ([UEFA](https://www.uefa.com/news-media/news/01a6-0f8466c4cb06-403d12d3b763-1000--homegrown-player-plans-revealed)).

## The original

- `process_euro_registration` 0x85a9b0 and `select_euro_registered_players` 0x85aae0 register up to 25 players with the mark 2 at staff +0x6d. 0x85b020 counts them. Players under 20 need no mark (0x5832f9).
- 0x8cf5e0 (staff, fixture) is the eligibility check of every match. 0 is eligible, 8 is not registered.
- There is no Premier League list.

## What the game models (`season_squads.c`)

- A season rule: the human and the computer clubs, never in the base game.
- The data is the career of each player (`PlayerStats::build_career_history` 0x7c3e40): one row a season and club.
- Home-grown: three seasons up to the season in which the player turns 21 at clubs of the association (England and Wales for the Premier League, the club's nation for UEFA). Where the career holds no season at a club outside it before that age, a national of the association counts too, because many careers start late in the data.
- Club-trained: three such seasons at the club.
- The list is made at registration points, at the end of the day (`game_season_update_pass` 0x5d5ae0): for the Premier League on 1 July and on the last day of each window of England's rules object (transfer manager [0xde1f54] +0x8ac, 12-byte window records); for UEFA when the marks change and in each new season. It is kept in the save, part `bosman_squads.dat`.
- A window that ends in June gives no point. Ages count from the season of the date, also when changing rules off keeps the rules of the start year.
- A news item goes to the club's manager alone (`News` send 0x785d40, the per-manager call of 0x786780). It has the form of the season news (type 0x300, `BOSN`): 0.8.11 stops with "news..cpp 4646" on an item of an unknown kind (run of 20 December 2026) and shows this one as season news.
- The game picks the list, the best by current ability, two goalkeepers (rating 15 or more) first.
- Before a summer window closes, a player who joins after the list was made may play. In a later window he takes a free place when there is one. Outside the windows he waits for the next point. A player who leaves frees his place.
- A human manager gets a news item with the players left out. The two "not registered" texts (0xa1743c, 0xa1773c) name the Premier League for a league match.
- The eligibility check reads the list and writes nothing. A club with fewer than 18 fit players, or two fit goalkeepers, who may play takes the best of the others for that match, so bans count for that match only.
- A computer club's UEFA pick gives free places to its home-grown players.
- National teams (the last two rows a nation of the club table, `club_is_national_team` 0x5409b0) have no lists.

## Not modelled

- The player does not choose the Premier League list.
- A player who signs in an open January window takes a free place at the end of that day, so he cannot play on the day he signs.
- UEFA List B with its two years at the club. The original's rule for players under 20 stays.
- Months: the data holds seasons only.
- The Europa Conference League has no registration, as before.
- Computer clubs do not buy players to fill home-grown places.
- The Super Cup has no home-grown test.

## Other leagues with such rules (not built)

One source each unless marked. Check them with the `league-research` skill before a build.

| Nation | From | Rule | Source |
|---|---|---|---|
| Italy | 2015/16 | 25 players over 21, 4 club-trained and 4 Italy-trained | [Il Post](https://www.ilpost.it/2015/07/22/regola-25-calciatori-serie-a/) |
| Germany | 2006/07 | 4, 6, then 8 locally trained | [Wikipedia](https://en.wikipedia.org/wiki/Foreign_football_players_in_Germany) |
| Spain | unknown | 25 first-team places | [cholismo-lab](https://cholismo-lab.com/en/columns/premier-league-squad-rules-homegrown) |
| Turkey | 2015/16 | 14 domestic and 14 foreign | [Daily Sabah](https://www.dailysabah.com/football/2015/01/06/limit-on-foreign-footballers-removed-in-turkey) |
| Russia | 2015/16, disputed | 25 with 10 foreigners | [Moscow Times](https://www.themoscowtimes.com/archive/russia-imposes-limit-to-number-of-foreign-players-in-football-premier-league) |
| Denmark | about 2009/10 | 25 with 8 home-grown, 4 from the club | [Tipsbladet](https://www.tipsbladet.dk/nyhed/sas-liga/dbu-kraever-hjemmeudviklede-spillere) |
| Belgium | 2011 | 8 home-grown in the squad | [Inside World Football](https://www.insideworldfootball.com/2021/10/19/eu-court-examine-homegrown-player-quotas-antwerp-complaint/) |
| England, lower divisions | 2009/10 | 4 home-grown in a match squad of 16 | [National Law Review](https://natlawreview.com/node/78993/printable/print) |
| Sweden | 2023 | at most 9 not home-grown in a match squad of 20 | [Wikipedia](https://en.wikipedia.org/wiki/Allsvenskan) |

Scotland has no limit. No French rule was found.
