# Format shapes, the format table and the format-row check (0.7.4 slice 1)

Spec: `docs/specs/2026-12-01-release-0.7.4-spec.md`, slice 1, decisions L4 to L6, L17 and L18.

The rules table is the source of every format (L4). Each format row gets a shape key. The game writes the shape key that it built for each competition and season, and the format-row check compares the two. This note is the interface that the shape slices (2 to 6) and the nation and cup slices build on.

## Shape keys

A key is one structure word, then pieces in name order, each a word or `word:N`. `src/recomp_rt/win/season_shape.h` holds the same list.

| Word | Kind | Meaning | Owner |
|---|---|---|---|
| `table` | structure | one table (a league) | |
| `split:A+B[+C]` | structure | the table splits into sections of A, B (and C) clubs | split engine (0.7.2) |
| `stages` | structure | a season of two or more stages or tournaments (Apertura and Clausura) | |
| `zones` | structure | zones of one division | |
| `groups` | structure | groups of one division | |
| `cup` | structure | a cup | |
| `comp` | structure | another competition (continental, international) | |
| `ladder:N` | piece | a promotion play-off of N clubs of the division | slice 2 |
| `playout:N` | piece | a relegation play-off or play-out of N clubs of the division | slice 2 |
| `europe:N` | piece | a play-off of N clubs for a continental place | slice 3 |
| `group:N` | piece | a play-off group of N clubs after the season | slice 4 |
| `final:N` | piece | a final or play-off of N stage or zone winners | slice 4 |
| `title:N` | piece | a title play-off or finals series of N clubs | slice 4 |
| `form:<text>` | piece | the ties of a play-off: clubs, legs, grounds, level rule (below) | slice 19b |
| `tiebreak` | piece | a match between clubs level on points | |
| `transition` | piece | a season of another length when the calendar moves | slice 6 |
| `rounds:N` | piece | a cup of N rounds by season | slice 5 |
| `cupgroups:N` | piece | a cup with a group stage of N groups | slice 5 |

The table side has three more structure words. `gap` is a split text that the encoder cannot read, and it matches any game structure. `not_held` and `not_played` are rows that the game must not hold. The rules report checks those (no_row, not_held, idle), so the format-row check leaves them out. `new` is an item with no row in the rules table yet, such as a cup that the game does not hold (O01 to O14).

## The table's key

`tools/seasons/make_format_table.py` gives each format row its key. A format row is every row of the rules table except the nation rules rows and the rows with no competition (comp_file `n/a`).

- A league row (a numbered tier and a league file of `tools/seasons/encode_leagues.py`) takes its structure from the encoded split: `-` is `table`, `after N: A+B, ...` is `split:A+B`, and `stages`, `zones`, `groups` and `gap` stay. The encoded play-off places give `ladder:N` (po_up) and `playout:N` (po_down). po_other gives `title`, `europe` and `tiebreak`. A row of the calendar `transition` gets the piece `transition`.
- A play-off text that the encoder reads only in part (po_status not ok) gives `ladder` or `playout` with no count. The check then compares only that the division has such places, as the rules report does.
- A play-off or play-out that only the up or down text names ("3: last direct + two play-out losers") gives `ladder` or `playout` with no count. In a split season a section of the split plays it, so the text adds nothing there.
- A play-off text that the encoder cannot read (po_status gap), or a row whose play-off text (or both its up and down texts) is unknown, gives the piece `unread`: the check compares no play-off piece of that row. A future row with unknown texts plays on the rules of an earlier row (Q248). An unknown split text gives the structure `gap`.
- A cup row (tier cup or super cup) is `cup`. Any other row is `comp`.
- A row that is not held is `not_held`. A row whose notes say "not played in the game" (Q336) is `not_played`.

The table's pieces of po_other have no count, except `group:N`, which takes the count of the ladder places it replaces (slice 4, below). A table piece with no count matches the game's piece of that word with any count.

## The game's key

At each start and end of the rules report (`RECOMP_RULES_REPORT`, `season_report.c`), the report writes one line per competition object:

    format <season> <phase> <slot> <file> <edition year> <key>

The end line also goes to the game's log (stderr) as `recomp: format 2026/27 eng_first (<name>): table ladder:4`.

With no note, the game reads the key from the object:

- A league gives `table`, or `split:A+B` while `season_split_of` plays a split. The Scottish Premier keeps the original's own split (`season_split.h`, D7) and gives `split:6+6`.
- Its promotion play-off places (+0xbf) give `ladder:N` and its relegation play-off places (+0xc0) give `playout:N`, after `season_arg_report_places`.
- A cup gives `cup`. Any other competition gives `comp`.

The check counts two or more objects of one file that hold the season's edition as `groups`, one object for each group (the Regionalliga, the CFA groups). Their `table` then matches a row of `groups`.

## The calls: one per shape

The code that sets up a shape calls one function of `season_shape.h` when it sets up a competition's edition. That is in set_up_rules or in a kind's rules step, not when the stage is drawn. The season argument is the start year of the rules row that the edition plays. For a league, that is `season_sizes_row_season(obj, file)`.

| Call | Gives |
|---|---|
| `season_shape_structure(comp, season, "stages")` | replaces the structure word (stages, zones, groups, split:A+B) |
| `season_shape_ladder(comp, season, clubs)` | `ladder:N`, in place of the places piece |
| `season_shape_playout(comp, season, clubs)` | `playout:N`, in place of the places piece |
| `season_shape_europe(comp, season, clubs)` | `europe:N` |
| `season_shape_group(comp, season, clubs)` | `group:N` |
| `season_shape_final(comp, season, clubs)` | `final:N` |
| `season_shape_title(comp, season, clubs)` | `title:N` |
| `season_shape_tiebreak(comp, season)` | `tiebreak` |
| `season_shape_form(comp, season, text)` | `form:<text>` (NULL drops the note) |
| `season_shape_transition(comp, season)` | `transition` |
| `season_shape_cup(comp, season, rounds, groups)` | `rounds:N` and, with groups, `cupgroups:N` (the cup engine calls it, see "The cup engine") |

