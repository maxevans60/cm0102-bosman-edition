# Changelog

CM 01/02 Bosman Edition uses semantic versioning. A patch release (0.1.1) fixes bugs. A minor release (0.2.0) adds features. A major release (1.0.0 and later) can break saved games or settings. Releases below 1.0.0 are test releases.

## 0.9.0 (pre-release)

This release adds a Dark skin. It draws the game in dark colours with sharp text, and the match screen gets a 2D pitch with all 22 players, a replay of each goal and a momentum graph. Classic stays the default and looks as before.

- Skin (`skin`, Classic by default), on the Graphics tab of Bosman Edition Options. Classic is the game's own look. Dark turns on everything below. The row acts at once, with no restart.
- At the first start of 0.9.0, a screen shows one moment of a match in Classic and in Dark, with a line that you drag between them. Pick Use Dark or Keep Classic. It shows once.
- Dark draws every screen in dark colours: panels, buttons, lists, tables and text. Each button and list stays where the game puts it.
- Sharp text: in Dark, the text is drawn at the full resolution of the window in place of the game's pixel letters. When a computer cannot draw it, the game keeps its own letters and writes the reason to its log.
- The left menu in Dark has an icon for each item and a card with the date and your club's colours. The menu, its icons and the date card stay in place while the screen changes. Screens and lists move in for half a second when they open.
- In a squad list in Dark, the Sus and Abs marks and the Inj mark of a long injury have a red box.
- League tables in Dark mark the places for Europe, promotion, play-offs and relegation at the left of each row. After a result, the rows slide to their new places and show how many places each club moved.
- In Dark the match screen has the tabs Match, Match Stats, Commentary and Match Report. Each match opens on Match. One header on all four tabs fills each half with the team's colour behind its name, with the score and the minute on a dark plate in the middle. In widescreen it also shows the competition and the venue.
- The Match page shows a large 2D pitch with the 22 players as numbered discs, the referee and the ball. The player on the ball has a white ring and his name under his disc. The newest commentary line is under the pitch. At the right are the Momentum graph, the match events, and possession in the last 5 minutes, shots and time attacking. At 800 x 600 the graph is a strip at the foot of the page.
- Goals, corners, free kicks with a wall, penalties, fouls, cards, injuries and substitutions show on the pitch, and the teams change ends at half time. The pitch can fade out while the match clock runs on with nothing new in the commentary, and comes back at the next passage of play.
- At Fastest and Maximum the 2D pitch plays at the pace of Very Fast and leaves out more of the plain play. The match itself takes no longer. The commentary text can be ahead of the picture, and at Very Fast and above a shot can start while the pitch still fades in.
- Goal replay: after a goal, the 2D pitch plays the end of the attack again and slows down before the shot. It plays at Fast and slower commentary speeds. At Very Fast and above there is no replay.
- The Commentary page takes the place of Action Zones. It shows the commentary with the lines before it, the goals and cards, a small pitch and the Momentum graph of the whole match.
- Momentum graph: one bar for each minute. A bar above the middle shows that the home team spent more of that minute in the third that it attacks, and a bar below it the away team. A ball marks a goal and a red card marks a sending off.
- Each team has one colour on the pitch and in the graphs. When a kit is too close to the other team's colour or to the grass, the pitch uses the club's next clear kit, or white or black. The game's own kits do not change.
- Click sounds in Dark for buttons, tabs, Back, Next and Continue Game. They play only when the game's sound is on.
- The Dark skin only draws. Matches, results and saves are the same in Classic and in Dark.
- When your computer has reduced motion on (Reduce motion on a Mac, the animation setting on Windows, animations off in GNOME on Linux), Dark has no slides, fades or slow motion, and a goal replay is one still picture of the goal. The game reads the setting at start.
- In a network game, a player who joins keeps the game's own match screen in Dark, without the 2D pitch, because the host's computer plays the match.
- The Dark skin's own words are in Turkish in a Turkish game.
- The start screen has a Follow on X link at the foot of the side bar, in Classic and in Dark. It opens the X page in your browser.
- The star beside your three best players in the squad list is smaller, about as tall as a capital letter, and has smooth edges, in Classic and in Dark.
- Fix: with Rating decimals on, the Player Ratings view at 800 x 600 cut off some ratings. The column is now wider.
- Fix: news about an award now gives the league its name of that season, as the menus do. A 2001/02 game with changing rules said "English Premier Division Player of the Month" in the news and "FA Premier League" in the menu. Every league with a season name has the fix.

## 0.8.16 (pre-release)

Fixes for the Turkish language and for a fault of the original game that made two games differ.

- Turkish names that the game stores, such as the friendly cup, are saved in English and shown in Turkish. A save from 0.8.14 is repaired when you load it, except some one-word names, which stay Turkish in an English game.
- The game read a leftover value in memory when it played a day, so the same start could go two ways. The value is now cleared. A new game, and possibly a saved game, can play differently from 0.8.15.
- A new Turkish game still differs from a new English game, because Turkey is the default nation in Turkish.
- The attribute Flair is now "Özel Yetenek".
- Turkish text fixes for nationality words, competition names, the Olympic Games and word endings on nation names.

## 0.8.15 (pre-release)

Three faults of the Turkish language in 0.8.14 are fixed.

- In a game that starts after 2001/02, Turkish players showed without their Turkish letters, for example Yilmaz for Yılmaz. They now show with them, in new games and in saved games.
- A club in a competition called only Premier Division or First Division could show the name of an Irish or Northern Irish competition. Each competition now shows its own name.
- The tactics Pick Player box and the notes of a loaded team showed some English words. They are now in Turkish.
- Known faults, not yet fixed: after a long holiday a Turkish game can differ from an English game from the same save (0.8.14 said it plays the same matches), and a few Turkish names that the game stores, such as the friendly cup, show wrong letters when the save is loaded in English.

## 0.8.14 (pre-release)

Turkish is a language of the game, and two faults are fixed.

- Turkish (Türkçe) is in the language list of Game Settings. The menus, the news, the match commentary and the help lines of Bosman Edition Options are in Turkish. A text with no Turkish version shows in English (issue 317).
- No native Turkish speaker has read the text yet. An LLM helped with the mass translation, so some lines will be wrong. Please report them with the key below.
- Report a bad line: in a Turkish game, Ctrl+Shift+R (Cmd+Shift+R on a Mac) saves `report.txt` and `screen.png` in the folder `reports` in the user folder, then opens the report form on GitHub and that folder. Drag the two files into the form. The form is public, and the picture can show your manager name. When the screen shows a folder path, the report leaves out that text and the picture.
- Turkish players, clubs and stadiums show with their Turkish spelling, and names in a sentence take their Turkish suffix, for example Galatasaray'ın and Beşiktaş'a. This changes the screen only. Records and saves keep the stored names, so a save loads in Turkish or in English.
- A Turkish game plays the same matches as an English game with the same choices.
- You can type Ğ ğ İ ı Ş ş in manager names and save names. In a Turkish game, lists sort names in Turkish alphabet order.
- In Turkish, a new game offers Turkey as the default league and as the manager's nationality, and short dates read 14.07.2001. On a first start with a Turkish keyboard, the game starts in Turkish.
- With Fill small computer squads (`fill_small_squads`) on, a free player who had your offer or an agreed contract could join another club with no news. The squad filling now skips him (issue 326).
- The letters š ž œ Š Ž Œ drew as empty boxes in the default font in every language. They now draw as letters, for example in Domžale.

## 0.8.13 (pre-release)

You choose your Premier League squad, Position fit is a pitch on the player profile, and one fault is fixed.

- You choose your Premier League squad. From 2010/11, when the squad list leaves out one of your players, the news has a Respond button that opens the squad screen. The game's list holds until you submit yours (issue 312).
- The squad screen, for the Premier League and for Europe, marks home-grown players with HG (in Europe, those on the list) and refuses a player who breaks the home-grown limit.
- Position fit (`position_fit`) now shows a pitch at the right of the player profile in place of the line of numbers at the foot. A green, light green or yellow dot marks each position and side the player can take, rated from the attributes your manager can see, and a grey dot marks the others. With it on, `hidden_attributes = column` shows the hidden attributes on their own button, because four columns do not fit beside the pitch (issue 251).
- The option Real new players is now called Real regens. The `settings.txt` line stays `real_new_players`.
- Scout Squad and Scout These showed an error box (`scout_manager..cpp 1643`) for a manager with no club, such as before you take control of a team. A manager with no club no longer gets these buttons (issue 324).

## 0.8.12 (pre-release)

This release adds ways to find players, new options and fixes.

- Windows: an update or uninstall no longer deletes files that you put into the game folder of the install, such as tactics, training files or saved games. A game file that you changed is kept in the folder `files kept from before 0.8.12` in the install folder. After such an update the game tells you the folder once. Before 0.8.12 an update deleted these files and cannot bring them back.
- In long games, squads could run down to a few players at clubs of nations you did not choose. `fill_small_squads` (off), on the Rules tab, lets such a computer club sign players with no club until it has 16. You can turn it on in a saved game. There are not enough players with no club for every small club (issue 290).
- Referees of nations you did not choose never retired, so in long games many were over 80. Each June, referees over 45 are now replaced by new ones, also in saved games (issue 318).
- Squad registration follows the real rules (issue 312). From 2010/11 a Premier League club names at most 25 players aged 21 or over, at most 17 of them not home-grown. In UEFA club competitions, 4 places of the 25 are for home-grown players in 2006/07, 6 in 2007/08 and 8 from 2008/09, half of them for the club's own. The rules come with Changing rules on, from those seasons. A game that starts after 2001 with Changing rules off keeps the rules of its start season. The Premier League list is made on 1 July and when each transfer window closes. The game picks it from your best players, with two goalkeepers, and a news item names the players left out. A player without a place cannot be picked, unless fewer than 18 players or two goalkeepers could otherwise play. It holds for your club and the computer's clubs.
- `holiday_job_offer` (off), on the Game tab: with no club, the side bar offers Holiday until a job offer. The holiday ends when an offer comes, before the news shows. The holiday box greys the settings that need a club (issue 299).
- `holiday_job_level` and `holiday_job_region` (both off), on the Rules tab: the holiday setting Apply for manager position applies only to clubs whose league has a reputation of 8, 12 or 16 or more out of 20, or to clubs of one part of the world. A new game takes them (issue 299).
- A new install keeps your saved games, tactics, training files and databases in the folder `CM 01-02 Bosman Edition` in Documents. If you already have saved games or other files in the old folder, they stay there and the game lists them as before. Settings and temporary files stay out of Documents (issue 286).
- When you choose another folder with Change at Save folder, the game asks whether to copy your saved games, tactics, training files and databases there. The old files stay. Do not copy leaves tactics, training files and databases in use where they are. The Save folder row is now at the top of the Game tab (issue 286).
- Import old files also copies the files of a `training` folder.
- With Inflation on, players and staff ask for at most £600,000 a week. Before, many of them asked about £1,000,000 a week in a 2026/27 game, most of all at a small club with "Players ask for the wage they want" on.
- With Changing rules on, the Gold Cups of 2002 and 2003 end extra time with a golden goal (issue 303).
- With Changing rules on, the Finnish Cup of 2018 plays four early rounds before its group stage (issue 303).
- With Changing rules on, the Dutch promotion play-off of 2005/06 to 2008/09 and the European play-off of 2008/09 play best of three: a third match comes when neither club has more wins than the other (issue 303).
- With Changing rules on, the second group of the Oceania qualifying of 2004 is played in Samoa, the first in the Solomon Islands (issue 303).
- Bosman Edition Options has a Report a problem button. It packs your newest saved game, your settings, the game log and the display report into one zip and opens its folder. Nothing is sent. The files in the zip do not show the name of your home folder or your game password (issue 315).
- Bosman Edition Options has an Import old files button. Pick your old game folder and the game copies its saved games, tactics and databases to the right places. It writes over nothing (issue 316).
- Load on the tactics screen showed an old folder after you loaded a career that was saved on another computer or with the game in another place. On Linux this happened after each restart of the AppImage, so tactic files did not show. The folders now follow your computer.
- When you start the game from the desktop, its messages go to `game.log` in the user folder.
- Player search, Filters: a More tab with Age from and Age to. With Ability on in Bosman Edition Options it also has Ability at least and Potential at least. The values filter the list on your screen only and last until you quit (issue 262).
- Shortlist groups: put a player in group A, B or C from the Action menu of his profile. The Group button on the Short List tab shows one group. The save keeps the groups (issue 195).
- Import old files: a database copy that failed no longer stops later imports of that database, and a Data folder at the root of a Windows drive no longer gives a database named "C:" (issue 320).
- Scout Squad on another club's screen asks your scouts about all its players at once. Scout These on the search screen does the same for the players on the page (issue 265).
- A right-click on a player or staff name opens the profile with the Action menu open. It is on by default. To turn it off, use Right-click menu (`right_click_menu`) on the Game tab (issue 263).
- `position_fit` (off), on the Squads tab: the foot of the profile rates the five best positions and sides of a player out of 5, in place of the position names (issue 251).
- `hide_linked_news` (off), on the Game tab: no news that another club's player is linked with your club. It applies to news from then on (issue 264).
- `hide_international_news` (off), on the Game tab: news of your players' national team call-ups is not sent. A match report still comes when one of them gets a first cap, scores or is man of the match (issue 306).
- With Real new players on, the profile of a real new player who joins from now on names the player he replaces (issue 261).
- A new page on the site lists every real new player and the season he arrives (issue 260).
- `reject_low_bids` (off), on the Rules tab: a bid in money only for your player, below his asking price, is rejected without a question (issue 272).
- `no_dividends` (off), on the Rules tab: no club pays a dividend to its shareholders (issue 304).
- `holiday_loan_listed` (off), on the Rules tab: on holiday, a loan request for a player on your loan list is accepted (issue 276).
- `attributes_above_20` (off), on the Rules tab: player attributes that the game works out from ability are not held at 20 (issue 85).
- `motm_winning_side` (off), on the Rules tab: man of the match goes to the best player of the winning side, unless a losing player is rated a full point higher. A draw keeps the original choice (issue 280).
- `rating_decimals` (off), on the Graphics tab: the match screens show the ratings of a match you play with one decimal, such as 5.6 (issue 250). Other screens, such as player statistics, do not change. With the option on, the game may play differently from a game with it off.
- `plain_background` (off), on the Graphics tab: a black background takes the place of the pictures behind the screens (issue 246). With the option on, the game may play differently from a game with pictures.
- The commentary speed list has a new step, Maximum, with half the delay of Fastest (issue 245). It does not change the result of a match.
- With attribute colours on, the attributes of managers, coaches, scouts and physios and the views of chairmen are coloured too (issue 259).
- From 2004/05, Wimbledon are called Milton Keynes Dons (MK Dons). This applies to a new game that starts in 2004/05 or later. In a game with Changing rules on, it applies at the start of that season, or at the next season for a save that is already later. AFC Wimbledon is already in the database (issue 248).
- Restart Game, under Game Options, now goes back to the start screen, where you can load another save. Before, it closed the game (issue 279, F548).
- On holiday with Reject all offers for players, loan requests for your players are rejected again. From 0.8.2 to 0.8.11 the setting did not apply to loan requests.
- Competition history in a very long game: the Back and Next buttons and the arrow menu in the title are no longer missing on competitions with many seasons, for example the Greek league and cup after about 400 seasons. The screen holds a limited number of items, and the list used all of them. The oldest few dozen seasons of such a list do not show (issue 308, F547).
- Greece: in a season with one second division, the competitions menu no longer lists Super League 2 twice. The empty second group keeps its own name, such as Super League 2 South. A save that already shows the name twice is put right when you load it. (issue 313, F549).
- The description of Long game repair again says to save a copy first, and that a new game never starts with it on.
- Turkish third tier, 2005/06 form: the knockout of 16 at the end of the season could run past the start of the next season and stop the game with "league..cpp 3214". The rounds before the final are now played at the home ground of one club, and the final at a neutral ground (F550).
- Spanish third tier play-offs of 2019/20 to 2021/22 and Turkish third tier play-offs of 2019/20 and from 2025/26: a round with several one-match ties is now played at the clubs' grounds. All of them at the one neutral ground could run past the start of the next season, as in the Turkish fault above (F556).
- Clickable names: the line under a name no longer starts left of the first letter, for example under a scorer on the match screen. The game puts spaces before many texts, and the line covered them.

## 0.8.11 (pre-release)

This release adds one rule option for long games. It is off by default.

