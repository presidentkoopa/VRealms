#pragma once
//
// THE ORIGINAL'S CLICK, ENGINE-FREE (VR_DESIGN.md §15.1 roth_click, §17.1, §18 step 0).
//
// Two functions of ROTH.C, ported whole as functions of what their callees answer, so that
// tools/click_test can compile THE ORIGINAL'S OWN TEXT of each beside them and compare every
// call and every result:
//
//   run_gameplay_frame         E/game_core.c:515-732    -> RunGameplayFrame
//   activate_targeted_object   E/input.c:1026-1100      -> ActivateTargetedObject
//
// The engine side (roth_click.cpp) supplies the state and binds every callee to this port's
// own function for it: the pick (render_world_view), classify_cursor_target_object
// (ClassifyPick), examine_object_under_cursor (ExaminePick), run_leftclick_object_trigger,
// fire_object_use_trigger, give_item_by_dbase_id, toggle_door_open_state, the dialogue's
// voice end and the weapon's fire.
//
// PORT CHECKLIST, run_gameplay_frame (GC = E/game_core.c). Each item is marked in the code.
//  F1  ebx = 0x240, edx = 0                                       GC:518
//  F2  corner peek: mouse x < 0x20 and y < 0x20 -> timer += scale, clamp 0x19, edx = 1;
//      else timer != 0 -> timer -= scale, <= 0 -> clear_corner_peek_icon     GC:519-534
//  F3  click mode (dev+4) 2 -> ebx 0x268; 1 -> ebx 0x108           GC:535-541
//  F4  no edge and no button held: relative mode, click mode, flags+0xc cleared;
//      edx -> type 3, shape 0x248; else type 0, then the dialogue gate (busy and
//      (freeze >= 0x6ffff or queue)) -> choice highlight: 1 -> 0x248, 2 -> 0x240, else 8;
//      else render_world_view, record type byte: 0 -> type 1, ebx kept; else
//      ebx = classify(record); set_cursor_shape(ebx); clear both edges   GC:542-588
//  F5  an edge pending: primary and count 0 and type 5 -> type 1; else secondary and
//      type 3 -> type 4                                            GC:590-600
//  F6  type != 1 and an edge and dialogue busy: freeze == 0x6ffff -> voice end, shape
//      0x268, buttons_prev+7 = 0, click mode 2; else queue or freeze >= 0x6ffff -> voice
//      end, buttons_prev+7 = 0, shape 0x108, click mode 1          GC:601-625
//  F7  type 3, count 0, edx 0 -> type 1                            GC:626-630
//  F8  the switch on type-1: 1 L16cb1, 2 L16d6a, 3 L16bca, 4 L16c71, 5 L16c14, else
//      L16a74                                                      GC:631-643
//  F9  type 3 (L16bca): ebx 0x270; an edge: edx -> update_ui_overlay, buttons_prev+7 = 0;
//      else console+4 = 0, record = render_world_view, examine_object_under_cursor(record),
//      buttons_prev+7 = 0                                          GC:644-662
//  F10 type 5 (L16c14): ebx 0x268; primary -> L16bca; secondary -> console+4 = 0,
//      buttons_prev+7 = 0, fire mode = 1, trigger_weapon_fire(x or 1, y or 1)   GC:663-676
//  F11 type 4 (L16c71): ebx 0x268; secondary: edx -> L16be9; else console+4 = 0,
//      record = render_world_view, ebx = activate_targeted_object(record, 0x268),
//      buttons_prev+7 = 0                                          GC:677-689
//  F12 type 1 (L16cb1): primary held -> hold counter += scale; relative mode first time:
//      dx = dy = counter = 0, relative = 1; ebx 0x220; counter < 0xc and secondary held ->
//      type 2, saved angle = player angle, L16d6a; secondary edge: fire latch clear ->
//      fire mode 0, trigger_weapon_fire(0, 0), latch = 1; no secondary edge -> latch 0
//                                                                  GC:690-717
//  F13 type 2 (L16d6a): compute_view_offsets, ebx 0x220             GC:718-721
//  F14 L16a74: set_cursor_shape(ebx); clear both edges               GC:569-576
//
// PORT CHECKLIST, activate_targeted_object (IN = E/input.c:1026-1100).
//  A1  depth (rec+0x20) >= 0x258 -> the default edx                IN:1031-1032
//  A2  type 4: def+9 & 0x12 -> edx                                 IN:1036-1037
//  A3  keyed (def+9 & 1): find_unflagged_object_by_key 0 -> edx; run_leftclick 0 ->
//      edx; else 0x268                                             IN:1038-1054
//  A4  pickup lock live -> edx; def+9 & 0x10 -> edx                IN:1055-1056
//  A5  run_leftclick(def) != 0 -> fire_object_use_trigger(record) != 0 ? 0x268 : 0x240
//                                                                  IN:1057-1069
//  A6  give_item_by_dbase_id(render id, def) 0 -> 0x240; else destroy_dynamic_entity,
//      0x268                                                       IN:1070-1086
//  A7  type 6: toggle_door_open_state(rec+0x1c), edx               IN:1087-1098
//  A8  any other type: fire_object_use_trigger(record), edx        IN:1099-1100
//

