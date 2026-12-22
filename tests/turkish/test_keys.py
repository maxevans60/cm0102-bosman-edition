"""Every key of data/turkish/text.tsv is the hash of an English text of language.ldb, so the game can find it.

Usage: test_keys.py <language.ldb>
"""
import os
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
sys.path.insert(0, os.path.join(ROOT, "tools", "turkish"))
from export_batch import fnv1a, ldb_english, lookup_key, read  # noqa: E402

keys = {"%016x" % fnv1a(lookup_key(e.decode("latin-1")).encode("latin-1")) for e in ldb_english(sys.argv[1])}
lost = [k for (k,) in read(os.path.join(ROOT, "data", "turkish", "text.tsv"), 1) if k not in keys]
if lost:
    sys.exit("%d keys match no English text: %s" % (len(lost), " ".join(lost[:5])))
