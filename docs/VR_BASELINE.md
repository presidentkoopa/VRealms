# The baseline (branch `baseline`, started 2026-12-04)

For the owner, in plain words. This branch is the game with the hands doing only what the original's mouse did.
Everything else that was built for the hands is still in the code, switched off, to be brought back one piece at a
time and kept only if it is good in the headset.

## What the hands do

| You do | What happens |
|---|---|
| Squeeze the **grip** on a thing your hand is on (within 0.3 m) | The original's **use**: a door opens, a switch flips, an item is picked up |
| Squeeze the **grip** while pointing a straight index at a thing further off | The same use, as far as the original's cursor reached |
| Pull the **trigger** on either of those | The original's **examine** |
| Touch a switch or candle with a fingertip | The original's use (unchanged from before) |
| **Y** on the left controller | The inventory, the original's panel, worked by pointing at it |
| Trigger on the hand holding a weapon | It fires |

A picked-up item goes into the inventory and is selected, as the original does it. **Nothing is held in a hand
except a weapon**, so nothing can be dropped, thrown or lost. The selected item is the one a use is made with, from
either hand, and it changes only in the inventory.

A glow marks the object a squeeze would act on. Walls and doors cannot glow yet; the controller ticks instead.

## The layers, each off, each one console command

| Command | What it turns on |
|---|---|
| `roth_vr_carry 1` | Items squeezed into the hand: hold, let go, drop, throw, stow over the shoulder |
| `roth_vr_gestures 1` | Levers pulled, keys twisted, doors swung by the handle, hand prints, sitting, drinking, the punch, the knock |
| `roth_vr_point 0` | Turns pointing at range **off** (it is on) |

Not changed on this branch: the weapons on the body and in the hands, the Lamp, the Book, the match and candles,
the physics (hands stop at walls), movement, the wrist panel. Each is a candidate for its own switch later.

## What has and has not been checked (2026-12-04)

Verified, on the owner's PC through the bridge:
- **It builds with MSVC**: `build RelWithDebInfo: exit=0, 348s` (bridge request fb014). This was also the first MSVC
  build of 9949eed ("One grab system").
- **The hands do what the table says**, flat, STUDY1, controllers driven by `roth_xrpose`
  (`tools/claude_bridge/cfg/baseline_flat.cfg`, log `log-baseline_flat.txt`, request fb020):
  - a touch and grip on the Helm (object 169/0): `USE object ... acted`, `PICKUP: the original gave item 45 ... in the
    inventory, selected, as the original leaves it (baseline: no hold)`; the grip opening logs no hold ending, nothing
    loose, nothing stowed;
  - a grip on nothing with an item selected: `nothing`;
  - pointing at the Colt magazine from 1.4 m and gripping: `USE object at depth 346 ... acted`, item 51 given;
  - pointing at wall face 1386 from 148 units and gripping: `USE wall face at depth 360 ... acted`; from 270 units
    (depth 604, past the original's 600): not usable, nothing happens;
  - the off hand's use carries the selected item (`off hand (right side) ... with the right-hand item 51 -> acted`).
- Engine-free: `tools/handstate_test` 3024 passed, 0 failed.

- **Chapters 1 and 2 play by script to card 3** on these hands (`play_house.cfg`, bridge fb121; the gates, the limits of
  that run and the four bugs it found are in `HANDOFF_BASELINE_2026-12-04.md`).

Not seen: the headset. Feel, the glow's visibility, and whether pointing with no beam reads well are the owner's to judge.

## What comes next, in order

1. Done: built and run on the owner's PC (above).
2. A scripted run of chapters 1-2 on these hands, start to card 3, on the owner's PC.
3. The same for all 44 maps, start to credits, fixing each port gap that blocks it.
4. Interaction rebuilt once, as one system, on that base; then the headset. The ideas for later are in `ROTH_BETTER.md` (the coat, the shelf, the models).
