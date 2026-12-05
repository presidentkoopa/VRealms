#pragma once
#include "roth_animtrigger.h"
//
// Realms of the Haunting's level logic, running.
//
// roth_commands is the engine-free SPINE -- it walks and executes chains but has
// no idea what a command DOES. This is the other half: it keeps the level's
// parsed logic alive for the session, binds triggers to the geometry they watch,
// and implements the handlers against the live world.
//
// The decoded opcode set is in ROTH_COMMANDS.md; the door behaviour this drives
// is read from doors.c and cited where it is used.
//
// WHAT A HANDLER IS, IN THE ORIGINAL. Read this before adding one. The 0x30780
// dispatch table (transcribed at platform/boot.c:189-205) splits into two very
// different kinds of entry:
//
//   IMMEDIATE handlers do the thing and return -- 0x2f open a door, 0x17 toggle
//   another command, 0x26 set a flag, 0x3b change map.
//
//   REGISTRARS do not do the thing at all. They allocate an ACTIVE EFFECT
//   record and return; the visible behaviour lives in a separate per-frame TICK
//   handler reached through a second table (0x3088c, boot.c:215-229). Every
//   light, texture, height and sector-move opcode is one of these.
//
// So "implement the lighting opcode" is not one function: it is the active-effect
// pool plus its tick. That machinery is NOT built yet, and the registrar opcodes
// are counted as unimplemented rather than approximated. The load report carries
// a per-opcode census saying which is which.
//

#include <stdint.h>
#include <vector>      // SidesWithOpcode
#include <string>      // DefaultStartMap

#include "textureid.h"
#include "vectors.h"   // DVector3, for ActivateLine's hit point
#include "roth_surface.h"   // WallFace, for RegisterWallFace
#include "roth_playermove_engine.h"   // the original's player movement, wired to the engine

struct line_t;
struct sector_t;
class AActor;
struct FLevelLocals;
struct FTraceResults;   // Pick -- by reference only, no layout needed
class  player_t;        // declared as a class in d_player.h:348
class  FSerializer;     // SerializeRealmsGlobals
struct event_t;         // FlowResponder

