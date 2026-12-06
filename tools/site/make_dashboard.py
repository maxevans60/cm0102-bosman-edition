#!/usr/bin/env python3
"""Fault page of the site: writes site/status.json and site/status.html from the fault register.

Usage:
    python3 tools/site/make_dashboard.py [--faults docs/faults/faults.tsv] [--sweeps site/sweeps.json]
        [--json site/status.json] [--html site/status.html]

Inputs:
    the fault register (docs/faults/faults.tsv, docs/faults/README.md)
    the sweep summaries (site/sweeps.json, written by tools/site/sweep_summary.py after each night run); a missing
    file gives a page without the test run section

The page is static: the data is written into the HTML, so it works from a file and on GitHub Pages with no server
and no request. Per fault the page and the JSON show only PUBLIC: the id, the date found, the release found in, the
column public_summary, the status, the release that fixed it, the GitHub issue numbers and the kind. They never show the
other columns of the register (how found, box text, address, cause, fix, tests, checks), which hold run folders,
addresses and notes. A public_summary that holds a path, a hex address, a commit hash or a run folder stops the
script with an error, and so does a row with no public_summary or a kind other than game or test tool. The counts,
the chart, the open list and the table hold the game faults; the test tool faults have a section of their own.

The ctest site_dashboard (tests/site/dashboard_test.py) runs this script on a fixture register.
"""
import html
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
ISSUES = "https://github.com/maxevans60/cm0102-bosman-edition/issues/"
PUBLIC = ("id", "found", "version", "summary", "status", "fixed_in", "issues", "kind")
KINDS = ("game", "test tool")
STATUSES = ("fixed", "open", "turbo only")
VERSION = re.compile(r"\d+\.\d+\.(?:\d+|x)")
# Text that must never reach the page: paths, run folders, addresses, hashes, branch names, private notes.
FORBIDDEN = re.compile(r"/Users/|/home/|/private/|[A-Za-z]:\\|run-logs|lead-notes|night-run|\bclaude/|"
                       r"\b0x[0-9a-fA-F]{2,}|\b[0-9a-f]{8,40}\b|\.(?:c|h|py|sh|tsv|md)\b|\+0x|—|–")
MONTHS = ("January", "February", "March", "April", "May", "June", "July", "August", "September", "October",
          "November", "December")


class RegisterError(Exception):
    pass


def arg(argv, name, default):
    return argv[argv.index(name) + 1] if name in argv and argv.index(name) + 1 < len(argv) else default


def version_key(v):
    return tuple(int(p) if p.isdigit() else 99 for p in v.split("."))


def plain_version(text):
    """The first release number in a cell ("0.6.0 gate" gives 0.6.0), or ""."""
    m = VERSION.search(text or "")
    return m.group(0) if m else ""


def plain_status(text):
    t = (text or "").strip().lower()
    for s in STATUSES:
        if t == s or t.startswith(s + " "):
            return s
    raise RegisterError(f"unknown status {text!r}")


def read_register(path):
    with open(path, encoding="utf-8") as f:
        head = f.readline().rstrip("\n").split("\t")
        rows = [dict(zip(head, line.rstrip("\n").split("\t"))) for line in f if line.strip()]
    if "public_summary" not in head:
        raise RegisterError("the register has no public_summary column")
    return rows


def public_fault(row):
    """The public fields of one register row."""
    fid = row.get("id", "").strip()
    summary = row.get("public_summary", "").strip()
    if not re.fullmatch(r"F\d{3,}", fid):
        raise RegisterError(f"bad id {fid!r}")
    if not summary:
        raise RegisterError(f"{fid}: no public_summary")
    bad = FORBIDDEN.search(summary)
    if bad:
        raise RegisterError(f"{fid}: public_summary holds {bad.group(0)!r}")
    status = plain_status(row.get("status"))
    kind = row.get("kind", "").strip()
    if kind not in KINDS:
        raise RegisterError(f"{fid}: kind {kind!r} is not game or test tool")
    found = row.get("found", "").strip()
    if found and not re.fullmatch(r"\d{4}-\d{2}-\d{2}", found):
        raise RegisterError(f"{fid}: bad date {found!r}")
    return {"id": fid, "found": found, "version": plain_version(row.get("version")), "summary": summary,
            "status": status, "fixed_in": plain_version(row.get("fixed_in")) if status == "fixed" else "",
            "issues": sorted({int(n) for n in re.findall(r"#(\d+)", row.get("issues", ""))}), "kind": kind}


