#!/usr/bin/env python3
"""Adds the Turkish of translation batches to data/turkish, with the repo's keys.

Usage: export_batch.py <corpus.jsonl> <language.ldb> <data/turkish folder> <stage.tsv>...

The key is a hash of the English of language.ldb, with its comment marks: that is what the game looks up.
The corpus (id, without those marks) and the stage files ("id<TAB>Turkish") are outside the repo: the repo gets only our
Turkish, keyed by a hash of the English (language.ldb) or by the place in the commentary file. A later stage
file wins. Where two records of language.ldb have the same English, the game cannot tell them apart: the first
keeps its text, and the others are printed.
"""
import json
import os
import re
import sys

LDB_HEADER, LDB_RECORD = 52, 20870


def lookup_key(english):
    """As tr_lookup_key (turkish_text.c): without braces and spaces."""
    s = english.replace("{", "").replace("}", "").replace(" ", "")
    return re.sub(r'\\([n"])', lambda m: "\n" if m.group(1) == "n" else '"', s)


def ldb_english(path):
    """The English text of each record of language.ldb, as bytes: record n is "ldb:n" of the corpus."""
    with open(path, "rb") as f:
        data = f.read()
    return [data[at:at + 2048].split(b"\0")[0] for at in range(LDB_HEADER, len(data), LDB_RECORD)]


def fnv1a(data):
    h = 0xCBF29CE484222325
    for b in data:
        h = (h ^ b) * 0x100000001B3 & 0xFFFFFFFFFFFFFFFF
    return h


def read(path, fields):
    if not os.path.exists(path):
        return {}
    with open(path, encoding="utf-8") as f:
        parts = [line.rstrip("\n").split("\t") for line in f if line.strip() and not line.startswith("#")]
    return {tuple(p[:fields]): p[fields] for p in parts}


def main(corpus_path, ldb_path, folder, stages):
    with open(corpus_path, encoding="utf-8") as f:
        ids = {r["id"] for r in map(json.loads, f)}
    records = ldb_english(ldb_path)
    text_path, events_path = os.path.join(folder, "text.tsv"), os.path.join(folder, "events.tsv")
    texts, events = read(text_path, 1), read(events_path, 3)
    new_texts = {}
    for stage in stages:
        for (line_id,), turkish in read(stage, 1).items():
            if line_id.startswith("ev:"):
                events[tuple(line_id.split(":")[1:])] = turkish
                continue
            if line_id not in ids or not line_id.startswith("ldb:"):
                sys.exit("%s: no record %s" % (stage, line_id))
            english = records[int(line_id[4:])].decode("latin-1")
            key = ("%016x" % fnv1a(lookup_key(english).encode("latin-1")),)
            if new_texts.get(key, turkish) != turkish:
                print("same English, another text: %s %r (kept %r)" % (line_id, turkish, new_texts[key]))
                continue
            new_texts[key] = turkish
    texts.update(new_texts)
    with open(text_path, "w", encoding="utf-8") as f:
        f.writelines("%s\t%s\n" % (k[0], texts[k]) for k in sorted(texts))
    with open(events_path, "w", encoding="utf-8") as f:
        order = sorted(events, key=lambda k: (int(k[0]), int(k[1]), k[2]))
        f.writelines("%s\t%s\n" % ("\t".join(k), events[k]) for k in order)
    print("%d texts, %d commentary lines" % (len(texts), len(events)))


if __name__ == "__main__":
    if len(sys.argv) < 5:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:])
