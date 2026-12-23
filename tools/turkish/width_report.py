#!/usr/bin/env python3
"""Rows of texts.tsv whose Turkish text is wider than the English one, from a width dump of the game.

Usage: width_report.py <widths.tsv> [--font n]... [--over px] [--short px]

The dump is made by the program with RECOMP_TURKISH_WIDTHS=<file> (turkish.c, width_dump): english, turkish, font, the
width of the English text and of the Turkish text in pixels, as the game's width function measures them. The report lists
each row where the Turkish text is wider than the English one by more than --over pixels (default 20) in a font, widest
excess first. Only texts whose English width is at most --short pixels count (default 250): a longer text wraps in
its box, so its width means nothing. Fonts that the dump holds: 0 to 7 (0 and 1 the smallest). The box of a text is not known here: a box that
is the width of the English text plus a few pixels cuts the rows of this list; the text cut log of a test run
(RECOMP_TEXT_CUT_LOG=1) names the real cuts. Every font is listed unless --font is given.
"""
import sys

SLOTS = {0x81: "Ğ", 0x8D: "ğ", 0x8F: "İ", 0x90: "ı", 0x9D: "Ş", 0xA4: "ş"}


def text(raw):
    return "".join(SLOTS.get(b) or bytes([b]).decode("cp1252") for b in raw)


def main(argv):
    path = argv[1]
    fonts = [int(argv[i + 1]) for i, a in enumerate(argv) if a == "--font"]
    over = int(argv[argv.index("--over") + 1]) if "--over" in argv else 20
    short = int(argv[argv.index("--short") + 1]) if "--short" in argv else 250
    rows = []
    with open(path, "rb") as f:
        for line in f:
            p = line.rstrip(b"\n").split(b"\t")
            if len(p) != 5:
                continue
            font, en, tr = int(p[2]), int(p[3]), int(p[4])
            if (not fonts or font in fonts) and tr - en > over and en <= short:
                rows.append((tr - en, font, en, tr, text(p[0]), text(p[1])))
    rows.sort(reverse=True)
    print("%d rows wider than English by more than %d px" % (len(rows), over))
    for excess, font, en, tr, english, turkish in rows:
        print("%3d  font %d  %3d -> %3d  %s | %s" % (excess, font, en, tr, english, turkish))


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv)
