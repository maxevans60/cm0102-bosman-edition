# Game updates (0.8.4)
Status: Ready, decisions taken as recommended (Max, 9 December: "Yes, write it"). Max can change any of Q657 to Q669.

## Problem
Players must find each new release on the forum or GitHub and download it again. Many play an old version with known faults for weeks.

## Solution
From 0.8.4, the game checks once at start for a newer Bosman Edition. It shows a short notice on the start screen with the new version, its changes and buttons. On Mac and Windows, "Update now" downloads the new version, checks its signature, installs it and starts the game again. On Linux the notice links to the download. An Options box row turns the check off.

## User stories
1. As a player, I want the game to tell me when a new version is out, so that I get fixes the same day.
2. As a player on Mac or Windows, I want to update with one click, so that I do not need to download and install by hand.
3. As a player on Linux, I want a link to the new download.
4. As a player, I want to see what changed before I update.
5. As a player, I want to skip one version, so that its notice does not come back.
6. As a player, I want to turn the check off in the Options box.
7. As a player, I want my saves, settings and databases to stay as they are after an update.
8. Awkward case: the computer is offline. The game starts as normal and shows nothing.
9. Awkward case: the download is damaged or changed on the way. The game refuses it, says so and keeps the old version.
10. Awkward case: a player is in a game or a network game. The game shows the notice only on the start screen, so no unsaved game is lost.
11. Awkward case: on Windows, the installer needs administrator rights, so Windows asks for permission. If the player says no, the old version stays.
12. Awkward case: a release is a pre-release. The game does not offer it.

## Decisions
Q653 and Q654 were settled with Max on 9 December. The rest are taken as recommended and listed for Max.

- Q653: a check at start and a notice. On by default, with an Options box row to turn it off. No player data is sent.
- Q654: "Update now" in 0.8.4. Mac uses Sparkle. Windows runs the new installer. Linux gets the notice only.
- Q655: No (Max, 9 December): the game never mentions or links to Bosman Editor.
- Q657. Update file: a static `update.json` on the project site (`https://maxevans60.github.io/cm0102-bosman-edition/update.json`), not the GitHub API. It holds the latest game version, its date, a short list of changes, and the download address and SHA-256 of each platform's file. The GitHub API limits requests and carries no signature.
- Q658. Signature: one ed25519 key pair. The private key stays on Max's Mac (in the keychain), never in a repo. The public key is built into the game. The release script signs `update.json`. The game refuses a file whose signature fails, and a download whose SHA-256 differs from the signed file. Sparkle uses the same key for the Mac appcast. The game checks ed25519 with a small library (Monocypher, BSD or CC0 licence), because mbedtls 3.6 has no ed25519.
- Q659. When: once per start, at most once a day, in the background with a 5-second limit. It never waits for the network and never changes the game (same-game rule, Q152). A failure shows nothing. The game uses its own secure connection (`secure.c`, mbedtls with root certificate checks).
- Q660. Notice: a small band on the start screen with "Bosman Edition 0.8.5 is out", the changes and the buttons Update now (Mac and Windows), Download, Later and Skip this version. Skip stores the version in settings. The notice shows only on the start screen, never in a game.
- Q661. Options box: a row "Check for updates" on the Network tab, on by default (the add-option rules apply).
- Q662. Mac: Sparkle 2 in the app bundle, signed and notarised with the app. The release script writes `appcast.xml` on the site with Sparkle's `sign_update`. Update now hands over to Sparkle's own update window, which downloads the DMG, checks the ed25519 signature and Apple's signature, replaces the app and starts it again.
- Q663. Windows: the game downloads the new `Setup.exe` to the temp folder, checks its SHA-256 against the signed `update.json`, runs it with `/S` and quits. The installer starts the game when it ends. The installer needs administrator rights (`RequestExecutionLevel admin`, Program Files), so Windows asks the player. Authenticode signing waits until after 0.8.4.
- Q664. Linux: the notice and a Download button that opens the release page. AppImage self-update is out of scope.
- Q665. Pre-releases are never offered. No downgrade and no rollback: the release page keeps older versions.
- Q666. Release order: `make_release.sh` publishes the GitHub release first, then writes and signs `update.json` and `appcast.xml` into `site/`, so the notice never points at a missing file. The files must match the live release (its SHA256SUMS). The push of main that publishes the site follows with Max's yes, as every push does (U1 build, 9 December).
- Q667. Saves: an update never touches the user folder (`~/Library/Application Support/cm0102`, `%APPDATA%`, the XDG data folder). Saves of the old version load in the new one, as today.
- Q668. A test-only setting points the check at a local address, for tests. It is never an Options box row.
- Q669. Key setup: Max runs one command on his Mac to make the key pair. Claude never sees the private key.

