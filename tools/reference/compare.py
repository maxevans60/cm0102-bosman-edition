"""Join the Wikipedia lists (with database names), the RSSSF lists, the repo research lists, the rules table and the
season databases. Writes the reference table and the disagreement rows.

Usage: python3 -I compare.py <repo> <dbdir> <top_mapped.tsv> <rsssf_raw.tsv> <rules.tsv> <out_dir>
"""
import collections, csv, difflib, html, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from map_db import DB, DB_LABEL, DBNAT, db_file, key, plain

TOPDB = {'England': 'English Premier Division', 'Italy': 'Italian Serie A', 'Spain': 'Spanish First Division',
         'Germany': 'German First Division', 'France': 'French First Division', 'Holland': 'Dutch Premier Division',
         'Portugal': 'Portuguese Premier League', 'Scotland': 'Scottish Premier Division',
         'Sweden': 'Swedish Premier Division', 'Norway': 'Norwegian Premier Division',
         'Denmark': 'Danish Premier Division', 'Belgium': 'Belgian First Division',
         'Brazil': 'Brazilian National First Division', 'Argentina': 'Argentine Premier Division',
         'United States': 'American Major League'}
PART = {'England': 'eng', 'Italy': 'ita', 'Spain': 'spa', 'Germany': 'ger', 'France': 'fra', 'Holland': 'hol-bel',
        'Belgium': 'hol-bel', 'Portugal': 'por', 'Scotland': 'sco', 'Sweden': 'den-swe', 'Denmark': 'den-swe',
        'Norway': 'nor-fin', 'Brazil': 'bra', 'Argentina': 'arg-usa', 'United States': 'arg-usa'}
TOPLABEL = {'England': [r'^Premier League$'], 'Italy': [r'^Serie A$'], 'Spain': [r'^La Liga$'],
            'Germany': [r'^Bundesliga$'], 'France': [r'^Ligue 1$', r'^Division 1$'], 'Holland': [r'^Eredivisie$'],
            'Belgium': [r'^Belgian First Division$', r'^Belgian First Division A$', r'^Belgian Pro League$'],
            'Portugal': [r'^Primeira Liga$'], 'Scotland': [r'^Scottish Premier League$', r'^Scottish Premiership$'],
            'Sweden': [r'^Allsvenskan$'], 'Norway': [r'^Tippeligaen$', r'^Eliteserien$'],
            'Denmark': [r'^Danish Superliga$'], 'Brazil': [r'^Série A( \(\d{4}\))?$'],
            'Argentina': [r'^Primera División$'], 'United States': [r'^Major League Soccer$']}


EQUIV = [
    ('gimnasia y esgrima lp', 'gimnasia la plata'), ('huracan ta', 'huracan tres arroyos'),
    ('central cordoba sde', 'atletico central cordoba soc civil'), ('la louviere', 'louvieroise'),
    ('la louviere', 'raa louvieroise'), ('la louviere', 'aa louvieroise'), ('lommel', 'kfc lommelse sk'),
    ('oh leuven', 'oud heverlee leuven'), ('union sg', 'union saint gilloise'), ('union sg', 'r union saint gilloise'),
    ('standard liege', 'r standard liege'), ('rwd molenbeek', 'racing white daring molenbeek'),
    ('atletico mineiro', 'atletico mg'), ('atletico paranaense', 'atletico pr'), ('athletico paranaense', 'athletico pr'),
    ('atletico goianiense', 'atletico go'), ('america mineiro', 'america mg'), ('aalborg bk', 'aab'), ('aalborg', 'aab'),
    ('odense bk', 'ob'), ('odense', 'ob'), ('aarhus gf', 'agf'), ('aarhus', 'agf'), ('copenhagen', 'kobenhavn'),
    ('lyon', 'olympique lyonnais'), ('rennes', 'stade rennais'), ('brest', 'stade brestois'),
    ('1860 munich', 'tsv 1860 munchen'), ('ham kam', 'hamarkameratene'), ('hamkam', 'hamarkameratene'),
    ('b sad', 'os belenenses'), ('inverness caledonian thistle', 'inverness caled th'), ('inter milan', 'internazionale'),
    ('kortrijk', 'kv kortrijk'), ('san martin sj', 'san martin sociedad civil'), ('nec nijmegen', 'nec nijmegen'),
]


