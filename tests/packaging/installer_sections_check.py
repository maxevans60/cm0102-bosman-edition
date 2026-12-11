"""Issue 266: the Windows setup packs the season zips in a section of their own, and the installer check
(tools/windows/check_installer.py) still finds every packed file.

Usage: python3 -I tests/packaging/installer_sections_check.py <makensis>

Makes a small game folder, runs makensis -V4 on packaging/windows/installer.nsi and reads the log:
  1. the log of the setup adds every file of the game folder under game, each with its size
  2. the zips of Seasons are packed in the section "Season databases" only, and every other file before it
  3. the section "Program and game files" cannot be unticked, and "Season databases" is ticked by default
Exit code 0 when all checks pass, else 1."""
import os
import re
import subprocess
import sys
import tempfile

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(REPO, "tools", "windows"))
import check_installer  # noqa: E402

failures = []


def check(cond, text):
    print(("ok    " if cond else "FAIL  ") + text)
    if not cond:
        failures.append(text)


def main():
    makensis = sys.argv[1]
    with tempfile.TemporaryDirectory() as tmp:
        game = os.path.join(tmp, "game")
        files = {"cm0102.exe": b"exe", "Data/x.dat": b"data", "Seasons/rules.tsv": b"rules",
                 "Seasons/names.tsv": b"names", "Seasons/Summer 2002.zip": b"zip-2002",
                 "Seasons/Summer 2003.zip": b"zip-2003-x"}
        for rel, data in files.items():
            os.makedirs(os.path.dirname(os.path.join(game, rel)), exist_ok=True)
            with open(os.path.join(game, rel), "wb") as f:
                f.write(data)
        exe = os.path.join(tmp, "program.exe")
        with open(exe, "wb") as f:
            f.write(b"program")
        log = os.path.join(tmp, "log.txt")
        env = dict(os.environ, LC_ALL="en_US.UTF-8")
        r = subprocess.run([makensis, "-V4", "-O" + log, "-INPUTCHARSET", "UTF8", "-DVERSION=0.0.1", "-DEXE=" + exe,
                            "-DGAME_DIR=" + game, "-DOUT_FILE=" + os.path.join(tmp, "cm-setup.exe"),
                            "-DLICENCES=" + os.path.join(REPO, "packaging", "licences"),
                            os.path.join(REPO, "packaging", "windows", "installer.nsi")], env=env)
        check(r.returncode == 0, "makensis makes the setup")
        if r.returncode:
            return 1
        packed = check_installer.nsis_game_files(log, game)
        want = {k: len(v) for k, v in files.items()}
        check(packed == want, "the log adds every file of game with its size: %s" % sorted(packed))

        section, where = None, {}
        for line in open(log, encoding="utf-8", errors="replace"):
            m = re.match(r'^Section: "([^"]*)"', line.strip())
            if m:
                section = m.group(1)
            m = re.match(r'^File: "([^"]+)"', line.strip())
            if m and section is not None:
                where[m.group(1)] = section
        zips = [os.path.basename(k) for k in files if k.endswith(".zip")]
        others = [os.path.basename(k) for k in files if not k.endswith(".zip")]
        check(all(where.get(z) == "Season databases" for z in zips), "the zips are in Season databases")
        check(all(where.get(o) == "Program and game files" for o in others),
              "the other files are in Program and game files")

    text = open(os.path.join(REPO, "packaging", "windows", "installer.nsi"), encoding="utf-8").read()
    check(re.search(r'Section "Program and game files" SEC_GAME\s*\n\s*SectionIn RO', text) is not None,
          "Program and game files cannot be unticked")
    check(re.search(r'^!else\s*\nSection "Season databases" SEC_SEASONS$', text, re.M) is not None,
          "Season databases is ticked by default (no /o outside the test switch)")
    print("%d check(s) failed" % len(failures) if failures else "all checks passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
