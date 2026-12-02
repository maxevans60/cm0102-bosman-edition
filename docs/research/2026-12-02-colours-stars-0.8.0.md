# Attribute colours and star players, 0.8.0 slice 15 (issues 109, 123)

| Function | Address | What it does | What we change |
|---|---|---|---|
| Club screen node build | 0x454900 (pushed at 0x453e2c, 0x454444) | The top node while the squad list shows; node slot 4 is the tab (1 = squad list). A star is drawn only for this node and tab. |  |  |
| Squad list build (club_screen_draw_squad_tab) | 0x456900 (callee, called at 0x455266) | Builds the squad list. A name is a cell button made at 0x45ba84 (id 0x7d7, data the staff record). The club is the caller's [esp + 0x14] at that site. | Nothing. We read the name call as foreign.c does. |
| Cell button create | 0x8040a0 | Makes a button cell and returns the widget number in ax. | We wrap it only to note the widget number of a name. |
| Label create | 0x804100 | Makes a value label. Profile and squad attribute values pass colour in the 8th argument. | The colour now comes from the chosen scheme (attr_scheme.h). Off: no change of the argument, as before. |
| Widget draw | 0x5ee590 | Draws one widget. The runtime draws after it (names.c, views_widget_drawn). | We draw a star at the right end of a marked name widget. |
| Attribute getter / visibility | 0x5431e0 / 0x543280 | Value 1 to 20 and the test for what the viewer's screens show. | Not changed. picker.c uses both (best XI rule, Q111). |

## Attribute colours (109)
Option attribute_colours is a choice: off, bosman (default), classic. An old `on` reads as bosman, an old `off` as off. The file line stays as written until the player changes the row. Classic: 20 dark red, then red, orange, yellow, green, blue grey, to grey for 1 (attr_scheme.h, one colour per value). Bosman is the four bands of 0.2.0.

## Star players (123)
Option star_players, on by default, row on the Squads tab. The three best players are the three highest ratings of picker_depth (one row for each slot of the manager's current tactic). Rating: best value over the slots from the attributes the viewer sees. Injured players count. The star is drawn on the draw surface after the name widget draws. No game record and no text changes. The ranking calls the picker, which skips the daily update (picker.c). Tie: lower staff address.