namespace roth
{

struct Map;
class Log;

// Hand the level's logic to the runtime. Copies what it needs, so the loader's
// Map can go out of scope. Call once per load, before the player spawns.
void BeginLevel(const Map &map, FLevelLocals *level, Log *log);

// Forget it again. Safe to call when no level is active.
//
// The progress FLAGS are deliberately NOT forgotten: they are global and
// persistent in the original (ROTH_COMMANDS.md, "flags, items and dialogue all
// live outside the map") and savegame chunk 6 writes the whole bitmap. Use
// ResetProgressFlags for a new game.
void EndLevel();

// A door panel's polyobject tag, recorded by the loader as it builds them, so a
// command that names a door can find the thing that swings. Keyed by the Realms
// SECTOR index of the doorway.
void RegisterDoor(int rothSector, int polyTag);

// What decides which way a door swings and about which end of its hinge edge
// (setup_door_swing_geometry, doors.c:506-546): the hinge mapping's faceID
// ("marker": 0xFFFE never mirrored, 0xFFFD always, 0xFFFF mirrored when the
// door is opened from the room across corner c3), the Realms sectors across
// the two broad faces c1 and c3, and where vertex1 and vertex2 of the hinge
// face c0 stand in the level. Recorded by the loader, per polyobject tag.
void RegisterDoorSwing(int polyTag, int marker, int sectorAcrossC1, int sectorAcrossC3,
	double v1x, double v1y, double v2x, double v2y);

// Which engine sidedef a Realms face became. Only the loader knows both, and a
// trigger names a FACE while the engine hands us a sidedef, so without this the
// two index spaces never meet.
void RegisterFaceSide(int rothFace, int sideIndex);

// A Realms texture index and the engine texture the loader built for it.
//
// The loader's TextureSet is a local that does not outlive the load, so an
// opcode that repaints a wall at run time cannot resolve an index itself. The
// loader registers every index its command records can name, which is a few per
// map, and the runtime looks up rather than resolving. Call before BeginLevel.
void RegisterTexture(int rothIndex, FTextureID tex);

// The X-mirrored registration of the same index (TextureSet::World, flipped),
// for a command that paints it onto a FLIP_X face. See RegisterWallFace.
void RegisterMirroredTexture(int rothIndex, FTextureID tex);

// THE TEXTURE-ANIMATION TRIGGER (0x25; texture_anim_command_hook, raw_commands.c:1341-1399). The loader names every
// engine texture of an animated Realms picture, frame by frame (the frames are contiguous after `base`); the renderer
// tells the runtime which watched picture it drew, at which frame (AnimTriggerDrawn); the runtime fires the record's
// chain when a drawn picture comes to its last frame. g_animTriggerWatching is non-zero only on a map with a 0x25.
void RegisterAnimFrames(int rothIndex, FTextureID base, int frames);

// The plain (unbaked, masked) picture of a transparent mid piece whose band its sector's TEXTURE_MAP_OVERRIDE sets:
// the runtime re-bands it when a 0x03 ramps the override (RefreshSectorOverride).
void RegisterMidTexture(int rothIndex, FTextureID tex);

// THE WALL RULE'S INPUTS for one face's sidedef, as the loader handed them to
// roth_surface, and per piece (side_t::top / mid / bottom) the picture's shape in
// the wall's terms and whether the loader drew it from a baked image.
//
// A texture swap (0x34, 0x0c) or a shift change (0x0f) then re-runs the SAME rule
// -- WallPieceRule and WallToEngine, with the record's current slots and shifts and
// the sectors' current heights -- instead of writing scales and offsets of its own,
// which is how the loader and the runtime came to disagree before.
struct WallPieceShape { int dimU = 0, dimV = 0; bool baked = false; };
void RegisterWallFace(int rothFace, const WallFace &wf, int texelLength,
	int ownSector, int nbrSector, const WallPieceShape pieces[3]);

// The same, for a FLAT the logic can swap onto a floor or ceiling (0x0a, 0x0b).
// Separate from RegisterTexture because a flat index can be the pack's SKY
// MARKER, which resolves to no texture at all and means "draw the sky here" --
// a distinction the runtime cannot make for itself and must not lose.
//
// `opaque256` travels with the registration because the runtime cannot see the
// artwork -- the loader's TextureSet does not outlive the load -- yet it needs
// the SAME scale rule the loader used. 256x256 opaque flats take an exception
// (2^(s-1) units per texel, and a whole-texel shift unit), and a platform
// rescaled by a different rule than the one it was built with changes
// appearance the moment it moves. That is precisely how the loader's and the
// runtime's copies of this code drifted apart before roth_surface existed.
void RegisterFlat(int rothIndex, FTextureID tex, bool isSky, bool opaque256 = false);

// Which engine sector became the 3D-floor CONTROL sector for a Realms sector's
// mid-platform. Only the loader knows the pairing, and the level logic needs it:
// several opcodes reach a sector's mid-platform through its +0x18 to move the
// slab's heights or swap its faces, and on this side a mid-platform IS a control
// sector's two planes. Without this those paths have nowhere to write.
void RegisterPlatformControl(int rothSector, int ctrlSector);

// An engine sector that must stay lit exactly like a Realms sector: a
// mid-platform's control sector, a door leaf's void room. The loader copies
// light at build time; this keeps run-time light changes (switches, fades,
// the load-time lights-out pass) reaching them too.
void RegisterLightFollower(int rothSector, int engineSector);

// roth_portals: a Realms sector that the loader moved to a region of its own
// (rooms over rooms, joined back by linked line portals). Anything that turns
// a REALMS coordinate known to lie in that sector into an engine position must
// add this: sector centres for warps and arrivals, object positions, a camera
// posed by the diff tools. Nothing is registered, and SectorShift returns false
// with zeros, when the cvar is off or the map has no stacked rooms.
void RegisterSectorShift(int rothSector, double dx, double dy);
bool SectorShift(int rothSector, double &dx, double &dy);
// A Realms x,y to the engine position of the same spot (the pose tools). z,
// when given, picks the storey where rooms are stacked; without it the
// sector that was not moved wins. Returns the Realms sector or -1.
int RealmsToEngineXY(double x, double y, bool haveZ, double z, double &ex, double &ey);
// The ORIGINAL's x,y (a pose file, oracle_shot, the original's memory) to this port's Realms x,y: the map's wrap shift
// added back, 16-bit (Map::wrapShiftX/Y; RAQUIA2 alone, which straddles the wrap). The identity on every other map.
void OriginalToRealmsXY(int &x, int &y);

// The player's health 0x8a0f0, its cap 0x7fe44 and the armour factor 0x81e30
// (DBASE100 op 0x37, the interpreter's) and the pain flash 0x89f3b, for the
// actor rules (roth_actors.h). ONE value each: the game flow's health as the
// command core mirrors it, the core's flash, the interpreter's armour.
int32_t PlayerHealth();
void SetPlayerHealth(int32_t v);
int32_t PlayerMaxHealth();
int32_t PlayerArmour();
int32_t PlayerPainFlash();
void SetPlayerPainFlash(int32_t v);

// begin_object_command_chain (raw_commands.c:1717-1729), for the actor rules:
// the object becomes the command source and the chain of the first live 0x1b
// trigger keyed to its command id runs (the "hit by an attack" channel). Used
// when a creature dies and when a shot lands on a shootable object.
bool FireObjectChain(int rothSector, int rothIndex);
// fire_tracked_object_trigger (raw_commands.c:2966-2996): the player walked into object (sector, index); the first
// live 0x39 keyed to its id (the object table's +0x40 list) fires, through fire_trigger_on_contact.
void FireTrackedObjectTrigger(int rothSector, int rothIndex);
// Whether a Realms door sector's leaf is away from its closed place (swinging
// or open) -- what the original's door pool holds (find_record_by_id,
// renderer.c:1394), which decides whether its renderer looks through it.
bool RealmsDoorOpen(int rothSector);
// For the player movement (roth_playermove_engine.h): a door leaf's four corners as they stand
// (engine space; false when the sector has no leaf of four), the 0x41 shift latched this frame,
// the dialogue freeze (0x83aea busy, 0x83125 gate) and the live map.
bool RealmsDoorLeaf(int rothSector, double xs[4], double ys[4]);
uint32_t RealmsSpeedShift();
void RealmsDialogueFreeze(uint32_t &busy, uint32_t &gate);
const Map *RealmsLiveMap();
// The game's first map (the first entry of ROTH.RES's list): the original takes the movement tuning
// from its metadata only (init_movement_tuning_from_first_map, game_core.c:467, :1071).
std::string RealmsFirstMapName();
// A 0x3c record's +0x0e sound, played at the object by the chain's tail.
void StageObjectChainSound(uint16_t soundPlusOne, int x, int y);

// The player touched a wall or a door leaf. Returns true if this line belongs
// to Realms, in which case the engine's own line activation must not also run.
//
// Hooked at the top of P_ActivateLine: Realms triggers are not Doom line
// specials and must be tested before the engine decides the line is inert.
//
// `activationType` is the engine's own SPAC_* for the event that arrived, and it
// MATTERS: one Realms line can be reached by a use, a walk-over, a bullet and a
// shove, and GAME_core.md §5.2 gives exactly one of those per opcode. This used
// to take the event and discard it, so every binding answered all four.
// `hitpos`, where the caller has one, is the point on the line that was
// touched. It decides WHICH BAND OF THE WALL the hit belongs to -- mid, lower
// or upper -- which a face record's +0x06 selects between. Pass nullptr when
// there is no hit point; the band gate is then skipped rather than guessed.
bool ActivateLine(line_t *line, AActor *who, int side, int activationType,
	DVector3 *hitpos = nullptr);

// Every sidedef carrying a trigger of one opcode, for aiming a test at one.
// The load report prints the same list, but a capture script cannot read it:
// `+exec` runs before the deferred `map`, so a cfg would have to carry sidedef
// numbers copied by hand out of a previous run's log.
std::vector<int> SidesWithOpcode(uint8_t opcode);

// roth_at (a test tool, see roth_runtime.cpp): true while any timed console
// command is still waiting for its tic. rothdiff checks it so a capture batch
// that empties early does not quit before the test's later commands have run.
bool TimedCommandsPending();

// Report where each door leaf ended up after PO_Init, and whether it is sitting
// in a subsector the renderer skips. Call it right after PO_Init; a console
// command cannot do this job, because `+exec` runs before the deferred `map`.
void ReportPolyobjects(FLevelLocals *level);

// Register one line of a door leaf, by sidedef, against the polyobject tag of
// the panel it belongs to.
//
// A leaf is not a Realms FACE -- the loader generates its four lines, so there
// is no face id and no entry in the face-to-sidedef pairing -- but it IS what
// the player clicks to open the door (GAME_core.md §4.5: a type-6 door goes
// straight to toggle_door_open_state, with no trigger and no command chain).
// Without this the leaf is bare one-sided geometry that silently eats the use
// ray, and nothing behind it can be reached either.
//
// roomFace is the Realms face on the ROOM's side of a broad leaf side, or -1
// for a thickness edge. While a door is closed the original has no door
// object at all: what the player sees and clicks is that room face, so a use
// on the leaf is passed on to it and its own trigger opens the door.
void RegisterDoorLeafSide(int sideIndex, int polyTag, int roomFace = -1);

// Give every Realms line a non-zero `special` and its activation bits, so the
// engine's own dispatch sites offer the line to ActivateLine instead of
// deciding it is inert. Returns how many lines it newly marked.
//
// CALL THIS AFTER ANY ENGINE LOAD PASS THAT WRITES `line->special`. BeginLevel
// runs it once, but PO_Init later zeroes the special of every line it collected
// into a polyobject (polyobjects.cpp:431-433) -- which is every door leaf in
// the map -- and the leaves cannot be marked before then either, because
// SpawnPolyobj needs that same special to find them (:221). Idempotent, so
// calling it again is always safe.
int MarkTriggerLines(FLevelLocals *level);

// WHAT FIRES A REALMS TRIGGER, as opposed to what it is bound to.
//
// The two are independent, and three opcodes keyed by a SECTOR are fired by
// three different things (GAME_core.md §5.2 rows 4, 6, 12). Collapsing them is
// what made "wire a caller for FireSectorTriggers" look like a sensible next
// step; it would have fired two floor-click triggers on walking through a
// doorway. Full derivation at EventForOpcode in roth_runtime.cpp.
enum class TrigEvent : uint8_t
{
	None = 0,
	Use,          // left-click: 0x18 on a wall face, 0x19 on a floor
	Examine,      // right-click: 0x32 on a wall face, 0x31 on a floor/ceiling
	Impact,       // an attack or projectile hits a face: 0x1a
	SectorEnter,  // crossing into or out of a sector: 0x13
};

// Fire the sector-keyed triggers on one sector that are waiting for ONE event.
//
// 0x13 wants SectorEnter, 0x19 wants Use (a click on the floor), 0x31 wants
// Examine (a right-click on floor, ceiling or platform). Passing the event is
// mandatory precisely because they share a key space and nothing else.
//
// WHICH CALLERS EXIST: none yet for any of the three. Use and Examine need a
// ray that lands on a FLAT, which P_UseLines structurally cannot provide -- it
// tests lines. SectorEnter needs a sector-transition event. Until those exist
// the bindings are built and inert, and the load report says so per opcode
// rather than letting a bound-but-unreachable trigger read as a working one.
void FireSectorTriggers(sector_t *sec, AActor *who, TrigEvent want);

//==========================================================================
//
// POINTING AT THINGS
//
// ONE RAY, ASKED ONCE, AND IT MAY BE A HAND'S.
//
// P_UseLines walks a two-dimensional path out of the blockmap, so it has no pitch and no
// floor to hit. The original's click is ONE pick under the cursor (render_world_view)
// classifying face, floor, object and door together: this is that pick.
//
// WHY A PLAIN STOP-AT-FIRST TRACE IS NOT ENOUGH, measured: the loader gives a
// Realms face with a sister ML_TWOSIDED and no ML_BLOCKING (rothmap.cpp), and
// Trace() never reports a two-sided line the ray passes THROUGH. So a wall
// trigger on the mid band of any interior wall is invisible to a stop-at-first
// trace at every mask value -- no mask fixes it. P_UseTraverse found them only
// because it offers every line it crosses. This uses Trace's ETraceStatus
// callback with TRACE_Continue to get the same offer, which p_trace.cpp already
// does for SPAC_Impact.
//
// The band comes from FTraceResults::Tier, which the tracer has worked out
// properly, rather than from re-deriving it off a hit height.
//
//==========================================================================

struct Pick
{
	enum Kind : uint8_t
	{
		Nothing,
		WallFace,   // a Realms face -- line + side, with a band
		Flat,       // a floor, a ceiling, or a mid-platform's top or underside
		DoorLeaf,   // a hinged door slab; swings rather than dispatching
		Prop,       // a Realms object -- the 0x08 / 0x30 channel
	};

