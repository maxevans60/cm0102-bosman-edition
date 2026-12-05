#!/usr/bin/env python3
"""Test plan from a change (speed track H10, 5 December 2026): run only the season legs that a change touches.

Usage:
    python3 tests/seasons/test_plan.py map <map.json> --gen <build/recomp/gen> --leg <name>=<leg folder> ...
        [--fanout <fanout keep folder>] [--rules-table <seasons/rules.tsv>]
    python3 tests/seasons/test_plan.py plan <base>..<head> --map <map.json> [--repo <git folder>] [--games 3]
        [--json <file>]

The coverage build (CMake RECOMP_COVERAGE_BUILD=ON) and how to make the map again after a merge:
tests/seasons/test_plan.md.

The map. Every leg of a coverage run (RECOMP_COVERAGE=@/coverage.txt, src/recomp_rt/win/coverage.c) leaves
coverage.txt next to its report.tsv: the translated functions ("f <address>") and the runtime hooks ("h <address>",
RT_WRAP and RT_REPLACE) that ran. "map" reads the legs (each fan-out leg of a keep folder, as leg<year>, and the
folders named with --leg), the seconds of each leg (fanout.tsv or soak.tsv), the seasons, competitions and nations of
its rules report, and the instruction ranges of every translated function (the address comments of the generated C),
and writes one JSON file.

The plan. "plan" reads the diff base..head of the repo and turns each changed line into items:
    - a runtime C file (src/recomp_rt/win, host): the top-level function or table the line is in, then every function
      and table that uses it (by name, in the runtime files at head), up to the hooks (RT_WRAP, RT_REPLACE: item
      h:<address>) and the patch table entries of tools/recomp that name them (item f:<function that holds the
      patched instruction>). Comment-only changes and prototypes count for nothing.
    - a patch table of tools/recomp (a dict keyed by addresses of the original): f:<function that holds the address>.
      Imports, asserts and update calls that only add a table count for nothing.
    - a row of a rules part (docs/research/rules-0.6.0/<part>.tsv) or club list (<part>-clubs.tsv): the season S and
      the nations of the row: r:S (a leg that plays season S) and t:S (a leg that plays S-1 and its season change).
    - tests, docs, notes, the site: no game leg (ctest only).
    - anything else (rt.c, rt.h macros and types, the recompiler's own code, CMake lines that are not tests, a
      runtime name that no hook or patch entry reaches, an import of the runtime): "run everything".
Then it picks the legs that cover every item, the cheapest by seconds per item first (greedy set cover), prints them
ordered by run time with the commands, and the expected wall time for --games games at once against the full sweep
(every leg of the map). An item that no leg of the map covers is named: the full sweep does not reach it either.

Function coverage says that a function ran, not that the changed branch in it ran: a turbo step of level 4 runs in
a hook that a turbo 3 leg also enters. The map is one seed and one turbo level; the plan is as good as that.

The ctest test_plan (tests/seasons/test_plan_test.py) runs the parsers and the cover without a game.
"""
import ast
import bisect
import csv
import json
import os
import re
import subprocess
import sys

EVERYTHING = "run everything"

# ---------------------------------------------------------------- git

def git(repo, *args, check=True):
    r = subprocess.run(["git", "-C", repo] + list(args), capture_output=True, text=True, errors="replace")
    if check and r.returncode:
        raise SystemExit("git %s: %s" % (" ".join(args), r.stderr.strip()))
    return r.stdout


def file_at(repo, rev, path):
    r = subprocess.run(["git", "-C", repo, "show", f"{rev}:{path}"], capture_output=True)
    return r.stdout.decode("utf-8", "replace") if r.returncode == 0 else None


def files_at(repo, rev, paths):
    """{path: text} of many files at rev, through one git cat-file --batch."""
    if not paths:
        return {}
    p = subprocess.run(["git", "-C", repo, "cat-file", "--batch"], input="".join(f"{rev}:{x}\n" for x in paths).encode(),
                       capture_output=True, check=True)
    out, data, pos = {}, p.stdout, 0
    for path in paths:
        nl = data.index(b"\n", pos)
        head = data[pos:nl].split()
        pos = nl + 1
        if len(head) < 3 or head[1] == b"missing":
            continue
        size = int(head[2])
        out[path] = data[pos:pos + size].decode("utf-8", "replace")
        pos += size + 1
    return out


def changed_files(repo, base, head):
    """[(status, old path, new path)] of base..head (renames as one row)."""
    rows = []
    for line in git(repo, "diff", "--name-status", "-M", base, head).splitlines():
        parts = line.split("\t")
        st = parts[0][0]
        if st == "R" or st == "C":
            rows.append((st, parts[1], parts[2]))
        elif st == "D":
            rows.append((st, parts[1], None))
        elif st == "A":
            rows.append((st, None, parts[1]))
        else:
            rows.append((st, parts[1], parts[1]))
    return rows


def line_changes(old, new, norm=lambda s: s):
    """(changed line numbers of new, changed line numbers of old), 1-based, by a diff of the normalised lines."""
    import difflib
    a = [norm(x) for x in (old or "").split("\n")] if old is not None else []
    b = [norm(x) for x in (new or "").split("\n")] if new is not None else []
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    cn, co = set(), set()
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            continue
        co.update(range(i1 + 1, i2 + 1))
        cn.update(range(j1 + 1, j2 + 1))
    return cn, co


