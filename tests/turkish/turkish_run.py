#!/usr/bin/env python3
"""A Turkish game in the running game: screenshots and checks.

Usage:
    python3 tests/turkish/turkish_run.py <cm0102_recomp> <game folder> <out folder> language|name|match|keyboard|letters|names|screens|eras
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
(TURKISH_FONTS=traditional picks the Traditional font first). "keyboard" starts the game on a Turkish and on a US keyboard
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
                         "8000 click 485 155", "9000 dump {d}/options-rules.bmp", "9500 click 395 155",
                         "10500 dump {d}/options-4.bmp", "11000 click 444 524", "wait setup", "1000 quit"]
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


def screens(program, game, user, out, folder):
    log = {"RECOMP_TURKISH_DRAWLOG": "1"}
    ok = True
    for name, steps in (("options", OPTIONS_STEPS), ("season", SEASON_STEPS), ("lobby", LOBBY_STEPS)):
        ok = play(program, game, user, out, name, steps, log) and ok
    shutil.copyfile(os.path.join(folder, "start.sav"), os.path.join(user, "start.sav"))
    ok = play(program, game, user, out, "best-xi", LATER + LOAD[:-1] + ["wait first-news"] + BEST_XI, log) and ok
    ok = play(program, game, user, out, "compare", LATER + LOAD[:-1] + ["wait first-news"] + COMPARE, log) and ok
    return ok


def commentary_made(game, user):
    """1 when the game made events_tur.cfg with our lines in place: every line of data/turkish/events.tsv."""
    made = next((os.path.join(folder, name) for folder, _, names in os.walk(user) for name in names
                 if name.lower() == "events_tur.cfg"), None)
    data = next(n for n in os.listdir(game) if n.lower() == "data")
    english = next(n for n in os.listdir(os.path.join(game, data)) if n.lower() == "events_eng.cfg")
    with open(os.path.join(HERE, "..", "..", "data", "turkish", "events.tsv"), encoding="utf-8") as f:
        ours = sum(1 for line in f if line.strip())
    if not made:
        print("no events_tur.cfg")
        return False
    with open(made, "rb") as a, open(os.path.join(game, data, english), "rb") as b:
        a, b = a.read().split(b"\r\n"), b.read().split(b"\r\n")
    changed = sum(x != y for x, y in zip(a, b))
    print(f"events_tur.cfg: {changed} lines of {ours} in place")
    return len(a) == len(b) and changed == ours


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
    steps = list(smoke_run.MATCH_STEPS_ORIGINAL)

    def after(step, more, extra=0):
        k = steps.index(step) + 1 + extra
        steps[k:k] = more

    after("wait screen:0x454900", ["800 dump {d}/squad.bmp"])
    after("wait label:Continue 600000", ["800 click 704 97", "2000 dump {d}/report.bmp"])
    after("wait screen:0x8efda0", ["800 dump {d}/bid-confirm.bmp"])
    after("wait screen:0x8e9760", ["800 dump {d}/bid.bmp"])
    after("wait label:Kick Off", [f"{t} dump {{d}}/first-{i:02d}.bmp" for i, t in enumerate(range(1800, 12000, 700))],
          extra=1)
    after("wait label:Re-start 600000", [f"{t} dump {{d}}/second-{i:02d}.bmp"
                                         for i, t in enumerate(range(1800, 12000, 900))], extra=1)
    steps[-1] = "3000 quit"                 # the match check waits for its save instead
    return steps


# The manager menu, Player & Staff Search, the club link of a Fenerbahçe player, then General Info.
FENERBAHCE = ["1500 click 45 165", "wait popup", "800 click 180 302", "3500 click 380 346", "6000 dump {d}/squad.bmp",
              "7000 click 721 97", "10000 dump {d}/info.bmp", "11000 quit"]


def main(argv):
    if len(argv) < 5 or argv[4] not in ("language", "name", "match", "keyboard", "letters", "names", "screens", "eras"):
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
        elif what == "screens":
            ok = screens(program, game, user, out, folder)
        elif what == "eras":
            fixtures.write_settings(user, MODE, [("changing_rules", "on")])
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
            ok = ok and commentary_made(game, user)
    for name in sorted(os.listdir(out)):
        if name.endswith(".bmp") and shutil.which("sips"):      # macOS only; elsewhere the .bmp stays
            subprocess.run(["sips", "-s", "format", "png", os.path.join(out, name), "--out",
                            os.path.join(out, name[:-4] + ".png")], capture_output=True)
            os.remove(os.path.join(out, name))
    print("PASS" if ok else "FAIL", "screens in", out)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
