#!/usr/bin/env python3
"""rawdump.py -- read a retail ROTH map (M/*.RAW) for test planning. Engine-free; reads the install, writes nothing.

  rawdump.py doors    <map.RAW>              every open-door command (0x2f): multiplier (+7), key (+8), dwell (+0xa),
                                             its three sounds (+0xc / +0xe / +0x10)
  rawdump.py chain    <map.RAW> <rec> ...    follow command records by number (1-based, as roth_aim and the
                                             chain trace number them) along their links
  rawdump.py doortrig <map.RAW>              the triggers whose chains reach an open door, and for the wall
                                             triggers the door sector behind the face (find_raw_state_record ->
                                             find_face_record -> the sister face's sector, as cmd_open_door
                                             and spawn_door_instance resolve it)
  rawdump.py census   <ROTH/M folder>        per map: metadata +0x10 / +0x14 / +0x16 and the lantern sectors
                                             (sector +0x0a bit 1) -- the shade-ramp census of VR_DESIGN.md §17.2

Layout (src/roth/roth_raw.cpp reads the same): header word 0 = section 0 size (the geometry image), +4 the sector
records (0x1a each), +6 the faces (0xc), +8 the texture mappings, +0xa the map metadata, +0x14 the vertex section
size; the command section follows the vertices (8 bytes, 15 category slots, one entry offset per record, records).
"""
import os, struct, sys


def load(path):
    return open(path, 'rb').read()


def H(d, o):
    return struct.unpack_from('<H', d, o)[0]


def commands(d):
    base = H(d, 0) + H(d, 0x14)
    n = H(d, base + 6)
    p = base + 8 + 60 + 2 * n
    out = []
    for _ in range(n):
        size = H(d, p)
        args = [H(d, p + 6 + 2 * k) for k in range((size - 6) // 2)] if size >= 6 else []
        out.append({'mod': d[p + 2], 'op': d[p + 3], 'link': H(d, p + 4), 'args': args})
        p += size
    return out


def find_raw_state_record(d, key):          # renderer.c:11254-11269
    rec = H(d, 8)
    c = H(d, rec - 2)
    while c > 0:
        if d[rec + 1] & 0x80:
            if H(d, rec + 0xc) == key:
                return rec
            rec += 4
        rec += 0xa
        c -= 1
    return 0


def find_face_record(d, key):               # raw_commands.c:64-74
    f = H(d, 6)
    c = H(d, f - 2)
    while c > 0:
        if H(d, f + 4) == key:
            return f
        f += 0xc
        c -= 1
    return 0


def sector_index(d, off):
    return (off - H(d, 4)) // 0x1a


def cmd_doors(path):
    for i, c in enumerate(commands(load(path)), 1):
        if c['op'] == 0x2f and len(c['args']) >= 6:
            a = c['args']
            print('#%d: mod %02x mul %d key %d dwell %d sounds %d %d %d' % (i, c['mod'], a[0] >> 8, a[1], a[2], a[3], a[4], a[5]))


def cmd_chain(path, recs):
    R = commands(load(path))
    for want in recs:
        i, seen = int(want), 0
        while i and 0 < i <= len(R) and seen < 32:
            c = R[i - 1]
            print(' #%d op %02x mod %02x link %d args %s' % (i, c['op'], c['mod'], c['link'], c['args'][:6]))
            i = c['link']; seen += 1
            if c['op'] in (0x18, 0x19, 0x1a) and seen > 1:
                break
        print()


def cmd_doortrig(path):
    d = load(path)
    R = commands(d)
    for i, c in enumerate(R, 1):
        op = c['op']
        if not (0x18 <= op <= 0x1f or op in (0x13, 0x14, 0x16, 0x39)):
            continue
        j, k, ops = c['link'], 0, []
        while j and 0 < j <= len(R) and k < 24:
            cc = R[j - 1]; ops.append(cc['op'])
            if cc['op'] == 0x2f:
                key = c['args'][1] if len(c['args']) > 1 else -1
                line = 'trigger #%d op %02x mod %02x key %d -> door cmd #%d' % (i, op, c['mod'], key, j)
                if op == 0x18 and key > 0:
                    f = find_face_record(d, find_raw_state_record(d, key))
                    if f and H(d, f + 8) != 0xffff:
                        door = H(d, H(d, f + 8) + 6)
                        line += ' | face 0x%x in sector %d, door sector %d (id 0x%x, ceil %d floor %d)' % (
                            f, sector_index(d, H(d, f + 6)), sector_index(d, door), H(d, door + 0x14),
                            struct.unpack_from('<h', d, door)[0], struct.unpack_from('<h', d, door + 2)[0])
                print(line + ('' if c['mod'] & 8 == 0 else '  (disabled at start)'))
                break
            j = cc['link']; k += 1


def cmd_census(folder):
    for name in sorted(os.listdir(folder)):
        if not name.upper().endswith('.RAW'):
            continue
        d = load(os.path.join(folder, name))
        m = H(d, 0xa)
        s4 = H(d, 4); n = H(d, s4 - 2)
        lantern = sum(1 for i in range(n) if d[s4 + i * 0x1a + 0xa] & 2)
        print('%-9s shade %d lantern-shade %d +16 %d lantern sectors %3d/%d' % (name[:-4], H(d, m + 0x10), H(d, m + 0x14), H(d, m + 0x16), lantern, n))


if __name__ == '__main__':
    if len(sys.argv) < 3:
        print(__doc__); sys.exit(2)
    verb = sys.argv[1]
    if verb == 'doors': cmd_doors(sys.argv[2])
    elif verb == 'chain': cmd_chain(sys.argv[2], sys.argv[3:])
    elif verb == 'doortrig': cmd_doortrig(sys.argv[2])
    elif verb == 'census': cmd_census(sys.argv[2])
    else: print(__doc__); sys.exit(2)
