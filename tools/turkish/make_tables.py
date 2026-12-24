#!/usr/bin/env python3
"""Our Turkish text as C tables for the game (src/recomp_rt/win/turkish_data.h).

Usage: make_tables.py <data/turkish folder> <out .c>

text.tsv: "key<TAB>Turkish", the key from export_batch.py (a hash of the English text of language.ldb), and
"[1]", "[2]" where the fields go, in any order. events.tsv: "event<TAB>block<TAB>G or R<TAB>Turkish". Both in UTF-8, "\\n" as two
characters. places.tsv, nations.tsv and words.tsv hold the Turkish names (the people are in make_people.py); their header lines say what each
column is. The tables hold game bytes: code page 1252 with the six Turkish slots.
"""
import datetime
import os
import re
import sys

SLOTS = {"Ğ": 0x81, "ğ": 0x8D, "İ": 0x8F, "ı": 0x90, "Ş": 0x9D, "ş": 0xA4}


def game_bytes(text):
    """The bytes of a text; a letter that the game cannot hold stops the build."""
    return b"".join(bytes([SLOTS[c]]) if c in SLOTS else c.encode("cp1252") for c in text)


def c_string(data):
    return '"%s"' % "".join(chr(b) if 32 <= b < 127 and b not in b'"\\?' else "\\%03o" % b for b in data)


def unescape(text):
    return re.sub(r"\\(.)", lambda m: "\n" if m.group(1) == "n" else m.group(1), text)


def rows(path, fields):
    with open(path, encoding="utf-8") as f:
        for number, line in enumerate(f, 1):
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            parts = line.split("\t")
            if len(parts) != fields:
                sys.exit("%s:%d: %d fields, not %d" % (path, number, len(parts), fields))
            yield parts


def born(date):
    """(day of the year from 0, year), as a staff record holds a birth date."""
    d = datetime.date.fromisoformat(date)
    return (d - datetime.date(d.year, 1, 1)).days, d.year


def names(folder, f):
    places = {}
    for _, stored, shown, _ in rows(os.path.join(folder, "places.tsv"), 4):
        old, new = game_bytes(stored), game_bytes(shown)
        if len(old) != len(new):
            sys.exit("%s: %s and %s differ in length" % (folder, stored, shown))
        places[old] = new
        # The same name in capitals, as the game makes them (i to I); the Turkish capital of i is the dotted one.
        capitals = game_bytes(stored.upper()), game_bytes(shown.replace("i", "\u0130").replace("\u0131", "I").upper())
        places.setdefault(*capitals)
    f.write("const struct TurkishPlace turkish_places[] = {\n")
    f.writelines("    {%s, %s},\n" % (c_string(k), c_string(places[k]))
                 for k in sorted(places, key=lambda k: (-len(k), k)))
    f.write("};\nconst size_t turkish_place_count = %d;\n\n" % len(places))
    # Nations, continents and competitions: the length may change. Each also in capitals.
    nations, nation_words, sound_rows, competitions = {}, set(), {}, {}
    for kind, stored, shown, _ in rows(os.path.join(folder, "nations.tsv"), 4):
        old, new = game_bytes(stored), game_bytes(shown)
        if kind == "sound":     # only how a suffix sounds after the name; "^" ends a shown word in the possessive (0.8.16)
            sound_rows[old] = new
            continue
        nations[old] = new
        if kind == "competition":       # the only rows of a text that holds names of people (turkish_competitions, 0.8.16)
            competitions[old] = new
            competitions.setdefault(game_bytes(stored.upper()), game_bytes(shown.replace("i", "\u0130").replace("\u0131", "I").upper()))
        if kind in ("nation", "continent"):
            nation_words.add(old)
        nations.setdefault(game_bytes(stored.upper()), game_bytes(shown.replace("i", "\u0130").replace("\u0131", "I").upper()))
    f.write("const struct TurkishPlace turkish_nations[] = {\n")
    f.writelines("    {%s, %s},\n" % (c_string(k), c_string(nations[k]))
                 for k in sorted(nations, key=lambda k: (-len(k), k)))
    f.write("};\nconst size_t turkish_nation_count = %d;\n\n" % len(nations))
    f.write("const struct TurkishPlace turkish_competitions[] = {\n")
    f.writelines("    {%s, %s},\n" % (c_string(k), c_string(competitions[k]))
                 for k in sorted(competitions, key=lambda k: (-len(k), k)))
    f.write("};\nconst size_t turkish_competition_count = %d;\n\n" % len(competitions))
    sounds = {}
    for old, new in nations.items():
        if b" " not in old and b"." not in old and old != old.upper() and old in nation_words:
            sounds[old] = new           # a one word name: the suffix follows the Turkish sound
    for old, new in places.items():
        if old == old.upper():
            continue
        for a, b in zip(old.split(b" "), new.split(b" ")):
            if a != b:
                sounds[a] = b
    sounds.update(sound_rows)
    f.write("const struct TurkishPlace turkish_sound_words[] = {\n")
    f.writelines("    {%s, %s},\n" % (c_string(k), c_string(sounds[k])) for k in sorted(sounds))
    f.write("};\nconst size_t turkish_sound_word_count = %d;\n\n" % len(sounds))
    words = [game_bytes(w) for w, _ in rows(os.path.join(folder, "words.tsv"), 2)]
    f.write("const char *const turkish_upper_words[] = {\n")
    f.writelines("    %s,\n" % c_string(w) for w in words)
    f.write("};\nconst size_t turkish_upper_word_count = %d;\n\n" % len(words))


