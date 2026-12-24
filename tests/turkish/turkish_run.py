#!/usr/bin/env python3
"""A Turkish game in the running game: screenshots and checks.

Usage:
    python3 tests/turkish/turkish_run.py <cm0102_recomp> <game folder> <out folder> language|name|match|keyboard|letters|names|report|screens|eras|people
        [--dir <fixtures folder>]

"screens" shows the Bosman Edition screens in Turkish (data/turkish/texts.tsv): the Options box with its tabs and a help
line, Choose Season, the game list of Network Play and the Best XI tab; RECOMP_TURKISH_DRAWLOG=1 puts every drawn text in
the logs ("turkish shown" for a text of the table, "turkish plain" for the others).
"eras" starts a new game in Turkish in the seasons 2004 and 2012 (RECOMP_START_SEASON, changing rules on, the names
table of the build) and opens the Fenerbahçe General Info: the Turkish league is "Süper Lig" in one and "Spor Toto Süper
Lig" in the other (data/turkish/comp_eras.tsv, one Turkish name per season of the game). It also starts games of England,
France, Sweden and Russia in 2001 and 2010 and opens the Competitions screen: the competitions that share an English
text (Division 2 of France and Sweden, the Premier League of England and Russia) show their own Turkish name.
"names" starts a new game in Turkish, opens the Fenerbahçe squad from the player search and then its General
Info, so that the screens show Turkish players, the club and the stadium. "language" picks Türkçe in Game Settings, starts the game again, starts a new game, saves it, and loads the save
in Turkish and then in English. "name" types a manager name with all six Turkish letters in a Turkish game.
"match" loads prematch.sav (tests/fixtures/fixtures.py) in Turkish, answers the Henry bid and plays the friendly
at Basel, with our commentary lines. "letters" types a manager name and a save name with all six
letters through SDL's text events, saves, and loads the save in Turkish and in English
(TURKISH_FONTS=traditional picks the Traditional font first). "report" starts a new game in Turkish, presses the report key on the news screen and checks the report files (text, hash,
screenshot, no folder path), then loads the save in English and checks that the key saves nothing. "keyboard" starts the game on a Turkish and on a US keyboard
(RECOMP_KEYBOARD): the first start takes Turkish from a Turkish one, and a game.cfg with English stays English. Screens go to <out folder> as .png, the program's logs to <out folder> as
<run>.txt. TURKISH_WORK=<prefix> names the temporary user folder (the Windows build under wine needs an ASCII one:
it reads RECOMP_USER_DIR in its ANSI code page). A run fails on a message box, on a "{" in a drawn text (a marker that nothing took) and on an exit code.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
import fixtures  # noqa: E402
import lng_fit_run  # noqa: E402
import smoke_run  # noqa: E402

TURKISH, ENGLISH = 13, 0        # the language int of game.cfg
MODE = "classic"
SAVE = lng_fit_run.SAVE
# Game bytes of the six slots (src/recomp_rt/win/turkish_text.h).
SLOTS = {"Ğ": b"\x81", "ğ": b"\x8d", "İ": b"\x8f", "ı": b"\x90", "Ş": b"\x9d", "ş": b"\xa4"}

# The first start: Game Settings, the Language list, Türkçe (its last row), Ok.
PICK = ["1000 click 400 300", smoke_run.SETTINGS_WAIT, "3000 click 593 160", "5000 click 496 369",
        "7000 dump {d}/settings.bmp", "7500 click 662 524", "wait setup", "3000 dump {d}/setup.bmp", "4000 quit"]
# A later start has no settings screen.
LATER = ["1000 click 400 300", "wait setup"]
NEW_GAME = [s for s in lng_fit_run.NEW_GAME if s not in smoke_run.STEPS[:2] and "screen:0x823950" not in s]
LOAD = [s for s in lng_fit_run.LOAD if s not in ("1000 click 400 300", "wait setup", "2000 quit")]


def game_bytes(text):
    return b"".join(SLOTS.get(c) or c.encode("cp1252") for c in text)


def typed(text):
    """The text of an "input" step as ASCII: each UTF-8 byte as %XX (the Windows build reads its script as ANSI)."""
    return "".join("%%%02X" % b for b in text.encode("utf-8"))


def set_language(user, language):
    with open(os.path.join(user, "game.cfg"), "r+b") as f:
        f.seek(8)
        f.write(language.to_bytes(4, "little"))


def language_of(user):
    with open(os.path.join(user, "game.cfg"), "rb") as f:
        return int.from_bytes(f.read()[8:12], "little")


def play(program, game, user, out, name, steps, env=None):
    r, took = fixtures.run(program, game, MODE, user, smoke_run.scaled_steps(MODE, out, steps), env or {}, 900)
    with open(os.path.join(out, name + ".txt"), "w", encoding="utf-8", errors="replace") as f:
        f.write(r.stderr)
    bad = [line for line in r.stderr.splitlines()
           if "recomp: message box from" in line or line.startswith("recomp: turkish brace")]
    forms = len(re.findall("recomp: turkish form ", r.stderr))
    print(f"{name}: code {r.returncode} after {took:.0f} s, {forms} suffix forms" + "".join("\n  " + b for b in bad))
    return r.returncode == 0 and not bad


# The Bosman Edition screens, each in its own start: positions for 800x600 (tests/smoke/options_box_run.py,
# season_screen_run.py, network_run.py and best_xi_run.py).
OPTIONS_STEPS = LATER + ["1500 click 277 425", "3500 dump {d}/options-1.bmp", "4000 move 250 192", "4500 dump {d}/options-help.bmp",
                         "5000 click 584 155", "6000 dump {d}/options-2.bmp", "6500 click 680 155", "7500 dump {d}/options-3.bmp",
                         "8000 click 485 155", "9000 dump {d}/options-rules.bmp"]
# The Rules list holds about 60 lines: the arrow down of the scroll bar moves it two lines. The help line of a rule
# shows while the mouse is over its row: after 4 clicks "Future transfers further ahead" (list line 10) is at y 268,
# after 24 "Inflation" (line 49) at y 240; then 40 clicks show the end of the list.
OPTIONS_STEPS += ["%d click 718 468" % (9150 + 500 * k) for k in range(4)]
OPTIONS_STEPS += ["11300 move 718 300", "11800 move 250 268", "12800 dump {d}/options-help-future.bmp"]
OPTIONS_STEPS += ["%d click 718 468" % (13200 + 300 * k) for k in range(20)]
OPTIONS_STEPS += ["19500 move 718 300", "20000 move 250 240", "21000 dump {d}/options-help-inflation.bmp", "21200 move 250 268", "21800 dump {d}/options-help-ticket.bmp", "22000 move 250 296", "22500 move 250 242", "23200 dump {d}/options-help-inflation2.bmp"]
OPTIONS_STEPS += ["%d click 718 468" % (23500 + 200 * k) for k in range(16)] + ["27000 dump {d}/options-rules-end.bmp"]
OPTIONS_STEPS += ["27500 click 395 155", "28500 dump {d}/options-4.bmp", "29000 click 444 524", "wait setup", "1000 quit"]
SEASON_STEPS = LATER + ["1500 click 277 109", "wait seasons", "2500 dump {d}/season.bmp", "3000 click 132 182",
                        "4000 dump {d}/season-tile.bmp", "4500 quit"]
LOBBY_STEPS = LATER + ["1000 click 277 346", "3500 click 612 243", "5500 dump {d}/lobby.bmp", "6000 quit"]
BEST_XI = ["2500 click 45 165", "4000 click 150 156 | 199 203", "wait screen:0x454900", "1500 click 592 135",
           "3000 click 540 241 | 928 288", "5000 dump {d}/best-xi.bmp", "5500 click 712 25",
           "7000 dump {d}/best-xi-formation.bmp", "7500 quit"]


# Compare players: the tour of tests/smoke/compare_run.py up to the comparison screen (full and 3-letter axis names).
import compare_run  # noqa: E402
COMPARE = [x for x in compare_run.TOUR[:compare_run.TOUR.index("2000 dump {d}/5-comparison-screen.bmp") + 1]
           if "4b-best-xi" not in x] + ["3000 quit"]


# The Training screen of Arsenal: the General tab (positions of the players in a column of 81 px) and the Fitness tab.
TRAINING = ["2500 click 45 165", "4000 click 150 156", "wait screen:0x454900", "1500 click 307 527", "wait screen:0x8b5a10",
            "2000 click 445 97", "2500 dump {d}/training-general.bmp", "3000 click 580 97", "4000 dump {d}/training-fitness.bmp",
            "4500 quit"]


# Our own tactics screen additions (saved teams, tactics pick), both off by default: the Assistant drop-down with the
# saved team items, the Save team box, the Pick Player box, and the tactics screen with the position of each place.
import same_save_views  # noqa: E402
TEAMS = same_save_views.SQUAD_PICKED + [
    "4500 click 592 135", "6000 dump {d}/teams-assistant.bmp", "6500 click 540 241 | 931 289", "8000 dump {d}/teams-save-box.bmp",
    "8500 click 575 306", "10000 click 592 135", "11000 dump {d}/teams-assistant-loaded.bmp", "11500 click 400 150",
    "12500 click 169 527", "wait screen:0x899ea0", "2000 dump {d}/tactics-places.bmp", "2500 click 125 181",
    "4500 dump {d}/tactics-pick-box.bmp", "5000 quit"]


# The profile of a Brazilian player (Edu, row 11 of the Arsenal squad list): the nation, age and contract lines.
PROFILE = ["2500 click 45 165", "4000 click 150 156 | 199 203", "wait screen:0x454900", "2000 click 205 415",
           "4000 dump {d}/profile-edu.bmp", "4500 quit"]


def teams(program, game, user, out):
    with open(os.path.join(user, "settings.txt"), "a", encoding="utf-8") as f:
        f.write("saved_teams = on\ntactics_pick = on\n")
    log = {"RECOMP_TURKISH_DRAWLOG": "1"}
    return play(program, game, user, out, "teams", LATER + LOAD[:-1] + ["wait first-news"] + TEAMS, log)


def screens(program, game, user, out, folder):
    log = {"RECOMP_TURKISH_DRAWLOG": "1"}
    ok = True
    for name, steps in (("options", OPTIONS_STEPS), ("season", SEASON_STEPS), ("lobby", LOBBY_STEPS)):
        ok = play(program, game, user, out, name, steps, log) and ok
    # The Save folder row draws the whole path: the Turkish letters of the user folder name must not become "?".
    # A short path has no "..." in front, and Windows writes "\\" between the parts, so only the folder name is searched.
    folder_name = os.path.basename(os.path.dirname(user))
    with open(os.path.join(out, "options.txt"), encoding="utf-8", errors="replace") as f:
        drawn = any(line.startswith("recomp: turkish plain ") and folder_name in line for line in f)
    if not any(c in SLOTS for c in folder_name):
        # Wine needs an ASCII folder (TURKISH_WORK): the path then holds no Turkish letter and proves nothing.
        print("options: the Save folder path check SKIPPED, the test folder name has no Turkish letter "
              "(the path fix is proven where the folder name has one, as on the Mac and the Linux run)")
    else:
        print("options: the Save folder path " + ("shows the folder name with its letters" if drawn else "LOST A LETTER (or is not drawn)"))
        ok = drawn and ok
    shutil.copyfile(os.path.join(folder, "start.sav"), os.path.join(user, "start.sav"))
    ok = play(program, game, user, out, "best-xi", LATER + LOAD[:-1] + ["wait first-news"] + BEST_XI, log) and ok
    ok = play(program, game, user, out, "training", LATER + LOAD[:-1] + ["wait first-news"] + TRAINING, log) and ok
    ok = play(program, game, user, out, "profile", LATER + LOAD[:-1] + ["wait first-news"] + PROFILE, log) and ok
    ok = play(program, game, user, out, "compare", LATER + LOAD[:-1] + ["wait first-news"] + COMPARE, log) and ok
    ok = teams(program, game, user, out) and ok       # last: it leaves saved_teams and tactics_pick on in settings.txt
    return ok


def commentary_made(out):
    """1 when a Turkish commentary line was drawn from our lines (data/turkish/events.tsv) in the match run: the game
    logs "turkish events N" at its 1st, 10th, 100th and 1000th line. The engine reads events_eng.cfg as an English game does."""
    with open(os.path.join(out, "match.txt"), encoding="utf-8", errors="replace") as f:
        counts = [int(n) for n in re.findall(r"recomp: turkish events (\d+)", f.read())]
    print(f"Turkish commentary lines: {max(counts, default=0)}+")
    return 100 in counts


# A first start that takes what Game Settings shows, and a start with game.cfg.
FIRST = ["1000 click 400 300", smoke_run.SETTINGS_WAIT, "7000 dump {d}/keyboard-settings.bmp", "7500 click 662 524",
         "wait setup", "3000 dump {d}/keyboard-setup.bmp", "4000 quit"]


def keyboard(program, game, user, out):
    """The start language by the keyboard layout."""
    def check(name, steps, keys, want):
        if not play(program, game, user, out, name, steps, {"RECOMP_KEYBOARD": keys}):
            return False
        got = language_of(user)
        if got != want:
            print(f"FAIL: {name}: language {got}, not {want}")
        return got == want

    if not check("first-tr", FIRST, "tr", TURKISH):
        return False
    # The same first start, on to a save: the six letters work before any start with Turkish in game.cfg.
    os.remove(os.path.join(user, "game.cfg"))
    if not check("first-save", FIRST[:2] + ["7500 click 662 524"] + NEW_GAME + SAVE_LETTERS, "tr", TURKISH):
        return False
    if LETTERS + ".sav" not in os.listdir(user):
        print("FAIL: first-save: saves", ascii(sorted(n for n in os.listdir(user) if n.endswith(".sav"))))
        return False
    set_language(user, ENGLISH)
    if not check("later-tr", LATER + ["3000 quit"], "tr", ENGLISH):
        return False
    os.remove(os.path.join(user, "game.cfg"))
    return check("first-us", [x.replace("keyboard-", "us-") for x in FIRST], "us", ENGLISH)


def name_steps():
    """A new game whose manager has every slot letter in the name."""
    steps = list(NEW_GAME)
    for old, new in (("Test", "ĞŞık"), ("Smoke", "İğneşoğlu")):
        k = next(i for i, s in enumerate(steps) if s.endswith(" type " + old))
        steps[k] = steps[k].replace(" type " + old, " input " + typed(new))     # SDL's text events, as a keyboard
    k = next(i for i, s in enumerate(steps) if s.endswith(" click 705 572") and i > k)
    steps.insert(k, "6000 dump {d}/name-entry.bmp")
    return steps + ["2000 dump {d}/name-news.bmp", "2500 click 45 165", "wait popup", "800 dump {d}/name-menu.bmp",
                    "1500 quit"]


# Six letters in the save name, typed as a keyboard does.
LETTERS = "ĞğİıŞş"
SAVE_LETTERS = (["2500 click 45 342", "4500 click 140 334"] + [f"{5000 + 50 * i} key 8" for i in range(40)]
                + [f"7500 input {typed(LETTERS)}", "8700 dump {d}/save-name.bmp", "9500 click 705 572", "16500 quit"])


def loaded_steps(name):
    """Load the one save and wait for its first news screen. A load that does not finish times out and fails."""
    return LATER + LOAD[:-1] + ["wait first-news", f"2000 dump {{d}}/{name}.bmp", "2500 quit"]


def match_steps():
    """The match check's steps with screen dumps: the bid screens, then the commentary of both halves."""
    # The left bar buttons of a Turkish game, as game bytes (%XX): Maçı Başlat, Maça Devam Et, Oyuna Devam Et.
    turkish = {"wait label:Kick Off": "wait label:Ma%E7%90%0ABa%A4lat",
               "wait label:Re-start 600000": "wait label:Ma%E7a%0ADevam 600000",
               "wait label:Continue 600000": "wait label:Oyuna%0ADevam 600000"}
    steps = [turkish.get(s, s) for s in smoke_run.MATCH_STEPS_ORIGINAL]

    def after(step, more, extra=0):
        k = steps.index(step) + 1 + extra
        steps[k:k] = more

    after("wait screen:0x454900", ["800 dump {d}/squad.bmp"])
    after(turkish["wait label:Continue 600000"], ["800 click 704 97", "2000 dump {d}/report.bmp"])
    after("wait screen:0x8efda0", ["800 dump {d}/bid-confirm.bmp"])
    after("wait screen:0x8e9760", ["800 dump {d}/bid.bmp"])
    after(turkish["wait label:Kick Off"], [f"{t} dump {{d}}/first-{i:02d}.bmp" for i, t in enumerate(range(1800, 12000, 700))],
          extra=1)
    after(turkish["wait label:Re-start 600000"], [f"{t} dump {{d}}/second-{i:02d}.bmp"
                                         for i, t in enumerate(range(1800, 12000, 900))], extra=1)
    steps[-1] = "3000 quit"                 # the match check waits for its save instead
    return steps


