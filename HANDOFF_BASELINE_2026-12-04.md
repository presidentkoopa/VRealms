# Handoff, branch `baseline`, 2026-12-04

Read `CLAUDE.md`, then `docs/VR_BASELINE.md`. The owner stepped back from the hand-interaction work on 2026-12-04 and
handed the direction over: "do whatever you need to", "stop being so incremental". He is not to be asked to build or
try small changes. Work runs through the bridge on his PC and he hears about finished stages.

## The loop (no owner needed, while the bridge window is open on his PC)
- Requests: write `E:\DOOMWork\tools\claude_bridge_remaroth\requests\<new id>.req` (device_commit_files; a NEW name every
  time), read `...\responses\<id>.out` (device_stage_files). Actions: `tools/claude_bridge/CLAUDE_BRIDGE_REMAROTH.ps1`.
- A cfg for a run can be written straight into `E:\DOOMWork\REMAROTH\tools\claude_bridge\cfg\` and committed here too.
- A build takes about 6 minutes; a scripted run 30-60 s. Logs: `build-dxr\RelWithDebInfo\log-<logfile>.txt`.
- The retail data for the engine-free probes: stage `D:\SteamLibrary\steamapps\Common\Realms of the Haunting\DATA`
  (`M\*.RAW`, `DBASE100/200/400.DAT`, `ROTH.RES`); `tools/openables -area`, `tools/rothprobe`.

## Done, with evidence (owner's PC, flat, through the bridge)
| what | evidence |
|---|---|
| `baseline` builds with MSVC (also the first MSVC build of 9949eed) | fb014: `build RelWithDebInfo: exit=0, 348s` |
| The baseline hands | fb020, `baseline_flat.cfg`, `log-baseline_flat.txt` (docs/VR_BASELINE.md lists the lines) |
| **Chapters 1 and 2 by script, from the map's start to card 3 and on** (`play_house.cfg`, written by `tools/playthrough/gen.py`; 13 map starts over STUDY1, MAS3, MAUSO1EA, MAS4, MAS7, MAUSO1EB, AELF and back) | fb121, `log-play_house.txt`: no device lost, no crash, `PLAY END`. Every gate's use acted: the Study door with Key i21; the Orb into its door (MAS3 #4, the Orb taken); MAS4's lever and Key i22; the lock lever with i22 after coming back (MAUSO1EA #76); the throne's seat (MAS7 #7); the three Creator warnings survived; the altar's choice (Shrive and Staff); Florentine's two choices; Aelf's door with the Shrive (`record #80 fires`); Aelf (`walk-in record #2`); the bookcase from the stair side: `record #75 fires`, REBECCA and CHPTR3 (movies off), the forced turn, the warp to @41. Captures `play_house_*.png` in the bridge's logs. |

**What that run is not.** The player is PLACED at each spot (`roth_xrpose standat`) and walks only through the Study
door and the bookcase, so the doors, lifts and walk-ins between spots are not exercised. Nothing is fought: the crypt's
trap hits the player throughout (health 2048 -> 446) and its kill-counter doors are passed by placing. Movies are off.
Nothing was seen in the headset.

## Bugs the run found, all fixed on this branch
| bug | how it showed | fix | proof |
|---|---|---|---|
| **The device was lost after a level change**, about one change in five (the "level-change hang" message). | `GPU DEVICE LOST ... invalid READ` at a wild address, 3 to 9 map starts into a run; only with ray-traced light shadows (`gl_light_castshadows 2`) and something tracing (the Lamp's effect light always does). | `vk_raytrace.cpp`: the two acceleration-structure build scratch buffers are aligned to the driver's `minAccelerationStructureScratchOffsetAlignment` (128 on the RTX 3080 Ti). | One binary, MAUSO1EA <-> MAS4 by script: fb103 `vk_raytrace_scratchalign 0`: "NOT ALIGNED" three times, lost at the 5th map start; fb104 aligned: 36 rebuilds, 35 map starts, none lost. Six runs lost it before the fix; three full house runs since, none. |
| **A prop lost its picture after a save or a return to a map**: not drawn, picked by a 20-unit box. The lock lever of chapter 2's critical path is reached only after MAS4 and back. | fb115: the lever on the wall at the first visit, gone at the second. | `serializer_doom.cpp`: a run-time sprite (all are named "ROTH") is saved by its texture's name; `RebindObjectActors` gives a prop whose picture did not come back its load-time one. | `fb_lever3_visit1.png` and `_visit2.png` identical (0 of 64000 pixels differ); the lever's use acts in fb119 and fb121. |
| **Items were given twice.** | fb046: the Mask 401/0 taken, then the item model in the hand answered as object 401/0 and a touch gave the Mask again. | `AActor::OnDestroy` -> `roth::ObjectActorGone`: a destroyed actor leaves the address-keyed object tables. | fb052: 17 items where fb046 had 20; no second give since. |
| **A crash after card 3.** | `crash_20261204-202219` (symbolised here with llvm-symbolizer and the pdb): `P_DelSeclist <- SetOrigin <- EngineHost::ObjectChanged <- CmdSpawnObject` (0x16, show objects id 36). | The engine actor table drops a destroyed actor too (`ActorsEngineActorGone`); such an object is not dressed again by itself. | fb119, fb121: the run goes on past card 3 to `PLAY END`. |

Also in: `roth_onmap <MAP>[@visit] <tic> <command>` (a test queue that survives level changes); the fixed descriptor
set is written again after a mid-frame wait (`RefreshFixedSetAfterWait`: reasoning only, no run failed without it).

## Open, seen in these runs
- MAS4's lever: `[roth_logic] NOT DONE: opcode 0x0d refused 1 time(s)` (the thrown lever's picture; docs/PORT_GAPS.md).
- Card 3: `roth_sound: music chunk 2748699 was REFUSED by the music player`.
- After a restore 7 of MAUSO1EA's 109 props fell back to their load-time picture (the generated item models, most
  likely: `Img3dWearWorld` is not run again after a restore). A picture the logic had changed before the save comes back
  only if a sprite showing it exists in this session.
- A grip that points at something out of range does nothing at all (no refusal buzz); a second touch of a lit candle
  buzzes a refusal.
- The scratch cfgs of the fault hunt are untracked files in `tools/claude_bridge/cfg/_scratch_*.cfg` on the owner's PC
  (ignored by git now; the bridge cannot delete).
- Crash reports: stage `build-dxr\RelWithDebInfo\crash_*\report.txt` with `doomxr.exe` and `doomxr.pdb`, then
  `llvm-symbolizer --obj=doomxr.exe --relative-address` on each `rip` minus the module base.

## Next, in order
1. Walking instead of placing between the spots of `play_house` (doors and walk-ins on the way), and the fights:
   the Colt aimed by the main hand (`+attack`), the kill counters (AELF #9, MAS6 #48).
2. Chapters 3 to 20 the same way, map by map; each port gap that blocks the run fixed first.
3. Interaction designed once on this base (ROTH_BETTER.md 15, 19-23, 27), then the headset.

## Owner's lines from today
- The enemies are not to be altered for now. Anything else may be meshed or voxelled where it matters.
- He wants detailed interaction in the end; the old systems are layers, off (`roth_vr_carry`, `roth_vr_gestures`).
- His uncommitted ROTH_BETTER.md notes of 2026-10-19 are now committed (667e701).