# ---------------------------------------------------------------- C files

IDENT = re.compile(r"[A-Za-z_]\w*")
HOOK = re.compile(r"\b(RT_WRAP|RT_REPLACE)\(\s*([0-9a-fA-F]{8})\s*,")
IMPORT = re.compile(r"\bRT_IMPORT\(\s*(\w+)\s*\)")
NOT_NAMES = {"__attribute__", "__declspec", "__asm", "__asm__", "sizeof", "if", "while", "for", "switch", "return",
             "defined", "_Alignas", "alignas", "__typeof__", "typeof", "enum", "struct", "union", "typedef", "static",
             "const", "volatile", "extern", "inline", "register", "void", "char", "short", "int", "long", "float",
             "double", "signed", "unsigned", "_Bool", "bool", "auto", "restrict", "_Thread_local", "__thread"}


def strip_c(text):
    """The text with comments blanked and string and char literals emptied; the lines stay where they are."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "*":
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif c == "/" and i + 1 < n and text[i + 1] == "/":
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            out.append(c + " " * max(0, min(j, n) - i - 1) + (c if j < n else ""))
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


class Node:
    """A top-level piece of a C file: a function, a macro, a table or other data, a prototype."""
    def __init__(self, path, kind, name, first, last, static, idents, hook=None):
        self.path, self.kind, self.name, self.first, self.last = path, kind, name, first, last
        self.static, self.idents, self.hook = static, idents, hook

    @property
    def key(self):
        return (self.path if self.static else "", self.name)

    def __repr__(self):
        return f"Node({self.kind} {self.name} {self.path}:{self.first}-{self.last})"


def parse_c(path, text):
    """The nodes of a C file or header (strip_c first)."""
    s = strip_c(text)
    nodes, i, n, line = [], 0, len(s), 1

    while i < n:
        c = s[i]
        if c == "\n":
            line += 1
            i += 1
            continue
        if c in " \t\r\f\v;":
            i += 1
            continue
        if c == "#":                                           # a preprocessor line, with its continuations
            j, first = i, line
            while True:
                k = s.find("\n", j)
                k = n if k < 0 else k
                if s[j:k].rstrip().endswith("\\") and k < n:
                    j = k + 1
                    line += 1
                    continue
                break
            text_pp = s[i:k]
            m = re.match(r"#\s*define\s+(\w+)", text_pp)
            if m:
                nodes.append(Node(path, "macro", m.group(1), first, line, False, set(IDENT.findall(text_pp[m.end():]))))
            i = k
            continue
        # A top-level chunk: up to a ; at depth 0, or the } that closes a body at depth 0.
        first, j, depth, par, body_at = line, i, 0, 0, None
        while j < n:
            d = s[j]
            if d == "\n":
                line += 1
            elif d == "(":
                par += 1
            elif d == ")":
                par -= 1
            elif d == "{":
                if depth == 0 and body_at is None:
                    body_at = j
                depth += 1
            elif d == "}":
                depth -= 1
                if depth == 0:
                    k = j + 1                                    # a struct or table goes on to its ;
                    while k < n and s[k] in " \t\r\n":
                        k += 1
                    head = s[i:body_at]
                    if is_function_head(head) or k >= n or s[k] != ";" and not re.match(r"[\w*,\[\]= ]", s[k]):
                        j += 1
                        break
            elif d == ";" and depth == 0 and par == 0:
                j += 1
                break
            elif d == "#" and depth == 0 and (j == 0 or s[j - 1] == "\n"):
                break
            j += 1
        chunk = s[i:j]
        idents = set(IDENT.findall(chunk))
        static = bool(re.match(r"\s*(?:__attribute__\(\(.*?\)\)\s*)?(static|inline\s+static)\b", chunk))
        head = chunk if body_at is None else s[i:body_at]
        if body_at is not None and is_function_head(head):
            idents -= local_names(chunk)
            m = HOOK.search(head)
            mi = IMPORT.search(head)
            if m:
                addr = int(m.group(2), 16)
                nodes.append(Node(path, "hook", "f_%08x" % addr, first, line, False, idents, hook=addr))
            elif mi:
                nodes.append(Node(path, "import", "imp_" + mi.group(1), first, line, False, idents))
            else:
                nodes.append(Node(path, "func", function_name(head), first, line, static, idents))
        elif body_at is None and is_function_head(chunk.rstrip().rstrip(";")) and "=" not in chunk:
            nodes.append(Node(path, "proto", function_name(chunk), first, line, static, idents))
        else:
            for name in data_names(chunk):
                nodes.append(Node(path, "data", name, first, line, static, idents))
        i = j
    return nodes


KEYWORDS = {"return", "case", "goto", "else", "sizeof", "do", "if", "while", "for", "switch", "break", "continue"}
LOCAL = re.compile(r"\b([A-Za-z_]\w*)(?:\s*\*+\s*|\s+)(?:const\s+)?\**\s*([A-Za-z_]\w*)\s*(?=[=;,\[)])")


def local_names(chunk):
    """The parameters and local variables of a function (a type name, then the name, then = ; , [ or ))."""
    return {m.group(2) for m in LOCAL.finditer(chunk) if m.group(1) not in KEYWORDS and m.group(2) not in KEYWORDS}


def is_function_head(head):
    h = re.sub(r"__attribute__\s*\(\(.*?\)\)", "", head, flags=re.S).strip()
    return bool(h) and h.endswith(")") and "=" not in h and not re.match(r"(typedef|struct|enum|union)\b", h)


def function_name(head):
    h = re.sub(r"__attribute__\s*\(\(.*?\)\)", "", head, flags=re.S)
    names = [m.group(1) for m in re.finditer(r"([A-Za-z_]\w*)\s*\(", h) if m.group(1) not in NOT_NAMES]
    return names[0] if names else "?"


def data_names(chunk):
    """The names a declaration defines: the variable (before = or [ or ;), a typedef name, a struct tag, enum
    constants."""
    names = []
    flat = re.sub(r"\{[^{}]*\}", lambda m: " " * len(m.group(0)), chunk)
    while "{" in flat:
        nflat = re.sub(r"\{[^{}]*\}", lambda m: " " * len(m.group(0)), flat)
        if nflat == flat:
            break
        flat = nflat
    m = re.match(r"\s*(?:typedef\s+)?(?:struct|enum|union)\s+(\w+)", chunk)
    if m:
        names.append(m.group(1))
    if re.match(r"\s*(?:typedef\s+)?enum\b", chunk):
        inner = chunk[chunk.find("{") + 1:chunk.rfind("}")] if "{" in chunk else ""
        names += re.findall(r"(?:^|,)\s*([A-Za-z_]\w*)", inner)
    head = re.split(r"=", flat, maxsplit=1)[0]
    head = re.sub(r"\[[^\]]*\]", " ", head)
    head = re.sub(r"__attribute__\s*\(\(.*?\)\)", " ", head)
    ids = [x for x in IDENT.findall(head) if x not in NOT_NAMES]
    fp = re.search(r"\(\s*\*\s*(?:const\s+)?([A-Za-z_]\w*)", head)      # a pointer to a function: (*name)(...)
    if fp:
        return list(dict.fromkeys(names + [fp.group(1)]))
    for part in head.split(","):
        pids = [x for x in IDENT.findall(part) if x not in NOT_NAMES]
        if pids:
            names.append(pids[-1])
    if not names and ids:
        names.append(ids[-1])
    return list(dict.fromkeys(x for x in names if x not in NOT_NAMES))


class CIndex:
    """The nodes of all runtime files at one revision and who uses whom."""
    def __init__(self, files):
        self.nodes = []
        self.by_file = {}
        for path, text in files.items():
            ns = parse_c(path, text)
            self.by_file[path] = ns
            self.nodes += ns
        self.defs = {}
        for nd in self.nodes:
            if nd.kind == "proto":
                continue
            self.defs.setdefault(nd.name, []).append(nd)
        self.users = {}
        for nd in self.nodes:
            if nd.kind == "proto":
                continue
            for x in nd.idents:
                if x == nd.name:
                    continue
                for d in self.resolve(x, nd.path):
                    self.users.setdefault(id(d), []).append(nd)

    def resolve(self, name, path):
        ds = self.defs.get(name, [])
        local = [d for d in ds if d.path == path]
        if local:
            return local
        return [d for d in ds if not d.static]

    def at(self, path, line):
        for nd in self.by_file.get(path, []):
            if nd.first <= line <= nd.last:
                return nd
        return None

    def closure(self, start):
        seen, work = {}, list(start)
        while work:
            nd = work.pop()
            if id(nd) in seen:
                continue
            seen[id(nd)] = nd
            if nd.name != "main":                       # main runs at every start: no need to go past it
                work.extend(self.users.get(id(nd), []))
        return list(seen.values())


# ---------------------------------------------------------------- patch tables (tools/recomp)

def py_regions(text):
    """(entries, ignorable lines) of a Python file of tools/recomp: entries are (first, last, address) of dict items
    keyed by an address of the original; ignorable lines are docstrings, comments, blank lines, imports, asserts and
    .update() calls."""
    tree = ast.parse(text)
    entries, ignore = [], set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Dict):
            for k, v in zip(node.keys, node.values):
                if isinstance(k, ast.Constant) and isinstance(k.value, int) and 0x400000 <= k.value < 0x1000000:
                    entries.append((k.lineno, v.end_lineno, k.value))
        if isinstance(node, (ast.Module, ast.FunctionDef, ast.ClassDef)) and node.body:
            d = node.body[0]
            if isinstance(d, ast.Expr) and isinstance(d.value, ast.Constant) and isinstance(d.value.value, str):
                ignore.update(range(d.lineno, d.end_lineno + 1))
    for node in tree.body:
        if isinstance(node, (ast.Assign, ast.AnnAssign)) and isinstance(node.value, ast.Dict):
            ignore.update((node.lineno, node.end_lineno))     # "NAME = {" and "}": the entries are what counts
        if isinstance(node, (ast.Import, ast.ImportFrom, ast.Assert)) or (
                isinstance(node, ast.Expr) and isinstance(node.value, ast.Call)
                and isinstance(node.value.func, ast.Attribute) and node.value.func.attr == "update"):
            ignore.update(range(node.lineno, node.end_lineno + 1))
    lines = text.split("\n")
    for n, ln in enumerate(lines, 1):
        if not ln.strip() or ln.strip().startswith("#"):
            ignore.add(n)
    return entries, ignore


def patch_refs(files):
    """{C name: set of patched addresses} from the dict entries of tools/recomp, and the set of C names that the
    rest of tools/recomp writes (templates of the translator: those run everywhere)."""
    refs, loose = {}, set()
    for path, text in files.items():
        try:
            entries, _ = py_regions(text)
        except SyntaxError:
            continue
        lines = text.split("\n")
        in_entry = set()
        for a, b, addr in entries:
            for x in IDENT.findall("\n".join(lines[a - 1:b])):
                refs.setdefault(x, set()).add(addr)
            in_entry.update(range(a, b + 1))
        for n, ln in enumerate(lines, 1):
            if n not in in_entry:
                loose.update(re.findall(r"\b(rt_\w+|win_\w+|turbo_\w+)\s*\(", ln))
    return refs, loose


# ---------------------------------------------------------------- rules rows

def rule_rows(old, new, path):
    """(seasons, parts) of the changed rows of a rules part or club list: the seasons as ints, and the part names
    (the file name's prefix) whose nations they touch. None when the file has no season column."""
    rows = []
    for text, lines in ((new, line_changes(old, new)[0]), (old, line_changes(old, new)[1])):
        if text is None:
            continue
        all_lines = text.split("\n")
        header = all_lines[0].split("\t")
        if "season" not in header:
            return None
        si = header.index("season")
        for n in sorted(lines):
            if n == 1 or n > len(all_lines) or not all_lines[n - 1].strip():
                continue
            cells = all_lines[n - 1].split("\t")
            if si < len(cells):
                rows.append(dict(zip(header, cells)))
    seasons = set()
    for r in rows:
        m = re.match(r"(\d{4})", r.get("season", ""))
        if m:
            seasons.add(int(m.group(1)))
    return seasons, rows


def nations_of_rows(rows, part, part_nations):
    ns = {r["nation"] for r in rows if r.get("nation")}
    return ns or set(part_nations.get(part, ()))


# ---------------------------------------------------------------- classify a change

TEST_ONLY = (r"^tests/", r"^docs/", r"\.md$", r"^GLOSSARY", r"^site/", r"^README", r"^CHANGELOG", r"^\.github/",
             r"^\.claude/", r"^packaging/", r"^LICENSE", r"^\.gitignore$")
RULES_DIR = "docs/research/rules-0.6.0/"
RUNTIME_DIRS = ("src/recomp_rt/win/", "src/recomp_rt/host/")
CORE = ("src/recomp_rt/rt.c", "src/recomp_rt/heap.c")


class Plan:
    def __init__(self):
        self.items = {}             # item -> list of reasons
        self.everything = []        # reasons to run everything
        self.notes = []             # (path, what)

    def add(self, item, why):
        self.items.setdefault(item, []).append(why)

    def all(self, why):
        self.everything.append(why)


def runtime_paths(repo, rev):
    return [p for p in git(repo, "ls-tree", "-r", "--name-only", rev, "src/recomp_rt").split()
            if p.endswith((".c", ".h"))]


def norm_c(line):
    return " ".join(line.split())


def analyse(repo, base, head, fmap):
    """The items of the change base..head, against a map (dict from make_map)."""
    plan = Plan()
    rows = changed_files(repo, base, head)
    c_rows = [r for r in rows if (r[2] or r[1]).startswith(RUNTIME_DIRS + ("src/recomp_rt/",))
              and (r[2] or r[1]).endswith((".c", ".h"))]
    idx_new = idx_old = None
    if c_rows:
        rp = runtime_paths(repo, head)
        idx_new = CIndex(files_at(repo, head, rp))
        idx_old = CIndex(files_at(repo, base, runtime_paths(repo, base)))
        tools = [p for p in git(repo, "ls-tree", "-r", "--name-only", head, "tools/recomp").split() if p.endswith(".py")]
        refs, loose = patch_refs(files_at(repo, head, tools))
    part_nations = part_nation_table(repo, head)
    for st, old_path, new_path in rows:
        path = new_path or old_path
        old = file_at(repo, base, old_path) if old_path else None
        new = file_at(repo, head, new_path) if new_path else None
        if path in CORE or path == "src/recomp_rt/rt.h" and c_header_changes(old, new, path):
            plan.all(f"{path}: the core of the runtime")
            continue
        if path == "src/recomp_rt/rt.h":
            plan.notes.append((path, "prototypes or comments only"))
            continue
        if path.startswith("src/recomp_rt/") and path.endswith((".c", ".h")):
            runtime_change(plan, path, old, new, old_path, new_path, idx_new, idx_old, refs, loose, fmap)
            continue
        if path.startswith("tools/recomp/") and path.endswith(".py"):
            patch_change(plan, path, old, new, fmap)
            continue
        if path.startswith(RULES_DIR) and path.endswith(".tsv"):
            rules_change(plan, path, old, new, part_nations)
            continue
        if path.startswith("tools/seasons/") and path.endswith(".tsv"):
            rules_change(plan, path, old, new, part_nations, generic=True)
            continue
        if path == "CMakeLists.txt":
            cn, co = line_changes(old, new)
            lines = [(new or "").split("\n")[n - 1] for n in cn] + [(old or "").split("\n")[n - 1] for n in co]
            if all(not ln.strip() or ln.strip().startswith("#") or re.search(r"_test\b|add_test|tests/", ln)
                   for ln in lines):
                plan.notes.append((path, "test lines only"))
            else:
                plan.all(f"{path}: build lines")
            continue
        if any(re.search(p, path) for p in TEST_ONLY):
            plan.notes.append((path, "tests or documents: ctest only"))
            continue
        plan.all(f"{path}: no mapping for this kind of file")
    return plan


def c_header_changes(old, new, path):
    """Whether a header's code changed in more than prototypes (rt.h: macros, types and inline functions reach
    every translated function)."""
    so, sn = strip_c(old or ""), strip_c(new or "")
    cn, co = line_changes(so, sn, norm_c)
    for text, lines in ((sn, cn), (so, co)):
        nodes = parse_c(path, text)
        for n in lines:
            ln = text.split("\n")[n - 1] if n <= len(text.split("\n")) else ""
            if not ln.strip():
                continue
            nd = next((x for x in nodes if x.first <= n <= x.last), None)
            if nd is None or nd.kind != "proto":
                return True
    return False


def runtime_change(plan, path, old, new, old_path, new_path, idx_new, idx_old, refs, loose, fmap):
    cn, co = line_changes(strip_c(old or ""), strip_c(new or ""), norm_c)
    start = []
    for idx, p, lines, text in ((idx_new, new_path, cn, new), (idx_old, old_path, co, old)):
        if not p or text is None:
            continue
        st = strip_c(text).split("\n")
        for n in sorted(lines):
            if n > len(st) or not st[n - 1].strip():
                continue
            nd = idx.at(p, n)
            if nd is None:
                if re.match(r"\s*#\s*(include|if|ifdef|ifndef|endif|else|elif|pragma)\b", st[n - 1]):
                    continue
                plan.all(f"{path}:{n}: a line outside any function or table")
                return
            if nd.kind == "proto":
                continue
            if idx is idx_old:                      # a line of base: the same name at head, if it is still there
                nd2 = [x for x in idx_new.defs.get(nd.name, []) if x.path == new_path] if idx_new else []
                if nd2:
                    start += nd2
                elif nd.kind == "hook":
                    plan.add("h:%x" % nd.hook, f"{path}: removed hook {nd.name}")
                    plan.add("f:%x" % nd.hook, f"{path}: removed hook {nd.name}")
                else:
                    start += [x for n2 in (nd.name,) for x in idx_new.defs.get(n2, [])]
                    for u in idx_old.closure([nd]):
                        if u.kind == "hook":
                            plan.add("h:%x" % u.hook, f"{path}: removed {nd.name}, used by {u.name}")
                continue
            start.append(nd)
    if not start:
        if cn or co:
            plan.notes.append((path, "removed or prototype lines only"))
        else:
            plan.notes.append((path, "comments only"))
        return
    names = sorted({n.name for n in start})
    for nd in idx_new.closure(start):
        why = f"{path}: {', '.join(names[:4])}{' ...' if len(names) > 4 else ''}"
        if nd.kind == "hook":
            plan.add("h:%x" % nd.hook, why + f" reaches hook {nd.name}")
        elif nd.kind == "import":
            plan.all(why + f" reaches the import {nd.name}")
        gc = fmap.get("gen_calls", {})
        if nd.name in fmap.get("gen_everywhere", ()):
            plan.all(why + f" reaches {nd.name}, which the translator writes into most functions")
        if nd.name in gc:
            for f in gc[nd.name]:
                plan.add("f:" + f.lstrip("0"), why + f" reaches {nd.name}, called by the generated {f}")
        if nd.name in refs:
            for a in refs[nd.name]:
                fs = functions_at(fmap, a)
                if not fs:
                    plan.all(why + f" reaches the patch at {a:#x}, which is in no mapped function")
                for f in fs:
                    plan.add("f:%x" % f, why + f" reaches {nd.name}, patched at {a:#x}")
        elif nd.name in loose and nd.name not in gc:
            plan.all(why + f" reaches {nd.name}, which tools/recomp writes into code that the map does not hold")
        if nd.kind in ("func", "data", "macro") and not idx_new.users.get(id(nd)) and nd.name not in refs \
                and nd.name not in gc \
                and nd.kind != "hook":
            if is_constructor(nd, new if nd.path == new_path else None):
                plan.add("any", why + f" reaches {nd.name}, which runs at every start")
            elif nd.path.endswith(".h"):
                pass
            else:
                plan.notes.append((path, f"{nd.name} is used by no hook, patch or other runtime code"))


def is_constructor(nd, text):
    return nd.name == "main" or bool(text and "constructor" in "\n".join(text.split("\n")[nd.first - 1:nd.first + 1]))


def patch_change(plan, path, old, new, fmap):
    cn, co = line_changes(old, new)
    for text, lines in ((new, cn), (old, co)):
        if text is None or not lines:
            continue
        try:
            entries, ignore = py_regions(text)
        except SyntaxError:
            plan.all(f"{path}: not parsed")
            return
        for n in sorted(lines):
            hit = [a for a0, b0, a in entries if a0 <= n <= b0]
            if not hit and n in ignore:
                continue
            if not hit:
                plan.all(f"{path}:{n}: a line of the recompiler outside a patch table")
                return
            for a in hit:
                fs = functions_at(fmap, a)
                if not fs:
                    plan.all(f"{path}: patch at {a:#x} is in no mapped function")
                for f in fs:
                    plan.add("f:%x" % f, f"{path}: patch at {a:#x}")


def part_nation_table(repo, rev):
    """{part: nations} from the rules parts: the nations of each part's rows (id prefix = part)."""
    out = {}
    paths = [p for p in git(repo, "ls-tree", "-r", "--name-only", rev, RULES_DIR).split() if p.endswith(".tsv")]
    for path, text in files_at(repo, rev, paths).items():
        lines = text.split("\n")
        if not lines or not lines[0].startswith("id\tseason"):
            continue
        header = lines[0].split("\t")
        if "nation" not in header:
            continue
        ni = header.index("nation")
        for ln in lines[1:]:
            cells = ln.split("\t")
            if len(cells) > ni:
                part = re.sub(r"-\d+$", "", cells[0])
                out.setdefault(part, set()).add(cells[ni])
                out.setdefault(os.path.basename(path)[:-4], set()).add(cells[ni])
    return out


def rules_change(plan, path, old, new, part_nations, generic=False):
    base = os.path.basename(path)
    if re.search(r"\.(check|check2|reconcile)\.tsv$", base):
        plan.notes.append((path, "research check file, not read by the build"))
        return
    got = rule_rows(old, new, path)
    if got is None:
        plan.all(f"{path}: a table with no season column")
        return
    seasons, rows = got
    if not rows:
        plan.notes.append((path, "no row changed"))
        return
    part = base[:-len("-clubs.tsv")] if base.endswith("-clubs.tsv") else base[:-4]
    nations = nations_of_rows(rows, part, part_nations)
    if not seasons or not nations and not generic:
        plan.all(f"{path}: rows without a season or nation")
        return
    key = ",".join(sorted(nations)) or "*"
    for s in sorted(seasons):
        plan.add(f"r:{s}:{key}", f"{path}: rows of season {s} ({key})")
        plan.add(f"t:{s}:{key}", f"{path}: the season change into {s} ({key})")


def functions_at(fmap, addr):
    """The translated functions whose instructions include addr (from the map's ranges)."""
    starts = fmap.get("_starts")
    if starts is None:
        rng = []
        for f, rs in fmap.get("functions", {}).items():
            for a, b in rs:
                rng.append((a, b, int(f, 16)))
        rng.sort()
        fmap["_ranges"] = rng
        fmap["_starts"] = starts = [r[0] for r in rng]
    out = set()
    rng = fmap["_ranges"]
    i = bisect.bisect_right(starts, addr)
    j = i - 1
    while j >= 0 and j > i - 4000:
        a, b, f = rng[j]
        if a <= addr <= b:
            out.add(f)
        if addr - a > 0x40000:
            break
        j -= 1
    return sorted(out)


# ---------------------------------------------------------------- cover

def covers(leg, item):
    kind = item.split(":")[0]
    if item == "any":
        return True
    if kind == "f":
        return int(item[2:], 16) in leg["_f"]
    if kind == "h":
        return int(item[2:], 16) in leg["_h"]
    if kind in ("r", "t"):
        _, s, ns = item.split(":", 2)
        s = int(s)
        nations = set(ns.split(",")) if ns != "*" else set()
        if kind == "r" and s not in leg["seasons"]:
            return False
        if kind == "t" and not (s - 1 in leg["seasons"] and leg.get("saves")):
            return False
        return not nations or "all" in leg["nations"] or bool(nations & set(leg["nations"]))
    return False


def prepare(fmap):
    for leg in fmap["legs"]:
        leg["_f"] = {int(x, 16) for x in leg["f"]}
        leg["_h"] = {int(x, 16) for x in leg["h"]}
    return fmap


def cover(legs, items):
    """Greedy weighted set cover: (chosen legs, items no leg covers)."""
    can = {it: [lg for lg in legs if covers(lg, it)] for it in items}
    missing = sorted(it for it, ls in can.items() if not ls)
    left = {it for it, ls in can.items() if ls}
    chosen = []
    while left:
        best = max(legs, key=lambda lg: (len([it for it in left if covers(lg, it)]) / max(lg["seconds"], 1),
                                         -lg["seconds"]))
        got = {it for it in left if covers(best, it)}
        if not got:
            break
        chosen.append(best)
        left -= got
    # A leg that the later picks made redundant goes, the dearest first.
    need = {it for it, ls in can.items() if ls}
    for lg in sorted(chosen, key=lambda x: -x["seconds"]):
        rest = [x for x in chosen if x is not lg]
        if all(any(covers(x, it) for x in rest) for it in need):
            chosen = rest
    return sorted(chosen, key=lambda lg: lg["seconds"]), missing


def wall_time(seconds, games):
    """Longest-first schedule of the legs on `games` slots: the time the last ends."""
    slots = [0.0] * max(1, games)
    for s in sorted(seconds, reverse=True):
        i = slots.index(min(slots))
        slots[i] += s
    return max(slots) if seconds else 0.0


# ---------------------------------------------------------------- the map

def gen_ranges(gen):
    """{function entry: [[first, last], ...]} from the address comments of the generated C."""
    out = {}
    head = re.compile(r"^void [fo]_([0-9a-f]{8})\(void\)$")
    insn = re.compile(r"^    /\* ([0-9a-f]+): ")
    for name in sorted(os.listdir(gen)):
        if not (name.startswith("fn_") and name.endswith(".c")):
            continue
        cur, addrs = None, []
        with open(os.path.join(gen, name), errors="replace") as f:
            for ln in f:
                m = head.match(ln)
                if m:
                    if cur is not None:
                        out[cur] = to_ranges(addrs)
                    cur, addrs = int(m.group(1), 16), []
                    continue
                m = insn.match(ln)
                if m and cur is not None:
                    addrs.append(int(m.group(1), 16))
        if cur is not None:
            out[cur] = to_ranges(addrs)
    return {"%x" % k: v for k, v in out.items()}


GEN_SKIP = re.compile(r"^(f_|o_|imp_|L_)")


def gen_calls(gen, everywhere=0.25):
    """{name: [function entries]} of the runtime names that the generated C calls (patch code of tools/recomp), and
    the names that more than a quarter of all functions call (the translator's own helpers: those run everywhere)."""
    calls, total = {}, 0
    head = re.compile(r"^void [fo]_([0-9a-f]{8})\(void\)$")
    call = re.compile(r"\b([A-Za-z_]\w*)\s*\(")
    for name in sorted(os.listdir(gen)):
        if not (name.startswith("fn_") and name.endswith(".c")):
            continue
        cur = None
        with open(os.path.join(gen, name), errors="replace") as f:
            for ln in f:
                m = head.match(ln)
                if m:
                    cur = m.group(1)
                    total += 1
                    continue
                if cur is None or ln.lstrip().startswith("/*"):
                    continue
                for x in call.findall(ln):
                    if not GEN_SKIP.match(x) and x not in NOT_NAMES:
                        calls.setdefault(x, set()).add(cur)
    wide = sorted(x for x, fs in calls.items() if len(fs) > everywhere * max(total, 1))
    return {x: sorted(fs) for x, fs in calls.items() if x not in wide}, wide


def to_ranges(addrs, gap=16):
    rs = []
    for a in sorted(set(addrs)):
        if rs and a - rs[-1][1] <= gap:
            rs[-1][1] = a
        else:
            rs.append([a, a])
    for r in rs:
        r[1] += 15                                  # the last instruction's bytes (at most 15)
    return rs


def read_coverage(path):
    f, h = [], []
    with open(path) as fh:
        for ln in fh:
            if ln.startswith("f "):
                f.append(ln.split()[1])
            elif ln.startswith("h "):
                h.append(ln.split()[1])
    return f, h


def report_facts(path, comp_nations):
    seasons, comps = set(), set()
    with open(path, errors="replace") as fh:
        for ln in fh:
            c = ln.rstrip("\n").split("\t")
            if c[0] == "season" and len(c) > 2 and c[1].isdigit():
                seasons.add(int(c[1]))
            elif c[0] in ("comp", "cup") and len(c) > 5:
                comps.add(c[5] if c[0] == "comp" else c[4])
    nations = sorted({comp_nations[x] for x in comps if x in comp_nations})
    return sorted(seasons), sorted(comps), nations


def make_map(argv):
    out = argv[0]
    gen = arg(argv, "--gen")
    table = arg(argv, "--rules-table")
    comp_nations = {}
    if table:
        with open(table, encoding="utf-8", errors="replace") as fh:
            lines = fh.read().split("\n")
        header = lines[1].split("\t")
        ci, ni = header.index("comp_file"), header.index("nation")
        for ln in lines[2:]:
            c = ln.split("\t")
            if len(c) > max(ci, ni):
                comp_nations.setdefault(c[ci], c[ni])
    legs = []
    times = {}
    for kf in multi(argv, "--fanout"):
        with open(os.path.join(kf, "fanout.tsv")) as fh:
            for row in csv.reader(fh, delimiter="\t"):
                if row and row[0].isdigit():
                    times[os.path.join(kf, "leg" + row[0])] = float(row[3])
        for name in sorted(os.listdir(kf)):
            if re.match(r"leg\d{4}$", name):
                legs.append(("fan%s" % name[3:], os.path.join(kf, name), dict(type="fanout", year=int(name[3:]),
                                                                              keep=kf)))
    for spec in multi(argv, "--leg"):
        name, folder = spec.split("=", 1)
        run = {}
        info = os.path.join(folder, "leg.json")
        if os.path.exists(info):
            run = json.load(open(info))
        legs.append((name, folder, run))
    rows = []
    for name, folder, run in legs:
        cov = os.path.join(folder, "coverage.txt")
        if not os.path.exists(cov):
            print(f"test_plan.py: {cov} missing, leg {name} left out", file=sys.stderr)
            continue
        f, h = read_coverage(cov)
        seasons, comps, nations = report_facts(os.path.join(folder, "report.tsv"), comp_nations)
        secs = times.get(folder, run.get("seconds"))
        if secs is None:
            secs = float(open(os.path.join(folder, "seconds.txt")).read()) if os.path.exists(
                os.path.join(folder, "seconds.txt")) else 0.0
        if run.get("nations") and run["nations"] != ["all"]:
            nations = sorted(set(run["nations"]))
        elif run.get("type") == "fanout" or run.get("nations") == ["all"]:
            nations = ["all"] + nations
        saves = run.get("type") == "fanout" or bool(run.get("saves"))
        rows.append(dict(name=name, folder=folder, run=run, seconds=round(secs, 1), seasons=seasons, saves=saves,
                         nations=nations, comps=comps, f=f, h=h))
    calls, wide = gen_calls(gen) if gen else ({}, [])
    fmap = dict(version=1, legs=rows, functions=gen_ranges(gen) if gen else {}, gen_calls=calls, gen_everywhere=wide,
                env={"RECOMP_TURBO": "3"})
    with open(out, "w") as fh:
        json.dump(fmap, fh)
    print(f"map: {len(rows)} legs, {len(fmap['functions'])} functions, {os.path.getsize(out) / 1e6:.1f} MB")
    for r in rows:
        print(f"  {r['name']}: {r['seconds']:.0f} s, seasons {r['seasons']}, {len(r['f'])} functions, "
              f"{len(r['h'])} hooks, {len(r['comps'])} competitions, nations {', '.join(r['nations'][:3])}"
              f"{' ...' if len(r['nations']) > 3 else ''}")
    return 0


# ---------------------------------------------------------------- output

def command(leg):
    run = leg.get("run") or {}
    if run.get("type") == "fanout":
        return f"fan-out leg {run['year']} (checkpoint cp-{run['year']}.sav)"
    if run.get("command"):
        return run["command"]
    return leg["folder"]


def fanout_commands(chosen, games, env):
    years = sorted(lg["run"]["year"] for lg in chosen if (lg.get("run") or {}).get("type") == "fanout")
    if not years:
        return []
    cps = " ".join(f"cp-{y}.sav" for y in years)
    envs = " ".join(f"--env {k}={v}" for k, v in env.items())
    # Only the planned checkpoints in a folder, and --last one year on with --available: every planned leg saves, so
    # each plays its season change as in the map run.
    return [f"mkdir -p <plan-ckpt> && (cd <ckpt> && cp {cps} <plan-ckpt>/)",
            f"python3 tests/seasons/fanout_run.py <cm0102_recomp> <game folder> --checkpoints <plan-ckpt> --keep <keep> "
            f"--first {years[0]} --last {years[-1] + 1} --available --games {games} {envs}".rstrip()]


def run_plan(argv):
    rng = argv[0]
    base, head = rng.split("..", 1)
    repo = arg(argv, "--repo", os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
    games = int(arg(argv, "--games", 3))
    fmap = prepare(json.load(open(arg(argv, "--map"))))
    plan = analyse(repo, base, head, fmap)
    legs = fmap["legs"]
    full = wall_time([lg["seconds"] for lg in legs], games)
    full_sum = sum(lg["seconds"] for lg in legs)
    print(f"# Test plan for {base}..{head}\n")
    for path, what in plan.notes:
        print(f"- {path}: {what}")
    result = dict(range=rng, everything=plan.everything, notes=plan.notes, items={k: v for k, v in plan.items.items()},
                  full_wall=full, full_sum=full_sum, games=games)
    if plan.everything:
        print(f"\n{EVERYTHING.upper()}: every leg of the map ({len(legs)} legs, {full:.0f} s wall at {games} games, "
              f"sum {full_sum:.0f} s). Why:")
        for w in plan.everything[:12]:
            print(f"  - {w}")
        result.update(legs=[lg["name"] for lg in legs], wall=full, missing=[])
    else:
        chosen, missing = cover(legs, list(plan.items))
        wall = wall_time([lg["seconds"] for lg in chosen], games)
        print(f"\nItems: {len(plan.items)} ({sum(1 for i in plan.items if i.startswith('f:'))} functions, "
              f"{sum(1 for i in plan.items if i.startswith('h:'))} hooks, "
              f"{sum(1 for i in plan.items if i[:2] in ('r:', 't:'))} rule seasons)")
        for it in sorted(plan.items)[:40]:
            print(f"  - {it}: {plan.items[it][0]}")
        if len(plan.items) > 40:
            print(f"  - ... {len(plan.items) - 40} more")
        if not plan.items:
            print("\nNo game leg: the change touches no game code (ctest only).")
        else:
            print(f"\nLegs ({len(chosen)} of {len(legs)}), by run time:")
            for lg in chosen:
                n = sum(1 for it in plan.items if covers(lg, it))
                print(f"  - {lg['name']}: {lg['seconds']:.0f} s, covers {n} items; {command(lg)}")
            for c in fanout_commands(chosen, games, (fmap.get("env") or {"RECOMP_TURBO": "3"})):
                print(f"    {c}")
        if missing:
            print(f"\nNot covered by any leg of the map ({len(missing)}); the full sweep does not reach them either:")
            for it in missing[:20]:
                print(f"  - {it}: {plan.items[it][0]}")
        print(f"\nExpected wall time at {games} games: {wall:.0f} s (sum {sum(lg['seconds'] for lg in chosen):.0f} s), "
              f"full sweep {full:.0f} s (sum {full_sum:.0f} s): {100 * wall / full if full else 0:.0f} % of it.")
        result.update(legs=[lg["name"] for lg in chosen], wall=wall, missing=missing)
    if "--json" in argv:
        with open(arg(argv, "--json"), "w") as fh:
            json.dump(result, fh, indent=1)
    return 0


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv else default


def multi(argv, name):
    return [argv[i + 1] for i, x in enumerate(argv) if x == name and i + 1 < len(argv)]


def main(argv):
    if len(argv) < 2 or argv[0] not in ("map", "plan"):
        print(__doc__)
        return 2
    return make_map(argv[1:]) if argv[0] == "map" else run_plan(argv[1:])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