def latest_sweeps(path):
    """The newest sweep of each kind (full first), or [] when there is no sweeps file."""
    try:
        with open(path, encoding="utf-8") as f:
            sweeps = json.load(f).get("sweeps", [])
    except (OSError, ValueError):
        return []
    newest = {}
    for s in sorted(sweeps, key=lambda s: s.get("date", "")):
        newest[s.get("kind")] = s
    keys = ("date", "kind", "first", "last", "passed", "failed", "boxes", "checks", "known_check_faults", "years")
    year_keys = ("start", "season", "result", "boxes", "checks", "known_check_faults")
    out = []
    for kind in ("full", "turbo"):
        s = newest.get(kind)
        if s:
            e = {k: s.get(k, 0) for k in keys}
            e["years"] = [{k: y.get(k, 0) for k in year_keys} for y in s.get("years", [])]
            out.append(e)
    return out


def build(rows, sweeps):
    """The data of the page (status.json)."""
    faults = sorted((public_fault(r) for r in rows), key=lambda f: int(f["id"][1:]))
    ids = [f["id"] for f in faults]
    if len(set(ids)) != len(ids):
        raise RegisterError("an id appears twice")
    game = [f for f in faults if f["kind"] == "game"]
    per = {}
    for f in game:
        if f["status"] == "fixed":
            k = f["fixed_in"] or "not recorded"
            per[k] = per.get(k, 0) + 1
    releases = sorted((k for k in per if k != "not recorded"), key=version_key)
    if "not recorded" in per:
        releases.append("not recorded")
    dates = [f["found"] for f in faults if f["found"]] + [s["date"] for s in sweeps if s.get("date")]
    return {"updated": max(dates) if dates else "",
            "totals": {"found": len(game), "fixed": sum(f["status"] == "fixed" for f in game),
                       "open": sum(f["status"] == "open" for f in game),
                       "turbo_only": sum(f["status"] == "turbo only" for f in game),
                       "test_tool": len(faults) - len(game)},
            "fixed_per_release": [{"release": k, "fixed": per[k]} for k in releases],
            "faults": faults, "sweeps": sweeps}


# ---------------------------------------------------------------------------------------------------------- page

def e(t):
    return html.escape(str(t), quote=True)


def long_date(iso):
    if not iso:
        return "date not recorded"
    y, m, d = (int(p) for p in iso.split("-"))
    return f"{d} {MONTHS[m - 1]} {y}"


def issue_links(f):
    return " ".join(f'<a href="{ISSUES}{n}">#{n}</a>' for n in f["issues"])


def chart(data):
    rows = data["fixed_per_release"]
    if not rows:
        return '<p class="note">No fault is fixed yet.</p>'
    top = max(r["fixed"] for r in rows)
    out = ['<ol class="chart" aria-label="Faults fixed in each release">']
    for r in rows:
        label = "Release not recorded" if r["release"] == "not recorded" else r["release"]
        width = max(2.0, 100.0 * r["fixed"] / top)
        out.append(f'<li><span class="rel">{e(label)}</span><span class="track"><span class="fill" '
                   f'style="width:{width:.1f}%"></span></span><b>{r["fixed"]}</b></li>')
    out.append("</ol>")
    return "\n".join(out)


def open_list(data):
    rows = [f for f in data["faults"] if f["status"] != "fixed" and f["kind"] == "game"]
    if not rows:
        return '<p class="note">No fault is open.</p>'
    out = ['<ul class="open">']
    for f in sorted(rows, key=lambda f: (f["found"] or "9999", f["id"]), reverse=True):
        meta = [f["id"], f"found {long_date(f['found'])}" if f["found"] else "date not recorded"]
        if f["version"]:
            meta.append(f"in {f['version']}")
        if f["status"] == "turbo only":
            meta.append("turbo only")
        links = issue_links(f)
        out.append(f'<li><p>{e(f["summary"])}</p><p class="meta">{e(", ".join(meta))}'
                   f'{" &middot; " + links if links else ""}</p></li>')
    out.append("</ul>")
    return "\n".join(out)


