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

- Checked: `tools/roth_syntaxcheck.sh roth_vrpick` passes; `tools/handstate_test` 3024 passed, 0 failed.
- Not checked: no MSVC build, no run on the owner's PC, not seen in the headset. The commit this branch starts from
  (9949eed, "One grab system") was itself never built with MSVC, so the first build tests both.

## What comes next, in order

1. Build this on the owner's PC; fix whatever MSVC refuses before anything else.
2. The owner plays the house with it. Kept or changed on his word.
3. A scripted start-to-credits run of all 44 maps on the original's verbs, diffed against ROTH.C.
4. Layers back one at a time. The ideas for later are in `ROTH_BETTER.md` (the coat, the shelf, the models).
