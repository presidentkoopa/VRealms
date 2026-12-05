/* tools/doors_test: the environment the original's own doors.c (and the five callees cut from their files by
 * run.sh) compiles against, 32-bit, unchanged. The original's memory is fakemem: every global at its canon address,
 * so GADDR(canon) is a real pointer the original stores into its records, as it does in the game. The geometry
 * images live outside it (their pointers sit in 0x90aa8 / 0x90aac, and g_os_sel_base answers their selectors). */
#ifndef DOORS_TEST_COMMON_H
#define DOORS_TEST_COMMON_H
#include <stdint.h>
#include <string.h>
#define ROTH_STANDALONE 1
extern uint8_t fakemem[0x92200];
#define OBJ_DELTA ((uint32_t)(uintptr_t)fakemem)
#define GADDR(a) ((uint8_t *)fakemem + (uint32_t)(a))
#define G8(a)  (*(volatile uint8_t  *)GADDR(a))
#define G16(a) (*(volatile uint16_t *)GADDR(a))
#define G32(a) (*(volatile int32_t  *)GADDR(a))
typedef struct { uint32_t eax, ebx, ecx, edx, esi, edi, ebp, va, nstack, stack[8], eflags; uint16_t es, fs, gs; } regs_t;
enum {
	VA_g_collision_entity_count = 0x8c12c, VA_g_dev_mode_flag = 0x7f560, VA_g_door_count = 0x8b3f4,
	VA_g_door_pool = 0x8b3f8, VA_g_door_vertex_template = 0x724c8, VA_g_door_worklist = 0x8498c,
	VA_g_frame_time_scale = 0x85324, VA_g_geometry_selector = 0x90be8, VA_g_locate_query_x = 0x8c120,
	VA_g_locate_query_y = 0x8c128, VA_g_map_geometry_buffer = 0x90aa8, VA_g_map_objects_buffer = 0x90aa4,
	VA_g_player_sector = 0x90c12, VA_g_player_x = 0x90a8e, VA_g_player_y = 0x90a96, VA_g_player_z = 0x90a92,
	VA_g_secondary_door_count = 0x8bfbc, VA_g_secondary_door_pool = 0x8bfc0, VA_g_sector_geom_base = 0x90aac,
	VA_g_snapshot_filename_buf = 0x8b370, VA_g_state_pool_a_count = 0x91e00, VA_g_state_pool_a_records = 0x91e04,
	VA_g_surface_record_selector = 0x852c8,
};
extern uint32_t (*g_os_sel_base)(uint16_t);
void call_orig(regs_t *io);
void roth_unreachable(uint32_t canon);
static inline uint16_t ld16(uint32_t p) { return *(volatile uint16_t *)(uintptr_t)p; }
static inline uint8_t  ld8 (uint32_t p) { return *(volatile uint8_t  *)(uintptr_t)p; }
static inline void st16(uint32_t p, uint16_t v) { *(volatile uint16_t *)(uintptr_t)p = v; }
static inline void st8 (uint32_t p, uint8_t v)  { *(volatile uint8_t  *)(uintptr_t)p = v; }
/* the callees outside the door subsystem (env.c logs them) */
uint32_t rotate_quad(uint32_t eax, uint8_t *edi);
int scan_portal_walls_near_query(uint32_t eax_sector, uint16_t dx);
uint32_t point_to_wall_distance_sq(uint32_t rec, uint16_t radius);
uint32_t point_segment_distance_sq(uint16_t radius, uint32_t a, uint32_t b, uint32_t point);
uint32_t stop_sound_by_id(uint32_t id);
uint32_t play_entity_sound(uint32_t id, uint32_t param, uint32_t bx, uint32_t cx);
uint32_t play_world_sound_at_pos(uint32_t pos, uint32_t param);
uint32_t mark_sound_handle_by_id(uint32_t id);
void restart_door_open_sound(uint32_t door);
/* doors.c's own, for the driver */
void init_door_pool(void);
uint32_t register_door_swing(uint32_t eax_ax, uint32_t ecx, uint32_t ebx_in, uint32_t edx_params, uint32_t edi_param, uint32_t fs, uint32_t gs);
uint32_t toggle_door_open_state(uint32_t eax_in);
void tick_doors_for_frame(void);
#endif
