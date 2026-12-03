# adam_player_ideas.md
### VRealms — Player Character (Adam) Design

## Player IK
Full-body IK reconstructed from head + two hand tracking points (standard VR constraint — nothing
else is natively tracked). Upper body (torso rotation, arms reaching toward holsters/shelf) is a
solid, achievable target. Legs are an industry-wide unsolved problem in VR without extra trackers —
treat as "best approximation," not a system expected to ever look fully correct.

## Hands
30-bone IQM hand rig, already animated and posed (asset complete). This is the terminal joint set for
the IK chain, and the input source for every grip-based interaction system below (grab, throw, gem
touch-combos, staff grip-position detection, dagger regrip detection).

## The Coat
A physical, 3D trenchcoat modeled onto the player avatar, functioning as the mounting point for
quick-access gear:
- **Holsters sewn into the coat**, size-classed rather than uniform — proposed baseline: 2 small
  slots (dagger/pistol-sized), 1-2 big slots (shotgun/sword-sized). Forces a loadout choice before a
  level rather than infinite carry, which is good tension for a horror game specifically.
- Each holster is a **hardpoint with a size tag** (same underlying pattern as Rebecca's room
  hardpoints in `Rebecca_Behavior.md`) — an item docks only if its size tag matches the slot.
- **Coat-opening gesture** is the proposed unified access trigger — opening it reveals the holsters
  (inner lining, instant grab) and can simultaneously surface the shelf inventory (see
  `inventory_ideas.md`), collapsing two separate interfaces into one physical action.
- Exact slot placement (shoulder / hip / chest / back) is a reachability call to make once testing in
  headset — not something to lock on paper.

## Weapons

### Ballistics (x2, mechanically articulated)
Real mechanical animation state tied to fire/reload — slide racking, hammer cocking, cylinder
rotation. Each weapon is its own state machine; not a shared system between the two.

### Sword & Shield
- Sword: velocity-based swing detection (blade speed at moment of collision determines damage).
- Shield: requires actual physical blocking — something colliding with it and being stopped, not just
  a damage-reduction flag.

### Offhand Magic Items (ROTH's real roster — staves, wands, etc., not invented items)
Kept anchored to what the original game actually put in the player's hands; only the *interaction
systems* are new, not the item roster. Three core verbs, all read off hand-tracking:
- **Touch-combo casting** — specific gem/grip points on the item, different simultaneous-touch
  combinations trigger different effects. Needs deliberate held contact (not incidental touch) to
  avoid false-firing, same principle as the examine-trigger dwell time in `inventory_ideas.md`.
- **Swing** — melee use, same velocity-based detection as the sword.
- **Throw** — grip-release + hand velocity at the moment of release.

**Dagger mode-switch**: toss the blade and recatch it in forward vs. reverse (icepick) grip to swap
fire modes. Detected via hand orientation relative to the blade's axis on recatch — no extra input
needed, the regrip itself is the input.

**Staff grip-position modes**: same underlying grip-detection system, different meaning by where the
offhand lands on the shaft:
- Base grip → aim/cast (extended-reach pose)
- Middle grip, held out → shield/barrier (defensive stance reads as its function)
- Middle grip, spinning → melee sweep or charge-up
Note: full-length staff spinning has real swing-radius implications in small roomscale play areas —
needs a space check or shortened variant eventually, not a blocker now.

## World & Hand Collision
- **Kinematic grab first** — object snaps to hand, follows exactly, standard/robust VR approach.
  This is the baseline for everything (weapons, shelf items, world objects).
- **True physical hand collision** — later stretch layer only, once kinematic grab is solid. Known to
  be janky even in games built around it; not a foundation to build on early.

## Cross-References
- Shelf/holster placement logic: `inventory_ideas.md`
- Examine-gesture dialogue trigger and keyword-matching backend: `inventory_ideas.md`,
  `Rebecca_Behavior.md`

## Open Design Questions
- Final holster count/placement (pending in-headset reach testing)
- Whether physical hand collision ever becomes a real target or stays permanently out of scope
- Full list of staff-type items in the original roster, to confirm the grip-position mapping covers
  all of them sensibly