- `manager_style_fix` (off), on the Rules tab, row Managers keep a style that fits their club. When a computer-run club appoints a manager, he takes the Attacking, Directness and Pressing of a manager who ran a club of the same standing on the first day of the game, unless the database gives his own. In a game that you already play on your own computer, a Turn on button on the Rules tab can switch the option on. With the option on, the Repair button gives the current managers of computer-run clubs such a style once. It leaves a manager whose style comes from research or who also runs a national team. A game saved before 0.8.11 takes these first-day managers, and which styles come from research, from the database whose people match the game. This can differ from the database that settings.txt names for the next new game. Without it, the English league managers become less attacking as the real managers of 2001 retire, and their clubs give fewer attacking instructions. In four long games to 2050 the option kept their Attacking near the 2001 level and gave about 0.07 more goals a match from 2010 on, about 40% of the early fall. Goals still fall after 2037 with it (issue 289).

## 0.8.10 (pre-release)

This release fixes bugs in new games and adds a check that helps to find a missing league table row.

- After the Brexit rule of 1 January 2021 (changing rules on), an EU player who already plays at a club in England, Scotland, Wales or Northern Ireland needs no work permit to sign for another UK club. Before, he went to the old permit decision and most were refused (60 of 62 decisions for Scottish clubs in a test from October 2026). An EU player from abroad still needs the permit (fault F546).
- A league that missed its season change is a year late, and its next fixtures were made in the past and squeezed into three weeks of June and July (the reported French leagues of a game with the empty table row, F542). The league now starts its next season on the right dates. A save that has already made the squeezed season keeps it, and the league goes on normally from the next season change.
- One report of two error boxes "game_config..cpp 900" when a 0.8.6 save loads. The box means the game could not write game.cfg. No run reproduced it, so the cause is open. The game now writes the failed file and the system error to its log, so the next report names the cause (F543). The same holds for a failed delete or rename of a file, after the same reporter saw the boxes "hall_of_fame.bin is writable" and "Setup..cpp 11431" when saving over a game (F544, F545).
- Real new players: the players of Serbia, Montenegro and Kosovo now join in the season of their entry. The game renames Yugoslavia to Serbia and Montenegro and later to Serbia, and the list did not know these names, so they were left out or came up to two seasons late (F541).
- The daily call that sends the Intertoto Cup invitation has no check that the cup is held. With changing rules on, it now sends none from 2009 on. Found by reading the code and not yet shown in a run (issue 283, F539).
- The game checks every league table at the end of new-game setup and on the first day of each season. If a row is empty or a club has no row, it writes the division, the club numbers and your settings to league-table-check.txt in the save folder. It changes nothing in the game. This helps to find why one reported Ligue 1 table had no row for Angers.
- For the Bosman Editor: the game reads the squad and foreign player rules from a format file (`formats.tsv`), the schema of the game lists the names that loading a game needs, and a `.lng` language file is fitted again when names differ at an equal count. These changes do not alter a game that plays the same clicks.

## 0.8.9 (pre-release)

This release fixes bugs, among them a squad numbers screen that locked the game, computer clubs that stopped signing players and error boxes in some new games.

- The player profile shows the same hidden attributes, with the same names, in the page view and in the column view. The column has a button that changes between Hidden (with Corners and Penalties) and Personality (with Ambition, Pressure, Professionalism, Sportsmanship and Temperament). Important Matches is called Big Matches everywhere (issue 301).
- With hidden attributes off, the Goalkeeping group of attribute groups no longer shows Consistency and One On Ones (issue 301).
- In the column view, a shade no longer covers the loan line (issue 301).
- The squad numbers screen no longer locks the game. A player who became a coach could stay in the saved team selection with no number. The game now takes him out on the day he changes job, and the screen does the same for older saves (issue 198, F531).
- A new game no longer drops strong clubs from a league that the database fills with more clubs than the league takes. Reserve sides leave first, then the weakest clubs by reputation, not the last ones by name. With the October 2026 database, the Croatian First Division keeps Rijeka and Osijek (F528). A game that was started before keeps its clubs.
- Computer clubs could stop signing players after they appointed a new manager, and their squads shrank to a few players. A bid that was open at the change never counted as ended, so the club waited for it for ever. The club now sees the end of the bid and shops again, in new games and in saved games. This fixes one cause only, and some squads can still shrink in long games (issue 290, F532).
- A new game with the May 2026 database no longer stops at "comp_stats..CPP 1664" when the Coppa Italia is drawn (F529).
- A 2010 start on the October 2026 database no longer stops at "bel_third..cpp 758": both groups of the Belgian third division get 16 clubs (F530).
- In a season game, a computer club takes a sweeper tactic only when one of its picked players is a natural sweeper (rating 15 or more). A striker plays there much less often (F534).
- A saved game whose league table has an empty row in place of one club of the division is repaired when you load it. The club gets its row back with the results of its played games, so the season can end. The repair is made only when the fixtures in the save give every played result of the table. It is not made before the first round, for a league that splits or keeps head-to-head results, or when the points of a club are not those of its results: such a save loads as before. A reported Ligue 1 table had an empty row in place of Angers, and the French divisions never changed season. The cause of the empty row is not found (F535).
- A saved game in another language than English no longer stops at "index..cpp 5809" when you load it. The box came for every save made after the season change renamed a nation, first Yugoslavia to Serbia and Montenegro (20 June 2002 in a 2001/02 game). Saves that already give the box load again (issue 288, F538).
- News: a club that goes through from a Europa League or Conference League group or league phase no longer gets "ERROR: No league fate yet". The news now says that the club qualified, and in a league phase it names the League Phase, also in the Champions League. Saved games show the right text too (F533).
- Real new players: a player with no known Injury Proneness or Dirtiness now gets a typical value of the database (8 and 9), not one that rises with his ability. Players who joined before keep their values (F536).
- Real new players: six players listed at a youth or reserve side now join the first team, among them António Silva at Benfica (F537).

## 0.8.7 (pre-release)

This release adds saved teams, team picking on the tactics screen, multi-select on the training screen and four holiday options, and every option now says what it does.

- `no_unprotected_contracts` ("No unprotected contracts") now hides what the game says about the new transfer regulations. The news "FIFA announce transfer system change" (both stories) is not posted, the Offer Contract screen has no Rules button to the information screen, and the player screen shows the start date of every contract and no longer "Signed before new transfer system came into force". The transfer windows, the compensation for young players and the wages of the regulations stay as they are. The squad column "Contract Protected" and the search filter "Unprotected" stay too (F526). News of the regulations that a saved game already holds stays in it.
- Bosman Edition Options shows what each option does. Move the mouse over a row, and a line under the rows describes it. Each line of `settings.txt` has the same text in its comment (an old comment gets the new text at start, and your own comments stay), and the site lists every option with its default and the same text. A test fails when the three differ. The line changes nothing in a game.
- The Rules tab shows 10 lines at once, one fewer than before, to make room for that line.
- Opening the Rules tab of the Options box could change later days of the game, because the fonts kept the characters that the tab drew. While the box is open, the fonts now keep their characters apart from those of the game (F527).
- On the club training screen you can select several players and move them to a schedule in one drag. Click a name with shift to select a range, with cmd (Mac) or ctrl (Windows and Linux) to add or remove one name, or press Select all. Drag one selected name onto a schedule tab and every selected player moves, with the same result as moving the players one at a time (issue 210).
- `saved_teams` (off), on the Squads tab. Save team... in the Assistant drop-down of your squad screen and in the Tactics menu of the tactics screen saves your eleven, substitutes and captain under a name. A Load item for each saved team puts it back with one click. A player who has left, is injured or cannot play the next match is skipped, the assistant fills his place, and a box lists the places that changed. The captain stays as before when he is skipped. The teams sit in a file next to the save (name.teams), so the save does not change (issue 67).
- `tactics_pick` (off), on the Squads tab. On the tactics screen, a click on a player's number box or on a shirt on the pitch opens Pick Player, with the squad's positions, condition and rating for the place. Pick players... in the Tactics menu opens it too and reaches the substitutes and empty places. Drag a name onto another row to swap the two players. The shirt click does not work while you host a network game. The squad screen works as before (issue 66).
- Four rule options for the holiday, all off by default, in a new Holiday group on the Rules tab (issues 211 and 258). In the original game the assistant also moves players to the reserves and picks the national squad while you are on holiday. These are the original's own rules, so the options change them.
- `holiday_return_date` (off): the Go on holiday box gets a row Come back on with a date and the buttons No date, -7, -1, +1 and +7. The holiday ends on that date. You are back for the games of that day, because it ends at the evening turn of the day before.
- `holiday_sell_listed_only` (off): with the holiday setting Reject all offers below asking price, only transfer-listed players are sold. A bid for any other player of your club is rejected. A listed player is sold by the rule of that setting: a bid below his asking price is rejected.
- `holiday_keep_squad` (off): the assistant does not move your players between the first team and the reserves while you are on holiday, neither in the squad check nor after a match.
- `holiday_stop_national` (off): the holiday ends on the day a national squad is due, so you pick your national squad and the assistant does not change it.
- The date of a holiday is not saved with the game. After a load, the holiday goes on without the date. In a network game the date row is not shown, and a holiday never ends by the date or for a national squad, so a manager who left stays on holiday until he comes back.
- With the four options off, 0.8.7 plays the same game as 0.8.6.

## 0.8.6 (pre-release)

This release adds two rule options against the goals that fall away in long games, and fixes an error box in the Champions League group draw.

- Why goals fall in long games: defenders gain Positioning every year after 31 and nothing lowers it. When a player retires, the new player (the regen) takes over his record, so each generation of defenders starts where the last one ended. After 20 to 40 seasons most defenders have a very high Positioning, teams get far fewer shots and goals fall from about 2.85 to about 2.0 a match. The original game does this too. `regen_fixes` (0.8.0) stops it in a new game (issue 115).
- `long_game_repair` (off), on the Rules tab, row Long game repair (Positioning). In a game that you already play on your own computer, the Repair button asks first and then puts the Positioning of every player back to the range of a new game of July 2001. Each player keeps his place among the others of his group (goalkeepers, defenders, others) and his other attributes. New players then get a fresh Positioning, as with `regen_fixes`. In a test on a 2018 save, goals over 100 days went from 2.52 back to 2.94 a match. Save a copy first. A new game never starts with the option on, and a `settings.txt` line does nothing (issue 115).
- `regen_fresh_skills` (off), a rule option for a new game. A new player gets Anticipation and Decisions from the range of a new game for his age, and a goalkeeper also gets Reflexes and Handling. Without it, outfield players lose Anticipation and Decisions and goalkeepers gain them, generation after generation. This drift and its cause are proved. In four long games to 2050 with the option on, goals were about 0.06 to 0.10 a match higher from the 2020s than in four games without it. That result is likely and not proved. Goals still fall to about 2.66 a match by the 2040s, so another cause remains and is not found. A game with `goalkeeper_fix` on and this option on has not been played for a long time (issue 115).
- The Champions League group draw in a game that runs through the 2000s could stop with the error box "Database..cpp 13126" when five clubs of one pot had a partner from the same country. The draw now finishes. A draw that the original finishes is the original's draw, number for number. Before, 0.8.5 could set the halves of such a draw itself from 2009/10 on, when five or more clubs of a pot had a partner from the same country, so a long game could play a different draw (F525).
- With the two new options off, 0.8.6 plays the same game as 0.8.5, except for that draw.

## 0.8.5 (pre-release)

This release fixes bugs that players reported, among them an error box in games in other languages, white bars beside the picture and a downloaded database that did not show on Choose Season. It adds one option for the star mark of the squad list.

- A game in a language other than English no longer stops with the "Cup..cpp 1139" error box on an international match day (issues 243 and 244).
- New games in other languages now make the same club moves as English games. Before, an Italian game that started in 2026/27 had 18 clubs in Serie A, and 6,776 clubs were in a different division than in an English game. A game that you already started keeps its divisions.
- In other languages, a nation that has changed name now shows its new English name, for example Czechia and Türkiye.
- A save in another language that already holds the fixtures of a failed cup draw is repaired when you load it. Before, such a save could stop with the same error box.
- The bars beside the picture stay black. Before, they could turn white or another colour after the mouse passed over a name (issues 256 and 270).
- A downloaded database that you copy into the Databases folder, such as March 2012, now appears under Custom database on Choose Season, with its season already set. A database of your own still needs its season (issue 277).
- `star_style` (star), on the Squads tab. Choose `asterisk` to mark the three best players of your own club with a white * after the name. With `asterisk`, computer clubs show only the original's * and no star (issue 249).
- The rest of the national cup and continental formats that 0.8.4 promised are not in this release. They stay on the Later list on GitHub.

## 0.8.4 (pre-release)

This release lets the game update itself from the next release on, adds colours for the places in league tables and new options for player and staff profiles, and fixes signings by very rich clubs and the sacking of national team managers after World Cup qualifying.

- The game checks once a day at start for a newer Bosman Edition and shows a notice on the start screen with its changes. On Mac and Windows, Update now downloads the new version, checks its signature, installs it and starts the game again. On Linux, Download opens the release page. Skip this version hides the notice until a newer release. The check sends no player data, never shows in a game and leaves saves, settings and databases as they are. The row Check for updates on the Network tab, `check_updates` (on), turns it off (issue 267).
- The Windows setup has a Season databases box, ticked by default. Untick it to leave out the season zips, which take about a third of the game folder. On an update with the box unticked, the setup keeps the season zips that are already installed, and Update now keeps your choice. A season with no zip says on Choose Season to run the setup again with the box ticked. The 2001/02 game needs no zip (issue 266).
- The side bar shows the Bosman Edition version, for example "Bosman 0.8.4", next to the original's "Version 3.9.68" (issue 252).
- `table_colours` (off), on the Graphics tab, colours the position of each club in the league tables by its place: Champions League, Europa League and Conference League places, promotion and play-off places, and relegation play-off and relegation places. A line marks where each group of European places ends. The places follow the rules of the season. It applies to the Overall view of the Table tab (issue 230).
- `show_ability` (off), on the Squads tab, shows a player's current ability and potential ability (1 to 200) after the Born line of his profile (issue 231).
- `hidden_attributes` is now a choice of three: `off`, `page` (the button and second page of 0.8.0) and `column`, which shows eleven hidden attributes in a fourth column beside the others. In the column, Important Matches is called Big Matches. An old `on` means `page` (issue 232).
- `staff_attributes` (off), on the Squads tab, gives human managers a Profile tab with their attributes, coaching style and preferred formation. A club chairman gets a profile with his views, such as Business Acumen, Patience and Ambition, and his name in the club's Non-Playing Staff list opens it. A human manager's ability and potential stay hidden (issue 233).
- The rule option `scout_role_offers` (off) lets you offer the Scout role to any member of staff but a physio when you offer a contract. As with every rule option, a game keeps the value it started with (issue 234).
- A club with a transfer budget above about 2.1 billion can complete a signing again. Before, every deal stopped with "do not currently have enough funds to complete the transfer", because the funds check read the budget as a negative amount. The board of such a club also no longer treats it as short of money when you ask for more transfer funds or give an ultimatum. Both fixes are in the original-faults group `money` (issue 281).
- Fewer national team managers are sacked after World Cup qualifying. The FA judged some nations that qualified as failures and could sack their manager. In the 2026 qualifying, the 6th and 7th South American nations now count as qualified. In the original-faults group `fa_verdicts`, an African favourite that wins its group and an Asian nation that qualifies from a final group count as qualified too. These two were faults of the original game (issue 282).
- Each save records the version of the game that wrote it.

## 0.8.3 (pre-release)

This release brings inflation closer to real football money, gives 14 national cups and all 24 Brazilian state championships their real form in each season, and fixes a save that could not be loaded after a cup draw.

