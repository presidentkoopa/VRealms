/* clickprobe.c -- ROTH.C mod: the ORIGINAL's click, driven the way tools/claude_bridge/cfg/click_proof.cfg
 * drives the port (VR_DESIGN.md §18 step 0). NOT part of the engine. Built against roth_sdk.h only
 * (tools/clickproof/run.sh). Nothing it writes may be committed: its output comes from retail data.
 *
 * It boots straight into a new game (every GDV skipped, the main menu answered "new game", the
 * new game's text line answered), then plays a script, one line per step:
 *     <frame> pose <x> <y> <z> <angle512> <sectorOffset> <pitch>   pin the player there (every frame
 *                                                                  until the next pose)
 *     <frame> click primary|secondary                              one press giving that edge (examine /
 *                                                                  use) at the 3D view's centre
 *     <frame> dump <label>                                         the inventory, both hands, the flags
 *     <frame> scan <dAngle> <dPitch> <n>                           an n x n sweep of the pinned pose's angle
 *                                                                  and pitch words, one cell a frame, each
 *                                                                  logged "S da dp kind ... word ... depth ..."
 *                                                                  as roth_scan prints the port's
 *     <frame> quit
 * <frame> is the PORT's tic (35 a second, two of the original's 70 Hz ticks): a step runs on the first
 * gameplay frame at or after tick t0 + 2 * <frame>, t0 the first gameplay frame's g_frame_tick_counter,
 * so the original's own timers (delays, dwells) line up with the port's run of the same script. The
 * mouse stays at the view's centre the whole run, as the port's crosshair does. Writes its log to
 * $CLICK_OUT (default clickprobe.log).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include "roth_sdk.h"

static const struct roth_api_v1 *g_api;
static FILE *g_out;
static int g_frame, g_have_t0;
static uint16_t g_t0;
static int g_now;   /* port tics since the first gameplay frame */
#define RAM (g_api->game_ram)

enum {
	A_MODE = 0x7674a, A_MOUSE_X = 0x707b3, A_MOUSE_Y = 0x707b7, A_PIXSCALE = 0x707bb,
	A_CUR_OFFX = 0x76878 + 0x10, A_CUR_OFFY = 0x76878 + 0x14,           /* g_saveunder_sprite_color_ptr + 0x10/+0x14 */
	A_CUR_ACCX = 0x76894 + 0x802c, A_CUR_ACCY = 0x76894 + 0x8030,       /* g_cursor_prev_y + 0x802c/+0x8030 */
	A_VIEW_W = 0x85cd8, A_VIEW_H = 0x85cdc, A_VIEW_X = 0x85ce0, A_VIEW_Y = 0x85ce4,
	A_PITCH = 0x90a74, A_ANGLE = 0x90a8a, A_X = 0x90a8e, A_Z = 0x90a92, A_Y = 0x90a96, A_SECTOR = 0x90c12,
	A_INVCOUNT = 0x80c2c, A_SLOTS = 0x80c30, A_LEFT = 0x81038, A_RIGHT = 0x81044,
	A_BITMAP = 0x81e28, A_BITMAPSZ = 0x81e2c, A_TICK = 0x90bcc,
};

#define MAXSTEP 256
struct step { int frame; char verb[16]; int a[6]; char label[32]; };
static struct step g_steps[MAXSTEP];
static int g_nsteps, g_next;
static int g_pose, g_px, g_py, g_pz, g_pa, g_psec, g_ppitch;
static int g_press;
static int g_scan, g_scan_i, g_scan_n, g_scan_da, g_scan_dp, g_scan_a0, g_scan_p0;   /* the scan verb */      /* frames left to report the button held: 1 primary, 2 secondary in the low bits */

/* The door pool (doors.c: count 0x8b3f4, records 0x8b3f8 + i*0x1f6), as roth_door_trace prints the port's: per
 * record its door sector +0, state +2, angle +3 (signed), word +0x10, the dwell counter +8 and the hinge +0x14/+0x16. Printed while the
 * pool holds a record and on the frame it empties; the frame hook runs before this frame's door tick, so a line
 * shows the pool as the previous frame left it. */
