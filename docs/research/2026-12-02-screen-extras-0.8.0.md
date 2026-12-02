# Screen extras, 0.8.0 slice 30 (issues 217 to 222)

| Function | Address | What it does | What we change |
|---|---|---|---|
| Bid screen build | 0x8e9760 | The loop 0x8ec2b8 puts ten amounts in each amount popup (item 0x8ec339, ids 6, 0x11, 0x16, the amount as data). | Ten amounts added with the same calls (bid_list.c). |
| Bid screen input | 0x8ec420 | Stores the data of the item as the fee. | Nothing. |
| Pounds to currency and back | 0x43f720 | (index, array, count). | Called for an added amount. |
| Popup place | 0x403760 | Below the button, else above it. Above gives a negative y when the popup is taller than the space. The check 0x403b73 then shows an error box. | With a negative y the popup goes beside the button at y 0, as 0x403760 does for the popup of a popup item. |
| Club info tab | 0x460590 | Finance views only when 0x600c90 says that the club is the manager's (0x46066f, 0x4608ea). | Those two calls get yes for any club side that another human does not manage (club_finances.c). |
| Club finance record | 0x5a0590 | club id * 0x167. A B team gets the record of its senior side (0x540a50, flag 0). | Nothing. Both clubs are tested for another human manager. |
| Transfer budget | 0x598800 | From 0x463af8 and 0x463b1b with (0, 0, 0, 1, 0): no player, no pending deals. No random draw (no call of 0x90cfc0), no write. | Nothing. |
| Job Information | 0x6b0a10, 0x6b0b10, 0x6b1790, 0x6b1980 | The rows are made in the build when slot 1 is 0 (0x6b0fc8). Club tests 0x6b0fff to 0x6b10b9. | Two items in the View list. The runtime makes the rows for them (open_jobs.c). Slot 8 holds the mode. |
| Player search build | 0x808690 | The name of a row: cell button at 0x80d9a4, colour 0xae3184 in the normal case. | The colour of a name in the normal colour (search_marks.c). |
| Enter Name build and input | 0x820f50, 0x821520 | Next (id -3) refuses a blank first or second name. | A blank second name goes on (first_name.c). |
| Name text | 0x53dba0 | Forms 1 to 5. A lone second name shows in every form. A lone first name gives an empty text in forms 1, 2 and 4. | Nothing. The one name is kept as the second name. |
| Match screen input | 0x71a240 | Lines 0x1f56 and 0x1ff5 to 0x1ff8 put the club in slot 0x15 (0x71a5e2 to 0x71a71a). The next input without a line opens the tactics (0x71a9e2). | Line 0x1f58 does the same, and an injury with no line (injury_pause.c, after the step 0x6b55c0 of call 0x71a4fd). The tactics also need match +0x8eb2 not 0 (0x71a9fa). |
| Injured players of the engine | 0x6d0b60 | Posts 0x1f58 for a player who can go on, when a foul caused it or in one of four cases. | Nothing. The wrap reads +0x19, +0x1c and +0x1d before they change, and draws nothing. |

## Choices
- Finances of any club is an option, `any_club_finances`, on by default. The other extras have no option.
- Search marks use the rating of the best position (Best XI rule, visible attributes): 15 and more is white, 8 and less is grey. Names that the original shows in another colour keep it.
- Bid amounts in pounds: 750,000, 1.5m, 7.5m, 12.5m, 25m, 30m, 40m, 50m, 75m, 100m.
- Open jobs are sorted by nation, then by club. National teams are in the list of all open jobs.
