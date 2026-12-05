"""league_sizes.tsv from the generated rules table, with a check of the top divisions against the reference lists.

Usage: python3 -I sizes.py <rules.tsv> <top_divisions.tsv> <out.tsv> <dis.tsv>
"""
import collections, csv, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from compare import same

NAT = {'England', 'Italy', 'Spain', 'Germany', 'France', 'Holland', 'Holland', 'Portugal', 'Scotland', 'Sweden',
       'Norway', 'Denmark', 'Belgium', 'Brazil', 'Argentina', 'United States', 'United States'}


def via(text):
    """Places decided by a play-off, from texts such as '1 direct + 1 via play-offs' or '3: last direct + two play-out losers'."""
    t = text.lower()
    m = re.search(r'(\d+)\s*(?:via|through|by)\s+(?:the\s+)?play', t)
    if m:
        return m.group(1)
    m = re.search(r'\b(one|two|three|four)\s+play-?(?:off|out)', t)
    if m:
        return str(['one', 'two', 'three', 'four'].index(m.group(1)) + 1)
    if 'play-off' in t or 'playoff' in t or 'play-out' in t:
        return 'see text'
    return '0'


def main(rules_path, top_path, out_path, dis_path):
    lines = open(rules_path).read().split('\n')
    cols = lines[1].split('\t')
    rows = [dict(zip(cols, l.split('\t'))) for l in lines[2:] if l]
    top = collections.defaultdict(list)
    for r in csv.DictReader(open(top_path), delimiter='\t'):
        top[(int(r['season']), r['nation'])].append(r['club'])
    out = open(out_path, 'w')
    dis = open(dis_path, 'w')
    out.write('season\treal_season\tnation\tcomp_file\tdivision\ttier\tclubs\tpromoted\tpromoted_playoff\trelegated\t'
              'relegated_playoff\tplayoffs\treference_clubs\tcheck\trules_id\n')
    for r in rows:
        if not r['season'].isdigit() or not 2001 <= int(r['season']) <= 2026:
            continue
        if not r['tier'].isdigit() or r['comp_file'] == 'na':
            continue
        y = int(r['season'])
        refn, check = '', ''
        if r['tier'] == '1' and (y, r['nation']) in top and r['comp_file'] != 'new':
            refn = str(len(top[(y, r['nation'])]))
            check = 'agree' if r['clubs'] == refn else ('disagree' if r['clubs'].isdigit() else 'rules not a count')
            # relegation: clubs of season y missing in y+1, against the rules places
            nxt = top.get((y + 1, r['nation']))
            if nxt is not None and r['down'].isdigit():
                gone = [c for c in top[(y, r['nation'])] if not any(same(c, n) for n in nxt)]
                came = [c for c in nxt if not any(same(c, n) for n in top[(y, r['nation'])])]
                if len(gone) != int(r['down']):
                    dis.write(f"{y}\t{r['nation']}\trelegation places v outcome\trules down {r['down']} ({r['down_text']}); "
                              f"clubs that left the top division after this season by the reference: {len(gone)} "
                              f"({', '.join(gone) or '-'}); clubs new in the next season: {len(came)} ({', '.join(came) or '-'})\n")
        out.write('\t'.join([str(y), r['real_season'], r['nation'], r['comp_file'], r['name'], r['tier'], r['clubs'],
                             r['up'], via(r['up_text']) if r['up'] not in ('na', 'not_held') else 'na', r['down'],
                             via(r['down_text']) if r['down'] not in ('na', 'not_held') else 'na',
                             r['playoffs'] if r['playoffs'] in ('na', 'none', 'unknown', 'not_held') else 'yes',
                             refn, check, r['id']]) + '\n')


if __name__ == '__main__':
    main(*sys.argv[1:5])
