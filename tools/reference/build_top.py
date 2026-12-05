"""Build the top-division club lists from en.wikipedia season pages.

Usage: python3 -I build_top.py <repo> <out.tsv> <log.tsv>
The rows of extra_rows.tsv (next to this file) are added: seasons with no Wikipedia page yet, written by hand from
the sources named in their source column. The Argentine Torneo de Transicion 2014 (the second real tournament of
game season 2013) is left out: the table gives the clubs at the start of each game season.
"""
import csv, os, re, sys, urllib.parse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wiki

NATIONS = [
    ('eng', 'England', ['{s} Premier League', '{s} FA Premier League']),
    ('ita', 'Italy', ['{s} Serie A']),
    ('spa', 'Spain', ['{s} La Liga']),
    ('ger', 'Germany', ['{s} Bundesliga']),
    ('fra', 'France', ['{s} Ligue 1', '{s} French Division 1']),
    ('hol', 'Holland', ['{s} Eredivisie']),
    ('por', 'Portugal', ['{s} Primeira Liga']),
    ('sco', 'Scotland', ['{s} Scottish Premiership', '{s} Scottish Premier League']),
    ('swe', 'Sweden', ['{s} Allsvenskan']),
    ('nor', 'Norway', ['{s} Eliteserien', '{s} Tippeligaen']),
    ('den', 'Denmark', ['{s} Danish Superliga']),
    ('bel', 'Belgium', ['{s} Belgian Pro League', '{s} Belgian First Division A', '{s} Belgian First Division']),
    ('bra', 'Brazil', ['{s} Campeonato Brasileiro Série A']),
    ('arg', 'Argentina', ['{s} Argentine Primera División', '{s} Argentine Primera División season', '{s} Liga Profesional de Fútbol']),
    ('usa', 'United States', ['{s} Major League Soccer season']),
]


def real_seasons(repo, part):
    """game season start year -> list of (real label, rules name, rules clubs) of the tier-1 league rows."""
    out = {}
    path = os.path.join(repo, 'docs/research/rules-0.6.0', part + '.tsv')
    for r in csv.DictReader(open(path), delimiter='\t'):
        if r['tier'] != '1' or not r['season'][:4].isdigit():
            continue
        y = int(r['season'][:4])
        if not 2001 <= y <= 2026:
            continue
        if part == 'arg' and r['comp_file'] == 'new':
            continue
        out.setdefault(y, []).append((r['real_season'], r['name'], r['clubs']))
    return out


def label(real):
    real = real.replace('-', '–').replace('/', '–')
    m = re.fullmatch(r'(\d{4})–(\d{2,4})', real)
    if m:
        a, b = m.group(1), m.group(2)[-2:]
        return f'{a}–{b}'
    return real


def main(repo, out_path, log_path):
    out = open(out_path, 'w')
    log = open(log_path, 'w')
    out.write('season\tnation\tdivision\tclubs\tclub_wiki\tclub_link\treal_season\tsource\n')
    log.write('part\tseason\treal\ttitle\ttables\tpicked\texpected\n')
    for part, nation, pats in NATIONS:
        rs = real_seasons(repo, part)
        for y in range(2001, 2027):
            for real, rname, rclubs in rs.get(y, [('?', '?', '?')]):
                lab = label(real)
                got = None
                for p in pats:
                    t = p.format(s=lab)
                    r = wiki.fetch(t)
                    if r:
                        got = (t, r)
                        break
                if not got:
                    log.write(f'{part}\t{y}\t{real}\tNOT FOUND\t0\t0\t{rclubs}\n')
                    continue
                title, (resolved, html) = got
                tabs = wiki.standings(html)
                if part == 'usa':
                    seen = []
                    for tb in tabs:
                        if re.search(r'conference|western|eastern|standings|table', tb['heading'], re.I) and 'overall' not in tb['heading'].lower():
                            for c in tb['clubs']:
                                if c[1] not in [s[1] for s in seen]:
                                    seen.append(c)
                    clubs = seen
                else:
                    clubs = list(tabs[0]['clubs']) if tabs else []
                    want = int(rclubs) if rclubs.isdigit() else 0
                    for tb in tabs[1:]:
                        if len(clubs) >= want:
                            break
                        for c in tb['clubs']:
                            if c[1] not in [x[1] for x in clubs]:
                                clubs.append(c)
                url = 'https://en.wikipedia.org/wiki/' + urllib.parse.quote(resolved.replace(' ', '_'))
                log.write(f'{part}\t{y}\t{real}\t{resolved}\t{len(tabs)}:{"|".join(str(len(t["clubs"]))+"@"+t["heading"][:20] for t in tabs[:6])}\t{len(clubs)}\t{rclubs}\n')
                if part == 'arg' and y == 2013 and real == '2014':
                    continue
                for c in clubs:
                    out.write(f'{y}\t{nation}\t{rname}\t{len(clubs)}\t{c[0]}\t{c[1]}\t{real}\t{url}\n')


def extra(out_path):
    rows = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'extra_rows.tsv')).read().splitlines()[1:]
    with open(out_path, 'a') as out:
        for r in rows:
            out.write(r + '\n')


if __name__ == '__main__':
    main(*sys.argv[1:4])
    extra(sys.argv[2])