def c_unescape(text):
    """A text of texts.tsv: the C escapes of the source (\\n, \\xNN, \\\\) as characters."""
    def one(m):
        e = m.group(1)
        if e[0] == "x":
            return chr(int(e[1:], 16))
        return {"n": "\n", "t": "\t"}.get(e, e)
    return re.sub(r"\\(x[0-9a-fA-F]{2}|.)", one, text)


def screen_texts(folder, f):
    """texts.tsv: the exact texts sorted for bsearch, then the formats, the most literal text first."""
    exact, formats = {}, {}
    mark = re.compile(rb"%[-+ 0#]*[0-9]*(?:\.[0-9]+)?[a-z%]")
    for english, turkish, ambiguous, _ in rows(os.path.join(folder, "texts.tsv"), 4):
        key, value = game_bytes(c_unescape(english)), game_bytes(c_unescape(turkish))
        (formats if mark.search(key) else exact)[key] = (value, ambiguous)
    for name, table, order in (("exact", exact, lambda k: k),
                               ("formats", formats, lambda k: (-len(mark.sub(b"", k)), k))):
        f.write("static const struct TurkishScreen turkish_screen_%s[] = {\n" % name)
        f.writelines("    {%s, %s, %s},\n" % (c_string(k), c_string(table[k][0]), table[k][1])
                     for k in sorted(table, key=order))
        f.write("};\n")
    eras = []
    path = os.path.join(folder, "comp_eras.tsv")
    if os.path.exists(path):
        for english, first, last, turkish, file in rows(path, 5):
            eras.append((game_bytes(c_unescape(english)), int(first), int(last), game_bytes(c_unescape(turkish)), file))
    eras.sort(key=lambda e: (e[0], e[1], e[4]))
    f.write("static const struct TurkishEra turkish_screen_eras[] = {\n")
    f.writelines("    {%s, %d, %d, %s, %s},\n" % (c_string(e), a, b, c_string(t), c_string(x.encode()) if x else "0")
                 for e, a, b, t, x in eras)
    f.write("    {0, 0, 0, 0, 0}};\n")
    f.write("const struct TurkishScreenTable turkish_screen_table = {\n"
            "    turkish_screen_exact, %d, turkish_screen_formats, %d, turkish_screen_eras, %d};\n\n"
            % (len(exact), len(formats), len(eras)))


def main(folder, out):
    texts = {}
    for key, text in rows(os.path.join(folder, "text.tsv"), 2):
        if int(key, 16) in texts:
            sys.exit("%s: key %s twice" % (folder, key))
        texts[int(key, 16)] = game_bytes(unescape(text))
    events = {}
    for event, block, kind, text in rows(os.path.join(folder, "events.tsv"), 4):
        events[int(event), int(block), kind] = game_bytes(unescape(text))
    with open(out, "w", encoding="ascii") as f:
        f.write('/* Made by tools/turkish/make_tables.py from data/turkish. */\n#include "turkish_data.h"\n\n')
        names(folder, f)
        screen_texts(folder, f)
        f.write("const struct TurkishText turkish_texts[] = {\n")
        f.writelines("    {0x%016xu, %s},\n" % (k, c_string(texts[k])) for k in sorted(texts))
        f.write("};\nconst size_t turkish_text_count = %d;\n\n" % len(texts))
        f.write("const struct TurkishEvent turkish_events[] = {\n")
        f.writelines("    {%d, %d, '%s', %s},\n" % (e, b, k, c_string(events[e, b, k])) for e, b, k in sorted(events))
        f.write("};\nconst size_t turkish_event_count = %d;\n" % len(events))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
