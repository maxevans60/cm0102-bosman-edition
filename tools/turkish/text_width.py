#!/usr/bin/env python3
"""The width in pixels of a Turkish (or English) text in a game font, from a width dump of the game.

Usage:
    text_width.py <widths.tsv> --check
    text_width.py <widths.tsv> <font> <text>...

The dump comes from the program (RECOMP_TURKISH_WIDTHS=<file>, turkish.c): a line "#char<TAB>byte<TAB>font<TAB>width in 1/100 pixel"
for each character of code page 1252 (32 to 255; the six Turkish letters are at the slots Ğ 0x81, ğ 0x8d, İ 0x8f,
ı 0x90, Ş 0x9d, ş 0xa4) in fonts 0 to 7, and a row for each text of texts.tsv. The width of a text is the sum of its
characters. --check compares that sum with the game's own width of every row of the dump (the sum is within 1 px for 97 percent). Import: `width(font, text)`.
"""
import sys

SLOTS = {"Ğ": 0x81, "ğ": 0x8D, "İ": 0x8F, "ı": 0x90, "Ş": 0x9D, "ş": 0xA4}


def game_bytes(text):
    return b"".join(bytes([SLOTS[c]]) if c in SLOTS else c.encode("cp1252") for c in text)


def load(path):
    chars, rows = {}, []
    with open(path, "rb") as f:
        for line in f:
            p = line.rstrip(b"\n").split(b"\t")
            if p[0] == b"#char" and len(p) == 4:
                chars[int(p[2]), int(p[1])] = int(p[3]) / 100.0
            elif len(p) == 5:
                rows.append((p[0], p[1], int(p[2]), int(p[3]), int(p[4])))
    return chars, rows


def width(chars, font, text):
    raw = text if isinstance(text, bytes) else game_bytes(text)
    return int(round(sum(chars[font, b] for b in raw)))


def main(argv):
    chars, rows = load(argv[1])
    if argv[2] == "--check":
        # A glyph has a fraction of a pixel in its advance and the game rounds the whole text, so the sum is within 1 pixel
        # for about 97 percent of the texts of fonts 1 to 5 and within 2 pixels for 99 percent. Fonts 6 and 7 are looser.
        off = {}
        for r in rows:
            if r[0] != r[0].strip() or b"\n" in r[0] or r[1] != r[1].strip():
                continue
            for raw, m in ((r[0], r[3]), (r[1], r[4])):
                off.setdefault(r[2], []).append(abs(m - width(chars, r[2], raw)))
        for font in sorted(off):
            d = off[font]
            print("font %d: %d texts, within 1 px %.1f%%, within 2 px %.1f%%" % (
                font, len(d), 100.0 * sum(1 for x in d if x <= 1) / len(d), 100.0 * sum(1 for x in d if x <= 2) / len(d)))
        return 0
    font = int(argv[2])
    for text in argv[3:]:
        print("%4d px  font %d  %s" % (width(chars, font, text), font, text))
    return 0


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    sys.exit(main(sys.argv))