## Testing
Seams:
1. The update check module, through the test-only address setting (Q668) and a local test server with `update.json` signed by a test key. Tests: a good file shows the notice; a bad signature, a changed download, a timeout and no network each show nothing or a refusal, and the game starts as normal.
2. The same-save check: a game with the check on and one with it off make the same saves.
3. End to end, once per platform: a 0.8.4 test build updates itself to a test release from the local server. Mac by Sparkle, Windows by the installer (a Windows machine or Wine).

## Out of scope
- Authenticode signing on Windows (after 0.8.4).
- AppImage self-update on Linux.
- Updates in the middle of a game.

## Open decisions
None. Q657 to Q669 are taken as recommended and Max may change them.

## Slices
### U1. Key, signed update file and release steps
Blocked by: none
Delivers: the ed25519 key pair (Max runs the command), `make_release.sh` writes and signs `update.json` and `appcast.xml` after the GitHub release, and the site publishes them. A small tool checks a published file.
Merge danger: one-way door, because every later game trusts the public key built into it. Blast radius: all updates.
- [x] A dry run writes both files, signed, and the check tool accepts them.
- [x] The private key is in no file of any repo.
- [x] This spec is copied to `docs/specs/` in the game repo on the slice branch.
- [x] Max made the key pair, and `tools/release/set_update_key.sh` built the public key into `src/recomp_rt/win/update_key.h`.

### U2. Update check and notice
Blocked by: U1
Delivers: the start-screen notice on all three platforms, the Options box row, and Skip this version.
Merge danger: two-way door. Blast radius: the start screen.
- [x] The tests of seam 1 pass on Mac, Windows and Linux (U2 build, 9 December: `ctest -R update`, `tests/update/update_game_run.py`, and `update_wine.sh` and `update_linux.sh` in a linux/amd64 container). Seam 1's "changed download" is a SHA-256 check of a download, so it is tested in U4 (its box below); U2 tests a changed update.json.
- [x] The same-save check passes (updates-on and updates-off: a new game, start.sav, prematch.sav and the match check). A notice that opens and closes changes later days, as any screen does: the same-save rule compares the same steps with the option on and off.

### U3. Mac Update now
Blocked by: U2
Delivers: Sparkle in the app, signed and notarised, and Update now on Mac.
Merge danger: two-way door, but a fault can leave Mac players without updates. The review rule applies.
- [x] A test build updates itself from the local server and starts again (U3 build, 10 December: `tests/update/update_mac_run.py run`, two notarised test builds 0.8.4 and 0.9.9 with a test key, in a window and in full screen; a changed .dmg is refused and 0.8.4 stays; `update_mac_run.py quick`: a game made before the install waits for the quit, with no restart).
- [x] Gatekeeper accepts the updated app ("accepted, source=Notarized Developer ID"). Same-save passes (new game, start.sav, prematch.sav, match).
- Notes (U3 build): Sparkle names its download folder after CFBundleDisplayName, so the "/" of "CM 01/02" is U+2215 in Info.plist (check_package.py fails a "/"). A game started from a shell may not replace its own notarised bundle (macOS App Management) and Sparkle then asks for an administrator password: the test starts the app through Launch Services, as Finder does.

### U4. Windows Update now
Blocked by: U2
Delivers: download, checks, the silent installer run and the restart on Windows.
Merge danger: two-way door, but a fault can leave Windows players without updates. The review rule applies.
- [x] A test build updates itself from the local server and starts again (U4 build, 10 December, under wine 6 in a linux/amd64 container: `tests/update/update_now_files.py` makes an installer of the build and one of a 0.9.9 test copy, `tests/update/update_now_wine.sh` installs the first with /S, Update now downloads the second, checks it, runs it with "/S /UPDATE" and quits; the installer replaces the program in the same folder, writes 0.9.9 and starts the game, and the save and settings.txt stay).
- [x] A changed download is refused (a changed byte: SHA-256; a longer file: stopped during the download). The game says so, the old version stays and the file is deleted.
- [x] A "No" at the Windows permission prompt keeps the old version. Wine has no permission prompt, so the test switch `RECOMP_UPDATE_TEST_DENY=1` gives the game the ERROR_CANCELLED of ShellExecuteEx: the game says so at once, leaves no mark and keeps the old version. A real prompt is not tested (no Windows machine for the tests). The next start says so too when an update did not end (the mark `<user folder>/update/pending.txt`).
- Notes (U4 build): Update now shows only for the program in the installer's folder (a zip or build copy shows Download). The installer waits up to 60 seconds for the old program and changes nothing when it does not quit. It starts the game again only for the player, whose user folder holds the mark: an administrator who approves the prompt for a standard user does not get the game. The mark and the kept copy of U2 are the only files of the update in the user folder; saves and settings stay (Q667). Each download gets a new temp folder.
