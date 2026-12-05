#pragma once
//==========================================================================
//
// roth_doors -- the original's doors (VR_DESIGN.md §8.8, §17.3, §18 step 1): ROTH.C's door subsystem, ported to
// run engine-free on the original's own memory, so the door is the saved authority and the engine's polyobject is
// only a display that follows it.
//
// THE MEMORY. The door code's state is one window of the original's memory, canon 0x8b3c0 .. 0x8c0d4:
//   0x8b3c0  the angle before this step (the swing's revert)          0x8b3c4 / 0x8b3c8  spawn's ecx / edx
//   0x8b3cc  the open sound + 1      0x8b3ce / 0x8b3d0  the closing / shut sounds + 1
//   0x8b3f4  the door count (byte)   0x8b3f8  six door records, 0x1f6 bytes each
//   0x8bfbc  the sliding-door count  0x8bfc0  six sliding-door records, 0x2c bytes each
//   0x8c0c8 / 0x8c0ca / 0x8c0cc / 0x8c0d0 / 0x8c0d2  setup's scratch words, the neighbour sector, the dwell
//   reload, the unique-id counter
// DoorMemory holds that window byte for byte, at the same offsets: an "address" here is canon - 0x8b3c0 + 0x100,
// and a pointer the original stores into a record (its self-referential +0x2a / +0x2e / sub-struct links) is such
// an address. The geometry the code reads through FS is the map's geometry image (the original's 0x90aa8, the
// movement port's PlayerMove::es) and through GS the vertex image (0x90aac, PlayerMove::gs); the door code writes
// one byte of it, a sector's +0x16 bit 0 (the "a door is here" tag the collision and the renderer read).
//
// PORT CHECKLIST -- ROTH.C (reference/ROTH.C/roth_c/src/engine, the pinned commit) -> roth_doors.cpp.
//   D1  find_door_by_sector            doors.c:56-80          FindDoorBySector
//   D2  find_next_door                 doors.c:82-104         FindNextDoor
//   D3  is_door_open                   doors.c:106-123        IsDoorOpen
//   D4  init_door_pool                 doors.c:140-181        InitDoorPool (the 20-word vertex template at 0x724c8:
//                                                             read from the running original, tools/clickproof
//                                                             DOORTPL: 48 32 96 112 48 16 0 64 80 16 0 48 112 64 0
//                                                             32 16 80 96 32)
//   D5  compute_door_quad_bounds       doors.c:183-217        QuadBoundsHoldPlayer (the 26-unit freeze box)
//   D6  update_door_swing              doors.c:219-223        UpdateDoorSwing
//   D7  rotate_quad                    renderer.c:1557-1580   RotateQuad (CmdCore::Sine512 = the table at 0x72080)
//   D8  lookup_door_record_by_sector   doors.c:233-252        LookupDoorRecordBySector
//   D9  setup_door_corner_surface_a/_b doors.c:260-306        CornerSurfaceA / CornerSurfaceB (+ the shared tail)
//   D10 resolve_door_neighbor_sector   doors.c:308-345        ResolveDoorNeighborSector
//   D11 setup_door_swing_geometry      doors.c:474-588        SetupDoorSwingGeometry
//   D12 test_door_query_near_player    doors.c:590-606        TestDoorQueryNearPlayer, with
//       scan_portal_walls_near_query   collision_physics.c:173-198, point_to_wall_distance_sq raw_commands.c:4226-4235,
//       point_segment_distance_sq      raw_commands.c (0x40805)
//   D13 alloc_door_record              doors.c:608-651        AllocDoorRecord
//   D14 alloc_secondary_door_slot      doors.c:653-743        AllocSecondaryDoorSlot
//   D15 spawn_door_instance            doors.c:745-800        SpawnDoorInstance
//   D16 register_door_swing            doors.c:802-819        RegisterDoorSwing
//   D17 toggle_door_open_state         doors.c:905-912        ToggleDoorOpenState, with
//       restart_door_open_sound        audio.c:956-970
//   D18 tick_secondary_doors           doors.c:921-1003       TickSecondaryDoors
//   D19 door_compact_one               doors.c:1005-1029      CompactOne
//   D20 tick_swinging_doors            doors.c:1031-1200      TickSwingingDoors
//   D21 tick_doors_for_frame           doors.c:1202-1208      TickDoorsForFrame
// Not ported here, and why: gather_nearby_doors / collect_doors_near_query (doors.c:347-472) build the collision's
// worklist and belong to the movement port, which reads this pool; dev_open_nearest_door (doors.c:821-860) is the
// original's developer key. The callees that leave the subsystem -- the four sound calls and the per-door
// completion callback -- go through DoorCallees. The callback's target is the record's +4 (the sliding door's
// +0xa), set from spawn's edx; the original's only spawners (register_door_swing, dev_open_nearest_door) pass
// edx 0, so no retail door has one, and DoorCallees reports a non-zero target instead of guessing at it.
//
// Tested against the original's own text of these functions by tools/doors_test (cut out of ROTH.C at build time,
// compiled 32-bit beside this, same inputs, the whole window and the geometry image compared).
//
//==========================================================================

