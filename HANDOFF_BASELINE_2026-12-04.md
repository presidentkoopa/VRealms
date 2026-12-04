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
| **Chapter 1 played start to card 2 on the baseline hands** | fb030, `ch1_baseline.cfg`, `log-ch1_baseline.txt`: Book i17, magazines i51, Colt i9 equipped, both tall candles and the landing candelabra with the Matchbox selected, the painting up, Key i21, the Study door `USE door leaf ... with the right-hand item 21 -> acted`, then `walk-in record #299 ... firing chain #300`. Captures `fb_ch1_0*.png` in the bridge's logs: the niche open, the door shut then open, the Study. |

What that run does not test: the player is placed at each spot (`roth_xrpose stand` / `standat`) and walks only
through the Study door, so the doors and walk-ins between spots (the lounge door #13, the stairs' #374, the
typewriter) are not exercised by it. Nothing here was seen in the headset.

## Next, in order
1. Chapter 2 the same way (docs/CHAPTERS.md chapter 2; `openables -area` from each arrival): the Study's items, MAS3
   and the Orb door, MAS4's key and MAUSO1EA #76, MAS6's hand panels, lever and kill counter, MAS7's throne, MAUSO1EB's
   dialogue choice, AELF, back to card 3. Needs scripted combat (`roth_shoot`, `roth_weapon`) and `roth_ui_choice`.
2. Replace the placing with walking where a door or walk-in sits between two spots.
3. All 44 maps, start to credits; each port gap that blocks the run is fixed first.
4. Interaction designed once on this base (ROTH_BETTER.md 15, 19-23, 27), then the headset.

## Owner's lines from today
- The enemies are not to be altered for now. Anything else may be meshed or voxelled where it matters.
- He wants detailed interaction in the end; the old systems are layers, off (`roth_vr_carry`, `roth_vr_gestures`).
- His uncommitted ROTH_BETTER.md notes of 2026-10-19 are now committed (667e701).
