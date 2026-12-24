"""Item 153 (0.6.2): the runs of the same-save check that hold for the base game only (BASE_GAME_RUNS in smoke_run.py).

season-code-off and kinds-base are defined for the base game (start 2001, changing rules off). With --custom-db and a
data set that starts in its own season, compare_saves must first prove that the normal game is in that season, then
print n/a for those two runs. A check whose runs are all n/a fails, and every other case compares them as before.
The saves here are small containers of version 1 (tools/save/savfile.py) with or without the part bosman_season.dat
(season.c), and with or without the schema mark bosman_schema.dat (editor_parts.h), which only runs of another build
may differ in. expected_season reads a small table of the form of databases-signatures.tsv.

Run: python3 -I tests/smoke/base_game_runs_check.py (ctest same_save_base_game)."""
import contextlib
import hashlib
import io
import os
import struct
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import smoke_run  # noqa: E402

ENTRY_SIZE = 0x10C


def write_save(path, parts):
    """A save of version 1 (parts stored as they are) with the parts [(name, bytes)]."""
    head = struct.pack("<3i", 1, 0, len(parts))
    offset = 12 + ENTRY_SIZE * len(parts)
    rows, body = b"", b""
    for name, data in parts:
        rows += struct.pack("<II", offset + len(body), len(data)) + name.encode("latin-1").ljust(ENTRY_SIZE - 8, b"\0")
        body += data
    with open(path, "wb") as f:
        f.write(head + rows + body)


def season_part(year, rules):
    return struct.pack("<4I", 1, 16, year, rules)


def compare(runs, saves, want):
    """compare_saves on runs [(name, save key)] with the normal run first: (failures, printed text)."""
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        failed = smoke_run.compare_saves([(n, {}) for n, _ in runs], {n: saves[k] for n, k in runs},
                                         {n: None for n, _ in runs}, season_want=want)
    return failed, out.getvalue()