A second call of one word for the same object and season replaces the first. The notes are kept only while the rules report runs, and they are not in the save. A save made while the report runs writes them to `<save>.shapes` by report slot, and its load reads them back (`season_shape_save`, `season_shape_load`; fault F120), so a leg that loads a checkpoint reports the pieces noted before the save. The sweep tools copy that file with the save (`soak_run.copy_save`). So the calls change no game state, and the base game and the same-save set do not see them.

Rules for the slices:

- The calls of 0.7.4 slice 1: the Dutch play-off (`season_ned_second.c`, the Eerste Divisie clubs of the play-off), the MLS play-off (`season_mls.c`, title), the Argentine Primera (`season_sizes_arg.c`, stages or zones, and the title knockouts or the final of the zone winners that `season_arg_stages.c` builds) and the Argentine second division in zones (`season_sizes_arg_second.c`).
- A shape slice (2 to 6) owns its words. It calls its function where its code sets up the shape, and it sets its proof items to done.
- A nation or cup slice calls a shape. It does not change one (build brief). When a shape needs a change, it tells the lead.
- A shape that the table cannot give yet (`rounds:N` of a cup needs the round table of slice 5) is added to the table side by the slice that brings it, in `make_format_table.py`, with the rows that it covers.

## The ladder and the play-out (slice 2)

Slice 2 owns `ladder:N` and `playout:N`. The code is `src/recomp_rt/win/season_ladder.c`, the interface `season_ladder.h`, and the forms are rows of `season_ladder_table.c`.

A ladder is a promotion play-off of 2 to 8 clubs in places in a row. The lower places play one-match preliminary ties at the higher place. The higher places have byes to the semi-finals. The semi-finals have one or two legs, and the final is at a neutral ground, at the higher or the lower place, or over two legs. In each round seed i plays seed 2k - 1 - i. In a fixed bracket a preliminary winner takes the seed of the higher club of its tie: with 6 clubs (3rd to 8th) that is 5th v 8th and 6th v 7th, then the 3rd v the winner of 6th v 7th and the 4th v the winner of 5th v 8th. With re-seeding every club keeps its own place, so the 3rd plays the lowest place left (the Championship from 2026/27). A two-leg tie has its second leg at the higher place. A level tie goes to extra time and penalties (`LADDER_PENALTIES`), to the higher place with no extra time and no away goals (`LADDER_HIGHER_PLACE`), or to extra time and then the higher place (`LADDER_ET_HIGHER`). Two rules of points can apply. With the gap rule, the ladder is not held when the first club leads the second by more than N points, and the first club goes up. With the window rule, only the clubs within N points of the first club play (2 to the clubs of the row).

A play-out is a two-leg tie of the two places just above the direct relegation places. Its loser goes down, and the higher place stays on a level aggregate. It can have a gap rule too: when the higher place leads by more than N points, the lower place goes down with no tie. A two-leg round of the higher place's rule sets 0x800 in +0x0f and writes the list bytes +4 of both sides (apply_round_rules 0x521d60 reads them; with equal bytes the tie goes to penalties).

The rule of level points (slice 9b, Serie B from 2015/16): a two-leg final or play-out whose two clubs ended level on points goes to extra time and penalties, with no away goals. Two clubs apart on points keep the row's level rule. The game decides it at the draw of the final or the play-out, from the table's points.

One tie with the division above (slice 9b, Serie B 2003/04, item P08): a row can hold one club in place of a ladder. That club plays one tie of two legs with the play-off club of the division above, as the ties of `season_playoffs.c` (TIE_PAIRS) do, and the row can still hold a play-out. The division above gets its relegation play-off place (+0xc0 1) from `season_playoffs.c`. The tie waits for the division above to end its table and its own tie-break. Its winner is in the division above next season, and a tie that is not held moves no club. The game builds it only with the league sizes on, because Serie A grows from 18 to 20 clubs that season.

How a nation slice calls it:

1. Add one row to `season_ladder_rows` in `season_ladder_table.c`, on a line of its own. The row gives the file, the first and last season of the rules rows (0 for every later row), a part of the row's playoffs text, the clubs, the first place, the semi-final legs, the final (`LADDER_NEUTRAL`, `LADDER_AT_HIGHER`, `LADDER_AT_LOWER`, `LADDER_TWO_LEGS`), the level rule of the preliminary ties, semi-finals and final, the gap and window in points (0 for none), the direct relegation places below a play-out (0 for none), a part of the down text, the play-out gap (-1 for none), 1 for re-seeding or 0 for a fixed bracket, 1 for one tie with the division above in place of a ladder (clubs 1; the lower and upper files go in TIE_PAIRS of `season_playoffs.c` with the flag TIE_BY_LADDER, so that the code there gives only the upper place and leaves the lower division to the ladder), and 1 for the rule of level points. A rules row whose text no longer holds the part plays no ladder, so the format-row check shows a changed row.
2. A plain league (advance_stage 0x5a8f60, result 0x686940) needs nothing more. A class with its own play-off code needs two wraps, as `season_ladder.c` does for EngFirst and ItaSerB: its stage builder calls `season_ladder_build(obj)` and returns when it gives 1, and its result handler jumps to 0x576c50 when `season_ladder_to_english(obj, stage)` gives 1. Its vtable goes into `ladder_class` of `season_ladder.c`. That is a change of the shape, so tell the lead.
3. Set the item to done in the items file and run the format-row check over the nation.

The game sets the places at set_up_rules: +0xbe the places above the ladder, +0xbf its clubs (1 for one tie with the division above), and with a play-out +0xc0 2 and +0xc1 the direct places. It calls `season_shape_ladder` and `season_shape_playout` there. A ladder acts only when the division above relegates the direct places and one more, and one tie with the division above only when the rows of both divisions give it (po_up 1 below, po_down 1 above) and the league sizes are on. Otherwise the class keeps its own form, as the play-off of four does.

Item P12: slice 2 brought the Serie B play-out of 2004/05 to 2012/13 with P09, slice 9 the seasons from 2013/14, and slice 9b the play-out of 2003/04 with P08 (the 20th v the 21st of 24, not held over 5 points).

Limits: a ladder of two or more divisions is the cross play-off of `season_playoffs.c` (Scotland, J2), not this shape. The one tie with the division above is the only form between divisions in a ladder row.

## The European play-off shape (slice 3)