- Inflation follows real football money more closely. Player values and fees now follow the highest real transfer fees of each summer, and wages after 2016 follow the pay of one player, not the total of the league. In 2026/27 the top values are about £90m, not £200m, and the top Premier League wages about £380,000 a week, not £670,000.
- With inflation on, a game that starts in a later season gives each club its cash at the money level of that season. Before, clubs kept the cash of 2001 while wages and fees rose, so a rich club could not afford good players.
- The J2 promotion play-off final of 2022/23 is played at the ground of the higher-placed club, as in real life. Before, it was played at a neutral ground.
- The J.League Cup of 2026 has the real rounds: four knockout rounds, then two-leg quarter-finals and semi-finals and a one-match final. Before, it played the 2025 rounds.
- The Croatian leagues send the real number of clubs up and down in 2005/06, 2008/09, 2009/10 and 2012/13. The Druga HNL play-off of 2005/06 is played, and the 5th of 2008/09 plays the Prva HNL 12th.
- The Greek second tier plays a relegation group of the 13th to 16th in 2010/11 and sends 3 clubs down in 2004/05.
- A 2001 game with changing rules on plays the Danish Super Cup of October 2001. Before, the first edition was in 2002.
- The KNVB Cup of 2003/04 starts with 80 clubs in round 1, and the six Dutch clubs in Europe enter in the round of 16.
- A Gold Cup qualifying tie no longer moves away from its dates because of friendlies that the game arranged next to it. Before, the 2017 play-off could finish after the draw of the finals.
- The Gold Cup preliminary rounds of 2021 and 2023 play on their real days, three matches a day at one ground, before the finals draw. Before, the 2023 finals could start with 13 teams.
- The OFC Nations Cup qualifying groups of 5 play two matches a day at one ground on the real days, before the finals draw. Before, each match moved to a day of its own, and the finals of 2004 did not use the winners.
- A 2001 game with changing rules on plays the OFC Nations Cup qualifying of March 2002. Before, the finals of 2002 had no qualifying.
- A Gold Cup with a group of three teams finishes, and the next Gold Cup is played. Before, the Gold Cup could stop after 2023.
- From 2022/23 the Russian Cup plays its real second stage. The 1sts and 2nds of the Premier League groups play an upper bracket, and the 3rds and the four winners of the regions path play a lower bracket. A club that loses in the upper bracket drops to the lower bracket, and the two bracket winners meet in a superfinal. Before, the 16 clubs played a straight knockout.
- In the Russian Cup groups from 2020/21, a match level after 90 minutes goes to penalties. The winner gets 2 points and the loser 1.
- The Russian Cup regions path has its real number of clubs in 2022/23, 2025/26 and 2026/27.
- The Russian Premier League and First League play their two-legged play-off in 2019/20 and 2020/21 too. The real ties were in the rules of both seasons and were called off.
- The Campeonato de Portugal quarter-finals of 2017/18 and 2018/19 are drawn, as in real life. Before, the clubs were seeded by their record.
- In the Taça da Liga groups from 2015/16, two clubs level on points, goal difference and goals are ranked by the average age of the players they fielded in the group, the younger side first, as in the real rules.
- With changing rules on, 14 national cups play their real rounds and entrant counts in each season from 2002/03: the FA Cup, the League Cup and the FA Trophy, the Coupe de France and the Coupe de la Ligue, the Portuguese, Polish, Croatian, Finnish, Welsh, Korean and Brazilian cups, the FAI Cup and the US Open Cup. Before, each kept one form in every season.
- With changing rules on, the state championships of all 24 Brazilian states play their real form of each season (groups, knockouts, finals and relegation) where it is known. Before, only eight states did, and the other 16 played one fixed form. A state with too few clubs in the database keeps the fixed form.
- The National League Cup of 2026/27 plays its quarter-finals on 19 January, its semi-finals on 9 February and its final on 16 March 2027. Before, it played them on the days of 2025/26.
- The Welsh League Cup is not played in 2026/27 and 2027/28, because the Welsh FA removed it from the calendar.
- When you terminate the contract of a player who has a transfer offer with part-exchange players, his open offers are withdrawn first, as for a player that a computer club releases. Before, a later step of such an offer could crash the original game (issue 132).
- The AFC Champions League qualifying of 2014 to 2027/28 and the preliminary rounds of ACL Two play the real fixed pairs, with the club of the higher-ranked nation at home. Before, the game drew the pairs and the home club by chance.
- In the AFC Champions League quarter-finals of 2010 to 2013, two clubs of a nation with three or more clubs left can meet, as Seongnam and Suwon did in 2010. Only a nation with exactly two clubs is kept apart.
- ACL Two 2027/28 has the clubs of its new slot list: one direct club for each of the ten top nations of each region, and a short preliminary round.
- The Copa Sudamericana of 2002 to 2008 plays the real bracket from the first knockout round, with the real home club of each first leg. From 2005 to 2007 the round of 16 has four Argentina v Brazil ties, and in 2007 and 2008 two clubs of one nation in the semi-finals meet there.
- A game saved with 0.8.1 or 0.8.2 in which the 2023 Gold Cup never ended plays on: the group of three teams finishes when the game is loaded, and the next Gold Cups are played.
- With changing rules on, Canadian players no longer count as foreign players at Toronto FC (from 2007), Vancouver Whitecaps (from 2011) and CF Montréal (from 2012). They still count as foreign at the clubs in the United States.
- A game loaded in the days before the KNVB Cup or Coppa Italia draw no longer damages the game at the draw. Before, the game could crash on the day of the draw, or a later save of it could not be loaded (issue 242). A save that already has this damage still does not load.
- The Recopa Sudamericana uses the rules of each edition: away goals and no extra time from 2005 to 2007, extra time and no away goals from 2008. Before, every edition went straight to penalties.
- The Australia Cup draws as the real one did: from 2014 to 2019 the top four A-League clubs each meet a state club in the round of 32, and in 2021 the first two rounds are drawn in four zones. A state club plays at home against an A-League club, and Wellington Phoenix and Auckland FC always play away.
- The A-League play-off for the Australia Cup pairs 9th v 12th and 10th v 11th (2025: 10th v 13th and 11th v 12th), at the higher-placed club in 2021 and 2022 and at a neutral ground from 2023. Some Australia Cup rounds moved to their real days, and the 2026 Victorian play-off takes two Victorian clubs.
- The 2007/08 A-League grand final is played at a neutral ground, as it was at the Sydney Football Stadium.
- In the Campeonato Cearense of 2021 and 2022 and the Campeonato Baiano of 2002, 2013 and 2014, the clubs that play the Copa do Nordeste skip the first stage, as they did in real life. Before, the game left out its best-known clubs, so a Copa do Nordeste club could play both.
- The Campeonato Paulista and the Campeonato Cearense start on their real days, mostly in the second half of January. Before, they started in late February, ran into the cup matches of their clubs and could end in June.
- The first leg of a two-leg cup tie no longer moves past its second leg when it meets another match of one of its clubs.
- A state championship match that a continental group moves keeps clear of that group's later matchdays. Before, it could move a week at a time with each matchday.

## 0.8.2 (pre-release)

This release makes days pass faster again with the same game and fixes faults in long games, loans, work permits, fitness after the league season, old saves and some cups of older databases.

- Days pass faster and the game makes the same decisions. Parts of the match engine, team selection and the AI transfer search now run as native code. On a Mac, 60 days of a season with every nation loaded took 319 seconds in 0.8.1 and take 267 seconds in 0.8.2, with the same save at the end.
- The Copa Sul-Sudeste no longer stops at the end of 2027/28 and holds up the Brazilian league.
- A new game with changing rules on no longer plays cups whose matches fall before its start date, with clubs and a winner that the game made up. A 2026 game, for example, played the Brazilian regional cups and the Supercopa do Brasil of February to June 2026 before its first day. The game now starts with the next edition of each such cup.
- A super cup that finds no clubs at its season change, such as the Supercopa Argentina of 2013 in some 2010 games, is no longer left with an empty club list. A save made after that change stopped with the Cup..cpp 5246 box, and with no save the final stopped with the match_eng..cpp 612 box.
- Gold Cup qualifying of 2024 and 2026 draws every tie, so no nation gets a bye.
- Players of a club that still has a final or play-off after its league season ends keep training until the club's last match. Before, they lost fitness as if on holiday (issue 225).
- A player on loan keeps his work permit renewal. The matches he played on loan counted as missed games (issue 203).
- With hidden attributes on and attribute groups off, the player profile keeps the original's layout (issue 227).
- A save of 0.7.3 or older with the MLS season in the original's form no longer stops with an error at the MLS All-Star game of 2030 (issue 207).
- A loan line to a club with no nation in the December 2025 database no longer puts a player twice in one squad and shows the match_man..cpp 1225 box (issue 132). A save that already holds a player twice in one squad is repaired when it loads.
- Virtual players leave AI squads after a transfer. They could show the Database..cpp 6390 box at a save.
- The history of a competition with no stats, such as the Spanish Lower Division, opens without the file_llist..CPP 554 box.
- The J1 and J2 leagues no longer stop after 2022 when a J2 play-off semi-final moves past the draw of the final.
- In games of older databases, the Copa do Nordeste goes on after 2025, and the AFC Champions League Two of 2026/27 fills all its places.
- The AFC Champions League of 2008/09 to 2010/11 puts the club of India in the West of the qualifying play-off, as in the real editions. With the places of older databases now filled, its draw had failed and the cup ended after the first round.
- The rules table says that the Copa de la Liga Profesional was not held in 2026/27 and 2027/28.
- Opening the Bosman Edition Options box and moving between its tabs no longer changes the game. Before, the box left the memory of the game in another order, so the same game could save different club and staff history.

## 0.8.1 (pre-release)

This release makes days pass faster with the same game, plays the new MLS format from 2027/28, and fixes faults in later start seasons, Brazilian state championships, loans from the season databases and an old save of the OFC Nations Cup 2008.

- Days pass faster and the game makes the same decisions. On a Mac with no other work, one season with every nation loaded took about 40 minutes in 0.8.0 and takes about 15 minutes (896 seconds) in 0.8.1. The Mac version is also a profile-guided build. Windows and Linux get the same code changes but not the profile-guided build, and their speed-up was not measured.
- A database folder in `Databases` is found when its files sit in a folder one or two levels below it, for example `Databases/Feb 08/Feb 08` or `Databases/Feb 08/Data`, as a zip often unpacks. When a folder lacks some database files, the Custom database tile names the folder and says how many of the 20 files it holds.
- Later start seasons: Serie A 2026/27 held the reserve sides of Cosenza and Genoa, and 9 other start seasons had wrong clubs in a top division. A free place in a top or second division now goes to a club of the division below, never to a reserve or youth side.
- Calendar-year leagues (Sweden, Norway, Finland, Japan, Korea, MLS and Russia to 2010) start with the clubs of their own year. A 2007 start left GIF Sundsvall and IFK Norrköping out of the Allsvenskan.
- Later start seasons move every history year to the start year. Years up to 1900 did not move, so early cup winners sat in the wrong year.
- Later start seasons no longer use the fixed years of a 2001 start when the game makes dates of birth and contracts. Some staff were 60 to 104 years old, and almost every contract end date of the database was lost: a 2025 start kept 6,330 of them and now keeps 44,256. A 2001 start is unchanged.
- Starts in 2007 and 2008 take most player careers from the later Update Team databases. Before, a 2007/08 game showed many careers a year late, for example Ballack at Bayern and Shevchenko at Milan in 2006/07. About 1,700 careers that no later database holds stay as they were.
- A loan line of a season database that names a player's own club, or no club, no longer makes a loan to his own club or puts a coach in a squad. This was the cause of the error box "Database..cpp 17353" in a 2011 start.
- Brazilian state championships: ties of a later stage no longer move past the end of the season when a club plays the Copa Libertadores, so every state has a champion. Stages that ran side by side in real life start together, and the Campeonato Carioca 2021 ends in May.
- MLS from 2027/28 plays the format that MLS announced on 3 December 2026. The 30 clubs play in five divisions of six and one table, with no conferences. Each club plays its division rivals home and away and every other club once, 34 matches in all. The ten divisional matches make the Division Series table, and its five division winners go into a play-off of 16 with the 11 best other clubs of the one table. The first round and the quarter-finals have two legs, and the semi-finals and MLS Cup are one match at the higher seed. Later seasons keep this format. The 2027 Sprint Season and the move to a July to May season stay as in 0.8.0. The source does not say whether a level two-leg tie goes to extra time or straight to penalties: the game plays extra time and then penalties, with no away goals.
- The Russian First Division of 2020/21 plays all 42 rounds with its 22 clubs. Four clubs played no match before.
- The Copa do Nordeste of 2018 to 2022 starts its knockout rounds in the year before its edition. Those rounds got no matches, so the cup stopped and every later edition waited. They are played now.
- The Taça da Liga of 2022 kept a club that its draw left out, so it held 35 clubs where it has 34.
- The new cups of 0.8.0, for example the Copa do Nordeste, name 12 substitutes on the bench where their rules say so, and not 7.
- A save of 0.8.0 or earlier with the OFC Nations Cup 2008 set up by an old version crashed in June 2008 during Processing Competitions. The save is repaired when it loads (issue 151).
- The history of the October 2026 database gives the Africa Cup of Nations 2025 to Senegal, with Morocco second.

### Known limits

- In a game played on into 2027/28, the Copa Sul-Sudeste can stall at the end of that season. The fix comes in 0.8.2.

## 0.8.0 (pre-release)

This release holds league, play-off and cup formats that were planned for 0.7.4, and the features that were planned for 0.8.0: a Rules tab with rule options, inflation, real new players, a Quick result button on match day, a Faster commentary step, new attribute colours and many screen options. It adds 37 rule options and 17 other lines to `settings.txt`. Every rule option is off by default.

This release had much less testing than the earlier ones, so there will be bugs. The Windows and Linux versions were not run on real machines. Make a copy of your saves before you update. If something goes wrong, please report it with the save that shows it.

Saves from 0.7.2 and 0.7.3 load in 0.8.0 (one save of each was loaded, saved and loaded again). Do not open a saved game of 0.8.0 in an older version. A season game saved by 0.8.0 can show an error box in an older build (box at 0x43cdf3). With every rule option off and Changing rules off, the first season of a 2001/02 game plays as in 0.7.3 (see Tests).

### Rules tab and rule options

- The Bosman Edition Options box has a new Rules tab, and Setup Game has a Rules button that opens it for the new game. The tab holds 37 rows under six headings: Contracts and transfers, Loans, Players and regens, Manager, Match engine and Money. It scrolls.
- A rule option is off by default. It is set when a new game starts and is saved with the game, so one save keeps one set of rules for its whole life. In a running game its row is grey and shows the value of that game. A click on the buttons beside it changes the default of the next new game.
- A save from 0.7.3 or earlier loads with every rule option off. A save with all rule options off holds no rules part. A damaged rules part stops the load with a message, and a rules part from a later version goes back into the next save unchanged.
- In a network game the host's rule options apply. A player who joins sees the rules as text only.
- Every option of the game has a row in the Options box, so `settings.txt` is never the only place to change one. The new display options sit on the Graphics tab (attribute colours, text size, side bar text, rating colours, card icons, assist icons), the Squads tab (stars, squad numbers, position colours, key and hidden attributes, clean sheets, scout rating, Best XI planning, squad columns, goal difference) and the Game tab (any club finances, pause on injury).

Contracts and transfers

- `no_unprotected_contracts` ("No unprotected contracts"): no contract becomes unprotected, for every club, human or computer. Wages, contract lengths and transfer windows stay as the regulations set them, and the news about the regulations keeps its text (issue 107).
- `hide_private_bids` ("Hide private bids"): a bid by a computer club for a player on your shortlist stays private, so the club can sign him with no news item to you. News of big completed deals stays (issue 124).
- `no_foreign_limits` ("No foreign player limits"): takes away the squad, match-day and non-EU limits in every nation and in the European cups. Work permits, age rules, the Basque club rules and the loan rules stay (issue 73).
- `no_work_permits` ("No work permits"): no player needs a work permit. The list of permits is still kept, and the news of the post-Brexit rule is not sent (issue 212).
- `young_players_accept` ("Under-18s consider offers"): a player under 18 weighs an offer from a club on another continent as a player of 18 or over does (issue 213).
- `fewer_rejections` ("Fewer rejected offers"): the board no longer stops a purchase far above the player's value or a sale far below it, and a player who joined a short time ago does not refuse a move at once. The refusal of a fee above 1.1 times the transfer budget stays (see Known limits).
- `players_ask_wanted_wage` ("Players ask for the wage they want"): the contract screen always names the wage a player wants, except for contract type 1. The original names it only when the player is interested and the wage is under 175,000.
- `half_signing_fees` ("Half signing-on fees"): the signing-on fee that a player asks for is halved. Offers of computer clubs and the contract judgement use the same value.
- `no_budget_nation_bias` ("No nation bias in transfer budgets"): transfer budgets lose the extra reserve for Germany, the caps for nine nations and the cuts for 16 nations. The forecast of income by nation stays.
- `far_future_transfers` ("Future transfers further ahead"): a `FUTURE_TRANSFER` line of `player_setup.cfg` takes a year after 2010.
- `january_transfers_cl` ("January signings in Champions League"): a player who joined in January of the year counts as registered in the Champions League.
- `short_fa_appeals` ("Shorter time limit for FA appeals"): a hearing of an appeal comes 2 days ahead and not 2 to 21 days.

