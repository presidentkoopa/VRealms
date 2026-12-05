// tools/click_test (frame part): roth_click.h's RunGameplayFrame against THE ORIGINAL'S OWN
// TEXT of run_gameplay_frame (E/game_core.c:515-732, cut by run.sh), its every callee a logging
// stub. Two million frames from a fixed-seed generator over the values each global and each
// callee answer can take on either side of every test in the function. Compared: every global
// the function reads or writes, after the frame, and the sequence of callee calls.
#include "roth_click.h"
#include <stdio.h>
#include <string>
#include <stdint.h>

extern "C" {
struct fstate {
	int mx, my, scale, corner, latch, hold, cmode, fmode, pe, se, bprev, bprev7, rel, cflags, ccount, cflagsc, ctype,
		busy, freeze, queue, cons4, dx, dy, angle, saved;
};
extern int f_highlight, f_rectype, f_ctype, f_ccount, f_cshape, f_actret;
extern char g_log[4096];
void orig_frame(struct fstate *s);
}

struct Port : roth::GameplayFrameCallees
{
	roth::GameplayFrameState *s = nullptr;
	std::string log;
	uint8_t rectype = 0;
	char b[64];
	void     ClearCornerPeekIcon() override { log += "corner "; }
	int32_t  UpdateDialogueChoiceHighlight(int32_t x, int32_t y) override { snprintf(b, sizeof b, "highlight%d,%d ", x, y); log += b; return f_highlight; }
	uint32_t RenderWorldView() override { log += "render "; rectype = (uint8_t)f_rectype; return 0x1000; }
	uint8_t  RecordType(uint32_t) override { return rectype; }
	int32_t  ClassifyCursorTargetObject(uint32_t) override { log += "classify "; s->cursorType = (uint8_t)f_ctype; s->cursorCount = f_ccount; return f_cshape; }
	void     SetCursorShape(int32_t shape) override { snprintf(b, sizeof b, "shape%x ", (unsigned)shape); log += b; }
	void     DialogueVoiceForceEnd(int32_t x, int32_t y) override { snprintf(b, sizeof b, "voiceend%d,%d ", x, y); log += b; }
	void     UpdateUiOverlay() override { log += "overlay "; }
	void     ExamineObjectUnderCursor(uint32_t) override { log += "examine "; }
	int32_t  ActivateTargetedObject(uint32_t, int32_t edx) override { snprintf(b, sizeof b, "activate%x ", (unsigned)edx); log += b; return f_actret; }
	void     TriggerWeaponFire(int32_t x, int32_t y) override { snprintf(b, sizeof b, "fire%d,%d ", x, y); log += b; }
	void     ComputeViewOffsets() override { log += "viewoff "; }
};

static uint64_t rs = 0x9e3779b97f4a7c15ull;
static int pick(const int *v, int n) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return v[rs % (uint64_t)n]; }
#define PICK(arr) pick(arr, (int)(sizeof(arr) / sizeof(arr[0])))