`src/recomp_rt/win/season_europe_po.h` plays a play-off of clubs of a league table whose winner takes a continental place in place of a promotion, and makes the note `europe:N` itself. A nation calls it with one line in its own file and gives a form for each season:

    static int my_form(int season, SeasonEuropeForm *f)
    {
        if (season < 2008) return 0;                    /* no play-off that season */
        *f = (SeasonEuropeForm){0};
        f->brackets = 2;                                /* 1 to 4 brackets: the table brackets first */
        f->b[0] = (SeasonEuropeBracket){4, 2, 1};       /* a table bracket: 4 clubs (or 2), semi-final legs, final legs */
        f->b[1] = (SeasonEuropeBracket){2, 0, 2, 0,     /* a later bracket of 2 clubs: the winner of bracket 0 v place 3 */
                  {{SEASON_EUROPE_WINNER, 0}, {SEASON_EUROPE_PLACE, 3}}};
        f->b[0].no_prize = 1;                           /* bracket 0's winner only goes on */
        f->first = 0;                                   /* 0: after the direct places, or a table place from 1 */
        f->skip_cup_winner = 1;                         /* the cup winner never plays: the next club does */
        return 1;
    }
    SEASON_EUROPE_PO("hol_prm", my_form)

The season is the start year of the rules row of the edition. A table bracket takes the next clubs of the final table in turn. A later bracket takes two clubs: the winner (`SEASON_EUROPE_WINNER`) or the final's loser (`SEASON_EUROPE_FINALIST`) of an earlier bracket, both losing semi-finalists of an earlier bracket (`SEASON_EUROPE_SEMI_LOSERS`), or a table place (`SEASON_EUROPE_PLACE`). The shape then does the rest:

- The rules step of each edition gives the league one stage slot per bracket and the note `europe:N`, N the clubs that play.
- On the day the table is complete, once this season's domestic cup final is played (at most 21 days), it draws one Cup_Stage per table bracket. Four clubs play semi-finals 1st v 4th and 2nd v 3rd and a final of the winners; the better placed club is at home in the second leg, or in one match, in every round (`season_europe_po_draw_round`). The away goals of two legs: `tie_rules.tsv`. Two clubs play one tie. Each later bracket is drawn once the brackets before it are complete.
- With `first` 0 the first entrant is the club after the nation's direct league places in the coming access list, by the rank that the seeding will give (`season_uefa_league_places`), so the play-off decides the nation's last league place. The cup winner of this season's final (`season_uefa_cup_final_clubs`) does not play with `skip_cup_winner`, and when it holds a league place it gives that place on to the next club, as the seeding does. The seasons whose seeding has no access list (to 2008/09) need a fixed `first`. Their place counts are the original's by rank (set_place_counts 0x903cc0 and the place functions 0x904210 and 0x904580 read the entry index as the rank), so a form gives `real_rank`, the nation's real association rank in that seeding: after roll_coefficients 0x903b50 the nation moves to that rank and the nations between move one place (`recomp: europe po: ... the seeding of Y ranks the nation R`), and the brackets play for the real counts (0.6.2 open item 306). Such a form also lists its `prize` clubs, the best prize first: they take the final places from `first` on, so each bracket gets its real competition (`ticket_prize`: the prize that stands back when the cup's place is with a club outside them), and `intertoto`, the nation's real Intertoto places. A fair play place that the original draws for that nation goes past the Intertoto winner (`season_europe_po_fair_play`).
- The winner of each bracket with a prize takes the final place (club +0x5f) of the bracket's best placed entrant before the European places, so the seeding gives the winner that club's place. The table keeps its order.
- The entry of the league waits for the brackets at the season change. A line after the seeding gives each winner's competition and entry code (`recomp: europe po: ... winner ...`).

Limits: the league must be a plain league with no stages of its own and no other play-off kind in that season. A split league qualifies (the split keeps no stage), so a bracket can take clubs of both sections from the final table, and a later bracket can bring in a club of the top section by its table place. The Belgian First Division keeps its own stages (`season_bel_playoffs.c`). A play-off group (Greece) is the group shape of slice 4. A club from another division needs a change of the shape: tell the lead.

The days between the legs (slice 11, approved shape change). Every two-leg round takes the gap of EngFirst's semi-finals (4 days, +0x22 of its round table, 0x572b20). A row can give its two-leg final another gap with the last field, `final_gap` (days from the first leg to the second; 0: 4). `season_ladder_leg_gap` gives the gap of each round, and `stage_days` writes it to +0x22 of the round. The Segunda's rows (P18) use it: 3 days to 2019/20 (4 in 2014/15), then 7, 8, 6, 7 and 6.

## The subgroups (slice 11)

`src/recomp_rt/win/season_subgroups.h`, pure part `season_subgroups_plan.c` (ctest `season_subgroups`), game part `season_subgroups.c`. The real form is the Segunda División B 2020/21 (S14).

