#!/usr/bin/env python3
"""gen.py -- writes the scripted playthrough cfgs (tools/claude_bridge/cfg/play_*.cfg).

A playthrough is a list of maps in the order they are visited; each visit is a list of steps. Every use and examine is
made by a VR hand through roth_xrpose (the real controller path), on the baseline hands (docs/VR_BASELINE.md). The
player is PLACED at each spot unless a step says walk. Commands are queued per map visit with roth_onmap, so a run
crosses maps. Records and objects are from tools/openables -area (docs/CHAPTERS.md names the path).

    python3 tools/playthrough/gen.py            # writes every cfg
"""
import os
SHOTS = "E:/DOOMWork/tools/claude_bridge_remaroth/logs/"
HERE = os.path.dirname(os.path.abspath(__file__))
CFG = os.path.join(HERE, "..", "claude_bridge", "cfg")

class Visit:
    def __init__(self, play, mapname, visit, start=20):
        self.play, self.map, self.visit, self.t, self.lines = play, mapname, visit, start, []
        self.at("roth_xrpose on 0")
        self.at("roth_xrpose hand main 0.20 -0.30 -0.35 0 0 0 0 0 1 1")
        self.rest()
    def at(self, cmd, dt=2):
        self.lines.append(f"roth_onmap {self.map}@{self.visit} {self.t} {cmd}")
        self.t += dt
    def note(self, s):
        self.lines.append(f"// {s}")
        self.at(f"echo PLAY {self.map}@{self.visit}: {s}", 1)
    def wait(self, tics): self.t += tics
    def rest(self): self.at("roth_xrpose hand off -0.20 -0.30 -0.35 0 0 0 0 0 0 0")
    def shot(self, name): self.at(f"screenshot {SHOTS}{self.play}_{name}.png", 3)
    def select(self, item): self.at(f"roth_ui_select {item}", 6)
    def inventory(self): self.at("roth_inventory", 3)
    def stand(self, x, y, angle512=0): self.at(f"roth_xrpose standat {x} {y} {angle512}")
    # the off hand on an object, then its grip: the original's use (a pickup, a switch, a candle)
    def use_object(self, s, i, label, dist=0.6, at=None, hold=24, after=6):
        self.note(label)
        self.rest()
        if at is None: self.at(f"roth_xrpose stand object {s} {i} {dist}")
        else: self.stand(*at)
        self.at(f"roth_xrpose handat off object {s} {i}")
        self.at(f"roth_xrpose handat off object {s} {i} palm", 3)
        self.at("roth_xrpose grip off 1", hold)
        self.at("roth_xrpose grip off 0", after)
    # stand at a spot, point the off hand's straight index at a map point, grip: the original's use at range
    def use_point(self, stand, target, label, hold=12, after=40):
        self.note(label)
        self.stand(*stand)
        self.at("roth_xrpose point off -0.20 -0.20 -0.35 0 0 0 0 0 0 1")
        for _ in range(3): self.at(f"roth_xrpose pointat off {target[0]} {target[1]} {target[2]}")
        self.at("roth_xrpose log")
        self.at("roth_xrpose grip off 1", hold)
        self.at("roth_xrpose grip off 0", after)
        self.rest()
    # stand at a spot, point the off hand's straight index at an OBJECT, grip: for things on a wall (a lever, a mask)
    def point_object(self, s, i, label, at, hold=12, after=30):
        self.note(label)
        self.stand(*at)
        self.at("roth_xrpose point off -0.20 -0.20 -0.35 0 0 0 0 0 0 1")
        for _ in range(3): self.at(f"roth_xrpose pointat off object {s} {i}")
        self.at("roth_xrpose log")
        self.at("roth_xrpose grip off 1", hold)
        self.at("roth_xrpose grip off 0", after)
        self.rest()
    # the off hand's grip pressed n times: the original's click on a dialogue line (skip) while one is up
    def clicks(self, n, label, gap=24):
        self.note(label)
        for _ in range(n):
            self.at("roth_xrpose grip off 1", 6)
            self.at("roth_xrpose grip off 0", gap)
    def walk(self, tics, label):
        self.note(label)
        self.at("+forward", tics)
        self.at("-forward", 10)
    def quit(self):
        self.at("echo PLAY END", 2)
        self.at("quit")

HEADER = """// {title}
// Written by tools/playthrough/gen.py: do not edit by hand. Baseline hands (docs/VR_BASELINE.md), flat, controllers
// driven by roth_xrpose; the player is placed at each spot unless a step walks. One block per map visit (roth_onmap).
logfile {name}
roth_movies 0
roth_lighting 1
roth_palette_shading 1
roth_vr_units_per_metre 100
roth_vrpick_debug 1
roth_trigger_debug 1
"""

def write(name, title, visits):
    with open(os.path.join(CFG, name + ".cfg"), "w", newline="\n") as f:
        f.write(HEADER.format(title=title, name=name))
        for v in visits:
            f.write(f"// ===== {v.map}, visit {v.visit} =====\n")
            f.write("\n".join(v.lines) + "\n")
    print(name, [(v.map, v.visit, v.t) for v in visits])