	Kind      kind   = Nothing;
	line_t   *line   = nullptr;   // WallFace, DoorLeaf
	int       side   = 0;         // which side of it was met
	sector_t *sector = nullptr;   // Flat
	AActor   *actor  = nullptr;   // Prop
	int       leafTag = 0;        // DoorLeaf: the polyobject tag to swing
	DVector3  hitPos = DVector3(0, 0, 0);
	uint8_t   band   = 0;         // mid 0x01, lower 0x02, upper 0x04; 0 = unknown
	double    dist   = 0;
	// Flat only. The original's pick record types (GAME_core.md 4.4): a sector
	// floor is 2, a ceiling 1, a mid-platform top 8 and its underside 7. The
	// trace tells them apart by which plane it met and by its 3D floor.
	bool      ceiling = false;
	const void *ffloor = nullptr; // the trace's F3DFloor*, non-null on a mid-platform
	// Prop only: the picture's texel the ray stopped on (column from the image's left, row from its top), -1 for
	// art that is not Realms bytes. Read by roth_scan, to set against the original's pick record (+6 / +4).
	int       texCol = -1, texRow = -1;
};

// Trace one ray and say what Realms thing is at the end of it. Nearest wins,
// and a hit with no Realms meaning is passed over rather than stopping the
// search. False when the ray meets nothing this port can act on.
bool PickFrom(AActor *who, const DVector3 &start, const DVector3 &dir,
	double range, Pick &out);

// The extent a Realms object's actor is picked and reached by: its sprite's
// rectangle (width and height times its scale, hung from its top offset), or
// for a mesh its radius and height. True for a sprite: then the pick meets it
// on its picture's plane, not this box (RayObject, roth_runtime.cpp). The
// original picks opaque texels; this is coarser and says so (PickFrom).
bool ObjectPickBox(AActor *mo, DVector3 &lo, DVector3 &hi);

// The running level's object record (sector, index) as the logic holds it now -- its art word, its id --
// for presentation that must read the original's state (roth_candles.cpp). Null outside a level or range.
struct Object;


// THE CALLEES OF THE ORIGINAL'S CLICK on a pick (roth_click.h, ActivateTargetedObject's checklist
// A1-A8; roth_click.cpp binds them). Each is the port of one ROTH.C function as the click reaches it.
//
// The pick record's type +1 (1 ceiling, 2 floor, 3 face, 4 object, 6 door, 7/8 platform), 0 for no
// pick; for a type-4 pick its def +9 byte. A shut door leaf is its room face (type 3), an open one 6.
uint8_t PickRecordType(const Pick &p);
uint8_t PickObjectDefFlags(const Pick &p);
// find_unflagged_object_by_key (renderer.c:11074-11094): the left-click directory (category slot 0)
// holds a record not spent whose key is the object's id.
bool PickFindUnflaggedObjectByKey(const Pick &p);
// run_leftclick_object_trigger (raw_commands.c:2920-2970): the first record of the left-click directory
// not spent whose key is the object's id; destroy-on-use; base 2 the light switch, base 8 the chain.
// 0 when no record matched, -1 when one did.
int32_t PickRunLeftclickObjectTrigger(const Pick &p);
// fire_object_use_trigger (raw_commands.c:2787-2800): dispatch_entry_command_trigger (types 3, 2, 8;
// :3010-3093) and, on a match, fire_command_contact_trigger. -1 on a match, else 0.
int32_t PickFireObjectUseTrigger(const Pick &p);
// give_item_by_dbase_id(word[def+4], def) (inventory.c, input.c:1077): the slot given, 0 for none.
int32_t PickGiveItemByDbaseId(const Pick &p);
// destroy_dynamic_entity(def, the pickup-fly scratch) (input.c:1085): the object leaves the world.
void PickDestroyDynamicEntity(const Pick &p);
// toggle_door_open_state(word[rec+0x1c]) (doors.c:905-911, input.c:1087-1098).
void PickToggleDoorOpenState(const Pick &p);
// g_item_pickup_flags & 1 (input.c:1055): an item is still flying to the pack.
bool PickupLockLive();

// THE ORIGINAL'S CLICK IN THE FLAT GAME (roth_click.cpp): the level's state, the mouse's edges (every
// tic, every mode; modal clicks go to the interface), and run_gameplay_frame's click (gameplay, after
// the player's tick). While a level is up the click owns the use key, so P_UseLines leaves it alone.
void ClickBeginLevel();
void ClickEndLevel();
void ClickInput(player_t *player);
void ClickFrame(player_t *player);
bool ClickOwnsUse();

//==========================================================================
//
// THE ORIGINAL'S CURSOR, ON A PICK (roth_click.cpp is its caller)
//
// classify_cursor_target_object (E/input.c:1111-1245) decides, every frame
// with no button down, what the thing under the cursor offers: the cursor
// TYPE (1 nothing, 3 usable, 5 blocked or keyed) and the cursor SHAPE, banded
// by the pick's depth against 600 (use), 2000 (too far) and 5000 (the
// examine probe). run_gameplay_frame (E/game_core.c:515-732) then lets a
// click act only on what that classification allows:
//   examine  (primary)   type 3 or 5, and something to examine (count != 0)
//   use      (secondary) type 3; activate_targeted_object gates depth < 600
//
// THE DEPTH is the original's renderer metric (+0x20 of the pick record).
// MEASURED on the running original (docs/REMAROTH_MEASURED.md 13): depth =
// 2z + 64, z the HORIZONTAL distance from the player's x,y to the picked point
// along the view yaw -- for every kind of target, at every pitch, and planar
// off the view centre too. So the bands are z < 268 (use), < 968 (too far),
// < 2468 (the examine probe), and they are applied here as the original
// applies them: the depth 2z + 64 against 600 / 2000 / 5000.
//
// FOR A HAND, z is measured from the player's x,y along the HAND RAY's yaw.
// The original's yaw is the camera's because its pointer is the camera's
// cursor: z is depth along the axis the pointer looks down. A hand's pointer
// looks down its own ray, and measuring along the head's yaw instead would let
// a hand pointed sideways reach without limit (z = 0 at 90 degrees). From the
// player's x,y, not the hand's, because the original's reach is the body's:
// the player's position is where its camera stands.
//
//==========================================================================

struct CursorClass
{
	uint8_t  recType = 0;     // the pick record's type: 1 ceiling, 2 floor, 3 face, 4 object, 6 door, 7/8 platform under/top; 0 none
	uint8_t  type = 1;        // 0x7e932: 1 nothing, 3 usable, 5 blocked / keyed; 0 a path that writes none (no click acts)
	uint16_t shape = 0x240;   // set_cursor_shape's id
	uint8_t  flags = 0;       // 0x7fdac: bit 1 an examine trigger matched, bit 2 blocked / keyed
	int      examinable = 0;  // 0x7fdb0: examine triggers + an OnInspect block
	bool     outOfRange = false; // 0x7fdb4
	double   depth = 0;       // +0x20, as 2z + 64 (see above)