Loans

- `non_eu_loans` ("Loans of non-EU players"): the Loan action accepts a player who needs a work permit, and he gets the permit when he needs one. Computer clubs loan such players too.
- `no_eu_loan_rule` ("No EU-only rule for loans"): a player on loan at your club needs no permit to play. Computer clubs take such loans too.
- `more_loans` ("More loans per club", off, 2 to 9): England, Ireland and Italy allow at least that number of loans. The English message names the new number.
- `no_loan_4_month_limit` ("No 4-month limit for loans"): a loan in England or Scotland can run to the end of the season.
- `loans_in_europe` ("Loan players in European cups"): a player on loan can be registered for a European cup. A computer club does it only when the loan contract has the cup clause.
- The original game has no loan protection, so this release has no option for it (issue 214).

Players and regens

- `load_all_players` ("Load every player"): a new game loads every player of the database, also when you choose few nations. The new game takes longer and the saves are bigger (see Tests for the one measured start).
- `regen_fixes` ("Regen fixes"): a new player no longer joins a club that has 45 players or more. Older new players of a nation that is not loaded get the young ages. The Positioning of a new player is rolled again from the 2001 spread of his position, so it no longer grows with every career (issue 129).
- `no_attribute_masking` ("No attribute masking"): your screens show the attributes that the original hides from your manager. No computer decision changes.
- `players_of_any_age` ("Very young and older players"): players aged 10 to 60 and other staff aged 16 to 90 keep their birth dates at a new game. A player of 46 to 60 is not put on the retirement list.
- `retirements` ("Retirements", off, fewer or none): fewer means no retirement before 34, and 37 for goalkeepers. None means no player retires. Almost no new players come through, because a new player takes the data of a retired one. Retirements by injury stay.
- `managers_retire_later` ("Managers retire later"): staff who do not play retire at 65 plus a random 0 to 9 years without a club and 70 plus a random 0 to 4 with one. It covers coaches too.
- `regens_strong_nations` ("Older regens in stronger nations"): an older new player with a potential of 120 or more goes to a random nation of reputation 7,500 or more. The nation of the retired player no longer decides.
- `more_regens` ("More regens at a new game", off, 1.3, 1.5 or 1.9): the number of made-up players at a new game is 1.3, 1.5 or 1.9 times the original's, as far as the tables have room.
- `brazil_common_names` ("Common names for Brazilian regens"): a new Brazilian player gets a common name from the 3,330 Brazilian rows of the name table.
- `b_team_clubs_50` ("Clubs with B teams load 50 players"): a club with a B team loads 50 players at a new game.
- `no_position_complaints` ("No complaints about a new position"): a player does not complain when you train him in a new position.
- `real_new_players` ("Real new players"): see Real new players below.

Manager

- `easier_jobs_abroad` ("Easier jobs abroad"): a human manager gets, for a club of another nation, the higher of his score and his score as a manager of that nation. It covers clubs only, not national teams, and not the sack test.
- `manager_potential_grows` ("Manager potential grows"): your manager starts with ability 10 and potential 10 at his first club. After a win in a competitive match each of them rises by 1 with a chance of 1 in 3, and after a draw or defeat with a chance of 1 in 10, up to 200.
- `manage_any_team` ("Manage any team"): Apply for Job, Take Control and Job Information cover every club of every league the game loaded, also a background league, so the club plays its matches. Clubs of nations that were not loaded stay closed. A club must still be vacant, and no computer club offers you a job unasked.

Match engine

- `creativity_marking_fix` ("Creativity and marking fixes"): a player with a CA of 125 or more has his Creativity used as it is, where the original read a stale Reflexes value. A sum for Positioning or Marking above 127 is stored as 127, where the original wrapped it to a negative number (issue 130).
- `fitness_fix` ("More real fitness"): players do not lose condition in the close season, and players of clubs in nations that are not selected do not lose it in their own spring. Contracts, transfers and injuries keep the original's seasons.
- `goalkeeper_fix` ("Handling and reflexes less linked"): a goalkeeper keeps the Handling and Reflexes he has. The original takes half of the two from both, which ties them together.

Money

- `inflation` ("Inflation"): see Inflation below.
- `first_season_tickets` ("First-season ticket money"): clubs get season ticket money in the first season, week by week as in every later season. In the original the holders take their seats in the first season and the money does not come. With the option off the first season is the original's (issue 131). A nation whose season is under way at the start gets nothing in that season, and a save from the middle of the first sales gets nothing for those sales.

### Inflation

- New option `inflation`, off by default. With it on, wages, transfer fees and club income grow each 1 July by a table of the real growth from 2001/02 to 2026/27. The table has three series (wages, transfer fees, club income), the same for every nation, with 2001/02 at 1.00. No series falls, and after 2026/27 the last level stays.
- It covers the values and asking prices of players, wage demands, board budgets, gate money, TV and prize money, merchandising, season tickets, fines and fixed costs. Club income follows the higher of the income level and the wage level. A weekly wage stops at 2,000,000 and a fee, value or prize at 500,000,000.
- A game that starts in 2026/27 starts with 2026 money. At a new game the database wages of players and staff get the wage factor of the start season once: 1.00 in 2001/02 and 7.08 in 2026/27. Club cash from the database keeps its value. No sum gets a factor twice. A load of a save does not scale again.
- The level follows from the game date and the start season, works with Changing rules on or off, and is not saved.
- Not scaled: the thresholds for news of record fees, the steps of appearance money, the wage floor of 55, the cap of 5,000 on an amateur regen, the rounding steps of fees, and private treatment costs (issue 65).

### Real new players

- New option `real_new_players`, off by default. A real player takes over a new player that the game makes when an old player retires, and joins his real first club. If that club has 50 players, he joins a club of his nation. The world keeps its size.
- The list holds 3,734 players. They are newcomers after 2001 who later reach a current ability of 140, and players first seen from 2022 with a potential of 170 or more by the age of 21. Players born before 1980 are not on it. He joins in the season of his real entry or in the two seasons after it, with the highest potential first. In an old save, a player whose time has passed does not join late.
- Each player has his own attributes, a real birth date, nation and potential from the season databases. His game potential is the highest current ability he reached at 24 or older, else his latest potential from 22, else his highest potential.
- The name tables get blank rows (2,560 first names, 4,096 second names and 1,024 common names) that real players use. The rows are fixed for each save.
- Start New Game loads the database again when `real_new_players` or `load_all_players` has changed since the last load.

### Match day

- Quick result: a button in the left bar of the match screen, before kick off. The engine plays the whole match with no commentary, and the result counts as a normal match. It makes substitutions, injury and red card changes and picks the shoot-out takers, as it does for a manager on holiday. Your tactic and set piece takers stay. It is not offered in a network game or when two human managers watch the match. Background matches are not played by the click.
- Faster: a new commentary speed between Very Fast and Fastest, at 15 percent of the normal pause. Space cycles from Faster to Very Slow, as it does from Fastest.
- New option `pause_minor_injury`, off by default ("Pause on injury" on the Game tab): the match pauses and opens your tactics after a minor injury of one of your players.

### Display options

- `attribute_colours` has three values: `off`, `bosman` (the colours of earlier versions) and `classic` (dark red for 20 down to grey for 1). An old `on` means `bosman` and an old `off` stays `off`. The default is `bosman`.
- `star_players` (on by default): a star beside the three best players of a squad list, by the best XI rating, which uses only the attributes your manager can see. An injured player can be a star. It changes no decision.
- `text_size` (`normal` or `large`): large text is 1.2 times bigger in widescreen. It is read at start.
- `side_bar_text` (`normal` or `large`): the items of the side bar in a bigger font, in widescreen. An item that does not fit keeps the normal font.
- `rating_colours` (off): match ratings in red below 5, amber at 5 and 6, light green at 7 and bright green from 8.
- `card_icons` (`normal` or `small`): narrower card boxes in Player Ratings.
- `assist_icons` (off): a column in Player Ratings with an A for each assist, up to three, then "Ax4" and so on.
- `goal_difference` (off): a GD column before Pts in league tables, also Home and Away tables and group tables.
- `squad_columns` (`two` or `three`): three columns for the Position(s) squad view, in widescreen only.
- `position_colours` (off): the positions of your first eleven in the squad list, and the names on the Best XI cards, in green for 15 or more, amber for 10 to 14 and red below 10.
- `key_attributes` (off): the key attributes of a player's main position in light cyan on his profile. It shows no value that the game hides.
- `plan_injured` (off): Best XI counts injured players as fit, for planning. It does not change Pick best team.
- `hide_grey` (off): Best XI leaves out players who cannot play the next match for a reason other than injury, such as national duty, a ban, a loan or the competition's rules.
- `hidden_attributes` (off): a button on the attribute table of the profile opens a second page with the attributes that the original hides, such as injury proneness, consistency, ambition and loyalty (issue 122).
- `clean_sheets` (off): clean sheets of goalkeepers, counted from now on and shown in a CS column in place of the shots on target percentage. A keeper who is substituted, sent off or comes on gets none for that match. A career from before the option shows "-" in the total (issue 104).
- `scout_rating` (off): the stars of the last scout report on each player, kept from now on and shown at the end of the Born line of the profile (issue 74).
- `any_club_finances` (on): the Finances & Info page of any club shows its finances, as your own club's page does. The club of another human manager stays private.
- The bid screen holds ten more amounts in each amount list (issue 217).
- A list of all open jobs in one view, with the text "There are no open jobs." when it is empty (issue 219).
- Search results mark good players in white (15 or more) and weak players in grey (8 or less) in the name, when attribute colours are on (issue 220).
- A new manager with a first name only is accepted and kept as the second name (issue 221).
- Squad numbers from 1 to 99 (`squad_numbers_99`) stays as in 0.7.3, off by default.
- New key N: it opens the news screen when the red You Have News alert shows, and on the news screen it shows the next unread item (issue 209). It works with the shortcuts option.

### Saves and screens

- Setup Game, the front screen and the Load list: a Restore Last Saved Game button loads the newest save. The Restore and Delete lists show the newest save first (issues 77 and 78).
- The window answers clicks, moves and Quit while the game works, within 50 ms. Key repeats during work are dropped and pointer moves are merged (issue 84).
- The Options box scrolls when a tab holds more than nine rows, and keeps its place after a click.

### Speed

- The sort of the shortlist rows and the search of a shortlist run as code of the host with the same results, in the routines at 0x757ea0, 0x844740, 0x83b670, 0x4b0810 and 0x7c6d40. `RECOMP_QSORT=original` turns this off and `RECOMP_QSORT=check` compares each call.
- This is the sort and search part of issue 76 only. The work on several processor cores is not in this release, and issue 76 stays open for it. No file buffers and no date helpers: the date routines were already fast, and a second buffer would move the report of a full disk to a later call.
- No before and after figure of a new game or a holiday was measured for this release. A benchmark script is in `tests/seasons/speed_bench.py`.

### Real formats of leagues, play-offs and cups (from the planned 0.7.4)

In a season game with Changing rules on, the game plays more of the real play-offs, play-outs, splits, stages and cups in their real seasons, and 14 cups that it did not hold. Of 193 items on the list, 127 are done, 16 are accepted as they are and 50 are open. Open items are listed under Known limits. A new check compares the format rows of the rules table with what the game plays.

