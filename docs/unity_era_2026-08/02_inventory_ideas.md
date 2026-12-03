# inventory_ideas.md
### VRealms — Inventory System Design

## Core Concept: Shelf, Not Menu
Inventory isn't a UI screen — it's a physical shelf the player reaches into and pulls items off of,
and sets items back onto. This removes "inventory interaction" as a special case entirely: items on
the shelf use the same grab/place system as every other object in the world.

## Reference Points
- **Original (Realms of the Haunting)** — confirmed via screenshot: the OG examine popup ("The
  Shrive" window) draws as an overlay *on top of* a still-visible, persistent inventory rack, not a
  hard cut to a separate menu. A left-side action toolbar (pick up / examine / lock-combine / drop)
  sits outside the grid itself. VRealms should preserve that relationship — the shelf stays present
  and interactable even while examining an item — just rebuilt in 3D and un-paused.
- **System Shock 2's inventory** — rejected as a direct model. Uniform slot sizing plus stack-count
  numbers on every icon makes it visually noisy; too much of the information is text, not shape.
- **Resident Evil 4's case** — the actual target. Variable item footprint (a shotgun eats a long
  strip, a pistol's small, potions/ammo stack 1x1) means the *shape* of the item communicates its
  size at a glance — no numbers needed to understand what you're looking at.

## The Shelf Mechanic
- Real 3D item meshes sit on the shelf, not icons — occupying a footprint on a grid of cells (RE4
  logic, applied physically).
- Placing an item checks whether its footprint fits the open cells at the target position.
- If it doesn't fit as placed, the player rotates the item in-hand before pushing it onto the shelf —
  this replaces RE4's dedicated rotate-button with just turning your wrist, a natural VR win over the
  original control scheme it's inspired by.
- Stack counts (loose ammo, etc.) only get a small in-world tag when the count is genuinely hard to
  eyeball — not a universal label on every slot like SS2.

## Two-Tier Capacity System
1. **Coat holsters** — small number of size-classed, body-anchored slots (see `adam_player_ideas.md`)
   for instant-access items. Limited on purpose.
2. **Shelf** — larger footprint-packed storage for everything else. Costs an action (reach, open,
   place/pull) rather than being instantly on-body.

Both tiers should share the same footprint/placement and attach-point logic under the hood — this is
one system with two access speeds, not two separate systems.

## Access Trigger
"Backpack" in early discussion was shorthand for *whatever gesture opens the shelf UI*, not a literal
backpack mesh. Leading candidate: the coat-opening gesture doubles as the trigger — opening the coat
reveals both the inner-lining holsters and the shelf inventory in one physical action, unifying two
interfaces into a single gesture instead of two competing systems.

## Examine Integration
Examining an item is a gesture, not a menu: hold the item up near the HMD and ask a question in your
own words (free speech). This is where a **trigger-precision problem** needs solving —
holding-something-near-your-face happens accidentally all the time in VR, so pure proximity would
false-trigger constantly. Needs a deliberate-action gate:
- A short dwell time (held near face for a beat) before listening starts, and/or
- Pairing it with a held button (grip held = still listening, release = done)

Once triggered, this feeds the same keyword-matching backend as the rest of the dialogue system (see
`Rebecca_Behavior.md`) — free speech gets transcribed and matched against the original's keyword
tables, with Rebecca answering/redirecting if present, or Adam speculating alone if not.

## Open Design Questions
- Exact shelf capacity / grid dimensions (needs the original's real inventory data, not just the
  examine-popup screenshot, to know how much the OG actually let you carry)
- Whether items can be combined/crafted directly on the shelf (the OG toolbar suggests a "lock/combine"
  action existed — worth checking what that actually did)
- Whether the shelf is a single fixed object or something that could expand (e.g. found containers
  that add capacity)