def chapter1(v):
    v.use_object(412, 0, "ch1: the Book (#205)")
    v.use_object(411, 0, "ch1: the magazines (#410)")
    v.use_object(305, 0, "ch1: the Colt (#416)", dist=0.5)
    v.note("ch1: the Matchbox selected")
    v.select(16)
    for i in (0, 1):
        v.use_object(368, i, f"ch1: tall candle {i} (#4)", at=(-150, 556, 128), hold=20, after=40)
    for s in (211, 210):
        v.use_object(s, 0, f"ch1: the landing candelabra s{s} (#212)", hold=20, after=20)
    v.note("ch1: wait for the painting (#4: 30 + 310 + 70 tics)")
    v.wait(420)
    v.use_object(58, 0, "ch1: the Key in the niche (#89)", at=(-200, 562, 128), hold=30)
    v.use_point((448, 500, 256), (448, 396, 520), "ch1: the Study door (#11), the Key selected", after=60)
    v.shot("ch1_door_open")
    v.walk(70, "ch1: walk into the Study: card 2 (#299)")
    v.wait(30)
    v.shot("ch1_study")
    v.inventory()

def study_ch2(v):
    for s, i, what in ((214, 0, "Statuette #58"), (216, 1, "Statuette #540"), (212, 0, "Statuette #23"), (318, 0, "Statuette #74")):
        v.use_object(s, i, f"ch2 Study: {what}")
    # the masks hang on the wall: pointed at from the floor in front (an object keeps its index when another is taken)
    for i, what in ((0, "Mask #351"), (1, "Mask #301"), (2, "Mask #171")):
        v.point_object(401, i, f"ch2 Study: {what}", at=(0, -540, 256))
    for s, i, what in ((362, 3, "Sword #332"), (317, 0, "Shield #320")):
        v.use_object(s, i, f"ch2 Study: {what}")
    v.inventory()
    v.use_point((-320, -480, 256), (-320, -576, 520), "ch2 Study: the bookcase (#353, face 1030)", after=80)
    v.shot("ch2_bookcase")
    v.walk(60, "ch2 Study: through the bookcase (#362: the first creature)")
    v.note("ch2 Study: placed on the cellar stair (sector id 38, #404: the warp to MAS3)")
    v.stand(-1338, -2528, 0)
    v.wait(40)

def mas3_down(v):
    v.use_object(28, 0, "ch2 MAS3: the Orb (#1)", at=(1720, 950, 256))
    v.inventory()
    v.use_point((1000, 1184, 128), (892, 1184, -1100), "ch2 MAS3: the Orb door (#4), the Orb selected", after=20)
    v.note("ch2 MAS3: the door's sequence (120 + 100 tics)")
    v.wait(240)
    v.shot("mas3_orb_door")
    v.inventory()
    v.note("ch2 MAS3: placed on #15's sector (s118): MAUSO1EA")
    v.stand(1598, 2364, 0)
    v.wait(40)

def mausoleum_1(v):
    v.note("ch2 MAUSO1EA: arrived from MAS3; placed on #53's sector (s189): MAS4")
    v.wait(20)
    v.shot("mea_arrival")
    v.stand(-2378, 3980, 0)
    v.wait(40)

def mas4(v):
    v.use_object(240, 0, "ch2 MAS4: the store-room lever (#3)", at=(-2558, 2170, 0), after=40)
    v.use_object(133, 0, "ch2 MAS4: Key i22 (#7)", at=(-2118, 1156, 384), hold=30)
    v.shot("mas4_key")
    v.inventory()
    v.note("ch2 MAS4: placed on #10's sector (s252): MAUSO1EA")
    v.stand(-1945, 3980, 0)
    v.wait(40)

def mausoleum_2(v):
    v.note("ch2 MAUSO1EA: back from MAS4; the Key i22 selected")
    v.wait(20)
    v.select(22)
    v.point_object(76, 0, "ch2 MAUSO1EA: the lock lever (#76, object 76/0), Key i22 selected", at=(1860, 8272, 384), after=20)
    v.note("ch2 MAUSO1EA: s193 opens (108 tics)")
    v.wait(130)
    v.shot("mea_lock_lever")
    v.note("ch2 MAUSO1EA: placed on #57's sector (s307): MAS7, for the throne's flag 62")
    v.stand(-1152, 8576, 0)
    v.wait(40)

def throne(v):
    v.note("ch2 MAS7: arrived")
    v.wait(20)
    v.use_point((-3823, 6205, 320), (-3745, 6127, -1278), "ch2 MAS7: the throne's seat (#7, the floor of s193): flag 62", after=60)
    v.shot("mas7_throne")
    v.note("ch2 MAS7: placed on #3's sector (s239): MAUSO1EA")
    v.stand(-928, 8576, 0)
    v.wait(40)

