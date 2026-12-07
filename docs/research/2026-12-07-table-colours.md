# League table colours (issue 230, 0.8.4)

Option `table_colours`, off by default, on the Graphics tab. Code: `src/recomp_rt/win/table_places.c` and
`table_places_zones.c`. The addresses below come from the translated code of `cm0102.exe` (3.9.68).

## The table tab of the competition screen

comp_screens_draw_league_table_tab 0x491380 builds the table. The league object is the frame's `[esp+0x121c]`. The
frame holds the view at `[esp+0x14]` (0 Overall, 1 Home, 2 Away, 0x491e66) and the rows that the area shows at the
byte `[esp+0x10]` (0x491b40, 0x491bce).

- Area. A table of 8 clubs or fewer (and `+0x3c` not 0, and not the class of `[0x9cf590]`) gets an area with one row
  per club, per line and for the heading (0x491b12..0x491b9e). Any other table gets a scrolling area of the rows
  that fit (0x491bab..0x491bce).
- Row loop 0x491e7b..0x49233f. Index ebx from 0, widget row edi.
- Lines, 0x491e82..0x491f18. Before row i the build makes one line when the first of these holds:
  `+0xbe` is 0, bit 1 of `+0xd9` is set and i is 1 (yellow `[0xaebdec]`); i is `+0xbe` (yellow); i is
  `+0xbe + +0xbf` (`[0xaebdd4]`); i is clubs less `+0xc0` less `+0xc1` (`[0xaebdd4]`); i is clubs less `+0xc1`
  (yellow). The line is a widget create 0x55f990 at 0x491f79 with the arguments (1, 0x70, 0, x2, 0, 0, edi, 0x6400,
  colour, 0 x 8, area), x2 0x30a, or 0x2f4 when the clubs are more than the rows shown. Then `inc edi`.
- Position cell. The index goes up (0x491fa4, 0x491fdc), then a cell button 0x8040a0 at 0x491fd5 (when `+0x3c` is
  not 0) or a label 0x804100 at 0x49200b, with style 0x30 and the background colour `[0xaebe04]` (argument 4) and
  the text colour `[0xae3184]`.
- Status letter, 0x492010..0x4920ae: C, P, R, Pl or Q from the row's status byte `+0x37` (strings 0x99c228,
  0x99c20c, 0x99c1f0, 0x99c1d4, 0x99c1b8).

`+0xbe`, `+0xbf`, `+0xc0` and `+0xc1` are the promotion, promotion play-off, relegation play-off and relegation
places. In a season game they come from the rules table row of the season (season_sizes_rules, see
`season_sizes.h`). The base game keeps the class's values.

## The original's European marks

League::update_positions_and_status 0x684cd0 marks the clubs that qualify for Europe (0x685388..0x68544c). It does so
for a league with no division above (`+0x1c` is -1) whose nation (comp record `+0x5d`) is not the id `[0x9cf45c]` and
whose continent (nation `+0x71`) is `[0x9cfa10]`. It asks UefaSeeding::get_nation_places 0x905c60 at 0x6853f5.
That function gives 1 and 1, then `+0xc` and `+0xd` of the last seeding entry whose `+4` is the nation
(0x905c6d..0x905ca2). Position p gets the Champions League when p is at most `+0xc`, and the UEFA Cup when p is at
most `+0xc + +0xd - 1` (the cup winner holds one UEFA Cup place).

## What the option shows

- In the Overall view only, the position cell of each row gets the colour of its zone. A top division in Europe has
  the Champions League (blue), Europa League or UEFA Cup (orange) and Conference League (teal) places. A lower
  division has the promotion (green) and promotion play-off (light green) places. Every division has the
  relegation play-off (amber) and relegation (red) places.
- A top division is tier 1 in the rules table row of the league's edition (`season_league_edition_row`), else a
  league with no division above.
- The European places are those of the next seeding, by the nation's rank and the access list of the rules table
  (`season_uefa_league_split`, from 2009/10 in a season game). Without an access list (the base game and the seasons
  before 2009/10) they are the original's marks above.
- A line comes where a European zone ends and the original draws none, made as the original's line, in light grey
  (the original uses yellow `[0xaebdec]` and orange `[0xaebdd4]`). A table of 8 clubs or fewer gets no new line,
  because its area has no free row.
- With the option off nothing runs.

## Limits

- The Europa League count leaves out the domestic cup's place, so the line marks the places that the league gives
  for certain. A cup winner that has a league place already passes its place down: the game gives it at the end of
  the season, the table does not show it.
- A calendar-year league in the months before the seeding of July shows the places of the coming seeding, which is
  the access list of the year before its own season ends.
- The places of other continents (Copa Libertadores, AFC Champions League) get no colour.