# The manager menu, Player & Staff Search, the club link of a Fenerbahçe player, then General Info.
FENERBAHCE = ["1500 click 45 165", "wait popup", "800 click 180 302", "3500 click 380 346", "6000 dump {d}/squad.bmp",
              "7000 click 721 97", "10000 dump {d}/info.bmp", "11000 quit"]


# The main screens of a Turkish game with our own club (Arsenal): news, the manager menu, squad, a player, the Finances &
# Info tab, Transfers, Next Match, the competition's table and fixtures, and Tactics.
SCREENS = ["2000 dump {d}/s01-news.bmp", "2500 click 45 165", "wait popup", "800 dump {d}/s02-menu.bmp",
           "1500 click 150 156 | 199 203", "wait screen:0x454900", "1500 dump {d}/s03-squad.bmp",
           "1500 click 230 233", "5000 dump {d}/s04-player.bmp", "5500 click 358 573", "wait screen:0x454900",
           "1500 click 720 97", "3500 dump {d}/s05-finances.bmp", "4500 click 307 97", "6500 dump {d}/s06-transfers.bmp",
           "7500 click 445 97", "9500 dump {d}/s07-nextmatch.bmp", "10500 click 565 97", "12500 dump {d}/s08-club-fixtures.bmp",
           "13500 click 584 527", "16000 dump {d}/s09-table.bmp", "17000 click 530 97", "19000 dump {d}/s10-fixtures.bmp",
           "20000 click 358 97", "22000 dump {d}/s11-results.bmp", "23000 click 358 573", "wait screen:0x454900",
           "1500 click 169 527", "wait screen:0x899ea0", "2000 dump {d}/s12-tactics.bmp", "3000 click 705 573",
           "wait screen:0x454900", "1500 click 45 165", "wait popup", "800 click 150 385", "3500 dump {d}/s13-transfers-menu.bmp",
           "4500 click 45 165", "wait popup", "800 click 150 364", "3500 dump {d}/s14-jobinfo.bmp", "4500 quit"]