A group of clubs plays its season in two phases in its one table. Phase 1: the clubs split into two subgroups, and each subgroup plays a round robin of its own. Phase 2: the clubs split into sections by their place in their subgroup, and in each section every club meets each club of the other subgroup, home and away. The clubs keep every point and goal of phase 1. The table keeps each subgroup together in phase 1 and each section together in phase 2. The group can be a league object or a League_Stage group of a tier (SpaSecondB's groups in slots 0 to 2, and the fifth of 2020/21 in slot 3).

How a nation calls it:

1. Add one row to `season_subgroups_rows` in `season_subgroups_plan.c`: the file, the first and last season of the rules rows, a part of the row's split text, the meetings of phase 1 and of phase 2, the count of sections, and the cuts (section k holds the subgroup places `cut[k-1] + 1` to `cut[k]`) and the base size (a subgroup of more clubs has that many more in its second section).
2. That is all for the matches: the wrap of `League::create_fixtures` 0x6835c0 gives phase 1 as a fixed list, and the wrap of `League::update_for_date` 0x6847c0 makes phase 2 on the first day that every club has played phase 1. Phase 1 takes the round table's days before the last ones, spread; phase 2 the last days. A club of the real season takes its real subgroup (`season_spa_groups_sub`). The other subgroup places come from the original's compare of the group deals (0x53fd40, the city's latitude), then the club id, so the same clubs always make the same subgroups.
3. The nation's code reads the outcome: `season_subgroups_section_of(group, club)` and the table order (`season_po_order`) give each club's section and place. It sets the statuses itself, and it sets the places +0xbe to +0xc1 of each group to 0 so that no place moves by itself. Spain: `season_spa_playoffs.c` (S14).
4. Set the item to done in the items file and run the format-row check over the nation. The table's key of such a row is the encoder's (S14's row is `gap`), so the check compares no structure.

The state: once phase 2 is made, the last byte of each row's position array holds 0x70 plus the club's section. The League save keeps the rows and their arrays, so the save format does not change. The table order (+0xa3) is set again after a load. `League::check_complete` takes each club's own count of matches (`rt_league_played_target`).

Limits: two subgroups; a round of the round table holds at most clubs / 2 matches (a club rests where its subgroup or section is odd); the round table needs as many days as both phases.

## The shapes of slice 4: group, final and title

Slice 4 owns `group:N`, `final:N` and `title:N`. Its proofs are P49 (the Greek promotion play-off group, 2009/10 to 2012/13) and S02 (the K League's two stages and championship, 2004 to 2006). The builders are in `src/recomp_rt/win/season_po_shapes.h`, the pure plans in `season_po_plan.h` (ctest `season_po_plan`).

The table side:

- `group:N`. A promotion play-off text with the words "promotion play-off group" (`encode_leagues.py` GROUP_PLAYOFF, `season_po_group_text`) gives po_other `group`, and `make_format_table.py` turns the row's `ladder:N` into `group:N`. Write a new row's text with those words. A relegation play-out group stays `playout:N` (a play-out of N clubs, whatever its form): the Greek play-out group of 2009/10 (P52, slice 14) is `table group:4 playout:4`.
- `title`. A championship, finals series or title play-off (po_other `title`) has no count on the table side, so the game's `title:N` of any N matches it.
- `final`. No row gives it yet. A slice that brings a final of stage or zone winners where the table says `title` keeps `title` (call `season_shape_title`). If a row must say `final`, the slice adds the words to `encode_leagues.py` and tells the lead.

The game side, for a nation slice:

| What the league plays | What to call |
|---|---|
| A promotion play-off group of the 4 places below the direct places, in a plain league (advance_stage 0x5a8f60, result 0x686940) | Nothing but the row's text: `season_playoffs.c` plays a row whose text has "promotion play-off group" as a group (two meetings, weekly from the table's end), notes `group:4`, and sends the winner up. Start points by season: a line in `divisors` of `season_po_plan.c`. |
| Any other group after the season (other places, other counts, a play-out group) | `season_po_group_make(league, index, clubs, n, start, &days)` (two meetings at the clubs' grounds), or `season_po_group_make_at(..., meetings, venue, &days)` for one meeting or a neutral venue (`SEASON_PO_VENUE_NEUTRAL`, slice 12b), in the league's advance_stage step, `season_po_order(stage, ...)` when it is complete, then the note: `season_shape_group` for a promotion group, `season_shape_playout` for a play-out group. |
| Stages with a table each, fed by the league's own matches | `season_po_table_make(league, index, name, matches)` at the first result of the stage, `season_po_table_add(league, match, index)` for each result. |
| A final or a knockout of 2 or 4 clubs after the stages | `season_po_knockout_make(league, index, clubs, n, semi_legs, final_legs, name)` (or `season_po_knockout_make_at(..., final_venue)` for a final at a neutral ground, or `season_po_knockout_make_rules(..., final_venue, away_off)` for a season whose tie rule has no away goals; the final is drawn the day after the semi-finals' last match, `season_po_knockout_round_days`, and `season_po_knockout_days` gives the total), `season_po_knockout_winners(stage, ...)`; the honours and the continental places with `season_po_rows_swap` and `season_po_final_places`. Note `season_shape_structure(..., "stages")` and `season_shape_title(league, season, n)`. |

`season_kor_stages.c` is the worked example of the last three rows (S02): the stage count +0x2c, the stage tables, the championship in the last slot, the result codes, the honours and the AFC places. Every builder puts its stage in the stage array before +0x30 counts it, so the save holds it.

## The form of a play-off (slice 19b: Japan, South Korea, the United States, Australia)

`title:N` and `ladder:4` pass on any ties of N clubs. The piece `form:<text>` holds the ties. The table side is `tools/seasons/play_off_forms.tsv` (file, first and last season, form, source), written from the sources and not from the game's code. A row of these leagues with no line there has no form piece. A form of `a|b` is a season whose ties depend on its table (the J1 championship stage has 3 to 5 clubs): the game notes all the forms that its plan can build, and the sets must be equal.

| League | The text |
|---|---|
| NSL and A-League, K League, J1 | `fin_plan_text` (`season_finals_plan.h`): each tie's sides, legs and ground |
| J2 | the places, the semi-final legs and level rule, the final's ground (`N` neutral, `H` higher place) and level rule (`season_ladder.c`) |
| MLS | `season_mls_form` (`season_mls_plan.h`): the counts, the legs of each round, `fixed` or `reseed`, `top` for one bracket, `pts` for points series, `n` for a neutral final |

The note is written at the set-up from the plan that the game builds its ties from (the end line of a calendar-year league comes before its play-off is drawn). A season whose finals are not played drops it, so the check fails.

Slice 14 adds the Greek and Croatian play-offs: `gre_prm` 2007 to 2016, `gre_second` 2009, 2013, 2014 and 2021 (`season_gre_po_plan.c`) and `cro_a2a` and `cro_a2b` 2001 to 2005 (`season_cro_po_plan.c`). The terms are in `2026-12-02-greece-croatia.md`.

## A split with fewer clubs (slice 19b, X20, L28)

A K League with fewer clubs than its row splits in the row's proportions (`season_split_share`), after the row's meetings of its clubs. The check accepts it only in a start, and with a club count, that the item's status names (`2001 start: 11 clubs, 2005 start: 13 clubs`). An accepted status no longer accepts another structure than the row's split: P54 accepts the missing play-off against K League 2, and not a missing split.

The level rules of slice 4's knockouts (`season_po_knockout_make_level`): extra time and penalties, the home side after 90 minutes of one match, or away goals and then the second leg's home side with no extra time. Away goals by season come from `tools/seasons/tie_rules.tsv` (slice 7), also for the rounds of these knockouts.

## The Serie C play-offs (slice 10, Italy only)

A shape that only Italy plays stays in Italy's files (L7): `season_ita_c_plan.c` (the forms and the ties, ctest `season_ita_c_plan`) and `season_ita_c_playoff.c` (the game). It calls no other shape and changes none. Items P13 to P16:

- 2013/14 (P13): each Serie C1 group plays its 2nd to 9th, one-match quarter-finals and two-leg semi-finals and final, extra time and penalties. Its note is `ladder:8`.
- 2014/15 and 2015/16 (P14): the 2nd and 3rd of the three groups and the two best 4th in one bracket of 8. The national play-off of 28 clubs from 2016/17 (P15): a group phase in each group, a national phase and a final four. Group A hosts one stage of all rounds and its clubs come from the three tables. Each group notes `ladder:N` with its places in it (3, or 9 for the 2nd to the 10th).
- 2018/19 (P16): the play-out winners of groups A and C play one tie of two legs in group C, and its loser goes down.

The places come from a call after set_up_rules (`season_ita_c_rules`), and the stages from the class's builder wrap (`season_divisions_ita.c`). In these seasons each group also builds its own play-out. The wraps are of the classes' result handler 0x654180 and of ItaSerC2a::advance_stage 0x653e00. `season_playoffs.c` has two hooks: the draw of a round, and the wait of the season change.

## The calendar move (slice 6)

L10: a league that moves its calendar plays one long season of the real length, then its new calendar, from the season change of the real year. The game derives the calendar from the start year, the rules table and the edition that the save holds. The save format does not change. The code is `src/recomp_rt/win/season_calendar_move.h` (pure: the table, the states and the dates) and `season_calendar_move_game.c` (the game).

A move is one row of `season_moves` in `season_calendar_move.c`:

| Field | Russia | Meaning |
|---|---|---|
| entry | 27 | the nation's league table entry (`0xb63d60` + entry x `0x48`) |
| files | `rus_prm`, `rus_first` | the leagues that move, the top league first (its start_new_season starts the others) |
| update day | 20 June | the entry's update day from the long season on |
| start, end | 1 July, 31 May | a season of edition Y runs from the start in Y to the end in Y + 1 |
| fold | 1 July | a class date before this day of Y moves 52 weeks on, into the spring of Y + 1 |
| long start | 1 March | the start of the long season in the entry |
| news | one sentence | the news of the change that starts the long season |

The rules table gives the long season: the first edition whose row (`season_league_edition_row` of the top league) has calendar `transition` and a real season that begins in the edition's year. Each edition is in one of three states (`season_move_state`):

- BEFORE: the class's calendar. Every edition before the long one, and every edition of a game with changing rules off that starts in the long season's year or before (Q232).
- LONG: the long season. The template holds the table's rounds, planned from the class's dates, then the rounds of the split's sections, planned from the class's dates before the fold, 52 weeks on, up to the end. The leagues note `transition` for each transition row of the edition and of the season before (the format-row check).
- AFTER: the new calendar, every edition after the long one and every edition of a game that starts after it. The template takes the class's dates with those before the fold 52 weeks on, and leaves out a date after the end.

The entry is written after each new game and load (the wrap of `key_nation_create_all_comps` 0x669180), after each start_new_season of the top league (the rule kind `season_kind_calendar_move`), and for the start date of a game whose main nation has moved (the wrap of `setup_set_game_start_date` 0x830520). A long season is not complete on the old update day, so `game_season_update_pass` 0x5d5ae0 does not start it (0x5d5ccb); the new update day starts the next edition when the long season is over. The leagues of a move must be grown classes (GROWN of `tools/recomp/league_sizes.py`): their templates come from the size engine (`season_sizes_schedule`).

The short kind (slice 22: Japan 2026, the MLS 2027). The transition season is a short one of the spring of year L, and the first season of the new calendar starts in the summer of L. Both are edition L. The rows are "L" (season L - 1, calendar `transition`) and "L/L+1" (season L). `season_league_edition_row` gives the first until the update day of L (the hook `season_league_set_move_row`). The summer change lowers the edition of each competition of the entry before its start_new_season adds 1 (`move_before`). The dates are weekly with a winter break (`season_move_weekly_days`), not the class's. A short season whose last match is late changes up to 28 days later. The two regions and the ties of Japan 2026 are `season_jap_vision.c`. Argentina needs the short kind for the second edition 2016 and is not built.

## The items and the statuses

`docs/research/2026-12-01-format-items.tsv` holds the 145 in-scope items of the item list of 19 November 2026 (L1, O15 to O30 left out), and the items X01 on that the format-row check found (lead decision of slice 1): a real format that the game does not show in its key, given to the nation slice, with the shape slice that it needs. X10 and X11 are the seasons of 2019/20 that the pandemic cut short. Columns: item, slice, status, comp_files, seasons, competition. An item covers the rows of its files in its seasons. `bra_reg_*` is a file prefix. `new (X)` names the rows of comp_file `new` whose comp is X, or whose nation and comp are X. An item with no row is a format row of its own, with the shape `new`.

| Status | The check |
|---|---|
| `open` | lists the row with its item and slice, and does not fail on it. The release fails while any row is open (L6). |
| `accepted: outside the game: <division>` | L5: accepts a difference, and lists it. |
| `done` | compares the row as any other. |

A row that no item covers has the status `check`: it must match. A slice that brings an item sets its status in the items file. The format table itself is not a file of the repo: the tool makes it from the rules table and the items file (`--out`), so slices of different nations do not touch one file.

## Running the check

Every start, every nation, every extra division, to 2027/28, four games at once:

    python3 tests/seasons/rules_report_check.py --run build/cm0102_recomp <game folder> --formats \
        --starts all --nations all --keep run-logs/<slice>/formats

`--starts all` is 2001, 2010, 2016 and 2025. With `--nations all` the run takes all six extra divisions unless `--extra` names others. The keep folder must be new. `--release` also fails on every open row (L6): the release slice runs it, a build slice does not.

A slice runs it over its own nations. `--nations` picks the leagues of the run and is also the nation filter of the check (`--format-nations` sets the filter alone). For example, slice 13:

    python3 tests/seasons/rules_report_check.py --run build/cm0102_recomp <game folder> --formats \
        --starts all --nations holland,belgium --keep run-logs/0.7.4-s13/formats

Each start writes `<keep>/<year>.log` with a summary line, `FAIL` lines and one `OPEN` line per open item. A report of an earlier run can be checked again with `rules_report_check.py <report.tsv> --formats [--last 2027] [--format-nations Holland]`. `--edit-shape <row id>=<shape>` gives one row another shape, to show that a wrong row fails. `make_format_table.py --open --slice 13` lists the open rows of a slice. The check runs with changing rules on.

The ctests `season_format_table` and `season_format_check` read the table and test the check on a report made in the test.

## The cup engine (slice 5, L8, issue 142)

A cup plays its real rounds by season through one engine: `src/recomp_rt/win/season_cup_engine.c`, on the rows of the cup table (`tools/seasons/cup_formats/<nation>.tsv`, made into `season_cups_table.c` by `make_cups_table.py`). A cup with no engine row for a season keeps its class form, and its `cup` line in the rules report keeps the class's rounds.

### The row

A nation file has the columns `file`, `season`, `rounds`, `types`, `entry`, `sentence`, and since slice 23 may have `groups` before `sentence` (see "Group stages" below). A file without `entry` (the 0.6.0 form) holds type rows only.

| Column | Type row (0.6.0) | Engine row (0.7.4) |
|---|---|---|
| `file` | the class file (`bel_fa_cup`) | the same |
| `season` | the first season of the format (2012 for 2012/13); the latest row that is not later than a season holds it | the same |
| `rounds` | the class's round count | the rounds of the season, 2 to 16 |
| `types` | one word for each round: `.`, `E`, `P`, `R`, `RP`, `L`, `LN`, `LP`, `LH` | the same; `.` keeps the class round that the engine round copies |
| `entry` | `-` | one number for each round: the new clubs of that round |
| `sentence` | the news sentence | the same |

An engine row is a knockout: round r holds the winners of round r - 1 and `entry[r]` new clubs, every round holds an even number of clubs and the last round 2. The sum is the entrant count. Example, the Coppa Italia from 2008/09 (78 clubs, Serie C and D in round 1, Serie B in round 2, twelve Serie A clubs in round 3 and the top eight in the round of 16):

    ita_cup	2008	8	E E E E E E L E	36 22 12 0 8 0 0 0	The Coppa Italia now has 78 clubs, ...

The rows of slice 5 and where each number comes from: `2026-12-02-cup-engine-rows.md`. A slice that adds engine rows writes the same kind of table (rules rows, text, rounds, entry, and which split is an inference).

`make_cups_table.py` stops on a row that is not a knockout, a class that the engine cannot build, a row of group stages that the engine cannot play, or a group spec that does not match the `G` words of `types`. Golden goal, away goals and benches are not in these rows: they come from `tools/seasons/tie_rules.tsv` (slice 7), which acts on every round that the engine builds. The tie rules of a round of `types` that slice 7 changes are slice 7's.

### What the engine builds

- The template is the class's own round table: `create_round_table` of a Cup class, or `create_schedule` of the knockout stage of ItaCup (stage 7) and HolCup (stage 0x13). Engine round r copies the class round at the same distance from the final (`season_cup_engine_source`), so the final keeps the class's final record (venue, prize money). A round before the class's first copies its first.
- Dates: the class's dates. Each extra round goes into the largest gap between two rounds before the quarter-finals, in whole weeks (the weekday stays). When that does not fit (slice 23: a gap of one or two weeks after a two-leg round, GreCup), every extra round goes a week apart before the class's first round instead. A row that does not fit the class's dates either way is not applied, with a log line (`recomp: cup engine: ... not applied`), and the class form plays.
- Round codes: 150 the final, 130 and 120 the semi-finals and quarter-finals, 10, 20, ... the rounds before them ("First Round" ...). No round of an engine table keeps the fixed-bracket bit 0x200: every round is drawn.
- Clubs: the weakest clubs play the first round. A Cup class took the class's entrant count in slice 5 (`BelFaCup::collect_entrants` 0x41d8d0 fills 112 places); since slice 23 its list follows the row as the League classes' does, and the engine sorts it before `Cup::map_fixture_tree` 0x518790. ItaCup and HolCup take the row's count: the class's list, less its weakest, or more clubs of the nation with 15 players or more, the highest division first. With too few clubs the first round is smaller (`season_cup_engine_fit`).
- ItaCup and HolCup in an engine season play no group stage: the knockout is a Cup_Stage of stage 0 in stage slot 0 and the class's knockout slot, and the object's own group has no club. The class's functions with a stage argument read stage 0 as the knockout, and the Schedule tab reads the knockout's rounds. The evidence and the save are in the head comment of `season_cup_engine.c`.

### The call

The engine notes the shape when it builds a season: `season_shape_cup(comp, edition year, rounds, 0)`. The table side (`make_format_table.py`, `cup_shape`) gives a cup row `cup rounds:N` when an engine row holds its season, and `cup` otherwise. So a cup row and the game agree only when the engine built the row's rounds.

### Group stages: the phases (slice 23)

A row whose `types` hold a `G` is a cup of phases (`src/recomp_rt/win/season_cup_phases.c`; the part that reads no game memory is `season_cup_phases` in `season_cups.c`). The row has a seventh column, `groups`: `-`, or one spec for each `G`, separated by `;`. A spec is named words, so a later slice adds a word, not a column:

| Word | Meaning |
|---|---|
| `g=N` | the groups (1 to 32) |
| `m=1` or `m=2` | a single round robin, or home and away |
| `p=N` | the clubs of each group that go through |
| `x=N` | the best clubs of the next place that go through (points a match, goal difference, goals; default 0) |
| `pass=1` | the winners of the knockout before the groups skip them and join the knockout after them (default 0) |

The words of `types` and `entry` are read in order as phases: one or more knockout rounds, a group stage, and so on, the last a knockout that ends in the final.

- A knockout round takes `entry` new clubs besides the winners of the round before it, as in a knockout row.
- A `G` draws the winners of the knockout before it (none with `pass=1`) and its own `entry` new clubs into `g` groups of 2 to 10 clubs, at most 10 match days. Its qualifiers: `g` times `p`, plus `x`.
- The first round after a `G` holds `entry` clubs of a pool: the qualifiers, the passed winners and the byes of the entrant list. The later rounds of that knockout take `entry` more of the pool. The best of the pool go to the latest round: the byes (the strongest clubs), then the qualifiers by place and score, then the passed winners. So `entry` of the knockout after a `G` sums to the qualifiers, the passed winners and the byes.
- The entrant list holds the clubs in the order in which they enter, the weakest first: the first knockout's clubs, then for each `G` its new clubs and the byes of the knockout after it. Its count is the sum of the new clubs of the list (`season_cup_engine_entrants`).

Example, the Russian Cup of 2020/21: three qualifying rounds, ten groups of three, the winners and six Premier League clubs to the last 16.

    rus_cup	2020	8	P P P G P P P P	8 12 32 10 16 0 0 0	g=10 m=1 p=1	The Russian Cup now has a group round: ...

The rounds hold 8, 4 + 12 = 16 and 8 + 32 = 40 clubs; the groups 20 + 10 = 30 clubs; the last 16 the 10 winners and 6 byes. The entrant list holds 8 + 12 + 32 + 10 + 6 = 68 clubs.

What the engine builds:

- A Cup class: its own round table is the first knockout (the rounds before the first `G`); a row that starts with a `G` gets an own table of one round that never plays. The later phases are stage objects (`+0xc`, `+0x2c`, `+0x30`): a knockout one Cup_Stage, a group stage one League_Stage a group. Slot 10 of the cup (`season_cup_groups_advance`) builds the next phase when the one before is complete.
- A League class (ItaCCup, GreCup): every phase is a stage; the class's `advance_stage` (its wrap) builds the next phase. The class's functions with a stage argument read a knockout stage as the class's knockout slot.
- The dates: the class's table, planned for all phases at once: each knockout round and each match day of a group stage a week from the next (`season_cup_phase_when`). A phase built after its first draw or match day (a match put back) moves on by whole weeks.
- The entrant list follows the row for every Cup class (X17, C12): the class's clubs and, when the row holds more, the nation's other clubs with a squad of 15 or more, the highest division first. With too few clubs the first round of the first knockout is smaller (two fewer in round 1 and one more in round 2, as `season_cup_engine_fit`); a row whose first knockout cannot shrink is not applied, with a log line.
- The log: `recomp: cup engine: <file> <season>: N phases, K knockout rounds and G groups, C clubs (the row: R)` at the set-up, then a line for each phase and each group.

### The call of a row with groups

The engine notes `season_shape_cup(comp, edition year, knockout rounds, groups)` at the set-up of the season. The table side gives such a row `cup rounds:N cupgroups:G`: `N` the knockout rounds (the words less the `G`), `G` the groups of all its group stages.

### For slices 23 to 29

- A national cup of a class that the engine builds (`ENGINE_COUNT` in `make_cups_table.py`): add engine rows to the nation's file and set the item to done. When the real entrants need clubs of divisions that the game does not hold, the item is "accepted: outside the game: <divisions>" (L5; C02 and C04): the rounds and groups are still compared.
- Another Cup class: its `create_round_table` needs the wrap of slice 21 (`season_kind_cups.c` calls `season_cup_engine_table` for an engine row, and `season_cup_phases_end` at the set-up of a season with no phases) and a line in `ENGINE_COUNT`. Its slot 10 is `Cup`'s (`0x5a8f60`, wrapped in `season_uefa_cup.c`) for every class of the table so far; a class with its own slot 10 needs its wrap to call `season_cup_groups_advance`.
- Another League class: a line in `league_cups` (`season_cup_engine.c`: vtable, knockout slot, stage count, own table bytes) and the wraps of its own first group, group stage, `advance_stage`, fate news, staff records, club progress, honours, schedule and constructor (ItaCCup and GreCup are the model).
- A season with groups of the 0.6.0 group code (`season_cup_groups.c`, the rows in `season_cups_more.c`) notes no shape. Slice 23 moved the Turkish Cup's group seasons of 2005/06 to 2010/11 and 2024/25 to 2025/26 to the engine; 2012/13 to 2016/17 stay on the 0.6.0 code (C10, its count accepted).

### What slice 24 adds (lead, 2 December 2026)

Each is a new word of the `groups` spec or of a new column of named words, read by `season_cup_phases` and the game part, with no new shape:

- A level group match goes to penalties and the winner gets a bonus point (EFL Trophy, C17; the Russian Cup of 2020/21 and 2021/22 too): a word such as `pens=1`. The game part needs the group's League_Stage to play a level match to penalties and its table to count 2 and 1 points: the League_Stage takes the points of a win and a draw as arguments (3 and 1 in `build_groups`), so a bonus point needs a hook in the result of a group match (League::add_result 0x685d30, which slice 5's comment cites) and the penalty flag on the group's fixtures.
- An entrant list with reserve or academy clubs (C18, C19; the "Reserves" club records of the databases from October 2017): a word of the row, for example `reserves=N`, that `season_cup_engine_more` reads to add the N strongest reserve clubs of the nation (today it adds only clubs of the cup's nation with 15 players, by division). The entrant count stays the sum of the row's new clubs.
- A league phase (one table, each club plays a set number of others, C21; the Greek Cup of 2025/26 and the Turkish Cup of 2024/25 and 2025/26 are played today as groups whose sizes give the real number of matches, or as full round robins): a `G` with a word such as `league=N`, one League_Stage of all its clubs with a round table of N match days and fixtures drawn from pots. League::create_fixtures 0x6835c0 makes a full round robin, so the follow-up must give the League_Stage its own fixture list (as the UEFA league phases of 0.7.2, `season_uefa_league.c`).

## Limits

- A row is compared only when the game holds an object of its edition. Whether the game holds a competition at all is the rules report's check (no_row, not_held, idle, not_in_game). The summary counts the rows that were not compared.
- With no note, the ladder and playout pieces of a league are the play-off places that the game set up (+0xbf, +0xc0), not a count of the clubs in the stage that it drew. A slice that builds a play-off calls its note when it builds, so its key says what was built.
- A cup row compares its rounds only in a season that an engine row holds (`rounds:N`, slice 5). Any other cup row is `cup` on both sides and passes on any rounds. A row with group stages gives `cupgroups:N` too (slice 23). The note is made when the season is set up, so the key does not show that every phase was played: `tests/seasons/cup_phases_run.py` and the log lines of the engine do.
- If the game keeps more than 4096 notes, or a key is longer than its line, the report writes a `formatlost` line and the check fails.

## The split tables (L18)

The rules table is one file per nation in `docs/research/rules-0.6.0/`: `eng.tsv`, `sco.tsv`, `ger.tsv`, `fra.tsv`, `ita.tsv`, `spa.tsv`, `por.tsv`, `bra.tsv`, `arg.tsv`, `usa.tsv`, `aus.tsv`, `jap.tsv`, `kor.tsv`, `den.tsv`, `swe.tsv`, `gre.tsv`, `pol.tsv`, `cro.tsv`, `hol.tsv`, `bel.tsv`, `nor.tsv`, `fin.tsv`, `rus.tsv`, `tur.tsv`, `wal.tsv`, `nir.tsv`, `irl.tsv`, and `nir-irl.tsv` for the All-Ireland cups. `continental.tsv` holds the continental and international competitions (the former `uefa.tsv`, `club-world.tsv`, `int-continental.tsv` and `int-world.tsv`).

Each row keeps its id of 0.7.3. The part of the id (`hol-bel` of `hol-bel-12`) is the row's group. `tools/seasons/make_rules.py` (GROUPS) puts the groups in the order of 0.7.3, so the encoded tables of the split files equal those of 0.7.3 byte for byte. A new row in a nation file takes the id part of that file's group. Text in older docs that names a former part (`gre-pol-cro.tsv`) means the files of its nations now.

The cup table is one file per nation in `tools/seasons/cup_formats/` (`eng.tsv` holds the cups of eng_ files). `make_cups_table.py` reads every file, so `season_cups_table.c` stays the same.

The club lists (`<part>-clubs.tsv`) keep their parts. `make_clubs.py` reads the rules rows by group.

### League phase and early byes (0.7.4 slice 24)

- `league=6`: the G is one table (g=1 m=1) of an even number of clubs, 12 to 40, in which each club plays six (`season_cup_league_draw`). It needs `pots=3` (three of each other pot) or `pots=4` (two of each other pot, one at home); the last pot is always away.
- `early=1`: in the knockout after the G the byes of the list enter before the group winners.
- `title=1`: the last word, one table of up to 14 clubs whose first wins the cup. No knockout.
- `up`, `uc`, `lp`: the `uc` strongest clubs in the first `up` groups (`p` go through), the rest in the others (`lp` go through, `x` the best of their next place). `low=1`: the byes after the groups are the weakest clubs. `pair=1`: the first round after the groups is the weaker half at home to the stronger half.
- `north=N`: a league phase in two sections, N clubs, the northernmost of each pot, and the rest. `pair=2`: as `pair=1` with the home side by chance.
- `regions` (a column): the first rounds of a knockout drawn within north and south (`season_cup_engine_drawn`).
- Group formats (`SeasonCupGroups`): `pens`, `guests`, `regions`, `ko_regions`, `plain_order`, `bye_seeds`.
- Rows and sources: `2026-12-02-cups-part2-rows.md`.

## The play-offs of Wales and the two Irelands (slice 18)

A shape of these nations' own (L7): `season_uk_po_plan.c` (the forms and their sources, ctest `season_uk_po_plan`) and `season_uk_po.c` (the game). Each tie is a knockout of two clubs (`season_finals_build`), one stage each.

- The European play-off of `wel_first` and `nir_prm`: 2 to 6 clubs. Their number comes from the league places of the coming access list, the club with the cup's place and the last place that plays (7th, 8th in Wales to 2012/13). From 2025/26 the Northern Irish League Cup winner goes to the final. `europe:N` and `form:` are noted when the ties are drawn.
- The ties of `ire_first` and `nir_first` with the division above (`ladder:N`) and the play-out of `ire_prm` (`playout:2`). Seed 1 of a tie form is the upper division's club, seed 2 the first play-off place.
- `play_off_forms.tsv`: a form of `1of:a|b` is a list of every form that the season's rules allow. The game notes the one that it plays, and the check asks that it is in the list.

### Byes and entrant rules (0.7.4 slice 23, third part)

- `entry`: a number N is N new clubs. -N is no new club and N winners of the round before with a bye to the round after it. Not in round 1, in the final or in two rounds in a row, and not in a row with groups. The rule of the original: `2026-12-02-cups-part1-rows.md`, "Byes".
- `who` (a column that a file may leave out): the clubs that enter, the strongest first, as words `N@L` and last `N@L+`. `2@1` is two clubs of the nation's top division by their last league place. `48@3+` is the 48 strongest of the third division and below that no earlier word took. A Cup class only. When a word finds too few clubs, the strongest clubs of the nation enter and a log line says so.
- The log line of an engine season ends with the ties of each round.

## Best-of-three ties (issue 303)

Real life: the Dutch promotion play-off of 2005/06 (all rounds) and 2006/07 to 2008/09 (second and third rounds), and the Eredivisie European play-off of 2008/09 (rules table rows hol-bel-54 to hol-bel-93). A third match comes when each club won one match or both were drawn. Goals over the two matches do not count. The ground of the third match goes by goal difference, then away goals. The rows also name penalties after the second match as the last rule for the ground; the game gives the first leg's home side the ground then (inference). The rows give the third-match rule for the promotion play-off; the European play-off uses the same rule (inference).

The original makes a third match by itself: the two-leg result 0x51f2f0 returns 4 for a level tie with no penalties, and process_fixture copies the second leg for a new match with the round's +0x11 flags (0x51ac80). A best-of-three round has +0x0f 0x4 and +0x11 0x3. For one win each the four leg scores of the tie (+0x14, +0x15, +0x1e, +0x1f) read 0 during the call. The copy swaps the sides unless the played second leg has flag 0x2000 (0x51ad97), which also puts the third match 4 days after it. Code: `season_ties_best_of_three.c`; pure part and ctest: `season_best_of_three`.

## Two hosts of the OFC qualifying of 2004 (issue 303)

Group 1 was played in Honiara and group 2 in Apia (https://rsssf.org/tables/04oc.html). The HostCountry table holds one host a year, so the edition's row names Samoa while the second group's fixtures are made (`season_nat_qual_group_host`).