def sweep_panel(s):
    kind = "Turbo sweep" if s["kind"] == "turbo" else "Full-detail sweep"
    span = f"start years {s['first']} to {s['last']}" if s["first"] != s["last"] else f"start year {s['first']}"
    faults = s["boxes"] + s["checks"]
    found = ("No error box and no failed check." if not faults else
             f"{s['boxes']} error {'box' if s['boxes'] == 1 else 'boxes'} and {s['checks']} failed "
             f"{'check' if s['checks'] == 1 else 'checks'}.")
    k = s.get("known_check_faults") or 0
    if k:
        found += (f" {k} {'report' if k == 1 else 'reports'} of a known fault in a test check "
                  f"{'does' if k == 1 else 'do'} not count.")
    tiles = []
    for y in s["years"]:
        n = (y.get("boxes") or 0) + (y.get("checks") or 0)
        word = "pass" if y["result"] == "pass" else "fail"
        tip = f"{y.get('season') or y['start']}: {word}" + (f", {n} found" if n else "")
        tiles.append(f'<li class="{word}" title="{e(tip)}"><b>{y["start"]}</b><span>{word}</span></li>')
    return (f'<div class="panel sweep"><h3 class="sub">{kind}</h3>'
            f'<p class="sweep-line">{e(long_date(s["date"]))}, {e(span)}. {s["passed"]} passed, {s["failed"]} failed. '
            f'{e(found)}</p><ul class="years">{"".join(tiles)}</ul></div>')


def fault_rows(data):
    out = []
    order = sorted((f for f in data["faults"] if f["kind"] == "game"), key=lambda f: (f["found"] or "0000", int(f["id"][1:])), reverse=True)
    for f in order:
        status = {"fixed": "Fixed", "open": "Open", "turbo only": "Turbo only"}[f["status"]]
        fixed = f["fixed_in"] or ("not recorded" if f["status"] == "fixed" else "")
        hay = " ".join([f["id"], f["summary"], f["version"], f["fixed_in"]] + [f"#{n}" for n in f["issues"]]).lower()
        out.append(
            f'<tr data-status="{e(f["status"])}" data-text="{e(hay)}">'
            f'<td class="id">{e(f["id"])}</td>'
            f'<td class="when" data-label="Found">{e(f["found"] or "not recorded")}</td>'
            f'<td class="what">{e(f["summary"])}</td>'
            f'<td class="ver" data-label="Found in">{e(f["version"] or "not recorded")}</td>'
            f'<td class="st {f["status"].replace(" ", "-")}" data-label="Status">{status}</td>'
            f'<td class="ver" data-label="Fixed in">{e(fixed) or "&nbsp;"}</td>'
            f'<td class="iss" data-label="Issue">{issue_links(f) or "&nbsp;"}</td></tr>')
    return "\n".join(out)


def tool_list(data):
    rows = [f for f in data["faults"] if f["kind"] == "test tool"]
    if not rows:
        return ""
    items = []
    for f in sorted(rows, key=lambda f: int(f["id"][1:])):
        state = f"fixed in {f['fixed_in']}" if f["status"] == "fixed" and f["fixed_in"] else f["status"]
        items.append(f'<li><p>{e(f["summary"])}</p><p class="meta">{e(f["id"])}, {e(state)}</p></li>')
    return f"""
<section class="screen" id="tools" aria-labelledby="tools-title">
  <div class="inner">
    <h2 class="bar" id="tools-title">Faults in the <em>test tools</em></h2>
    <div class="panel"><p class="note tool-note">These were faults of our own test checks and reports. The game was right, so they are not in the counts above.</p>
      <ul class="open tool">{"".join(items)}</ul></div>
  </div>
</section>"""


