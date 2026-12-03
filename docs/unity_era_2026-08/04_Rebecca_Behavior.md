# Rebecca_Behavior.md
### VRealms — Companion AI Design

## Overview
In the original, Rebecca appears mostly in cutscenes/dialogue. In VRealms she's a persistent,
world-present companion who physically occupies rooms alongside Adam, with two authored behavior
modes gated by whether the player is in combat. The design deliberately avoids open-ended tactical
reasoning — she doesn't "figure out" a room, she executes against hand-placed, hand-tagged content,
which keeps this a sequencing problem rather than an unsolved-AI problem.

## Presence & Story State
- **Present/following** — default state, nav-mesh follow near the player, respecting hardpoints
  (see below) rather than freely pathing to arbitrary points.
- **Absent** — story-driven splits where she leaves the party. These beats likely already exist in
  the original game's command/trigger data (readable via roth-editor) — check there before authoring
  new leave/rejoin logic from scratch. The task is deciding how to *stage* an existing story beat
  physically, not inventing when she comes and goes.
- **Rejoin** — triggered the same way, re-enters follow state at a defined point.

## Hardpoints (authored per room, same workflow as geometry/texture placement)
Two types, placed by hand while building each room:

1. **Idle/Examine hardpoints** — where she goes when not in combat. While idle here, she can execute
   examine motions/interactions with tagged objects in reach (picking things up, looking at them —
   ambient behavior, not player-facing dialogue necessarily).
2. **Defensive/Fallback hardpoints** — positions she can retreat to during combat. Tagged per room,
   not computed at runtime.

## Combat Profile System (the planner)
On entering combat (or a new threat appearing), she builds a short plan from what's actually tagged
in the current room:

> "I am here. There's a lamp near me, a chair further out, another cover spot by the desk. Plan:
> throw the lamp, move to the chair, throw that, move to the desk, then reevaluate."

This is a sequencing pass over pre-tagged, pre-placed content — not a search over the full 3D space.
That constraint is what keeps it buildable.

**Reevaluation triggers** (rebuild the profile, don't blindly finish a stale plan):
- She takes damage
- Current hardpoint becomes compromised (player retreats past her, she gets flanked)
- She runs out of throwables/options in the current plan
- Threat count changes (more enemies enter, or the room clears)

## Object Tagging Requirements
Content authors need to flag, per relevant object/point:
- **Throwable** — usable in a combat plan as a thrown item
- **Cover/hardpoint** — valid fallback position
- **Line-of-sight validity** — a raycast check from hardpoint to current threat, run at profile-build
  time and on every reevaluate, so she doesn't plan a fallback that can't actually see the fight

## Personal Space (VR-specific)
Conversational distance that reads as normal in a flat game reads as invasive in VR, where the
player's body genuinely registers "someone is standing there." Needs real tuning time — likely a
proximity-based fallback so she doesn't idle-hardpoint directly into the player's space.

## Dialogue Integration
Her presence state gates the real-time examine/dialogue system:
- **Rebecca present** — keyword misses on free-speech examine dialogue can redirect through her
  ("I don't follow — try again?") instead of hard-failing.
- **Rebecca absent** — Adam speculates alone on a miss.

Both paths run through the same keyword-matching logic as the rest of the dialogue system (ROTH.C's
original command/dialogue matching, reused for free speech input) — this isn't a separate system.

## Reference Material
- **ROTH.C `entity_ai.c`** — verified original AI logic. Useful as a reference for behavior *style*
  and pacing, but not a direct template — it's written for enemy seek/attack patterns, and Rebecca's
  ally seek/assist pattern is structurally different.
- **roth-editor command/trigger data** — likely already encodes her scripted appear/leave beats.
  Read this before authoring new story-presence logic.

## Open Design Questions (not yet decided)
- How combat-capable is she, and what does her weapon-fire logic actually look like (separate from
  the player's tactile hand-based weapon systems — she doesn't need physical grip mechanics)
- Downed state, and friendly-fire handling if the player can hit her
- The actual set of idle/examine animations available to her
- Minimum/typical hardpoint density per room (how many idle + defensive points does a "normal" room need)
