"""Give each club of top_raw.tsv the name of its record in the season database of its start year.

Usage: python3 -I map_db.py <repo> <db-divisions folder> <top_raw.tsv> <out.tsv>
Match order: (1) the repo research club lists (same nation part, any season: wiki name or link -> db name, then that
name checked in the season database), (2) a normalised exact name match among the nation's clubs of the season
database, (3) a fuzzy match (difflib, ratio >= 0.8 on normalised names, or one name's tokens inside the other's),
(4) none.
"""
import csv, difflib, os, re, sys, unicodedata
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

DB = {2001: 'Original 3.9.68', 2002: 'Summer 2002', 2003: 'October 2003', 2004: 'Summer 2004',
      2005: 'September 2005', 2006: 'Summer 2006', 2007: 'November 2007', 2008: 'September 2008',
      2009: 'September 2009', 2010: 'September 2010 ODB', 2011: 'September 2011 ODB', 2012: 'September 2012',
      2013: 'Autumn 2013', 2014: 'October 2014', 2015: 'October 2015', 2016: 'October 2016', 2017: 'October 2017',
      2018: 'October 2018', 2019: 'October 2019', 2020: 'November 2020', 2021: 'October 2021',
      2022: 'October 2022', 2023: 'October 2023', 2024: 'October 2024', 2025: 'December 2025', 2026: 'October 2026'}
DB_LABEL = dict(DB)


def db_file(dbdir, year):
    """The clubs file of a season database; a folder name can carry words after the neutral name."""
    for f in sorted(os.listdir(dbdir)):
        if f.startswith(DB[year]) and f.endswith('.clubs.tsv'):
            return os.path.join(dbdir, f)
    raise SystemExit(f'no clubs file for {DB[year]} in {dbdir}')
TOPDB = {'England': 'English Premier Division', 'Italy': 'Italian Serie A', 'Spain': 'Spanish First Division', 'Germany': 'German First Division', 'France': 'French First Division', 'Holland': 'Dutch Premier Division', 'Portugal': 'Portuguese Premier League', 'Scotland': 'Scottish Premier Division', 'Sweden': 'Swedish Premier Division', 'Norway': 'Norwegian Premier Division', 'Denmark': 'Danish Premier Division', 'Belgium': 'Belgian First Division', 'Brazil': 'Brazilian National First Division', 'Argentina': 'Argentine Premier Division', 'United States': 'American Major League'}
ALIAS = {'Inter Milan': ['Internazionale', 'Inter'], 'Copenhagen': ['FC København', 'Football Club København'],
         'Brøndby': ['Brøndby IF', 'Brøndbyernes IF', 'Brøndbyernes Idrætsforening'], 'PSV Eindhoven': ['PSV'], 'Inverness Caledonian Thistle': ['Inverness C.T', 'Inverness CT'],
         'Granada': ['Granada C.F.', 'Granada CF'], 'Girona': ['F.C. Girona', 'Girona FC'], 'SønderjyskE': ['Sønderjyske Elitesport A/S', 'SønderjyskE', 'HFK Sonderjylland'],
         'Sønderjyske': ['Sønderjyske Elitesport A/S', 'SønderjyskE'], 'Seattle Sounders FC': ['Seattle Sounders'],
         'Real Salt Lake': ['Real Salt Lake City'], 'Houston Dynamo': ['Houston Dynamo FC', 'Houston'],
         'Inter Miami CF': ['Inter Miami'], 'Los Angeles FC': ['LAFC', 'Los Angeles Football Club'],
         'B-SAD': ['Belenenses SAD', 'Os Belenenses SAD'], 'FC Nordsjælland': ['Nordsjælland', 'FC Nordsjaelland', 'Farum Boldklub', 'Farum BK'], 'Grêmio Prudente': ['Grêmio Recreativo Barueri', 'Grêmio Barueri'], 'Feyenoord': ['Feyenoord Rotterdam'], 'B-SAD': ['Belenenses SAD', 'Os Belenenses SAD']}
DBNAT = {'Holland': 'Holland', 'United States': 'United States'}
PART = {'England': ['eng'], 'Italy': ['ita'], 'Spain': ['spa'], 'Germany': ['ger'], 'France': ['fra'],
        'Holland': ['hol-bel'], 'Belgium': ['hol-bel'], 'Portugal': ['por'], 'Scotland': ['sco'],
        'Sweden': ['den-swe'], 'Denmark': ['den-swe'], 'Norway': ['nor-fin'], 'Brazil': ['bra'],
        'Argentina': ['arg-usa'], 'United States': ['arg-usa']}
