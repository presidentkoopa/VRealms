#!/usr/bin/env python3
"""scancompare.py <port log> <oracle log> -- the port's roth_scan sweeps against the original's probe scans, in
order: for each cell (angle word offset, pitch word offset), whether the centre ray picks an object and which (its
picture word), drawn side by side. '#' both pick the same object, 'P' only the port picks an object, 'O' only the
original, 'x' both pick objects but different ones, '.' neither. Exit 0 when every cell agrees."""
import re, sys
def scans(path):
    out, cur = [], None
    for l in open(path, errors='replace'):
        l = l.strip()
        if l.startswith('SCAN at'):
            cur = {'head': l, 'cells': {}}; out.append(cur); continue
        m = re.match(r'S (-?\d+) (-?\d+) kind (\d+) word (\d+) depth (-?\d+)', l)
        if m and cur is not None:
            a, p, k, w, d = map(int, m.groups())
            cur['cells'][(a, p)] = (k, w if k == 4 else 0, d)
    return out
ps, os_ = scans(sys.argv[1]), scans(sys.argv[2])
bad = 0
for n, (P, O) in enumerate(zip(ps, os_)):
    print('scan %d\n  port     %s\n  original %s' % (n, P['head'], O['head']))
    keys = set(P['cells']) | set(O['cells'])
    das = sorted({k[0] for k in keys}); dps = sorted({k[1] for k in keys}, reverse=True)
    diff = 0
    print('  dp\\da ' + ''.join('%4d' % a for a in das))
    for dp in dps:
        row = ''
        for da in das:
            pk, pw, _ = P['cells'].get((da, dp), (0, 0, 0))
            ok, ow, _ = O['cells'].get((da, dp), (0, 0, 0))
            po, oo = pk == 4, ok == 4
            c = '#' if po and oo and pw == ow else 'x' if po and oo else 'P' if po else 'O' if oo else '.'
            if c in 'xPO': diff += 1
            row += '   ' + c
        print('  %5d ' % dp + row)
    print('  %d of %d cells differ' % (diff, len(keys)))
    bad += diff
if len(ps) != len(os_): print('scan counts differ: port %d, original %d' % (len(ps), len(os_))); bad += 1
sys.exit(1 if bad else 0)
