#!/usr/bin/env python3
"""The Turkish proof in the running game (slice 1): screenshots of suffixes and Turkish letters.

Usage:
    python3 tests/turkish/turkish_run.py <cm0102_recomp> <game folder> <out folder> match|name|translated
        [--dir <fixtures folder>]

"match" loads prematch.sav (tests/fixtures/fixtures.py), answers the Henry bid and plays the friendly at
Basel with a copy of the game folder whose events_eng.cfg holds Turkish test lines, and with
RECOMP_TURKISH naming the Turkish formats below. "translated"
takes the original's path for another language (below). "name" starts a new game, types a manager name with all six
Turkish letters and dumps the screens that show it. The lines are test text for the proof, not the
translation. Screens go to <out folder> as .png, the program's log to <out folder>/stderr.txt; each form
that the grammar step made is a line "recomp: turkish form ..." there, and each drawn text with a "{" a line
"recomp: turkish brace ..."; a brace makes the run fail.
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

# Game bytes of the six slots (src/recomp_rt/win/turkish_text.h).
SLOTS = {"Ğ": b"\x81", "ğ": b"\x8d", "İ": b"\x8f", "ı": b"\x90", "Ş": b"\x9d", "ş": b"\xa4"}


def game_bytes(text):
    return b"".join(SLOTS.get(c) or c.encode("cp1252") for c in text)


# Commentary lines: (the tags that the English line holds, the Turkish test lines in its place). The first
# rule whose tags the line holds wins; its lines are used in turn.
COMMENTARY = [
    (("<p1>", "<p2>"), ["<p1>{abl} <p2>{dat} güzel bir pas",
                        "Top <p1>{abl} <p2>{dat} doğru gidiyor",
                        "<p1>, <p2>{ins} verkaç yapıyor"]),
    (("<p1>",), ["Şimdi sıra <p1>{loc}, ışıl ışıl bir çalım",
                 "Top <p1>{gen} ayağında",
                 "Hakem <p1>{acc} uyarıyor",
                 "<p1c>{gen} şutu!",
                 "Savunma <p1>{dat} yaklaşıyor, İğne deliği kadar boşluk yok"]),
    (("<t>",), ["<t>{gen} atağı", "Tribün <t>{dat} destek veriyor"]),
]

# Game text in an English game: the English format of the game and the Turkish test text, fields in the same
# order. No format here has two marked names with one space between: the text pass of the English path reads
# one byte too far back there and the first suffix loses a letter. "translated" shows that case.
FORMATS = [
    ("{}<%s - Club Name(e.g.Newcastle)>{s} <%s - Player name(e.g.Alan Shearer)> is currently valued at "
     "<%s - money amount(e.g.£10 Million)>.", "%s{gen} oyuncusu %s{dat} biçilen değer: %s."),
    ("Reject transfer bid for <%s - Player Name(e.g.Kevin James)> ?", "%s{dat} gelen teklif reddedilsin mi?"),
    ("{}<%s - club name>{} Squad", "%s{gen} kadrosu"),
    ("<%s - Manager Name(e.g.Walter Smith)> News", "%s{gen} haberleri"),
]


# "translated": a French game whose French text of three records of language.ldb is Turkish test text. This is
# the original's own path for a language (0x66f4e0 with the lookup 0x66fbb0): the layout holds 0x08 where each
# field goes, and the case marker follows it. Record number: the layout. The field of record 6854 has no grammar
# marker in its English format, so the format hook puts its suffix on (turkish.c).
TRANSLATED = {
    6035: "\x08{gen} \x08{dat} teklifi",                     # Negotiate <club> bid for <player>
    6038: "\x08{dat} gelen teklifi görüş",                   # Negotiate transfer bid for <player> ?
    6854: "\x08{dat} gelen teklif reddedilsin mi?",           # Reject transfer bid for <player> ?
    2993: "\x08{gen} kadrosu",                                # <club> Squad
}
LDB_HEADER, LDB_RECORD, LDB_FRENCH = 52, 20870, 2078
FRENCH = 2                                                    # the language int of game.cfg


def translated_ldb(source, target):
    shutil.copyfile(source, target)
    with open(target, "r+b") as f:
        for record, text in TRANSLATED.items():
            f.seek(LDB_HEADER + record * LDB_RECORD + LDB_FRENCH)
            f.write(game_bytes(text) + b"\0")


def commentary(path_in, path_out):
    """events_eng.cfg with the Turkish test lines in place of the G and R lines that have the tags."""
    counts = [0] * len(COMMENTARY)
    out = []
    for line in open(path_in, "rb").read().split(b"\r\n"):
        if line[:2] in (b"G ", b"R "):
            for i, (tags, lines) in enumerate(COMMENTARY):
                if all(t.encode() in line or t[:-1].encode() + b"c>" in line for t in tags):
                    line = line[:2] + game_bytes(lines[counts[i] % len(lines)])
                    counts[i] += 1
                    break
        out.append(line)
    open(path_out, "wb").write(b"\r\n".join(out))
    return counts


def game_copy(game, work, translated=False):
    """The game folder as links, with its own events_eng.cfg, or its own language.ldb for "translated"."""
    copy = os.path.join(work, "game")
    os.makedirs(os.path.join(copy, "Data"))
    for name in os.listdir(game):
        if name.lower() != "data":
            os.symlink(os.path.join(game, name), os.path.join(copy, name))
    data = next(n for n in os.listdir(game) if n.lower() == "data")
    for name in os.listdir(os.path.join(game, data)):
        source = os.path.join(game, data, name)
        if translated and name.lower() == "language.ldb":
            translated_ldb(source, os.path.join(copy, "Data", name))
        elif not translated and name.lower() == "events_eng.cfg":
            print("commentary lines replaced:", commentary(source, os.path.join(copy, "Data", name)))
        else:
            os.symlink(source, os.path.join(copy, "Data", name))
    return copy


def match_steps():
    """The match check's steps with screen dumps: the bid screens, then the commentary of both halves."""
    # The match of these settings has no event of MATCH_STEPS, with the switch off too.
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


