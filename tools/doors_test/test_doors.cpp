// tools/doors_test/test_doors.cpp -- the original's door subsystem against roth_doors (VR_DESIGN.md §18 step 1).
//
// Both sides get the same map (a retail .RAW, its geometry and vertex images built by the movement port's
// PlayerMove::BuildImage, byte for byte the original's 0x90aa8 / 0x90aac) and the same seeded sequence of:
//   register_door_swing on a door face (every face whose far sector is a door, 0xfffd / 0xfffe / 0xffff), with the
//     command's speed byte, dwell, and three sounds drawn from the retail ranges;
//   toggle_door_open_state on a live record;
//   tick_doors_for_frame with a frame of 1-45 ticks;
//   the player put somewhere: often inside a door's leaf box plus its 26-unit margin (the freeze), at its height or
//     above it, or far away.
// After EVERY operation it compares the return value, every call out of the subsystem (sounds, callbacks), the
// whole window 0x8b3c0 .. 0x8c0d4 (the pools, their counts and the door code's globals; the original's stored
// pointers translated to window addresses) and the whole geometry image. Exit 0 when nothing differs.
//
//   test_doors [ops-per-map] <map.RAW> ...
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "roth_doors.h"
#include "roth_playermove.h"
#include "roth_cmdcore.h"

extern "C" {
extern uint8_t fakemem[0x92200];
extern char g_olog[1 << 16];
void env_set_images(uint8_t *fs, uint8_t *gs);
void init_door_pool(void);
uint32_t register_door_swing(uint32_t eax_ax, uint32_t ecx, uint32_t ebx_in, uint32_t edx_params, uint32_t edi_param, uint32_t fs, uint32_t gs);
uint32_t toggle_door_open_state(uint32_t eax_in);
void tick_doors_for_frame(void);
}

namespace
{
using roth::DoorSystem;

std::string g_plog;
struct LogCallees : roth::DoorCallees
{
	void add(const char *fmt, uint32_t a, int b = 0, int c = 0, int n = 1)
	{
		char buf[96];
		if (n == 1) snprintf(buf, sizeof buf, fmt, a);
		else if (n == 2) snprintf(buf, sizeof buf, fmt, a, b);
		else snprintf(buf, sizeof buf, fmt, a, b, c);
		g_plog += buf;
	}
	void PlayWorldSoundAtPos(uint32_t e, uint32_t param) override { add("WORLD %x %u;", e, (int)(param & 0xffff), 0, 2); }
	void StopSoundById(uint32_t id) override { add("STOP %u;", id & 0xffff); }
	void PlayEntitySound(uint32_t rec, uint32_t id, int16_t x, int16_t y) override { (void)rec; add("ENT %u %d %d;", id & 0xffff, x, y, 3); }
	void MarkSoundHandleById(uint32_t id) override { add("MARK %u;", id & 0xffff); }
	void DoorCallback(uint32_t target, uint32_t rec, uint32_t mode) override { (void)rec; (void)mode; add("CALLBACK %x;", target); }
};

uint32_t g_rng = 0x2545f491;
uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }

uint32_t HostRel(uint32_t p)
{
	if (p == 0) return 0;
	return p - (uint32_t)(uintptr_t)&fakemem[DoorSystem::WINDOW_LO] + DoorSystem::BASE;
}

// The original's window in the port's addressing: the bytes as they are, the stored pointers translated.
std::vector<uint8_t> OriginalWindow()
{
	std::vector<uint8_t> w(DoorSystem::BASE + (DoorSystem::WINDOW_HI - DoorSystem::WINDOW_LO), 0);
	memcpy(&w[DoorSystem::BASE], &fakemem[DoorSystem::WINDOW_LO], DoorSystem::WINDOW_HI - DoorSystem::WINDOW_LO);
	auto fix = [&w](uint32_t a) {
		uint32_t v; memcpy(&v, &w[a], 4);
		v = HostRel(v);
		memcpy(&w[a], &v, 4);
	};
	for (int r = 0; r < 6; r++)
	{
		const uint32_t rec = DoorSystem::Addr(DoorSystem::POOL) + (uint32_t)r * DoorSystem::STRIDE;
		fix(rec + 0x2a); fix(rec + 0x2e);
		for (int k = 0; k < 4; k++)
		{
			const uint32_t sub = rec + 0xf6 + (uint32_t)k * 0x40;
			if (k < 3) fix(sub + 8);
			fix(sub + 0x30);
		}
	}
	return w;
}

