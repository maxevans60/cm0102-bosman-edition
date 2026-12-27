<p align="center">
  <img src="https://maxevans60.github.io/cm0102-bosman-edition/assets/logo-readme.png" alt="CM 01/02 Bosman Edition" width="380">
</p>

<h1 align="center">CM 01/02: Bosman Edition</h1>

<p align="center">
  Championship Manager 01/02, rebuilt to run natively on Mac, Windows and Linux.<br>
  <a href="https://maxevans60.github.io/cm0102-bosman-edition/"><b>Download</b></a> ·
  <a href="https://github.com/maxevans60/cm0102-bosman-edition/releases">All releases</a> ·
  <a href="CHANGELOG.md">Changelog</a> ·
  <a href="https://github.com/maxevans60/cm0102-bosman-edition/issues/new/choose">Report a problem</a> ·
  <a href="https://x.com/maxevans_">Follow on X</a>
</p>

<p align="center">
  <a href="https://github.com/maxevans60/cm0102-bosman-edition/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/maxevans60/cm0102-bosman-edition?include_prereleases&label=release"></a>
  <a href="https://github.com/maxevans60/cm0102-bosman-edition/releases"><img alt="Downloads" src="https://img.shields.io/github/downloads/maxevans60/cm0102-bosman-edition/total"></a>
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-macOS%20%7C%20Windows%20%7C%20Linux%20%7C%20Steam%20Deck-blue">
  <a href="https://github.com/maxevans60/cm0102-bosman-edition/commits/main"><img alt="Last commit" src="https://img.shields.io/github/last-commit/maxevans60/cm0102-bosman-edition"></a>
</p>

<p align="center">
  <img src="https://maxevans60.github.io/cm0102-bosman-edition/assets/post-060-choose-season.png" alt="The Choose Season screen, with a tile for each season" width="49%">
  <img src="https://maxevans60.github.io/cm0102-bosman-edition/assets/s1@2x.png" alt="The squad screen in widescreen" width="49%">
</p>

## What it is

The 2002 game, version 3.9.68, translated function by function from the original Windows program into C and compiled for each platform. There is no emulator. The match engine, transfers and every game decision are the 2002 code.

Each download is ready to play. It includes the game files from the free release Eidos published in 2008, with the last official patch. No CD and no Wine.

## Features

- macOS 11 or later (Apple silicon and Intel), Windows 10 and 11 (64-bit) and 64-bit Linux. The AppImage also runs on the Steam Deck in desktop mode.
- Widescreen at 1280 × 800 in a resizable window with sharp scaling, or the original 800 × 600 layout.
- A Dark skin with sharp text, and a match screen with a 2D pitch of all 22 players, a replay of each goal (at Fast and slower commentary speeds) and a momentum graph. Classic, the game's own look, is the default.
- Any season from 2001/02 to 2026/27, each with its own database, leagues, cups, European and international competitions, substitute rules, foreign player rules and transfer windows.
- In a long game the rules change each July as they did in real life, with a news item that lists the changes. You can switch this off.
- Real club counts, play-offs, play-outs, splits and cups by season in many nations. Some formats are not exact.
- The 2001/02 tile has three versions of the official data: 3.9.60 (the default), 3.9.65 and 3.9.68.
- A Custom database tile for your own database folder.
- Network games with friends, online or on your own network, with no patch, VPN or router setting. Mac, Windows and Linux players play in one game.
- A Rules tab with more than 40 rule options, for example inflation, real regens and no foreign player limits. Each rule option is off by default, and a game keeps the rules it started with.
- Best XI and squad depth on one screen, and an Assistant that picks the best, fittest or under-21 team.
- Clickable player and club names, three styles of attribute colours, rating colours, larger text, condition and morale.
- Quick result on match day, holiday until the next match, faster holiday days and Faster and Fastest commentary speeds.
- Save names with your club or national team and the date, the last three copies of each save kept as backups, and Restore Last Saved Game on the front screen.
- Keyboard shortcuts, and a window that reopens where you left it.