nat_of = {'eng': 'England', 'ita': 'Italy', 'spa': 'Spain', 'ger': 'Germany', 'fra': 'France', 'por': 'Portugal',
          'sco': 'Scotland', 'bra': 'Brazil'}


def nat_of_div(part, division):
    if part == 'hol-bel':
        return 'Holland' if division == 'Eredivisie' else 'Belgium'
    if part == 'den-swe':
        return 'Sweden' if division == 'Allsvenskan' else 'Denmark'
    if part == 'nor-fin':
        return 'Norway'
    if part == 'arg-usa':
        return 'United States' if division == 'Major League Soccer' else 'Argentina'
    return nat_of[part]


STOP = set('fc cf ac as ss us sc afc cfc bk if fk sk ik ff aif bois is club calcio de del la le football fútbol futbol '
           'futebol clube the and sv vfl vfb tsv rc sd ud cd rcd sad '
           'ssc acf bc '.split())


def plain(s):
    s = unicodedata.normalize('NFKD', s)
    s = ''.join(c for c in s if not unicodedata.combining(c)).lower()
    s = s.replace('ø', 'o').replace('æ', 'ae').replace('å', 'a').replace('ß', 'ss')
    s = re.sub(r'(?<=\b[a-z])\.(?=[a-z]\b)', '', s).replace('.', '')
    return re.sub(r'[^a-z0-9 ]+', ' ', s)


def key(s):
    return ' '.join(t for t in plain(s).split() if t not in STOP and not re.fullmatch(r'\d{4}', t))


