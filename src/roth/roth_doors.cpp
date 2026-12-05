//==========================================================================
//
// roth_doors.cpp -- the original's door subsystem, engine-free (roth_doors.h has the checklist, D1-D21). Each
// function is the ROTH.C lift it names, transcribed against DoorMemory (the original's window 0x8b3c0..0x8c0d4)
// and the two geometry images, line for line; the canon addresses in the comments are the original's.
//
//==========================================================================

#include "roth_doors.h"
#include "roth_cmdcore.h"   // CmdCore::Sine512: the table at 0x72080

namespace roth
{

namespace
{
uint32_t rol32(uint32_t v, int n) { return (uint32_t)((v << n) | (v >> (32 - n))); }
uint32_t ror32(uint32_t v, int n) { return (uint32_t)((v >> n) | (v << (32 - n))); }

// init_door_pool's vertex template, canon 0x724c8 (20 words), as the running original holds it.
const uint16_t kDoorVertexTemplate[20] = { 48, 32, 96, 112, 48, 16, 0, 64, 80, 16, 0, 48, 112, 64, 0, 32, 16, 80, 96, 32 };

// canon globals (g_names.h) inside the window
const uint32_t SAVED_ANGLE = 0x8b3c0;   // snapshot_filename_buf + 0x50
const uint32_t SPAWN_ECX   = 0x8b3c4;   // + 0x54
const uint32_t SPAWN_EDX   = 0x8b3c8;   // + 0x58
const uint32_t OPEN_SND    = 0x8b3cc;   // + 0x5c
const uint32_t CLOSE_SND   = 0x8b3ce;   // + 0x5e
const uint32_t SHUT_SND    = 0x8b3d0;   // + 0x60
const uint32_t SCRATCH_C8  = 0x8c0c8;   // secondary_door_pool + 0x108
const uint32_t MARKER      = 0x8c0ca;   // + 0x10a
const uint32_t NEIGHBOUR   = 0x8c0cc;   // + 0x10c
const uint32_t DWELL_RELOAD = 0x8c0d0;  // + 0x110
const uint32_t UNIQUE_ID   = 0x8c0d2;   // + 0x112
} // namespace

//--------------------------------------------------------------------------
// D1-D3 (doors.c:56-123)
//--------------------------------------------------------------------------

int DoorSystem::FindDoorBySector(uint16_t si, uint32_t eaxIn, uint32_t *out)
{
	uint8_t cl = G8(COUNT);
	if (cl == 0) { *out = eaxIn; return 1; }
	uint32_t rec = Addr(POOL);
	while (cl != 0)
	{
		if (RW(rec + 0x10) == si) { *out = rec; return 0; }
		if (RW(rec + 0x00) == si) { *out = rec; return 0; }
		rec += STRIDE;
		cl--;
	}
	*out = rec;
	return 1;
}

int DoorSystem::FindNextDoor(uint32_t cur, uint16_t si, uint32_t *out)
{
	uint8_t count = G8(COUNT);
	if (count == 0) { *out = cur; return 1; }
	uint32_t rec = Addr(POOL);
	uint8_t cl = count;
	while (cl != 0)
	{
		if (rec == cur)
		{
			rec += STRIDE;
			cl--;
			while (cl != 0)
			{
				if (RW(rec + 0x10) == si) { *out = rec; return 0; }
				if (RW(rec + 0x00) == si) { *out = rec; return 0; }
				rec += STRIDE;
				cl--;
			}
			*out = rec;
			return 1;
		}
		rec += STRIDE;
		cl--;
	}
	*out = rec;
	return 1;
}

int DoorSystem::IsDoorOpen(uint16_t di, uint32_t eaxIn, uint32_t *out)
{
	uint8_t count = G8(COUNT);
	if (count != 0)
	{
		uint32_t rec = Addr(POOL);
		uint8_t cl = count;
		do
		{
			if (RW(rec) == di)
			{
				*out = (eaxIn & 0xffffff00u) | (uint8_t)(RB(rec + 2) & 2);
				return 0;
			}
			rec += STRIDE;
			cl--;
		} while (cl != 0);
	}
	*out = eaxIn & 0xffffff00u;
	return 1;
}

//--------------------------------------------------------------------------
// D4 init_door_pool (doors.c:140-181)
//--------------------------------------------------------------------------

void DoorSystem::InitDoorPool()
{
	S8(SCOUNT, 0);
	for (uint32_t i = 0; i < 0x42; i++) WD(Addr(SPOOL) + i * 4, 0);
	S8(COUNT, 0);
	for (uint32_t i = 0; i < 0x2f1; i++) WD(Addr(POOL) + i * 4, 0);

	uint32_t esi = Addr(POOL);
	for (int r = 0; r < 6; r++)
	{
		int off = 0;
		WW(esi + 0x34, 8);
		WD(esi + 0x2e, esi + 0x34);
		uint32_t edi = esi + 0xf6;
		WD(esi + 0x2a, edi);
		for (int k = 0; k < 4; k++)
		{
			const uint32_t edx = edi;
			WD(edi + 0x30, (esi + 0x34) + 2);
			WW(edi + 0x34, 4);
			edi += 0x36;
			for (int w = 0; w < 5; w++) { WW(edi, kDoorVertexTemplate[off++]); edi += 2; }
			if (k != 3) WD(edx + 8, edi);
		}
		esi += STRIDE;
	}
}

//--------------------------------------------------------------------------
// D5 compute_door_quad_bounds (doors.c:183-217): the player within the leaf's box plus 0x1a
//--------------------------------------------------------------------------

int DoorSystem::QuadBoundsHoldPlayer(uint32_t edi)
{
	int16_t maxX = (int16_t)0x8000, maxY = (int16_t)0x8000;
	int16_t minX = 0x7fff, minY = 0x7fff;
	uint32_t esi = RD(edi + 0x2e) + 0x82;
	for (int i = 0; i < 4; i++)
	{
		const int16_t x = (int16_t)RW(esi + 0);
		if (x >= maxX) maxX = x;
		if (x <= minX) minX = x;
		const int16_t y = (int16_t)RW(esi + 4);
		if (y >= maxY) maxY = y;
		if (y <= minY) minY = y;
		esi += 0x10;
	}
	const int16_t gy = world.playerY;
	const int16_t hiY = (int16_t)(maxY + 0x1a), loY = (int16_t)(minY - 0x1a);
	if (gy > hiY) return 0;
	if (gy < loY) return 0;
	const int16_t gx = world.playerX;
	const int16_t hiX = (int16_t)(maxX + 0x1a), loX = (int16_t)(minX - 0x1a);
	if (gx > hiX) return 0;
	if (gx >= loX) return 1;
	return 0;
}

// D6 update_door_swing (doors.c:219-223)
int DoorSystem::UpdateDoorSwing(uint32_t edi)
{
	RotateQuad(edi);
	return QuadBoundsHoldPlayer(edi);
}

// D7 rotate_quad (renderer.c:1557-1580)
void DoorSystem::RotateQuad(uint32_t edi)
{
	const uint32_t b = RB(edi + 3);
	const uint32_t m = (0u - 2u * b) & 0x1ffu;
	const int32_t sinv = CmdCore::Sine512(m);
	const uint32_t boff2 = (2u * m + 0x100u) & 0x3ffu;
	const int32_t cosv = CmdCore::Sine512(boff2 >> 1);
	const int32_t tx = (int16_t)RW(edi + 0x14);
	const int32_t ty = (int16_t)RW(edi + 0x16);
	uint32_t p = RD(edi + 0x2e) + 2;
	for (int i = 0; i < 4; i++, p += 0x10)
	{
		const int32_t px = (int16_t)RW(p + 0);
		const int32_t py = (int16_t)RW(p + 4);
		const int32_t e1 = (py * sinv - px * cosv) >> 14;
		const int32_t e2 = (px * sinv + py * cosv) >> 14;
		WW(p + 0x80, (uint16_t)(tx - e1));
		WW(p + 0x84, (uint16_t)(ty + e2));
	}
}

// D8 lookup_door_record_by_sector (doors.c:233-252)
uint32_t DoorSystem::LookupDoorRecordBySector(uint32_t eaxIn)
{
	const uint16_t bx = (uint16_t)eaxIn;
	const uint16_t s = FW((uint16_t)(bx + 8));
	const uint16_t key = FW((uint16_t)(s + 6));
	uint8_t cnt = G8(COUNT);
	uint32_t rec = Addr(POOL);
	for (; cnt != 0; cnt--, rec += STRIDE)
		if (RW(rec) == key) return rec;
	cnt = G8(SCOUNT);
	rec = Addr(SPOOL);
	for (; cnt != 0; cnt--, rec += SSTRIDE)
		if (RW(rec) == key) return rec;
	return 0;
}

//--------------------------------------------------------------------------
// D9 setup_door_corner_surface_a/_b (doors.c:260-306). `frame` is setup's 0x1c-byte stack frame.
//--------------------------------------------------------------------------

void DoorSystem::CornerTail(uint32_t eax, uint16_t si, uint16_t di, const uint8_t *frame)
{
	WW(eax + 0xc, FW((uint16_t)(si + 2)));
	const uint8_t ch = FB((uint16_t)(si + 8));
	uint32_t dx = ch;
	if (!(ch & 4)) dx |= 0x100;
	dx &= 0x103;
	if (!(ch & 0x10)) dx |= 0x40;
	dx |= 0x18;
	if (ch & 9)
	{
		if (ch & 8)
		{
			const int32_t b = (int8_t)FB((uint16_t)(di + 0xc));
			if (b != 0) S16(SCRATCH_C8, (uint16_t)(b << 2));
		}
		if (!(ch & 1)) dx &= 0xfff7;
	}
	WW(eax + 0x16, (uint16_t)dx);
	WB(eax + 0xe, frame[0x10] ? 0x80 : 0);
	WW(eax + 0x24, (uint16_t)(frame[0xc] | (frame[0xd] << 8)));
}

void DoorSystem::CornerSurfaceB(uint32_t eax, uint32_t ebx, uint32_t edi, const uint8_t *frame)
{
	const uint16_t bx = FW((uint16_t)((uint16_t)ebx + 8));
	const uint16_t si = FW((uint16_t)(bx + 4));
	WW(eax + 0x26, FW(si) & 0xfff);
	CornerTail(eax, si, (uint16_t)edi, frame);
}

void DoorSystem::CornerSurfaceA(uint32_t eax, uint32_t ebx, uint32_t edx, uint32_t edi, const uint8_t *frame)
{
	const uint16_t si1 = FW((edx & 0xffff) + 4);
	WW(eax + 0x26, FW(si1) & 0xfff);
	const uint16_t si = FW((uint16_t)((uint16_t)ebx + 4));
	CornerTail(eax, si, (uint16_t)edi, frame);
}

// D10 resolve_door_neighbor_sector (doors.c:308-345)
int DoorSystem::ResolveDoorNeighborSector(uint32_t eaxIn)
{
	const uint16_t a = FW(eaxIn + 8);
	if (a == 0xffff) return 0;
	const uint16_t di = FW((uint32_t)a + 6);
	uint8_t cl = FB((uint16_t)(di + 0xd));
	uint32_t eax = FW((uint16_t)(di + 0xe));
	do
	{
		uint16_t si = FW(eax + 8);
		if (si != 0xffff)
		{
			si = FW((uint16_t)(si + 6));
			if (FW((uint16_t)(si + 0x14)) >= 0xfffe)
			{
				eax = FW((uint16_t)(si + 0xe));
				for (int guard = 0; guard < 0x10000; guard++)   // the original exits only by a find
				{
					const uint16_t s2 = FW(eax + 8);
					if (s2 == 0xffff) { eax += 0xc; continue; }
					if (di != FW((uint16_t)(s2 + 6)))
					{
						S16(NEIGHBOUR, s2);
						return 1;
					}
					eax += 0xc;
				}
				return 0;   // a malformed map: the original would spin; stop instead
			}
		}
		eax += 0xc;
		cl = (uint8_t)(cl - 1);
	} while ((int8_t)cl > 0);
	return 0;
}

//--------------------------------------------------------------------------
// D11 setup_door_swing_geometry (doors.c:474-588)
//--------------------------------------------------------------------------

int DoorSystem::SetupDoorSwingGeometry(uint32_t eaxIn, uint32_t rec, uint32_t edxIn, uint32_t ediIn)
{
	uint8_t frame[0x1c] = {};
	auto fw = [&frame](int o) { return (uint16_t)(frame[o] | (frame[o + 1] << 8)); };
	auto setfw = [&frame](int o, uint32_t v) { frame[o] = (uint8_t)v; frame[o + 1] = (uint8_t)(v >> 8); };

	const uint16_t key = (uint16_t)ediIn;
	setfw(0x18, eaxIn);
	WW(rec + 0x12, (uint16_t)edxIn);
	WW(rec + 0x00, key);
	WB(rec + 0x02, 0);
	frame[0x10] = FB((uint16_t)(key + 0xb));
	if (FB((uint16_t)(key + 0xd)) != 4) return 1;

	uint32_t pk = 0x24180c00;
	uint16_t edge = 0;
	uint8_t n = 4;
	bool found = false;
	for (;;)
	{
		const uint16_t bx = (uint16_t)((pk & 0xff) + FW((uint16_t)(key + 0xe)));
		edge = FW((uint16_t)(bx + 4));
		if ((FW(edge) & 0x8000) && FW((uint16_t)(edge + 0xc)) >= 0xfffd) { found = true; break; }
		pk = rol32(pk, 8);
		if ((int8_t)(--n) <= 0) break;
	}
	if (!found) return 1;

	const uint16_t marker = FW((uint16_t)(edge + 0xc));
	S16(MARKER, marker);
	for (int k = 0; k < 4; k++)
	{
		setfw(k * 2, (uint16_t)((pk & 0xff) + FW((uint16_t)(key + 0xe))));
		pk = ror32(pk, 8);
	}

	uint32_t ebx = FD(fw(0));
	uint16_t t = FW((uint16_t)(fw(2) + 8));
	const uint16_t dxA = FW((uint16_t)(t + 6));
	t = FW((uint16_t)(fw(6) + 8));
	const uint16_t dxB = FW((uint16_t)(t + 6));
	uint32_t edx = ((uint32_t)dxA << 16) | dxB;

	bool swap;
	if (marker == 0xfffe) swap = false;
	else if (marker == 0xfffd) swap = true;
	else swap = (dxB == RW(rec + 0x12));
	if (swap)
	{
		edx = ror32(edx, 16);
		ebx = rol32(ebx, 16);
		WB(rec + 2, RB(rec + 2) | 1);
	}

	S16(SCRATCH_C8, 0);
	const uint16_t k0 = RW(rec + 0);
	FSetB((uint16_t)(k0 + 0x16), FB((uint16_t)(k0 + 0x16)) | 1);
	setfw(0xc, (uint16_t)(FW(k0) - FW((uint16_t)(k0 + 2))));
	const int32_t negv = -(((int32_t)(int8_t)FB((uint16_t)(k0 + 0xc))) << 2);
	const uint16_t dch = FW((uint16_t)(fw(2) + 4));
	const uint8_t ch = FB((uint16_t)(dch + 8));
	if ((ch & 1) && (ch & 8)) setfw(0xc, (uint16_t)negv);

	const uint16_t edxLo = (uint16_t)edx;
	FSetB((uint16_t)(edxLo + 0x16), FB((uint16_t)(edxLo + 0x16)) | 1);
	WW(rec + 0x10, edxLo);
	WW(rec + 0x12, (uint16_t)(edx >> 16));
	const uint16_t bxv = (uint16_t)ebx;
	WW(rec + 0x14, GW((uint16_t)(bxv + 8)));
	WW(rec + 0x16, GW((uint16_t)(bxv + 0xa)));
	WW(rec + 0x0a, G16(DWELL_RELOAD));
	WD(rec + 0x0c, G32(SPAWN_ECX));

	uint32_t sub = rec + 0xf6;
	CornerSurfaceA(sub, fw(6), fw(4), edx, frame);
	sub = RD(sub + 8);
	CornerSurfaceA(sub, fw(2), fw(0), edx, frame);
	sub = RD(sub + 8);
	CornerSurfaceB(sub, fw(6), edx, frame);
	sub = RD(sub + 8);
	CornerSurfaceB(sub, fw(2), edx, frame);

	uint32_t pt = RD(rec + 0x2e) + 2;
	WB(rec + 3, 0);
	setfw(0xe, RW(rec + 0x16));
	const uint16_t subX = RW(rec + 0x14);
	for (int k = 0; k < 4; k++)
	{
		const uint16_t s = FW(fw(k * 2));
		WW(pt + 2, fw(0xc));
		WW(pt + 0x12, 0);
		const uint16_t vx = (uint16_t)(GW((uint16_t)(s + 8)) - subX);
		WW(pt + 0, vx); WW(pt + 0x40, vx);
		const uint16_t vy = (uint16_t)(GW((uint16_t)(s + 0xa)) - fw(0xe));
		WW(pt + 4, vy); WW(pt + 0x44, vy);
		pt += 0x10;
	}
	RotateQuad(rec);
	S8(COUNT, G8(COUNT) + 1);
	return 0;
}

//--------------------------------------------------------------------------
// D12 test_door_query_near_player (doors.c:590-606) and its distance leaves
//--------------------------------------------------------------------------

uint32_t DoorSystem::PointSegmentDistanceSq(uint16_t radius, uint32_t a, uint32_t b, uint32_t point)
{
	const int16_t ax_ = (int16_t)(uint16_t)a, ay_ = (int16_t)(uint16_t)(a >> 16);
	const int16_t bx_ = (int16_t)(uint16_t)b, by_ = (int16_t)(uint16_t)(b >> 16);
	const int16_t px_ = (int16_t)(uint16_t)point, py_ = (int16_t)(uint16_t)(point >> 16);
	const int16_t nr = (int16_t)(uint16_t)(0u - (uint32_t)radius);
	const int16_t pr = (int16_t)radius;
	{
		const int16_t da = (int16_t)(bx_ - px_), db = (int16_t)(ax_ - px_);
		const int16_t mx = (da > db) ? da : db, mn = (da > db) ? db : da;
		if (mx <= nr || mn >= pr) return 0x7ffff;
	}
	{
		const int16_t da = (int16_t)(by_ - py_), db = (int16_t)(ay_ - py_);
		const int16_t mx = (da > db) ? da : db, mn = (da > db) ? db : da;
		if (mx <= nr || mn >= pr) return 0x7ffff;
	}
	const int32_t segDY = (int16_t)(by_ - ay_);
	const int32_t segDX = (int16_t)(bx_ - ax_);
	const int32_t seg2 = segDY * segDY + segDX * segDX;
	const int32_t t1 = (int32_t)(int16_t)(py_ - by_) * segDX;
	const int32_t t2 = (int32_t)(int16_t)(px_ - bx_) * segDY;
	const int32_t cross = t2 - t1;
	if (seg2 == 0) return 0x7ffff;   // the original's idiv faults on a zero-length wall; no retail wall has one
	const int32_t dist2 = (int32_t)(((int64_t)cross * cross) / seg2);
	const uint32_t r2 = (uint32_t)radius * (uint32_t)radius;
	if ((uint32_t)dist2 > r2) return 0x7ffff;
	return (uint32_t)(dist2 + 1);
}

uint32_t DoorSystem::PointToWallDistanceSq(uint32_t wall, uint16_t radius)
{
	const uint16_t vtxA = FW((uint16_t)wall);
	const uint16_t vtxB = FW((uint16_t)(wall + 2));
	const uint32_t a = GD((uint16_t)(vtxA + 8));
	const uint32_t b = GD((uint16_t)(vtxB + 8));
	const uint32_t point = ((uint32_t)(uint16_t)world.playerY << 16) | (uint16_t)world.playerX;
	return PointSegmentDistanceSq(radius, a, b, point);
}

int DoorSystem::ScanPortalWallsNearQuery(uint32_t sector, uint16_t guard)
{
	if ((uint16_t)sector == guard) return 1;
	const uint32_t sec = sector & 0xffff;
	if (sec == 0) return 0;
	uint8_t cl = FB((uint16_t)(sec + 0xd));
	uint16_t esi = FW((uint16_t)(sec + 0xe));
	for (;;)
	{
		const uint16_t neighbor = FW((uint16_t)(esi + 8));
		if (neighbor != 0xffff)
			if (PointToWallDistanceSq(esi, 0x26) <= 0x310u) return 1;
		esi = (uint16_t)(esi + 0xc);
		const uint8_t prev = cl;
		cl = (uint8_t)(cl - 1);
		const bool zf = cl == 0, sf = (cl & 0x80) != 0, of = prev == 0x80;
		if (zf || sf != of) break;
	}
	return 0;
}

int DoorSystem::TestDoorQueryNearPlayer(uint16_t bx, uint32_t edi)
{
	const int16_t thr = (int16_t)((uint16_t)world.playerZ + 0x40);
	if ((int16_t)bx >= thr) return 0;
	return ScanPortalWallsNearQuery(RW(edi), world.playerSector);
}

//--------------------------------------------------------------------------
// D13 alloc_door_record (doors.c:608-651)
//--------------------------------------------------------------------------

uint32_t DoorSystem::AllocDoorRecord(uint32_t eaxIn, uint32_t edxIn, uint32_t ediIn)
{
	const uint32_t slot = Addr(POOL) + (uint32_t)G8(COUNT) * STRIDE;
	if (SetupDoorSwingGeometry(eaxIn, slot, edxIn, ediIn)) return 0;
	WD(slot + 4, G32(SPAWN_EDX));
	WW(slot + 0x26, G16(CLOSE_SND));
	WW(slot + 0x28, G16(SHUT_SND));
	const uint32_t e = slot + 0x14;
	WB(e + 9, 0);
	WB(e + 0x10, 0x40);
	WB(e + 8, 0x80);
	WW(e + 0xa, 0);
	const uint8_t b = G8(UNIQUE_ID);
	S8(UNIQUE_ID, b + 1);
	WW(e + 6, (uint16_t)(0xef00u | b));
	const uint16_t cc = G16(OPEN_SND);
	if (cc != 0)
	{
		WW(e + 4, (uint16_t)(cc - 1));
		WW(e + 0xa, 0x3e8);
		if (callees) callees->PlayWorldSoundAtPos(e, (uint16_t)(cc - 1));
	}
	return slot;
}

//--------------------------------------------------------------------------
// D14 alloc_secondary_door_slot (doors.c:653-743)
//--------------------------------------------------------------------------

uint32_t DoorSystem::AllocSecondaryDoorSlot(uint16_t di)
{
	uint32_t esi = Addr(SPOOL);
	for (int n = 6;;)
	{
		if (RW(esi) == di) return 0;
		esi += SSTRIDE;
		if (--n <= 0) break;
	}
	esi = Addr(SPOOL);
	uint32_t slot = 0;
	bool found = false;
	for (int n = 6;;)
	{
		if (RW(esi) == 0) { slot = esi; found = true; break; }
		esi += SSTRIDE;
		if (--n <= 0) break;
	}
	if (!found) return 0;

	WD(slot + 0xa, G32(SPAWN_EDX));
	WW(slot + 0, di);
	WW(slot + 0x10, G16(DWELL_RELOAD));
	const uint8_t cl = FB((uint16_t)(di + 0xd));
	const uint16_t dxv = FW((uint16_t)(di + 2));
	uint16_t bx = FW((uint16_t)(di + 0xe));
	int16_t mn = 0x7fff;
	uint8_t k = cl;
	do
	{
		uint16_t si = FW((uint16_t)(bx + 8));
		if (si != 0xffff)
		{
			si = FW((uint16_t)(si + 6));
			const int16_t v = (int16_t)FW(si);
			if (!(mn < v)) mn = v;
		}
		bx = (uint16_t)(bx + 0xc);
		k = (uint8_t)(k - 1);
	} while ((int8_t)k > 0);
	mn = (int16_t)(mn - 0xa);

	WW(slot + 6, dxv);
	WW(slot + 4, (uint16_t)mn);
	WW(slot + 8, FW(di));
	WB(slot + 2, 0);
	const uint16_t cb = FW((uint16_t)(RW(slot) + 0xe));
	const uint16_t vidx = FW(cb);
	const uint32_t e = slot + 0x16;
	WW(e + 0, GW((uint32_t)vidx + 8));
	WW(e + 2, GW((uint32_t)vidx + 0xa));
	WW(slot + 0x28, G16(CLOSE_SND));
	WW(slot + 0x2a, G16(SHUT_SND));
	WB(e + 9, 0);
	WB(e + 0x10, 0x40);
	WB(e + 8, 0x81);
	WW(e + 0xa, 0);
	const uint8_t b = G8(UNIQUE_ID);
	S8(UNIQUE_ID, b + 1);
	WW(e + 6, (uint16_t)(0xef00u | b));
	const uint16_t cc = G16(OPEN_SND);
	if (cc != 0)
	{
		WW(e + 4, (uint16_t)(cc - 1));
		WW(e + 0xa, 0x3e8);
		if (callees) callees->PlayWorldSoundAtPos(e, (uint16_t)(cc - 1));
	}
	S8(SCOUNT, G8(SCOUNT) + 1);
	return slot;
}

//--------------------------------------------------------------------------
// D15 spawn_door_instance (doors.c:745-800), D16 register_door_swing (doors.c:802-819)
//--------------------------------------------------------------------------

uint32_t DoorSystem::SpawnDoorInstance(uint32_t eaxAx, uint32_t ecx, uint32_t ebxIn, uint32_t edx)
{
	const uint16_t sector = (uint16_t)eaxAx;
	const uint32_t ebx = (ecx != 0) ? (ebxIn * ecx) : ebxIn;
	S16(DWELL_RELOAD, (uint16_t)ebx);
	S32(SPAWN_ECX, ecx);
	S32(SPAWN_EDX, edx);

	if (LookupDoorRecordBySector(sector) != 0) return 0;

	uint16_t di = FW((uint16_t)(sector + 8));
	di = FW((uint16_t)(di + 6));
	if ((int16_t)FW((uint16_t)(di + 0x14)) == -3)
	{
		if (G8(SCOUNT) >= 6) return 0;
		AllocSecondaryDoorSlot(di);
		return 0;
	}

	if (!ResolveDoorNeighborSector(sector))
	{
		if (G8(COUNT) >= 6) return 0;
		const uint16_t edxS = FW((uint16_t)(sector + 6));
		return AllocDoorRecord(sector, edxS, di);
	}

	if (G8(COUNT) >= 5) return 0;
	const uint16_t nbr = G16(NEIGHBOUR);
	if (LookupDoorRecordBySector(nbr) != 0)
	{
		uint16_t di2 = FW((uint16_t)(sector + 8));
		di2 = FW((uint16_t)(di2 + 6));
		const uint16_t edxS = FW((uint16_t)(sector + 6));
		return AllocDoorRecord(sector, edxS, di2);
	}

	uint16_t di3 = FW((uint16_t)(nbr + 8));
	di3 = FW((uint16_t)(di3 + 6));
	const uint32_t slot = Addr(POOL) + (uint32_t)G8(COUNT) * STRIDE;
	const uint16_t edxN = FW((uint16_t)(nbr + 6));
	if (SetupDoorSwingGeometry(nbr, slot, edxN, di3)) return 0;
	WD(slot + 4, G32(SPAWN_EDX));
	uint16_t di4 = FW((uint16_t)(sector + 8));
	di4 = FW((uint16_t)(di4 + 6));
	const uint16_t edxS = FW((uint16_t)(sector + 6));
	(void)AllocDoorRecord(sector, edxS, di4);
	return slot;
}

uint32_t DoorSystem::RegisterDoorSwing(uint16_t faceOffset, uint32_t mul, uint32_t dwell, uint32_t closeShut, uint16_t openSound)
{
	S16(CLOSE_SND, (uint16_t)closeShut);
	S16(OPEN_SND, openSound);
	S16(SHUT_SND, (uint16_t)(closeShut >> 16));
	return SpawnDoorInstance(faceOffset, mul & 0xff, dwell & 0xffff, 0);
}

//--------------------------------------------------------------------------
// D17 toggle_door_open_state (doors.c:905-912) with restart_door_open_sound (audio.c:956-970)
//--------------------------------------------------------------------------

void DoorSystem::RestartDoorOpenSound(uint32_t door)
{
	if (RW(door + 0x1e) != 0 && callees) callees->StopSoundById(RW(door + 0x1a));
	WW(door + 0x1e, 0);
	if (RW(door + 0x26) != 0)
	{
		const uint32_t pos = door + 0x14;
		WW(pos + 4, (uint16_t)(RW(door + 0x26) - 1));
		const uint32_t param = RW(pos + 6);
		WW(pos + 0xa, 0x3e8);
		if (callees) callees->PlayWorldSoundAtPos(pos, param);
	}
	WB(door + 2, RB(door + 2) & 0xfd);
	WB(door + 2, RB(door + 2) | 4);
}

uint32_t DoorSystem::ToggleDoorOpenState(uint32_t poolOffset)
{
	const uint32_t rec = Addr(POOL) + (poolOffset & 0xffff);
	const bool wasSet = (RB(rec + 2) & 4) != 0;
	RestartDoorOpenSound(rec);
	if (wasSet) WB(rec + 2, (uint8_t)(RB(rec + 2) - 4));
	return rec;
}

//--------------------------------------------------------------------------
// D18 tick_secondary_doors (doors.c:921-1003): the sliding doors
//--------------------------------------------------------------------------

void DoorSystem::TickSecondaryDoors(uint32_t edxIn)
{
	uint8_t cl = G8(SCOUNT);
	if (cl == 0) return;
	uint8_t ch = 6;
	uint32_t edi = Addr(SPOOL);
	const uint32_t edx = edxIn + edxIn;

	for (;;)
	{
		if (RW(edi) == 0) goto advance;
		if (RB(edi + 2) & 2)
		{
			if (RW(edi + 0x10) == 0) goto deccl;
			{
				const uint16_t old = RW(edi + 0xe), sub = (uint16_t)edx;
				WW(edi + 0xe, (uint16_t)(old - sub));
				if (old >= sub) goto deccl;
			}
			WB(edi + 2, (uint8_t)(RB(edi + 2) + 2));
			{
				const uint32_t e = edi + 0x16;
				WW(e + 0xa, 0);
				const uint16_t dxv = RW(edi + 0x28);
				if (dxv != 0)
				{
					WW(e + 4, (uint16_t)(dxv - 1));
					WW(e + 0xa, 0x3e8);
					if (callees) callees->PlayWorldSoundAtPos(e, RW(e + 6));
				}
			}
			if (RD(edi + 0xa) != 0 && callees) callees->DoorCallback(RD(edi + 0xa), edi, 3);
			goto deccl;
		}
		if (RB(edi + 2) & 4)
		{
			const uint16_t bx = (uint16_t)(RW(edi + 8) - (uint16_t)edx);
			if (!TestDoorQueryNearPlayer(bx, edi))
			{
				WW(edi + 8, bx);
				if ((int16_t)RW(edi + 8) > (int16_t)RW(edi + 6)) goto writeback;
				if (RW(edi + 0x20) != 0 && callees) callees->StopSoundById(RW(edi + 0x1c));
				{
					const uint16_t snd = RW(edi + 0x2a);
					if (snd != 0 && callees) callees->PlayEntitySound(edi, (uint16_t)(snd - 1), (int16_t)RW(edi + 0x16), (int16_t)RW(edi + 0x18));
				}
				WW(edi + 8, RW(edi + 6));
				{
					const uint16_t si = RW(edi);
					WW(edi, 0);
					S8(SCOUNT, G8(SCOUNT) - 1);
					if (RD(edi + 0xa) != 0 && callees) callees->DoorCallback(RD(edi + 0xa), edi, 1);
					if (si < world.fsSize) { world.fs[si] = (uint8_t)RW(edi + 8); FSetB((uint32_t)si + 1, RW(edi + 8) >> 8); }
				}
				goto deccl;
			}
			WW(edi + 0x10, 1);
			WB(edi + 2, (uint8_t)(RB(edi + 2) - 4));
			goto writeback;
		}
		WW(edi + 8, (uint16_t)(RW(edi + 8) + (uint16_t)edx));
		if ((int16_t)RW(edi + 8) < (int16_t)RW(edi + 4)) goto writeback;
		WW(edi + 8, RW(edi + 4));
		WW(edi + 0xe, RW(edi + 0x10));
		WB(edi + 2, (uint8_t)(RB(edi + 2) + 2));
		if (RW(edi + 0x20) != 0 && callees) callees->StopSoundById(RW(edi + 0x1c));

	writeback:
		{
			const uint16_t si = RW(edi);
			FSetB(si, RW(edi + 8));
			FSetB((uint32_t)si + 1, RW(edi + 8) >> 8);
		}
	deccl:
		if (--cl == 0) return;
	advance:
		edi += SSTRIDE;
		if ((int8_t)(--ch) <= 0) return;
	}
}

//--------------------------------------------------------------------------
// D19 door_compact_one (doors.c:1005-1029): shift the next record down, keeping this one's own pointers
//--------------------------------------------------------------------------

void DoorSystem::CompactOne(uint32_t edi0)
{
	auto move = [this](uint32_t dst, uint32_t src, uint32_t n) {
		std::vector<uint8_t> tmp(n);
		for (uint32_t i = 0; i < n; i++) tmp[i] = RB(src + i);
		for (uint32_t i = 0; i < n; i++) WB(dst + i, tmp[i]);
	};
	uint32_t edi = edi0;
	uint32_t esi = edi + STRIDE;
	move(edi, esi, 0x28); edi += 0x28; esi += 0x28;
	move(edi, esi, 0x02); edi += 0x02; esi += 0x02;
	edi += 0xc; esi += 0xc;
	move(edi, esi, 0xc0); edi += 0xc0;
	for (int dl = 4; dl > 0; dl--)
	{
		const uint32_t save = edi;
		edi += 0xc;
		esi = edi + STRIDE;
		move(edi, esi, 0x1c);
		edi = RD(save + 8);
	}
}

//--------------------------------------------------------------------------
// D20 tick_swinging_doors (doors.c:1031-1200): the hinged doors
//--------------------------------------------------------------------------

void DoorSystem::TickSwingingDoors(uint32_t edxIn)
{
	uint8_t cl = G8(COUNT);
	if (cl == 0) return;
	uint32_t removed = 0;
	uint32_t edi = Addr(POOL);
	int32_t edx;

loop_top:
	{
		const int32_t mul = (int32_t)RD(edi + 0xc);
		if (mul != 0) edx = (int32_t)edxIn * mul;
		else edx = (edxIn >= 8) ? 8 : (int32_t)edxIn;
	}

	if (RB(edi + 2) & 2)
	{
		if (RW(edi + 0xa) == 0) goto L_advance;
		{
			const uint16_t old = RW(edi + 8), sub = (uint16_t)edx;
			WW(edi + 8, (uint16_t)(old - sub));
			if (old >= sub) goto L_advance;
		}
		WB(edi + 2, (uint8_t)(RB(edi + 2) + 2));
		{
			const uint32_t e = edi + 0x14;
			WW(e + 0xa, 0);
			const uint16_t dxv = RW(edi + 0x26);
			if (dxv != 0)
			{
				WW(e + 4, (uint16_t)(dxv - 1));
				WW(e + 0xa, 0x3e8);
				if (callees) callees->PlayWorldSoundAtPos(e, RW(e + 6));
			}
		}
		if (RD(edi + 4) != 0 && callees) callees->DoorCallback(RD(edi + 4), edi, 2);
		goto L_advance;
	}

	if (RW(edi + 0x1e) != 0 && RB(edi + 0x24) != 0x40)
	{
		WB(edi + 0x24, 0x40);
		if (callees) callees->MarkSoundHandleById(RW(edi + 0x1a));
	}
	if (RB(edi + 2) & 4) goto L_closing;
	if (RB(edi + 2) & 1) goto L_open_neg;

	// opening, positive
	if (QuadBoundsHoldPlayer(edi)) goto L_blocked;
	{
		int32_t a = (int8_t)RB(edi + 3);
		S32(SAVED_ANGLE, (uint32_t)a);
		a += edx;
		WB(edi + 3, (uint8_t)a);
		if (a < 0x40) goto L_mid;
		WB(edi + 3, 0x40);
		goto L_complete;
	}

L_complete:
	if (UpdateDoorSwing(edi)) goto L_revert;
	WW(edi + 8, RW(edi + 0xa));
	WB(edi + 2, (uint8_t)(RB(edi + 2) + 2));
	if (RW(edi + 0x1e) != 0 && callees) callees->StopSoundById(RW(edi + 0x1a));
	goto L_rotate;

L_mid:
	if (!UpdateDoorSwing(edi)) goto L_rotate;
L_revert:
	WB(edi + 3, (uint8_t)G32(SAVED_ANGLE));
	goto L_blocked;

L_open_neg:
	if (QuadBoundsHoldPlayer(edi)) goto L_blocked;
	{
		int32_t a = (int8_t)RB(edi + 3);
		S32(SAVED_ANGLE, (uint32_t)a);
		a -= edx;
		WB(edi + 3, (uint8_t)a);
		if (a > -0x40) goto L_mid;
		WB(edi + 3, 0xc0);
		goto L_complete;
	}

L_closing:
	if (QuadBoundsHoldPlayer(edi)) goto L_blocked;
	if (RB(edi + 2) & 1)
	{
		int32_t a = (int8_t)RB(edi + 3);
		S32(SAVED_ANGLE, (uint32_t)a);
		a += edx;
		WB(edi + 3, (uint8_t)a);
		if (a < 0) goto L_mid;
		WB(edi + 3, 0);
		if (UpdateDoorSwing(edi)) goto L_revert;
		goto L_shut;
	}
	{
		int32_t a = (uint8_t)RB(edi + 3);   // zero-extended, as the original's `sub eax,eax; mov al,..`
		S32(SAVED_ANGLE, (uint32_t)a);
		a -= edx;
		WB(edi + 3, (uint8_t)a);
		if (a > 0) goto L_mid;
		WB(edi + 3, 0);
		if (UpdateDoorSwing(edi)) goto L_revert;
		goto L_shut;
	}

L_shut:
	if (RW(edi + 0x1e) != 0 && callees) callees->StopSoundById(RW(edi + 0x1a));
	{
		const uint16_t snd = RW(edi + 0x28);
		if (snd != 0 && callees) callees->PlayEntitySound(edi, (uint16_t)(snd - 1), (int16_t)RW(edi + 0x14), (int16_t)RW(edi + 0x16));
	}
	if (RD(edi + 4) != 0 && callees) callees->DoorCallback(RD(edi + 4), edi, 0);
	{
		const uint16_t siA = RW(edi);
		FSetB((uint16_t)(siA + 0x16), FB((uint16_t)(siA + 0x16)) & 0xfe);
		const uint16_t siB = RW(edi + 0x10);
		FSetB((uint16_t)(siB + 0x16), FB((uint16_t)(siB + 0x16)) & 0xfe);
	}
	if ((int8_t)(cl - 1) > 0)
	{
		uint8_t shifts = (uint8_t)(cl - 1);
		uint32_t d = edi;
		do { CompactOne(d); d += STRIDE; } while ((int8_t)(--shifts) > 0);
	}
	S8(COUNT, G8(COUNT) - 1);
	removed++;
	goto L_next;

L_blocked:
	if (RB(edi + 0x24) != 0)
	{
		WB(edi + 0x24, 0);
		if (callees) callees->MarkSoundHandleById(RW(edi + 0x1a));
	}
L_rotate:
	RotateQuad(edi);
L_advance:
	edi += STRIDE;
L_next:
	if (--cl != 0) goto loop_top;

	if (removed != 0)
	{
		uint8_t c2 = G8(COUNT);
		if (c2 != 0)
		{
			uint32_t p = Addr(POOL);
			do
			{
				const uint16_t sB = RW(p + 0x10);
				FSetB((uint16_t)(sB + 0x16), FB((uint16_t)(sB + 0x16)) | 1);
				const uint16_t sA = RW(p);
				FSetB((uint16_t)(sA + 0x16), FB((uint16_t)(sA + 0x16)) | 1);
				p += STRIDE;
			} while ((int8_t)(--c2) > 0);
		}
	}
}

// D21 tick_doors_for_frame (doors.c:1202-1208). The original returns when no map is loaded; the caller here only
// ticks a level's doors.
void DoorSystem::TickDoorsForFrame(uint32_t frameTicks)
{
	if (world.fs == nullptr) return;
	TickSecondaryDoors(frameTicks);
	TickSwingingDoors(frameTicks);
}

} // namespace roth