Every option has a row in Bosman Edition Options and a line in `settings.txt` in the save folder. In the base game (2001/02, 3.9.68, Changing rules off and every rule option off) no feature changes a match result. The [site](https://maxevans60.github.io/cm0102-bosman-edition/#questions) lists every setting and its default.

## Install

| | |
|---|---|
| Mac | Open the `.dmg` and drag the game to Applications. If macOS says it cannot check the app, open System Settings, then Privacy & Security, and click Open Anyway. |
| Windows | Run `Setup.exe`. If Windows shows "Windows protected your PC", click More info, then Run anyway. |
| Linux and Steam Deck | Download the `.AppImage`, allow it to run as a program in its Properties, and double-click it. On the Steam Deck, use Desktop Mode. |

Saves are in `~/Library/Application Support/cm0102` (Mac), `%APPDATA%\cm0102` (Windows) and `~/.local/share/cm0102` (Linux). Updates do not touch them. The Open folder button on Load Game opens the folder.

## Releases

The [changelog](CHANGELOG.md) says what each release added.

## How it works

The original program is about 9,400 functions of 32-bit x86 code. The recompiler in [`tools/recomp`](tools/recomp) translates each function into C. A small runtime in [`src/recomp_rt`](src/recomp_rt) replaces the Windows calls (windows, drawing, files, sound, input) with SDL2. Fixes and features hook the game at checked addresses, and the build stops if a hooked address no longer matches the original. Tests play the game from a new game to the first news, play matches, and compare saved games byte for byte.

## Build from source

This section is for developers. To play, use the downloads above, which include everything.

The source code here is that of 0.8.16. The source code of the new parts of 0.9.0 is not published, so a build from source gives 0.8.16.

The source code in this repository holds no part of the original game, so a build from source needs your own copy of the 2008 free release (`CM0102.iso`) and the official 3.9.68 patch (`cm0102_3968.exe`).

```bash
python3 -m pip install capstone
python3 tools/clean_files/make_clean_files.py CM0102.iso cm0102_3968.exe ../clean-3968
cmake -S . -B build -DCM0102_EXE=../clean-3968/cm0102.exe -DRECOMP_PYTHON=python3
cmake --build build -j 8 --target cm0102_recomp
```

The first command checks each file against [`tools/clean_files/manifest.tsv`](tools/clean_files/manifest.tsv) and needs `bsdtar` and `unshield`. The build needs CMake 3.20, a C compiler, Python 3 with `capstone`, and SDL2. [`tools/release/make_release.sh`](tools/release/make_release.sh) makes the Mac, Windows and Linux downloads.

## Report a problem

Open an [issue](https://github.com/maxevans60/cm0102-bosman-edition/issues/new/choose) with your computer, the game version and what you did before it happened. For a display problem, press Ctrl+Shift+D in the game (Cmd+Shift+D on a Mac) and paste the report it copies to the clipboard.

## Credits

Sports Interactive made Championship Manager 01/02. Eidos published it and made it free in 2008. The CM 01/02 Update Team at [champman0102.co.uk](https://champman0102.co.uk) makes the yearly databases, and the download includes 21 of them.

The movement of the players on the 2D pitch uses figures that this project derived from open football data. The download holds no raw data. The fonts of the Dark skin are Barlow and Arimo, under the [SIL Open Font License 1.1](https://openfontlicense.org).

- IDSSE: Bassek, Rein, Weber and Memmert (2025), "An integrated dataset of spatiotemporal and event data in elite soccer", Scientific Data 12:195. Data on [figshare](https://doi.org/10.6084/m9.figshare.28196177), under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- [SkillCorner Open Data](https://github.com/SkillCorner/opendata), Copyright (c) 2020 SkillCorner, under the MIT licence.
- Wyscout events: Pappalardo, Cintia, Rossi, Massucco, Ferragina, Pedreschi and Giannotti (2019), "A public data set of spatio-temporal match events in soccer competitions", Scientific Data 6:236. Data on [figshare](https://doi.org/10.6084/m9.figshare.c.4415000), under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

## Legal

The Bosman Edition is an unofficial fan project. It is not affiliated with or endorsed by Sports Interactive, SEGA, Eidos or Square Enix. Championship Manager is a trademark of Square Enix. The downloads include the game files from the 2008 free release.

The source code in this repository, which is that of 0.8.16, is released under the [GNU General Public License v3.0](LICENSE) from 0.6.0, and under CC0 1.0 up to 0.5.0. The licence covers only the code written for this project, not the original game, its data, its logo or the Update Team databases, which belong to their owners. The function names in `docs/research/function-map/names.tsv` are under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The full function map has its own repository, [cm0102-function-map](https://github.com/maxevans60/cm0102-function-map).

The downloads of 0.9.0 and later are under the [PolyForm Noncommercial License 1.0.0](LICENSE-0.9.0.md). You may play, share, change and build on them free of charge, but you may not sell them, charge for access to them or use them in a paid product or service. The licence text decides. The source code of the new parts is not in this repository. The original game and the databases in the downloads belong to their owners, and the fonts and libraries have their own licences.