def main(repo, dbdir, raw, out_path):
    from compare import TOPLABEL, score as cscore

    def strict(a, b):
        pa = re.findall(r'\(([^)]*)\)', a)
        pb = re.findall(r'\(([^)]*)\)', b)
        if pa != pb and (pa or pb):
            return 0.0
        return cscore(a, b)
    dbclubs = {}

    def clubs_of(year, nation):
        k = (year, nation)
        if k not in dbclubs:
            path = db_file(dbdir, year)
            rows = [r for r in csv.DictReader(open(path, encoding='utf-8', errors='replace'), delimiter='\t')
                    if r['nation'] == DBNAT.get(nation, nation)]
            dbclubs[k] = rows
        return dbclubs[k]

    research = {}   # (part, key(real)) -> set of db names
    same_season = {}
    for parts in PART.values():
        for part in parts:
            p = os.path.join(repo, 'docs/research/rules-0.6.0', part + '-clubs.tsv')
            for r in csv.DictReader(open(p), delimiter='\t'):
                if r.get('db_club'):
                    research.setdefault((part, key(r['club'])), set()).add(r['db_club'])
                if r.get('db_club') and any(re.match(t, r['division']) for n in TOPLABEL for t in TOPLABEL[n] if PART.get(n) and part in PART[n] and n == nat_of_div(part, r['division'])):
                    same_season.setdefault((nat_of_div(part, r['division']), int(r['season'][:4])), []).append(r)

    out = open(out_path, 'w')
    rows = list(csv.DictReader(open(raw), delimiter='\t'))
    out.write('\t'.join(list(rows[0].keys()) + ['db', 'db_club_id', 'db_club', 'db_division', 'match']) + '\n')
    # one-to-one assignment of each season's reference clubs to the research list of that season, best score first
    assign = {}
    groups = {}
    for r in rows:
        groups.setdefault((int(r['season']), r['nation'], r['real_season']), []).append(r)
    for (y, nat, real), rs in groups.items():
        lst = same_season.get((nat, y), [])
        cands = []
        for r in rs:
            for j, x in enumerate(lst):
                sc = max(cscore(c, x['club']) for c in [r['club_wiki'], r['club_link']] + ALIAS.get(r['club_wiki'], []) if c)
                cands.append((sc, id(r), j))
        cands.sort(reverse=True)
        used_r, used_j = set(), set()
        for sc, ri, j in cands:
            if sc < 0.8:
                break
            if ri in used_r or j in used_j:
                continue
            used_r.add(ri)
            used_j.add(j)
            assign[ri] = (lst[j], sc)
    results = []
    for r in rows:
        y, nat = int(r['season']), r['nation']
        cl = clubs_of(y, nat)
        names = {}
        for c in cl:
            names.setdefault(key(c['club']), []).append(c)
        hit, how = None, ''
        best, bs = assign.get(id(r), (None, 0.0))
        if best and bs >= 0.8 and ' or ' not in r['club_wiki']:
            byid = [c for c in cl if c['club_id'] == best['db_club_id'] and c['club'] == best['db_club']]
            byname = [c for c in cl if c['club'] == best['db_club']]
            if byid or byname:
                hit, how = (byid or byname)[0], 'research list of the season'
        cands = [r['club_wiki'], r['club_link']] + ALIAS.get(r['club_wiki'], [])
        if ' or ' in r['club_wiki']:
            cands = []
        for part in ([] if hit else PART[nat]):
            for cnd in cands:
                # Several research names can share a key ("Benfica": Sport Lisboa e Benfica and Clube Futebol
                # Benfica). Take the one in the top division of the database, else the first.
                hits = [c for dbn in research.get((part, key(cnd)), ()) for c in cl if c['club'] == dbn]
                top = [c for c in hits if c['division'] == TOPDB.get(nat)]
                if hits:
                    hit, how = (top or hits)[0], 'research list name'
                if hit:
                    break
        if not hit:
            for cnd in cands:
                if key(cnd) in names and not hit:
                    opts = names[key(cnd)]
                    top = [c for c in opts if c['division'] == TOPDB.get(nat) or (nat == 'United States' and c['division'] == 'American A-League')]
                    hit, how = (top or opts)[0], 'name'
                    break
        if not hit:
            best, score = None, 0
            for cnd in cands:
                kc = key(cnd)
                if not kc:
                    continue
                for c in cl:
                    kd = key(c['club'])
                    if not kd:
                        continue
                    sc = difflib.SequenceMatcher(None, kc, kd).ratio()
                    tc, td = set(kc.split()), set(kd.split())
                    if tc <= td:
                        sc = max(sc, 0.9 - 0.03 * len(td - tc))
                    elif td <= tc:
                        sc = max(sc, 0.7)
                    if re.search(r'\b(b|c|ii|2|primavera|academy|reserve|reserves|u\d\d|youth|jong)\b', plain(c['club'])) \
                            or c['division'] == 'Reserve':
                        if not re.search(r'\b(b|ii|jong|2)\b', plain(cnd)):
                            sc -= 0.5
                    if ('galaxy' in kd and 'galaxy' not in kc) or ('lynx' in kd and 'lynx' not in kc):
                        sc = 0
                    if c['division'] == 'none':
                        sc -= 0.3
                    if c['division'] == TOPDB.get(nat) or (nat == 'United States' and c['division'] == 'American A-League'):
                        sc += 0.05
                    elif sc < 0.95:
                        sc -= 0.1
                    if sc > score:
                        best, score = c, sc
            if best and score >= 0.8:
                hit, how = best, f'fuzzy {score:.2f}'
        results.append((r, hit, how))
    # final pass per season: a one-to-one match of reference clubs to the database's top-division clubs overrides a
    # hit outside the top division (a database can hold two records of one club, one of them in no division)
    bygrp = {}
    for i, (r, hit, how) in enumerate(results):
        bygrp.setdefault((int(r['season']), r['nation'], r['real_season']), []).append(i)
    for (y, nat, real), idx in bygrp.items():
        tops = [c for c in clubs_of(y, nat) if c['division'] == TOPDB.get(nat) or (nat == 'United States' and c['division'] == 'American A-League')]
        taken = {results[i][1]['club_id'] for i in idx if results[i][1] and results[i][1] in tops}
        cands = []
        for i in idx:
            r, hit, how = results[i]
            if hit and hit in tops:
                continue
            if ' or ' in r['club_wiki']:
                continue
            for c in tops:
                if c['club_id'] in taken:
                    continue
                sc = max(strict(n, c['club']) for n in [r['club_wiki'], r['club_link']] + ALIAS.get(r['club_wiki'], []) if n)
                cands.append((sc, i, c['club_id'], c))
        cands.sort(key=lambda t: -t[0])
        done_i, done_c = set(), set()
        for sc, i, cid, c in cands:
            if sc < 0.85 or i in done_i or cid in done_c:
                continue
            done_i.add(i)
            done_c.add(cid)
            results[i] = (results[i][0], c, 'top-division match')
    for r, hit, how in results:
        y = int(r['season'])
        vals = list(r.values())
        if hit:
            vals += [DB_LABEL[y], hit['club_id'], hit['club'], hit['division'], how]
        else:
            vals += [DB_LABEL[y], '', '', '', 'no record found']
        out.write('\t'.join(vals) + '\n')


if __name__ == '__main__':
    main(*sys.argv[1:5])
