#!/usr/bin/env python3
"""Our Turkish text as C tables for the game (src/recomp_rt/win/turkish_data.h).

Usage: make_tables.py <data/turkish folder> <out .c>

text.tsv: "key<TAB>Turkish", the key from export_batch.py (a hash of the English text of language.ldb), and
"[1]", "[2]" where the fields go. events.tsv: "event<TAB>block<TAB>G or R<TAB>Turkish". Both in UTF-8, "\\n" as two
characters. The tables hold game bytes: code page 1252 with the six Turkish slots.
"""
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


def main(folder, out):
    texts = {}
    for key, text in rows(os.path.join(folder, "text.tsv"), 2):
        # The game fills the fields in the English order: a field is 0x08, without its number.
        numbers = [int(n) for n in re.findall(r"\[(\d+)\]", text)]
        if numbers != list(range(1, len(numbers) + 1)):
            sys.exit("%s: the fields of %r are not in order" % (folder, text))
        if int(key, 16) in texts:
            sys.exit("%s: key %s twice" % (folder, key))
        texts[int(key, 16)] = game_bytes(re.sub(r"\[\d+\]", "\x08", unescape(text)))
    events = {}
    for event, block, kind, text in rows(os.path.join(folder, "events.tsv"), 4):
        events[int(event), int(block), kind] = game_bytes(unescape(text))
    with open(out, "w", encoding="ascii") as f:
        f.write('/* Made by tools/turkish/make_tables.py from data/turkish. */\n#include "turkish_data.h"\n\n')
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
