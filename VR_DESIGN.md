# VR Realms of the Haunting: the design

Version 2, 2026-12-05. It replaces version 1 of the same day. The owner asked for adversarial reviews and a game that
"feels like it was built from the ground up for VR". Six reviews were written against version 1:
- VR feel against shipped VR games
- engine feasibility on this codebase
- lighting and visuals
- 1:1 fidelity against ROTH.C
- the experience
- head-turning new features

This version is what survived them. Every fact below about the original or the code was read in the source at the
cited place. Facts marked *verify* were not read and must be settled in the oracle before the item is built. Nothing
here is built yet.

The owner's standing orders this design obeys (CLAUDE.md):
- the original's logic stays 1:1 underneath;
- the flat game stays the oracle;
- every phase-2 layer switches off;
- enemies' behaviour is unchanged;
- ROTH's weapons only;
- the original's art, sound and screens come from the install;
- models are made by a person, never generated or voxel;
- **"this is our engine, i encourage and authorize all new engine work"**;
- **"we are free to deviate from the original game design in order to make it more vr friendly"**. Each deviation is
  named in §14a with what changes and why VR needs it. Each has its own switch, the oracle diff runs with it off, and
  the flat game never gets it.

Status words: **new** (to build), **old** (built on `baseline`, removed on this branch, readable there as reference
only), **decided** (the owner's answer, §20), **deviation** (a named change to the original's design for VR, §14a), **bug** (a fault in the current 1:1 base, §17).

---

## 1. The pitch

**A haunted-house epic you play with a lamp in one hand and whatever you dare in the other.**

You are Adam Randall, come to bury your father, standing in the front hall of a house that should not exist. In 1996
you looked at the house through a window and clicked on it. Now you are inside it with your own two hands, and the
house gives those hands one problem for the whole game: **you have two of them, and the dark wants one.**

The left hand usually holds the light: the lamp by its bail, a struck match, the Orb in your palm in the Mausoleum,
the Magical Torch in the Church. The right hand does everything else: it turns the brass key, lifts the serpent,
opens Florentine's journal, draws the Colt. Every hard moment becomes a decision about the left hand:
- The shotgun needs both hands, so the lamp goes to your hip and the room shrinks to a dim pool at your feet.
- A book needs both hands, so you set the lamp on the lectern and read with your back to the door.
- The MAS6 lever needs both hands while things climb out of the dark behind you.

The Lamp (i15) has no scripts at all, so where you hold it changes only what you see. The core tension of the design
costs the 1:1 rule nothing.

**The three feelings, by hour:**
- **Chapters 1-3, the house:** dread and curiosity. Slow, quiet, lit by your hand.
- **Chapters 4-14, the expeditions:** wonder and pressure. Each realm brings a new thing for the hands: the Orb, the
  wand and torch, the earplugs, the spectacles, the rings, the alchemy. Each time you come home, the house is worse.
- **Chapters 15-20, the dominions:** an onslaught, then grief. At the end, flag 373 relights the house and seals the
  doors you have opened a hundred times (STUDY1 #564).

**What it is not.** It is not a shooter with a story. ROTH is an adventure first: about 600 examine and comment units
against 40 kill units in the census.

## 2. The pillars

1. **No cursor.** No beam, no pointer, no menu in the world, no use button. Hands, light and gaze are the interface.
2. **The object is real the whole time.** Every interaction responds to the hand from the first touch, with weight,
   resistance, sound and light. The original is called at the **catch**: the moment the act commits (the key seats,
   the latch starts to draw, the match head touches the wick). That is when the original decides yes or no. The rest
   of the motion shows its answer: the key turns, or it stops dead. The original has no way to ask "would you accept
   this?" without running it (fidelity review §6.5).
3. **Light is gameplay.** The house is dark and you carry your light. The original's cone at your eyes is replaced
   by a lamp in your hand (§10). The lamp is never lost, but with deviation V7 it burns oil and can run dry. Matches
   never run out, so there is always a flame to be had.
4. **What you hold is what you use.** The original has two hands, not one: a selected item and an equipped weapon
   (inventory.c:484-492). VR maps onto both, and the original's silent auto-select is handled explicitly (§4, C2-C3).
5. **One act, one call.** Each finished physical act ends in exactly one of the original's calls. A partial act calls
   nothing.
6. **The original draws, the world holds.** Every screen element of the original is drawn by the original's own
   drawing code into a texture. That texture goes on a physical surface: a cuff, the journal's cover, a film frame.
   VR chooses the surface, never what is on it.
7. **The faithful layer amplifies, it never pre-empts.** In the 1:1 layer, light, sound, haptics and physics make the
   original's events land harder, at the moment the original fires them. They never fake an event that didn't fire.
   Phase-2 features (§14) may go further, and each one switches off.
8. **The logic owns your position; VR owns your camera.** The original's position, collisions, falls and timings stay
   1:1. The headset never receives the original's camera effects: the bob, the pitch nudge, forced turns or the full
   screen flash (§6.2).
9. **Every layer switches off.** One switch per system, all on by default in VR. With all of them off, you get the
   original's interface and look in the headset, bit for bit.

## 3. The game: loops, tiers, beats

### 3.1 The loops
- **Seconds: Light, Look, Reach.**
  - *Light:* raise the lamp toward where you want to see. The shadows move with your hand, not your head.
  - *Look:* something answers the light. Brass glints, paper shows its grain, a carving's grooves deepen (§7.4).
    Adam notices what you look at.
  - *Reach:* your hand closes on it, and the original's call fires at the catch.
- **Minutes, the room: Threshold, Listen, Light, Search, Apply, Leave changed.**
  1. A door you open a hand's width first.
  2. The room's own sounds at their places: creatures behind doors sound behind doors.
  3. Sweep it with the lamp, and light its candles.
  4. Search by light.
  5. Apply the item in your hand.
  6. The room keeps what you did, because the original keeps it.
- **An hour, the chapter: Card, Charge, Expedition, Gate, Home.** STUDY1 is the hub: most realms warp back to it. A
  hub you know with your body is VR's strength, and the original's chains turn that knowledge against you as the
  house gets worse (flags 92/318, 287, 373).

### 3.2 Tiers of interaction
Coverage makes a long game uniform, and uniform is tedious in VR. The census generator is not allowed to set the feel
of chapters 3-20. Every interaction is put in one of three tiers:
- **Tier A, signature.** Authored physicality, a unique sound and a unique haptic. Listed by hand per chapter (§12).
  Examples:
  - the first candles
  - the key falling out of the book
  - the Orb door
  - the Mask
  - the MAS6 hand prints
  - turning the Shrive
  - the AQUA1 alchemy
  - the magnifying glass
  - the earplugs and spectacles
  - the Beast candles
- **Tier B, routine.** Doors, switches, pickups. Under a second, one motion, never fiddly. The generator outputs these.
- **Tier C, noticing.** Examine comments. Zero effort, delivered by looking under light (§7.4).

### 3.3 The beat sheet
Every chapter gets one page before it is built. The page lists:
- its 3-5 Tier A handlings;
- the scare beats the original's own walk-in, timer and spawn records drive (§8.9);
- the routine interactions that must be fast.

The owner's headset pass checks each chapter against its page.

### 3.4 Survival horror (owner, 2026-12-05: "this game will be easy as fuck in vr")
Hands, aim and stereo make a 1996 mouse game easier, and the enemies are not to be touched. Pressure therefore comes
from what the player carries and handles:
- **Light is scarce** (V7): oil runs down, refills are placed, matches are the last resort.
- **Ammunition is physical** (V6): a pouch of four magazines, a box to refill from by hand, reloads that take real
  time under pressure.
- **Hands are full:** the lamp, the weapon and the act in front of you compete for two hands (§1).
- **No HUD:** health on the cuff, ammo in the gun, nothing floating (§9).

All of it is tuned in the owner's headset pass of chapters 1-2 (§18 step 11): the oil per can, can placement, pouch
size and burn rate are data in the `.vri` files, never constants in code.

## 4. The contract between the VR layer and the original

The original's logic is the only authority over game state. The VR layer is an input device and a view. Nothing VR
holds, moves or shows has a logic effect except through the calls below. After every call, VR re-reads the
original's state.

- **C1. One authority.** These belong to the original alone:
  - inventory slots, including the hidden bit;
  - the selected item (`g_selected_item_primary`) and the equipped weapon (`g_selected_item_secondary`);
  - flags;
  - records' enabled and spent bits;
  - doors, object positions, ammo and health.

  Every VR item model is a **view of a slot**. When a slot vanishes, every view of it goes too.
- **C2. Hands map onto the original's two hands.**
  - A weapon drawn in either hand is the equipped weapon (`activate_weapon_item`). Only one can be drawn at a time.
    The shield is a weapon (category 1) unless the owner changes the logic (§19).
  - The selected item lives physically in the **chest quick slot**. Gripping a non-weapon item selects it. Its
    selection persists after you put it away, exactly as the original's does, and the quick slot shows it.
  - Gives re-select or equip (inventory.c:418-434). Removes clear hands (:246-268). RAW 0x42 hides everything and
    empties both hands (raw_commands.c:4940). VR follows each one after the call.
- **C3. Auto-select.** When a test needs a carried item that isn't in hand, the original moves it into the hand,
  stops the chain and plays no refusal line (inventory.c:493-503, raw_commands.c:4651). **Decided (owner,
  2026-12-05):** VR turns on the original's own easy-select option (input.c:520-526; the port's
  `Inventory::SetEasySelect` has no caller yet). Every test then sees only what is held, refusal lines play, and the
  flat oracle runs with the same option for the diff. It is not a player setting.
- **C4. One commit, one entry.** Every VR action calls exactly one of these entries, all already in `src/roth`:

  | VR act | entry |
  |---|---|
  | touch, press, turn, seat | pick (C5) → `ClassifyPick` → `CanUse` → `Activate` (`roth_runtime.cpp:8703, 7888`) |
  | take | the same path (`activate_targeted_object` type 4), then attach only what was given (C7) |
  | examine a world thing | pick → `ClassifyPick` → `CanExamine` → `ExaminePick` (`:8752`), never directly |
  | inspect a held item, open a Readable | port of the item-inspect path with its first-view latch (file_config.c:900-1140) |
  | self-use | `Inventory::UseHeldOnSelf` |
  | combine | `Inventory::CombineHeldWith` |
  | satchel take or stow | `PickUpToCursor` / `CommitHeld` |
  | choice card | `RealmsDialogue::ChoiceAcceptSelected` |
  | draw or holster | `Inventory::WeaponClick` / `EmptyWeaponHand` |
  | fire, swing, strike | the original's fire path, with its lock and ammo; hits through its impact dispatch |

  Self-use, combine, and satchel take or stow run inside an emulated inventory context (C10).

  All of these go through one module, `roth_verbs`, which queues them and runs them at the start of the next tic.
  Nothing else in VR ever calls give, remove, query or `Fire(chain)`.