static int g_door_last;
static void door_trace(void)
{
	int n = RAM->u8(0x8b3f4);
	if (!g_out || (n == 0 && g_door_last == 0)) return;
	g_door_last = n;
	fprintf(g_out, "DOORT %d %d", g_now, n);
	for (int i = 0; i < n && i < 6; i++)
	{
		uint32_t r = 0x8b3f8 + i * 0x1f6;
		fprintf(g_out, " | %04x %02x %d %04x %u %d %d", RAM->u16(r), RAM->u8(r + 2), (int8_t)RAM->u8(r + 3), RAM->u16(r + 0x10),
			RAM->u16(r + 8), (int16_t)RAM->u16(r + 0x14), (int16_t)RAM->u16(r + 0x16));
	}
	fprintf(g_out, "\n");
}

static void cx(int *x, int *y)
{
	*x = (int)RAM->u32(A_VIEW_X) + (int)RAM->u32(A_VIEW_W) / 2;
	*y = (int)RAM->u32(A_VIEW_Y) + (int)RAM->u32(A_VIEW_H) / 2;
}

static void centre_mouse(void)
{
	int x, y;
	cx(&x, &y);
	RAM->set_u32(A_MOUSE_X, (uint32_t)x);
	RAM->set_u32(A_MOUSE_Y, (uint32_t)y);
	/* the software cursor's accumulators, so its next motion poll derives the same place (input.c:775-789) */
	int16_t sc = (int16_t)RAM->u16(A_PIXSCALE);
	if (sc == 0) sc = 1;
	RAM->set_u32(A_CUR_ACCX, (uint32_t)((x - (int)RAM->u32(A_CUR_OFFX)) * sc));
	RAM->set_u32(A_CUR_ACCY, (uint32_t)((y - (int)RAM->u32(A_CUR_OFFY)) * sc));
}

static void dump(const char *label)
{
	uint32_t n = RAM->u32(A_INVCOUNT);
	fprintf(g_out, "DUMP %s inv", label);
	const uintptr_t base = (uintptr_t)RAM->to_ptr(A_SLOTS);
	for (uint32_t i = 0; i < 256 && i < n + 8; i++)
	{
		uint16_t id = RAM->u16(A_SLOTS + 4 * i), q = RAM->u16(A_SLOTS + 4 * i + 2);
		if (id != 0) fprintf(g_out, " %u:%u", id & 0x7fff, q);
	}
	uint32_t r = RAM->u32(A_RIGHT), l = RAM->u32(A_LEFT);
	int ri = r ? (int)(((uintptr_t)r - base) / 4) : -1, li = l ? (int)(((uintptr_t)l - base) / 4) : -1;
	fprintf(g_out, " | right %d left %d", ri >= 0 ? RAM->u16(A_SLOTS + 4 * ri) & 0x7fff : 0, li >= 0 ? RAM->u16(A_SLOTS + 4 * li) & 0x7fff : 0);
	fprintf(g_out, " | flags");
	uint32_t bm = RAM->u32(A_BITMAP), sz = RAM->u32(A_BITMAPSZ);
	const uint8_t *bits = (const uint8_t *)(uintptr_t)bm;
	for (uint32_t i = 0; bits != NULL && i < sz && i < 0x400; i++)
		for (int b = 0; b < 8; b++) if (bits[i] & (1 << b)) fprintf(g_out, " %u", i * 8 + b);
	fprintf(g_out, "\n");
	fflush(g_out);
}

/* What the original sees just before a click: where the player really is (read back, not the script's
 * numbers), the cursor type the last no-edge frame classified (0x7e932), and the hit record that
 * render_world_view leaves at 0x90a48 (byte 1 = what the cursor ray hit). */
static void state(void)
{
	fprintf(g_out, "  at %d %d %d angle %d sec %d pitch %d | cursor %u | hit",
		(int16_t)RAM->u16(A_X), (int16_t)RAM->u16(A_Y), (int16_t)RAM->u16(A_Z), RAM->u16(A_ANGLE),
		RAM->u16(A_SECTOR), (int32_t)RAM->u32(A_PITCH), RAM->u8(0x7e932));
	for (int i = 0; i < 8; i++) fprintf(g_out, " %02x", RAM->u8(0x90a48 + i));
	uint32_t def = RAM->u32(0x90a48 + 0xe);
	fprintf(g_out, " | face %u sec %u dist %d", RAM->u16(0x90a48 + 8), RAM->u16(0x90a48 + 0xa), (int32_t)RAM->u32(0x90a48 + 0x20));
	if (RAM->u8(0x90a48 + 1) == 4 && def)
		fprintf(g_out, " def id %u flags9 %02x", *(volatile uint16_t *)(uintptr_t)(def + 4), *(volatile uint8_t *)(uintptr_t)(def + 9));
	fprintf(g_out, " | pickuplock %u swap %u | view %d,%d %dx%d centre %d,%d\n", RAM->u8(0x7fd84), RAM->u32(0x7feb8), RAM->u32(A_VIEW_X), RAM->u32(A_VIEW_Y), RAM->u32(A_VIEW_W), RAM->u32(A_VIEW_H), (int16_t)RAM->u16(0x90a70), (int16_t)RAM->u16(0x90a72));
	fflush(g_out);
}