- Play-offs and play-outs: a play-off of 3 to 8 clubs with byes, one-leg rounds and a final at home, away or on neutral ground, and a play-out of two clubs, with a points-gap rule. A play-off whose winner takes a continental place. Groups after the season, and finals between stage winners. England (the Championship play-off of six from 2026/27), Scotland, Germany, France, Italy (the Serie B promotion play-off and play-out, and the 28 clubs of the Serie C play-offs), Spain, Portugal, the Netherlands, Belgium, Greece, Croatia, Denmark, Norway, Sweden, Finland, Russia, Turkey, Poland, Northern Ireland, Ireland, Wales, Japan, South Korea, MLS, the A-League and Argentina play the forms of their rows where they are built. Argentina plays the Reducido and the promoción of 2004 to 2006.
- Brazil: the state championships of São Paulo, Rio de Janeiro, Minas Gerais, Rio Grande do Sul, Paraná, Bahia, Pernambuco and Ceará play forms by season. Of 208 rows in those states, 83 are exact, 57 use a level rule that no source proves and 68 are open. The other 16 states keep the 0.7.3 form. The 57 rows are listed in `docs/research/bra-states/not-exact-rows.txt`.
- Cups: one cup engine takes the entrants, rounds, byes and groups of each cup by season. A cup keeps its real size, and a missing club place goes to a club of the same nation, from the divisions nearest to the real entry level. In the eight cups that this applies to, 3,123 of 15,990 places over 179 editions are filled that way (the Emperor's Cup 669, the Danish Cup 653, the Belgian Cup 577, the Russian Cup 425, the KNVB Cup 370, the Greek Cup 229, the Turkish Cup 194 and the J.League Cup 6). Counts per edition are in `the research notes`.
- Cups and super cups that the game did not hold now play: among them the DFL-Supercup, the Taça da Liga, the Liigacup, the Svenska Supercupen, the Croatian and Danish Super Cups, the Supercopa do Brasil, the Supercopa Argentina and Trofeo de Campeones, the Copa de la Liga Profesional, the regional Brazilian cups, and the Copa Argentina and the Australia Cup (with a part open, see Known limits).
- Calendar moves take place at the season change of the real year: Russia moves to an autumn-to-spring season through one long 2011/12 season, and Ireland, Argentina, Japan and MLS move in their real years.
- Tie rules come from a table by competition and season: golden goal, away goals, replays and penalties. The Champions League final no longer uses the golden goal after UEFA ended it in 2004, and away goals end at their real end date in the Belgian Cup and elsewhere (issue 223). A silver goal plays as full extra time, because the engine has none. The bench and the substitutes of each cup follow the season too (issue 224).
- Asian, South American, North American and Oceanian club competitions, the Nations League play-offs, the Asian Cup of 16 teams and the qualifying of the international finals follow the real shapes by season (issue 193).
- The Copa Libertadores and Copa Sudamericana places of Brazil, and the AFC Champions League places of Japan and South Korea, go to the clubs that earned them. Before, small clubs could take them from about 2013 on, because the leagues cleared their last season's table before the places were drawn.
- Foreign player limits: Poland's "no limit" rows lifted only the match limit, so the signing caps of 5 stayed and a Polish club with no foreign player could not sign one. Fixed at the cause, which also stops "no limit" values of 255 from reading as -1 in Turkey in 2011 and 2012, Japan from 2018, South Korea from 2025 and Russia 2001 to 2003. The Turkish limits of 2026/27 follow the statements of the Turkish federation (issues 200 and 205). The Turkish rule that 4 of 14 are born 2003 or later is not in the game.
- Country protection: two clubs of one nation never meet in a UEFA qualifying or play-off round. The original draws such pairs, so this acts in season games only. The Intertoto Cup is left out, because no source gives a rule for its draws (issue 68).
- Polish regens get Polish names. The original builds its name index with one run of rows for each nation and keeps the last, so a database that adds rows of a nation at the end of a table gives that nation a short run. Each nation with rows in two places now uses its longest run. In a test from the 2006/07 database, 98.9 percent of 714 new Polish players had Polish surnames and first names, against 0.0 percent of the surnames in 0.7.3. This acts in season games only (issue 202).
- The Regionalliga of 2001/02 to 2007/08 is called Regionalliga in a season game (issue 206).
- International draws: a final that an old build left at the year 2200 is moved to its real year at load, unless 2200 is its real edition. Before, a long game could draw the 2034 World Cup in 2199 and leave all internationals as friendlies (issue 207). The fix was proved on a forum save of January 2041. We do not have the save of the reporter.
- The cause of the box "index.cpp 5809" is the key id check at the start of a season. It came after a save made by 0.6.0 that was incomplete, which 0.6.1 refuses to load (issue 134).
- The Russian schedule block holds 31 match days in every game, with Changing rules on or off. Only the allocation grows, and the same-save set shows that no result changes.

### Faults found by test games and fixed

- The Japanese tables of 2026 (the J3 clubs raised the J2 table from 20 to 40 rows, and the J1 form played as the J2 form).
- The Asian Cup qualifying used the record of the UEFA Nations League, so a load gave its file to the Nations League (heap full at a load of July 2003). It has its own record now.
- The Belgian third tier jumped through a stage that its own form does not have (May 2017 in a 2016 game, and day 122 of 2026 in a 2025 game). Its honours of a structure of its own come from the table now, which also fixes a crash at the season end.
- The Northern Irish league of 2020/21 tested the play-off code and not its words, and stopped in April 2021 with the box "nir_first.cpp 610".
- The Turkish third tier of 2006/07 did not count the matches of a class again when its form followed another form.
- The OFC Champions League of 2022 never started, because a day that its own rules hold back stopped the edition at the season change.
- AFC Champions League Two with empty places stopped a 2025 and a 2026 game.
- The Argentine, Finnish and Russian leagues stood still in some starts.
- Willem II counted as a reserve side in the shared test (also in 0.7.3).
- A fault of the original: the last run of each name table gets no index entry (item 305, open).

### Crash hunt

- Argentine Second Division and Primera average points (0x409c20): the stage index was reused by the club search, so the loop could read a cup stage as a zone. The loop now stops at a stage that is not a league stage (issue 132).
- `virtual_staff.cpp` error 195: no path in a base game. The 0.5.0 guard stays and now writes a line to the log.
- `transfer_manager` with no player record: reachable. A null means the offer's player has no selling club, so there is no list to clear. The 0.5.0 exit is the right result and now writes a line to the log.
- The Dutch top league function that returns 0 (0x5f73d0): no path found, cause unknown. Both lookups write a line to the log.
- Match engine error 1225: the cause was fixed in 0.6.2 and no log has shown the box since.
- A human "terminate contract" (0x4e5610) leaves part-exchange offers open. Closing them would be a rule change, so it stays.
- The original sums a random subset of the three Argentine zones in the average points. Summing all three would be a rule change, so it stays.

### Known limits

- A 2003 start gives the American place of the 2005 Copa Sudamericana to Real Salt Lake, which is wrong.
- Brazil: only the eight state championships above play forms by season, and of their 208 rows 125 are not exact (see above).
- A play-off against a division that the game does not hold is not played, and the place goes to a club with no division. This covers Scottish League Two, the Segunda Divisão B tie with the Açores champion, Polish third-tier play-offs, the K League 1 relegation play-off, the J2 22nd against the JFL runner-up in 2012, and others (rows P02, P25, P38, P45, P46, P48, P52, P54, P56, P58, P60, P61, P69, X13 and X18).
- K League splits play one table where the database holds too few Korean clubs.
- Seasons of 2019/20 that were cut short play in full, then take the real end rules.
- Leagues hold fewer clubs than in real life only where the missing clubs are absent from the database by name: the K League, the Portuguese third tier, Série C, the Danish 2nd Divisions and the Turkish third tier. In the Portuguese 2007/08 season 21 of 60 clubs go down, against 20 of 55 in real life.
- Cups keep their real size and fill missing places with other clubs of the nation, as above. Clubs with no nation in their record stay out of the new fields (nine Turkish clubs, the Danish KB, Odder, Dalum and others).
- Forms not built: Copa del Rey 2005/06, the Finnish Cup 2018 and the Irish Cup 2002/03 and 2003/04 (the engine has no bye in a round with new clubs). The Turkish Cup 2024/25 and 2025/26 league phase, the Greek Cup league phase from 2025/26, and the Russian Cup bonus point and two-path bracket from 2020/21. The Dutch best of three in the European play-offs of 2008/09 and the promotion play-offs of 2005/06 to 2008/09. Belgium: third tier groups of 15, 18 and 19 clubs, the third place match, the 2023/24 play-off and the second tier final round of 2009/10. The Swedish Division 2 groups of 2005 and the Finnish zones of 2002. The J2 and J3 of 2026 where the database lacks clubs. The March 2026 qualifying ties, the Nations League C/D play-offs in a 2025 start and the Asian Cup qualifying joint with the World Cup. The Danish 1st Division split from 2020/21. The cups of 2001/02 keep the class form, and so do the Danish Cup to 2005/06, the Belgian Cup to 2011/12 and the Turkish Cup from 2012/13 to 2016/17.
- Built with a part open: cup fields matched by a program, so a wrong match is possible (the Welsh League Cup wildcards, the EFL Trophy and National League Cup invited clubs, the Scottish Challenge Cup with ten lower clubs, the AFC cups' brackets and home sides, the Sudamericana bracket of 2002 to 2008, the Copa Argentina draw pots and the Australia Cup federation quotas).
- The Belgian third tier of 2019/20 sends two clubs up, where four went up in real life. From the second edition of a game, the game's own state champions take the places of the Brazilian regional cups. The AFC Champions League Elite of 2027/28 gives Saudi Arabia and Japan 4 places plus 1.
- The Russian second tier of 2020/21 plays 18 clubs of the real 22. A start in 2025 gives the Finnish second tier no relegation tie in its first edition. A start in August of an Argentine calendar year plays the rest of that year only. When no club of the Libertadores qualifying is left, a club of no cup can enter, and the other way can show an error box.
- A game that starts in 2014 in Argentina keeps the old calendar until August 2016. With Changing rules off the calendar change does not run in starts 2015 and 2020 to 2026, and a 2020 start has no league until January 2021.
- MLS 2027/28, the Dutch and Belgian leagues 2027/28 and some other rows after the last known season keep the form of the year before. The cups table of 0.7.3 still acts with no rules table.
- Details with no source, played by inference: away goals in many two-leg ties (Croatia, Greece, Denmark, Norway, Russia, the K League, the A-League), the hosts and dates of some matches, the sections of the Scottish Challenge Cup and the Welsh cup, and penalties after 90 minutes in the Challenge Cup.
- The Serie B level-points rule has unit tests only. The Recopa (C28) was read in the code and no game ran it.
- Fewer rejected offers: the second budget stop of the original (a fee above 1.1 times the transfer budget) stays.
- Rule options that the tests could not see take effect: `no_unprotected_contracts`, `hide_private_bids`, `players_ask_wanted_wage`, `half_signing_fees`, `no_budget_nation_bias`, `january_transfers_cl`, `short_fa_appeals`, `no_position_complaints`, `no_attribute_masking`, `manage_any_team` and the permit part of `non_eu_loans` and `no_eu_loan_rule`. They run and are set, and the code was read against the original's functions. Their effect in play was not seen.
- `short_fa_appeals` and `no_position_complaints` act only when a human fines a player, gives a press talk or trains a player in a new position.
- `retirements = none` empties under-21 squads over time. With `players_of_any_age` a player over 45 may play on until 61.
- `more_regens` takes the literal factors 1.3, 1.5 and 1.9.
- `b_team_clubs_50` showed its effect in a 2001 game only. In a 2010 game no pair stood over 48 players.
- Real new players: one row of the list (Eliseu) has a wrong first club, a Portuguese player at Atletico Mineiro. The list leaves out the October 2003 and September 2005 databases as sources, so some players enter late. Two players whose names match a 3.9.68 player with no birth date are kept (Curtis Davies and Filip Djordjevic), and about 600 players have a game potential below the current ability they had when younger.
- Inflation: in a game from 2026/27 a few clubs go further below zero than without it, and the ground upgrade at promotion counts seats twice in the original (0x599e9d), also with every option off, so a promoted small club pays more than its new ground needs. With inflation the cost scales with the rest.
- The newest save with unreadable news loads an older save at Restore Last Saved Game.
- A club that joins MLS in a running game can start with a thin squad (item 294), and a new game that starts in the season of a July finals tournament plays that edition again in its first year (item 303). Both are from 0.7.3.
- A 0.7.4 item is not yet proved in play: the 2006/07 game past 21 June 2008 (issue 151 is not reproduced and its reporter's save is not here).
- Windows and Linux: the Windows version was tested under Wine (start, new game, save, load, a two-game network run), and the Linux AppImage was started in a container (new game, four days, save). Neither was tested on a real machine of that system.

### Tests

- 215 of 215 ctests pass on the Mac on the final code.
- The same-save set against the 0.7.3 build, with Changing rules off, every rule option off and display options at default, run on the final code: start.sav 32 checks, prematch.sav 32 checks, new games 30 checks, all equal. With Changing rules on the one difference is the planned one in a 2001 game: the third qualifying round of the Champions League draws with country protection, and the Asian club records are new.
- Loads: a 0.7.3 save plays 3 days and saves, a 0.7.2 save and a 0.7.3 all-nations mid-season save load and save at day 0, and all rule options on saved, loaded and saved again give equal parts. A rules part that is too short, longer than the file or version 0 gives a box and no load. A rules part of version 2 with an unknown id loads and is written back equal.
- Season games with every rule option off ran from the 2001, 2010, 2016 and 2025 starts for two to three seasons each, with a save and load each July. All passed.
- Option block A (17 rule options) from the 2010 database for three seasons and block B (32 options, with `load_all_players`, `more_regens` 1.5 and `more_loans` 5) from the 2016 database to July 2019 passed with no box and no stuck league. A new game of block B with England only took 109 seconds to the first news, and 3 days took 10 seconds. A block A start took 17.3 seconds. No figure with `load_all_players` off on the same database exists.
- Inflation and real new players together, from 2001/02 to July 2005: no box. 571 real players joined by July 2005, 3 of 150 due were missing, and the all-off control passed. A 2026/27 game with inflation on ran one season with no box. Clubs in debt 3,037 (off 3,087), one club above 250 million (off none), the English top division median balance 69.2 million (off 26.2 million), the lowest balance Chelsea at -36.9 million, clubs below -5 million 99 (off 3), and a weekly wage sum of 591 million (off 87 million).
- Real new players, compressed entry (2001/02, all nations, 31 days): 3,137 of 3,734 joined, 1 was held, and 596 did not join because the test ran out of free agents to take over (250 a day, then 1 a day). No wrong birth date, potential or attribute range, and no club over 50. The attributes of the 596 and of the famous names were not checked against the database.
- Quick Result: 12 of 12 matches in a row from one save (friendlies, the Charity Shield, a Premier League home and away match, a Champions Cup group match). No box, and the saved tactic, captain and set pieces equal after each. No extra time, shoot-out or two-leg tie came up.
- Screens: the Rules tab and its scroll, Setup Game, stars, the three attribute colour values, rating colours, small cards, the assist mark, the GD column, three squad columns, large text, position colours, key attributes, the hidden page, any club's finances, open jobs, Restore Last Saved Game and the newest-first lists, Faster and Quick Result were looked at in classic and widescreen. Four faults of the first round (clean sheets on the wrong page, garbage in the bid amounts, a missing side bar label, cut labels in classic) were fixed and passed again.
- Not run: the pause on a minor injury (the match stops and no injury line was shown), the wheel in the Options box, a cup tie table with GD, the second yellow card, a Quick Result with extra time or a shoot-out, search marks on a hidden-attribute player, reserve team stars, a job list over 100 rows, a window check while a holiday runs, a network game with rule options on, the speed figures, the 2025 soak beyond July 2028, and the long effect of the regen and goalkeeper options over ten seasons.
- Effects per rule option were checked in games of one seed.

## 0.7.3 (pre-release)

Leagues play their real promotion and relegation places in more nations, and closed leagues such as MLS and the A-League take and lose clubs in their real seasons. This release also adds squad numbers from 1 to 99 and fixes faults in the news, Save Game, history and competition screens. One new line in `settings.txt`: `squad_numbers_99`.

Saves from 0.7.2 and earlier load in 0.7.3. Do not open a season game saved by 0.7.3 in an earlier version.

### Squad numbers from 1 to 99

- New option `squad_numbers_99`, off by default, with the row "Squad numbers 1 to 99" on the new Squads tab of Bosman Edition Options. With it on, a new game keeps the database's squad numbers from 51 to 99, and a signing gets a number up to 99 when 1 to 50 are taken. The Squad Numbers screen shows 1 to 50 above the player list and 51 to 99 below it. With it off, no new number goes above 50 and the screen is the original. A number above 50 that a save already holds stays. In a network game the host's setting applies (issue 140).

### Real places and league sizes

- Norway, Sweden, Brazil and Portugal: a division that grows or shrinks at a season change sends its extra clubs by the real promotion and relegation places, not by the original's places. Examples: the Allsvenskan 2006/07 and the Tippeligaen 2007/08 send 1 club down, Série A 2003/04 sends 4 down and Série B sends 6 (issue 154, items 246 to 249 and 259).
- Portugal: the Primeira Liga and the Segunda Liga play their tie from 2013/14 in the seasons the rules table gives. A 2001 start with Portugal and Spain no longer stops at "por_second_b..cpp 419" at the 2003/04 season change. A club that the size step moves into a kept division takes a zone, also in the Belgian third division (issue 155, items 278, 279 and 287).
- With Portugal's extra divisions off, the Segunda Liga's surplus goes to no division, because the game holds no division below it.
- Northern Ireland: the NIFL Premiership and Championship play their real sizes and places, and both leagues start every season after 2018. Before, a 2018 start stopped both leagues at 2019/20, because two matches moved to the day of the Championship split were never played. The fix acts in every league with a split, in a season game (issue 153, items 271, 272 and 288).
- Croatia and Greece: the Druga HNL, the Greek second tier and the Super League play the places of their rows, and the play-off tie between two divisions plays in Greece in 2002/03, 2003/04 and 2018/19 to 2020/21 and in Croatia in 2006/07 to 2008/09 and 2013/14 to 2019/20 (issue 156, items 281 and 282).
- Japan and Finland: J1's 16th plays J2's 3rd over two legs in 2004 to 2008, J2 plays its four-club play-off in 2023, and the Veikkausliiga plays no relegation play-off in 2002, 2006 and 2011 to 2014 (issue 156, items 283 and 284).
- Argentina: the second division plays the 2001/02 form, the Torneo Reducido of 2014, 2017, 2018 and 2021, and the zones of 2019, 2020 and 2022 to 2025, with the real relegation places (issue 158, item 286).
- MLS and the A-League: a closed league loses its folded clubs and takes its new clubs in their real seasons. MLS holds 10 clubs in 2002 and 30 from 2025, with San Diego FC from 2025. The A-League starts in 2005/06 with 8 clubs and then follows the real count of each season. A new club uses its club in the database when there is one. A club with a human manager stays in the league (issue 157, items 269 and 285).
- Sweden: Division 1 plays two groups, Norra and Södra, from 2006, with 14 clubs in each and 16 from 2018. When the Allsvenskan grows, the best placed clubs of the two groups fill the Superettan (issue 106).
- Belgium: the Play-off II final and the Europa League play-off from 2009/10 to 2018/19, the First Division B clubs in Play-off II from 2016/17 to 2018/19, and the final round of the second division (issue 150).
- The Netherlands: the Eerste Divisie promotion and relegation knockout plays from 2005/06, with ten clubs to 2018/19, no club moves in 2019/20, seven clubs from 2020/21 and four rounds from 2025/26 (issue 150).
- Relegation play-offs over a play-off of four clubs: Norway, Ireland, J1 and J2, and Ligue 2 and Ligue 3 play them in their real seasons. The research note `the research notes` lists them (issue 160).
- All of these act only in a season game with changing rules on. The base game (2001/02 with changing rules off) stays the original.

### European cups

- League phase draw: from 2024/25 the Champions League, the Europa League and the Conference League draw the league phase from pots. The Champions League and the Europa League have four pots of nine, and each club meets two clubs of each pot, one at home and one away. The Conference League has six pots of six, and each club meets one club of each pot. A club never meets a club of its own nation and meets at most two clubs of another nation. The pots follow club reputation, highest first, because the game keeps no club coefficient. Only with changing rules on (issue 147).
- A Conference League holder takes a Europa League place, as the real access rule says.
- UEFA Cup 2001/02 to 2003/04: the qualifying rounds and the first round play on their real dates. Before, the first round of 2003/04 came the day after an international match day.
- AFC Champions League and other club matches: a club match no longer lands next to a national match that calls up the club's players. The original wrote no call-up count for the last club of each national squad. Only in a season game (item 300).
- A linked B or under-21 squad no longer takes the regulars of a club that plays the day before its match. Before, a Copa Sudamericana club of 1 September 2003 had three players in Argentina's under-21 squad for 2 September (item 299).

### History, hosts and nations

- Competition history: rows that were wrong in the season databases show the right result. Examples: the 2026 World Cup host is the USA, the Copa Libertadores 2022 runner-up is Athletico Paranaense, the Euro 2020 host is England and Euro 2024 has no third place. Each row has a source in `docs/research/history-rows/` (issue 145).
- The Conference League, the Nations League and the Greek Super Cup show their own history of winners (issues 145 and 165).
- OFC Nations Cup: the history holds the editions of 2008 to 2024 that a database lacks, with 2020 cancelled. The 2012 hosts are the Solomon Islands for the OFC Nations Cup and Equatorial Guinea for the Africa Cup of Nations.
- More history rows are corrected, each with a source: the DFB-Pokal 2015/16, Serie C and Lega Pro 2015 to 2019, the Olympics of 2012 and 2016, the Danish Cup 2018/19, the A-League 2019 and some Brazilian state championships. The League of Ireland's short 2002/03 season shows under 2002, and the President's Cup shows no edition from 2003 to 2014.
- Euro 2028, World Cup 2030 and Euro 2032 show their real hosts in the news, two hosts each where a tournament has more (issue 146).
- A player with a second nation no longer shows the wrong nation, such as Kevin De Bruyne as Burundi in the October 2026 database. A save that already holds the wrong nation keeps it (issue 141).

### Screens and news

- Save Game suggests "Nation YYYY-MM-DD" for a national team manager with no club. A manager with a club keeps the club's name (issues 139 and 164).
- News: a season game no longer shows "(null)" items or "ERROR: No league fate yet for UEFA Nations League". A text in the news filter no longer stops the game with "search_eng..cpp 881" (issues 161 and 162).
- The competition arrow on the history screens of the Intercontinental Cup and the other world club competitions lists their own group, not the European competitions (issue 163).
- A human move of a loaned player inside a club and its linked side keeps the player in one squad slot. The Action menu does not offer a move that would do nothing (issue 159).
- The site's roadmap shows Done only for issues closed as completed (issue 138).

### Leagues and cups that stopped

- Croatia: a game made in a season with one Croatian second tier no longer stops the HNL after a save and load. The Druga HNL South gets its table back at the load, and a 0.7.2 save in which the HNL already stalled changes its season on the first day after the load.
- Ireland: the Setanta Sports Cup starts its next edition on 20 June when the Irish season change falls in February. Before, from the calendar move of 2003 the cup missed editions and held the Irish league back.
- The Netherlands: a play-off leg that a clash moves stays before the next draw. Before, the winner could miss the next round and the Eerste Divisie season change came 60 days late.
- Northern Ireland: in a season game the Irish Cup no longer stops with the box "comp_util..cpp 241" when the lower division holds fewer than 12 clubs, as in 2008/09 in a 2001 start. Clubs of the two higher divisions fill the free places of that round.
- MLS: when a club joins and no club leaves, a club of the American lower divisions takes the free place, so the A-League keeps enough clubs for the US Open Cup.

### Faults of the original

- A new game on the October 2026 database could stop with the box "Database.cpp 13126" in August 2026. Two clubs of the database each have two key ids, and the original moved only the first one. In a season game every key id of a club now follows it (item 295).
- Argentine second division: the average points no longer read the play-off stages as league stages, which crashed the original (issue 132).
- Player condition between two summer matches a week apart: the original 3.9.68 game does the same, so it stays (issue 148).

### Planned changes of play in a season game

These change how a season game plays from the same save, by plan. The base game does not change.

- The league phase pots follow club reputation (above).
- A Conference League holder takes a Europa League place (above).
- The Greek Super Cup history rows in a game that starts in 2001 with changing rules on.
- The key id fix of item 295.
- The call-up count fix of item 300.

### Known limits

- Croatia: the two-group seasons 2001/02 to 2005/06 play no play-off between the group winners. Greece: the play-off groups of 2009/10 to 2012/13 and the rounds of 2013/14, 2014/15 and 2021/22 to 2025/26 are not played. Relegation play-offs against third-level clubs that the game does not hold are not played (item 293).
- Argentina: the two inter-zone derby matches of 2023 and 2025 are not played. In 2004 to 2006 the promoción takes the place of the Reducido. The clubs of each zone come from the club ids, because no source gives the lists of every season. The tie-break of the 2025 final is not known, and it goes to penalties (item 291).
- A 2001 start with changing rules off on a later database does not get the item 295 fix, so the box "Database.cpp 13126" can still show in that game.
- A club that joins MLS in a running game can start with a thin squad (item 294).
- The play-offs, splits and cup formats listed for 0.7.4 (issues 167 to 193) are not played yet.
- The Netherlands: the knockout of 2005/06 plays two legs where real life played some third matches.
- A 0.7.2 save loaded during a season from 2009/10 to 2018/19 plays the Belgian play-off rounds from its next season.
- The Friendly menu keeps the original's list of European competitions.
- A new game that starts in the season of a July finals tournament plays that edition again in its first year. A September 2011 start plays the Copa América 2011, which ended in July, with its own result (item 303).

### Tests

- The release set ran with seed 73. Each fault it found is fixed, and the rows of each fix ran again. Each league slice has season runs that check the count and the places played, and the same-save set shows that the base game is unchanged.

## 0.7.2 (pre-release)

Leagues play their real number of clubs, meetings and dates in a season game. This release also fixes loans on the season databases, history years, the Tactics click and the rules of several nations. There are no new lines in `settings.txt`.

A season game saved by 0.7.2 does not load safely in 0.7.1. Saves from 0.7.1 and earlier load in 0.7.2.

### Real league sizes

- In a season game each league plays the club count, the meetings and the dates of its real season in the season it starts in. Before, a league played the club count of its class in the original game. So Argentina, Serie A, Serie B, the Eerste Divisie, J1, J2, the K League and 16 other leagues held fewer clubs than in real life, and some leagues held more clubs than they have because a cup needed them. A league of any size now builds its table and its fixture dates from its row in the rules table. Each league also plays its real halves, zones, splits and periods.
- Cups of every nation in the set take the clubs of the real divisions, so no cup leaves out or doubles a club. Examples: the Welsh League Cup counts the clubs of one group, and the French Lower Division fills its 40 places.
- England and France: the Conference takes its places from the rows, with a six-club play-off from 2017/18 and four down places in 2019/20. Scotland has its cross play-offs from 2005/06 and its Premiership ladder from 2013/14.
- Italy: Serie A holds 20 clubs and 38 rounds from 2004/05, Serie B has its top-eight knockout in 2002 to 2005, and the C1 play-outs and the Serie A tie-break zones follow real life.
- The Netherlands, Belgium, Denmark and Finland: each league plays its real count and form. The Belgian First Division plays Play-off I with halved points.
- Croatia and Greece: the championship group and the Croatian sections follow the real seasons.
- Russia and Turkey: the Russian league moves to an autumn-to-spring season through one long 2011/12 season, and the Turkish leagues play their real counts.
- Ireland: the Irish Premier Division and First Division hold their real counts from 2002, the League of Ireland moves to a calendar-year season in 2003.
- Japan and Korea: J1 and J2 play their real counts and meetings, and the K League plays its splits and its exchange of clubs between divisions.
- Argentina: the Primera plays the form of each season. It has halves, one table, or two zones of 15 with the inter-zone rounds, 30 clubs in 2025. The second division and the promotion play-offs follow the same rules.
- Argentina: a second division edition plays the row of its own year, and the 2019/20 season has no relegation, as in real life (item 286).
- Brazil: Série A plays two meetings from 2003 and Série B from 2006, with the real dates.
- MLS: the league plays two conferences with an unbalanced schedule and the play-off, in place of three groups of four.
- The base game (2001/02 with changing rules off) stays the original. `RECOMP_LEAGUE_SIZES=off` keeps the original counts in a season game.
- Known limits, for 0.7.3:
  - Croatia, Greece, J1 and J2, the Veikkausliiga and the A-League: in a few seasons before a count change the places of promotion, relegation or play-off differ from real life. The counts are right, and 0.7.1 had the same lines (items 281 to 285). The Veikkausliiga plays a relegation play-off where the rows give none, and the A-League holds 13 clubs in every season from 2009/10.
  - Argentina: the Primera in 2013 and 2016 to 2018 and the second division in 2001/02 and 2018/19 have play-off or relegation details that differ from real life (item 286).
  - MLS: the club count follows the database, not the row. A 2001 start keeps the database's 12 clubs in 2002 (item 269).
  - Norway, Sweden, Brazil, Portugal and Northern Ireland: a division that grows or shrinks at a season change moves its extra clubs by the original game's promotion and relegation places, not the real ones. The real places (items 246 to 249, 259, 271 and 272), the Segunda B and Turkish zones and items 278, 279 and 287 wait for 0.7.3. They were held back because, together with other changes, they stopped the Northern Irish leagues from starting 2019/20 in a 2018 start (item 288).
- Not in 0.7.2: regional groups of one division, the Danish 2nd Divisions, the Finnish Ykkönen as one division and new divisions. A few relegation play-offs over a four-club play-off are noted for 0.7.3.

### Seasons, leagues and cups

- Poland: the Ekstraklasa plays its real format in a season game, no longer the 2001/02 two-group format (issue 92, item 221).
- Sweden: the Allsvenskan holds 16 clubs from 2008 in a season game (issue 106).
- Norway: a second team leaves the Second Division when its club plays too low. Up to 2014 only an Eliteserien club's second team plays there. From 2015 a second team plays below its club (item 232).
- Reserve and B teams follow the real rules of six more nations (items 239 to 244).
- Croatia: from 2013/14 only players from outside the EU and EEA count as foreign in the match squad, and the news says so (issue 135).
- Portugal: no limit on non-EU signings in the Liga and the Liga de Honra from 2006/07 (issue 121).
- Asian Cup: after the hosts, the entrants are the best sides by reputation (issue 136).
- European places in the first season of a game: a renamed nation (Turkey and others) takes its places, and from 2015/16 the cup runner-up gets none (issue 94, item 222).
- UEFA Cup: the news after a group stage names the group winner that goes on, not the cup winner (issue 119).
- Competition history on the season databases: about 14,800 rows in 42 databases were one year off in the database files (the Norwegian league 1963 to 2007 and the cup, the Swedish Cup to 2007, the League of Ireland before 2003, La Liga 1929 to 1936, the Scottish Challenge Cup 1990 to 2007, and some German, Italian and Finnish rows). A new game now shows them in their real years. The files stay unchanged. A saved game keeps the history it started with (item 233).
- Bench and substitutes: a competition without a sourced bench or substitute count keeps the latest sourced one. The EFL Cup names 9 substitutes and allows 5 from 2025/26, and the EFL Trophy 7 and 5. 104 more cells in 61 competitions hold researched values (item 274).
- The OFC preliminary round is built once and waits for the day after its section's season start, so a game with a level two-leg tie no longer stops at "Cup..cpp 1450" (item 245).
- New players of Wales and Ireland join English clubs in the October 2026 data, where no English club has a reputation of 2 or less. Before, they found no club (item 262).
- A player on loan to his club's own B side is no longer moved between the first team and the reserves by the computer. Before, a Cottbus player on loan to Cottbus II was added to the squad twice and the game stopped with "match_man..cpp 1225" on day 208 of 2007 (item 280).
- A reserve side with fewer than 11 fit players in a normal game keeps fewer players back, so the game no longer stops with "match_eng..cpp 612" (item 237). A friendly with nine youths no longer stops it with "match_eng..cpp 652" (item 262).

### Databases and new games

- Loans: a new game on an Update Team season database starts with the loans, bans and injuries of the database. The season downloads left out the file `player_setup.cfg` that holds them, and the dates in it were those of 2001/02. Both are fixed. In the 2026/27 game Grealish starts on loan at Everton. Start a new game to get them (item 229).
- The game knows the shipped 3.9.60 and 3.9.65 data sets (item 230). A new 2001 game on them no longer holds history rows twice (item 227).
- A new game with a few nations and the Spain or Portugal extra division starts without the boxes "spa_super..cpp 203" and "por_super..cpp 211" (item 226).

### Interface

- Tactics: a very quick click, for example a tap on a trackpad, opens the Tactics screen. The game now holds back the release of a click until it has seen the button down.

### Tests

- Each league-size slice has season runs that check the count and the rounds played, and the same-save set shows that the base game is unchanged.
- A release test set of 34 games and a background set replace the long runs of 0.7.0 as the release check. See `docs/TESTING.md`. The full set did not run for 0.7.2. The league-size seasons, the same-save set and the per-fix checks did.

## 0.7.1 (pre-release)

This release has two screen fixes. They change no game decision, so saves from 0.7.0 load and play the same.

- Invite link on the Network tab: while you host a game that is in the online list, the Network tab of Bosman Edition Options shows its game code and invite link, with a Copy link button. Before, the host could not see the code or the link (issue 137).
- Screen Mode works: Full or Windowed on the Game Settings screen now switches full screen, the same as F11 and Cmd+F. The game starts again in the mode you chose, and a window opens at its remembered size and place. A first start still opens in a window (issue 120).

## 0.7.0 (pre-release)

Play network games with friends online, on a Mac, Windows or Linux, with no patch, no VPN and no router setting. This release also fixes many faults in seasons and competitions that long test games to 2300 found. New lines in `settings.txt`: `online_play` and `game_password`. The `season` line can also be `2026/27`.

A save made by 0.7.0 does not load in 0.6.0 or 0.6.1: they stop with the box "Cup..cpp 5246". Saves from 0.6.0 and 0.6.1 load in 0.7.0.

### Online play

- Network Play works again. Bosman Edition answered every network call with "no network" before. The original's own screens run: Network Play, Start Network Game, Join Network Game and Select Network Game.
- The game list (Select Network Game) shows the games online and the games on your own network in one list, up to 50 games with the original's scrollbar. Each online row shows the season, the game date and the managers online. The original showed at most 9 games.
- A host's game goes into the online lobby when it starts. Friends on another network click the game in the list and join. A relay passes the traffic, so nobody opens a port on their router. Mac, Windows and Linux players play in one game.
- Invite links: a host can give friends the address of the game's page, `https://online.cm0102bosman.co.uk/join/` and the game code. The page shows the game, an "Open in Bosman Edition" button, the game code and a download link for a friend who does not have the game. A click on an invite link opens the game and joins that game. A game with a password still asks for it.
- On Windows and Linux, the game registers the `cm0102://` link for your user account only, while Online play is on. With Online play off, the game removes it at the next start. On a Mac the app itself holds the link.
- Game password (`game_password`): a host sets it on the Network tab of Bosman Edition Options. A friend who joins types it in a small box. A wrong password shows the box again.
- Kick: while you host, the Network tab lists the human managers online with their club and ping, and a Kick button for each. Their club goes on holiday.
- Drop in and drop out: when a human manager leaves or loses the connection, they show as Away, and their club goes on holiday as in the original. They join again and take their club back with their manager password.
- When the host quits, the host's game saves, and each human manager sees "The host left the game." and goes back to the start screen.
- A host that quits leaves the online game list at once.
- A host in widescreen, the default, no longer breaks the screens of every human manager who joins. The game sends every network screen position at the original's 800x600 size, so any mix of classic and widescreen works, with the drag on the tactics screen too.
- Always-on games: a host can leave a game open for a long time. It moves forward only when a human manager clicks Continue.
- Clear errors: each failure says what went wrong and what to do next, in place of "The network game could not be created" or a wait at "Contacting Server". A player on another version sees the host's version.
- Connection test: a Test button on the Network tab checks the lobby and the relay, and says that online play works or what is wrong.
- Ping: the game list shows the ping of each online game, and the Network tab shows each human manager's ping.
- Online play (`online_play`, on by default): a switch on the Network tab of Bosman Edition Options. With it off, the game list shows games on your own network only, and the game never contacts the online service.
- The online service is free and has a daily limit. When it is used up, the game list says "Online games are full today, try again later" until 00:00 UTC. Games on your own network or over a VPN still work.
- Privacy: the lobby keeps internet addresses in memory only while a game is open, and writes them to no log. It has no accounts.
- The secure connection to the lobby and the relay uses mbedTLS. Its licence is in each download.

### Seasons, leagues and cups

- Choose Season has a 2026/27 tile with the Update Team's October 2026 database. A 2026/27 game starts on 11 July 2026, with the 2026 World Cup and the 2025 Africa Cup of Nations in its history. The 2026/27 rules of every league were checked against the new database. A long game with changing rules on takes them in July 2026.
- Reserve and B teams follow the real rules of their nation in every season game: Norway, the Netherlands from 2013/14, Belgium from 2020/21, France, Italy, Finland, Denmark from 2005/06, Russia from 2015/16, Spain, and Portugal from 2012/13. A second team cannot go up into the division of its first team, and goes down when its first team comes down to it. The place goes to the next club in the table. A save from an earlier release is put right at the next season change.
- Each nation keeps the last rule of its league sizes, promotion, relegation, play-offs and foreign player limits after the rules table ends. Cup formats, super cups and substitutes no longer go back to the start season after 2099.
- Australia: the NSL plays its finals series and Grand Final every season. Before, every later season repeated the first Grand Final. This is a fault of the original game too.
- Belgium: the Second Division's 16th goes down directly from 2015/16, and no longer plays the third-tier promotion play-off. The three divisions of a 2025 start no longer stop at the 2026 season change.
- Brazil: Série A no longer loses 2 clubs every season from 2025/26, and Série B sends 4 clubs up. The state championships keep their rules after 2057, and the Campeonato Paraense plays every year.
- Ireland: the Premier Division holds 12 clubs and the First Division 10. The Irish Super Cup no longer stops after some decades, and a save where it stopped starts it again at the next season change. This is a fault of the original game too.
- Italy: a 2006/07 start plays the Supercoppa Italiana as Internazionale against AS Roma. Before, Juventus played it from Serie B. Serie C group winners go up to Serie B before the play-off winners.
- England: the Conference League Cup plays only in the seasons it really ran.
- Finland and Poland: the Veikkausliiga, Ykkösliiga, Ekstraklasa and I liga no longer stop in very long games.
- Japan and Argentina: a 2026 start plays the Emperor's Cup and the J.League Cup, and the Argentine history has the 2026 Apertura.

### European cups

- Spain's Champions League places go to the top four of La Liga. Before, some 2021, 2025 and 2026 starts gave them to clubs from lower in the table or from the Segunda División. A Champions League or Conference League place that no club can take stays empty, as UEFA leaves it, and the round gets a bye.
- Each season database has its own European places file. A 2005/06 start no longer puts Leeds United, a second-tier club, in the Champions League. Season folders unpacked by 0.6.0 or 0.6.1 get the file at the next start.
- UEFA coefficients use the real values in every season database and in our Summer 2002, Summer 2004 and Summer 2006 databases. Saves from earlier releases keep the season with no value.
- From 2009/10 a nation has at most 4 clubs in the Champions League. From 2015/16 it can have 5, when it holds both the Champions League and the Europa League. From 2024/25 it can have 7: 4 league places, both title holders and the European Performance Spot. A club over the limit takes a Europa League place, as Tottenham Hotspur did in 2012/13.
- UEFA Cup 2004/05 to 2008/09: the second qualifying round and the first round no longer fall on international dates. The spare cup place goes to the next club in the league. Before, it went to the losing FA Cup semi-finalists.
- The Setanta Cup plays from its first edition in 2004/05, with the format of each season. The All-Ireland cup from 2010/11 takes the Northern Irish clubs by league place and pairs clubs from the two leagues in the first round.
- Season news says "is played again" for a cup that comes back, such as the Setanta Sports Cup in 2010/11, and "first time" only for a new cup.

### Club cups outside Europe

- The Club World Cup host place goes to the continent's runner-up when the host's own club wins its continent, as in 2007 and 2008. A 2025 start has the 2025 Club World Cup in its history.
- The Suruga Bank Championship from 2008 to 2019 is the J.League Cup winner against the Copa Sudamericana winner of the year before. Before, every final was Kashima Antlers against Talleres.
- The Intercontinental Cup, the Recopa Sudamericana and the FIFA Intercontinental Cup of 2024 to 2026 take the real continental champions. Australian clubs no longer play the OFC club competition after Australia moved to Asia in 2006.
- With changing rules on, a Mexican guest club that wins the Copa Libertadores no longer plays the Intercontinental Cup, the Club World Cup, the Recopa Sudamericana or the FIFA Intercontinental Cup for South America. The losing finalist takes the place.
- The AFC Champions League, the OFC Champions League and the Oceania Champions Cup no longer stop after a final or after a load.
- South American and Asian club cups no longer play on a FIFA day or within two days before one.

### International football

- Every finals goes on after its last known edition (the World Cup 2030, Euro 2028 and the Olympics 2024), with its qualifying. The Africa Cup of Nations, Copa América, Asian Cup and OFC Nations Cup no longer stop early, and draw screens no longer show dates in 2199 or 2200.
- Announced hosts play: the World Cup 2034 in Saudi Arabia, Euro 2032 in Italy and Türkiye, the Olympics 2028 in the USA and 2032 in Australia, the Africa Cup of Nations 2027 in Uganda, and Mali in 2002 with changing rules on. Every finals in the history names its host.
- Competition history has no year twice, World Cup and Euro years sit in the right year with every Update Team database, and the missing editions of late starts are in. Starts from 2003 on the 3.9.60, 3.9.65 and 3.9.68 data show the real past editions.
- National sides take their nation's new name, such as Serbia, Czechia and Türkiye, in saves from earlier releases too. Kazakhstan moves from Asia to UEFA at the 2002/03 season change, with a news item.
- The "Asian Cup Quals" with European winners is now the UEFA Nations League.
- The OFC Nations Cup plays its real formats: 8 nations in 2 groups of 4 in 2002, 2012, 2016 and 2024, one group of 6 and a two-leg final in October 2004, and one group of 4 home and away in 2008. The hosts play. Where the data lacks the real entrants, the strongest nations of Oceania fill the places. The Asian Cup from 2004 to 2015 has 16 nations.
- World Cup qualifying takes every nation: all of UEFA from 2006, a first round of two-leg ties in Asia so that Brunei, Bhutan and other small nations play, every Oceania nation from 2006, and all 52 African nations. Timor-Leste joins the AFC from 2005/06.
- Qualifying stages play their matchdays in order on FIFA days, with both legs of a tie in one window. A friendly of the same nations within two days of a qualifier is cancelled, with a news item. South America plays on the real days of the 2006 to 2026 cycles, and CONCACAF on the real days of its 2026 qualifying. African groups end in the autumn of the year before the finals.
- The CONCACAF Nations League takes Martinique, Guadeloupe, French Guiana, Saint-Martin, Sint Maarten and Bonaire, as in real life. They play no World Cup, Olympics or Gold Cup. It no longer shares autumn windows with World Cup qualifying, and no longer stops after 2035 in a save from 0.6.
- The 2023-24 CONCACAF Nations League plays its first matchday on 7 September 2023, as in real life. Before, North American friendlies took the window and moved 11 of its matches off the FIFA days.
- In the Euros, Asian Cups and Africa Cups of Nations of 24 nations, and in the Asian Cups, Copa Américas and Gold Cups of 16, two groups no longer meet at one stadium on one day. Every group match plays before the knockout rounds, which start on time.
- With changing rules off, the Confederations Cup starts in mid June and lasts 11 days. Before, it played from 29 July on club and qualifier days, so clubs lost players to it. This is a fault of the original game too.
- Every senior national team gets a new manager when its manager leaves. West African nations no longer have nearly empty senior squads, and under-21 and under-23 sides no longer run out of players. These are faults of the original game too.

### Fixes from your reports

- A new game on the default 2001/02 data with Sweden's extra division no longer stops with the box "swe_second..cpp 656". The data has 11 clubs in one 2001 group, East Svealand, as in real life, and the game now plays that group with 11. On the 3.9.65 data, Katrineholms SK now plays Division 3, as in real life, so a new game no longer stops with the box "swe_second..cpp 643".
- Holiday: "Reject all offers below asking price" now turns down bids below the price, and loan requests follow the holiday settings. These are faults of the original game too.
- A game no longer hangs on the evening of 27 December 2001 at the 2002 World Cup draw. Saves made before it are mended at load. This is a fault of the original game too.
- Club info shows balances above £2,147,483,647 and the right debt, budget and finance news amounts. A very rich computer club keeps a sane transfer budget. International caps and goals no longer start again at 256. These are faults of the original game too.

### Error boxes

- These boxes no longer stop the game:
  - "match_eng..cpp 612" and "match_eng..cpp 652", when a side had fewer than 11 players for a European or international match, for example after a save was loaded
  - "match_eng..cpp 652" in a long season game, when a stadium clash moved a Champions League match before the squad deadline of 1 September. The match now keeps its day, and the weaker match moves.
  - "Cup..cpp 1278", in the Segunda División play-off final and in a Conference League tie
  - "match_man..cpp 1225", on 28 September 2020 in a 2001 game, when one player held 11 squad places of Hertha BSC Amateure
  - "Database..cpp 13471", at every 2005 start
  - "ire_prm..cpp 82", at a 2008/09 start with the 3.9.68 data and all nations
  - "ita_ser_c2a..cpp 551", at the June 2028 season change
  - "conmebol_liber..cpp 663", after you open a long "New rules" news item
  - "Date..cpp 52", in the Conference League Cup of 2024
  - "bel_third..cpp 1642", in a 2070 game, when a period winner of the Belgian Third Division finished in a relegation place. With changing rules on, the real rule now applies: that club loses its play-off place to the next club.
- A long penalty shoot-out with a side down to fewer players no longer reads an empty place. The best player left takes the kick.

### Saves, memory and speed

- Saves no longer fail at 999 parts ("unable to pack the temporary files") in long games. Season changes run after 2099, and saves after 2100 load.
- A 0.6.0 or 0.6.1 save whose finals wait for 2200, or whose qualifying has the old shape, is put right at load and plays the next World Cup, Euros and Olympics.
- Very long games no longer stop with "heap full" around 2222.
- Match results no longer depend on how busy the computer is.
- The Club History screen keeps the last 50 seasons of each club, and fixtures and results of seasons more than 50 years back are deleted. League and cup history stays whole. With this, a save of every nation stays under the 4 GB limit up to 2300. It applies in every game.
- Game days are about 20 % faster on a Mac with Apple silicon, and faster in long games: a July 2025 save plays a day in 6.9 seconds in place of 8.9.
- A new game is faster: 2025/26 with all nations takes 120 seconds in place of 142. The December 2025 database with four nations takes 51 seconds in place of 95.

## 0.6.1 (pre-release)

Fixes for 0.6.0: crashes at save and start, wrong names, and faster new games.

- Saving a season game no longer crashes. The crash came most often at the first save of a 2002/03 game with several nations, and at an autosave on Linux. The save it left gave the box "index.cpp 5809" at its load. The season data now goes into the save before the old save is replaced. A save that a crash left without its season data now gives the box "This save is incomplete. Load an earlier save." in place of 5809.
- Linux: the AppImage no longer crashes after its window opens on Arch, CachyOS and other current systems. It now carries SDL 2.32.10.
- Bosman Edition Options: the Save folder row shows the full path of the folder and has an Open folder button, which opens it in Finder, Explorer or your file manager. The Load Game screen has the same button.
- Select Team and other screens show the division short names of the season, for example PL, CH, L1 and L2 for England from 2004/05, in place of the 2001 names PRM, D1, D2 and D3.
- Attribute groups: a goalkeeper's profile shows the Goalkeeping group in every language, not only in English.
- Assistant: Pick best team no longer puts a player who cannot play into the eleven.
- A new game with all nations is two to three times faster. "Player histories" takes about 25 seconds in place of about 4 minutes.
- The Mac disk image shows the logo once, without a second "Bosman Edition" line under it.
- Choose Season: the 2001/02 tile has three versions of the official data. Each click on the chosen tile changes the version: 3.9.60, the original data, then 3.9.65, the December 2001 update, then 3.9.68, with the summer 2002 transfers. The tile shows the version in use, and Start writes it into the `database` line of `settings.txt`. The default is now 3.9.60. A `settings.txt` that already has a `database` line keeps its version.

## 0.6.0 (pre-release)

Play any season from 2001/02 to 2025/26 with that season's squads, leagues, cups and rules. In a long game the rules change each July as they did in real life. New lines in `settings.txt`: `season` and `changing_rules`.

- Choose Season (`season`): a screen with a tile for each season from 2001/02 to 2025/26, in rows for the 2000s, 2010s and 2020s. Click the season button at the top of Setup Game to open it. Each season has one database, and its tile starts it, so you never install a database by hand. The details under the tiles show the database and who made it, the European format of the season ("Europe: ...") and the start date. The line "More versions of each season are on the Update Team's forum" has a button that opens champman0102.co.uk.
- A database for every season is in the download: the official 3.9.68 data for 2001/02, 21 databases of the CM 01/02 Update Team, and our own Summer 2002, Summer 2004 and Summer 2006 for 2002/03, 2004/05 and 2006/07. Summer 2002 is the 3.9.68 data with the summer 2002 club moves, releases and contract dates of CM 02/03, and its credit on Choose Season reads "Bosman Edition database, data from CM 02/03". Summer 2004 and Summer 2006 have facts from public sources and ratings by the Update Team, and no person in them appears twice. Each season database is zipped and unpacks into the save folder the first time you pick its season. Unpacked, the Update Team databases take about 1.4 GB together.
- Custom database: a tile for a database folder of your own in `Databases`. You choose the folder and say which season it holds, and that season's rules apply. A `database = 3.9.60` or `3.9.65` line in `settings.txt` still starts that data set.
- A new game starts in July of its season. Every person has the right age and year of birth for that July, and contract, joined and history dates fit the season. For seasons before 2010/11, the competition history lists the real winners from 2001/02 up to the start season.
- Leagues by season: the number of clubs, promotion and relegation places, play-offs and splits of each season, for all divisions of the 27 nations in the game. New divisions at tiers the original already plays, such as the 3. Liga, the Primera Federación, Liga 3 and the single Serie C in Italy, and Brazil's state championships. When a season's database lacks a real top or second tier club, the game adds the club with a squad. Your results decide which clubs go up and down.
- Domestic cups by season: replays or none, single-leg or two-leg ties, group stages, four-club super cups, and cups that start, stop or come back.
- Substitutes, bench size, foreign player rules, work permits and transfer windows follow the season. The Brexit work permit rule applies from 1 January 2021 in England, Scotland, Wales and Northern Ireland. With changing rules on, England has no limit of three non-EU players in a match squad, as in real life.
- European cups of each season: two Champions League group stages until 2002/03, then one group stage and a round of 16. UEFA Cup groups from 2004/05, and the Intertoto Cup until 2008. The Europa League and the Champions and League Paths from 2009/10. The Conference League and no away goals from 2021/22. A league phase of 36 clubs in all three cups from 2024/25. The places of each nation come from that season's UEFA access list.
- International football by year: the UEFA and CONCACAF Nations Leagues, Euro qualifying with Nations League paths, Euros of 24 nations from 2016, the 24-team Africa Cup of Nations and Asian Cup from 2019, the 2022 World Cup in November and December, the 48-team World Cup of 2026 with its qualifying, the Gold Cup and the Finalissima. The Confederations Cup ends, golden goal goes, Australia moves to Asia and nations carry their name of each year.
- Competitions and rounds carry their name of each season, such as the Championship or the Europa League, with no sponsor names.
- Changing rules (`changing_rules`, on by default): set it for each new game with the Changing rules button at the top of Setup Game or on the Choose Season screen. The save keeps it, and a game cannot change it after the start. With it on, each rule changes in the July it changed in real life, also in a game that starts in 2001/02, and a news item at the start of the season lists the changes. After 2025/26 the changes already announced with a date come in, such as the Championship play-offs for 3rd to 8th from 2026/27, and then the rules stay. With it off, the rules of the start season stay for the whole game. The Game tab of Bosman Edition Options sets the default.
- In a language other than English, the game no longer stops a new game or a load with the error box "Database..cpp 7784" when it uses the 3.9.60 or 3.9.65 data, a season database or a save of these. New games on 3.9.60 and 3.9.65 show club, nation, city, competition and stadium names in your language, from the language files of those versions. With a season database or a custom database, a new game shows the names in your language for every club, nation, city, competition and stadium that the 3.9.68 language files hold, and the save keeps them. Competitions that 0.6.0 adds and clubs that are new in a later database keep their English names. Older saves on 3.9.60 or 3.9.65 keep the English names.
- In a language other than English, a load and a new game no longer show the box "CD Not Required" in that language, for example "CD Non Richiesto".
- Seasons are written in full, for example "2009/10" in place of the original's "2009/0".
- Saves from 0.5.0 and earlier load with changing rules off.
- Setup Game: two new buttons sit at the top. The left one shows the season and its database, and a click opens Choose Season. The right one shows whether the rules change, and a click switches it. Hall Of Fame, Game Credits and Web Sites are on a new Extras screen.
- The start screens have the title "Championship Manager: Bosman Edition".
- Bosman Edition Options: the Screen tab is now called Graphics.
- Attribute groups: a goalkeeper's profile shows One On Ones and Consistency in the Goalkeeping group, and Set Pieces and Technique move into it from the Technical group. Both come from the game's own player data, which the original does not show. Attributes that your scouts do not know show as " -", as the others do.
- Bosman Edition Options: the Save folder row has a Change button that opens your computer's folder picker. The game uses the new folder from the next start. Saved games already in the old folder stay there.
- Team views: Best XI and Squad depth are one screen, in the look of the original game. The pitch lies on its side with a card for each of the 11 places: the Best XI player, then the next two for that place. Half stars, from 0.5 to 5, show how well each player fits the place. Every formation fits on the pitch in classic and widescreen. A player who cannot play the next match has a tag: Inj (injured), Int (away with the national team) or Out (banned, on loan or not allowed by the rules).
- Compare players has the look of the original comparison screen: the higher number of each pair in that player's colour, green or red, an equal pair in yellow, and the polygon on a dark panel.
- HD mode is gone. On a Mac screen it showed bars around the picture and small text, while widescreen fills a large screen with sharp, bigger pixels. A `display = hd` line in `settings.txt` now gives widescreen.
- Display report: if the picture looks wrong, press Ctrl+Shift+D (Cmd+Shift+D on a Mac). The game saves `display-report.txt` in the save folder, puts the same text on the clipboard and shows where the file is. The report lists your system, your screens and their scale, the window size and how the game scales its picture, and the last 10 changes of the window. The game also writes the file at each start and quit. Paths in it show `<user>` in place of your account name.
- Windows: text stays sharp with display scaling at 125 % or 150 %. Before, Windows stretched the whole window and blurred it. A new window opens at the size of the picture, as at 100 %.
- The picture fills the window at any size, larger or smaller, and keeps its shape. Black bars show only where the window has a different shape from the picture. With `sharp_picture` on, letters keep an even shape at every size. With it off, the picture is smoother and softer.
- The window cannot get smaller than the picture: 800x600 in classic mode, 1280x800 in widescreen. On a smaller screen the limit is the largest window that fits.
- Classic mode in full screen (F11, or Cmd+F on a Mac) changes the screen to 800x600, as the original does, when the screen has that mode. Macs have no 800x600 mode, so there the picture fills the screen.
- On a screen less than 800 pixels high, widescreen shows a message once at start, and the Display mode row of Bosman Edition Options says that classic mode suits the screen better.
- Saves from 2 GB up to 4 GB now load. The game wrote a wrong position for every part of a save after 2 GB, so the load stopped at an error box. This is a fault of the original game too. A save above 4 GB is refused: a box says the game is not saved, and your earlier save stays.
- Long games with many leagues no longer run out of memory. A Select All game from 2001 stopped in its ninth season, also in the base game.
- Full player search with every league loaded lists every player again. Before, it said "1 player found" over an empty list.
- The comparison screen fits long names, clubs and positions in their boxes, so no text is cut.
- Nations by season: the Netherlands Antilles become Curaçao from 2011/12, Kosovo plays in UEFA from 2016/17, and an old Yugoslavia record that some databases keep beside Serbia no longer plays, for example at the 2022 World Cup.
- Long test games in every start season, with a save and a load each July, found faults in the new season code. These are fixed in this release: error boxes on match days, in discipline, in staff and database checks and in the draws of European and World Cup qualifying, a Europa League play-off with no second leg, and saved season games that did not load. Among them: national squads short of players after a load, bans after Australia moved to Asia in 2006, a ban held by a player on loan between an Irish and a Northern Irish club in the All-Ireland cup, and empty places in some domestic cups, such as the 2003 Polish Cup and the Leinster and Munster Senior Cups.
- A game that starts after World Cup or Euro qualifying began plays the real finals: the nations that really qualified and the real play-off ties of the World Cups 2006 to 2022 and the Euros 2004 to 2024.
- World Cup qualifying in South America and CONCACAF ends on each cycle's real last matchday, so the play-offs between confederations always have both teams. A game that starts in 2025/26 has the real 2026 finalists and play-off results, and in the 2030 qualifying none of the six hosts plays a qualifier.
- Euro 2028 qualifying has its real play-off paths in March 2028, from the 2026-27 Nations League. The two best-ranked of England, the Republic of Ireland, Scotland and Wales that do not qualify take the host places.
- Bonaire, French Guiana, Guadeloupe, Martinique, Saint-Martin and Sint Maarten stay out of the CONCACAF Nations League, because the databases give them no players. Before, a load could draw them in.
- An under-21 squad no longer takes players from the senior squad, or from any other national squad, that plays in the same international window, so under-21 sides no longer go into a match short of players.
- Outside the base game, the MLS play-offs use extra time and penalties, as real MLS has since 2000. A level league match stays a draw. Before, a play-off shootout could go on until the game stopped with the error box "match_pl..cpp 4885".
- The Champions League and Europa League preliminary rounds play on their real days in late June, with extra time and penalties. Before, a level match was replayed and the winner's first qualifying tie came a week late.
- Europa League clubs register their squads again in February for the knockout rounds. Before, a club that came through the qualifying rounds kept its August squad and could stop the game with only 10 fit players.
- The Italian leagues no longer stop after 2015/16. Before, Serie A and Serie B stayed at 2015/16 and Italy never started the next season.
- The Coppa Italia Serie C fills all 32 places of its knockout round, with the seeds in their places. With changing rules on, it also plays on when its group size changes. Before, two places stayed empty and the cup could stay at one edition.
- With Serie C2 in the game, a Serie C2 group that ends in a later season no longer leaves an empty league that stopped the game with an error box.
- League One keeps 24 clubs in 2019/20. Bury left after the season start, and the division had stayed at 23 for the next seasons, so the FA Cup and the League Cup each lacked a club.
- League Two keeps 24 clubs from 2025/26. Before, a 2025/26 start could give it 20.
- In a 2025/26 start the FA Cup takes the right number of clubs from the National League and below. Before, a first-round tie could have an empty place or a club with a garbled name, and the game stopped with an error box.
- The four-club Supercopa de España: when one club holds two places, the next club in the league takes the second place, as in the real competition. Before, that semi-final never ended and the cup stayed at one edition.
- In a 2002/03 start, the Turkish Category B plays in three regional groups, as in the real season. Each group sends one club up and two down, and clubs keep their group at the season change. The 2002/03 club moves leave the Category B clubs in their groups, and a new club goes to its real group.
- The Leinster and Munster Senior Cups and the Polish Cup pick a fresh list of clubs each season. Before, a club from the last edition could stay in a place, and the cup stopped with the error box "Cup..cpp 1187" or stayed at one edition.
- The Russian Cup starts its new edition when the last final is played after 1 June. Before, it could stay at the old edition for a season.
- The Segunda División play-off is played every season. Before, the game often found no time for it and sent the third club up. The final has extra time and penalties on its second leg, and from 2020/21 its two legs are as far apart as in real life. Before, a level final went to replays and the game stopped with the error box "Cup..cpp 1450".
- The knockout rounds of the Champions League, Europa League and Conference League play on their real dates of each season from 2003/04. Seasons after the last published calendar keep the same weekdays.
- International friendlies are played on the real FIFA days, and the qualifying, group and league-phase matches of the UEFA cups on their real days. UEFA ties are no longer moved because players are away for friendlies, so the draws of the next round are no longer late. The first season of a game that starts in 2001/02 keeps the original game's calendar, so that the base game stays the same.
- World Cup and Euro qualifiers move to the nearest real FIFA match day that has no continental club match. In a game that starts in 2001/02 this begins in the second season.
- The Champions League qualifying draws keep the Champions Path and the League Path apart, as in the real competition, and the play-offs have both paths from 2018/19. The draws are made one path at a time, so they come out in a different order from older builds.
- The Danish leagues start each season on time. Before, a match that international call-ups, a fixture clash or a TV move pushed past the start day made the leagues wait a year.
- With changing rules off, the South group of the Greek Super League 2 starts each season. Before, it stayed in its first season.
- A player on loan keeps his contract with his parent club and stays on loan when his loan club takes him off its staff. Before, the game could stop with the error box "contract_manager..cpp 5941" when the loan ended.
- The club tables of each season point at the right club in 55 places, for example Yimpaş Yozgatspor in the 2002/03 Turkish Category A and Dijon FCO in France.
- A club no longer rotates its best players out of a match when fewer than 25 of its squad can play it. Before, AJ Auxerre could field 7 players in a 2005/06 UEFA Cup match, and the game stopped with an error box.
- When an AI club loans players out, it keeps at least 3 goalkeepers, so its reserve side always has a keeper. Before, a reserve match with no goalkeeper could stop the game with an error box.
- Japan's Emperor's Cup ends each edition and starts the next. Before, a tie made after its date could fall after the next round's match day, and the cup stayed at one edition.
- A Competitions menu with more than 24 competitions, such as Brazil's with its state championships, has a sub menu More for the rest.
- More faults found by the long test games are fixed: error boxes when a national squad named the same player twice, on the news of an EFL Trophy group match, at the 2019 Confederations Cup with changing rules off, at the 2022 Finalissima and in the Portuguese Cup of a 2021/22 start, and a Club World Championship whose knockout never ended after a load.
- A season database copied into the game's own Data folder starts a Select All game without the error box "Database.cpp 1844".
- The Linux download is now `CM0102-Bosman-Edition-<version>-x86_64.AppImage`, and it has the icon file that AppImage tools look for.
- The fix of 0.5.1 is in every download: a game with Brazil selected can save the São Paulo, Gaúcho, Goiás and Paraná state championships.
- The code is under GPL-3.0 from 0.6.0. Releases up to 0.5.0 stay CC0. The function and data maps stay CC BY 4.0.
- Same game: the base game is 2001/02 with the 3.9.68 data and changing rules off. In the base game the season code changes nothing: the same clicks with the season code turned off by a test switch give the same save. The new Setup Game moves the original's memory blocks, so a base game of 0.6.0 is not byte for byte the same as one of 0.5.0.
- Limits in 0.6.0: the bench and the substitutes stay at 9 or fewer, because the match engine holds 9, so a bench of 12 plays as 9. The MLS stays at 12 clubs. Careers that a season database never updated stop in 2001. In databases from September 2009 most players joined their club in 2008. The award history keeps the years of the data. The 2000/01 Portuguese Second League runner-up is Varzim (three clubs ended on 64 points).

## 0.5.0 (pre-release)

An options box in the game, positions on the tactics screen, foreign players in colour, and fixes for rare faults of the original. Each new option has a line in `settings.txt` in the save folder.

- Bosman Edition Options: a box with two tabs, Screen and Game, that shows every option of the Bosman Edition. It opens from Setup Game and from Game Options in the side bar, after Game Settings. A change saves to `settings.txt` at once and keeps your own lines and comments. Display mode, All sound and Save folder take effect at the next start. Save folder is shown, and you change it in `settings.txt`.
- The tactics screen shows each player's position in the Condition view, before and during a match, in classic, widescreen and HD (`match_columns`).
- Foreign players in colour (`foreign_colours`): on the squad and tactics screens, the names of players who count against the foreign player limit of the club's next league or cup match are light violet. It works for every club. The game's "Fgn" status stays.
- Full player search (`full_player_search`, off by default): the player search lists every player, also players your manager does not know. With it on, a search changes later days, as opening a screen does.
- Fixes for rare faults of the original game: a news item with no text, some transfer offers, squad updates, staff records after a part-exchange deal, the competition table and the World Cup draw. The original crashed on these. The port went on with wrong data. Now it skips the bad item.
- The game no longer uses a full processor core while it waits for input (about 1% in place of 100%). Matches and holidays play the same.
- The Database button shows 3.9.68, 3.9.60 and 3.9.65 first, then your databases from the oldest season to the newest, each with its season and folder name, for example "2025/26 (May 2026)". In classic mode a long folder name shows the season alone. A folder whose name has no month and year comes last.
- The intro shows the CM 01/02 logo with every database, and a database in `Databases` no longer replaces the pictures of the intro.
- A new Bosman Edition logo, on the site and in the intro.

## 0.4.0 (pre-release)

New screens and an HD layout. Each new option has a line in `settings.txt` in the save folder. No feature changes the game's decisions while you make the same clicks.

- Team views on every squad screen, from the Assistant menu (`squad_views`): your best XI on a pitch in any of the game's formations, with the subs and other players beside it, and a squad depth table with the best players for each position. The numbers are the assistant's score for each position, from the attributes the profile shows. Players who cannot play the next match are left out of the eleven and shown in grey in the table.
- A player comparison with a polygon of eight strengths, on the original's comparison screen and on the Compare tab. Two goalkeepers get goalkeeper strengths.
- Attribute groups on the player profile (`attribute_groups`): Technical, Mental and Physical, with Goalkeeping first for goalkeepers.
- Print to PDF: Print To shows PDF in place of Printer, and each print saves a PDF in the `Prints` folder of the save folder. File still saves a text file, and Both saves both.
- An HD layout at 1920 × 1080 (`display = hd`). A new window shrinks to fit the screen.
- The CM 01/02 Update Team's databases from 2003 to 2026: copy a database into a folder in `Databases` in the save folder, and choose it with the Database button. The game still starts in July 2001.
- Message boxes are centred in widescreen and HD.
- The box "CD Not Required" no longer shows after a new game or a load.
- A clickable name no longer shows its underline under a box that covers it.

## 0.3.1 (pre-release)

A fix for the Assistant menu on the squad screen.

- Pick best team, Pick most match-fit team and Pick under-21 team now score each player by the key attributes of the position, as the profile shows them. For example, a goalkeeper is scored on Handling, Reflexes, Agility, Positioning and Jumping. The score also counts how well the player fits the position.
- The assistant finds the best eleven as a whole. In 0.3.0 it filled one position at a time, so a natural right back could sit on the bench while a centre back played at right back.
- A player plays out of position only when no free player suits that position.

## 0.3.0 (pre-release)

New features and a Linux version. Each option has a line in `settings.txt` in the save folder. No feature changes a match result or a decision of the game, except the team that you or your assistant pick.

- Linux: one AppImage for 64-bit Linux. It also runs on the Steam Deck in desktop mode.
- A Database choice on the Setup Game screen for each new game: the original 2001/02 data (3.9.60), the 2001/02 December update (3.9.65) or the 2002/03 data (3.9.68, the default). The `database` line holds the choice.
- An Assistant menu on the squad screen picks the best team, the most match-fit team or an under-21 team. It weighs each player's current ability and how well the player fits each position.
- Holiday until next match: an item below Go on Holiday ends the holiday on the day before your club's next match.
- A Fastest commentary speed, twice as fast as Very Fast. As in the original game, the commentary speed can change how a match plays out.
- Save Game suggests a name with your club and the game date, for example "Arsenal 2001-07-20".
- The game keeps the last three copies of each save in a `backups` folder next to your saves (`save_backups`).
- The window opens at the size and place it had when you quit, in full screen if it was (`remember_window`).
- Condition and morale have colours: red below 75%, amber from 75 to 89% and green from 90% (`condition_colours`).
- Windows: Ctrl+[ is Back and F11 switches full screen.
- Fixes: the underline in the news covers the whole name, and the "Replace this file?" text is centred in widescreen.

## 0.2.0 (pre-release)

Comfort features and sound. Each feature has a line in `settings.txt` in the save folder, and `off` turns it off. No feature changes a match result or a decision of the game.

- Sound: the game's own sounds play. The game is silent while its window is not in front. `sound = off` mutes it.
- The space bar presses Continue Game.
- Back: Cmd+[ on a Mac, or the back button of a mouse. Escape closes a popup. Cmd+F switches full screen on and off.
- The picture scales in whole pixels, so text stays sharp.
- `save_folder` keeps saved games in another folder, for example in iCloud Drive.
- Player and club names show a hand and an underline under the mouse. A click opens the profile.
- Attribute numbers have colours by value: 1 to 5 red, 6 to 10 amber, 11 to 15 light green, 16 to 20 bright green.
- In a match, widescreen only: the tactics screen shows each player's positions and condition beside the match rating, and the Player Ratings view shows the condition of both teams.
- Days pass faster while you are on holiday.
- Widescreen fixes: longer texts fit, and the name buttons in the news land on the names.

## 0.1.0 (pre-release)

The first test release.

- Championship Manager 01/02 at version 3.9.68: the 2008 free release with the last official patch. No fan patches or fan databases.
- Mac: one app for Apple silicon and Intel, macOS 11 or later.
- Windows: an installer for 64-bit Windows 10 and 11, with Start menu and desktop shortcuts.
- Widescreen at 1280 × 800 by default. The window can be resized and keeps the shape of the picture.
- The old 800 × 600 layout: open `settings.txt` in the save folder and change the line to `display = classic`.
- Saves and settings live in `~/Library/Application Support/cm0102` on a Mac and in `%APPDATA%\cm0102` on Windows.

Not in this release: sound, network play and printing.