def clean(s):
    s = html.unescape(s).replace('ĳ', 'ij')
    return re.sub(r'\s*\((?:[^)]*)\)\s*$', '', s) if not re.search(r'\((lp|ta|sdE|SdE|SJ|sj)\)', s) else s


def score(a, b):
    pa, pb = plain(clean(a)).split(), plain(clean(b)).split()
    pa, pb = ' '.join(pa), ' '.join(pb)
    if pa == pb:
        return 1.01
    sa, sb = f' {pa} ', f' {pb} '
    for x, y in EQUIV:
        if (f' {x} ' in sa and f' {y} ' in sb) or (f' {y} ' in sa and f' {x} ' in sb):
            return 1.0
    ka, kb = key(clean(a)), key(clean(b))
    if not ka or not kb:
        return 1.0 if pa == pb else 0.0
    if ka == kb:
        return 1.0
    r = difflib.SequenceMatcher(None, ka, kb).ratio()
    ta, tb = set(ka.split()), set(kb.split())
    if ta <= tb or tb <= ta:
        r = max(r, 0.85 - 0.01 * len(ta ^ tb))
    return r


def same(a, b):
    return score(a, b) >= 0.8


def pair(xs, ys):
    """Match two name lists by best score first. Returns (only_in_xs, only_in_ys)."""
    cands = sorted(((score(x, y), i, j) for i, x in enumerate(xs) for j, y in enumerate(ys)), reverse=True)
    ux, uy = set(), set()
    for sc, i, j in cands:
        if sc < 0.8:
            break
        if i in ux or j in uy:
            continue
        ux.add(i)
        uy.add(j)
    return [x for i, x in enumerate(xs) if i not in ux], [y for j, y in enumerate(ys) if j not in uy]