	// What a click may do, by run_gameplay_frame's rules (roth_cursor.h):
	// activate_targeted_object's own gate is depth < 0x258 (E/input.c:1031).
	bool CanExamine() const { return (type == 3 || type == 5) && examinable != 0; }
	bool CanUse() const { return type == 3 && depth < 0x258; }
};

// The pick record's depth for that z: 2z + 64 (REMAROTH_MEASURED.md 13).
inline double PickDepthOfZ(double z) { return 2.0 * z + 64.0; }

// classify_cursor_target_object on a pick (its decision is roth_cursor.h, engine-free and
// tested against the original's own text by tools/click_test). `depth` is 2z + 64 (above).
CursorClass ClassifyPick(const Pick &p, AActor *who, double depth);


// examine_object_under_cursor (E/input.c:979-1015): the right-click. The
// examine trigger the pick matches (dispatch_entry_command_trigger_b) has its
// DBASE100 record evaluated and its chain run (examine_world_object,
// fire_trigger_on_interact); with none, an object's OnInspect block. True when
// something was examined.
bool ExaminePick(const Pick &p, AActor *who);


// A short name for a log line.
const char *PickKindName(const Pick &p);

// Notice a player crossing into a new sector, and fire that sector's 0x13
// triggers. Call once per tic per player; it compares against the sector seen
// last time and does nothing when it has not changed.
//
// This is the dispatch for the largest unreachable trigger category in the
// game: 23 of STUDY1's 66 bound triggers are 0x13 and none of them could fire
// before. A per-tic comparison is the original's own mechanism -- twe_link_state
// polls the player's position from the per-frame world tick -- so this is not a
// stand-in for a callback that exists somewhere.
//
// Fires on ENTER only, and nothing on the first sighting after a load. Both
// limits are explained at the definition; both are about data not yet read, not
// about the intended design.
void NotifyPlayerSector(int playerNum, AActor *mo);

// One WORLD STEP of Realms' own level logic: the delay countdowns and the
// deferred command queue the original drives from tick_world_effects
// (raw_commands.c:3288). Inert when no Realms level is loaded.
void TickLevelLogic(FLevelLocals *level);

// Wipe the persistent progress flags. A new game, not a level change.
void ResetProgressFlags();

// ---- game flow (roth_gameflow.h holds the rules) -------------------------

// The map a new game starts in: the first entry of ROTH.RES's `maps {` list
// (game_core.c:1062-1068), STUDY1 in the retail game. False when this is not
// the Realms game or its install is not open.
bool DefaultStartMap(std::string &out);

// The engine has just rebuilt a level from a hub snapshot or a savegame.
// Called at the end of FLevelLocals::Serialize when reading.
void LevelRestored(FLevelLocals *level);

// The Realms state a savegame carries beside the level: flags, inventory,
// health, music, the movie gallery, and every visited map's logic. Called
// beside P_WriteACSVars / P_ReadACSVars.
void SerializeRealmsGlobals(FSerializer &arc);

// The menus and the death wait take Esc while one is up (sysCallbacks.WantEscape),
// and their keys -- Esc, Space in the death wait, arrows, Enter, the pad's A/B
// and d-pad -- plus F9/F10 (quicksave, quickload) in play (G_Responder).
bool FlowWantsEscape();
bool FlowResponder(const event_t *ev);
// A dead player asked to respawn (FLevelLocals::DoReborn). True while the
// Realms death wait owns that press: it is a click on the death box instead.
bool FlowRebornRequested(player_t *player);

} // namespace roth
