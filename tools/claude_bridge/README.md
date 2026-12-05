# The test rig

Everything a session needs to build, run and prove the port against the original. Nothing here ships.

## 1. The bridge (the owner's PC)

`CLAUDE_BRIDGE_REMAROTH.ps1` runs a fixed list of actions on the owner's PC for this repo: `build`, `run`, `git`,
`readfile`, `packiwad`, `selftest`, `dbtest`. Its header lists every action and argument. The owner starts it with
`START_CLAUDE_BRIDGE_REMAROTH.cmd`; it works only while its window is open. On the PC the running copy lives
outside the repo, in `E:\DOOMWork\tools\claude_bridge_remaroth`, beside a `repopath.txt` holding
`E:\DOOMWork\REMAROTH`. The files here are that copy (2026-12-05). `rothpath.txt` names the retail `DATA` folder.

- **A request** is `requests\<id>.req`: line 1 the action, then one argument per line. A cloud session writes it
  with the device bridge (`device_commit_files`). The answer appears in `responses\<id>.out`, ending `EXIT=<code>`.
  `requests_examples/` holds the ones used every day: `pull.req` (git pull --ff-only), `build.req`, `status.req`,
  and the three proof runs.
- **A run's own log** is `build-dxr\RelWithDebInfo\log-<name>.txt`, named by the cfg's `logfile <name>`. Stage it
  back with `device_stage_files`. Runs use the bridge's own ini, never the owner's `doomxr.ini`.
- **The bridge can't push.** Commit and push from the cloud session; the PC only pulls (`--ff-only`).
- The bridge's git action allows `stash`, but CLAUDE.md forbids it: never send it.
- `cfg/` holds the run configs. Test configs run before the map exists: use `roth_at <tic> <command>` and set
  `roth_movies 0`, `roth_lighting 1`, `roth_palette_shading 1`.
- `launch/` holds launchers handed to the owner to play a build (`REMAROTH_1205_DOORS.bat`: STUDY1, VR, his ini).

## 2. The oracle (the cloud session)

ROTH.C running headless, the original's own code, built from the pinned `reference/ROTH.C` and the retail install:

    tools/clickproof/setup_oracle.sh          # once per fresh session; names any install file missing

`run.sh` refuses an oracle not built from the pinned commit, one that can't load its libraries, and a stale log.

## 3. The proofs (port run on the PC, the same steps replayed in the original)

    tools/clickproof/run.sh <port log>

`make_script.py` turns the port's log into the original's script: each pose, click and dump on the tic it took
effect in the port. `clickprobe.c` plays it in ROTH.C. Then:

| compares | what | config |
|---|---|---|
| `compare.py` | chain traces, state dumps (inventory, hands, flags), click poses | `click_proof.cfg`, `restart_flat.cfg` |
| `scancompare.py` | what the cursor picks, cell by cell, round a target | `scan_proof.cfg` |
| `doorcompare.py` | the door pool every tic: records, hinges, angles, each door's life | `door_proof.cfg` |

Results so far are recorded in `VR_DESIGN.md` §18.

## 4. Engine-free tests (cloud or PC, no engine)

Each compiles a port beside ROTH.C's own text of the same functions and compares every call:
`tools/click_test` (the click dispatch), `tools/doors_test` (the doors, 640000 operations), `tools/move_test`,
`tools/cmdcore_test`, `tools/dialogue_test`, `tools/dbase100_test`, `tools/gameflow_test`, `tools/menus_test`,
`tools/actors_test`, `tools/surfbox_test`, `tools/userange_test` and the `*draw_test` set. Each folder has its
`build.sh` or `run.sh`. `tools/roth_syntaxcheck.sh` type-checks `src/roth` against the engine headers without a build.

## 5. Reading the install

`tools/rawdump/rawdump.py` reads a map's RAW for test planning: door commands, chains by record number, which
trigger opens which door sector, and the 44-map lighting census.