def main(repo, dbdir, mapped, rsssf_path, rules_path, outdir):
    wiki = collections.OrderedDict()
    for r in csv.DictReader(open(mapped), delimiter='\t'):
        wiki.setdefault((int(r['season']), r['nation'], r['real_season']), []).append(r)
    rs = collections.defaultdict(list)
    rs_src = {}
    for r in csv.DictReader(open(rsssf_path), delimiter='\t'):
        if r['club_rsssf']:
            rs[(int(r['season']), r['nation'], r['real_season'])].append(r['club_rsssf'])
            rs_src[(int(r['season']), r['nation'], r['real_season'])] = r['source']
    rules = {}
    for i, line in enumerate(open(rules_path)):
        if i == 0:
            continue
        if i == 1:
            cols = line.rstrip('\n').split('\t')
            continue
        r = dict(zip(cols, line.rstrip('\n').split('\t')))
        if r['tier'] == '1' and r['season'].isdigit():
            rules.setdefault((int(r['season']), r['nation']), []).append(r)
    # research lists of the top division
    lists = collections.defaultdict(list)
    for nation, part in PART.items():
        for r in csv.DictReader(open(os.path.join(repo, 'docs/research/rules-0.6.0', part + '-clubs.tsv')), delimiter='\t'):
            if any(re.match(p, r['division']) for p in TOPLABEL[nation]):
                y = int(r['season'][:4])
                if nation in ('Holland', 'Belgium') and r['division'] == 'Eredivisie' and nation == 'Belgium':
                    continue
                if nation == 'Holland' and r['division'] != 'Eredivisie':
                    continue
                if nation == 'Belgium' and r['division'] == 'Eredivisie':
                    continue
                if nation == 'Sweden' and r['division'] != 'Allsvenskan':
                    continue
                if nation == 'Denmark' and r['division'] != 'Danish Superliga':
                    continue
                if nation == 'Argentina' and r['division'] != 'Primera División':
                    continue
                if nation == 'United States' and r['division'] != 'Major League Soccer':
                    continue
                if nation == 'Brazil' and r['division'].startswith('Série A (') and r['division'] != f"Série A ({y + 1})":
                    pass
                lists[(y, nation)].append(r)
    dbtop = {}

    def db_top(y, nation):
        k = (y, nation)
        if k not in dbtop:
            p = db_file(dbdir, y)
            dbtop[k] = [r for r in csv.DictReader(open(p, encoding='utf-8', errors='replace'), delimiter='\t')
                        if r['division'] == TOPDB[nation]]
        return dbtop[k]

    ref = open(os.path.join(outdir, 'top_divisions.tsv'), 'w')
    ref.write('season\treal_season\tnation\tdivision\tclubs\tclub\tdb\tdb_club_id\tdb_club\tdb_match\tsecond_source\tsource\tsource2\n')
    dis = open(os.path.join(outdir, 'disagreements.tsv'), 'w')
    dis.write('season\tnation\tkind\tdetail\n')
    summ = open(os.path.join(outdir, 'start_audit.tsv'), 'w')
    summ.write('season\tnation\tref_clubs\trules_clubs\tlist_clubs\tdb\tdb_clubs\tgame_source\tmissing_in_game\textra_in_game\n')
    for (y, nation, real), rows in wiki.items():
        names = [r['club_wiki'] for r in rows]
        rsn = rs.get((y, nation, real), [])
        if rsn and len(rsn) < 0.8 * len(rows):
            dis.write(f'{y}\t{nation}\trsssf table incomplete\tRSSSF page holds {len(rsn)} clubs in its first table (season under way or a format the parser does not read); no second source\n')
            rsn = []
        if rsn:
            o1, o2 = pair(names, rsn)
            agree = not o1 and not o2
            if not agree:
                dis.write(f'{y}\t{nation}\twikipedia vs rsssf\tWikipedia only: {", ".join(o1) or "-"}; RSSSF only: {", ".join(o2) or "-"} ({len(names)} v {len(rsn)})\n')
        for r in rows:
            if rsn:
                ok = any(same(r['club_wiki'], x) for x in rsn)
                ss = 'agree' if ok else 'disagree'
            else:
                ss = 'no second source'
            ref.write('\t'.join([str(y), r['real_season'], nation, r['division'], str(len(rows)), r['club_wiki'],
                                 r['db'], r['db_club_id'], r['db_club'], r['match'], ss, r['source'],
                                 rs_src.get((y, nation, real), '') if rsn else '']) + '\n')
        # rules count
        rr = [x for x in rules.get((y, nation), []) if x['comp_file'] != 'new' and x['real_season'] == real]
        rc = ';'.join(x['clubs'] for x in rr)
        if rc and rc.isdigit() and int(rc) != len(rows):
            dis.write(f'{y}\t{nation}\trules table count\trules table {rc}, reference {len(rows)}\n')
        # research list
        li = lists.get((y, nation), [])
        ref_ids = {r['db_club_id'] for r in rows if r['db_club_id']}
        if li:
            o1, o2 = pair(names, [x['club'] for x in li])
            if o1 or o2:
                dis.write(f'{y}\t{nation}\tresearch club list\treference only: {", ".join(o1) or "-"}; list only: {", ".join(o2) or "-"} ({len(rows)} v {len(li)})\n')
            lid = [x['db_club_id'] for x in li]
            for x in li:
                if x['db_club_id'] and ref_ids and x['db_club_id'] not in ref_ids and any(same(x['club'], n) for n in names):
                    dis.write(f'{y}\t{nation}\tresearch list record id\t{x["club"]}: list id {x["db_club_id"]} ({x["db_club"]}), reference match {next((r["db_club_id"] + " (" + r["db_club"] + ")" for r in rows if same(x["club"], r["club_wiki"])), "-")}\n')
        # database
        dt = db_top(y, nation)
        dbn = [d['club'] for d in dt]
        if li:
            src = 'research list'
            game_ids = {x['db_club_id'] for x in li if x['db_club_id']}
        else:
            src = 'database'
            game_ids = {d['club_id'] for d in dt}
        miss = [r['club_wiki'] + (' [no record]' if not r['db_club_id'] else '') for r in rows if r['db_club_id'] not in game_ids]
        extra_ids = game_ids - ref_ids
        idname = {d['club_id']: d['club'] for d in dt}
        idname.update({x['db_club_id']: x['db_club'] for x in li})
        extra = [idname.get(i, i) for i in sorted(extra_ids)]
        summ.write(f'{y}\t{nation}\t{len(rows)}\t{rc}\t{len(li)}\t{DB_LABEL[y]}\t{len(dt)}\t{src}\t{"; ".join(miss)}\t{"; ".join(extra)}\n')
    for (y, nation, real) in rs:
        if (y, nation, real) not in wiki:
            dis.write(f'{y}\t{nation}\tno wikipedia list\tRSSSF holds {len(rs[(y, nation, real)])} clubs\n')


if __name__ == '__main__':
    main(*sys.argv[1:7])
