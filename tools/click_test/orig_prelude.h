/* tools/click_test: the environment the original's own text of three ROTH.C functions needs
 * (classify_cursor_target_object, activate_targeted_object, run_gameplay_frame), and nothing
 * else. run.sh cuts each function out of ROTH.C at build time and compiles it after this,
 * unchanged. Memory is a flat array: the globals below sit at fixed offsets in it, a pick
 * record at 0x1000, an object def at 0x2000, the geometry buffer at 0x3000. Every callee is a
 * stub (classify_env.c, activate_env.c, frame_env.c) that logs its call and answers what the
 * test sets. */
#include <stdint.h>
#include <string.h>
typedef struct {
	uint32_t eax, ebx, ecx, edx, esi, edi, ebp, va, nstack, stack[8], eflags, es, fs, gs;
} regs_t;
extern uint8_t fakemem[0x10000];
#define GADDR(a) (&fakemem[(uint32_t)(a)])
#define G8(a)  (*(volatile uint8_t  *)GADDR(a))
#define G16(a) (*(volatile uint16_t *)GADDR(a))
#define G32(a) (*(volatile int32_t  *)GADDR(a))
#define RD8(a)  (*(uint8_t  *)&fakemem[(uint32_t)(a)])
#define RD16(a) (*(uint16_t *)&fakemem[(uint32_t)(a)])
#define RD32(a) (*(uint32_t *)&fakemem[(uint32_t)(a)])
#define OBJ_DELTA 0
enum {
	VA_g_cursor_interaction_flags = 0x100, VA_g_interaction_cursor_type = 0x140, VA_g_map_geometry_buffer = 0x180,
	VA_g_item_pickup_flags = 0x1c0,
	VA_g_console_input_numeric_only = 0x200, VA_g_corner_icon_saveunder = 0x240, VA_g_cursor_primary_action_flag = 0x280,
	VA_g_cursor_secondary_action_flag = 0x2c0, VA_g_dev_mode_flag = 0x300, VA_g_dialogue_action_queue_count = 0x340,
	VA_g_dialogue_busy_flag = 0x380, VA_g_frame_time_scale = 0x3c0, VA_g_mouse_buttons_prev = 0x400,
	VA_g_mouse_dx = 0x440, VA_g_mouse_dy = 0x480, VA_g_mouse_relative_mode = 0x4c0, VA_g_mouse_x = 0x500,
	VA_g_mouse_y = 0x540, VA_g_move_freeze_gate = 0x580, VA_g_player_angle = 0x5c0, VA_g_saved_int9_offset = 0x600,
};
/* classify's callees */
uint32_t find_unflagged_object_by_key(uint8_t *rec);
int32_t  object_has_active_trigger_link(uint32_t rec);
int32_t  dispatch_entry_command_trigger_b(const regs_t *in);
int32_t  dispatch_entry_command_trigger(const regs_t *in);
uint32_t find_oninspect_block_by_id(uint32_t id);
uint32_t is_item_id_pickable(uint32_t id);
/* activate's callees */
int32_t  run_leftclick_object_trigger(const regs_t *in);
int32_t  fire_object_use_trigger(const regs_t *in);
uint32_t give_item_by_dbase_id(uint32_t id, uint32_t def);
void     destroy_dynamic_entity(uint32_t def, uint32_t dest);
uint32_t toggle_door_open_state(uint32_t tag);
/* run_gameplay_frame's: every callee is gc_call(regs, canonical address) */
void gc_call(regs_t *r, uint32_t canon);
static inline uint8_t ld8(uint32_t p) { return fakemem[p & 0xffff]; }
/* the call log the stubs write and the C++ side reads */
extern char g_log[4096];
void log_call(const char *fmt, ...);