def mausoleum_walkway(v):
    v.note("ch2 MAUSO1EA: back from MAS7")
    v.wait(20)
    for x, y, rec in ((2489, 8088, 40), (2511, 7508, 44), (2511, 6853, 46)):
        v.note(f"ch2 MAUSO1EA: the walkway, #{rec}")
        v.stand(x, y, 256)
        v.wait(50)
    v.note("ch2 MAUSO1EA: placed on #65's sector (s400): MAUSO1EB")
    v.stand(2544, 6130, 256)
    v.wait(40)

def temple(v):
    v.note("ch2 MAUSO1EB: arrived")
    v.wait(20)
    v.use_object(109, 0, "ch2 MAUSO1EB: the altar (#21): act174's choice", at=(4576, 2576, 384), after=30)
    v.at("roth_ui_dump", 3)
    v.shot("meb_choice")
    v.note("ch2 MAUSO1EB: the first row: Take the artefact")
    v.at("roth_ui_choice 0", 60)
    v.at("roth_ui_dump", 3)
    v.inventory()
    v.shot("meb_taken")
    v.note("ch2 MAUSO1EB: placed on #7's sector (s277): MAUSO1EA")
    v.stand(2495, 6773, 0)
    v.wait(40)

def mausoleum_3(v):
    v.note("ch2 MAUSO1EA: back from MAUSO1EB; placed on #61's sector (s103): AELF")
    v.wait(20)
    v.stand(1504, 9856, 0)
    v.wait(40)

def aelf(v):
    v.note("ch2 AELF: arrived; placed in s467 (#3: Florentine's trap, the Shrive carried)")
    v.wait(20)
    v.stand(920, 10461, 0)
    v.wait(80)
    v.at("roth_ui_dump", 3)
    v.shot("aelf_trap")
    v.note("ch2 AELF: Florentine's choices (flag 62 from the throne): the first row each time, until no dialogue is up")
    for _ in range(5):
        v.at("roth_ui_choice 0", 30)
        v.at("roth_ui_dump", 3)
    v.clicks(3, "ch2 AELF: any line left clicked through")
    v.at("roth_ui_dump", 3)
    v.note("ch2 AELF: the Shrive selected")
    v.select(14)
    v.use_point((-224, 11760, 0), (-224, 11844, -1500), "ch2 AELF: Aelf's door (#80), the Shrive selected", after=100)
    v.shot("aelf_door")
    v.inventory()
    v.note("ch2 AELF: placed in s328 (#2: Aelf, flag 82)")
    v.stand(-1216, 17912, 0)
    v.wait(100)
    v.at("roth_ui_dump", 3)
    v.shot("aelf_aelf")
    v.clicks(8, "ch2 AELF: Aelf's dialogue clicked through")
    v.at("roth_ui_dump", 3)
    v.note("ch2 AELF: placed on #17's sector (s459): MAUSO1EA")
    v.stand(1504, 9712, 0)
    v.wait(40)

def mausoleum_4(v):
    v.note("ch2 MAUSO1EA: back from AELF; placed on #51's sector (s222): MAS3")
    v.wait(20)
    v.stand(1728, 2432, 0)
    v.wait(40)

def mas3_up(v):
    v.note("ch2 MAS3: back; placed on #13's sector (s131): the STUDY1 stair")
    v.wait(20)
    v.stand(-1211, -2528, 0)
    v.wait(40)

def study_card3(v):
    v.note("ch2 STUDY1: back on the stair")
    v.wait(20)
    v.use_point((-306, -760, 0), (-306, -640, 520), "ch2 STUDY1: the bookcase leaf, left open on the way down: this use closes it", after=120)
    v.use_point((-306, -760, 0), (-306, -640, 520), "ch2 STUDY1: the bookcase from the stair side (#75), flag 82 set: card 3", after=80)
    v.at("roth_ui_dump", 3)
    v.shot("card3")
    v.clicks(8, "ch2 STUDY1: card 3's dialogue clicked through")
    v.wait(60)
    v.at("roth_ui_dump", 3)
    v.shot("card3_after")
    v.inventory()
    v.quit()

def house():
    name = "play_house"
    plan = [("STUDY1", 1, lambda v: (chapter1(v), study_ch2(v))), ("MAS3", 1, mas3_down), ("MAUSO1EA", 1, mausoleum_1),
            ("MAS4", 1, mas4), ("MAUSO1EA", 2, mausoleum_2), ("MAS7", 1, throne), ("MAUSO1EA", 3, mausoleum_walkway),
            ("MAUSO1EB", 1, temple), ("MAUSO1EA", 4, mausoleum_3), ("AELF", 1, aelf), ("MAUSO1EA", 5, mausoleum_4),
            ("MAS3", 2, mas3_up), ("STUDY1", 2, study_card3)]
    visits = []
    for m, n, steps in plan:
        v = Visit(name, m, n)
        steps(v)
        visits.append(v)
    write(name, "THE HOUSE: chapters 1 and 2 by script, from the map's start to card 3", visits)

if __name__ == "__main__":
    house()