def page(data):
    t = data["totals"]
    sweeps = "".join(sweep_panel(s) for s in data["sweeps"])
    sweep_section = "" if not sweeps else f"""
<section class="screen" id="tests" aria-labelledby="tests-title">
  <div class="inner">
    <h2 class="bar" id="tests-title">Last <em>test runs</em></h2>
    <div class="sweeps">{sweeps}</div>
  </div>
</section>"""
    turbo = f'<div><b>{t["turbo_only"]}</b><span>turbo only</span></div>' if t["turbo_only"] else ""
    return TEMPLATE.format(
        updated=e(long_date(data["updated"])), found=t["found"], fixed=t["fixed"], open=t["open"], turbo=turbo,
        stats_cols=4 if t["turbo_only"] else 3, chart=chart(data), open_list=open_list(data),
        sweep_section=sweep_section, rows=fault_rows(data), issues=ISSUES, tool_section=tool_list(data))


TEMPLATE = """<!doctype html>
<html lang="en-GB">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Fault tracker | CM 01/02 Bosman Edition</title>
<meta name="description" content="Every fault found in CM 01/02 Bosman Edition, the release that fixed it, and the result of the last test runs.">
<meta name="color-scheme" content="dark">
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link href="https://fonts.googleapis.com/css2?family=Orbitron:wght@900&family=TikTok+Sans:wdth,wght@75..150,300..900&display=swap" rel="stylesheet">
<!-- Made by tools/site/make_dashboard.py from docs/faults/faults.tsv and site/sweeps.json. Do not edit by hand. -->
<style>
:root {{
  color-scheme: dark;
  --bg: #0f0b0c; --ink: #eeeeec; --muted: #cfc4b6; --accent: #f5c400; --accent-ink: #191200;
  --red: #c8141b; --red-deep: #6e0a0e; --edge: #2433b8; --pass: #2fae4f; --fail: #e0464c;
  --step-small: clamp(0.8125rem, 0.79rem + 0.1vw, 0.875rem);
  --step-body: clamp(1.0625rem, 1rem + 0.25vw, 1.1875rem);
  --step-lead: clamp(1.25rem, 1.1rem + 0.7vw, 1.625rem);
  --margin: clamp(16px, 2vw, 32px);
}}
*, *::before, *::after {{ box-sizing: border-box; }}
html {{ -webkit-text-size-adjust: 100%; }}
body {{ margin: 0; background: var(--bg); color: var(--ink); font-family: "TikTok Sans", system-ui, sans-serif;
  font-size: var(--step-body); line-height: 1.45; overflow-x: hidden; }}
a {{ color: var(--accent); }}
:focus-visible {{ outline: 3px solid var(--accent); outline-offset: 3px; }}
.top {{ background: var(--red-deep); padding: 16px var(--margin); display: flex; justify-content: space-between; align-items: center; gap: 16px; }}
.top a {{ color: var(--ink); text-decoration: none; font-size: 1rem; }}
.top .mark {{ font-weight: 800; font-stretch: 125%; text-transform: uppercase; }}
.top a:hover {{ color: var(--accent); }}
.screen {{ background: #0c1033; padding: clamp(56px, 7vw, 96px) var(--margin); }}
.screen:nth-of-type(even) {{ background: #0a0d2a; }}
.inner {{ max-width: 1120px; margin: 0 auto; }}
.bar {{ background: var(--red); padding: 18px 24px; margin: 0 0 40px; text-align: center;
  font-family: "Orbitron", sans-serif; font-weight: 900; text-transform: uppercase; letter-spacing: .04em;
  font-size: clamp(1.5rem, 3.2vw, 2.75rem); line-height: 1.1; color: #fff;
  -webkit-text-stroke: 1.5px #2a0508; paint-order: stroke fill; text-shadow: 0 4px 0 rgba(0,0,0,.45); }}
h1.bar {{ margin-bottom: 28px; }}
.bar em {{ font-style: italic; color: var(--accent); }}
.lead {{ font-size: var(--step-lead); line-height: 1.35; margin: 0 auto 40px; max-width: 46ch; text-align: center; }}
.panel {{ background: rgba(120,120,128,.28); border: 2px solid var(--edge); padding: 28px; min-width: 0; }}
.sub {{ font-family: "Orbitron", sans-serif; font-weight: 900; color: var(--accent); text-transform: uppercase;
  letter-spacing: .03em; font-size: 1.25rem; margin: 0 0 18px; }}
.note {{ margin: 0; color: var(--muted); }}
.stats {{ display: grid; grid-template-columns: repeat({stats_cols}, minmax(0, 1fr)); gap: 16px; margin: 0 0 16px; }}
.stats div {{ border-left: 4px solid var(--accent); padding: 4px 0 4px 16px; }}
.stats b {{ display: block; font-family: "Orbitron", sans-serif; font-weight: 900; color: #fff;
  font-size: clamp(2.25rem, 1.5rem + 3vw, 4rem); line-height: 1.05; }}
.stats span {{ color: var(--muted); font-size: 1.0625rem; }}
.updated {{ color: var(--muted); font-size: var(--step-small); margin: 0; }}
.two {{ display: grid; grid-template-columns: minmax(0, 1fr) minmax(0, 1fr); gap: 32px; align-items: start; }}
.chart {{ list-style: none; margin: 0; padding: 0; display: grid; gap: 8px; }}
.chart li {{ display: grid; grid-template-columns: 5.5em minmax(0, 1fr) 2.4em; gap: 12px; align-items: center; font-size: 1rem; }}
.chart .rel {{ font-variant-numeric: tabular-nums; color: var(--muted); }}
.chart li:last-child .rel {{ font-size: .8125rem; line-height: 1.15; }}
.chart .track {{ height: 18px; background: rgba(255,255,255,.06); }}
.chart .fill {{ display: block; height: 100%; background: var(--accent); }}
.chart b {{ text-align: right; font-variant-numeric: tabular-nums; }}
.open {{ list-style: none; margin: 0; padding: 0; display: grid; gap: 16px; }}
.open li {{ padding-left: 1.4em; position: relative; }}
.open li::before {{ content: ""; position: absolute; left: 0; top: .5em; width: .55em; height: .55em; background: var(--fail); }}
.open p {{ margin: 0; font-size: 1.0625rem; line-height: 1.45; }}
.tool-note {{ margin: 0 0 18px; }}
.open.tool li::before {{ background: #7a7a86; }}
.open .meta {{ color: var(--muted); font-size: .9375rem; margin-top: 2px; }}
.sweeps {{ display: grid; gap: 24px; }}
.sweep-line {{ margin: 0 0 18px; font-size: 1.125rem; }}
.years {{ list-style: none; margin: 0; padding: 0; display: grid; grid-template-columns: repeat(auto-fill, minmax(68px, 1fr)); gap: 8px; }}
.years li {{ border: 2px solid var(--pass); padding: 6px 8px; text-align: center; line-height: 1.2; }}
.years b {{ display: block; font-family: "Orbitron", sans-serif; font-weight: 900; font-size: .9375rem; }}
.years span {{ font-size: .8125rem; text-transform: uppercase; letter-spacing: .04em; color: var(--pass); font-weight: 700; }}
.years li.fail {{ border-color: var(--fail); background: rgba(224,70,76,.14); }}
.years li.fail span {{ color: #ff8a8f; }}
.how p {{ margin: 0 0 14px; font-size: 1.125rem; line-height: 1.5; max-width: 72ch; }}
.how p:last-child {{ margin-bottom: 0; }}
.how h3 {{ font-size: 1.125rem; margin: 22px 0 6px; color: var(--accent); }}
.how h3:first-child {{ margin-top: 0; }}
.tools {{ display: flex; flex-wrap: wrap; gap: 12px; align-items: center; margin: 0 0 20px; }}
.tools input {{ flex: 1 1 240px; min-width: 0; font: inherit; font-size: 1rem; color: var(--ink); background: #0c1033;
  border: 2px solid var(--edge); padding: 10px 12px; border-radius: 0; }}
.tools button {{ font: inherit; font-size: .9375rem; font-weight: 700; color: var(--ink); background: transparent;
  border: 2px solid var(--edge); padding: 9px 14px; cursor: pointer; }}
.tools button[aria-pressed="true"] {{ background: var(--accent); color: var(--accent-ink); border-color: var(--accent); }}
.count {{ color: var(--muted); font-size: .9375rem; margin: 0 0 12px; }}
table {{ width: 100%; border-collapse: collapse; font-size: .9375rem; }}
th {{ text-align: left; font-weight: 700; color: var(--accent); padding: 8px 10px; border-bottom: 2px solid var(--edge); white-space: nowrap; }}
td {{ padding: 10px; border-bottom: 1px solid rgba(255,255,255,.1); vertical-align: top; }}
td.id, td.when, td.ver {{ white-space: nowrap; font-variant-numeric: tabular-nums; }}
td.id {{ font-weight: 700; }}
td.st {{ font-weight: 700; white-space: nowrap; }}
td.st.fixed {{ color: var(--pass); }}
td.st.open {{ color: #ff8a8f; }}
td.st.turbo-only {{ color: var(--muted); }}
.foot {{ background: var(--red-deep); padding: 40px var(--margin); font-size: var(--step-small); }}
.foot .inner {{ display: flex; flex-wrap: wrap; gap: 12px 32px; justify-content: space-between; }}
.foot p {{ margin: 0; max-width: 62ch; }}
.foot a {{ color: var(--ink); }}
@media (max-width: 760px) {{
  .screen {{ padding: 48px 16px; }}
  .top {{ padding: 14px 16px; }}
  .top .long {{ display: none; }}
  .bar {{ padding: 14px 12px; margin-bottom: 28px; }}
  .panel {{ padding: 20px; }}
  .two {{ grid-template-columns: 1fr; gap: 20px; }}
  .stats {{ grid-template-columns: repeat({stats_cols}, minmax(0, 1fr)); gap: 10px; }}
  .stats div {{ padding-left: 10px; border-left-width: 3px; }}
  .stats span {{ font-size: .9375rem; }}
  .chart li {{ grid-template-columns: 4.6em minmax(0, 1fr) 2.2em; gap: 8px; }}
  thead {{ display: none; }}
  table, tbody, tr, td {{ display: block; }}
  tr {{ border-bottom: 1px solid rgba(255,255,255,.14); padding: 12px 0; display: flex; flex-wrap: wrap; gap: 2px 14px; }}
  tr[hidden] {{ display: none; }}
  td {{ border: 0; padding: 0; }}
  td.id {{ order: 0; }}
  td.st {{ order: 1; margin-left: auto; }}
  td.what {{ order: 2; flex-basis: 100%; font-size: 1rem; padding: 4px 0 6px; }}
  td.when {{ order: 3; }}
  td.ver {{ order: 4; }}
  td.iss {{ order: 5; }}
  td.when, td.ver, td.iss {{ color: var(--muted); font-size: .875rem; }}
  td.when[data-label]::before, td.ver[data-label]::before {{ content: attr(data-label) " "; }}
  td.iss:empty, td.iss:not(:has(a)) {{ display: none; }}
}}
</style>
</head>
<body>
<header class="top">
  <a class="mark" href="index.html">CM 01/02<span class="long"> Bosman Edition</span></a>
  <a href="index.html">Back to the main page</a>
</header>
<main>
<section class="screen" aria-labelledby="title">
  <div class="inner">
    <h1 class="bar" id="title">Fault <em>tracker</em></h1>
    <p class="lead">Every fault we know of in the Bosman Edition, from the first release on, and the release that fixed it.</p>
    <div class="stats">
      <div><b>{found}</b><span>faults found</span></div>
      <div><b>{fixed}</b><span>fixed</span></div>
      <div><b>{open}</b><span>open</span></div>{turbo}
    </div>
    <p class="updated">Last change to the list: {updated}.</p>
  </div>
</section>

<section class="screen" id="releases" aria-labelledby="releases-title">
  <div class="inner">
    <h2 class="bar" id="releases-title">Fixed in each <em>release</em></h2>
    <div class="two">
      <div class="panel"><h3 class="sub">Faults fixed</h3>
{chart}
      </div>
      <div class="panel"><h3 class="sub">Open faults</h3>
{open_list}
      </div>
    </div>
  </div>
</section>
{sweep_section}

<section class="screen" id="how" aria-labelledby="how-title">
  <div class="inner">
    <h2 class="bar" id="how-title">How we <em>test</em></h2>
    <div class="panel how">
      <h3>The fault register</h3>
      <p>Each fault gets one row in a list in the source code. The row records the error box or the wrong result, the bad data behind it, the fix and the test that guards the fix. This page is made from that list.</p>
      <h3>Turbo sweeps</h3>
      <p>Each night a turbo sweep plays one season from every start year from 2001 to 2026, with many games at once. The test turbo gives the computer clubs less transfer work, so a sweep is fast. A box that comes only with the turbo on is marked turbo only.</p>
      <h3>Full-detail sweeps</h3>
      <p>A full-detail sweep plays the same seasons with the turbo off. That is the game as you play it, so each box it finds is a real fault.</p>
      <h3>Daily checks</h3>
      <p>During a sweep the game checks its own data on each game day, for example for a player listed twice in one squad. A failed check names the bad data on the day it goes wrong, often weeks before the game would show an error box.</p>
      <h3>Truth audits</h3>
      <p>The audits compare the game at the start of each season with real records: the clubs in each division, the size of each league, the ages of the players and the past winners of each competition.</p>
    </div>
  </div>
</section>

<section class="screen" id="all" aria-labelledby="all-title">
  <div class="inner">
    <h2 class="bar" id="all-title">All <em>faults</em></h2>
    <div class="tools" data-tools hidden>
      <input type="search" placeholder="Search, for example Cup or #157" aria-label="Search the faults" data-q>
      <button type="button" data-f="all" aria-pressed="true">All</button>
      <button type="button" data-f="fixed" aria-pressed="false">Fixed</button>
      <button type="button" data-f="open" aria-pressed="false">Open</button>
    </div>
    <p class="count" data-count aria-live="polite"></p>
    <table>
      <thead><tr><th scope="col">Id</th><th scope="col">Found</th><th scope="col">What happened</th><th scope="col">Found in</th><th scope="col">Status</th><th scope="col">Fixed in</th><th scope="col">Issue</th></tr></thead>
      <tbody data-rows>
{rows}
      </tbody>
    </table>
  </div>
</section>
{tool_section}
</main>

<footer class="foot">
  <div class="inner">
    <p>Found a fault that is not on this list? <a href="{issues}new">Open an issue on GitHub</a>. Say which computer you use and what you clicked before the problem.</p>
    <p><a href="index.html">CM 01/02 Bosman Edition</a> is an unofficial fan project.</p>
  </div>
</footer>
<script>
(function () {{
  var tools = document.querySelector('[data-tools]'), q = document.querySelector('[data-q]');
  var rows = Array.prototype.slice.call(document.querySelectorAll('[data-rows] tr'));
  var count = document.querySelector('[data-count]'), filter = 'all';
  tools.hidden = false;
  function show() {{
    var words = q.value.toLowerCase().split(/\\s+/).filter(Boolean), n = 0;
    rows.forEach(function (r) {{
      var st = r.getAttribute('data-status'), text = r.getAttribute('data-text');
      var ok = (filter === 'all' || (filter === 'open' ? st !== 'fixed' : st === filter)) &&
        words.every(function (w) {{ return text.indexOf(w) >= 0; }});
      r.hidden = !ok; if (ok) n++;
    }});
    count.textContent = n === rows.length ? rows.length + ' faults' : n + ' of ' + rows.length + ' faults';
  }}
  tools.addEventListener('click', function (ev) {{
    var b = ev.target.closest('button'); if (!b) return;
    filter = b.getAttribute('data-f');
    tools.querySelectorAll('button').forEach(function (x) {{ x.setAttribute('aria-pressed', String(x === b)); }});
    show();
  }});
  q.addEventListener('input', show);
  show();
}})();
</script>
</body>
</html>
"""


def main(argv):
    reg = arg(argv, "--faults", os.path.join(REPO, "docs", "faults", "faults.tsv"))
    sweeps = arg(argv, "--sweeps", os.path.join(REPO, "site", "sweeps.json"))
    out_json = arg(argv, "--json", os.path.join(REPO, "site", "status.json"))
    out_html = arg(argv, "--html", os.path.join(REPO, "site", "status.html"))
    try:
        data = build(read_register(reg), latest_sweeps(sweeps))
    except (RegisterError, OSError) as err:
        print(f"make_dashboard: {err}", file=sys.stderr)
        return 1
    with open(out_json, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=1, sort_keys=True, ensure_ascii=False)
        f.write("\n")
    with open(out_html, "w", encoding="utf-8") as f:
        f.write(page(data))
    t = data["totals"]
    print(f"{t['found']} faults, {t['fixed']} fixed, {t['open']} open -> {out_json}, {out_html}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
