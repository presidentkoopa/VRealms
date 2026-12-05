#!/usr/bin/env python3
"""make_script.py <port log> <out script> -- the click probe's script from a port run of
tools/claude_bridge/cfg/click_proof.cfg: every roth_aim's CLICKPOSE (the pose in the original's
terms), every roth_click, roth_scan and roth_proof_dump, at the port tic it ran on. The original then
plays the same steps (clickprobe.c).

WHEN a step takes effect, not when it was typed: roth_at runs after the port's tic (after its door tick and its
click), so a pose (roth_aim, roth_pose) first holds on the NEXT tic, and the probe pins it from that tic; a click
is taken on the tic the port's CLICKAT line names (its "tic N"), and the probe presses on that tic; a dump reads the
state the port's tic left, which the probe's frame hook sees at the next tic."""
import re, sys
log, out = sys.argv[1], sys.argv[2]
steps = []
cur = None
for line in open(log, errors='replace'):
    m = re.match(r'roth_at (\d+) \(now (\d+)\): (.*)', line)
    if m:
        cur = int(m.group(2))
        cmd = m.group(3).split()
        if cmd and cmd[0] == 'roth_click':
            steps.append((cur, 'click ' + ('primary' if cmd[1] == 'examine' else 'secondary')))
        elif cmd and cmd[0] == 'roth_proof_dump':
            steps.append((cur + 1, 'dump ' + (cmd[1] if len(cmd) > 1 else '-')))   # the state after the port's tic
        elif cmd and cmd[0] == 'roth_scan' and len(cmd) >= 4:
            steps.append((cur, 'scan %s %s %s' % (cmd[1], cmd[2], cmd[3])))
        elif cmd and cmd[0] == 'quit':
            steps.append((cur, 'quit'))
        continue
    m = re.match(r'CLICKPOSE (-?\d+) (-?\d+) (-?\d+) (-?\d+) (-?\d+) (-?\d+)', line)
    if m and cur is not None:
        steps.append((cur + 1, 'pose ' + ' '.join(m.groups())))
        continue
    m = re.match(r'CLICKAT .* tic (\d+)', line)
    if m:
        # the latest click step not yet given its tic
        for i in range(len(steps) - 1, -1, -1):
            if steps[i][1].startswith('click ') and not steps[i][1].endswith(' @'):
                steps[i] = (int(m.group(1)), steps[i][1] + ' @')
                break
steps = [(t, s[:-2] if s.endswith(' @') else s) for t, s in steps]
steps.sort(key=lambda ts: ts[0])   # stable: steps on one tic keep their order
with open(out, 'w') as f:
    for t, s in steps:
        f.write('%d %s\n' % (t, s))
print('%d step(s) -> %s' % (len(steps), out))