static void on_frame(const struct roth_api_v1 *api)
{
	(void)api;
	if (RAM->u8(A_MODE) != 1) return;
	g_frame++;
	if (!g_have_t0)
	{
		g_t0 = RAM->u16(A_TICK); g_have_t0 = 1;
		/* the 512-entry sine table the view rotation reads (sincos_pair, renderer.c:1380: canon 0x72080) */
		int mx = 0;
		for (int i = 0; i < 512; i++) { int v = (int16_t)RAM->u16(0x72080 + 2 * i); if (v > mx) mx = v; }
		fprintf(g_out, "SCALES w6 %u (+0x10 %u) w8 %u perspective %u\n", RAM->u32(0x85270 + 0xc), RAM->u32(0x85270 + 0x10),
			RAM->u32(0x85270 + 0x14), RAM->u32(0x85288));
		/* the door pool's vertex template (init_door_pool, doors.c:140-180: canon 0x724c8, 20 words) */
		fprintf(g_out, "DOORTPL");
		for (int i = 0; i < 20; i++) fprintf(g_out, " %d", (int16_t)RAM->u16(0x724c8 + 2 * i));
		fprintf(g_out, "\n");
		fprintf(g_out, "SINE peak %d, [0] %d [64] %d [128] %d\n", mx, (int16_t)RAM->u16(0x72080), (int16_t)RAM->u16(0x72080 + 128),
			(int16_t)RAM->u16(0x72080 + 256));
	}
	g_now = (int)(uint16_t)(RAM->u16(A_TICK) - g_t0) / 2;
	door_trace();
	centre_mouse();
	/* a scan holds the script: it takes a frame a cell, and it reads only (later steps run after it) */
	while (!g_scan && g_next < g_nsteps && g_steps[g_next].frame <= g_now)
	{
		struct step *s = &g_steps[g_next++];
		if (!strcmp(s->verb, "pose"))
		{
			g_pose = 1; g_px = s->a[0]; g_py = s->a[1]; g_pz = s->a[2]; g_pa = s->a[3]; g_psec = s->a[4]; g_ppitch = s->a[5];
			fprintf(g_out, "T %d pose %d %d %d %d sec %d pitch %d\n", g_now, g_px, g_py, g_pz, g_pa, g_psec, g_ppitch);
		}
		else if (!strcmp(s->verb, "click"))
		{
			g_press = !strcmp(s->label, "primary") ? 1 : 2;
			int x, y; cx(&x, &y);
			fprintf(g_out, "T %d click %s at %d,%d\n", g_now, s->label, x, y);
			state();
		}
		else if (!strcmp(s->verb, "dump")) dump(s->label);
		else if (!strcmp(s->verb, "scan"))
		{
			/* <frame> scan <dAngle> <dPitch> <n>: an n x n sweep of the pinned pose's angle and pitch, one per
			 * frame, logging what the previous frame's cursor ray hit (a test of where a target is pickable). */
			g_scan = 1; g_scan_i = -1; g_scan_da = s->a[0]; g_scan_dp = s->a[1]; g_scan_n = s->a[2];
			g_scan_a0 = g_pa; g_scan_p0 = g_ppitch;

		}
		else if (!strcmp(s->verb, "quit")) { fprintf(g_out, "END\n"); fclose(g_out); g_out = NULL; exit(0); }
	}
	if (g_scan)
	{
		if (g_scan_i == 0)   /* the pose is pinned by now (the first cell's frame has run) */
			fprintf(g_out, "SCAN at %d %d %d angle %d sec %d pitch %d\n", (int16_t)RAM->u16(A_X), (int16_t)RAM->u16(A_Y),
				(int16_t)RAM->u16(A_Z), g_scan_a0, RAM->u16(A_SECTOR), g_scan_p0);
		if (g_scan_i >= 0)
		{
			uint32_t def = RAM->u32(0x90a48 + 0xe);
			/* +6 / +4: the texel the cursor pass sampled (sprite_secondary_writeout, renderer.c:3274-3275) */
			fprintf(g_out, "S %d %d kind %u word %u depth %d tex %u %u face %u\n", g_pa - g_scan_a0, g_ppitch - g_scan_p0,
				RAM->u8(0x90a48 + 1), RAM->u8(0x90a48 + 1) == 4 && def ? *(volatile uint16_t *)(uintptr_t)(def + 4) : 0,
				(int32_t)RAM->u32(0x90a48 + 0x20), RAM->u16(0x90a48 + 6), RAM->u16(0x90a48 + 4), RAM->u16(0x90a48 + 8));
		}
		g_scan_i++;
		if (g_scan_i >= g_scan_n * g_scan_n) { g_scan = 0; g_pa = g_scan_a0; g_ppitch = g_scan_p0; }
		else
		{
			g_pa = g_scan_a0 + (g_scan_i % g_scan_n - g_scan_n / 2) * g_scan_da;
			g_ppitch = g_scan_p0 + (g_scan_i / g_scan_n - g_scan_n / 2) * g_scan_dp;
		}
	}
	if (g_pose)
	{
		RAM->set_u16(A_X, (uint16_t)g_px); RAM->set_u16(A_Y, (uint16_t)g_py); RAM->set_u16(A_Z, (uint16_t)g_pz);
		RAM->set_u16(A_ANGLE, (uint16_t)g_pa); RAM->set_u16(A_SECTOR, (uint16_t)g_psec);
		RAM->set_u32(A_PITCH, (uint32_t)g_ppitch);
	}
}

