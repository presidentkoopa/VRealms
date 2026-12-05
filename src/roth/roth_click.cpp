//
// THE ORIGINAL'S CLICK IN THE FLAT GAME (VR_DESIGN.md §15.1 roth_click, §17.1, §18 step 0).
//
// run_gameplay_frame's click (roth_click.h RunGameplayFrame, the original's own text beside it in
// tools/click_test) run every tic, with this port's function for each of its callees:
//
//   render_world_view               -> PickFrom along the view ray: the crosshair is where the original's
//                                      cursor would be (the view's centre), so the pick is the centre ray
//   classify_cursor_target_object   -> ClassifyPick (roth_cursor.h, tools/click_test)
//   examine_object_under_cursor     -> ExaminePick
//   activate_targeted_object        -> roth_click.h ActivateTargetedObject, over the runtime's
//                                      Pick* callees (roth_runtime.h, checklist 41-46)
//   update_dialogue_choice_highlight, dialogue_voice_force_end -> roth_interface's dialogue at the pointer
//   trigger_weapon_fire             -> ActorsTriggerFire
//   set_cursor_shape                -> kept, for roth_click_debug and the shape a pointer will show
//   clear_corner_peek_icon, update_ui_overlay, compute_view_offsets
//                                   -> the corner peek and the mouse drag: the crosshair sits at the
//                                      view's centre, never in the corner (x, y >= 0x20), so the frame
//                                      never reaches them; logged if it ever does
//
// THE BUTTONS. The original's mouse (poll_mouse_input, input.c:848-870): the left button is the PRIMARY
// edge (0x7e938), the right the SECONDARY (0x7e939). On a usable thing the secondary uses it; on an
// examinable one the primary examines; on nothing the secondary fires the weapon. Here the use key is
// the secondary button and +user1 the primary (the examine key). The engine's own attack key still
// fires through the weapon port's key_fire_weapon (roth_actors_engine.cpp WeaponTick).
//
// MODES. The frame runs only where the original runs it: gameplay (mode 1). A message box, the
// inspect popup and the inventory screen are other modes, and their clicks go to them first
// (InterfaceClickModal), as before.
//

#include "roth_click.h"
#include "roth_runtime.h"
#include "roth_interface.h"
#include "roth_invscreen.h"
#include "roth_actors_engine.h"
#include "roth_cursor.h"
#include "roth_playermove_engine.h"   // PlayerMoveOriginalNow (CLICKAT)

#include "actor.h"
#include "d_player.h"
#include "d_event.h"
#include "g_levellocals.h"
#include "c_dispatch.h"
#include "c_cvars.h"
#include "doomstat.h"
#include "printf.h"
#include <math.h>
#include <algorithm>

CVAR(Bool, roth_click_debug, false, 0)

namespace roth
{

EXTERN_CVAR(Bool, roth_trigger_debug)   // defined inside namespace roth (roth_runtime.cpp)

namespace
{

GameplayFrameState s;
uint32_t prevButtons = 0;
uint8_t pendingPrimary = 0, pendingSecondary = 0;   // roth_click (the test driver)
bool testEdge = false;                               // this tic's edge came from roth_click: log the pose it is taken from
int32_t lastShape = 0x240;
bool active = false;

// The frame's world pick: render_world_view's record, kept for the callees the same frame calls.
struct FramePick
{
	bool have = false;
	Pick pick;
	double depth = 0;
};
FramePick framePick;

// The view's centre ray from the eye, and the original's depth of what it meets: 2z + 64 with z the
// horizontal distance along the view yaw (roth_runtime.h, REMAROTH_MEASURED.md 13).
bool CentrePick(AActor *who, FramePick &out)
{
	out = FramePick{};
	if (who == nullptr || who->player == nullptr) return false;
	const DVector3 start(who->Pos().XY(), who->player->viewz);
	const DAngle yaw = who->Angles.Yaw, pitch = who->Angles.Pitch;
	const DVector3 dir(yaw.Cos() * pitch.Cos(), yaw.Sin() * pitch.Cos(), -pitch.Sin());
	// Anything past the examine probe (depth 5000, z < 2468) classifies as nothing; trace a little past it.
	const double planarSpan = std::max(0.05, pitch.Cos());
	Pick p;
	if (!PickFrom(who, start, dir, 2600.0 / planarSpan, p)) return false;
	out.have = true;
	out.pick = p;
	out.depth = PickDepthOfZ((p.hitPos.XY() - who->Pos().XY()) | yaw.ToVector(1.0));
	return true;
}

struct ActivateOnPick : ActivateCallees
{
	const Pick &p;
	explicit ActivateOnPick(const Pick &pk) : p(pk) {}
	bool    FindUnflaggedObjectByKey() override { return PickFindUnflaggedObjectByKey(p); }
	int32_t RunLeftclickObjectTrigger() override { return roth::PickRunLeftclickObjectTrigger(p); }
	bool    PickupLockLive() override { return roth::PickupLockLive(); }
	int32_t FireObjectUseTrigger() override { return PickFireObjectUseTrigger(p); }
	int32_t GiveItemByDbaseId() override { return PickGiveItemByDbaseId(p); }
	void    DestroyDynamicEntity() override { PickDestroyDynamicEntity(p); }
	void    ToggleDoorOpenState() override { PickToggleDoorOpenState(p); }
};

struct FrameOnEngine : GameplayFrameCallees
{
	player_t *player;
	explicit FrameOnEngine(player_t *pl) : player(pl) {}

