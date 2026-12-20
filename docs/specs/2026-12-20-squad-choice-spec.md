# The manager chooses the squad list
Status: In build

## Problem
From 2010/11 the game picked the human manager's Premier League list of 25 (issue 312). The manager could not choose who was left out. In Europe the manager chose on the original screen, but the game dropped players who broke the home-grown limit.

## Solution
The original's European registration screen (opened by 0x4752b0, built by 0x475520, handled by 0x47a9e0) also serves the Premier League list.

## User stories
1. As a manager, I get a news item with a Respond button when a Premier League list is made, so that I can choose my 25. I can leave the button and continue.
2. As a manager, I see who is home-grown and who needs no place.
3. As a manager, I cannot submit a list that breaks a limit, so nobody I chose is dropped.
4. As a manager who does nothing or is on holiday, I play with the game's list.
5. As a manager with a 0.8.12 save, I can choose on the first day that I play.

## Decisions
- Registration points do not change: 1 July and the last day of each transfer window.
- The game's list holds until the manager submits. A submitted list is locked until the next point.
- The screen shows each player who needs a place as In or Out. A home-grown player shows In HG or HG. Under-21 players and players out on loan get no button. Players on loan to the club are shown.
- A change that breaks a limit is taken back and a box says which limit. Limits: 25, at most 17 not home-grown; in Europe the home-grown and club-trained minimums.
- Clear takes all players out. Auto picks a list inside the limits.
- Computer clubs are unchanged.
- The Premier League news uses the original's optional button (type 1, 0x782b70). Continue does not wait for it.
- Each manager has a screen state of their own.
- Auto leaves the original's winter registration (stage 3) to the original.
- The list is kept in part `bosman_squads.dat`, with two new flags in unused bits. 0.8.12 reads the part.
- The news item is a new form. 0.8.12 shows it as season news and does not stop.

## Testing
- The limit rule: a unit test of the rules module.
- The screen: a run on a Premier League save with scripted clicks, a screenshot and the squad log.
- The same-save check, because a game before 2010/11 must not change.

## Out of scope
UEFA List B. Squad rules of other nations. A translation of the new words.

## Open decisions
None.

## Slices
### 1. Choose the list
Blocked by: none
Delivers: all the user stories.
Merge danger: two-way door until a release. After a release, saves hold the new flags and news form.
- [x] The news has Respond, and the screen opens with the game's list.
- [x] A change to In and Out, then Submit, is the list after a save and a load.
- [x] The 18th player who is not home-grown is refused.
- [ ] The UEFA marks of the squad are the same before and after the Premier League screen.