# The report key: Cmd+Shift+R on a Mac, Ctrl+Shift+R elsewhere.
def report_key():
    elsewhere = sys.platform != "darwin" or os.environ.get("RECOMP_KEYS_WINDOWS")
    return ("ctrl" if elsewhere else "gui") + "+shift+r"


def report_dirs(user):
    folder = os.path.join(user, "reports")
    return sorted(os.path.join(folder, n) for n in os.listdir(folder)) if os.path.isdir(folder) else []


def report_check(user, out, work):
    """The one report of the run: its lines, hashes and screenshot, and no folder path."""
    made = report_dirs(user)
    # The second report is from the file dialog: its text file only.
    if len(made) != 2 or os.listdir(made[1]) != ["report.txt"] or sorted(os.listdir(made[0])) != ["report.txt",
                                                                                                "screen.png"]:
        print("FAIL: report folders", [(d, os.listdir(d)) for d in made])
        return False
    shutil.copyfile(os.path.join(made[0], "report.txt"), os.path.join(out, "report.txt"))
    shutil.copyfile(os.path.join(made[0], "screen.png"), os.path.join(out, "report-screen.png"))
    with open(os.path.join(made[0], "report.txt"), encoding="utf-8") as f:
        text = f.read()
    with open(os.path.join(made[0], "screen.png"), "rb") as f:
        png = f.read()
    keys = set()
    with open(os.path.join(HERE, "..", "..", "data", "turkish", "text.tsv"), encoding="utf-8") as f:
        keys = {line.split("\t")[0] for line in f if line.strip() and not line.startswith("#")}
    found = [h for h in re.findall(r"^([0-9a-f]{16})\tgame text\t", text, re.M) if h in keys]
    raw = b""
    at = 8
    while at < len(png):
        n = int.from_bytes(png[at:at + 4], "big")
        kind, data = png[at + 4:at + 8], png[at + 8:at + 8 + n]
        if zlib.crc32(kind + data) != int.from_bytes(png[at + 8 + n:at + 12 + n], "big"):
            print("FAIL: png chunk", kind)
            return False
        if kind == b"IHDR":
            width, height = int.from_bytes(data[:4], "big"), int.from_bytes(data[4:8], "big")
        elif kind == b"IDAT":
            raw += data
        at += 12 + n
    pixels = zlib.decompress(raw)
    ok = png.startswith(b"\x89PNG") and len(pixels) == (width * 3 + 1) * height and len(set(pixels)) > 8
    private = [p for p in (os.path.expanduser("~"), work, os.path.realpath(work), "/Users/", "/home/", ":\\")
               if p and p.lower() in text.lower()]
    on_screen = text.split("Text drawn since the screen opened:")[-1].strip()
    print(f"report: {len(found)} hashes of text.tsv, {len(on_screen.splitlines())} screen texts, {width}x{height} png")
    if private:
        print("FAIL: the report holds", private)
    if not found or not on_screen:
        print("FAIL: no hash or no screen text")
    return ok and bool(found) and bool(on_screen) and not private


