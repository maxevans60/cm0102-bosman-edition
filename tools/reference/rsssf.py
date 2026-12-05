"""Second source: the clubs of the first final table of each RSSSF season page.

Usage: python3 -I rsssf.py <repo> <out.tsv>
"""
import csv, html, os, re, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
CACHE = os.path.join(os.environ.get('REFERENCE_CACHE', '/tmp/reference-cache'), 'rsssf')
PAT = {'eng': 'tablese/eng', 'ita': 'tablesi/ital', 'spa': 'tabless/span', 'ger': 'tablesd/duit',
       'fra': 'tablesf/fran', 'hol': 'tablesn/ned', 'por': 'tablesp/port', 'sco': 'tabless/scot',
       'swe': 'tablesz/zwed', 'den': 'tablesd/den', 'bel': 'tablesb/belg', 'bra': 'tablesb/braz',
       'arg': 'tablesa/arg', 'usa': 'tablesu/usa', 'nor': 'no/'}
NATION = {'eng': 'England', 'ita': 'Italy', 'spa': 'Spain', 'ger': 'Germany', 'fra': 'France', 'hol': 'Holland',
          'por': 'Portugal', 'sco': 'Scotland', 'swe': 'Sweden', 'den': 'Denmark', 'bel': 'Belgium', 'bra': 'Brazil',
          'arg': 'Argentina', 'usa': 'United States', 'nor': 'Norway'}


def url_of(path):
    if path.startswith('no/'):
        return 'http://www.rsssf.no/' + path[3:] + '/Premier.html'
    return 'https://www.rsssf.org/' + path + '.html'


def get(path):
    os.makedirs(CACHE, exist_ok=True)
    f = os.path.join(CACHE, path.replace('/', '_') + '.html')
    if not os.path.exists(f):
        r = subprocess.run(['curl', '-s', '-L', '-A', 'Mozilla/5.0', '-o', f, '-w', '%{http_code}',
                            url_of(path)], capture_output=True, text=True)
        time.sleep(0.7)
        if r.stdout != '200':
            os.remove(f)
            return None
    raw = open(f, 'rb').read()
    try:
        t = raw.decode('utf-8')
    except UnicodeDecodeError:
        t = raw.decode('latin1')
    if '404' in t[:300] and 'Not Found' in t[:400]:
        return None
    return t


ROW = re.compile(r'^\s*(?:(\d+)\s*\.|(?:(\d+)\s+(?=[A-Za-z])))?\s*((?:\d\s*\.\s*|\d{4}\s+)?[^\s\d.\-=].*?)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+\d+\s*[-:]\s*\d+')


NOROW = re.compile(r'^(\S.*?)\s+\d+\s+\d+\s+\d+\s+\d+\s+\d+\s*-\s*\d+\s+-?\d+\*?\s*$')


def round_table(text):
    lines = re.sub(r'<[^>]*>', '', text).replace('&amp;', '&').splitlines()
    cur = []
    for ln in lines:
        m = NOROW.match(ln)
        if m:
            cur.append(m.group(1).strip())
        elif cur:
            if len(cur) >= 8:
                return [cur]
            cur = []
    return [cur] if cur else []


def tables(text):
    lines = re.sub(r'<[^>]*>', '', text).replace('&amp;', '&').splitlines()
    out, cur = [], None
    for ln in lines:
        m = ROW.match(ln)
        pos = m and (m.group(1) or m.group(2))
        if m and (pos or cur is not None):
            if cur is None or (pos and int(pos) == 1 and cur):
                cur = []
                out.append(cur)
            cur.append(html.unescape(re.sub(r'\s*\[.*$', '', m.group(3))).strip())
        elif cur is not None and ln.strip() == '':
            cur = None
    return [t for t in out if len(t) >= 4]


def main(repo, out_path):
    sys.path.insert(0, HERE)
    import build_top
    out = open(out_path, 'w')
    out.write('season\tnation\treal_season\tclubs\tclub_rsssf\tsource\n')
    for part, nation in NATION.items():
        rs = build_top.real_seasons(repo, part)
        for y in range(2001, 2027):
            for real, rname, rclubs in rs.get(y, []):
                lab = build_top.label(real)
                m = re.fullmatch(r'(\d{4})–(\d{2})', lab)
                end = int(lab[:4]) + 1 if m else int(lab[:4])
                if part in ('swe', 'bra', 'usa', 'nor') or (part == 'arg' and not m):
                    end = int(lab[:4])
                cands = [f'{end % 100:02d}', str(end)] if end < 2010 else [str(end), f'{end % 100:02d}']
                if part == 'nor':
                    cands = [str(end)]
                txt, path = None, None
                for c in cands:
                    path = PAT[part] + c
                    txt = get(path)
                    if txt:
                        break
                if not txt:
                    out.write(f'{y}\t{nation}\t{real}\t0\t\tnot found\n')
                    continue
                tbs = round_table(txt) if part == 'nor' else tables(txt)
                if part in ('usa', 'arg'):
                    clubs = []
                    for t in tbs[:6]:
                        if rclubs.isdigit() and len(clubs) >= int(rclubs):
                            break
                        for c in t:
                            if c not in clubs:
                                clubs.append(c)
                else:
                    clubs = tbs[0] if tbs else []
                for c in clubs:
                    out.write(f'{y}\t{nation}\t{real}\t{len(clubs)}\t{c}\t{url_of(path)}\n')


if __name__ == '__main__':
    main(*sys.argv[1:3])