uint16_t W(const std::vector<uint8_t> &b, uint32_t o) { return o + 1 < b.size() ? (uint16_t)(b[o] | (b[o + 1] << 8)) : 0; }
} // namespace

int main(int argc, char **argv)
{
	int argi = 1;
	long opsPerMap = 20000;
	if (argi < argc && atol(argv[argi]) > 0) opsPerMap = atol(argv[argi++]);
	if (argi >= argc) { printf("test_doors [ops] <map.RAW> ...\n"); return 2; }

	// the table rotate_quad reads (0x72080) and init_door_pool's template (0x724c8), as the original holds them
	for (int i = 0; i < 512; i++) { const int16_t v = roth::CmdCore::Sine512((unsigned)i); memcpy(&fakemem[0x72080 + i * 2], &v, 2); }
	const uint16_t tpl[20] = { 48, 32, 96, 112, 48, 16, 0, 64, 80, 16, 0, 48, 112, 64, 0, 32, 16, 80, 96, 32 };
	memcpy(&fakemem[0x724c8], tpl, sizeof tpl);

	long totalSliding = 0, totalOps = 0, totalRegs = 0, totalSpawned = 0, totalToggles = 0, totalTicks = 0, totalShut = 0, totalFrozen = 0;
	int bad = 0;
	// Pass 0: the maps as they are. Pass 1 (SYNTHETIC): no retail map has a sliding door (a 0xfffd sector), so the
	// sliding-door pool (alloc_secondary_door_slot, tick_secondary_doors) is reached only this way: every other
	// hinged door sector made a 0xfffd one, in both sides' images alike, with the load fixup the original gives it
	// (fixup_raw_sectors_after_load: the ceiling saved at +0x10, the sector shut).
	const int firstMap = argi;
	for (int pass = 0; pass < 2; pass++)
	for (argi = firstMap; argi < argc; argi++)
	{
		FILE *f = fopen(argv[argi], "rb");
		if (!f) { printf("%s: cannot open\n", argv[argi]); return 2; }
		std::vector<uint8_t> raw;
		{ uint8_t buf[65536]; size_t n; while ((n = fread(buf, 1, sizeof buf, f)) > 0) raw.insert(raw.end(), buf, buf + n); }
		fclose(f);
		roth::PlayerMove pm;
		if (!pm.BuildImage(raw.data(), raw.size())) { printf("%s: BuildImage failed\n", argv[argi]); return 2; }

		if (pass == 1)
		{
			const uint16_t s0 = W(pm.es, 4), ns = W(pm.es, (uint16_t)(s0 - 2));
			int flip = 0, made = 0;
			for (uint32_t i = 0; i < ns; i++)
			{
				const uint16_t so = (uint16_t)(s0 + i * 0x1a);
				if (W(pm.es, (uint16_t)(so + 0x14)) != 0xffff || (flip++ & 1)) continue;
				pm.es[so + 0x14] = 0xfd; pm.es[so + 0x15] = 0xff;
				pm.es[so + 0x10] = pm.es[so + 0]; pm.es[so + 0x11] = pm.es[so + 1];   // +0x10 = the ceiling
				pm.es[so + 0] = pm.es[so + 2]; pm.es[so + 1] = pm.es[so + 3];         // shut: ceiling = floor
				made++;
			}
			if (made == 0) continue;
			printf("SYNTHETIC: %d sliding door sector(s) made\n", made);
		}
		std::vector<uint8_t> fsO = pm.es, gsO = pm.gs;           // the original's images
		std::vector<uint8_t> fsP = pm.es, gsP = pm.gs;           // the port's
		fsO.resize(0x10000 + 0x20, 0); gsO.resize(0x10000 + 0x20, 0);   // 16-bit addressing never reads past these
		fsP.resize(0x10000 + 0x20, 0); gsP.resize(0x10000 + 0x20, 0);
		env_set_images(fsO.data(), gsO.data());

		DoorSystem port;
		LogCallees cal;
		port.callees = &cal;
		port.world.fs = fsP.data(); port.world.fsSize = fsP.size();
		port.world.gs = gsP.data(); port.world.gsSize = gsP.size();

		memset(&fakemem[DoorSystem::WINDOW_LO], 0, DoorSystem::WINDOW_HI - DoorSystem::WINDOW_LO);
		g_olog[0] = 0; g_plog.clear();
		init_door_pool();
		port.InitDoorPool();

		// door faces: a face whose far sector is a door (spawn_door_instance's `fs:[fs:[face+8]+6]`, doors.c:697)
		std::vector<uint16_t> faces, sectors;
		{
			const uint16_t f0 = W(pm.es, 6), nf = W(pm.es, (uint16_t)(f0 - 2));
			for (uint32_t i = 0; i < nf; i++)
			{
				const uint16_t face = (uint16_t)(f0 + i * 0xc);
				const uint16_t sis = W(pm.es, (uint16_t)(face + 8));
				if (sis == 0xffff) continue;
				const uint16_t far = W(pm.es, (uint16_t)(sis + 6));
				if (W(pm.es, (uint16_t)(far + 0x14)) >= 0xfffd) faces.push_back(face);
			}
			const uint16_t s0 = W(pm.es, 4), ns = W(pm.es, (uint16_t)(s0 - 2));
			for (uint32_t i = 0; i < ns; i++) sectors.push_back((uint16_t)(s0 + i * 0x1a));
		}
		printf("%s: %zu door faces, %zu sectors\n", argv[argi], faces.size(), sectors.size());
		if (faces.empty()) continue;

		auto setPlayer = [&](int16_t x, int16_t y, int16_t z, uint16_t sec) {
			memcpy(&fakemem[0x90a8e], &x, 2); memcpy(&fakemem[0x90a96], &y, 2); memcpy(&fakemem[0x90a92], &z, 2);
			memcpy(&fakemem[0x90c12], &sec, 2);
			port.world.playerX = x; port.world.playerY = y; port.world.playerZ = z; port.world.playerSector = sec;
		};
		setPlayer(-30000, -30000, 0, 0);

		const char *what = "init";
		for (long op = 0; op <= opsPerMap; op++)
		{
			// compare (after init, then after every operation)
			const std::vector<uint8_t> ow = OriginalWindow();
			const bool logSame = g_plog == g_olog;
			int winDiff = -1, fsDiff = -1;
			for (size_t i = 0; i < ow.size(); i++) if (ow[i] != port.mem[i]) { winDiff = (int)i; break; }
			for (size_t i = 0; i < fsO.size(); i++) if (fsO[i] != fsP[i]) { fsDiff = (int)i; break; }
			if (!logSame || winDiff >= 0 || fsDiff >= 0)
			{
				printf("DIFFER %s op %ld (%s):", argv[argi], op, what);
				if (!logSame) printf("\n  calls original [%s]\n  calls port     [%s]", g_olog, g_plog.c_str());
				if (winDiff >= 0)
					printf("\n  window at %#x (canon %#x): original %02x port %02x", winDiff,
						winDiff - DoorSystem::BASE + DoorSystem::WINDOW_LO, ow[winDiff], port.mem[winDiff]);
				if (fsDiff >= 0) printf("\n  geometry at %#x: original %02x port %02x", fsDiff, fsO[fsDiff], fsP[fsDiff]);
				printf("\n");
				bad++;
				break;
			}
			g_olog[0] = 0; g_plog.clear();
			if (op == opsPerMap) break;
			totalOps++;

			const uint32_t pick = rnd() % 100;
			const uint8_t cnt = fakemem[DoorSystem::COUNT];
			if (pick < 12)
			{
				what = "register";
				const uint16_t face = faces[rnd() % faces.size()];
				static const uint32_t muls[] = { 0, 1, 1, 1, 2, 3, 4, 44 };
				static const uint32_t dwells[] = { 0, 600, 600, 600, 100, 30 };
				const uint32_t mul = muls[rnd() % 8];
				const uint32_t dwell = (rnd() % 4) ? dwells[rnd() % 6] : rnd() % 1200;
				const uint32_t closeSnd = (rnd() % 3) ? 0 : 1 + rnd() % 320, shutSnd = (rnd() % 3) ? 0 : 1 + rnd() % 320;
				const uint32_t openSnd = (rnd() % 3) ? 0 : 1 + rnd() % 320;
				const uint32_t closeShut = (shutSnd << 16) | closeSnd;
				const uint32_t ro = register_door_swing(face, mul, dwell, closeShut, openSnd,
					(uint32_t)(uintptr_t)fsO.data(), (uint32_t)(uintptr_t)gsO.data());
				const uint32_t rp = port.RegisterDoorSwing(face, mul, dwell, closeShut, (uint16_t)openSnd);
				totalRegs++;
				if (rp) totalSpawned++;
				if (HostRel(ro) != rp) { printf("DIFFER %s op %ld: register returned original %#x port %#x\n", argv[argi], op, HostRel(ro), rp); bad++; break; }
			}
			else if (pick < 22)
			{
				what = "toggle";
				if (cnt == 0) continue;
				const uint32_t off = (rnd() % cnt) * DoorSystem::STRIDE;
				const uint32_t ro = toggle_door_open_state(off), rp = port.ToggleDoorOpenState(off);
				totalToggles++;
				if (HostRel(ro) != rp) { printf("DIFFER %s op %ld: toggle returned original %#x port %#x\n", argv[argi], op, HostRel(ro), rp); bad++; break; }
			}
			else if (pick < 34)
			{
				what = "player";
				if (cnt != 0 && (rnd() % 3) != 0)
				{
					// at a live door: inside its leaf's rotated box, the 26-unit margin, or just outside
					const uint32_t rec = DoorSystem::Addr(DoorSystem::POOL) + (rnd() % cnt) * DoorSystem::STRIDE;
					const uint32_t pts = port.RD(rec + 0x2e) + 0x82;
					const int k = (int)(rnd() % 4);
					const int16_t cx = (int16_t)port.RW(pts + k * 0x10), cy = (int16_t)port.RW(pts + k * 0x10 + 4);
					const int16_t x = (int16_t)(cx + (int)(rnd() % 90) - 45), y = (int16_t)(cy + (int)(rnd() % 90) - 45);
					const uint16_t ds = port.RW(rec);
					const int16_t z = (int16_t)((rnd() % 2) ? W(fsP, (uint16_t)(ds + 2)) : (int16_t)(W(fsP, ds) + (int)(rnd() % 200) - 100));
					setPlayer(x, y, z, (rnd() % 2) ? ds : sectors[rnd() % sectors.size()]);
				}
				else if (fakemem[DoorSystem::SCOUNT] != 0 && (rnd() % 2))
				{
					// at a sliding door: on its portal walls, at or above its moving word
					uint32_t s = DoorSystem::Addr(DoorSystem::SPOOL);
					for (int i = 0; i < 6 && port.RW(s) == 0; i++) s += DoorSystem::SSTRIDE;
					const uint16_t ds = port.RW(s);
					const int16_t x = (int16_t)((int16_t)port.RW(s + 0x16) + (int)(rnd() % 200) - 100);
					const int16_t y = (int16_t)((int16_t)port.RW(s + 0x18) + (int)(rnd() % 200) - 100);
					setPlayer(x, y, (int16_t)((int16_t)port.RW(s + 8) + (int)(rnd() % 160) - 100), (rnd() % 4) ? sectors[rnd() % sectors.size()] : ds);
				}
				else setPlayer((int16_t)(rnd() % 8000 - 4000), (int16_t)(rnd() % 8000 - 4000), (int16_t)(rnd() % 600), sectors[rnd() % sectors.size()]);
			}
			else
			{
				what = "tick";
				static const uint32_t ticks[] = { 1, 2, 2, 2, 3, 4, 6, 8, 9, 12, 20, 45 };
				const uint32_t t = ticks[rnd() % 12];
				const uint8_t before = fakemem[DoorSystem::COUNT];
				int32_t ts = (int32_t)t; memcpy(&fakemem[0x85324], &ts, 4);
				tick_doors_for_frame();
				port.TickDoorsForFrame(t);
				totalTicks++;
				if (fakemem[DoorSystem::SCOUNT] != 0) totalSliding++;
				if (fakemem[DoorSystem::COUNT] < before) totalShut += before - fakemem[DoorSystem::COUNT];
				if (g_plog.find("MARK") != std::string::npos) totalFrozen++;
			}
		}
	}
	printf("%ld operation(s): %ld register(s) (%ld spawned), %ld toggle(s), %ld tick(s) (%ld door(s) shut and removed, "
		"%ld tick(s) with a blocked swing, %ld with a sliding door moving)\n", totalOps, totalRegs, totalSpawned, totalToggles, totalTicks, totalShut, totalFrozen, totalSliding);
	printf(bad ? "%d map(s) DIFFER\n" : "0 differences\n", bad);
	return bad ? 1 : 0;
}