def main():
    failed = 0

    def expect(label, ok, text=""):
        nonlocal failed
        print(f"{'ok  ' if ok else 'FAIL'}  {label}" + ("" if ok else f"\n{text}"))
        failed += not ok

    with tempfile.TemporaryDirectory(prefix="cm0102-base-game-") as work:
        general = ("general.dat", b"x" * 40)
        saves = {}
        for key, parts in {
            "base": [general],
            "base-part": [general, ("bosman_season.dat", season_part(2001, 0))],
            "2025": [general, ("bosman_season.dat", season_part(2025, 0))],
            "2025-other": [("general.dat", b"y" * 40), ("bosman_season.dat", season_part(2025, 0))],
            "base-other": [("general.dat", b"y" * 40)],
            "rules-on": [general, ("bosman_season.dat", season_part(2001, 1))],
            # 0.8.4: the schema mark of a build (BUILD_MARK_PARTS), and a save of 0.8.3 without it.
            "mark-a": [general, ("bosman_schema.dat", b"A" * 44)],
            "mark-b": [general, ("bosman_schema.dat", b"B" * 44)],
            "mark-b-other": [("general.dat", b"y" * 40), ("bosman_schema.dat", b"B" * 44)],
        }.items():
            saves[key] = os.path.join(work, key + ".sav")
            write_save(saves[key], parts)

        expect("season of a save without the part", smoke_run.season_of_save(saves["base"]) == (2001, 0))
        expect("season of a 2025 save", smoke_run.season_of_save(saves["2025"]) == (2025, 0))
        expect("season of a save with changing rules on", smoke_run.season_of_save(saves["rules-on"]) == (2001, 1))

        # expected_season: a small table with a season data set, an extra version and the official base.
        table = os.path.join(work, "signatures.tsv")
        sets = {"Season": ("season database", "2025/26"), "Extra": ("extra version", "2002/03"),
                "Base": ("official base", "2001/02"), "Unknown": None}
        lines = ["database\tstyle\tdata_season\trole\tindex_size\tindex_sha256\tclub_size\tclub_sha256\tstaff_size"
                 "\tstaff_sha256"]
        for name, row in sets.items():
            folder = os.path.join(work, name)
            os.makedirs(folder)
            club, staff = (name + " club").encode(), (name + " staff data").encode()
            with open(os.path.join(folder, "club.dat"), "wb") as f:
                f.write(club)
            with open(os.path.join(folder, "Staff.dat"), "wb") as f:         # the game finds a name in any case
                f.write(staff)
            if row:
                lines.append(f"{name}\tn/a\t{row[1]}\t{row[0]}\t0\t-\t{len(club)}\t{hashlib.sha256(club).hexdigest()}"
                             f"\t{len(staff)}\t{hashlib.sha256(staff).hexdigest()}")
        with open(table, "w") as f:
            f.write("\n".join(lines) + "\n")
        for name, want in {"Season": (2025, 0), "Extra": (2002, 0), "Base": (2001, 0), "Unknown": (2001, 0)}.items():
            got = smoke_run.expected_season(os.path.join(work, name), table)
            expect(f"expected season of {name}: {got}", got == want)
        expect("the real table knows December 2025 as 2025/26", any(
            line.startswith("December 2025\t") and "\t2025/26\tseason database\t" in line
            for line in open(smoke_run.SIGNATURES)))

        base_runs = [("normal", "2025"), ("season-code-off", "base-other"), ("kinds-base", "2025-other")]
        smoke_run.CUSTOM_DB = os.path.join(work, "Season")
        n, text = compare(base_runs + [("again", "2025")], saves, (2025, 0))
        expect("custom 2025/26: the base-game runs are n/a, again is compared", n == 0 and
               text.count("n/a   ") == 2 and "ok    again" in text, text)
        n, text = compare(base_runs, saves, (2025, 0))
        expect("custom 2025/26: only base-game runs left fails (no run is compared)", n == 1 and
               "no run is compared" in text, text)
        n, text = compare([("normal", "base"), ("again", "base"), ("season-code-off", "base")], saves, (2025, 0))
        expect("custom 2025/26 data set, normal game in 2001: fails", n == 1 and "the data set gives 2025/26" in text,
               text)
        n, text = compare([("normal", "base"), ("season-code-off", "base-other"), ("kinds-base", "base-part")], saves,
                          (2001, 0))
        expect("custom base game: the base-game runs are compared and fail when they differ",
               n == 2 and "n/a" not in text and "FAIL  season-code-off" in text and "FAIL  kinds-base" in text, text)
        n, text = compare([("normal", "rules-on"), ("season-code-off", "rules-on")], saves, (2001, 1))
        expect("custom game with changing rules on: the base-game runs are n/a", "n/a   season-code-off" in text, text)

        # Setup Game label (--custom-db): the game with the season code on names a data set that it knows ("3.9.68
        # data"), the game with RECOMP_SEASON_CODE=off names the folder. A text that differs moves the text engine's
        # memory (database.c, Q152), so the saves differ. season-code-off is then n/a, when the Setup Game pictures
        # of the two runs differ and every difference lies in the label box. Equal pictures, no custom data set or another run keep the comparison.
        def bmp(mark=None):
            """A 80x60 24-bit BMP (scale 0.1 of the 800x600 screen); mark (x, y) in game pixels sets one pixel."""
            w, h = 80, 60
            rows = [bytearray(w * 3) for _ in range(h)]
            if mark:
                rows[mark[1] // 10][mark[0] // 10 * 3] = 255
            body = b"".join(bytes(r) for r in reversed(rows))          # bottom up, 240 bytes a row: no padding
            head = b"BM" + struct.pack("<IHHI", 54 + len(body), 0, 0, 54)
            head += struct.pack("<IiiHHIIiiII", 40, w, h, 1, 24, 0, len(body), 0, 0, 0, 0)
            return head + body

        label, season_text, plain = bmp((200, 125)), bmp((200, 90)), bmp()

        def run_saves(pictures):
            out = {}
            for run, (key, picture) in {"normal": ("base", plain), "again": ("base", plain), "history-q48-off": ("base", plain),
                                        "season-code-off": ("base-other", pictures)}.items():
                os.makedirs(os.path.join(work, "legs", run, "user"), exist_ok=True)
                os.makedirs(os.path.join(work, "legs", run, "shots"), exist_ok=True)
                out[run] = os.path.join(work, "legs", run, "user", "samesave.sav")
                with open(out[run], "wb") as f:
                    f.write(open(saves[key], "rb").read())
                with open(os.path.join(work, "legs", run, "shots", "2-setup.bmp"), "wb") as f:
                    f.write(picture)
            return out

        def pair(legs):
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                n = smoke_run.compare_saves([(r, {}) for r in legs], legs,
                                            {"normal": None, "again": None, "history-q48-off": "", "season-code-off": "history-q48-off"},
                                            season_want=(2001, 0) if smoke_run.CUSTOM_DB else None)
            return n, out.getvalue()
        smoke_run.CUSTOM_DB = os.path.join(work, "Unknown")
        n, text = pair(run_saves(label))
        expect("custom data set: another Setup Game label makes season-code-off n/a", n == 0 and
               "n/a   season-code-off" in text and "Setup Game" in text and "ok    again" in text, text)
        n, text = pair(run_saves(season_text))
        expect("custom data set: a picture that differs outside the label is no excuse", n == 1 and
               "FAIL  season-code-off" in text, text)
        n, text = pair(run_saves(bmp((500, 125))))
        expect("custom data set: a picture that differs right of the label is no excuse", n == 1 and
               "FAIL  season-code-off" in text, text)
        n, text = pair(run_saves(b"not a picture"))
        expect("custom data set: a picture that is no BMP is no excuse", n == 1 and
               "FAIL  season-code-off" in text, text)
        n, text = pair(run_saves(plain))
        expect("custom data set: equal Setup Game pictures and different saves still fail", n == 1 and
               "FAIL  season-code-off" in text, text)
        smoke_run.CUSTOM_DB = None
        n, text = pair(run_saves(label))
        expect("no custom data set: another picture does not excuse a different save", n == 1 and
               "FAIL  season-code-off" in text, text)
        smoke_run.CUSTOM_DB = os.path.join(work, "Unknown")
        legs = run_saves(label)
        shutil_copy = open(saves["base"], "rb").read()
        with open(legs["season-code-off"], "wb") as f:      # equal saves: ok, whatever the picture
            f.write(shutil_copy)
        n, text = pair(legs)
        expect("custom data set: equal saves are ok whatever the picture", n == 0 and
               "ok    season-code-off" in text, text)

        smoke_run.CUSTOM_DB = None
        # The schema mark: runs of two builds may differ in it (and one may lack it), runs of one build may not, and a
        # run of another build that differs in a part of the game still fails.
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            n = smoke_run.compare_saves([("normal", {}), ("same-build", {}), ("ref-build", {}), ("ref-083", {}),
                                         ("ref-other", {})],
                                        {"normal": saves["mark-a"], "same-build": saves["mark-b"],
                                         "ref-build": saves["mark-b"], "ref-083": saves["base"],
                                         "ref-other": saves["mark-b-other"]},
                                        {k: None for k in ("normal", "same-build", "ref-build", "ref-083", "ref-other")},
                                        builds={"normal": "new", "same-build": "new", "ref-build": "old",
                                                "ref-083": "old", "ref-other": "old"})
        text = out.getvalue()
        expect("the schema mark: only another build may differ in it", n == 2 and "FAIL  same-build" in text and
               "ok    ref-build" in text and "ok    ref-083" in text and "FAIL  ref-other" in text, text)
        n, text = compare([("normal", "2025"), ("season-code-off", "base-other"), ("kinds-base", "2025-other")],
                          saves, None)
        expect("no custom data set: the base-game runs are compared as before", n == 2 and "n/a" not in text, text)

    print("PASS" if not failed else "FAIL")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
