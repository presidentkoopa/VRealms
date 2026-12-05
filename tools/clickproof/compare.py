#!/usr/bin/env python3
"""compare.py <port log> <oracle log> -- the DUMP lines of the port's roth_proof_dump and the original's
click probe, label by label: inventory, the item in each hand, the flags. Then the pose each click was
taken from: the port's CLICKAT against the original's read-back ("  at ...") at the same click, in order.
Then every chain run through run_command_chain, in order: the port's CHAIN lines (roth_chain_trace) against
the probe's execute_command_chain hook. Exit 0 when every label, pose and chain agrees."""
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
pc = [tuple(int(v) for v in m.groups()) for m in (re.match(r'CLICKAT (-?\d+) (-?\d+) (-?\d+) (-?\d+) (-?\d+) (-?\d+)', l) for l in open(sys.argv[1], errors='replace')) if m]
oc = [tuple(int(v) for v in m.groups()) for m in (re.match(r'\s+at (-?\d+) (-?\d+) (-?\d+) angle (\d+) sec (\d+) pitch (-?\d+)', l) for l in open(sys.argv[2], errors='replace')) if m]
pbad = 0
for i in range(max(len(pc), len(oc))):
    a = pc[i] if i < len(pc) else None
    b = oc[i] if i < len(oc) else None
    if a != b:
        pbad += 1
        print('POSE %2d  port %s  original %s' % (i, a, b))
print('%d click pose(s), %d differ (x y z angle sector pitch)' % (max(len(pc), len(oc)), pbad))
# THE CHAIN TRACE (VR_DESIGN.md §18 step 0): every chain run through run_command_chain, in order -- the port's CHAIN
# lines (roth_chain_trace) against the probe's execute_command_chain hook ("T <tic> chain ...").
pt = [l.split(None, 1)[1].strip() for l in open(sys.argv[1], errors='replace') if l.startswith('CHAIN ')]
ot = [m.group(1).strip() for m in (re.match(r'T -?\d+ chain (.*)', l) for l in open(sys.argv[2], errors='replace')) if m]
cbad = 0
for i in range(max(len(pt), len(ot))):
    a = pt[i] if i < len(pt) else None
    b = ot[i] if i < len(ot) else None
    print('%s CHAIN %2d  port %s  original %s' % ('same  ' if a == b else 'DIFFER', i, a, b))
    if a != b: cbad += 1
print('%d chain(s), %d differ' % (max(len(pt), len(ot)), cbad))
sys.exit(1 if bad or pbad or cbad else 0)