#include <stdint.h>

namespace roth
{

//--------------------------------------------------------------------------
// activate_targeted_object
//--------------------------------------------------------------------------

struct ActivateCallees
{
	virtual ~ActivateCallees() = default;
	virtual bool    FindUnflaggedObjectByKey() = 0;   // find_unflagged_object_by_key(def)
	virtual int32_t RunLeftclickObjectTrigger() = 0;  // run_leftclick_object_trigger(def)
	virtual bool    PickupLockLive() = 0;             // g_item_pickup_flags & 1
	virtual int32_t FireObjectUseTrigger() = 0;       // fire_object_use_trigger(record)
	virtual int32_t GiveItemByDbaseId() = 0;          // give_item_by_dbase_id(render id, def)
	virtual void    DestroyDynamicEntity() = 0;       // destroy_dynamic_entity(def, the fly scratch)
	virtual void    ToggleDoorOpenState() = 0;        // toggle_door_open_state(word[rec+0x1c])
};

struct ActivateIn
{
	uint8_t recType = 0;      // record +1
	int32_t depth = 0;        // record +0x20, the original's metric
	uint8_t defFlags = 0;     // type 4: def +9
	int32_t edx = 0x268;      // the default cursor code the caller passes (GC:684)
};

inline int32_t ActivateTargetedObject(const ActivateIn &in, ActivateCallees &c)
{
	if (in.depth >= 0x258) return in.edx;                         // A1
	if (in.recType == 4)
	{
		const uint8_t fl = in.defFlags;
		if (fl & 0x12) return in.edx;                             // A2
		if (fl & 1)                                               // A3
		{
			if (!c.FindUnflaggedObjectByKey()) return in.edx;
			if (c.RunLeftclickObjectTrigger() == 0) return in.edx;
			return 0x268;
		}
		if (c.PickupLockLive()) return in.edx;                    // A4
		if (fl & 0x10) return in.edx;
		if (c.RunLeftclickObjectTrigger() != 0)                   // A5
			return c.FireObjectUseTrigger() != 0 ? 0x268 : 0x240;
		if (c.GiveItemByDbaseId() == 0) return 0x240;             // A6
		c.DestroyDynamicEntity();
		return 0x268;
	}
	if (in.recType == 6)                                          // A7
	{
		c.ToggleDoorOpenState();
		return in.edx;
	}
	c.FireObjectUseTrigger();                                     // A8
	return in.edx;
}

//--------------------------------------------------------------------------
// run_gameplay_frame's interaction part
//--------------------------------------------------------------------------

// The globals the frame reads and writes, by the original's names.
struct GameplayFrameState
{
	int32_t mouseX = 0, mouseY = 0;          // 0x707b3 / 0x707b7 (g_mouse_x / g_mouse_y)
	int32_t frameTimeScale = 1;              // g_frame_time_scale
	int32_t cornerTimer = 0;                 // g_corner_icon_saveunder + 4
	int32_t fireLatch = 0;                   // g_corner_icon_saveunder + 8
	int32_t holdCounter = 0;                 // g_corner_icon_saveunder + 0xc
	int32_t clickMode = 0;                   // g_dev_mode_flag + 4
	int32_t fireMode = 0;                    // g_dev_mode_flag + 8
	uint8_t primaryEdge = 0;                 // g_cursor_primary_action_flag 0x7e938
	uint8_t secondaryEdge = 0;               // g_cursor_secondary_action_flag 0x7e939
	uint8_t buttonsPrev = 0;                 // g_mouse_buttons_prev 0x7e929 (bit 0 primary, bit 1 secondary held)
	uint8_t buttonsPrev7 = 0;                // g_mouse_buttons_prev + 7
	uint8_t relativeMode = 0;                // g_mouse_relative_mode
	uint8_t cursorFlags = 0;                 // g_cursor_interaction_flags (+0, the byte classify writes)
	int32_t cursorCount = 0;                 // g_cursor_interaction_flags + 4 (classify's examine count)
	int32_t cursorFlagsC = 0;                // g_cursor_interaction_flags + 0xc
	uint8_t cursorType = 0;                  // g_interaction_cursor_type 0x7e932
	int32_t dialogueBusy = 0;                // g_dialogue_busy_flag
	int32_t freezeGate = 0;                  // g_move_freeze_gate
	int32_t dialogueQueueCount = 0;          // g_dialogue_action_queue_count
	int32_t consoleNumeric4 = 0;             // g_console_input_numeric_only + 4
	int32_t mouseDx = 0, mouseDy = 0;        // g_mouse_dx / g_mouse_dy
	uint16_t playerAngle = 0;                // g_player_angle
	uint16_t savedAngle = 0;                 // g_saved_int9_offset + 0xc
};

struct GameplayFrameCallees
{
	virtual ~GameplayFrameCallees() = default;
	virtual void     ClearCornerPeekIcon() = 0;                       // 0x167d7
	virtual int32_t  UpdateDialogueChoiceHighlight(int32_t x, int32_t y) = 0;   // 0x1f71d
	virtual uint32_t RenderWorldView() = 0;                           // 0x10c8f: the hit record (a handle)
	virtual uint8_t  RecordType(uint32_t record) = 0;                 // byte[record + 1]
	virtual int32_t  ClassifyCursorTargetObject(uint32_t record) = 0; // 0x1624d: writes cursorType / flags / count
	virtual void     SetCursorShape(int32_t shape) = 0;               // 0x12a08
	virtual void     DialogueVoiceForceEnd(int32_t x, int32_t y) = 0; // 0x1f671
	virtual void     UpdateUiOverlay() = 0;                           // 0x1a132
	virtual void     ExamineObjectUnderCursor(uint32_t record) = 0;   // 0x10cb3
	virtual int32_t  ActivateTargetedObject(uint32_t record, int32_t edx) = 0;  // 0x164c9
	virtual void     TriggerWeaponFire(int32_t x, int32_t y) = 0;     // 0x1768a
	virtual void     ComputeViewOffsets() = 0;                        // 0x12179
};

inline void RunGameplayFrame(GameplayFrameState &s, GameplayFrameCallees &c)
{
	int32_t ebx = 0x240;                                              // F1
	int32_t edx = 0;
	int32_t eax = 0;
	uint32_t rec = 0;

	if (s.mouseX < 0x20 && s.mouseY < 0x20)                           // F2
	{
		s.cornerTimer += s.frameTimeScale;
		if (s.cornerTimer > 0x19) s.cornerTimer = 0x19;
		edx = 1;
	}
	else if (s.cornerTimer != 0)
	{
		s.cornerTimer -= s.frameTimeScale;
		if (!(s.cornerTimer > 0)) c.ClearCornerPeekIcon();
	}
	if (s.clickMode == 2) ebx = 0x268;                                // F3
	else if (s.clickMode == 1) ebx = 0x108;

	auto finish = [&](int32_t shape) {                               // F14
		c.SetCursorShape(shape);
		s.primaryEdge = 0;
		s.secondaryEdge = 0;
	};

	if (((uint32_t)s.primaryEdge | s.secondaryEdge | (s.buttonsPrev & 3)) == 0)   // F4
	{
		s.relativeMode = 0;
		s.clickMode = 0;
		s.cursorFlagsC = 0;
		if (edx != 0) { s.cursorType = 3; finish(0x248); return; }
		s.cursorType = 0;
		if (s.dialogueBusy != 0 && (s.freezeGate >= 0x6ffff || s.dialogueQueueCount != 0))
		{
			const int32_t h = c.UpdateDialogueChoiceHighlight(s.mouseX, s.mouseY);
			if (h == 1) { finish(0x248); return; }
			if (h == 2) { finish(0x240); return; }
			finish(8);
			return;
		}
		rec = c.RenderWorldView();
		if (c.RecordType(rec) != 0) ebx = c.ClassifyCursorTargetObject(rec);
		else s.cursorType = 1;
		finish(ebx);
		return;
	}

	if (s.primaryEdge != 0)                                           // F5
	{
		if (s.cursorCount == 0 && s.cursorType == 5) s.cursorType = 1;
	}
	else if (s.secondaryEdge != 0)
	{
		if (s.cursorType == 3) s.cursorType = 4;
	}

	if (s.cursorType != 1 && (s.primaryEdge | s.secondaryEdge) != 0 && s.dialogueBusy != 0)   // F6
	{
		if (s.freezeGate == 0x6ffff)
		{
			c.DialogueVoiceForceEnd(s.mouseX, s.mouseY);
			s.buttonsPrev7 = 0;
			c.SetCursorShape(0x268);
			s.clickMode = 2;
			s.primaryEdge = 0;
			s.secondaryEdge = 0;
			return;
		}
		if (s.dialogueQueueCount != 0 || s.freezeGate >= 0x6ffff)
		{
			c.DialogueVoiceForceEnd(s.mouseX, s.mouseY);
			s.buttonsPrev7 = 0;
			s.clickMode = 1;
			finish(0x108);
			return;
		}
	}

	if (s.cursorType == 3 && s.cursorCount == 0 && edx == 0) s.cursorType = 1;   // F7

	// F8: the five-way switch. The labels are the original's, as functions of the
	// shared epilogue; type 2 and type 5's fall-through into type 3 are kept as calls.
	auto typeThree = [&]() {                                          // F9 (L16bca)
		ebx = 0x270;
		if ((s.primaryEdge | s.secondaryEdge) == 0) { finish(ebx); return; }
		if (edx != 0) { c.UpdateUiOverlay(); s.buttonsPrev7 = 0; finish(ebx); return; }
		s.consoleNumeric4 = edx;
		rec = c.RenderWorldView();
		c.ExamineObjectUnderCursor(rec);
		s.buttonsPrev7 = 0;
		finish(ebx);
	};
	auto typeTwo = [&]() {                                            // F13 (L16d6a)
		c.ComputeViewOffsets();
		finish(0x220);
	};

	switch (s.cursorType)
	{
	case 3:
		typeThree();
		return;

	case 5:                                                           // F10 (L16c14)
		ebx = 0x268;
		if (s.primaryEdge != 0) { typeThree(); return; }
		if (s.secondaryEdge == 0) { finish(ebx); return; }
		{
			int32_t x = s.mouseX, y = s.mouseY;
			if (x == 0) x = 1;
			if (y == 0) y = 1;
			s.consoleNumeric4 = 0;
			s.buttonsPrev7 = 0;
			s.fireMode = 1;
			c.TriggerWeaponFire(x, y);
		}
		finish(ebx);
		return;

	case 4:                                                           // F11 (L16c71)
		ebx = 0x268;
		if (s.secondaryEdge == 0) { finish(ebx); return; }
		if (edx != 0) { c.UpdateUiOverlay(); s.buttonsPrev7 = 0; finish(ebx); return; }
		s.consoleNumeric4 = edx;
		rec = c.RenderWorldView();
		eax = c.ActivateTargetedObject(rec, ebx);
		s.buttonsPrev7 = 0;
		finish(eax);                                                  // L16a66: ebx = eax
		return;

	case 1:                                                           // F12 (L16cb1)
		if ((s.buttonsPrev & 1) == 0) { finish(ebx); return; }
		s.holdCounter += s.frameTimeScale;
		if (s.relativeMode == 0)
		{
			s.mouseDx = 0;
			s.mouseDy = 0;
			s.holdCounter = 0;
			s.relativeMode = 1;
		}
		ebx = 0x220;
		if ((uint32_t)s.holdCounter < 0xc && (s.buttonsPrev & 2) != 0)
		{
			s.cursorType = 2;
			s.savedAngle = s.playerAngle;
			typeTwo();
			return;
		}
		if (s.secondaryEdge != 0)
		{
			if (s.fireLatch != 0) { finish(ebx); return; }
			s.fireMode = 0;
			c.TriggerWeaponFire(0, 0);
			s.fireLatch = 1;
			finish(ebx);
			return;
		}
		s.fireLatch = 0;
		finish(ebx);
		return;

	case 2:
		typeTwo();
		return;

	default:                                                          // ja -> L16a74
		finish(ebx);
		return;
	}
}

} // namespace roth
