#!/usr/bin/env python3
"""bisect.py -- scratch variants of the house run for hunting a fault (never committed cfgs: _scratch_*.cfg)."""
import sys, gen
def hop(v, x, y, label):
    v.note(label); v.wait(20); v.stand(x, y, 0); v.wait(40)
def variant(name, parts):
    V = lambda m, n: gen.Visit(name, m, n)
    vs = []
    a = V("STUDY1", 1)
    if "ch1" in parts: gen.chapter1(a)
    if "study" in parts: gen.study_ch2(a)
    else: hop(a, -1338, -2528, "to MAS3")
    vs.append(a)
    b = V("MAS3", 1)
    if "mas3" in parts: gen.mas3_down(b)
    else: hop(b, 1598, 2364, "to MAUSO1EA")
    vs.append(b)
    c = V("MAUSO1EA", 1); gen.mausoleum_1(c); vs.append(c)
    d = V("MAS4", 1)
    if "mas4" in parts: gen.mas4(d)
    else: hop(d, -1945, 3980, "to MAUSO1EA")
    vs.append(d)
    e = V("MAUSO1EA", 2)
    if "lever" in parts: gen.mausoleum_2(e)
    else: hop(e, -1152, 8576, "to MAS7")
    vs.append(e)
    f = V("MAS7", 1)
    if "throne" in parts: gen.throne(f)
    else: hop(f, -928, 8576, "to MAUSO1EA")
    vs.append(f)
    g = V("MAUSO1EA", 3)
    if "walkway" in parts: gen.mausoleum_walkway(g)
    else: hop(g, 2544, 6130, "to MAUSO1EB")
    vs.append(g)
    h = V("MAUSO1EB", 1); h.note("arrived in the temple"); h.wait(80); h.quit(); vs.append(h)
    gen.write(name, "scratch: " + " ".join(sorted(parts)), vs)
if __name__ == "__main__":
    variant(sys.argv[1], set(sys.argv[2:]))