#include <stdint.h>
#include <vector>

namespace roth
{

// What the door code calls outside itself.
class DoorCallees
{
public:
	virtual ~DoorCallees() {}
	// play_world_sound_at_pos (0x27207): the sound whose id is word[e+4], at (word[e+0], word[e+2]); `e` is an
	// address in DoorMemory.
	virtual void PlayWorldSoundAtPos(uint32_t e, uint32_t param) { (void)e; (void)param; }
	virtual void StopSoundById(uint32_t id) { (void)id; }                               // 0x26d8a
	// play_entity_sound (0x271c4) at (x, y) in the original's map space; `rec` is the door record whose shut sound it
	// is (its word +0 names the door sector, for the caller's placing of the point).
	virtual void PlayEntitySound(uint32_t rec, uint32_t idMinus1, int16_t x, int16_t y) { (void)rec; (void)idMinus1; (void)x; (void)y; }
	virtual void MarkSoundHandleById(uint32_t id) { (void)id; }                         // 0x26de4
	// call [rec+4] / [slot+0xa] (mode 0 shut, 1 slid shut, 2 / 3 a dwell ended). Never non-zero on retail data.
	virtual void DoorCallback(uint32_t target, uint32_t rec, uint32_t mode) { (void)target; (void)rec; (void)mode; }
};

// The world the door code reads: the geometry image (FS, 0x90aa8) and the vertex image (GS, 0x90aac), both the
// movement port's, and the player (0x90a8e x, 0x90a96 y, 0x90a92 z, 0x90c12 sector offset).
struct DoorWorld
{
	uint8_t *fs = nullptr; size_t fsSize = 0;
	const uint8_t *gs = nullptr; size_t gsSize = 0;
	int16_t playerX = 0, playerY = 0, playerZ = 0;
	uint16_t playerSector = 0;
};

class DoorSystem
{
public:
	// The window, canon 0x8b3c0 .. 0x8c0d4, at Addr(canon).
	static const uint32_t WINDOW_LO = 0x8b3c0, WINDOW_HI = 0x8c0d4, BASE = 0x100;
	static constexpr uint32_t Addr(uint32_t canon) { return canon - WINDOW_LO + BASE; }
	static const uint32_t POOL = 0x8b3f8, STRIDE = 0x1f6, COUNT = 0x8b3f4;
	static const uint32_t SPOOL = 0x8bfc0, SSTRIDE = 0x2c, SCOUNT = 0x8bfbc;

	std::vector<uint8_t> mem = std::vector<uint8_t>(BASE + (WINDOW_HI - WINDOW_LO), 0);
	DoorWorld world;
	DoorCallees *callees = nullptr;

	// D4: a new level.
	void InitDoorPool();
	// D16 (cmd_open_door's call, raw_commands.c:4071-4079): the record's face offset `faceOffset` (in the geometry
	// image), the command's byte +7 (`mul`), word +0xa (`dwell`), words +0xe / +0x10 (the closing and shut sounds,
	// packed `closeShut` = +0x10 << 16 | +0xe) and word +0xc (the open sound). Returns the spawned record's address
	// (the neighbour's, for a new pair), 0 when nothing new was registered.
	uint32_t RegisterDoorSwing(uint16_t faceOffset, uint32_t mul, uint32_t dwell, uint32_t closeShut, uint16_t openSound);
	// D17: a use on an open leaf; `poolOffset` is the record's offset from the pool's first record (the pick
	// record's +0x1c word, input.c:1087-1098).
	uint32_t ToggleDoorOpenState(uint32_t poolOffset);
	// D21: one rendered frame of `frameTicks` 70 Hz ticks (g_frame_time_scale 0x85324).
	void TickDoorsForFrame(uint32_t frameTicks);

