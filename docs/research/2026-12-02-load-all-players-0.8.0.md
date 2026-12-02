# Load every player (0.8.0 slice 9, issue 128)

Original: `clean-3968/cm0102.exe` 3.9.68, virtual addresses, read in the disassembly and the pseudocode. Code: `src/recomp_rt/win/load_all.c`, `tools/recomp/load_all.py`, `rules.c`, `staff_reserve.c`.

## What the original does

- `create_game` 0x828110 calls `database_trim_staff_tables` 0x524d70 (0x828389) and `database_trim_club_table` 0x5267c0 (0x828395) on the loaded database. The database size is the low 3 bits of the settings (+0x04).
- 0x524d70 first makes the extra staff of clubs (0x527240). With a size that is not 1 or 2 it marks the best staff of each nation (0x525028..0x525320). The keep loop (0x525331..0x525952) drops blank rows (+0x5f is 6), keeps marked rows (0x525353) and the last 16 rows, and puts the others through tests of nation, club and reputation, some with a random draw (0x90cfc0).
- It then sets every staff pointer of clubs, non-players, preferences, staff history and staff competition history to the new row, or 0. A row that stays keeps its history. It moves the rows together and renumbers them.
- V = kept rows * 0.01 (0.02 with size 1 or 2, 0x525f84) blank virtual players follow. The test at 0x525fa2 needs V + kept + 1325 rows in the old staff table. When it fails, V becomes old + kept + 1325 (0x525fa6), more rows than the block has.
- The tables shrink by realloc (0x526003, 0x52602b and after) to kept + V rows. A block that moves stops the game at a box (Database.cpp 398 to 401, from 0x526073). Players: file + 1325 rows are allocated, kept + V + 1325 are asked. Preferences: file + 16 rows are allocated, kept + V are asked.
- 0x5267c0 keeps every club that a kept staff row has at +0x39 or +0x24.
- The nation's count of players (+0x88) comes from the kept rows (0x5262fa, virtual players 0x526438).

## What the option does

- 0x525353: every row that is not blank counts as marked. No test and no random draw follows for it. The clubs stay through their staff.
- At a load of the database files (0x528540, stream 0) the player block gets 16,384 more rows (0x529c19) and the preferences block too (0x529bac for an index row 22, 0x52cbb0 for the old form of staff.dat). The reserve of blank staff rows gets 17,709 more (16,384 + 1,325), so that the test at 0x525fa2 passes also when the clubs of Select All use the whole reserve. 16,384 rows are 2 % of 819,200 staff. The largest of the 50 Update Team databases has 185,164.
- The three databases that come with the game have 169,342 (3.9.68), 132,722 and 136,017 staff rows. In the 3.9.68 file 77 rows have no nation. The trim and the count test for that.

## The value of the game

The data is loaded at Start New Game, before the game is made, and the option can change between the two. `rules_new_game` takes the value of the load for the options that act there, so the tables always have the room that the trim needs. The next Start New Game loads the data again.

## A saved game

- The writer 0x52dad0 puts the counts [0xae2364], [0xae236c], [0xae2370] and the rows of the trimmed tables into the save, and the club map [0xae23fc] with its count. The load (0x528540, stream 1) sizes the tables from those counts, adds 1,325 spare staff and player rows, and makes no reserve. 0x524d70 and 0x5267c0 run only in `create_game`. So a save loads with the same people, whatever the options say, also in an older build.
- The load of a save gets no extra rows: the flag at [esp + 0x23] is 1.
- `staff_reserve.c`: 0x529b39 asks for the reserve before the test of that flag. A save uses `lea` 0x529b42 instead, and the blank rows loop tests the flag.

## Other code that depends on the counts

- Tables with a row per staff or player are allocated from the count (0x5554a0, 0x5aff00, 0x62cf70, 0x769380, 0x804f00, 0x828110, 0x868390, 0x8b3c50, 0x8bba30, 0x7bfd50).
- The casts of the staff count to 16 and 8 bits (0x7654d0, 0x7657c0, 0x75db00, 0x7615d0, 0x90d2f0, 0x90d4f0, 0x90d860, 0x7f7920 to 0x7f8500) are differences from a human manager's id, 1 to 16.
- `Injury` daily update 0x62b7b0 draws count / 150 staff: about 1,160 with every player.
- `youth_pool.c` reads +0x88. More nations have over 349 players, so their new players are young, as in a game with all nations.
- The virtual players get nations at random among the kept rows (0x526411).
