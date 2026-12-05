# VR Realms of the Haunting: the design

Written 2026-12-05 at the owner's order: "a comprehensive design document to turn this game into a VR game." The
same night he ordered every earlier document and every earlier VR system removed ("start over completely"); this is
the only design, on branch `vr-restart`. The owner's ideas from the old `ROTH_BETTER.md` (the coat, the shelf,
doorknobs, the lantern and matches, paper you unfold) are placed into it.

Nothing in this file is built yet. Status words: **old** (it was built on `baseline` and removed here; that code may be
read as a reference under the porting rule, never copied back wholesale), **new** (to build), **decide** (the owner's
call, section 12).

---

## 1. The concept in one paragraph

You are Adam Randall in a house that should not exist, in the dark, with your own two hands. The 1996 game gave
you a cursor and three verbs: use, examine, inventory. The VR game takes the cursor away. Everything you do, you do
with your hands on the thing itself: you strike the match, you carry the flame, you feel the key catch, you lean on
the door, you unfold the letter and hold it to the lamp to read it, you reach into your coat for the Colt and load it
one round at a time while something drags itself up the stairs. The house is the same house, the story and every
rule are the same, and every chain the original fires still fires; but the game is no longer about choosing an
action, it is about doing it.

## 2. The pillars

1. **No cursor.** No beam, no pointer, no menu over the world, no "use" button. The hands are the only interface.
   The one exception is the deep inventory (section 6.3), which is a thing you hold, not a screen.
2. **The object is real the whole time.** Every interaction is continuous: the thing responds to the hand from the
   first touch to the end, with weight, resistance, sound and light. The original's event fires at the moment the
   action is physically complete (the key fully turned, the plate pressed home), not on a button press.
3. **Light is gameplay.** The house is dark. You carry your light; where you hold it is where you see. Fire is a
   thing you make with your hands and can lose.
4. **What you hold is what you use.** There is no "selected item". The thing in your hand is the item the game tests
   (the original's right-hand item, opcode 0x27). Want to use the brass key? Take it out and hold it.
5. **Logic 1:1 underneath.** Every interaction ends in the original's own call (use, examine, take, place, attack),
   in the same order, with the same flags and items (CLAUDE.md). VR changes how a verb is performed, never what it
   does. The flat game is untouched and stays the oracle.
6. **Every VR layer switches off.** Per the owner's phase-2 rule, the VR presentation sits on the faithful base; with
   it off you are back to the original's interface in the headset. One switch per system, all default ON in VR.

## 3. What the 1996 game asks of the player, and what each becomes

The census (`tools/chapter_census`, run on the retail maps) sorts every scripted unit of the game into kinds. That list is the whole
job: design each kind once, and every instance of it in 44 maps follows.

| the original's kind | count (P units) | becomes in VR | interactable (section 5) |
|---|---|---|---|
| take item (scripted pickup) | 194 | pick it up with your hand | Grabbable |
| locked door + key | 21 | key into the lock, turned, door pushed | Lock + Hinge |
| use item on object (kept) | 44 | hold the item to the thing (key to lock, staff to altar, glass to inscription) | Socket (touch) |
| place / hand over item (taken) | 34 | set it down where it belongs; it seats | Socket (seat) |
| light with a fire item | 6 + every candle | a flame carried to a wick | Wick |
| switch / lever | 144 | throw it with your hand | Lever / Button |
| light switch | 31 | flick it | Button (toggle) |
| use item from the inventory | 6 | do the thing to yourself: drink it, wear it, read it | Self-use |
| travel (the Mask) | 5 | put the mask on your face | Self-use (face) |
| carry gate | 14 | nothing changes: carrying is carrying | none |
| dialogue | 11 | a person at full height in the room; you answer | Dialogue |
| attack / kill | 40 | hit it, shoot it | Weapons |
| doors (free, enabled later) | 104 | doors with knobs, pushed and pulled | Hinge |
| examine / comment | 802 | look at it closely | Inspect |
| item combinations | 24 recipes | put the two together in your hands | Combine |
| documents | many | paper you unfold and read | Readable |

Nothing else exists in the game. If those sixteen work, the whole game works.

## 4. The player

### 4.1 Body and hands
- **Physical hands** (old: `roth_physics` with Jolt, hands that stop at walls). Kept and made the foundation: the
  hand is a body chasing the controller; it collides with the world and with held things. What you hold has mass:
  a book drags, a sword lags, a key does not.
- **Hand poses per grip** (old, in part: `VRHANDPOSE`, `fbx_pinch`). Every interactable type names its grip: pinch
  (match, key, page corner), wrap (handle, lever, staff), palm (orb, plate), cup (vial). New: a pose library, one
  per type, not per object.
- **A body you can see** (decide): arms with IK to the shoulder at minimum, so a reach into the coat is a reach. A
  full body needs an asset nobody has yet (section 9); the arms do not.
- **Height and scale**: the eye at Adam's 1.54 m (kept: the loader's `VR_UnitsPerMeter` 93.5), real crouch (old).