	// D1-D3, for the collision, the click and the renderer.
	int FindDoorBySector(uint16_t si, uint32_t eaxIn, uint32_t *out);
	int FindNextDoor(uint32_t cur, uint16_t si, uint32_t *out);
	int IsDoorOpen(uint16_t di, uint32_t eaxIn, uint32_t *out);
	uint32_t LookupDoorRecordBySector(uint32_t eaxIn);

	// The window's bytes.
	uint8_t  RB(uint32_t a) const { return a < mem.size() ? mem[a] : 0; }
	uint16_t RW(uint32_t a) const { return (uint16_t)(RB(a) | (RB(a + 1) << 8)); }
	uint32_t RD(uint32_t a) const { return (uint32_t)RW(a) | ((uint32_t)RW(a + 2) << 16); }
	void WB(uint32_t a, uint32_t v) { if (a < mem.size()) mem[a] = (uint8_t)v; }
	void WW(uint32_t a, uint32_t v) { WB(a, v); WB(a + 1, v >> 8); }
	void WD(uint32_t a, uint32_t v) { WW(a, v); WW(a + 2, v >> 16); }
	uint8_t  G8(uint32_t canon) const { return RB(Addr(canon)); }
	uint16_t G16(uint32_t canon) const { return RW(Addr(canon)); }
	uint32_t G32(uint32_t canon) const { return RD(Addr(canon)); }
	void S8(uint32_t canon, uint32_t v) { WB(Addr(canon), v); }
	void S16(uint32_t canon, uint32_t v) { WW(Addr(canon), v); }
	void S32(uint32_t canon, uint32_t v) { WD(Addr(canon), v); }

	// The geometry images, 16-bit offsets as the original addresses them.
	uint8_t  FB(uint32_t o) const { return o < world.fsSize ? world.fs[o] : 0; }
	uint16_t FW(uint32_t o) const { return (uint16_t)(FB(o) | (FB(o + 1) << 8)); }
	uint32_t FD(uint32_t o) const { return (uint32_t)FW(o) | ((uint32_t)FW(o + 2) << 16); }
	void FSetB(uint32_t o, uint32_t v) { if (o < world.fsSize) world.fs[o] = (uint8_t)v; }
	uint8_t  GB(uint32_t o) const { return o < world.gsSize ? world.gs[o] : 0; }
	uint16_t GW(uint32_t o) const { return (uint16_t)(GB(o) | (GB(o + 1) << 8)); }
	uint32_t GD(uint32_t o) const { return (uint32_t)GW(o) | ((uint32_t)GW(o + 2) << 16); }

	// The rest, public so the differential test drives each one alone.
	int QuadBoundsHoldPlayer(uint32_t edi);                       // D5
	int UpdateDoorSwing(uint32_t edi);                            // D6
	void RotateQuad(uint32_t edi);                                // D7
	void CornerSurfaceB(uint32_t eax, uint32_t ebx, uint32_t edi, const uint8_t *frame);             // D9
	void CornerSurfaceA(uint32_t eax, uint32_t ebx, uint32_t edx, uint32_t edi, const uint8_t *frame);
	int ResolveDoorNeighborSector(uint32_t eaxIn);                // D10
	int SetupDoorSwingGeometry(uint32_t eaxIn, uint32_t rec, uint32_t edxIn, uint32_t ediIn);         // D11
	int TestDoorQueryNearPlayer(uint16_t bx, uint32_t edi);       // D12
	int ScanPortalWallsNearQuery(uint32_t sector, uint16_t guard);
	uint32_t PointToWallDistanceSq(uint32_t wall, uint16_t radius);
	static uint32_t PointSegmentDistanceSq(uint16_t radius, uint32_t a, uint32_t b, uint32_t point);
	uint32_t AllocDoorRecord(uint32_t eaxIn, uint32_t edxIn, uint32_t ediIn);   // D13
	uint32_t AllocSecondaryDoorSlot(uint16_t di);                 // D14
	uint32_t SpawnDoorInstance(uint32_t eaxAx, uint32_t ecx, uint32_t ebxIn, uint32_t edx);           // D15
	void RestartDoorOpenSound(uint32_t rec);                      // D17's audio half
	void TickSecondaryDoors(uint32_t edxIn);                      // D18
	void CompactOne(uint32_t edi0);                               // D19
	void TickSwingingDoors(uint32_t edxIn);                       // D20

private:
	void CornerTail(uint32_t eax, uint16_t si, uint16_t di, const uint8_t *frame);
};

} // namespace roth