	void ClearCornerPeekIcon() override { Printf("roth_click: NOT REACHABLE -- the corner peek (the crosshair is never in the corner)\n"); }
	int32_t UpdateDialogueChoiceHighlight(int32_t, int32_t) override { return InterfaceChoiceHighlight(player); }
	uint32_t RenderWorldView() override
	{
		CentrePick(player->mo, framePick);
		return framePick.have ? 1u : 0u;
	}
	uint8_t RecordType(uint32_t record) override { return record != 0 && framePick.have ? PickRecordType(framePick.pick) : 0; }
	int32_t ClassifyCursorTargetObject(uint32_t) override
	{
		const CursorClass c = ClassifyPick(framePick.pick, player->mo, framePick.depth);
		s.cursorType = c.type;
		s.cursorFlags = c.flags;
		s.cursorCount = c.examinable;
		return c.shape;
	}
	void SetCursorShape(int32_t shape) override
	{
		if (roth_click_debug && shape != lastShape) Printf("roth_click: cursor shape 0x%x, type %d\n", (unsigned)shape, s.cursorType);
		lastShape = shape;
	}
	void DialogueVoiceForceEnd(int32_t, int32_t) override { InterfaceDialogueForceEnd(player); }
	void UpdateUiOverlay() override { Printf("roth_click: NOT REACHABLE -- update_ui_overlay (the corner peek)\n"); }
	void ExamineObjectUnderCursor(uint32_t record) override
	{
		const bool acted = record != 0 && framePick.have && ExaminePick(framePick.pick, player->mo);
		if (roth_click_debug || roth_trigger_debug)
			Printf("roth_click: examine %s (depth %.0f) -> %s\n", framePick.have ? PickKindName(framePick.pick) : "nothing",
				framePick.depth, acted ? "examined" : "nothing");
	}
	int32_t ActivateTargetedObject(uint32_t record, int32_t edx) override
	{
		if (record == 0 || !framePick.have)
		{
			// The pick record type 0 with a type-3 cursor from the frame before: the original's
			// activate_targeted_object reads record +0x20 of a record of type 0; nothing acts.
			if (roth_click_debug) Printf("roth_click: use on nothing\n");
			return edx;
		}
		ActivateIn in;
		in.recType = PickRecordType(framePick.pick);
		in.depth = (int32_t)framePick.depth;
		in.defFlags = PickObjectDefFlags(framePick.pick);
		in.edx = edx;
		ActivateOnPick c(framePick.pick);
		const int32_t shape = roth::ActivateTargetedObject(in, c);
		if (roth_click_debug || roth_trigger_debug)
			Printf("roth_click: use %s (type %d, depth %d, def+9 0x%02x) -> cursor 0x%x\n", PickKindName(framePick.pick),
				in.recType, in.depth, in.defFlags, (unsigned)shape);
		return shape;
	}
	void TriggerWeaponFire(int32_t x, int32_t y) override
	{
		if (roth_click_debug) Printf("roth_click: trigger_weapon_fire(%d, %d)\n", x, y);
		ActorsTriggerFire(x, y);
	}
	void ComputeViewOffsets() override { if (roth_click_debug) Printf("roth_click: compute_view_offsets (the mouse drag; the engine's look owns the view)\n"); }
};

} // namespace

bool ClickOwnsUse() { return active; }

void ClickBeginLevel()
{
	s = GameplayFrameState{};
	// The crosshair: the original's 640x480 cursor at the view's centre (never the corner peek's x, y < 0x20).
	s.mouseX = 320;
	s.mouseY = 240;
	prevButtons = 0;
	pendingPrimary = pendingSecondary = 0;
	framePick = FramePick{};
	active = true;
}

void ClickEndLevel()
{
	active = false;
	framePick = FramePick{};
}

// poll_mouse_input's edges (input.c:848-870), from the use key (secondary) and +user1 (primary), and
// the modes that take a click before the game frame. Every tic, in every mode.
void ClickInput(player_t *player)
{
	if (!active || player == nullptr) return;
	const uint32_t b = player->cmd.buttons;
	uint8_t held = 0;
	if (b & BT_USER1) held |= 1;
	if (b & BT_USE) held |= 2;
	uint8_t prev = 0;
	if (prevButtons & BT_USER1) prev |= 1;
	if (prevButtons & BT_USE) prev |= 2;
	prevButtons = b;
	if ((held & 1) && !(prev & 1)) s.primaryEdge = 0xff;
	if ((held & 2) && !(prev & 2)) s.secondaryEdge = 0xff;
	if (pendingPrimary) { s.primaryEdge = 0xff; pendingPrimary = 0; testEdge = true; }
	if (pendingSecondary) { s.secondaryEdge = 0xff; pendingSecondary = 0; testEdge = true; }
	s.buttonsPrev = held;

	// A mode that is not the game frame's takes the click first (and the edge with it, as
	// handle_cursor_click clears both, dialogue_ui.c:1805-1806).
	if (s.primaryEdge && InterfaceClickModal(player, InventoryScreen::PRIMARY)) { s.primaryEdge = 0; s.secondaryEdge = 0; }
	if (s.secondaryEdge && InterfaceClickModal(player, InventoryScreen::SECONDARY)) { s.primaryEdge = 0; s.secondaryEdge = 0; }
}

// run_gameplay_frame's click: once a tic, in gameplay, after the player's tick (game_core.c:874-876).
void ClickFrame(player_t *player)
{
	if (!active || player == nullptr || player->mo == nullptr) return;
	InterfaceDialogueGate(s.dialogueBusy, s.freezeGate, s.dialogueQueueCount);
	s.frameTimeScale = 2;   // two 70 Hz ticks a tic (roth_runtime.cpp ROTH_FRAME_TICKS_PER_TIC)
	s.playerAngle = (uint16_t)((int)floor((player->mo->Angles.Yaw.Degrees() - 90.0) * 512.0 / 360.0) & 0x1ff);   // the movement port's angle (roth_playermove_engine.cpp)
	const bool edge = (s.primaryEdge | s.secondaryEdge) != 0;
	if (edge && roth_click_debug)
		Printf("roth_click: %s%s, cursor type %d, examinable %d\n", s.primaryEdge ? "primary " : "", s.secondaryEdge ? "secondary" : "",
			s.cursorType, s.cursorCount);
	if (edge && testEdge)
	{
		// The pose this click is taken from, in the original's words: what tools/clickproof compares with the
		// original's read-back at the same click (position, sector from the movement port; angle and pitch word
		// from the view the pick uses).
		int ox = 0, oy = 0, oz = 0, oa = 0, osec = 0;
		PlayerMoveOriginalNow(ox, oy, oz, oa, osec);
		const int pitchWord = (int)lround(-player->mo->Angles.Pitch.Tan() * 128.0);
		// ... and the tic it is taken on (tools/clickproof make_script.py replays the original's click there).
		Printf("CLICKAT %d %d %d %d %d %d tic %d\n", ox, oy, oz, s.playerAngle, osec, pitchWord, player->mo->Level->maptime);
	}
	testEdge = false;
	FrameOnEngine c(player);
	RunGameplayFrame(s, c);
}

void ClickRequest(bool primary)
{
	if (primary) pendingPrimary = 1;
	else pendingSecondary = 1;
}

} // namespace roth

// roth_click use | examine -- the click a test drives: the secondary (use) or the primary (examine)
// button's edge on the next tic, at the crosshair, through the same frame as the keys.
CCMD(roth_click)
{
	if (argv.argc() < 2) { Printf("roth_click use|examine -- the secondary or primary button at the crosshair\n"); return; }
	const FString v = argv[1];
	if (v.CompareNoCase("use") == 0) roth::ClickRequest(false);
	else if (v.CompareNoCase("examine") == 0) roth::ClickRequest(true);
	else Printf("roth_click: '%s' is neither use nor examine\n", v.GetChars());
}
