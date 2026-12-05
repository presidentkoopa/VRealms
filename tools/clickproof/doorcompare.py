#!/usr/bin/env python3
"""doorcompare.py <port log> <original log> [--tol N] -- the door proof (VR_DESIGN.md §18 step 1).

Both sides print the door pool every tic while it holds a record ("DOORT <tic> <count> | <sector> <state> <angle>
<word +0x10> <dwell counter> <hinge x y>" per record): the port with roth_door_trace 1 (roth_runtime.cpp DoorsTrace), the
original from tools/clickproof/clickprobe.c (door_trace). The original's frame hook runs before its frame's door
tick and the port prints after its tick, so the two lines for one door state can sit a tic apart; the offset that
fits best in -3..3 is found and REPORTED, never assumed.

Per tic, the pools must hold the same records in the same order (sector, word +0x10, hinge), and each angle must be within
--tol angle units (default 2: one rendered frame's step of two ticks at a multiplier of 0 or 1, doors.c:1043-1045).
Then each door's life is listed side by side: the tic it entered the pool, reached its stop (|angle| 64), began to
close (state bit 2 -> bit 4), was held by the freeze box (angle unchanged mid-swing) and left the pool.
"""
import re, sys

def load(path):
    t = {}
    for line in open(path, errors='replace'):
        m = re.search(r'DOORT (-?\d+) (\d+)(.*)$', line)
        if not m:
            continue
        recs = []
        for part in m.group(3).split('|')[1:]:
            f = part.split()
            if len(f) >= 5:
                recs.append((int(f[0], 16), int(f[1], 16), int(f[2]), int(f[3], 16), int(f[4]), tuple(int(x) for x in f[5:7])))
        t[int(m.group(1))] = recs   # the last line of a tic wins (the original may draw several frames a tic)
    return t

def fill(t):
    """Every tic from the first to the last line: a tic with no line holds what the last line held (a line is
    printed only while the pool holds something, and once on the tic it empties)."""
    if not t:
        return {}
    out, cur = {}, []
    for k in range(min(t), max(t) + 1):
        if k in t:
            cur = t[k]
        out[k] = cur
    return out

def score(p, o, off, tol):
    keys = sorted(set(p) | set(k - off for k in o))
    bad = 0
    for k in keys:
        a, b = p.get(k, []), o.get(k + off, [])
        if [(r[0], r[3], r[5]) for r in a] != [(r[0], r[3], r[5]) for r in b] or any(abs(x[2] - y[2]) > tol for x, y in zip(a, b)):
            bad += 1
    return bad, len(keys)

def life(t):
    ev = {}
    prev = {}
    for k in sorted(t):
        now = {r[0]: r for r in t[k]}
        for s, r in now.items():
            e = ev.setdefault(s, {'in': [], 'stop': [], 'close': [], 'held': [], 'out': []})
            pr = prev.get(s)
            if pr is None:
                e['in'].append(k)
            else:
                if abs(r[2]) == 64 and abs(pr[2]) != 64:
                    e['stop'].append(k)
                if (r[1] & 4) and not (pr[1] & 4):
                    e['close'].append(k)
                if r[2] == pr[2] and 0 < abs(r[2]) < 64:
                    e['held'].append(k)
        for s in prev:
            if s not in now:
                ev[s]['out'].append(k)
        prev = now
    return ev

def runs(v):
    if not v:
        return '-'
    out, a, b = [], v[0], v[0]
    for x in v[1:]:
        if x == b + 1:
            b = x
        else:
            out.append('%d' % a if a == b else '%d-%d' % (a, b)); a = b = x
    out.append('%d' % a if a == b else '%d-%d' % (a, b))
    return ','.join(out)

def main():
    args = sys.argv[1:]
    tol = 2
    if '--tol' in args:
        i = args.index('--tol'); tol = int(args[i + 1]); del args[i:i + 2]
    praw, oraw = load(args[0]), load(args[1])
    if not praw:
        print('no DOORT lines in the port log (roth_door_trace 1?)'); return 1
    if not oraw:
        print('no DOORT lines in the original log'); return 1
    p, o = fill(praw), fill(oraw)
    best = min(range(-3, 4), key=lambda off: (score(p, o, off, tol)[0], abs(off)))
    bad, n = score(p, o, best, tol)
    print('door pool: %d of %d tic(s) equal (angle within %d), original tic = port tic %+d' % (n - bad, n, tol, best))
    worst = 0
    shown = 0
    for k in sorted(set(p) | set(x - best for x in o)):
        a, b = p.get(k, []), o.get(k + best, [])
        same = [(r[0], r[3], r[5]) for r in a] == [(r[0], r[3], r[5]) for r in b]
        if same:
            for x, y in zip(a, b):
                worst = max(worst, abs(x[2] - y[2]))
        if (not same or any(abs(x[2] - y[2]) > tol for x, y in zip(a, b))) and shown < 20:
            print('  tic %d: port %s | original %s' % (k, a, b)); shown += 1
    print('largest angle difference where the records agree: %d unit(s)' % worst)
    pl, ol = life(praw), life({k - best: v for k, v in oraw.items()})
    print('%-6s %-5s %-24s %-24s' % ('sector', 'event', 'port', 'original'))
    for s in sorted(set(pl) | set(ol)):
        for e in ('in', 'stop', 'close', 'held', 'out'):
            print('%04x   %-5s %-24s %-24s' % (s, e, runs(pl.get(s, {}).get(e, [])), runs(ol.get(s, {}).get(e, []))))
    return 0 if bad == 0 else 1

sys.exit(main())
