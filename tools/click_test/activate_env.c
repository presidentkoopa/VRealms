/* tools/click_test: activate_targeted_object's stubs and driver. Each stub logs its call and
 * answers what the test set. The log, the return and the call order are compared. */
#include "orig_prelude.h"
#include <stdarg.h>
#include <stdio.h>
char g_log[4096];
void log_call(const char *fmt, ...)
{
	char b[128];
	va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
	size_t n = strlen(g_log);
	if (n + strlen(b) + 2 < sizeof g_log) { strcat(g_log, b); strcat(g_log, " "); }
}
int a_find, a_leftclick, a_fire, a_give;
/* find_unflagged_object_by_key is classify_env.c's (s_click); the activate test sets it. */
extern int s_click;
int32_t run_leftclick_object_trigger(const regs_t *in) { (void)in; log_call("leftclick"); return a_leftclick ? -1 : 0; }
int32_t fire_object_use_trigger(const regs_t *in) { (void)in; log_call("fire"); return a_fire ? -1 : 0; }
uint32_t give_item_by_dbase_id(uint32_t id, uint32_t def) { (void)id; (void)def; log_call("give"); return a_give ? 7 : 0; }
void destroy_dynamic_entity(uint32_t def, uint32_t dest) { (void)def; (void)dest; log_call("destroy"); }
uint32_t toggle_door_open_state(uint32_t tag) { log_call("door%u", tag); return 0; }

int32_t activate_targeted_object(const regs_t *in);

int orig_activate(int recType, int defFlags, int depth, int lock, int edxIn)
{
	memset(fakemem, 0, sizeof fakemem);
	g_log[0] = 0;
	RD8(0x1000 + 1) = (uint8_t)recType;
	RD32(0x1000 + 0xe) = 0x2000;
	RD32(0x1000 + 0x20) = (uint32_t)depth;
	RD16(0x1000 + 0x1c) = 42;
	RD8(0x2000 + 9) = (uint8_t)defFlags;
	RD16(0x2000 + 4) = 0x0234;
	RD16(0x2000 + 0xe) = 0x77;
	G8(VA_g_item_pickup_flags) = lock ? 1 : 0;
	regs_t r; memset(&r, 0, sizeof r);
	r.eax = 0x1000; r.edx = (uint32_t)edxIn;
	return activate_targeted_object(&r);
}
