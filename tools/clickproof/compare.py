#!/usr/bin/env python3
"""compare.py <port log> <oracle log> -- the DUMP lines of the port's roth_proof_dump and the original's
click probe, label by label: inventory, the item in each hand, the flags. Exit 0 when every label agrees."""
import re, sys
def dumps(path):
    d = {}
    for line in open(path, errors='replace'):
        m = re.match(r'DUMP (\S+) (.*)', line.strip())
        if m: d[m.group(1)] = m.group(2).strip()
    return d
p, o = dumps(sys.argv[1]), dumps(sys.argv[2])
bad = 0
for k in p:
    if k not in o:
        print('MISSING in the original: %s' % k); bad += 1; continue
    if p[k] == o[k]:
        print('same     %-14s %s' % (k, p[k]))
    else:
        bad += 1
        print('DIFFER   %-14s\n   port     %s\n   original %s' % (k, p[k], o[k]))
for k in o:
    if k not in p: print('MISSING in the port: %s' % k); bad += 1
print('%d label(s), %d differ' % (len(p), bad))
sys.exit(1 if bad else 0)
