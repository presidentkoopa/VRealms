# VRealms

Realms of the Haunting (1996) running in a GZDoom-derived VR engine, read at load from the player's own retail install.
Nothing from the original is shipped; you must own the game.

Branch `vr-restart` (2026-12-05): every earlier VR system and every earlier document was removed on the owner's order.
What remains is the original's game, 1:1 with ROTH.C, running in the engine with its headset rendering. The VR game is
being built again from `VR_DESIGN.md`, the one design and the work order (§18 lists the steps and what proves each).

Run: `doomxr.exe -iwad vrealms.pk3 -rothpath "<Realms of the Haunting>\DATA"`.

Read first: `CLAUDE.md` (the owner's rules), `VR_DESIGN.md`, `tools/claude_bridge/README.md` (the test rig: the
bridge to the owner's PC, the oracle, the proofs, the engine-free tests).

## State (2026-12-05, closing)

Against `VR_DESIGN.md` §18:

- **Step 0, the original's click, flat: proven.** The crosshair runs the original's click dispatch (`roth_click`).
  Against ROTH.C headless (`click_proof.cfg`): 8 of 8 chains, 9 of 9 state dumps and 11 of 11 click poses are equal.
  `tools/click_test` shows 0 differences. Not done: the original's cursor-pass rasterisation of object edges.
- **Step 1, `roth_doors`: in, matched on two doors.** The original's door code (doors.c, 21 functions) runs on the
  original's memory layout and is the authority; the engine's polyobject only displays it. `tools/doors_test`:
  640000 operations, 0 differences. On the owner's PC against ROTH.C (`door_proof.cfg`), the Study door and the
  door behind #13 match on open, the 600-tick dwell, close and removal, on the same tic. The freeze holds and
  releases in both.
  - Not done: the double door behind #78 is not compared (roth_aim stands the player in the wrong room, 257/258
    not 298). That run also found a pick fault, still open: the port picks the door from a room where the
    original picks nothing.
  - Not run in the engine yet: turning an open leaf round by clicking it (proven only engine-free), and doors
    being shut after a load.
- **§17.2, the second shade ramp: closed by census.** No retail map sets metadata +0x16, so the original never
  uses the second ramp, and the port matches.
- **Step 2, slice A (the Study door by hand): not started in code.** Next is `roth_verbs` (§15.1, C3-C5): the one
  way from VR into the core, queued and drained at the start of the tic through `roth_click`, with easy-select on.
  The plan: a verb carries an eye-to-touch-point ray, and `roth_click`'s pick takes that ray for its frame. The
  flat proof is the click route with `roth_verb` in place of `roth_click` (view along the ray). Off-centre rays
  are not done: objects face the view, so the original would need the cursor moved off centre.