### 4.2 Moving
- Kept through the restart: the stick moves Adam by the original's movement port (step 65, jump, falls unchanged), and
  the headset's own steps in the room move him too. **New:** snap and smooth turn, a comfort vignette, real crouch, and
  teleport as an option, ported from Godot XR Tools (MIT) under the porting rule (an earlier port was removed).
- **New: leaning and peeking are free.** Room-scale head movement already works; the design leans on it: corners,
  keyholes, the gap of a door held ajar.

### 4.3 Seeing in the dark
- The original's lantern cone follows the view. In VR it is replaced (the owner's idea, `ROTH_BETTER.md` §12, §20 on `baseline`): **the light comes from
  the lamp in your hand or on your hip**, not from your eyes. Turn your head and the light stays where the lamp is.
- Where the original lights a sector (the lantern bit), the lamp's light is real there and nowhere else, so the
  original's darkness rules hold.

## 5. The interaction framework (new; replaces the old hand code)

### 5.1 Why a framework and not more hand code
The current code has five overlapping hand systems: `roth_vrpick` (the picker), `roth_worldhands` (pulls, twists,
releases), `roth_handworks` (doors), `roth_gestures` (punch, ward), `roth_held` (match, lamp, book), plus `roth_physics`
and the inventory hand. Each was built to make one interaction work and each decides on its own what a hand is
doing. That is why nothing feels the same twice and why the owner "has no idea what my hands are considering
grabbing". The design replaces all of it with one model:

**Every interactive thing in a map is an Interactable of one type.** The type defines how it moves under a hand,
how it looks and sounds and feels while it does, and the one moment it calls the original. The hand code only finds
the nearest Interactable, grips it, and hands control to the type.

### 5.2 The types

