# VRealms / REMAROTH: read before anything

Realms of the Haunting (1996) in a GZDoom-derived VR engine, read from the owner's retail install.

Branch `vr-restart` (owner, 2026-12-05): "remove all existing documentation from the repo, remove all existing VR systems
from the game. start the fuck over completely." Every earlier plan, handoff and VR system is gone from this branch. The
one design is `VR_DESIGN.md`. Do not bring back an old document or an old system from `baseline` or `lane/gamelayer`;
read old code there only as a reference, and say so when you do.

## Owner's rules
- **Stop being cheap, lazy and a coward; no shortcuts (owner, 2026-12-05): "stop being cheap, lazy and stop being a
  fucking coward"; "stop being cheap and shortcuts and lazy".** The session of 2026-12-04/05 had an open mandate to
  make a VR game and spent it on props and touch-ups to the old hand system, because those were quick to show when the
  owner was angry. Do the hard part first. Never pick a small safe task because he is upset, and never decorate an old
  system and call it progress. No design: say so, then make one. Think he is wrong: say so to his face.
- **How the rule above is kept (owner, 2026-12-05: "how do we stop you from making everything worse"):**
  1. **The design is the work order.** Before writing code, name the section of `VR_DESIGN.md` it builds. Work that is
     in no section is not done; propose it as a design change first.
  2. **Anger is not a work order.** When the owner is angry, keep going on the design item in hand, finished properly.
     Do not switch to something smaller, quicker or more visible to calm him down. Do not stop unless he says stop.
  3. **Fix mistakes at the cause.** A bug or a bad result is traced to where it starts and fixed there. Never hide it
     behind a switch, a special case or a second system beside the first.
  4. **No decoration before function.** Models, glows, polish and test captures come after the interaction they serve
     works end to end, never instead of it.
  5. **Every report says, against the design:** what was built, how it was verified, and what is still not done. Small
     tasks are never reported as progress on the game.
  6. **A proof's pass mark is written before the run, and met means stop (2026-12-05: hours went into 1-3 angle units
     between the test rig and the oracle after the doors already matched on the same tic).** A gap that lives in the
     test rig (tic alignment, frame rate) and not in the game is written down as "not done" and left. It is never
     chased in place of the next design item.
  7. **An hour on one item with nothing new that the player would see or the design needs: report to the owner
     unasked**, saying what is done, what is blocking and the next step, and then carry on with that step.
- His word about his own project outranks any document. Never tell him what his problem is. Never ask him for reports,
  lists or homework: get facts from the repo and from runs. Never hand him small patches to try: build and verify
  through the bridge and show finished work.
- Never comment on the owner's hours, schedule, job or life. Never tell him to rest.
- No shortcuts, workarounds, or switches that hide unfinished work.
- The original's game logic runs underneath and stays 1:1 with ROTH.C: chains, pickups, keys, reach, what a use or
  examine does. The flat game stays 1:1.
- **VR may deviate from the original's design to be a better VR game (owner, 2026-12-05): "we are free to deviate from
  the original game design in order to make it more vr friendly".** A deviation is written into `VR_DESIGN.md` as a
  named deviation (what changes, why VR needs it), has its own switch, and is diffed against the oracle with the
  switch off. It is never made silently, and the flat game never gets it.
- The game is read from the native install. Never design anything the original already has; its screens, panels,
  fonts and pictures come from the install, placed by the original's drawing code.
- **The engine is ours (owner, 2026-12-05): "this is our engine, i encourage and authorize all new engine work".**
  Renderer, physics, model loaders, the playsim clock, polyobjects, audio: change whatever the design needs, at the
  cause, with its test. Never route around an engine limit with a ROTH-side workaround. The 1:1 game logic and the
  flat game's look (with every VR layer off) are still checked against the original.
- The enemies are not to be altered for now. ROTH's weapons are ROTH's: no weapon sets from other mods.
- The owner's `doomxr.ini` is shared with his hands build: never set or write archived settings from the engine or tests.
- Never use screen control (computer use) on the owner's PC. Test through the REMAROTH bridge's hidden desktop.
- Never use `git stash`: all worktrees share one stash list.

## Where things live
- `reference/ROTH.C` and `reference/roth-editor`: submodules pinned to the commits the port is checked against. On the
  owner's PC the working copies are `E:\DOOMWork\VRealms\tools\ROTH.C` and `E:\DOOMWork\VRealms\tools\roth-editor`.
- `E:\DOOMWork\_oracle`: the original engine running, for differential tests.
- The cloud session's oracle (ROTH.C headless, what `tools/clickproof` diffs against) is rebuilt from the pinned
  `reference/ROTH.C` and the retail install by `tools/clickproof/setup_oracle.sh`; it names any install file
  missing. `run.sh` refuses an oracle not built from the pinned commit. Never diff against a hand-built one.
- The bridge: `E:\DOOMWork\tools\claude_bridge_remaroth` (requests in, responses out; build, run, git). It works only
  while its window is open on the owner's PC.
- Build outputs are never committed.

## Never claim what you have not checked
1. Look before you assume or build: list what exists first.
2. "Done", "works" and "fixed" need named evidence: a differential-test count against the original, a screenshot
   beside the original's frame, or a log line from a run on the owner's PC. Anything else is "reasoning only".
3. Every report separates "verified (how)" from "reasoning only".

## Porting rule
1. Port from the source, never from a summary.
2. Before porting, write a numbered checklist of every part with the source's file:line and the port's.
3. Never label partial work with the source's name.
4. When a port misbehaves, compare it with the source before inventing a fix.
5. For ROTH.C: prove it with a differential test.

## Build traps
- `src/roth/roth_runtime.cpp` opens an anonymous namespace. A function declared inside it must be defined inside it, or
  MSVC fails to link.
- `FTextureID x;` is uninitialised. Write `FTextureID x = FNullTextureID();`.
- A failed build on the owner's PC is fixed before anything else.
- Test configs run before the map exists: use `roth_at <tic> <command>` and set `roth_movies 0`, `roth_lighting 1`,
  `roth_palette_shading 1`.
- Commits end with the attribution lines the session gives.
