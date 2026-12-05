// tools/click_test (activate part): roth_click.h's ActivateTargetedObject against THE ORIGINAL'S
// OWN TEXT of activate_targeted_object (E/input.c:1026-1100, cut by run.sh), on every record
// type, every def+9 bit pattern, depth either side of 0x258, the pickup lock and every answer
// of every callee. Compared: the returned cursor code and the sequence of callee calls.
#include "roth_click.h"
#include <stdio.h>
#include <string>

extern "C" {
extern int s_click, a_leftclick, a_fire, a_give;
extern char g_log[4096];
int orig_activate(int recType, int defFlags, int depth, int lock, int edxIn);
}

struct Port : roth::ActivateCallees
{
	std::string log;
	int lock = 0;
	bool    FindUnflaggedObjectByKey() override { log += "find "; return s_click != 0; }
	int32_t RunLeftclickObjectTrigger() override { log += "leftclick "; return a_leftclick ? -1 : 0; }
	bool    PickupLockLive() override { return lock != 0; }
	int32_t FireObjectUseTrigger() override { log += "fire "; return a_fire ? -1 : 0; }
	int32_t GiveItemByDbaseId() override { log += "give "; return a_give ? 7 : 0; }
	void    DestroyDynamicEntity() override { log += "destroy "; }
	void    ToggleDoorOpenState() override { log += "door42 "; }
};

int main()
{
	const int types[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };
	const int depths[] = { 0, 300, 0x257, 0x258, 0x259, 2000, -5 };
	long cases = 0, bad = 0;
	for (int t : types)
	for (int fl = 0; fl < 64; fl++)
	for (int d : depths)
	for (int bits = 0; bits < 32; bits++)
	{
		s_click = bits & 1; a_leftclick = (bits >> 1) & 1; a_fire = (bits >> 2) & 1; a_give = (bits >> 3) & 1;
		const int lock = (bits >> 4) & 1;
		const int orig = orig_activate(t, fl, d, lock, 0x268);
		const std::string olog = g_log;
		Port p; p.lock = lock;
		roth::ActivateIn in; in.recType = (uint8_t)t; in.defFlags = (uint8_t)fl; in.depth = d; in.edx = 0x268;
		const int32_t mine = roth::ActivateTargetedObject(in, p);
		cases++;
		if (mine != orig || p.log != olog)
		{
			if (bad < 12)
				printf("DIFF type %d def+9 0x%02x depth %d bits 0x%02x: original 0x%x [%s] port 0x%x [%s]\n", t, fl, d, bits,
					orig, olog.c_str(), (unsigned)mine, p.log.c_str());
			bad++;
		}
	}
	printf("activate_targeted_object: %ld cases, %ld differ\n", cases, bad);
	return bad == 0 ? 0 : 1;
}
