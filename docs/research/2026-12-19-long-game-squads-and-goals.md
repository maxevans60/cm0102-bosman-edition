# Small squads (issue 290) and the late goals dip (issue 289)

A second look on 19 December 2026. Neither issue is closed. No game code changed.

## Small squads (290)

### Where squads still shrink after F532

The data are the post-F532 long games in `run-logs/088-ai-transfers/runs/` (`f-e3`, England only, and `f-w2`, many countries) and a new England game from 2001 to 2007.

- England only: the four English leagues that the game plays stay full. No club there has fewer than 16 players in the saves checked (years 0, 5 and 15 of `f-e3`).
- Clubs of countries that are not selected lose players year by year. In `f-e3`, Ajax had 20 players in 2002, 8 after ten years and 4 after twenty. Feyenoord, Anderlecht, Juventus and Marseille ended with 0 or 1, with tens or hundreds of millions in the bank and no manager.
- Divisions below the played leagues shrink too. In `f-w2` the lower divisions of Sweden, Norway and Spain fell to a few players, many of those clubs in debt. The free agents rose from 2,647 to 9,637 while the number of players stayed near 73,800.
- A run with many countries (`f-w2`) also has small squads in some divisions that look played: Spanish B teams in the Segunda Division, and clubs of India and Thailand. The B teams are not explained.
- A matching run without the F532 fix (`w2-t6`) shows about the same numbers, so F532 is not involved.

A club that is relegated out of the leagues that the game plays joins the clubs of the second and third points. This matches the report of a relegated club with 3 players, but no save of the reporter proves it.

### What the computer does with those clubs

The daily loop at 0x5cdc97 includes them. It updates their shortlists (0x83a730) and calls `make_club_bids` 0x84a020, weekly or daily by reputation (nation byte +0x11c). A debug print of the shortlist of Ajax in the new England game showed state 1 (normal) for the whole run. Of its 15 player places, only a few got a target, and open places with a budget stayed without one for years. So the clubs are not frozen as in F532. `fill_shortlist_slot` 0x83f3a0 finds nobody for them.

### Not known

- Which test inside `fill_shortlist_slot` rejects the candidates, free agents included.
- Whether the original game does the same over twenty years. The same-save checks say that the port makes the same decisions, but no long run of the original was made.
- Why no club of those countries gets a new manager.

A fix needs either the answer to the first point or a new rule that signs players for small computer clubs. Such a rule changes game decisions, so it needs an option.

## Late goals dip (289)

Goals a match in the four English leagues, the four first-day-rule games of `run-logs/088-style-longgames2/`, all four together:

| Season | 2032 | 2033 | 2034 | 2035 | 2036 to 2039 | 2040 | 2041 | 2042 | 2043 | 2044 |
|---|---|---|---|---|---|---|---|---|---|---|
| Goals | 2.911 | 2.909 | 2.894 | 2.771 | 2.74 to 2.75 | 2.705 | 2.708 | 2.751 | 2.820 | 2.841 |

So in these games the dip starts in 2035/36, lasts about seven seasons and ends: by 2043/44 goals are back near 2.82. Earlier games without the option show the fall between the 2034 to 2036 and 2037 to 2039 groups (`run-logs/087-drift3/season_curve.txt`).

Ruled out in this look:

- A date limit in January 2038 (the 32-bit time limit). Goals by two-month bin show no step there.
- The referees' traits. The mean discipline and the other bytes of `officials.dat` stay the same from 2002 to 2050, and the referee set-up at 0x6e9470 reads no age.

The managers' style was ruled out on 17 December. The cause stays unknown. The next step is to compare the attributes of the first-team players of the four leagues between the 2032 to 2034 saves, the 2038 to 2040 saves and the 2044 to 2046 saves, because a dip that ends points to a generation of players.

One other observation, not followed up: in an England-only game most referees keep ageing, with a mean age of 82 by 2050.
