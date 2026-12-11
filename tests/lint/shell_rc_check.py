#!/usr/bin/env python3
"""Fails on a shell line that reads $? after a $(...) on the same line (fault F518).

A command substitution such as $(date +%T) runs before $? is read, so $? then holds the exit code of the
substitution, nearly always 0. Write `cmd; rc=$?; echo "$(date +%T) step rc=$rc"` instead.
Usage: shell_rc_check.py [--self-test] [files...]   (default: every *.sh and *.zsh file that git tracks)
"""
import re
import subprocess
import sys

BAD = re.compile(r"\$\(.*\$\?")


def bad_lines(text):
    out = []
    for n, line in enumerate(text.splitlines(), 1):
        code = line.split(" #", 1)[0]
        if not code.lstrip().startswith("#") and BAD.search(code):
            out.append((n, line.strip()))
    return out


def self_test():
    assert bad_lines('cmd; echo "$(date +%T) step rc=$?"')
    assert not bad_lines('cmd; rc=$?; echo "$(date +%T) step rc=$rc"')
    assert not bad_lines('echo "rc=$? $(date)"')
    assert not bad_lines('# echo "$(date) rc=$?"')
    print("shell_rc_check: self-test passes")


def main(argv):
    if argv[:1] == ["--self-test"]:
        self_test()
        return 0
    files = argv or subprocess.run(["git", "ls-files", "*.sh", "*.zsh"], capture_output=True, text=True,
                                   check=True).stdout.split()
    found = 0
    for f in files:
        with open(f, encoding="utf-8", errors="replace") as fh:
            for n, line in bad_lines(fh.read()):
                print("%s:%d: $? read after a $(...): %s" % (f, n, line))
                found += 1
    if found:
        print("shell_rc_check: %d line(s). Save the code first: cmd; rc=$?; echo \"... rc=$rc\"" % found)
        return 1
    print("shell_rc_check: %d files pass" % len(files))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
