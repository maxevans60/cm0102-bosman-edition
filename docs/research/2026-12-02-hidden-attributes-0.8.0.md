# Hidden attributes and no attribute masking, 0.8.0 slice 21 (issues 122, 41)

| Function | Address | What it does | What we change |
|---|---|---|---|
| staff_is_player_attribute_visible | 0x543280 | cdecl (viewer, staff, attribute): 1 when the viewer's screens show the attribute. Reads the masking switch [0x9cc270] and the fog map (0x5b02f0). Called by the squad list, compare and search helpers, the profile getter 0x543440, search filters. Not by the AI. | With RULE_NO_MASKING it gives 1 (no_masking.c). Off: original. |
| staff_get_player_attribute_for_viewer | 0x543440 | Shows 0xf9 ("-") when 0x543280 gives 0. | Nothing. |
| Finance::get_transfer_budget | 0x598800 | Reads [0x9cc270] and the fog map itself (0x5994a8). | Nothing, so no game decision changes. |
| staff_screens_draw_profile_tab | 0x87a510 | The profile table: 36 cells at 0xddf570, shared over three columns (groups.c). | With option hidden_attributes the runtime table has two pages. |

## Hidden attribute bytes
Player data (staff +0x61): Consistency +0x21, Dirtiness +0x25, Important Matches +0x2c, Injury Proneness +0x2d, Natural Fitness +0x34, Versatility +0x42, One On Ones +0x35 (relative to CA, 0x544380). Source: 2026-10-21-goalkeeper-attributes.md.
Staff record, eight personality bytes in the editor's field order (cm0102ed.exe strings staff_adaptability to staff_temperament): Adaptability +0x56, Ambition +0x57, Determination +0x58 (the getter 0x543540 reads +0x58, case 9), Loyalty +0x59, Pressure +0x5a, Professionalism +0x5b, Sportsmanship +0x5c, Temperament +0x5d. Cross-check: AWOL::daily_update 0x4190d0 reads +0x5b, +0x5d and +0x57. Second check, on the rows of 110 bytes of staff.dat in three databases: each byte is 0 to 20 and fits known characters (April 2015: Balotelli 5 14 10 5 10 6 6 4, Totti loyalty 20 and adaptability 7, Ibrahimovic temperament 3, Robben sportsmanship 6 and injury proneness 5). The player data bytes are 1 to 20 as they are too. The profile shows them as they are.

## Display (decision, recorded)
The table has no room in classic (two free cells), so the option adds a second page, the same in classic and widescreen. The last cell of the first column is free on both layouts and holds a button (cell button create 0x8040a0, id 0x60, colours of the page buttons at 0x87bea5). Page 1: Hidden (Consistency, Dirtiness, Important Matches, Injury Proneness, Natural Fitness, One On Ones, Versatility), Personality (Adaptability to Temperament, without Determination), and the third column of page 0. The tab's input 0x88b2f0 takes the button and returns -11, as its own page buttons do (0x88b4a1). The page stays until the next press. A value that the viewer cannot see stays "-" (0x543280 with numbers 32 and 33). The option turns the groups layout on for the profile.

## Issue 41 (check only)
Attribute groups since 0.4.0 (groups.c, groups_layout.c): Technical, Mental, Physical, and Goalkeeping for a goalkeeper, option attribute_groups, on by default. This covers the request. Close the issue with that note.

## Clean sheets (104)
| Function | Address | What it does | What we change |
|---|---|---|---|
| PlayerStats::record_match | 0x7c0d70 | Adds a match to the 32-byte records of each player. It keeps goals conceded and the opponents' goals as sums, so clean sheets cannot be derived. | At 0x7c118a a goalkeeper (rating 20) who starts and plays to the end (+0x30, +0x34 below 0) with no goal against gets one. |
| Lists of columns | 0xa84a90, 0xa84a9c | Field codes of a goalkeeper's two pages, read by 0x870700 and 0x885820. | The five reads of 0xa84a90 (page 1: 0x8757c8, 0x8758e6, 0x88688d, 0x886d8a, 0x886f88) get our list; page 2 (0xa84a9c) stays: CS (0x12) after Con, without the shots on target percentage (0x10). |
| player_stats_get_field_label, format_player_stat, format_record_field, format_totals_field | 0x7c1b20, 0x7c25b0, 0x7c2750, 0x7c3060 | Label, cell, history row, history total. | Code 0x12 is formatted as Con, then its number is replaced. |
| archive_player_stats, reset_player | 0x7c5fe0, 0x7c6650 | Records to the history; records of a retired player or of the new player in his place. | Our rows follow. |

Cup shoot-outs are not in the score bytes. A row of the history finds its count by season, club, category, appearances and minutes (player_log.h). Each row also has the appearances that were counted (u8, at most 255), so a row with 0 clean sheets is stored too. A row with fewer counted than played appearances (the option came on in the season), a row with no stored row, and a total with one of them show "-". reset_human_record 0x5fb810 drops the ratings of a manager slot, except from the constructor 0x5fb430, which runs at a load (0x82a9c0).

## Last scout rating (74)
| Function | Address | What it does | What we change |
|---|---|---|---|
| PLAYER_SEARCH::report_on_player | 0x7b62a0 | Makes the ability and potential stars (0 to 5), in the result entry +0x29 and +0x2a (0x819620, 0x8196e0) and in the report +0x5c and +0x5d. The entries go with the search. | At 0x7b69d5 the runtime keeps them per human manager and player. |
| Profile build | 0x870700 | At 0x874ff7 the Born line is complete. | The rating is put at its end. |

Both are kept in the save part bosman_player_log.dat (layout: player_log.h), written only when it has a row. With both options off, no row is made. A game with rows keeps them when the options are off.