def translated_steps():
    """The bid and reject screens of prematch.sav."""
    steps = list(smoke_run.MATCH_STEPS)
    steps = steps[:steps.index("wait screen:0x8efda0") + 1]
    steps.insert(steps.index("wait screen:0x8e9760") + 1, "800 dump {d}/bid.bmp")
    return steps + ["800 dump {d}/bid-confirm.bmp", "1500 quit"]


def name_steps():
    """A new game whose manager has every slot letter in the name."""
    steps = list(smoke_run.STEPS)
    steps = steps[:steps.index("wait first-news") + 1]
    first, second = game_bytes("ĞŞık"), game_bytes("İğneşoğlu Şen")
    k = steps.index("1000 type Test")
    steps[k] = "1000 type " + first.decode("utf-8", "surrogateescape")
    k = steps.index("4000 type Smoke")
    steps[k:k + 1] = ["4000 type " + second.decode("utf-8", "surrogateescape"), "6000 dump {d}/name-entry.bmp"]
    return steps + ["2000 dump {d}/name-news.bmp", "2500 click 45 165", "wait popup", "800 dump {d}/name-menu.bmp",
                    "1500 quit"]


def main(argv):
    if len(argv) < 5 or argv[4] not in ("match", "name", "translated"):
        print(__doc__)
        return 2
    program, game, out, what = os.path.abspath(argv[1]), os.path.abspath(argv[2]), os.path.abspath(argv[3]), argv[4]
    folder = argv[argv.index("--dir") + 1] if "--dir" in argv else fixtures.DEFAULT_DIR
    os.makedirs(out, exist_ok=True)
    mode = "classic"
    with tempfile.TemporaryDirectory(prefix="cm0102-turkish-") as work:
        user = os.path.join(work, "user")
        os.makedirs(user)
        fixtures.write_settings(user, mode, [])
        formats = os.path.join(work, "turkish.tsv")
        with open(formats, "w", encoding="utf-8") as f:
            if what != "translated":
                f.writelines(f"{english}\t{turkish}\n" for english, turkish in FORMATS)
        copy = game_copy(game, work, what == "translated")
        if what == "match":
            shutil.copyfile(os.path.join(folder, "prematch.sav"), os.path.join(user, "prematch.sav"))
            steps = smoke_run.scaled_steps(mode, out, fixtures.LOAD_STEPS + match_steps())
        elif what == "translated":
            shutil.copyfile(os.path.join(folder, "prematch.sav"), os.path.join(user, "prematch.sav"))
            assert lng_fit_run.language_cfg(program, copy, user, FRENCH)     # it keeps the folder of the game
            load = [step for step in fixtures.LOAD_STEPS
                    if step not in lng_fit_run.SETTINGS + [smoke_run.SETTINGS_WAIT]]
            steps = smoke_run.scaled_steps(mode, out, load + translated_steps())
        else:
            steps = smoke_run.scaled_steps(mode, out, name_steps())
        env = {"RECOMP_TURKISH": formats}
        r, took = fixtures.run(program, copy, mode, user, steps, env, 900)
        with open(os.path.join(out, "stderr.txt"), "w", encoding="utf-8", errors="replace") as f:
            f.write(r.stderr)
    for name in sorted(os.listdir(out)):
        if name.endswith(".bmp"):
            subprocess.run(["sips", "-s", "format", "png", os.path.join(out, name), "--out",
                            os.path.join(out, name[:-4] + ".png")], capture_output=True)
    forms = re.findall(r"recomp: turkish form (.*)", r.stderr)
    braces = sorted(set(re.findall(r"recomp: turkish brace (.*)", r.stderr)))
    for text in braces:
        print("a brace on the screen:", text)
    print(f"code {r.returncode} after {took:.0f} s, {len(forms)} suffix forms, {len(braces)} texts with a brace,"
          f" screens in {out}")
    return 0 if r.returncode == 0 and forms and not braces else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