/* The button: reported held for one poll, so poll_mouse_input makes exactly one press edge. */
static void on_mouse(const struct roth_api_v1 *api, struct roth_mouse_poll_v1 *mp)
{
	(void)api;
	if (mp->ax == 3)
	{
		mp->ebx &= ~0xffffu;
		if (g_press)
		{
			/* g_press is the LOGICAL edge (1 primary, 2 secondary). poll_mouse_input (input.c:851-858)
			 * remaps the physical buttons when the swap dword 0x7feb8 is set, which the original's boot
			 * sets by default (set_default_mouse_button_swap, game_core.c:285): physical left -> the
			 * secondary edge, physical right -> the primary edge. Press the physical button that gives
			 * the logical edge under the swap as it stands. */
			uint32_t phys = g_press;
			if (RAM->u32(0x7feb8) != 0) phys = g_press == 2 ? 1u : 2u;
			mp->ebx |= phys;
			g_press = 0;
		}
	}
	else if (mp->ax == 0xb) { mp->ecx &= ~0xffffu; mp->edx &= ~0xffffu; }   /* the cursor never moves */
}

static uint32_t ROTH_CDECL skip_gdv(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t a, uint32_t b, uint32_t d, uint32_t e)
{ (void)c; (void)api; if (g_out) fprintf(g_out, "T %d film skipped\n", g_now); (void)a; (void)b; (void)d; (void)e; return 0; }
static uint32_t ROTH_CDECL skip_rec_gdv(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t a)
{ (void)c; (void)api; (void)a; if (g_out) fprintf(g_out, "T %d film skipped\n", g_now); return 0; }
static uint32_t ROTH_CDECL menu_newgame(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t a)
{ (void)c; (void)api; (void)a; return 0xa; }
static uint32_t ROTH_CDECL msgbox(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t desc, uint32_t flags)
{ (void)api; return roth_next_show_message_box(c, desc, flags); }
static uint32_t ROTH_CDECL w_give(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t eax, uint32_t edx)
{
	(void)api;
	uint32_t r = roth_next_give_item(c, eax, edx);
	if (g_out) fprintf(g_out, "T %d give_item -> %u\n", g_now, r);
	return r;
}
static uint32_t ROTH_CDECL w_eval(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t id)
{
	(void)api;
	if (g_out) fprintf(g_out, "T %d dialogue record %u\n", g_now, id);
	return roth_next_eval_dialogue_record_by_id(c, id);
}
static uint32_t ROTH_CDECL w_door(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t tag)
{
	(void)api;
	if (g_out) fprintf(g_out, "T %d toggle_door_open_state %u\n", g_now, tag);
	return roth_next_toggle_door_open_state(c, tag);
}
static int32_t ROTH_CDECL w_exec_chain(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t edi)
{
	(void)api;
	if (g_out)
	{
		uint32_t arr = RAM->u32(0x8a0d8);
		fprintf(g_out, "T %d chain", g_now);
		uint16_t ax = *(volatile uint16_t *)(uintptr_t)(edi + 4); int n = 0;
		while (ax && n++ < 64)
		{
			uint32_t rec = *(volatile uint32_t *)(uintptr_t)(*(volatile uint32_t *)(uintptr_t)arr + (ax - 1) * 4);
			fprintf(g_out, " %u:%02x", ax, *(volatile uint8_t *)(uintptr_t)(rec + 3) & 0x7f);
			if (*(volatile uint8_t *)(uintptr_t)(rec + 3) == 0x12) break;
			ax = *(volatile uint16_t *)(uintptr_t)(rec + 4);
		}
		fprintf(g_out, "\n");
		fflush(g_out);
	}
	return roth_next_execute_command_chain(c, edi);
}

