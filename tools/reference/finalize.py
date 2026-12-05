"""Write tests/reference/top_divisions.tsv from the compared table, with the hand-checked second-source results.

Usage: python3 -I finalize.py <top_divisions.tsv in> <out.tsv>
"""
import csv, sys

ITA = 'https://www.rsssf.org/tablesi/ital2026.html'
SWE = 'https://www.rsssf.org/tablesz/zwed2026.html'
NAME_FORM = {('Argentina', 'San Martín (SJ)'), ('Argentina', 'Atlético de Rafaela'), ('Argentina', 'Atlético Rafaela'),
             ('Belgium', 'Sporting Lokeren')}
LEFT_IN_SEASON = {('Belgium', '2002', 'Lommel'), ('Belgium', '2009', 'Mouscron')}


def main(src, dst):
    rows = list(csv.DictReader(open(src), delimiter='\t'))
    cols = ['season', 'real_season', 'nation', 'division', 'clubs', 'club', 'db', 'db_club_id', 'db_club', 'db_match',
            'second_source', 'source', 'source2']
    out = open(dst, 'w')
    out.write('\t'.join(cols) + '\n')
    for r in rows:
        n, y, c = r['nation'], r['season'], r['club']
        if r['second_source'] == 'disagree':
            if (n, c) in NAME_FORM:
                r['second_source'] = 'agree'
            elif (n, y, c) in LEFT_IN_SEASON:
                r['second_source'] = 'agree'
        if n == 'Argentina' and y == '2014':
            r['second_source'], r['source2'] = 'no second source', ''
        if n == 'Italy' and y == '2026':
            r['second_source'], r['source2'] = 'agree', ITA
        if n == 'Sweden' and y == '2026':
            r['second_source'], r['source2'] = ('pending' if ' or ' in c else 'agree'), SWE
        if r['db_match'] == 'no record found':
            r['db_match'] = 'no record'
        if r['second_source'] == 'disagree':
            raise SystemExit(f'unresolved disagreement: {n} {y} {c}')
        out.write('\t'.join(r[k] for k in cols) + '\n')


if __name__ == '__main__':
    main(*sys.argv[1:3])