def main(argv):
    if len(argv) < 5 or argv[4] not in ("language", "name", "match", "keyboard", "letters", "names", "report", "screens", "eras", "people", "main"):
        print(__doc__)
        return 2
    program, game, out, what = os.path.abspath(argv[1]), os.path.abspath(argv[2]), os.path.abspath(argv[3]), argv[4]
    folder = argv[argv.index("--dir") + 1] if "--dir" in argv else fixtures.DEFAULT_DIR
    os.makedirs(out, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=os.environ.get("TURKISH_WORK", "cm0102-turkish-Çağrı Şahin ")) as work:    # a Turkish user folder
        user = os.path.join(work, "user")
        os.makedirs(user)
        fixtures.write_settings(user, MODE, [])
        ok = what == "keyboard" or (play(program, game, user, out, "pick", PICK) and language_of(user) == TURKISH)
        if what == "keyboard":
            ok = keyboard(program, game, user, out)
        elif not ok:
            print("FAIL: game.cfg does not hold Turkish")
        elif what == "language":
            ok = play(program, game, user, out, "new", LATER + ["500 dump {d}/restart.bmp"] + NEW_GAME[1:]
                      + ["2000 dump {d}/news.bmp"] + lng_fit_run.SAVE_AS[:-1]
                      + ["13000 dump {d}/saved.bmp", "16500 quit"])
            ok = ok and os.path.exists(os.path.join(user, SAVE + ".sav"))

            def load(name):
                return LATER + LOAD + [f"3000 dump {{d}}/{name}.bmp", "3500 press space",
                                       f"5500 dump {{d}}/{name}-2.bmp", "6500 quit"]

            ok = ok and play(program, game, user, out, "load-tr", load("load-tr"))
            if ok:
                set_language(user, ENGLISH)
                ok = play(program, game, user, out, "load-en", load("load-en"))
        elif what == "letters":
            fonts = os.environ.get("TURKISH_FONTS") == "traditional"
            if fonts:
                os.remove(os.path.join(user, "game.cfg"))
                k = PICK.index("5000 click 496 369") + 1
                steps = PICK[:k] + ["6000 click 593 205", "7000 dump {d}/fonts.bmp", "7500 click 504 206"] \
                    + ["8500 dump {d}/settings.bmp", "9000 click 662 524", "wait setup", "4000 quit"]
                ok = play(program, game, user, out, "pick-fonts", steps)
            ok = ok and play(program, game, user, out, "name", LATER + name_steps()[1:-4] + SAVE_LETTERS)
            saved = os.path.join(user, LETTERS + ".sav")
            names = sorted(n for n in os.listdir(user) if n.endswith(".sav"))
            print("saves:", ascii(names))
            ok = ok and LETTERS + ".sav" in names and os.path.getsize(saved) > 0
            if ok:
                shutil.copyfile(saved, os.path.join(out, "six-letters.sav"))
                ok = play(program, game, user, out, "load-tr", loaded_steps("load-tr"))
                set_language(user, ENGLISH)
                ok = ok and play(program, game, user, out, "load-en", loaded_steps("load-en"))
        elif what == "report":
            ok = play(program, game, user, out, "report", LATER + NEW_GAME[1:]
                      + ["2000 dump {d}/news.bmp", f"2500 press {report_key()}"] + lng_fit_run.SAVE_AS[:-2]
                      + ["8000 dump {d}/save-dialog.bmp", f"8500 press {report_key()}", "9500 click 705 572", "16500 quit"])
            ok = ok and report_check(user, out, work)
            if ok:
                set_language(user, ENGLISH)
                ok = play(program, game, user, out, "report-en", LATER + LOAD + [f"3000 press {report_key()}",
                                                                                 "5000 quit"])
                if len(report_dirs(user)) != 2:
                    print("FAIL: the key saved a report in an English game")
                    ok = False
        elif what == "screens":
            ok = screens(program, game, user, out, folder)
        elif what == "eras":
            fixtures.write_settings(user, MODE, [("changing_rules", "on"), ("database", None)])
            table = os.path.join(os.path.dirname(program), "seasons", "rules.tsv")
            for year in (2004, 2012):
                env = {"RECOMP_START_SEASON": str(year), "RECOMP_RULES_TABLE": table, "RECOMP_TURKISH_DRAWLOG": "1"}
                ok = play(program, game, user, out, f"era-{year}", LATER + NEW_GAME[1:] + FENERBAHCE, env) and ok
                os.replace(os.path.join(out, "info.bmp"), os.path.join(out, f"era-{year}-info.bmp"))
            # Competitions that share an English text (Division 2 of France and Sweden in 2001, the Premier League of
            # England and Russia in 2010): a game of England, France, Sweden and Russia, then the Competitions screen.
            sys.path.insert(0, os.path.join(HERE, "..", "seasons"))
            import rules_report_check as rrc
            league = rrc.league_steps(["England", "France", "Sweden", "Russia"], [])
            league = league[league.index("2500 click 277 177"):league.index("wait first-news 3600000") + 1]
            for year in (2001, 2010):
                env = {"RECOMP_START_SEASON": str(year), "RECOMP_RULES_TABLE": table, "RECOMP_TURKISH_DRAWLOG": "1"}
                # The Competitions menu lists the nations (France y 283, Russia 303, Sweden 323): open the ones of the year.
                opened = {2001: (("france", 283), ("sweden", 323)), 2010: (("russia", 303),)}[year]
                steps = LATER + league + ["2500 click 45 211", "3000 dump {d}/shared-%d.bmp" % year]
                # A step's time counts from the last wait, so the times only grow.
                for k, (nation, y) in enumerate(opened):
                    steps += [f"{4000 + 3000 * k} move 130 {y}", "%d dump {d}/shared-%d-%s.bmp" % (5000 + 3000 * k, year, nation)]
                steps += ["%d quit" % (5500 + 3000 * len(opened))]
                ok = play(program, game, user, out, f"shared-{year}", steps, env) and ok
        elif what == "people":
            # The Turkish names of the database of the season (data/turkish/people/<database>.tsv): the Fenerbahce squad
            # of 2012 and the Besiktas squad of 2025 (December 2025), where the stored birth year is shifted.
            fixtures.write_settings(user, MODE, [("changing_rules", "on"), ("database", None)])
            table = os.path.join(os.path.dirname(program), "seasons", "rules.tsv")
            # The player search lists the players of the region; a click on the club of a row opens its squad. The row of
            # Besiktas (y 366 in 2025) shows the squad of a club of the big four in the database December 2025.
            def squad(row):
                return ["1500 click 45 165", "wait popup", "800 click 180 302", "3500 click 380 %d" % row,
                        "6000 dump {d}/squad.bmp", "7000 quit"]
            for year, row in ((2012, 346), (2025, 366)):
                env = {"RECOMP_START_SEASON": str(year), "RECOMP_RULES_TABLE": table, "RECOMP_TURKISH_DRAWLOG": "1"}
                ok = play(program, game, user, out, f"people-{year}", LATER + NEW_GAME[1:] + squad(row), env) and ok
                os.replace(os.path.join(out, "squad.bmp"), os.path.join(out, f"people-{year}-squad.bmp"))
            # The database December 2025 in its own season (Choose Season tile): its years are stored 24 early and the game
            # holds them +24, so the people table of the stored year must still find the players (name years, 0.8.14 fault).
            row = int(os.environ.get("TURKISH_YEARS_ROW", "366"))
            shutil.copytree(os.path.join(folder, "databases", "December 2025"), os.path.join(user, "Databases", "December 2025"))
            fixtures.write_settings(user, MODE, [("changing_rules", "on"), ("database", "folder:December 2025")])
            steps = LATER + NEW_GAME[1:] + ["1500 click 45 165", "wait popup", "800 click 180 302", "3200 dump {d}/list.bmp",
                                            "3500 click 380 %d" % row, "6000 dump {d}/squad.bmp", "7000 quit"]
            ok = play(program, game, user, out, "people-db", steps, {"RECOMP_TURKISH_DRAWLOG": "1"}) and ok
            if os.environ.get("TURKISH_YEARS_LOAD"):
                # A loaded save: the same game saved, then loaded; the squad shows the same names (the save holds the moved years).
                ok = play(program, game, user, out, "people-db-save", LATER + NEW_GAME[1:] + ["2000 dump {d}/news.bmp"]
                          + lng_fit_run.SAVE_AS[:-1] + ["13000 dump {d}/saved.bmp", "16500 quit"], {}) and os.path.exists(os.path.join(user, SAVE + ".sav")) and ok
                steps = LATER + LOAD + ["3000 dump {d}/loaded.bmp", "3500 press space", "9000 click 45 165", "wait popup", "800 click 180 302",
                                        "3500 click 380 %d" % row, "6000 dump {d}/squad.bmp", "7000 quit"]
                ok = play(program, game, user, out, "people-db-load", steps, {"RECOMP_TURKISH_DRAWLOG": "1"}) and ok
                if os.path.exists(os.path.join(out, "squad.bmp")): os.replace(os.path.join(out, "squad.bmp"), os.path.join(out, "people-db-load-squad.bmp"))
            for name in ("list", "squad"):
                if os.path.exists(os.path.join(out, name + ".bmp")): os.replace(os.path.join(out, name + ".bmp"), os.path.join(out, f"people-db-{name}.bmp"))
        elif what == "main":
            ok = play(program, game, user, out, "main", LATER + NEW_GAME[1:] + SCREENS, {"RECOMP_TURKISH_DRAWLOG": "1"})
        elif what == "names":
            ok = play(program, game, user, out, "names", LATER + NEW_GAME[1:] + FENERBAHCE)
        elif what == "name":
            ok = play(program, game, user, out, "name", LATER + name_steps()[1:])
        else:
            shutil.copyfile(os.path.join(folder, "prematch.sav"), os.path.join(user, "prematch.sav"))
            # The match check's own start, with Türkçe picked on its settings screen (times before 8200 ms).
            os.remove(os.path.join(user, "game.cfg"))
            load = list(fixtures.LOAD_STEPS)
            k = load.index(smoke_run.SETTINGS_WAIT) + 1
            load[k:k] = ["3000 click 593 160", "5000 click 496 369"]
            ok = play(program, game, user, out, "match", load + match_steps()) and language_of(user) == TURKISH
            ok = ok and commentary_made(out)
    for name in sorted(os.listdir(out)):
        if name.endswith(".bmp") and shutil.which("sips"):      # macOS only; elsewhere the .bmp stays
            subprocess.run(["sips", "-s", "format", "png", os.path.join(out, name), "--out",
                            os.path.join(out, name[:-4] + ".png")], capture_output=True)
            os.remove(os.path.join(out, name))
    print("PASS" if ok else "FAIL", "screens in", out)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