static uint32_t ROTH_CDECL w_givedb(struct roth_chain *c, const struct roth_api_v1 *api, uint32_t eax, uint32_t edx)
{
	(void)api;
	uint32_t r = roth_next_give_item_by_dbase_id(c, eax, edx);
	if (g_out) fprintf(g_out, "T %d give_item_by_dbase_id %u -> %u\n", g_now, eax, r);
	return r;
}

static void reg(const struct roth_api_v1 *api, struct roth_registrar_v1 *r)
{
	(void)api;
	roth_override(r, ROTH_FN_play_gdv_cutscene, skip_gdv, 100);
	roth_override(r, ROTH_FN_play_record_gdv_cutscene, skip_rec_gdv, 100);
	roth_override(r, ROTH_FN_run_main_menu, menu_newgame, 100);
	roth_override(r, ROTH_FN_show_message_box, msgbox, 100);
	roth_override(r, ROTH_FN_give_item, w_give, 100);
	roth_override(r, ROTH_FN_eval_dialogue_record_by_id, w_eval, 100);
	roth_override(r, ROTH_FN_toggle_door_open_state, w_door, 100);
	roth_override(r, ROTH_FN_execute_command_chain, w_exec_chain, 100);
	roth_override(r, ROTH_FN_give_item_by_dbase_id, w_givedb, 100);
}

static void on_load(const struct roth_api_v1 *api)
{
	g_api = api;
	const char *o = getenv("CLICK_OUT");
	g_out = fopen(o ? o : "clickprobe.log", "w");
	const char *sp = getenv("CLICK_SCRIPT");
	FILE *f = sp ? fopen(sp, "r") : NULL;
	if (!f) { if (g_out) fprintf(g_out, "no script (CLICK_SCRIPT)\n"); return; }
	char line[256];
	while (g_nsteps < MAXSTEP && fgets(line, sizeof line, f))
	{
		if (line[0] == '#' || line[0] == '\n') continue;
		struct step *s = &g_steps[g_nsteps];
		memset(s, 0, sizeof *s);
		int n = sscanf(line, "%d %15s", &s->frame, s->verb);
		if (n < 2) continue;
		const char *rest = strstr(line, s->verb) + strlen(s->verb);
		if (!strcmp(s->verb, "pose")) sscanf(rest, "%d %d %d %d %d %d", &s->a[0], &s->a[1], &s->a[2], &s->a[3], &s->a[4], &s->a[5]);
		else if (!strcmp(s->verb, "scan")) sscanf(rest, "%d %d %d", &s->a[0], &s->a[1], &s->a[2]);
		else sscanf(rest, "%31s", s->label);
		g_nsteps++;
	}
	fclose(f);
	if (g_out) { fprintf(g_out, "%d step(s)\n", g_nsteps); fflush(g_out); }
}

static const struct roth_plugin_info_v1 INFO = {
	.abi_major = ROTH_ABI_MAJOR, .abi_minor = ROTH_ABI_MINOR, .struct_size = sizeof(struct roth_plugin_info_v1),
	.id = "io.github.vrealms.clickprobe", .name = "VRealms click probe", .version = "0.1",
	.sdk_req_major = ROTH_SDK_MAJOR, .sdk_req_minor = ROTH_SDK_MINOR, .api_use = ROTH_API_USE_GAME_RAM | ROTH_API_USE_INPUT,
	.on_load = on_load, .on_frame_game = on_frame, .on_register_overrides = reg, .on_mouse_poll = on_mouse,
};
ROTH_PLUGIN_EXPORT const struct roth_plugin_info_v1 *roth_plugin_query_v1(void) { return &INFO; }
