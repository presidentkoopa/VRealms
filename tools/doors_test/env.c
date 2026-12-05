/* tools/doors_test: the original's callees outside the door subsystem -- logged, in window-relative addresses, so
 * the driver can compare them with the port's calls. */
#include <stdio.h>
#include <stdarg.h>
#include "common.h"
uint8_t fakemem[0x92200];
static uint8_t *g_fs, *g_gs;
static uint32_t sel_base(uint16_t sel) { return sel == 1 ? (uint32_t)(uintptr_t)g_fs : sel == 2 ? (uint32_t)(uintptr_t)g_gs : 0; }
uint32_t (*g_os_sel_base)(uint16_t) = sel_base;
void env_set_images(uint8_t *fs, uint8_t *gs)
{
	g_fs = fs; g_gs = gs;
	G32(VA_g_map_geometry_buffer) = (int32_t)(uintptr_t)fs;
	G32(VA_g_sector_geom_base) = (int32_t)(uintptr_t)gs;
	G16(VA_g_surface_record_selector) = 1; G16(VA_g_geometry_selector) = 1;
}
char g_olog[1 << 16];
static void logf_(const char *fmt, ...)
{
	size_t n = strlen(g_olog);
	va_list ap; va_start(ap, fmt); vsnprintf(g_olog + n, sizeof g_olog - n, fmt, ap); va_end(ap);
}
static uint32_t rel(uint32_t p) { return p - (uint32_t)(uintptr_t)GADDR(0x8b3c0) + 0x100; }
void call_orig(regs_t *io) { logf_("CALLORIG %x;", io->va); }
void roth_unreachable(uint32_t canon) { logf_("CALLBACK %x;", canon); }
uint32_t stop_sound_by_id(uint32_t id) { logf_("STOP %u;", id & 0xffff); return 1; }
uint32_t play_entity_sound(uint32_t id, uint32_t param, uint32_t bx, uint32_t cx) { (void)param; logf_("ENT %u %d %d;", id & 0xffff, (int16_t)bx, (int16_t)cx); return 0; }
uint32_t play_world_sound_at_pos(uint32_t pos, uint32_t param) { logf_("WORLD %x %u;", rel(pos), param & 0xffff); return 0; }
uint32_t mark_sound_handle_by_id(uint32_t id) { logf_("MARK %u;", id & 0xffff); return 0; }
