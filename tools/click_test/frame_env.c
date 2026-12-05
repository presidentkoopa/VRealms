/* tools/click_test: run_gameplay_frame's stubs and driver. The function's own text calls every
 * callee as gc_call(regs, canonical address); this gc_call logs the call and answers what the
 * test set. The frame's globals live in fakemem (orig_prelude.h). */
#include "orig_prelude.h"
#include <stdio.h>
int f_highlight, f_rectype, f_ctype, f_ccount, f_cshape, f_actret;
void gc_call(regs_t *r, uint32_t canon)
{
	switch (canon)
	{
	case 0x167d7: log_call("corner"); break;
	case 0x1f71d: log_call("highlight%d,%d", (int)r->eax, (int)r->edx); r->eax = (uint32_t)f_highlight; break;
	case 0x10c8f: log_call("render"); RD8(0x1000 + 1) = (uint8_t)f_rectype; r->eax = 0x1000; break;
	case 0x1624d:
		log_call("classify");
		G8(VA_g_interaction_cursor_type) = (uint8_t)f_ctype;
		G32(VA_g_cursor_interaction_flags + 4) = f_ccount;
		r->eax = (uint32_t)f_cshape;
		break;
	case 0x12a08: log_call("shape%x", (unsigned)r->eax); break;
	case 0x1f671: log_call("voiceend%d,%d", (int)r->eax, (int)r->edx); break;
	case 0x1a132: log_call("overlay"); break;
	case 0x10cb3: log_call("examine"); break;
	case 0x164c9: log_call("activate%x", (unsigned)r->edx); r->eax = (uint32_t)f_actret; break;
	case 0x1768a: log_call("fire%d,%d", (int)r->eax, (int)r->edx); break;
	case 0x12179: log_call("viewoff"); break;
	default: log_call("UNKNOWN%x", canon); break;
	}
}

void run_gameplay_frame(void);

struct fstate {
	int mx, my, scale, corner, latch, hold, cmode, fmode, pe, se, bprev, bprev7, rel, cflags, ccount, cflagsc, ctype,
		busy, freeze, queue, cons4, dx, dy, angle, saved;
};

void orig_frame(struct fstate *s)
{
	memset(fakemem, 0, 0x2000);
	g_log[0] = 0;
	G32(VA_g_mouse_x) = s->mx; G32(VA_g_mouse_y) = s->my; G32(VA_g_frame_time_scale) = s->scale;
	G32(VA_g_corner_icon_saveunder + 4) = s->corner; G32(VA_g_corner_icon_saveunder + 8) = s->latch;
	G32(VA_g_corner_icon_saveunder + 0xc) = s->hold;
	G32(VA_g_dev_mode_flag + 4) = s->cmode; G32(VA_g_dev_mode_flag + 8) = s->fmode;
	G8(VA_g_cursor_primary_action_flag) = (uint8_t)s->pe; G8(VA_g_cursor_secondary_action_flag) = (uint8_t)s->se;
	G8(VA_g_mouse_buttons_prev) = (uint8_t)s->bprev; G8(VA_g_mouse_buttons_prev + 7) = (uint8_t)s->bprev7;
	G8(VA_g_mouse_relative_mode) = (uint8_t)s->rel;
	G8(VA_g_cursor_interaction_flags) = (uint8_t)s->cflags; G32(VA_g_cursor_interaction_flags + 4) = s->ccount;
	G32(VA_g_cursor_interaction_flags + 0xc) = s->cflagsc;
	G8(VA_g_interaction_cursor_type) = (uint8_t)s->ctype;
	G32(VA_g_dialogue_busy_flag) = s->busy; G32(VA_g_move_freeze_gate) = s->freeze;
	G32(VA_g_dialogue_action_queue_count) = s->queue; G32(VA_g_console_input_numeric_only + 4) = s->cons4;
	G32(VA_g_mouse_dx) = s->dx; G32(VA_g_mouse_dy) = s->dy;
	G16(VA_g_player_angle) = (uint16_t)s->angle; G16(VA_g_saved_int9_offset + 0xc) = (uint16_t)s->saved;
	run_gameplay_frame();
	s->mx = G32(VA_g_mouse_x); s->my = G32(VA_g_mouse_y); s->scale = G32(VA_g_frame_time_scale);
	s->corner = G32(VA_g_corner_icon_saveunder + 4); s->latch = G32(VA_g_corner_icon_saveunder + 8);
	s->hold = G32(VA_g_corner_icon_saveunder + 0xc);
	s->cmode = G32(VA_g_dev_mode_flag + 4); s->fmode = G32(VA_g_dev_mode_flag + 8);
	s->pe = G8(VA_g_cursor_primary_action_flag); s->se = G8(VA_g_cursor_secondary_action_flag);
	s->bprev = G8(VA_g_mouse_buttons_prev); s->bprev7 = G8(VA_g_mouse_buttons_prev + 7);
	s->rel = G8(VA_g_mouse_relative_mode);
	s->cflags = G8(VA_g_cursor_interaction_flags); s->ccount = G32(VA_g_cursor_interaction_flags + 4);
	s->cflagsc = G32(VA_g_cursor_interaction_flags + 0xc);
	s->ctype = G8(VA_g_interaction_cursor_type);
	s->busy = G32(VA_g_dialogue_busy_flag); s->freeze = G32(VA_g_move_freeze_gate);
	s->queue = G32(VA_g_dialogue_action_queue_count); s->cons4 = G32(VA_g_console_input_numeric_only + 4);
	s->dx = G32(VA_g_mouse_dx); s->dy = G32(VA_g_mouse_dy);
	s->angle = G16(VA_g_player_angle); s->saved = G16(VA_g_saved_int9_offset + 0xc);
}