| type | what the hand does | moves on | fires the original when |
|---|---|---|---|
| **Grabbable** | holds it freely | the hand (physics) | it is first taken (the original's take) |
| **Hinge** | pushes/pulls a door, lid, gate | an axis, with limits and friction | the latch is drawn past its catch (door's use) |
| **Lever** | throws it | an arc, with detent at each end | it passes the end detent |
| **Slider** | draws it (drawer, bolt, bookcase leaf) | a line | it passes the threshold |
| **Dial** | turns it (clock hand, wheel) | an axis, with detents | each detent, or the target position (the original's count) |
| **Button** | presses it (switch, plate, hand print) | a short travel, sprung | bottomed out |
| **Lock** | takes a key into it, then turns with the wrist | the key seats along the keyhole, then rotates | the turn reaches the stop (the use with the key in hand) |
| **Socket** | accepts an item set into it (statuette on dais, orb in door, Shrive in recess) | the item snaps along the last 3 cm and seats | it seats (place) or touches (use-with-item) |
| **Wick** | takes a flame | none | flame within 1 cm for 0.3 s (the light chain) |
| **Readable** | unfolds, opens, pages turn | hinged pages | first opened (the original's examine of it) |
| **Self-use** | brought to the mouth / face / wrist | none | held there for 0.5 s (drink, wear, the Mask) |
| **Combine** | one item touched to another in the other hand | none | the two meet (the recipe's OnUse) |
| **Inspect** | anything held close to the eyes, turned | the hand | held within 25 cm of the eyes for 0.7 s (examine) |
| **Dialogue** | a character: look at them; answer by touching what you say (6.6) | none | the choice is touched (the original's choice) |

The motion maths for Hinge, Lever, Slider and Dial is a port of VRExpansionPlugin's (MIT) lever and slider components.
An earlier port existed (`roth_track.h` on `baseline`, removed); the framework ports it again from VRExpansionPlugin's
own source under the porting rule, with its checklist and an engine-free test.

### 5.3 How a thing becomes an Interactable
- **Automatically, from the census.** `tools/chapter_census` already classifies every unit of all 44 maps. A
  generator writes one interactable table per map: record or object → type, axis/extent where the geometry gives it
  (a door's hinge from `SwingDoor`, a lever object's facing), and the original's call. This covers the bulk:
  194 takes, 104 doors, 144 switches.
- **By hand, per map, for the rest:** a small override file per map (`vr/<MAP>.vri`, text) for anything the census
  cannot shape (the Orb door's aperture, MAS6's hand prints, the clock face). Reviewed in a flat test before the
  headset.
- **Surfaces become things.** A light switch in the original is a patch of a wall texture. The interactable table
  gives it a small 3D control placed on the patch (a toggle, a knob, a plate) so the hand has something to hold
  (section 9). The original still dispatches on the wall's record when it fires.

### 5.4 One feedback language
The same signals everywhere, so the player learns them once:
- **Within reach and gripable:** the thing glows in its own silhouette, amber, breathing (old: the glow twin).
  A surface control is a real object now (5.3), so it glows the same way; the light pool on walls (built 2026-12-05)
  is kept only for surfaces with no control.
- **Gripped:** the glow turns green; a haptic tick.
- **Moving under the hand:** continuous haptic texture keyed to the type (a ratchet for a dial, a grind for a key, a
  drag for a door), and the original's own sound where it has one, positioned at the thing.
- **Fired:** a firmer pulse, and the original's response (the door's swing, the line of text, the light).
- **Refused** (locked, wrong item): a double buzz and the original's line, spoken by Adam where DBASE500 has it.
- **Never:** beams, rings, floating icons, text labels on things.

## 6. The systems

### 6.1 Holding
- Grip within reach (15 cm of the palm) takes a Grabbable. No snapping across the room, no sticky grab: you hold
  what you hold, and opening the hand lets go. **decide**: keep a short distance pull (a flick toward you, 1.5 m,
  as Alyx) for items on high shelves and floors. Proposed: yes, off-hand only, items only, never world controls.
- What you let go of falls and stays (old: `roth_physics` loose items, the original never knows where it lies).
  Walk away and it returns to the coat (old).
- **Two hands**: either hand holds anything. The original's right-hand item is whichever item is in a hand when a
  use fires from that hand (old, in part: "a use carries the hand's item").

### 6.2 The coat (the inventory you wear)
The owner's triptych coat (the owner's idea, `ROTH_BETTER.md` §15 on `baseline`) is the design, built in two steps so it does not wait on a body asset.

**Step 1, now: body slots on an invisible coat.** Places on the body you reach to, each with a fixed job:
| place | holds | reach |
|---|---|---|
| right hip | the Colt (or the drawn weapon of that class) | always |
| left inside chest | the item you put there last (quick slot) | always |
| left hip hook | the Lamp | always |
| right coat pocket | the matchbox | always |
| over the shoulder | long weapons: staff, sword, shotgun | always |
| left coat pocket | **the deep inventory** (6.3) | always |
Putting an item into a place: let go of it there. Taking: reach and grip. Every place shows a faint outline of what
it holds when the hand comes near (the glow, on the item's model). Exists in part: the holsters
(`roth_vrweapon.h HolsterRig`), stow over the shoulder.

**Step 2, with a body: the coat itself.** The same places, now on a visible coat that opens like a triptych: one
hand holds a side open, the other reaches across into the lining. Needs the body asset (section 9).

### 6.3 The deep inventory: the satchel
281 items cannot live in pockets. The original's grid becomes a **satchel**: reach to the left coat pocket, grip,
and pull it out; it opens in your hand like a case. Inside, every item you carry stands as its 3D model on shelves,
grouped by the original's own tabs (the tab data at `0x7123c` in the original's executable, still to be read). Take an item off its shelf
and it is in your hand; put an item onto any shelf and it is stored. Close the satchel (bring the lid down) and it
goes back in the pocket. This is the owner's "inventory as a shelf" (the owner's idea, `ROTH_BETTER.md` §27 on `baseline`) carried in the hand.
- The world does not pause (the original's inventory pauses it; **decide**: keep the pause as an option).
- Holding an item from the satchel is selecting it: when you close the satchel with it in your hand, the original's
  inventory has it as the right-hand item (the original's own calls: cell to cursor, cursor to right hand).
- The original's inventory panel stays reachable as the fallback (one switch).

### 6.4 Looking closely (examine)
- Bring anything to your face and turn it: after 0.7 s within 25 cm of the eyes, the original's examine fires and
  Adam says his line (DBASE500), the text shown as a subtitle under the object in the game's font. Exists in part:
  `roth_held` EYES examine.
- Things in the world you cannot pick up (a painting, a corpse, a carving): lean in close and hold your open hand
  toward it, palm out, for 0.7 s. The same examine. No trigger button examines.
- **The close-up films** (DBASE300 GDV turntables) play inside the satchel lid when you inspect
  an item there, as the original showed them in its frame.

### 6.5 Reading
- Every document item is a Readable: notes come out folded and open with both hands; books open and their pages turn
  under a thumb at the corner; maps unfold (the owner's idea, `ROTH_BETTER.md` §21 on `baseline`).
- The words are the original's (DBASE400) set in the original's font onto the page, sharp enough to read at 30 cm.
- Pages are lit by the room: in the dark you hold the page to the lamp to read it.
- The original's examine of the document fires on first opening.

### 6.6 People
- Characters (Florentine, Aelf, Rebecca, the Vicar) stand at full height in the room. They are the original's sprites
  and films; they are not altered (owner: enemies not to be altered; characters likewise until he says).
- **Answering.** The original's choices ("Take the artefact." / "Ignore the voice." / "Leave.") appear as the lines
  written on cards that rise in front of you at hand height, in the original's font. Touch one to say it. No menu, no
  pointer; the cards are things.
- Voices are positional, from the speaker; the Creator's voice comes from a fixed point in the room that has nobody
  in it (the owner's §6 table).

### 6.7 Light and fire
- **The Lamp** hangs on the left hip hook (old) and is taken in either hand by its bail (old). It is the main
  light. Raise it to see; set it down on a table and it lights the room from there; leave it and walk away and you
  are in the dark. **New:** the lamp as a Grabbable you can set on any surface.
- **The matchbox** in the right coat pocket. Take it out, hold it in one hand, strike a match along its side with the
  other (old: the stroke detector). The match burns 20 s and gutters (old). Wind and water put it out (**new**:
  sectors the original marks outdoor or wet).
- **Candles** light wick by wick from the flame (old: per-wick pictures from the install's art, the first wick
  fires the original's lighting chain, the rest catch on their own after 15 s).
- **Fire burns paper** (the owner's idea, `ROTH_BETTER.md` §20 on `baseline`): a note held in a flame chars and is lost from the coat (never a quest
  item; the original's flags never see it). **decide**.

### 6.8 Doors, locks and the house's machinery
- **Doors** (167 swinging doors in STUDY1 alone, `roth_handworks` census) get knobs: a 3D knob placed on the leaf at
  the original's handle side. Grip the knob, turn it (20°), the latch draws, the original's use fires, and the door
  is yours to swing (old, in part: handworks draws the latch half and swings the leaf on its hinge). Let go and it
  keeps its swing. Locked: the knob turns and stops; double buzz; "Locked."
- **Locks**: the key goes into the keyhole on the leaf, seats, and turns with the wrist to its stop (built
  2026-12-05: the key drawn seated and turning, clicks at each 10°; framework replaces it).
- **Levers, chains, bookcase leaves, the clock**: Lever, Slider and Dial types (old, in part, in `roth_worldhands`:
  the pull table, the hour hand).
- **Plates and sockets**: the serpents onto the dais plates, the Orb into its door, the Shrive into Aelf's door and
  the recess: the item, brought near, slides the last 3 cm into its seat and the original's place fires on seating
  (old, in part: THE RELEASE).

### 6.9 Fighting
ROTH's weapons stay ROTH's (owner, 2026-12-04: no RS_VR_Weapons). The enemies are not altered.
- **The Colt**: an M1911 in the hand (old: `roth_coltvr`, the mesh fitted to the grip, magazine drop, cases
  ejected). **New:** loading the magazine round by round from the cartridge box, in the dark (the owner's §6 table).
- **The shotgun**: two hands, the fore-end in the off hand (old), shells loaded one by one into the tube (**new**).
- **The sword**: swung, the original's attack at the contact along the blade (old: `roth_vrweapons`). **New:** the
  swing's speed sets whether it lands at all; a blow below a threshold is a touch, not an attack.
- **The staffs**: the trigger is the original's projectile from the staff's head (old). **decide:** casting by a
  gesture instead of the trigger (a thrust).
- **The fists**: a closed empty hand swung hard at a creature is the original's punch (old).
- **The shield**: on the off forearm whenever carried (old).
- Damage marks on walls by weapon and material (the owner's idea, `ROTH_BETTER.md` §24 on `baseline`) are phase 2 polish, after the interactions.

### 6.10 The body slots for weapons
Weapons draw from the body (old: holsters): the Colt from the right hip, long weapons over the shoulder. Drawing is
the original's weapon click; putting away is `activate_weapon_item(0, 0)` (old).

## 7. Chapters 1 and 2, interaction by interaction

The route is the census's (`tools/chapter_census` and `tools/openables -area`; objects and records as they print them). Every row: what you do, the type,
the assets it needs (section 9 marks them), and what the old code had (reference only).

### Chapter 1, Shadows (STUDY1, the front of the house)
| the original | VR | type | needs | old code |
|---|---|---|---|---|
| start: Matchbox i16, Lamp i15 carried | the lamp on your hip, lit; the matchbox in your right pocket | coat | lamp, matchbox models | lamp hook, models (placeholder) |
| take the Colt #416 | pick it up off the desk; holster it at your hip or keep it | Grabbable | Colt mesh | yes (colt1911) |
| take the magazines #410 | pick each up; slide them into the coat | Grabbable | magazine model | placeholder |
| the Book i17 #205 (first look gives the silver key i20) | pick it up, open it with both hands; the key is inside the cover and drops into your palm | Readable + Grabbable | book model with opening cover, key i20 model | book in both hands, key to palm (`roth_held`) |
| light the tall candles #4 (two objects, count to 2) | strike a match, carry the flame to each wick | Wick | match, flame | yes |
| the corridor painting rolls up; the niche flashes | you hear the painting go; the niche lights from inside | (the original's chain) | none | the niche light (`roth_held`) |
| light the landing candelabra #212 | match to each of five wicks | Wick | none | yes |
| take the brass Key i21 from the niche #89 | reach into the niche, take it | Grabbable | key model | placeholder |
| the Study door #11 (i21 in hand) | key into the lock, turn; knob, push | Lock + Hinge | knob, keyhole | key turn 2026-12-05; door swing |
| optional: the Note i36 #29 at the typewriter | pull the sheet out of the typewriter, read it | Readable | typewriter roller as Slider | the typewriter take (old) |
| optional: the Scrapbook i27 #51 | open it; turn the pages | Readable | scrapbook model | no |
| entering the Study: card 2 | the chapter card plays as the original | (the original) | none | yes |

### Chapter 2, Signs and Portents
| the original | VR | type | needs | old code |
|---|---|---|---|---|
| four serpent statuettes i4 (#23 #58 #74 #540) | lift each off its place; heavy (2 kg) | Grabbable | statuette model | placeholder |
| the dais plates #119, #124-129 | set a serpent on a plate; it slides into its seat | Socket (seat) | plate seat marks | THE RELEASE |
| Shield i28 #320 | take it off the wall; it straps to your off forearm | Grabbable → worn | shield model | worn shield |
| Sword i29 #332 | take it off its mount; over the shoulder | Grabbable | sword model | placeholder |
| three masks i24-26 | lift each off the wall; inspect; into the satchel | Grabbable | three mask models | **none: section 9** |
| the bookcase door | find the leaf by hand; it gives and swings from its edge | Slider/Hinge | none | the bookcase pull |
| the first creatures (#362, #265) | the Colt | Weapons | none | yes |
| MAS3: the Orb i18 (#1/#24) | take it; it lights your arm from the palm | Grabbable + light | orb model, its light | placeholder model |
| the Orb door #4 | set the Orb into the aperture; the stone moves for 760 tics | Socket (seat) | none | THE RELEASE |
| MAS3 shotgun i38 #107, cartridges #47 | take; load shells one by one | Grabbable, Weapons | shotgun mesh | shotgun two-hand |
| MAS4: Key i22 #7 → MAUSO1EA #76 | the key into the lock lever; a turn, then the walkway opens | Lock | lock lever | the twist (30°) |
| MAS6: hand prints #42, #8, #41 | press your open palm into each print | Button | none | THE PRESS |
| MAS6 lever #20 | a two-handed haul on the lever | Lever | none | the pull |
| MAS6 the words at MAUSO1EA #5 (act235) | the choice cards; touch the words to say them | Dialogue | none | dialogue cards: no |
| MAS6 kills #48, timed lever #29 | fight; the lever as above | Weapons, Lever | none | yes |
| MAS7: the throne | sit in it (head drops over the seat, facing out) | (the sit) | none | THE SIT |
| MAUSO1EB: act174, "Take the artefact" | the choice cards; then lift the Shrive and Staff off the altar yourself | Dialogue, Grabbable | shrive, staff models | placeholder |
| the winged statues come alive | fight | Weapons | none | yes |
| AELF #3: Florentine | he stands in the room; answer with the cards | Dialogue | none | dialogue cards: no |
| AELF #80: Aelf's door (Shrive in hand) | hold the Shrive into the door's mark and turn it | Lock (the Shrive as key) | none | the twist (180°) |
| MAS3 #113 (Shrive at the recess) | the same | Lock | none | the twist |
| card 3 at the sarcophagus wall | the original | (the original) | none | yes |

## 8. Architecture

- **What remains after the restart** (branch `vr-restart`): the original's game, 1:1 with ROTH.C: the logic core and
  its use, examine, take and place calls; the original's panels, HUD, dialogue and menus, worked by the crosshair and
  the keys; the original's movement port with the headset's own room moves and the stick as input; the engine's
  headset rendering and controller tracking; Jolt Physics as a library, linked and unused. Every Realms VR system is
  gone: hands, picker, gestures, held objects, candles by wick, VR weapons, the Colt rig, physics hands, item models.
- **Old code as reference only**: `baseline` keeps it all. A type may read the old file that did its job, under the
  porting rule (the source read whole, a checklist, a test), and must be written new against this design.
- **New code**: `roth_vri` (the interactable types, one file each, engine-free where possible with a test like the
  existing `_test` tools), `roth_vritable` (the per-map table: census-generated + `.vri` overrides), `roth_coat`
  (body slots + satchel), `roth_readable` (pages, DBASE400 text on a page mesh), `roth_dialoguevr` (choice cards).
- **One hand owner per tic**: each hand belongs to exactly one interactable or weapon at a time; the framework is the
  only claimant besides weapons.
- **Every type's firing is diffed**: a scripted run per chapter drives each interactable to completion and the trace
  of the original's calls is compared with the flat game's (the existing differential rig).

## 9. Where the 3D comes from

Everything held, and every control on a wall, needs a model. This is the real blocker and it gets a real answer.
- **The rule**: a held model is made by a person with a modelling tool, from the original's close-up films as
  reference, at real size, with its grip marked. Not generated, not voxelled (both rejected by the owner), not built
  from code primitives (the 2026-12-05 placeholders, rejected by the owner and removed).
- **How**: Blender on the owner's PC, driven by an agent through the bridge with a new `blender` action (Blender's
  Python API runs headless: model, UV, texture, export GLB), each model rendered beside the original's film frames for
  review, the owner approving each before it goes in. Or a modeller. **decide**.
- **How many**: the census's progress items plus everything a chapter puts in the hand: about 40 for chapters 1-2,
  about 120 for the whole game's critical path, 281 for every item. The rest can stay pictures in the satchel's
  thumbnails until modelled.
- **World controls** (knobs, keyholes, switches, plates): a small kit of about 12 models (three knobs, two keyholes,
  two toggles, a push plate, a lever arm, a hand print, a socket ring, a pull ring), each placed on many surfaces by
  the interactable table.
- **Bodies**: the arms (any rigged pair; RS Avatar's are on hand), then the coat body when the owner has one.
- **Order**: chapter 1's 12 items and the control kit first, then chapter 2's.

## 10. Order of work

1. **This design**, approved or changed by the owner. Nothing below starts before.
2. **The framework skeleton** with four types (Grabbable, Hinge, Lock, Wick) on chapter 1's route, through the bridge,
   the original's call trace diffed against the flat game.
3. **The coat, step 1** (body slots) and **the satchel**.
4. **The rest of the types** (Lever, Slider, Dial, Button, Socket, Readable, Self-use, Combine, Inspect, Dialogue).
5. **Chapter 2** on the framework.
6. **Models**: chapter 1-2's items and the control kit, by the method the owner picks (9).
7. **The owner's headset pass** of chapters 1-2. His verdicts go into a short list beside this file; each is fixed
   or cut before chapter 3.
8. **Chapters 3-20** by the interactable tables and their overrides, chapter by chapter.

## 11. What is explicitly not in this design
- Altering enemies (owner, 2026-12-04).
- Any weapon not ROTH's own.
- Any change to what a chain does, which flags it sets, or which items it gives or takes.
- Netplay (REMAROTH is single-player).
- Generated or voxel models.

## 12. The owner's decisions
1. Distance pull for items (6.1): yes (off hand, 1.5 m), or no.
2. Arms visible with IK before a full body (4.1): yes or no.
3. The satchel pauses the world (6.3): keep the original's pause, or the world runs.
4. Fire burns notes (6.7): yes or no.
5. Staffs cast by a thrust instead of the trigger (6.9).
6. Models (9): Blender through the bridge by an agent, a modeller, or both.