- **C5. The eye pick.** A commit is legal only if a pick from the **eye** to the touch point finds the record, face
  (band and texel) or object the interactable stands for, at a depth the original's classify allows. The hand decides
  *when*; the eye pick decides *whether* and *what*. This stops a hand reaching round a corner or through a gap the
  eye can't see.
- **C6. The verb belongs to the record.** The original dispatches by record channel:
  - 0x08 object, 0x18 wall, 0x19 floor
  - 0x30-0x32 examine
  - 0x1a-0x1b impact
  - light switch
  - door leaf

  The per-map table stores each interactable's channel. The type (Hinge, Socket and the rest) is only how the hand
  moves. Two traps follow from this:
  - The magnifying glass at AQUA1 #78/#94 is an *examine* with the glass in hand.
  - The ANUBIS #68/#69 doors open on a *strike* with the Chalice.
- **C7. A grab is a request.** World items stay kinematic at the original's coordinates. A grip runs the take; VR
  compares the inventory before and after, and attaches what was **given**:
  - If nothing was given, the hand slips.
  - If the original left the object, it stays.

  The original's takes refuse, start dialogues (the Staff #21 starts act174), give other items (the masks, shield
  and sword: 10 of STUDY1's 28 click→give units) and obey the pickup lock (0x1c ticks).
- **C8. Inert when the original is deaf.** No commit while any of these is true:
  - the pickup lock is live;
  - a choice is open or a line is queued (the original swallows clicks then, game_core.c:613-632);
  - movement is disabled;
  - an inventory modal is up.

  Physics contacts never commit. Only a hand that owns the interactable does.
- **C9. Pause exactly when the original pauses.** That means the inventory verbs, the item close-up, and a choice
  right after a film (game_core.c:865-922).
- **C10. Inventory context.** Verbs the original performs inside its inventory run with its inventory globals set, so
  DBASE100's requeue and close ops behave the same.
- **C11. VR-only state has no logic effect.** Dropped items, the set-down lamp, lit matches, pages and magazines are
  views. A dropped item returns to the coat in any of these cases:
  - after a short time;
  - on a map change;
  - when it falls somewhere unreachable or damaging;
  - whenever the original consults it.

  Re-gripping it never calls take. A save first cancels every uncommitted interaction.
- **C12. Movement.** Room-scale steps go through the movement port and set "moving" as the stick does. Without that,
  walk-ins gated on `+7&4` never fire for a player who walks in on foot (raw_commands.c:2867-2915; STUDY1 #265,
  #558). The player angle is the body yaw. Warps and forced turns release every grip.
- **C13. Weapons.** The equipped weapon fires, through the original's fire lock, ammo and damage. VR cannot out-pace
  the original's rate or hold rounds the original doesn't count.
- **C14. Proof.** Each type ships with a scripted run that drives every instance on chapters 1-2 to its commit. The
  run compares against the flat game driving the same records in the same order:
  - the call trace;
  - bitwise inventory, both hands, flags and record bits after every commit.

  Debug builds also check invariants every tic.

## 5. What the original asks of the player

The census (`tools/chapter_census`) sorts every scripted unit into kinds. Design each kind once and all 44 maps follow.

| kind | count | in VR | type |
|---|---|---|---|
| take item | 194 | pick it up | Grabbable (C7) |
| locked door + key | 21 | key seats in the lock, turns, door opens | Lock + Hinge |
| use item on object | 44 | the item brought to the thing | Socket (touch) |
| place item (taken) | 34 | set it where it belongs | Socket (seat) |
| light with fire item | 6 + candles | flame to wick | Wick |
| switch / lever | 144 | throw, press, pull | Lever / Button |
| light switch | 31 | flick | Button |
| flag-gated use | 71 | as its underlying kind, inert until the flag | its kind (C8) |
| use item on self | 18 recipes | drink, wear, blow, put on | Self-use |
| travel (the Mask) | 5 | press it to your face and let go | Self-use (face) |
| combine | 24 recipes | the two pressed together over the satchel | Combine |
| impact (hit-wall, hit-obj) | 28 with @hand | strike it: the wand tap, the chalice knock, the sword | Strike |
| dialogue | 11 | the film in the room; choose by card or by act | Dialogue |
| examine / comment | ~600 | noticing under light; turning a held thing | Inspect |
| documents | 40 items | paper you unfold, books you open | Readable |
| walk-in | 150 | walking in, by stick or on foot (C12) | none |
| timer, flag-gated event | 15, 42 | the original's, delivered in space | none |
| map transition, chapter card, cutscene | 109, 22, 14 | the blink, film frames (§8.6) | none |
| doors (free, enabled later) | 104 | doors with knobs | Hinge |
| attack / kill | 40 | fight | Weapons |
| carry gate | 14 | carrying is carrying | none |

## 6. The player

### 6.1 Body and input
- **Controllers are the primary input.** The feedback language needs haptics. Hand tracking is not supported for
  combat.
- **Physical hands** chase the controller and collide with the world and with what they hold (§15, `roth_physworld`).
  Weight is subtle on aimed weapons and real on heavy non-weapons (the 2 kg serpents, the Orb). Lag on swords is what
  casual players hate most in Boneworks.
- **Grip poses per type**, not per object: pinch (match, key, page corner), wrap (handle, lever, staff), palm (orb,
  plate), cup (vial). The finger-pose engine is still on this branch (`vr_handpose_math.h`); the pose library is
  content on top of it.
- **A whole body (owner, 2026-12-05: "whole body, look at RS Avatar, our engine supports it").** The full-body
  system already exists in the owner's UZDXREMA engine (`E:\DOOMWork\UZDXREMA\src\r_data`: `vr_body`, `vr_armik`,
  `vr_armsolver`, `vr_avatar`, `vr_avatar_pose`, `vr_rig`, `vr_bodyinfer`, with `vr_rig_selftest`), worked out with the
  RS_Avatar pack (`E:\DOOMWork\RS_Avatar`, its `IK_HISTORY_AND_PHYSICAL_HANDS.md` and body-fix notes). It is **ported**
  onto this branch under the porting rule, with its self-test, not rewritten. This branch already has the finger
  half (`vr_handpose_math.h` cites `vr_avatar_pose.cpp`).
- **The model: Adam Randall.** A human body in Adam's clothes as the game shows them: a canvas coat over an olive-green
  shirt. **The coat opens:** it is rigged with panels per side (front, side-front, side-back, back, plus the pocket
  flaps), so one hand can hold a side open while the other reaches into the lining. That makes the owner's triptych
  coat (§8.2) real. The model must carry a licence that allows it: a ripped game asset does not (§16).
- **Height and scale.** The world is at true scale. The metre comes from the player's measured head height
  (`rothmap.cpp:590-610`; the old 93.5 units-per-metre figure is history). Option: offset to Adam's 1.54 m eye. In VR
  the world is stretched vertically ×1.1462 (`rothmap.cpp:1292`), and physics runs in true metres.

### 6.2 Moving and comfort
The original's camera code must never reach the headset:
- the walk bob (player.c:339-377)
- the pitch nudge (:352-358)
- step snaps
- `turnplayer` (20 uses in chains)
- `WARP` (54)
- the full-screen films

Rules:
- **Stick and room-scale** both drive the original's movement port, and both set "moving" (C12). Comfort settings:
  - snap or smooth turn;
  - vignette strength;
  - teleport as an option, ported from Godot XR Tools (MIT) under the porting rule;
  - a slower default walk, with the original's sprint (`key_toggle_sprint`) on the stick click.
- **Steps:** the eye eases to the new floor over about 120 ms. The logic z snaps as before.
- **Falls over 1 m:** a short vignette during the fall and a haptic thump on landing. The camera never dips.
- **Moving floors and lifts:** the vignette tightens while the floor under you moves.
- **`turnplayer` and `WARP`:** a blink. Fade to black (150 ms), rotate or move the play space to the original's exact
  facing, fade in. Every grip is released.
