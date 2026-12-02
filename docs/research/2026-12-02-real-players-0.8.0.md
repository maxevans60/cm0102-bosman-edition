# Real players: the list (issue 208, 0.8.0 slice 31)

Tools: `tools/real_players/` (`index.py`, `people_index.py`, `make_list.py`, `overrides.tsv`, `merges.tsv`, `check_list.py`). Output: `docs/research/real-players-0.8.0/`. No game code was read or changed in this slice, so this page cites no address.

Run: `index.py <index folder> <database folders>` once, then `make_list.py <index folder>`, then `check_list.py --index <index folder>`. `index.py` takes the databases that `databases-signatures.tsv` knows by content. It leaves out the Summer databases, 3.9.60 and 3.9.65. It also leaves out October 2003 and September 2005, because it is not settled that the Update Team's permission covers them. The first database after 3.9.68 is November 2007. Earlier entry seasons come from the career rows of later databases and from the overrides. The index is private and stays out of the repository.

## Rules

- In: a person who is not in 3.9.68, with CA 140 or more in some database. Also PA 170 or more at 21 or younger, for a person first seen from 2022 on (PA range codes do not count).
- Out: a person born before 1980 (22 or more in 2001), and a person whom 3.9.68 holds under a near name, a near staff id, or the same name and nation with no birth date. `overrides.tsv` keeps the few whose namesake is another player.
- A CA in one database that is 30 or more above all others, with lower rows before and after it, is a typing error and does not count.
- Same person: the links are in the head of `people_index.py`, and `merges.tsv` joins the six pairs that they miss.
- Birth date: the birth shift of `databases-date-shifts.tsv` gives the real year. Measured: from October 2019 on, the day of the year counts 29 February of the stored year (97 to 99 % of the rows). Before that the databases are mixed. The date is the most common one of the 2019 and later databases, else of those whose stored year is not a leap year, else of all. 32 players have 1 January or 1 February, which can be a placeholder.
- Entry season: the first database, or the first career row (no loan) when that is earlier. Never before 2002 or before the year he is 16.
- First club: the club of that season. A second or youth side gives its first team. Only a club with a nation counts.
- CA at entry: his CA in the entry season's database. When the entry is earlier, the median growth per year of the listed players comes off (15, 12, 10, 6, 5 and 3 at ages 17 to 22), and it is at most the CA that three of four listed players reach at that age.
- Game PA: the highest CA at 24 or older, else the latest PA from 22 on, else the highest PA (never below his highest CA). By this rule 600 or so players have a PA below a CA they had when younger.
- Attributes: the first row from the entry on with at most 6 unknown (0) bytes, else the fullest row.

## Format

Text, Latin-1, so the bytes are those of the databases. Tabs, `\n` line ends, no quotes. Line 1: `#name`, version 1, row count. Line 2: the column names.

`real_players.tsv`, in order of entry season and birth date:

| Column | Content |
|---|---|
| id | row number from 0 |
| entry | start year of the season he joins (2016 for 2016/17) |
| first, second, common | names, at most 50 bytes; first and common can be empty |
| born | real birth date, ISO. The game counts days with no 29 February |
| nation, nation2 | nation names; nation2 can be empty |
| club, club_nation | long name and nation of the first club |
| entry_ca, pa | CA when he joins, PA |
| attr_ca | the CA of the row that the attribute bytes come from |
| max_ca | the highest CA in the databases (for checks) |
| positions | 12 bytes in hex: player +0x0f to +0x1a |
| attributes | 42 bytes in hex: player +0x1b to +0x44 |
| mental | 8 bytes in hex: staff +0x56 to +0x5d |

`real_player_clubs.tsv`: club, club_nation and its other long names in the databases, split by `|`. `real_player_nations.tsv`: a nation that 3.9.68 lacks and the nation to take when the start database lacks it too.

## For slice 33

- Find the club by long name and nation, then by the other names. A club with no nation is extinct. No club found: a club of his nation. A 2001 start lacks 160 of the clubs (213 players).
- A player is due only when his entry season is later than the start season. The Summer databases hold players that the Update Team data shows later, so also skip a player whom the running game holds by name and birth date.
- The bytes are database bytes. The game may convert attributes by CA when it loads a database. Read that code first. `attr_ca` is the CA to convert with. A byte 0 is unknown, and the game's own load fills those.
- Second nation: leave it empty when the database lacks it.
- Copy the three files to `Seasons/` in `CMakeLists.txt` and `tools/release/make_release.sh` (not done here).
