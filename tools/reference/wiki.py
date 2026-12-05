"""Fetch an en.wikipedia page (parsed HTML) with a cache, and pull the clubs of its league table(s).

Usage as a module: fetch(title) -> (resolved_title, html) or None; standings(html) -> list of tables,
each a list of (display_name, link_title).
"""
import html as htmlmod, json, os, re, subprocess, time, urllib.parse
from html.parser import HTMLParser

CACHE = os.path.join(os.environ.get('REFERENCE_CACHE', '/tmp/reference-cache'), 'wikipedia')


def fetch(title):
    os.makedirs(CACHE, exist_ok=True)
    key = re.sub(r'[^A-Za-z0-9]+', '_', title)
    path = os.path.join(CACHE, key + '.html')
    miss = path + '.missing'
    if os.path.exists(miss):
        return None
    if not os.path.exists(path):
        url = 'https://en.wikipedia.org/wiki/' + urllib.parse.quote(title.replace(' ', '_'))
        for attempt in range(5):
            r = subprocess.run(['curl', '-s', '-A', 'Mozilla/5.0', '-o', path, '-w', '%{http_code}', url],
                               capture_output=True, text=True)
            if r.stdout in ('200', '404'):
                break
            time.sleep(15 * (attempt + 1))
        time.sleep(0.5)
        if r.stdout != '200':
            if os.path.exists(path):
                os.remove(path)
            if r.stdout == '404':
                open(miss, 'w').close()
            return None
    text = open(path, encoding='utf-8', errors='replace').read()
    m = re.search(r'<link rel="canonical" href="https://en.wikipedia.org/wiki/([^"]+)"', text)
    resolved = urllib.parse.unquote(m.group(1)).replace('_', ' ') if m else title
    return resolved, text


class Tables(HTMLParser):
    """Collect every table: rows of cells; each cell keeps its text and its links (title, text)."""

    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.stack = []      # open tables
        self.done = []
        self.heading = ''
        self.in_h = False
        self.htext = ''

    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if tag in ('h2', 'h3', 'h4'):
            self.in_h = True
            self.htext = ''
        if tag == 'table':
            self.stack.append({'cls': a.get('class', ''), 'rows': [], 'heading': self.heading, 'row': None, 'cell': None})
        if not self.stack:
            return
        t = self.stack[-1]
        if tag == 'tr':
            t['row'] = []
            t['rows'].append(t['row'])
        elif tag in ('td', 'th') and t['row'] is not None:
            t['cell'] = {'text': '', 'links': [], 'th': tag == 'th', 'style': a.get('style', '')}
            t['row'].append(t['cell'])
        elif tag == 'a' and t['cell'] is not None:
            t['cell']['links'].append([a.get('title', ''), ''])
            t['link_open'] = True
        elif tag == 's' and t['cell'] is not None:
            t['cell']['strike'] = True

    def handle_endtag(self, tag):
        if tag in ('h2', 'h3', 'h4') and self.in_h:
            self.in_h = False
            self.heading = self.htext.strip()
        if not self.stack:
            return
        t = self.stack[-1]
        if tag == 'table':
            self.done.append(self.stack.pop())
        elif tag in ('td', 'th'):
            t['cell'] = None
        elif tag == 'a':
            t['link_open'] = False

    def handle_data(self, data):
        if self.in_h:
            self.htext += data
        if not self.stack:
            return
        t = self.stack[-1]
        if t.get('cell') is not None:
            t['cell']['text'] += data
            if t.get('link_open') and t['cell']['links']:
                t['cell']['links'][-1][1] += data


def norm(s):
    return re.sub(r'\s+', ' ', s).strip()


def standings(text):
    """Return the league tables of a page: tables with Pld (or GP/P) and Pts columns and a Team or Club column."""
    p = Tables()
    p.feed(text)
    out = []
    for t in p.done:
        if 'wikitable' not in t['cls']:
            continue
        rows = t['rows']
        hdr_i = None
        for i, r in enumerate(rows[:3]):
            heads = [norm(c['text']).lower() for c in r]
            if any(h.startswith('pts') or h == 'points' for h in heads) and any(h in ('pld', 'gp', 'p', 'mp', 'played', 'pj') for h in heads):
                hdr_i = i
                break
        if hdr_i is None:
            continue
        heads = [norm(c['text']).lower() for c in rows[hdr_i]]
        team_col = None
        for j, h in enumerate(heads):
            if h.startswith('team') or h.startswith('club'):
                team_col = j
                break
        if team_col is None:
            continue
        clubs = []
        for r in rows[hdr_i + 1:]:
            if len(r) <= team_col:
                continue
            # rows can lack the Pos cell (rowspan); find the cell with a link that looks like a club
            cand = r[team_col] if len(r) == len(heads) else None
            if cand is None:
                # pick the first cell with a link whose text is not a number
                for c in r:
                    if c['links'] and not re.fullmatch(r'[\d\s.+−-]*', norm(c['text'])):
                        cand = c
                        break
            if cand is None:
                continue
            txt = norm(re.sub(r'\[[^\]]*\]', '', cand['text']))
            txt = re.sub(r'\s*\((?:C|R|P|Q|O|E|A|X|D|T|W|Y|Z|H|N|V|U|M|S|F|L|B|G|I|J|K)(?:,\s*[A-Z])*\)\s*$', '', txt).strip()
            link = ''
            for lt, ltx in cand['links']:
                if lt and not lt.startswith('Help:') and 'football club' not in lt.lower()[:0]:
                    link = lt
                    break
            if txt and not txt.lower().startswith(('source', 'rules', 'note')):
                clubs.append((txt, link))
        if len(clubs) >= 4:
            out.append({'heading': t['heading'], 'clubs': clubs})
    return out