- **The throne (MAS7)** is a use-floor or use-wall (#7, #33, #14 → act183 → flag 62, which gates AELF #3). Sitting is
  a fade, or touching the seat; the camera is never dropped into it.
- **Death:** the camera never moves. The lamp drops from your hand and rolls, its light swinging across the floor.
  The view darkens, and the original's record-4 text is drawn on the dark. The original's F9 quickload is a
  controller chord.
- **Seated mode:** a floor offset, the original's crouch (`key_z_crouch`) on a button, and coat slots relative to the
  seated torso. The distance pull is required in seated mode.

## 7. The interaction framework

### 7.1 One model
Every interactive thing in a map is an **Interactable** of one type. The type defines three things:
- how it moves under a hand;
- how it looks, sounds and feels while it moves;
- the one moment it commits.

The hand code only finds the target and grips it. A hand is always in exactly one of four states: free, holding an
item, gripping an interactable, or holding a weapon.

### 7.2 The types

| type | the hand | moves on | commits at |
|---|---|---|---|
| **Grabbable** | holds it freely | the hand (physics) | the grip (a take request, C7) |
| **Hinge** | a knob or a palm on a leaf | the original's door record (§8.8) | the latch drawn: grip and pull or push 3 cm, and the knob turn plays for you |
| **Lever** | throws it | an arc with detents | passing the end detent; one throw = one use; spent levers stay thrown |
| **Slider** | draws it (bookcase leaf, typewriter roller) | a line | the threshold |
| **Dial** | turns it (the clock's hour hand, the lamp's wick wheel) | an axis with detents | **each detent = one use**, never "the target position" |
| **Button** | presses it (switch, plate, hand print) | short sprung travel | bottoming out |
| **Lock** | key into keyhole, wrist turn | the key seats along the hole, then rotates | the seat (the catch); the turn shows yes or no |
| **Socket** | an item set into it | the last 3 cm (small items) or 8 cm (heavy), with a ghost of the seated item inside 15 cm | the seat, or the touch for use-on-object |
| **Wick** | a flame brought to it | none | a 3 cm flame volume overlapping a 2 cm wick volume for 0.3 s; one use per original object |
| **Strike** | a weapon or tool hits it | none | the original's impact dispatch on a real hit (wand tap, chalice knock, blade) |
| **Readable** | unfolds, opens, pages turn | hinged pages | first opened (the item-inspect path with its latch) |
| **Self-use** | brought to its body socket, with a commit motion | none | the commit motion (§7.3) |
| **Combine** | two items pressed together | none | held together 0.3 s with a preview; pull apart to cancel |
| **Inspect** | a held thing turned under light near the eyes | the hand | 0.4 s of *rotation* within 40 cm, never at a self-use socket |
| **Dialogue** | cards, or an act | none | a card poked 1.5 cm, or the act the `.vri` marks as that choice |

The maths for Hinge, Lever, Slider and Dial is ported from VRExpansionPlugin (MIT) under the porting rule, with a
checklist and an engine-free test.

### 7.3 Self-use needs a commitment
Self-use and Inspect must never overlap. Otherwise lifting the Mask to look at it warps you and spends two masks
(`take60 take60 give200 … WARP`). Each self-use item names one body socket and one commit motion:
- **the Mask:** pressed to the face and **let go**; a 0.3 s grace window lets you pull it away;
- **drinks:** tilted past 100° at the mouth;
- **earplugs:** pushed into an ear;
- **spectacles:** slid over the eyes;
- **rings:** slid onto a finger of the other hand;
- **the pipes:** raised to the lips, then blown.

Inspect never fires inside a self-use socket, and self-use never fires on a timer alone.

### 7.4 Noticing (examine in the world)
Examine gates progress, so it can't hide behind a slow pose with no cue. About 70 examine records set flags or test
items. Three need the magnifying glass in hand. 125 target floors.
- **Light reveals.** As the lamp's light falls on an examine target, the material answers: brass catches, paper shows
  its grain, a carving deepens. This is real specular response under real light, not an icon. A plain comment glints
  until it has fired once. A gated one keeps glinting until it fires.
- **Look and Adam notices.** A target that is inside the original's examine reach, lit, and near the centre of your
  view for 0.5 s fires the original's examine, through classify (C4). Adam's line plays in your head, and the
  original's text appears under the target in the original's font.
- **Held items:** turned under light near the eyes (the Inspect type).
- **The magnifying glass:** a real lens (render to texture). The inscription swims into focus as you move it between
  your eye and the wall. Looking through it for 0.5 s is the original's examine with the glass in hand.
- **Repeat lines** are suppressed per target per visit unless the original's chain differs on repeat.

### 7.5 One feedback language
- **The single target only.** Whatever the grab would take, nearest along the palm normal, is the only thing that
  responds. Nothing else in the room reacts.
- **The hand says it first.** Inside 15 cm the hand pre-shapes toward the type's grip, so intent reads from your own
  fingers.
- **The object catches the light:** a specular lift under real light (§7.4). In full darkness, a haptic tick.
- **Gripped:** a haptic tick and the hand closed. No colour change.
- **Moving:** a continuous haptic texture per type (ratchet, grind, drag), plus the original's sound at the thing.
- **Committed:** a firmer pulse and the original's response.
- **Refused:** the object refuses first (the knob rattles, the key stops dead), then the original's line where it has
  one.
- **Fallback switch:** a thin, constant warm-white rim on the single target. It never breathes, and it never relies on
  hue.
- **Never:** beams, rings, floating icons, labels, or amber-to-green colour changes (red-green colour blindness can't
  tell them apart).

### 7.6 How a thing becomes an Interactable
- **Generated from the census, with evidence.** A generator writes candidates per map. Each carries:
  - its record numbers;
  - its channel (C6);
  - a confidence;
  - the data that produced it.

  The data gives exactly:
  - door hinges (doors.c:491-546);
  - socket seats where the chain shows a hidden object (STUDY1 #119 shows obj 22);
  - surface boxes where the record has one;
  - wall switch facings.

  It does **not** give keyholes on whole-face doors (#11 has box 0 0 0 0), levers drawn as pictures, seat
  orientation, grips or mass.
- **Overrides per map** (`vr/<MAP>.vri`, text) fill every gap the data leaves. A flat review tool draws the table over
  the plan view (an extension of `tools/openables -area`), so a map is checked before the headset. Counting the gaps
  per chapter is the real authoring cost, and it is measured first.
- **World and held identity are separate.** Each unit maps to a world model (the mounted mask) and a held item model
  (i24). For 10 of STUDY1's 28 click→give units, the two differ.
- **Surface controls.** A light switch in the original is a patch of wall texture. The table places a 3D control on
  the patch: a toggle, a plate, a ring. The original still dispatches on the wall's record.
- **The reach census.** For every record clickable within the original's reach (horizontal z < 268 units, about
  2.9 m, at any pitch; input.c:1031), the census measures the target's height and the gap a hand must cross. Anything
  a standing player can't touch gets one answer the owner approves:
  - the distance pull, for items;
  - the control placed at a reachable height on the same record, for switches;
  - a step.

## 8. The systems

### 8.1 Holding and the distance pull
- Grip within 15 cm takes a Grabbable (C7). Opening the hand lets go. The single-target rule applies.
- **The distance pull: yes, both hands.** Point the open hand at an item, flick toward you, catch it. It works on
  items only, never world controls. Its range is the original's own reach for that item, and the eye pick applies
  (C5). Statuettes sit up to about 5 m above their floor (census z, *verify*), and seated players can't crouch.
- What you drop falls and stays for a while, then returns to the coat (C11). Physics never moves an untaken world item.

### 8.2 The coat
Places on the body that the hands fall to naturally. They follow a smoothed torso yaw built from head and hands, not
head yaw, so a holster doesn't spin when you look over your shoulder:

| place | holds |
|---|---|
| right hip | the drawn weapon of the pistol class (the Colt, the Gun) |
| left hip hook | the Lamp (§10.3) |
| chest quick slot | **the selected item** (C2) |
| right coat pocket | the matchbox |
| chest pouch | magazines and shells (a view of the original's ammo count) |
| over the shoulder | long weapons (staff, sword, shotgun); the hand must come from behind the head, so adjusting the headset never false-grabs |
| inside chest pocket | **the journal** (§8.4) |
| left coat pocket | **the satchel** (§8.3) |

Left-handed play mirrors every slot. With the whole body (§6.1) the coat is visible and opens like a triptych (the owner's idea):
grip a lapel and swing the side open, and the inside pockets are there.

### 8.3 The satchel (categories 0 and 3: objects and artefacts)
- Pull it from the left pocket and it **hangs open from the shoulder strap at hip height**. No hand holds it, so the
  lamp and gun stay where they are.
- Items stand in the original's tab order (0x7123c = {0,1,3,4,2}, already ported, `roth_inventory.h:427`), newest
  first, about 12 per layer. Layers flick like a card file.
- **Taking** an item selects it (C4 `PickUpToCursor`). **Putting** an item in stores it.
- **Combining** happens over the open satchel.
- **Items without a model** show the original's own picture as a card until they have one (§16).
- **The close-up films** (DBASE300) play in the satchel's lid when you inspect an item there.
- **Pause:** the original pauses for every inventory verb (C9). Each verb (take, stow, combine, self-use) pauses for its instant, as the
  original does. The world runs while you only look: deviation V4 (§14a).
- **Fallback switch:** the original's panel.

### 8.4 The journal (category 2 and category 4: people, topics, documents, menus)
The original already has a journal: its "characters and important info" tab, with 52 topics whose text changes with
flags. Those topics aren't objects; a shelf model of "Your father" is absurd.
- **Adam's notebook**, in the inside chest pocket. Its pages are the original's topics, in the original's order, text
  and font. A new topic arrives with the original's give (act178 `give70`) as a pencil scratch and a warm pulse in the
  chest.
- **Documents** are tucked into the journal after their first reading. The full Readable is always available.
- **Maps** are the original's map items (Map of the House i43, the Tower, Caverns, Mausoleum, the two mazes). The
  original's wireframe automap is a developer feature (automap.c:3) and is not shipped. **Phase 2 (§14):** the
  player's own position drawn on the paper map they hold.
- **The menus live on the inside cover:** the original's options, save and load screens (nine slots with their
  thumbnails, savegame.c), drawn by the original's code (pillar 6). You work them with an index finger, with poke
  travel. The world pauses while the cover page is open. VR settings are on a second page the original never shows.
- **The main menu:** the original's main menu panel on a lectern in the dark front hall, lit by the lamp in your hand.
  Cut-down: the original's panel in black.

### 8.5 Reading
- Notes unfold in two hands, books open and pages turn under a thumb at the corner, maps unfold.
- The words are the original's (DBASE400) in the original's font, rendered through an SDF (`tools/sdffont`) so they
  read at 30 cm on the owner's headset (*verify*).
- Pages are lit by real lights (§10), so in the dark you hold the page to the lamp. Paper has a minimum light so no
  document is unreadable with the lamp on the hip.
- An open book set on any surface stays open, so you can read hands-free.
- Gives inside documents fire on the page the original fires them on: the Book i17 gives key i20 through its
  first-view inspect, so the key slides out of the hollow cover into your palm.

### 8.6 Films and people
ROTH's people are films (173 cutscene entries). "At full height in the room" can't be done from films composited onto
painted backgrounds unless some are keyed (*verify*: decode the GDVs first).
- **A dialogue film plays in a frame in the room**, world-locked where the speaker belongs (Florentine at AELF #3's
  sector, Hawk at ANUBIS #60, Belial at ANUBIS #70). The frame has no border, so the film's edges fade into the dark,
  and the room dims to your lamp around it. The frame's light is cast onto the room from the film's border pixels, so
  the room glows with it. The voice comes from the frame.
- **Chapter cards and story films** play on a large world-locked frame 3 m ahead, with the world faded to black around
  it. Skip by holding both grips for 1 s, never a single button.
- **TUNNWARP**, the Mask's travel film, plays **inside the Mask's eye-holes**, small and world-locked at the face, so
  there is no full-field vection (§7.3).
- **Choices** rise as cards at chest height on the speaker's side, never between your face and the speaker. Where a
  choice *is* an act, the act can choose. The `.vri` marks which choices qualify. The original's choice index fires
  either way. Post-film choices pause the world (C9).
- **Correction to version 1:** act174 ("Take the artefact") gives the Shrive and Staff and warps at once. There is no
  separate lifting afterwards.

### 8.7 Light and fire
Interaction side here; the rendering side is in §10.
- **The Lamp** (§10.3) is never lost. It has three states:
  - **in hand:** full brightness, lit where you hold it;
  - **on the hip hook:** a weaker, wider pool that lets you walk, fight and read at 30 cm;
  - **set down on a surface:** lights the room from there, until you walk away. Then it is back on the hook, lit.

  Its wick wheel (a Dial) turns it down to out, and a match relights it. **With deviation V7 the lamp burns oil**
  (§14a): it runs down, it gutters, and it is refilled from oil cans found in the house. Matches never run out, so you
  are never left with nothing.
- **The matchbox** is never consumed (i16 has no blocks; six @hand tests use it). Matches are unlimited. Strike: any
  fast stroke of the match head across the box's side, within 3 cm. A one-handed option strikes with the thumb. A
  match burns 20 s and gutters, and the flame leans as you move. A lit match counts as i16 for the original's tests
  (it carries its parent item's id).
- **Candles:** one original use per original object. STUDY1 #4 needs two uses on two objects, or chapter 1 stops. The
  other wicks of a candelabra catch on their own from the first.
- **No VR rule may make an original action impossible.** Wind and water never put out a flame in a sector that holds
  a fire-item target (STUDY4 #29/#59/#67, STUDY1 #4/#18/#212). The original has no outdoor or wet marking.
- **Fire burns paper: cosmetic only.** A page held in a flame chars and curls, and the document comes back whole in
  the journal. If burning removed the item, burning the Book unread would lose key i20, which RAQUIA5 #292 needs.

### 8.8 Doors, locks and the house's machinery
- **The door is the original's.** On this branch the leaf is driven by the engine's Hexen door thinker (`DPolyDoor`),
  whose port flags aren't saved (`po_man.cpp:99-103`). It also lacks the original's rules:
  - the door doesn't move while the player is within its box plus 26 units (doors.c:176-200);
  - the record is removed when the door is shut;
  - the dwell is 600 ticks, after which the door closes by itself (18 of STUDY1's 19 door commands).

  **New, engine:** `roth_doors` is the port of `tick_swinging_doors` and its helpers. It is the saved authority. The
  polyobject becomes a display that follows it.
- **Grip the knob, pull or push 3 cm.** The latch draws, with the knob turn animated for you. That is the catch: the
  original's door use fires. A locked door's knob rattles and stops. A door with no latch opens to a palm push.
- **The swing.** Base: after the commit the leaf moves by the original's swing, and the hand rides it with
  resistance and haptics. With deviation V2 (§14a, on by default): `DoorDrive` lets the held leaf take its angle from
  the hand, through the record, which resumes its own tick on release. Peeking is done by leaning through an open doorway.
- **Locks:** the key seats along the keyhole (the catch), then turns with the wrist, clicking each 10°.
- **Levers, the bookcase, the clock:** Lever, Slider and Dial, under §7.2's counting rules.
- **Sockets:** the serpents onto the dais plates (the counter runs 1 to 7, and statuettes on the dais can be taken
  back: #121, #136-#141), the Orb into its door, the Shrive into Aelf's door and the MAS3 recess.

### 8.9 Fear
Built only from what the original fires. The faithful layer adds nothing that didn't happen.
- **Sound first.** HRTF spatial audio (*verify* that the build's OpenAL Soft has it), with occlusion through walls and
  doors.
  - The original plays a chain's sound without a position; VR places it at the record that fired it: the wall, the
    floor's centre, the object.
  - The original's ambient emitters (`play_nearby_sfx_emitters`, player.c:441) and creature sounds come from their
    places.
- **Three voices, kept apart:**
  - Adam: dry, centred, in your head;
  - the film people: from their frame, with the room's reverb;
  - the unseen (the Creator, the tunnel voices): a fixed empty point in the room.
- **The original's timed sequences are the scares.** Each `spawn` is heard at its point before it is seen. Examples:
  - STUDY2 #47, the Letter: `spawn spawn delay60 say delay150 spawn …`
  - STUDY2 #202, the Gun ambush
  - STUDY3 #51, lights out after the first Mask
  - STUDY4 #29, the Beast candles
  - the MAS6 and AELF siege timers
- **The original's light changes land hard** because the light is real: when a chain drops the sector light, the room
  shrinks to your lamp's reach.
- **Never:** forced looks, head-locked faces, fake sounds, fake flickers.

### 8.10 Fighting
Enemies are untouched: behaviour, health, damage, sprites, sounds. Everything happens on the player's side of the
original's hit.
- **Ammo is the original's, exactly.** A firearm's loaded count is its slot quantity. When it can't pay for a shot,
  the original consumes **one whole ammo item** and adds its count (weapon_combat.c:795-818). There are no loose Colt
  rounds and no partial magazines.
  - **Base (all deviations off): one act per ammo item, on empty.** The Colt's slide locks back on empty, which is
    exactly the original's "can't pay". Press the release, the empty magazine drops, seat a magazine from the chest
    pouch, and the slide closes. The counts are identical.
  - **Ultra-real (deviation V6, on by default, owner 2026-12-05):** every magazine is a real object holding real
    rounds. Reload whenever you like, and a part-used magazine goes back into the pouch with its rounds. The pouch
    holds 4 magazines. Every other round you pick up goes into a cartridge box in the satchel, and you refill
    magazines from it by hand, round by round, when it's quiet. **No round is created or lost:** at every moment the
    total (loaded + in magazines + in the box) equals what the original's count would be. A dropped magazine returns
    to the pouch with its rounds (C11).
  - The shotgun takes one loading act per Cartridges item (i48). Which act depends on the gun its close-up film shows
    (*verify*).
  - Round-by-round loading lives only in the quiet refill from the box, never in the middle of a fight, so it reads
    as survival-horror upkeep rather than tedium.
- **Aim is where the barrel points.** The muzzle ray feeds the original's aim, and the damage maths is untouched.
  Shooting round a corner with the hand while the body hides is deviation V3 (§14a).
- **The fire lock is the rhythm.** Every weapon's lock (`g_weapon_fire_lock`) is shown, never hidden or overridden:
  the hammer resetting, a glint along the blade, a haptic tick when it frees.
- **Each weapon:**
  - **Fists:** the fist is closed *before* the swing starts, at a minimum speed, and never while the hand is on an
    interactable.
  - **Sword and Eternity:** a blow counts when the **edge** contacts with speed, **and** the tip has travelled about
    45 cm of arc since the last blow, **and** the lock is free. Contact during cooldown is a glance: a dull clank and
    no call. The physical hand drags in the target, which gives the bite.
  - **Staffs:** charge and release. Hold the trigger and the head brightens and hums for the original's fire
    interval. Releasing during a forward motion fires the original's projectile along the staff. Touching the head to
    a portal stone (STUDY1 #424/#445) is a use, not a cast. Release without motion also fires, for seated and
    one-handed play.
  - **Wand (i150):** a tap of the tip on a wall is the original's strike on that wall. CHURCH1 and the VICAR maps
    have 20+ hit-wall records wanting the wand, many with the Magical Torch (i175) also in hand, so the torch lights
    the wall and the wand taps it.
  - **Chalice (i127, i156):** knock it on the door. ANUBIS #68/#69 open on the strike, and AQUA1 has seven strikes
    (*verify* what they show).
  - **Aelf's Dagger (i19):** thrown. The release velocity aims the original's projectile. Whether it returns is the
    original's rule (*verify*).
  - **Shield (i28):** it is a weapon in the single equipped slot. Strapping it to the forearm alongside a drawn Colt
    is a state the original can't hold, so it is deviation V1 (§14a).
- **Hit feedback that changes nothing:**
  - at the point of impact: the original's particles and blood, and the hit sound placed there;
  - in the hand: recoil, sized per weapon, and a bite pulse for melee;
  - in the light: the muzzle flash is a real light for a frame or two, so every shot in the dark shows you the room
    for an instant;
  - a miss strikes the wall behind, with that wall's own impact.

  Never on the enemy: no flinch, no knockback, no tint, no numbers.

### 8.11 Saves
The original saves anywhere: a quicksave and quickload, plus nine named slots with thumbnails (savegame.c).
- VR keeps exactly that: quicksave and quickload on a controller chord, and the slots on the journal cover.
- A save first cancels uncommitted interactions (C11).
- VR adds only cosmetic coat layout to a save. On load, the hands and quick slot are rebuilt from the selected item
  and the equipped weapon (C2).
- **Autosave at each chapter card** (owner, 2026-12-05), in a VR-only file that never overwrites a player's slot.

### 8.12 Accessibility
- seated play (§6.2)
- one-handed play: every two-handed act has a one-hand form
- left-handed mirroring
- colour-safe feedback (§7.5)
- subtitles placed at their source, never head-locked
- the readable font (§8.5)
- **optional hints** (off by default): after several idle minutes near an unfired gated target, Adam's existing line
  for it replays; no new text

## 9. Diegetic UI: every screen element as a thing

| the original shows | in VR |
|---|---|
| health panel | the original's panel drawn on the inside of the left cuff; turn your wrist to read it |
| low health (below half) | a slow heartbeat in both controllers, and the cuff switches to the original's low-health picture |
| damage flash (palette collapse to dark red, video_display.c:337-362) | 1:1 layer: the original's collapse, the same in both eyes. Phase 2: weighted toward the side the hit came from, plus a thud |
| weapon panel, ammo | the weapon itself (the slide lock, the magazine witness holes), plus the original's weapon panel under the health panel on the cuff |
| held-item icon, corner peek | the item in your hand; the quick slot |
| inventory with tabs | the satchel (categories 0, 3), the journal (2, 4), the body (1) |
| timed messages ("Locked", pickups) | Adam speaks; the original's text under the object for the message's time |
| dialogue choices | cards (§8.6) |
| films, chapter cards | frames (§8.6) |
| options, save and load, settings | the journal's inside cover |
| main menu | the lectern in the front hall |
| crosshair, cursor shapes | none |

## 10. Light and image

### 10.1 What the original actually does
- **The "lantern" bit is lights-out.** Sector word +0x0a bit 1 selects the second shade ramp and turns on the cone
  term (renderer.c:9189-9197). Light switches set it and clear it. STUDY1 starts with 139 sectors in it.
- **The cone** is centred on the *screen* and jittered at 10 Hz by an LCG (renderer.c:13413-13425). It is a flame
  flicker, and it is head-locked by construction. That is challex's "flashlight", and it would be ours.
- **Lit sectors** shade by depth. Standing outside a lights-out sector lowers its light by 13 (collision_physics.c
  1767-1778): built-in dark adaptation.
- **The storm and glow flag** (sector bit 0x40) marks lightning-lit faces: windows and outdoor faces.
- **The Lamp item is not in the shade path.** In the original you are never without light. Darkness beyond 1996's is
  therefore a deliberate difficulty change, made only by deviation V7 (oil), with its own switch.

### 10.2 The model: palette-lit
The port's palette shade runs **after** all lighting (`main.fp:4815`). Dynamic lights, effect lights, brightmaps and
lightmaps are added first and then darkened by the row, so no real light can lift a dark pixel today. **New,
engine:** real lights choose the row.

```
b_amb   = RothRamp[row_ambient]                     the room's own light, from the original's sector data
b_lit   = Σ  I · atten(d) · shadow · max(N·L,0) · flicker      real lights, in ramp brightness
row     = RampInverse(min(b_amb + b_lit, 1))
colour  = rothcmap[ramp + row][texel]               the original's DAS table, as the original indexes it
then    + emissive (after the table, so distance never dims lava or flames)
then    fog slab, beams, bloom, filmic tonemap
```

What goes in:
- **Lit sectors:** the original's row formula, with **radial distance from the head centre** in place of Z along the
  view axis. Z along the view axis (`main.fp:744-747`) makes brightness swim as the head turns.
- **Lights-out sectors:** a darkness floor per map (the cone's edge value), calibrated on the headset. Everything
  brighter comes from real lights.
- **The original's ramps and flash patterns still drive the sector byte**, so every chain that dims or flickers a room
  still does.
- **Options:** "smooth" mixes adjacent rows, while "banded" floors them as in 1996. "Tint" adds coloured light after
  the table, and is off by default.

The 1996 colours stay. The light comes from where the lamp is. Recommended over full true-colour lighting, which
looks like every GZDoom mod. Decided: palette-lit.

**Not a bug on retail data (census 2026-12-05):** the original draws lantern sectors (sector +0x0a bit 1) from the
pack's second ramp only when map metadata +0x16 is non-zero (map_load.c:213-222, renderer.c:9190-9197). That word is
0 in all 44 retail maps, so the original always uses the first ramp there, which is what the port does.

### 10.3 The lamp
- **A hurricane lamp: an omnidirectional flame, not a cone.** Three cheap things make it read as a lamp:
  - its own body in its light: a dark disc below from the fount and a dark ring on the ceiling from the cap;
  - the wire guard as a light cookie, so soft stripes sweep the walls as the lamp turns in your hand;
  - real shadows from the hand, door frames, furniture and enemies (§10.5).
- **Calibrated to the original.** With the lamp at eye height, a surface straight ahead gets the same row the
  original's cone gave at that depth, map by map. This is tested against the oracle with the lamp pinned at the eye:
  within 1 row over 0.5-8 m.
- **Flicker** comes from the original's own LCG, smoothed: ±6-8% intensity and ±0.5 cm flame wander.
- **Readability guarantee:** with the lamp lit, in hand or on the hip, nothing within 3 m of a lights-out room is
  darker than the original's cone drew it.
- **Oil (deviation V7, §14a):** the flame and its light fall as the oil runs low, and gutter at the end. The
  readability guarantee above holds only while the lamp has oil; that is the point of V7.

### 10.4 The other lights, all driven by the original's state
- **Matches:** about 1.5 m radius, very warm, strong flicker, dimming over their 20 s.
- **Candles:** a light switches on with the candle's art swap (the original's 0x0d). A candelabra is one shadowed
  light at the centroid of its lit wicks. **The original's sector ramp becomes the fill, and the flame becomes the key
  light**, so the room comes up as it did in 1996, but from the candles, with shadows.
- **Torches, braziers, fireplaces:** placed from the world census by flame-like art.
- **Windows:** every glow-flag face gets a spotlight just inside it, through a **cookie made from the window texture
  itself**: bright sky texels pass, mullions block. That gives the pools on the floor in challex's best shot, with no
  hand placement.
  - **Lightning:** when the original's storm phase fires, every window light flashes and the furniture's shadows snap
    across the room, on the original's timing.
  - **Shafts:** a volumetric shaft per visible window, at most 4.
- **Lava and emissives:**
  - A per-texture emissive mask is built at load from palette indices the DAS ramp keeps constant (the artist's own
    fullbright), and added after the table.
  - Lava light is a grid of upward effect lights **with falloff by height**, so the bridge's undersides blaze and the
    ceiling 20 m up stays dim. That is the fix for challex's flat orange hall.
  - Heat shimmer, and embers that carry light.
- **Magic:** the Orb is a pale point light in the palm with a slow pulse. Staff bolts are effect lights.
- **Focal points come free:** where a lit sector meets a lights-out corridor, the original's own ambient makes the
  pentagram door glow at the end of the dark hall.

### 10.5 Shadows
Today's shadows are a 1D wall-only map, plus ray tracing against a level mesh built once at load
(`maploader.cpp:3284`) that never sees a swinging door. **New, engine:**
- **A live level mesh:** moved sector planes (from `SectorPlanes`), polyobject doors re-transformed as they move, and
  the original's 3D meshes as instances. It feeds raster shadows and the ray-trace structure.
- **Cube shadow maps:** the lamp at 1024, the next 3 flames at 512, window lights cached and redrawn only when
  something in their box moves. **Sprites cast**, so an enemy's shadow stretches up the wall ahead of it. Soft
  penumbra grows with distance from the occluder.
- Ray-traced lamp shadows stay an option on RT hardware.
- The effects governor gets two new steps: flame shadows 3→1, then the lamp shadow 1024→512.

### 10.6 Darkness, exposure, tonemap
- **The darkness floor is never pure black** for surfaces that can be lit. Headset panels lose 0-3%, which is where
  the original's rows 26-31 live.
- **A first-run calibration:** one of the original's pictures, lit only by the floor; turn it up until it is just
  visible. The result is stored as a VR presentation setting, never written into the owner's shared archived settings
  by code.
- **The original's E-13 rule becomes eye adaptation:** walking into a lights-out room raises exposure about one stop
  over 4 s; walking out drops it over 0.5 s. The meter is **one per frame for both eyes**, applied to the image
  through the filmic tonemap (today exposure only feeds bloom, `hw_postprocess.cpp:2251-2256`). The target is driven
  by sector state as well as luminance, so a match struck at your face doesn't black out the room.
- **Filmic tonemap with pass-through** at the brightest palette colour, so every DAS value is untouched and only
  flames, lightning and lava roll off.
- **Small bloom. No SSAO** (it differs per eye); AO is baked at load. **No screen-edge vignette** in normal play.

### 10.7 Materials and sprites
- **Depth from the 1996 textures without repainting**, generated at load and never written to disk:
  - height from each texel's row-0 brightness, with edges taken only within a DAS colour family, so mortar and panel
    seams read as seams;
  - normals from the height;
  - gloss from a surface-class table, written once by hand (about 300 textures; it also feeds phase-2 damage marks).
  - The palette shader is registered as a normal/specular material, and specular is added after the table, so a
    brass knob catches the lamp.
- **Pixel art up close:** "sharp bilinear" (nearest-looking texels with an anti-aliased edge) and **shading per texel
  before filtering**, which removes today's dither noise at edges (`main.fp:834-841`).
- **Baked AO and bounce at load** into the existing lightmap path, about 25 cm per texel. Corners and the undersides
  of tables darken, rooms gain volume, and it costs nothing per frame.
- **Sprites that don't read as cardboard:**
  - **Grounding:** sprites cast shadows, with a soft contact blob under each.
  - **Facing:** yaw-only, toward the head centre, not each eye. Paintings and wall pieces never turn.
  - **Relief:** parallax relief from the sprite's own alpha and brightness, so each eye sees a different texel, which
    gives real stereo depth with the same art.
  - **Lighting:** per pixel, so the lamp lights the side of a statue that faces it.
  - **Enemies:** decided (owner): relief, per-pixel light and shadows apply to them too; their behaviour and art are
    unchanged.

### 10.8 Atmosphere

| | how | where |
|---|---|---|
| dust motes | GPU particles near the head, visible only where lit | everywhere indoors |
| window shafts | volumetric beams with dust, flashing with the storm | windows |
| ground mist | height fog slab | crypts, graveyard, the Mausoleum |
| lava | shimmer, light-carrying embers, sparse smoke | lava halls |
| fire smoke | smoke volume per room, governed | fireplaces, braziers |
| candle smoke | a wisp when lit and when snuffed | candles |
| water | gloss and normals from its frames; drips | wet sectors |

All of these engine systems already exist on this branch and are unwired for ROTH (`hw_effectlights`, volumetric
beams, fog slab, GPU particles, smoke volume, heat refraction).

### 10.9 Switches and cost
- Master: `vr_look 0` returns today's exact `R_RothShade` path, proven by the existing 2943-vertex oracle shade test.
- Under the master, one switch each: `vr_light`, `vr_light_smooth`, `vr_light_tint`, `vr_shadows`, `vr_materials`,
  `vr_texfilter`, `vr_sprites`, `vr_atmos`, `vr_adapt`, `vr_feedback`, `vr_health`.
- They are set **per view** (§14.0), passed on the command line in tests, and never archived from code.
- Estimated GPU cost at 90 Hz stereo without smoke: 3-5 ms. Reasoning only; the first perf log in STUDY1 sets the
  real budget.

## 11. Sound

Sound is designed where it is used: fear and the three voices in §8.9, the coat in H3, the ear to the door in H8.
The engine work is HRTF through OpenAL Soft and occlusion by the original's door state. Room acoustics from the
level mesh (Steam Audio) wait on the owner.

## 12. Chapters 1 and 2, interaction by interaction

Record numbers are the census's. Tier A rows are marked ★.

### Chapter 1, Shadows (STUDY1)
| the original | VR | type |
|---|---|---|
| start: CHPTR1, items 68, 1, 15, 16 (act 3) | black; a clink at your left hip: the lamp, low; turn its wheel and the hall builds itself out of the dark ★ | Dial (lamp) |
| Colt #416 | lift it off the desk; holster or keep | Grabbable |
| magazines #410 (×3) | pick up, or pull them; into the chest pouch | Grabbable |
| Book i17 #205 | open it with both hands; key i20 slides out of the hollow cover into your palm (first-view inspect) ★ | Readable |
| tall candles #4 (two objects, count to 2) | strike, carry the flame to each wick; the painting rolls up **behind you**, heard at its place; the niche lights ★ | Wick |
| landing candelabra #212 (×2) | match to the wicks | Wick |
| brass Key i21 from the niche #89 | reach in, take it | Grabbable |
| Study door #11 (i21) | key seats (catch, the original decides), turn; knob; push. Card 2 on entering | Lock + Hinge |
| Scrapbook i27, **use-floor #51** | a surface control on the floor patch | Button (surface) |
| ~~typewriter note #29~~ | **removed:** #29 is disabled at load and enabled nowhere; the original never gives it | none |

### Chapter 2, Signs and Portents
| the original | VR | type |
|---|---|---|
| serpent statuettes i4 (loose: #23 #58 #74 #540) | lift each (2 kg) | Grabbable |
| dais plates #119, #124-#129 (count 1→7; take-backs #121, #136-#141) | set a serpent on a plate; it seats; at seven the floor moves under you ★ | Socket (seat) |
| Shield i28 #320 (act128 give28) | take it off the wall; §8.10 decides where it lives | Grabbable |
| Sword i29 #332 | take it off its mount; over the shoulder | Grabbable |
| masks i24-26 (#301, #351, #171) | lift each; into the satchel | Grabbable |
| the bookcase leaf | find it by hand; it gives | Slider / Hinge |
| first creatures (#362, #265) | the Colt; #265 is a walk-in that needs "moving" (C12) | Weapons |
| MAS3 Orb i18 | take it; it lights your arm from the palm | Grabbable + light |
| MAS3 Orb door #4 | set the Orb in the aperture; your light goes into the door; 760 ticks of stone grinding in the dark, felt through both hands ★ | Socket (seat) |
| MAS3 shotgun i38 #107, cartridges #47 | two hands; the lamp goes to your hip | Weapons |
| MAS4 Key i22 → MAUSO1EA #76 | the key into the lock lever, a turn; the walkway | Lock |
| MAS6 timer #29 (spawns until 4 kills #48) | the siege that runs while you work the lever | none (timer) |
| MAS6 lever #20 | a two-handed haul; the lamp on your hip; it wakes #5, #9, #10 ★ | Lever |
| MAS6 #5 (object), #9 #10 (walls) | press your palm into each mark ★ | Button |
| MAS7 throne: use-floor #7, #33, use-wall #14 → act183, flag 62 (gates AELF #3) | touch the seat, or sit (a fade) | Button (surface) |
| MAUSO1EB Staff #21 → act174 | touching the Staff opens the choice; the branch gives the Shrive and Staff and warps | Dialogue |
| winged statues | fight | Weapons |
| AELF #3 Florentine (FLOTRAP films + choices, paused) | the film in a frame where he stands; the cards | Dialogue |
| AELF #80 Aelf's door (Shrive) | seat the Shrive in the mark with both hands; turn it 180° against a ratchet ★ | Lock |
| MAS3 #113 (Shrive at the recess) | the same | Lock |
| card 3 at the sarcophagus wall | frame | film |

## 13. The ten signature scenes

Each is the original's event, unchanged, staged so it could only exist in VR. They are the acceptance scenes for
their chapters.
1. **First light (STUDY1).** Dark, then the lamp at your hip, then the matchbox. The second tall candle catches, and
   behind you the corridor painting rolls up. You hear canvas at its real place before you turn.
2. **The key in the book (STUDY1 #205).** Two hands open the cover, and the key drops into your palm with a weight
   pulse.
3. **The Orb door (MAS3 #4).** The Orb lights your arm. You give your light to the door and stand in the dark while
   the stone grinds past you.
4. **The Mask (i60).** Press it to your face and let go. TUNNWARP plays in the eye-holes. Lift it away and you are
   somewhere else.
5. **Five candles for the Beast (STUDY4 #29).** Five dark wicks, two matches. The BEAST film plays in a frame, the
   blink turns you, 120 ticks pass, and you hear it come. Your right hand holds a matchbox, not a gun.
6. **The alchemy (AQUA1).** All from the original's recipes:
   - grind amber in the mortar;
   - strike flint on the cylinder to light the tinder;
   - fill the water-pipe and fan it until it catches.

   Each combine fires in half a second; the motion is its visual, not a minigame.
7. **Earplugs and spectacles (RAQUIA).** Push the plugs into your ears and the world drops under a low-pass, and the
   carry gates open (RAQUIA5 #84, #140). Slide the spectacles on (#430).
8. **The hand prints (MAS6).** A palm into each mark, a centimetre of give, a grinding haptic. Then the two-handed
   haul while the siege timer spawns behind you.
9. **The magnifying glass (AQUA1 #78/#94).** A real lens, the inscription swimming into focus, and the original's
   examine with the glass in hand.
10. **Home, changed (flag 373, STUDY1 #564).** You walk the house you've known for twenty hours. It relights, and
    your hand is on a familiar knob that doesn't turn.

## 14. Head-turners (phase 2)

Thirty-four new features were pitched against this design and then attacked by a hostile reviewer, who checked each
engine claim in the code. What survived is below. Each has its own switch (`vr_ht_<name>`, never archived), and is
built only after the interaction it serves works end to end (CLAUDE.md rule 4).

### 14.0 The rule that makes Part A possible: the look is set per view
The original's 1:1 look (`vr_look 0`) must be selectable **per view**, not per frame. The headset's eyes then use the
VR look while a lens, a mirror window or the desktop mirror shows the same moment in the 1:1 look.
- The Roth shading state is already per viewpoint (`hw_drawinfo.cpp:1840-1903`, `main.fp:860`).
- But §10.9's switches are global, and `roth_palette_shading` is an archived setting (`roth_palshade.cpp:22`).

So §10's switches are built per view in Slice B (§18 step 3), with today's archived setting kept only as the flat
game's default. Retrofitting this later would mean redoing all of §10.

**Honesty rule:** the "1996 view" in every feature below is **our port's 1:1 path**, which the 2943-vertex test proves
against the original. It is not the original program. The original engine (ROTH.C, 32-bit) cannot follow a live
player: the oracle reads one pose at startup and captures a single frame (`tools/oracle/oracle.c:355-368`). Captions,
trailers and menus say "the 1996 look", never "the 1996 engine".

### 14.1 The list, in build order

| # | feature | what the player gets | depends on | build at (§18) |
|---|---|---|---|---|
| H1 | **Shadow play** | In a dark room, every Colt shot lights the room for two frames with hard shadows, so the creature's shadow is thrown up the wall behind it. Your hands and what you hold cast shadows from a lamp you set down. No afterimage and no white full-field flash (pillar 8). | §10.5's cube shadows, plus the VR hands and held models added as shadow casters | step 3/9: this is the muzzle light of §8.10, part of the core, not an extra |
| H2 | **The Wiring** | Turn a dial and the house shows its own script: faint lines from each switch to the door it opens and from the candles to the painting, pulsing when a chain fires, and a counter's count on its line. First it is the owner's QA lens for the headset pass. Later, an optional hint mode, off by default. | the census chain graph exported per map; the interpreter's trace | step 6, as a dev tool |
| H3 | **The coat you can hear** | Walk and your pockets answer: keys clink, the matchbox rattles, magazines knock in the chest pouch. You know what you carry with your eyes shut. | the inventory; the install's own sounds; panned per slot | step 7 |
| H4 | **Turntable scrub** | Turn a held item near your eyes and its original close-up film scrubs frame by frame with your wrist, in the satchel's lid. Items no one has modelled yet can be held *as their film*, with the frame picked by your viewing angle. | **first a half-day check on the install** that the DBASE300 films are full turns on a background that can be cut out; the GDV decoder (`roth_gdv.cpp`) | step 7 |
| H5 | **The print that covers the load** | Every save also takes a 360° picture from your eye, stored beside the save. To load, you hold the print up and it opens round you as a still world while the original's load runs behind it. The original's save panel stays the interface (pillar 6). | the existing equirect layer (`vk_openxrdevice.cpp:2186`); the journal cover's save panel | step 7 |
| H6 | **The house breathes** | Open a door and the candle flames lean toward it. The dust in your lamplight swirls through the gap, the match in your hand gutters. A stone wall grinding open pushes a breath of grit through the room. Paper you hold to a flame chars and curls (cosmetic, §8.7). | the smoke volume, which is already a fluid sim with impulses (`hw_smokevolume.h`), reused as a coarse air field per room; Jolt soft bodies for cloth | step 8 |
| H7 | **GLASSWIN in the window** | In CHURCH1 the GLASSWIN film (#17) plays *in the stained-glass window*, and its light moves across the floor at your feet. | §10.4's window cookie fed by the film's frames | step 8 |
| H8 | **Ear to the door** | Press your head to a closed door and the muffled room beyond comes clear, so you can place the creature pacing behind it. | the occlusion of §8.9 with a "contact" state within 3 cm of the leaf | with §8.9 |
| H9 | **The streamer's split** | The desktop window shows the headset view beside the same moment in the 1996 look, matched in FOV and eye height, or a smoothed over-the-shoulder spectator view framing the lamp and hands. Every clip is a before-and-after. | 14.0; the existing desktop mirror modes | step 10 |
| H10 | **The Dollhouse** | Unfold the Map of the House (i43) and the house rises off the paper as a table-sized live model: the candles you lit are lit, the doors you opened are open, and a tiny Adam with a tiny lamp stands where you stand. Lean in, lift the roof off. The other five map items do the same for their maps. **No creatures:** the developer automap draws every entity, which would be a radar. | out-of-bounds viewpoints the engine already supports (`r_utility.cpp:850,1088`), drawn through a scaled transform clipped to the paper | step 12 |
| H11 | **The Viewfinder** | A small brass viewer from the coat. Raise it to your eye and you see the room you stand in, from where you stand, in the 1996 look: the palette, the banded light, sprites turning to face you. Lower it and you are back in the lamplit room. | 14.0; a camera texture (mono, from an actor camera, `hw_entrypoint.cpp:732-741`); a person-made model | step 12 |
| H12 | **The keyhole** | Crouch to any of the 21 locks and look through: a small live view of the room beyond, only what an open door would show. | a mono camera texture behind the keyhole model, rendered only while an eye is within 5 cm | step 12 |
| H13 | **The couch guide** | A friend at the monitor sees the 1996 look and holds the mouse. Where they hover, a faint glow appears in the headset player's room, and their examine makes Adam speak the line. They can't walk or take. | H9; `roth_click` (§15.1) as a second input | step 12 |
| H15 | **Breakable dressing** (owner, 2026-12-05) | Shots and blades knock pieces off the original's decorative 3D meshes (urns, clutter) that no record names; the pieces stay for the visit, and the original's map state restores them when you come back | the original's mesh objects with empty record columns (world census); a fracture per mesh kind at load; Jolt bodies for the pieces; never a picture, a creature, or anything a record names | step 10 |
| H16 | **The Museum** (owner, 2026-12-05) | A wing off the main menu, lit by your lamp: a cinema for the 173 films unlocked as the original's gallery unlocks them, with the gallery's titles; plinths with each item's model beside its close-up film; table-top models of the maps (H10's tech) | the gallery bits in the save; DBASE300/DBASE400; a menu-only map built from ROTH's own textures | after chapter 2 |
| H14 | **Answer with your voice** | Say the line on a card out loud. It listens only for the lines on the cards, and a choice that costs (Belial's `health-8000`) still needs a touch. An accessibility option: there are 11 dialogue units in the game. | on-device closed-grammar speech recognition, run only while cards are up | step 12 |

### 14.2 Cut, and why
- **Cross-era saves, and every original-engine sidecar:** the port doesn't load an original `.SAV` into the game; it
  only reads its global half in a test tool (`roth_gameflow.h:300-318`). ROTH.C's loader is live-swap only.
- **The 1996 Lamp** (a cone that turns walls back into 1996): it mixes two depth formulas and a head-locked cone per
  pixel, and the Viewfinder gives the same "then and now" for less.
- **Echoes** (a ghost of your past movement): a presence that never happened, and the DOPPLE premise is unverified.
  It can come back only on the owner's word.
- **The film projected across the room** beyond GLASSWIN: palette-lit light changes brightness, not colour, so a film
  cast as light reads as a grey smear. The world-locked frames of §8.6 stay.
- **The afterimage after a muzzle flash:** full-screen and head-locked, and a photosensitivity risk.
- **The cursor hot-spot lens:** a cursor by another name (pillar 1).
- **Not taken up by the owner (2026-12-05):** Echoes, mixed reality. **Not offered again unless he asks:** drawing a
  rune to cast, water you put your hands in, heart rate and haptic vests, dollhouse mode for the whole game.

### 14.3 The trailer
The STUDY2 #47 letter scare, on the original's own chain:
`give95 +flag400 enable#80 spawn spawn delay60 say delay150 spawn delay30 spawn delay60 spawn delay120 spawn delay300 say`.
1. Strike the match and light the lamp.
2. Set it down; the room comes up in palette-true light with hard shadows.
3. Take the letter and unfold it to the lamp.
4. A shadow slides across the words: the first two spawns, which land **on the same tic as the take**.
5. Drop the letter; the Colt from the hip.
6. Shots light the doorway with the creature's shadow on the wall (H1), with no white flash.
7. Cut to the split: the same moment in the 1996 look (H9).
8. Raise the Viewfinder (H11).
9. The title from the install.

Before storyboarding, check two things in the oracle: where the spawns land, and whether STUDY2 has windows and the
storm. The trailer is cut only from built slices, never staged.

## 14a. Deviations from the original's design

Authorised by the owner for VR's sake. Each one has a switch; with all of them off, the VR game's logic diffs clean
against the oracle (C14), and the flat game never has them.

| # | deviation | why VR needs it | what it changes in the original's terms | switch |
|---|---|---|---|---|
| V1 | **The shield is a thing you fight with.** (a) It stays strapped to the off forearm while a weapon is drawn (a second equipped slot). (b) **A raised shield blocks melee:** a creature's melee hit whose path meets the shield's face gets the shield's armour fraction, the same fraction the original applies only to projectiles (`apply_reduced_damage_to_player`, weapon_combat.c:50-60, called only from entity_ai.c:991), with a clang, sparks and a haptic jolt. (c) **A shield bash** (a hard shove of the shield into a creature) is the original's fist attack, through its fire lock | the original's shield only cuts projectile damage, and few creatures fire; in VR a shield you can't block or shove with is dead weight on your arm | melee damage is reduced when the shield physically meets the blow; the shield and a weapon are worn together; the bash adds a melee attack with the shield on the arm | `vr_dev_shield` |
| V2 | **Doors swing by hand.** After the latch draws, the held leaf takes its angle from the hand through `roth_doors` (`DoorDrive`); the 26-unit freeze doesn't apply to a hand; on release the original's tick resumes from that angle (finish the arc, dwell 600, close) | a door that ignores your hand is the clearest "flat game in a headset" tell there is | the door's angle and its open time follow the hand while held | `vr_dev_doordrive` |
| V3 | **Aim from the hand.** Shots leave the muzzle, so you can fire round a corner with your body behind it | aiming is the hand's job in VR | the original fires from the eye along the view | `vr_dev_handaim` |
| V4 | **The world runs while the satchel is merely open.** Each verb (take, stow, combine, self-use) still pauses for its instant, as the original pauses | a satchel that freezes time breaks presence; a verb that runs DBASE100 outside its pause breaks logic | timers and creatures run while you browse | `vr_dev_satchelrun` |
| V6 | **Real magazines and rounds.** Each magazine holds real rounds; reload any time; the pouch holds 4 magazines; spare rounds live in a cartridge box in the satchel and refill magazines by hand | ultra-real weapon handling is what VR players come for, and a finite pouch is survival-horror pressure | the original tracks whole magazine items and reloads only on empty; V6 keeps a round ledger whose total always equals the original's count, so the original's ammo never disagrees in sum | `vr_dev_realammo` |
| V7 | **The lamp burns oil.** The lamp runs down and gutters; oil cans placed in the maps refill it; matches are unlimited | light as a scarce resource is the strongest survival-horror lever that leaves enemies alone; VR alone would make ROTH easy | the original always lights you; V7 adds new pickups (oil cans, placed by the `.vri` per map) and lets you see less than 1996 when the lamp is dry | `vr_dev_lampoil` |
| V5 | **Reach by hand.** World controls the original lets you click from up to 2.9 m away are touched by hand. Out-of-reach ones get their control moved within reach on the same record, or the distance pull for items | clicking across a room is a cursor; VR is touch | the eye pick (C5) still decides what can be reached; only the distance changes | `vr_dev_reach` |

V2's 26-unit freeze is off for the hand (owner, 2026-12-05). The original's own swing still obeys it.

Any further deviation needs the owner's word and a one-line reason before it enters this table.

## 15. Architecture

### 15.1 Modules
- **Core, 1:1, no VR code.** `roth_runtime`, `roth_gamecore`, `roth_inventory`, `roth_dialogue`, plus two ports that
  the flat game needs anyway:
  - **`roth_click` (new, bug fix):** the original's click dispatch: `run_gameplay_frame`'s cursor gate
    (game_core.c:515-732), `activate_targeted_object` (input.c:1026-1100) and `examine_object_under_cursor`
    (input.c:979-1015), over `PickFrom` / `ClassifyPick` / `Activate` / `ExaminePick`. The crosshair is its first
    caller; VR is its second.
  - **`roth_doors` (new, engine):** the original's door records and tick (§8.8).
- **Bridge, engine side, testable flat:** `roth_verbs`, the only door from VR into the core (C4). It queues requests,
  drains them at the start of the next tic, logs a trace in the oracle's format, and sets easy-select (C3).
- **VR layer, switchable as a whole:**
  - `roth_physworld`: Jolt in true metres. It holds:
    - the static level;
    - sectors moved by 0x03/0x07/0x09 commands as kinematic bodies;
    - door leaves;
    - the original's furniture meshes;
    - portal ghosts.

    It steps on a fixed 90 Hz clock outside the 35 Hz playsim.
  - `roth_hands`: two hand bodies; the four hand states (§7.1); the finger poses.
  - `roth_vri/*`: one file per type, each engine-free with its own test.
  - `roth_vritable`: generator candidates plus `.vri` overrides, with evidence.
  - `roth_lamplight`: the lamp and flame lights; the renderer side lives in `main.fp`.
  - `roth_coat`, `roth_satchel`, `roth_journal`, `roth_readable`, `roth_filmframe`, `roth_dialoguevr`.
  - `roth_vrstate`: the cosmetic save chunk.

### 15.2 Each frame and each tic
```
display frame (90 Hz)                          playsim tic (35 Hz)
xrWaitFrame → predicted grip poses             roth_verbs.Drain → roth_click / Activate / ... (1:1)
roth_hands targets                             roth_doors.Tick (hand drive as input, phase 2)
physworld.Step(1/90) × N                       engine thinkers, actors
Interactables.Advance → at the catch:          physworld.SyncFromTic (movers, given/destroyed items)
  roth_verbs.Post(verb)                        reconcile (C4): hands, coat, sockets from the original
render held and driven things from the latest physics pose (render-time override for door leaves)
```

### 15.3 Ownership
- A hand belongs to one thing at a time.
- Each piece of state has one owner: the door angle is `roth_doors`'s, a loose item's place is physworld's, the
  selection is the core's.
- The original is called only inside a tic, and only through `roth_verbs`.
- **The VR layer is a client of the core.** It adds no fields to core classes. The VR leftovers still in the core
  move out (§17).

### 15.4 Save
- The engine save holds actors, the `roth_doors` records and the `roth_vrstate` chunk, inside
  `SerializeRealmsGlobals`.
- Jolt is rebuilt on load, asleep, and never saved.

## 16. Where the 3D comes from

- **The rule:** a held model is made by a person with a modelling tool, at real size, with its grip marked, from the
  original's close-up films as reference. Never generated, never voxel, never code primitives.
- **How:** Blender on the owner's PC, driven by an agent through a new bridge `blender` action (headless Blender
  Python: model, UV, texture, export). Each model is rendered beside the original's film frames for review, and the
  owner approves each one, and a modeller takes what falls short (decided).
- **The loader (new, engine):** this branch has no glTF loader. It has MD2, MD3, MDL, OBJ, IQM, FBX (ufbx), UE1 and
  voxel. Port a glTF 2.0 loader as an `FModel` beside `models_iqm.cpp`, under the porting rule. Until it lands,
  Blender exports IQM.
- **Before a model exists,** the held item is **the original's own picture of it** on the hand-locked billboard path
  (`Level->Billboards`), with the original's pick box as its collision. Every report says so: "picture in hand, no
  model yet".
- **Models start alongside step 2 of §18**, for the first slice's items only:
  - Key i21
  - the Lamp
  - the matchbox and match
  - the Colt
  - the Book
  - a serpent

  Also the knob, keyhole and toggle from the control kit.
- **The control kit:** about 12 models (three knobs, two keyholes, two toggles, a push plate, a lever arm, a hand
  print, a socket ring, a pull ring), placed on many surfaces by the table.
- **The body (§6.1):** a licensed human model in Adam's canvas coat and olive shirt, with the coat rigged to open.
  The owner sent `jensen_hr_trenchcoat.glb` (2026-12-05). Its coat rig is the right shape: per side it has front,
  side-front, side-back and back bones plus the pocket flaps, so a side can swing open. But it is Adam Jensen from
  *Deus Ex: Human Revolution*, a game asset re-uploaded to Sketchfab under a CC-BY label that its uploader can't
  grant. It also has augmented robot arms and armour plates. **It is used as a reference for the coat's rig layout
  only, never shipped.** The owner is finding a human model and a coat separately.
- **Counts:** about 40 for chapters 1-2, about 120 for the critical path, 159 named items in all.

## 17. Faults in the current base, found by the reviews

These are 1:1 bugs or leftovers. They are fixed at the cause, before anything is built on them.
1. **The flat game can't use objects or door leaves.** `UseFlat` acts only on wall faces and floors
   (`roth_runtime.cpp:7468`). Objects are `+NOINTERACTION` and outside the blockmap. `Activate` (:7888),
   `ActivateObject` (:8001), `ClassifyPick` (:8703) and `ExaminePick` (:8752) have no caller left.
   - The chapter-1 proof fired chains by number (`roth_fire`), which skipped all of it. **Fix:** `roth_click` (§15.1).
     Then prove takes of #416, #205 and #89, the candle #4, and the Study door #11 against the oracle by crosshair,
     and remove `roth_fire` from the proof configs.
   - `ActivateObject` also admits a deviation (:8113-8116): an object bound only to an examine record does nothing on
     use, where the original's type-4 path gives it.
2. **The second shade ramp is never selected** (`tintFlag`, §10.2). **Closed 2026-12-05 by census:** +0x16 is 0 in
   all 44 retail maps, so the original never selects it either; the port matches. Nothing to build.
3. **The door belongs to Hexen's thinker,** with unsaved flags and without the original's freeze, removal and dwell
   rules (§8.8). Fix: `roth_doors`.
4. **VR leftovers in the core:** `Inventory::SetWorn`, read by `Query` and `FindOrAutoselect`
   (`roth_inventory.cpp:359, 445`), and `RealmsTakeable`'s grab and carry state (`realmsgrab.zs`). Fix: out of the
   core, re-derived from the original's hands.
5. **A stale comment** in `roth_inventory.h` ("THE WORN ITEM") points to the removed `roth_vrweapons.cpp`.
6. **Room-scale steps don't set "moving"** (C12). Today that matters only in VR, but it lives in the movement port.

## 18. Order of work

Each step names what proves it.

0. **The original's click, flat** (§17.1). *Proof:* the oracle and the port give the same chain trace for the five
   chapter-1 targets clicked by crosshair, with `roth_fire` gone from the proof configs.
   - **Status (2026-12-05): proven.** `tools/clickproof/run.sh` on the owner's PC run of `click_proof.cfg` against
     ROTH.C headless: 8 of 8 chains run through `run_command_chain` equal (Colt, Book, candles x3, landing x2, Key
     i21), 9 of 9 state dumps equal (inventory, both hands, flags, through the Study door's flag 374), 11 of 11 click
     poses equal. The dispatch itself: `tools/click_test`, 0 differences in 786432 / 129024 / 2000000 cases.
     `restart_flat.cfg` and `click_proof.cfg` carry no `roth_fire`; `restart_flat.cfg`'s 12 click poses also equal
     the original's, and card 2 (#299) does nothing on use in both.
   - Faults found and fixed at the cause on the way: the pick met an object on an axis-aligned box (now its picture's
     plane, on an opaque texel of the image's raw bytes); spoken lines lasted no time with sound off (now the clip's
     length on the game's clock, as the original's driver drains it); the test pose was unrounded and checked with the
     view still on the last pose.
   - **Not done:** the original's cursor-pass rasterisation of objects (640x480, w6 310 / w8 355, edges rounded to
     whole pixels: 0x2a4d0, `rwss_rotated_tail`). The port's world-space picture differs from it only at picture
     edges -- `scan_proof.cfg`: 28, 5 and 24 of 441 cells for the easel, the Colt and a candle, all edge cells, with
     rows equal texel for texel and columns within one. `roth_aim` keeps test poses off edges, and says why.
1. **`roth_doors`** (§17.3), with the shade ramp fix (§17.2) alongside. *Proof:* the angle per tic matches the oracle
   within one step on doors 5, 6 and 11 (open, dwell 600, close, freeze, partner leaf).
   - **Status (2026-12-05): doors in, matched on two doors.** `roth_doors` (ROTH.C doors.c D1-D21 on the original's
     memory) replaces the Hexen thinker; the polyobject only displays the record. `tools/doors_test`: 640000 operations,
     0 differences against ROTH.C's own door code. `door_proof.cfg` on the owner's PC against ROTH.C headless
     (`tools/clickproof/doorcompare.py`): the Study door (0x28e) and the door behind #13 (0x274) enter the pool, close
     and leave it on the same tic as the original, reach full open one tic apart; the freeze holds and releases in both.
   - **Not done:** the double door behind #78 (partner leaf) is not compared: `roth_aim` stands the player in sector
     257/258, not 298 where the trigger face is, and the original's click from there picks nothing (the port's does --
     a pick fault, open). The headless original runs a tick a frame, the port two: angles differ by up to 3 units, a
     test-rig gap left as is.
2. **Slice A, the hardest risk: the Study door by hand**, in the dark, with the lamp in hand.
   - What goes in:
     - `roth_physworld` for STUDY1;
     - `roth_hands` on the 90 Hz clock;
     - `roth_verbs` (Use only);
     - Hinge and Lock;
     - easy-select on;
     - Key i21 as its picture until its model lands.
   - *Proof:* a scripted-pose bridge run (`VRPoseTest_SetHand`): grip the knob, the catch, the chain trace equal to
     the crosshair's for #11, the original's swing, dwell and close. Then a save mid-swing and a reload. Then the
     owner's headset.
3. **Slice B, the lamp:** palette-lit, the lamp light, the live level mesh, and the lamp's cube shadow (§10.2-10.5),
   in the same build as A, so the door is opened in the dark by your own lamp. *Proof:* `vr_look 0` still passes the
   2943-vertex shade test; the calibration test passes within 1 row; a shadow follows a swinging leaf frame by frame
   in a bridge capture.
4. **Slice C, take and place:** Grabbable (C7), Socket (serpents on #119/#124), Wick (#4, #212), Inspect and noticing,
   the pickup-lock queue, the world-and-held identity table for chapter 1. *Proof:* the C14 rig on every chapter-1
   interactable.
5. **Models alongside, from step 2:** the glTF loader, the six slice items and the kit pieces the slice needs.
6. **The generator and overrides for chapter 1;** the reach census and the gap count per chapter; the flat review
   tool.
7. **The body:** port UZDXREMA's body system (`vr_body`, `vr_armik`, `vr_armsolver`, `vr_avatar`, `vr_avatar_pose`,
   `vr_rig`, `vr_bodyinfer`) under the porting rule, with `vr_rig_selftest` passing here, on a stand-in licensed body
   until Adam's model lands. Then **the coat** (opening panels), **the satchel**, **the journal** (with the menus on
   the cover), films in frames, the dialogue cards.
8. **The remaining types** (Lever, Slider, Dial, Button, Strike, Readable, Self-use, Combine), then chapter 2 by its
   beat sheet. Flames, windows and the storm (§10.4). Exposure and calibration (§10.6).
9. **Weapons** on the original's weapon port (`realmsheld.zs`, `roth_actor_weapon.cpp` already publish state): the
   base slide lock and magazine act, then V6's round ledger, pouch and cartridge box (proof: the ledger's total equals
   the original's count after every shot, reload and pickup on a scripted run), V7's oil, the sword rule, staff charge-and-release, wand and chalice strikes, hit feedback.
10. **A performance pass** against budgets set by a perf log taken before step 2. Then materials, sprites and
    atmosphere (§10.7-10.8).
11. **The owner's headset pass** of chapters 1-2 against their beat sheets. Each verdict is fixed or cut before
    chapter 3.
12. **Head-turners (§14)** in the order that section ranks them, after the interactions they serve work end to end.
13. **Chapters 3-20**, each by its beat sheet, then the generator, then overrides.

## 19. Not in this design
- altering enemies' behaviour (owner, 2026-12-04);
- any weapon not ROTH's own;
- any change to what a chain does, which flags it sets or which items it gives or takes, except phase-2 features that
  say so and switch off;
- netplay (REMAROTH is single-player);
- generated or voxel models.

## 20. The owner's decisions (2026-12-05)

| # | question | decided |
|---|---|---|
| 1 | Auto-select (C3) | the original's easy-select on in VR; not a player setting |
| 2 | Body | the whole body, ported from UZDXREMA's body system (§6.1); a licensed Adam model with an opening coat |
| 3 | The satchel's pause | V4: each verb pauses for its instant; the world runs while you browse |
| 4 | The reload | V6: real magazines and rounds, a 4-magazine pouch, a cartridge box, refill by hand |
| 5 | The shield | V1: worn with a weapon, blocks melee, bashes |
| 6 | Doors | V2: swing by hand, the 26-unit freeze off for the hand |
| 7 | Lighting | palette-lit |
| 8 | Enemy sprites | rendered better (per-pixel light, relief, shadows); behaviour and art unchanged |
| 9 | The lamp | V7: burns oil, refills placed, matches unlimited; tuned later |
| 10 | Shooting round corners | V3: allowed |
| 11 | Saves | anywhere, plus an autosave at each chapter card in a VR-only file |
| 12 | Models | both: an agent drafts in Blender through the bridge against the close-up films, the owner approves, a modeller where it falls short |
| 13 | Out-of-reach controls | the control moves within reach on the same record (V5) |
| 14 | Extras | breakable dressing (H15) and the Museum (H16) in; Echoes and mixed reality out |