int main()
{
	const int mouse[] = { 0, 5, 0x1f, 0x20, 300 };
	const int scale[] = { 1, 3 };
	const int corner[] = { 0, 1, 2, 0x18, 0x19 };
	const int zo[] = { 0, 1 };
	const int hold[] = { 0, 5, 0xb, 0xc, 20 };
	const int cmode[] = { 0, 1, 2, 3 };
	const int edge[] = { 0, 0xff };
	const int bprev[] = { 0, 1, 2, 3 };
	const int ctype[] = { 0, 1, 2, 3, 4, 5, 6 };
	const int count[] = { 0, 1, 2 };
	const int freeze[] = { 0, 0x6fffe, 0x6ffff, 0x70000 };
	const int hl[] = { -1, 0, 1, 2, 3 };
	const int rect[] = { 0, 3, 4 };
	const int cshape[] = { 0x248, 0x278 };
	const int act[] = { 0x240, 0x268 };
	long cases = 0, bad = 0;
	for (long i = 0; i < 2000000; i++)
	{
		fstate o{};
		o.mx = PICK(mouse); o.my = PICK(mouse); o.scale = PICK(scale); o.corner = PICK(corner); o.latch = PICK(zo);
		o.hold = PICK(hold); o.cmode = PICK(cmode); o.fmode = PICK(zo); o.pe = PICK(edge); o.se = PICK(edge);
		o.bprev = PICK(bprev); o.bprev7 = PICK(zo); o.rel = PICK(zo); o.cflags = PICK(count); o.ccount = PICK(count);
		o.cflagsc = PICK(zo); o.ctype = PICK(ctype); o.busy = PICK(zo); o.freeze = PICK(freeze); o.queue = PICK(zo);
		o.cons4 = PICK(zo); o.dx = PICK(count); o.dy = PICK(count); o.angle = PICK(count) * 100; o.saved = PICK(count);
		f_highlight = PICK(hl); f_rectype = PICK(rect); f_ctype = PICK(ctype); f_ccount = PICK(count);
		f_cshape = PICK(cshape); f_actret = PICK(act);

		roth::GameplayFrameState s;
		s.mouseX = o.mx; s.mouseY = o.my; s.frameTimeScale = o.scale; s.cornerTimer = o.corner; s.fireLatch = o.latch;
		s.holdCounter = o.hold; s.clickMode = o.cmode; s.fireMode = o.fmode; s.primaryEdge = (uint8_t)o.pe;
		s.secondaryEdge = (uint8_t)o.se; s.buttonsPrev = (uint8_t)o.bprev; s.buttonsPrev7 = (uint8_t)o.bprev7;
		s.relativeMode = (uint8_t)o.rel; s.cursorFlags = (uint8_t)o.cflags; s.cursorCount = o.ccount;
		s.cursorFlagsC = o.cflagsc; s.cursorType = (uint8_t)o.ctype; s.dialogueBusy = o.busy; s.freezeGate = o.freeze;
		s.dialogueQueueCount = o.queue; s.consoleNumeric4 = o.cons4; s.mouseDx = o.dx; s.mouseDy = o.dy;
		s.playerAngle = (uint16_t)o.angle; s.savedAngle = (uint16_t)o.saved;

		orig_frame(&o);
		const std::string olog = g_log;
		Port p; p.s = &s;
		roth::RunGameplayFrame(s, p);
		cases++;
		const bool same = p.log == olog && s.mouseX == o.mx && s.mouseY == o.my && s.cornerTimer == o.corner
			&& s.fireLatch == o.latch && s.holdCounter == o.hold && s.clickMode == o.cmode && s.fireMode == o.fmode
			&& s.primaryEdge == o.pe && s.secondaryEdge == o.se && s.buttonsPrev == o.bprev && s.buttonsPrev7 == o.bprev7
			&& s.relativeMode == o.rel && s.cursorFlags == o.cflags && s.cursorCount == o.ccount
			&& s.cursorFlagsC == o.cflagsc && s.cursorType == o.ctype && s.consoleNumeric4 == o.cons4
			&& s.mouseDx == o.dx && s.mouseDy == o.dy && s.playerAngle == o.angle && s.savedAngle == o.saved;
		if (!same)
		{
			if (bad < 12)
				printf("DIFF #%ld: original [%s] type %d count %d cmode %d hold %d latch %d rel %d | port [%s] type %d count %d cmode %d hold %d latch %d rel %d\n",
					i, olog.c_str(), o.ctype, o.ccount, o.cmode, o.hold, o.latch, o.rel,
					p.log.c_str(), s.cursorType, s.cursorCount, s.clickMode, s.holdCounter, s.fireLatch, s.relativeMode);
			bad++;
		}
	}
	printf("run_gameplay_frame: %ld frames, %ld differ\n", cases, bad);
	return bad == 0 ? 0 : 1;
}
