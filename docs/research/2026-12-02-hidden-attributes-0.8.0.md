# Hidden attributes and no attribute masking, 0.8.0 slice 21 (issues 122, 41)

| Function | Address | What it does | What we change |
|---|---|---|---|
| staff_is_player_attribute_visible | 0x543280 | cdecl (viewer, staff, attribute): 1 when the viewer's screens show the attribute. Reads the masking switch [0x9cc270] and the fog map (0x5b02f0). Called by the squad list, compare and search helpers, the profile getter 0x543440, search filters. Not by the AI. | With RULE_NO_MASKING it gives 1 (no_masking.c). Off: original. |
| staff_get_player_attribute_for_viewer | 0x543440 | Shows 0xf9 ("-") when 0x543280 gives 0. | Nothing. |
| Finance::get_transfer_budget | 0x598800 | Reads [0x9cc270] and the fog map itself (0x5994a8). | Nothing, so no game decision changes. |
| staff_screens_draw_profile_tab | 0x87a510 | The profile table: 36 cells at 0xddf570, shared over three columns (groups.c). | With option hidden_attributes the runtime table has hidden cells in its free cells. |

## Hidden attribute bytes
Player data (staff +0x61): Consistency +0x21, Dirtiness +0x25, Important Matches +0x2c, Injury Proneness +0x2d, Natural Fitness +0x34, Versatility +0x42, One On Ones +0x35 (relative to CA, 0x544380). Source: 2026-10-21-goalkeeper-attributes.md.
Staff record, eight personality bytes in the editor's field order (cm0102ed.exe strings staff_adaptability to staff_temperament): Adaptability +0x56, Ambition +0x57, Determination +0x58 (the getter 0x543540 reads +0x58, case 9), Loyalty +0x59, Pressure +0x5a, Professionalism +0x5b, Sportsmanship +0x5c, Temperament +0x5d. Cross-check: AWOL::daily_update 0x4190d0 reads +0x5b, +0x5d and +0x57. Not proved: that bytes other than Determination hold the rating as stored (the shift of 0x538bc0 for cells 14 to 31 may apply to some). The profile shows the byte as it is, as it does for Consistency.

## Display (decision, recorded)
The profile has no room for a new block (a full 13 row table in classic). With the option on, the runtime table takes the free cells: a heading Hidden, then the attributes by priority (injury proneness, adaptability, ambition, loyalty, consistency, important matches, natural fitness, professionalism, pressure, temperament, sportsmanship, versatility, dirtiness). Classic (220 px, 13 rows): an outfield player has two free cells, so Hidden and Injury Proneness; a goalkeeper has five. A tall area (widescreen, 290 px, rows of 18 px) gets up to 16 rows, so about ten. A value the viewer cannot see stays "-" (0x543280 with numbers 32 and 33, as for One On Ones). The option turns the groups layout on for the profile.

## Issue 41 (check only)
Attribute groups since 0.4.0 (groups.c, groups_layout.c): Technical, Mental, Physical, and Goalkeeping for a goalkeeper, option attribute_groups, on by default. This covers the request. Close the issue with that note.

## Not built in this slice
Last scout rating (74) and clean sheets (104): see lead-notes/session-states/0.8.0-s21.md.
