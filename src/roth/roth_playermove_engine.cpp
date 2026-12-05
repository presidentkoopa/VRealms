//
// The original's player movement driving the engine's Realms player (roth_playermove_engine.h).
//
// THE RULES ARE NOT HERE. They are roth_playermove.cpp, engine-free and diffed tick by tick against
// the running original (tools/move_test). This file only:
//   - keeps the port's copy of the original's memory current from the live level (sector and
//     platform heights, +0x0c, the door bits and leaves, the objects, the creature pool, the 0x41
//     shift, the dialogue freeze, the health);
//   - turns the engine's command into the original's held keys (flat keys, sticks, jump, crouch)
//     and folds the engine's yaw (mouse, headset, snap turn) into its angle;
//   - runs two 70 Hz ticks and one frame of fts 2 a tic (GAME_core.md 2.3, option (a));
//   - writes the result to the pawn: position (wrap- and room-shifted back to engine space), yaw,
//     eye height.
// docs/PLAYER_MOVEMENT_PORT.md lists each part with its source line and what is and is not wired.
//
//---------------------------------------------------------------------------
// SPDX-License-Identifier: GPL-3.0-or-later
//---------------------------------------------------------------------------
//

#include "roth_playermove_engine.h"
#include "roth_sound.h"   // SoundPlayPersistent (the landing thud)
#include "roth_playermove.h"
#include "roth_actors_engine.h"
#include "roth_runtime.h"
#include "roth_raw.h"
#include "roth_log.h"
#include "roth_install.h"

#include "actor.h"
#include "actorinlines.h"
#include "d_player.h"
#include "g_levellocals.h"
#include "playsim/p_local.h"
#include "printf.h"
#include "c_cvars.h"
#include "hw_vrmodes.h"
#include "d_event.h"

#include <math.h>
#include <map>
#include <utility>
#include <algorithm>

EXTERN_CVAR(Bool, cl_run)
extern float remote_movementForward, remote_movementSideways;   // the VR movement stick (vk_openxrdevice.cpp), -1..1

// NOT ARCHIVED, any of them (CLAUDE.md: the ini is shared with the hands build).
// roth_move_log 1: one line a tic with the original's position, angle, sector, heights, health.
CVAR(Int, roth_move_log, 0, 0)
namespace roth
{

namespace
{

struct Host : PlayerMoveHost
{
	std::map<uint32_t, std::pair<int, int>> obAt;   // an object's offset in ob -> its (sector, index) in the live map
	void DamageDirect(uint32_t damage) override
	{
		ActorsDamagePlayerDirect(damage);
		Printf("[roth_move] fall damage %u (apply_direct_damage_to_player), health now %d\n", damage, (int)PlayerHealth());
	}
	void LandingSound(uint32_t sound) override
	{
		// start_persistent_looping_sound (player.c:292-295 -> audio.c:765-771): the landing thud, the 0x27283 effect
		// body that SoundPlayPersistent ports.
		SoundPlayPersistent(sound, 0);
	}
	void ContactTrigger(uint32_t ob) override
	{
		// fire_tracked_object_trigger (raw_commands.c:2966-2996): the object the player walked into, by its place in
		// the objects buffer this tic was built from (SyncWorld).
		auto it = obAt.find(ob);
		if (it == obAt.end()) { Printf("[roth_move] contact trigger of object at ob+%x: no such object in the live map\n", ob); return; }
		FireTrackedObjectTrigger(it->second.first, it->second.second);
	}
};

struct State
{
	std::vector<uint8_t> raw;
	PlayerMove pm;
	Host host;
	bool active = false, synced = false;
	FLevelLocals *level = nullptr;
	const Map *map = nullptr;
	int wrapX = 0, wrapY = 0;
	// the command, taken in P_PlayerThink
	uint32_t held = 0;
	bool shift = false, crouchToggle = false;
	bool analog = false;            // VR: the stick's push and direction (MoveInput::analog)
	double fwd = 0., side = 0.;
	// the yaw the engine applied that the original's angle has not taken yet (512ths of a turn)
	double yawFrac = 0.;
	DAngle lastYaw = nullAngle;
	DVector3 lastPos = { 0., 0., 0. };
	double lastShiftX = 0., lastShiftY = 0.;
	// the headset's moves since the last frame
	double roomX = 0., roomY = 0.;
	int tics = 0;
	bool tuned = false;          // the first map's tuning read (once a session)
	bool sessionTuned = false;
} g_move;

// A 16.16 value as a decimal with 4 places, rounded half up by integer arithmetic: printf's own
// rounding of an exact tie differs between C runtimes (glibc 647.1562, MSVC 647.1563).
static const char *Fix4(uint32_t v, char *buf)
{
	const int32_t s = (int32_t)v;
	const uint64_t a = s < 0 ? (uint64_t)(-(int64_t)s) : (uint64_t)s;
	uint64_t ip = a >> 16, fp = ((a & 0xffff) * 10000 + 0x8000) >> 16;
	if (fp >= 10000) { ip++; fp -= 10000; }
	snprintf(buf, 32, "%s%llu.%04llu", s < 0 ? "-" : "", (unsigned long long)ip, (unsigned long long)fp);
	return buf;
}

AActor *Pawn(FLevelLocals *level)
{
	if (level == nullptr || consoleplayer < 0) return nullptr;
	player_t *p = &players[consoleplayer];
	return p->mo != nullptr && p->mo->Level == level ? (AActor *)p->mo : nullptr;
}

int16_t W16(int v) { return (int16_t)(uint16_t)(v & 0xffff); }

// engine x,y in a Realms sector -> the original's map space (the loader's wrap shift and the room
// shift of stacked rooms taken off)
void ToOriginal(int sectorIndex, double ex, double ey, double &ox, double &oy)
{
	double dx = 0., dy = 0.;
	if (sectorIndex >= 0) SectorShift(sectorIndex, dx, dy);
	ox = ex - dx - g_move.wrapX;
	oy = ey - dy - g_move.wrapY;
}

// The live parts of the original's memory, from the level as it stands.
void SyncWorld()
{
	PlayerMove &pm = g_move.pm;
	const Map &m = *g_move.map;
	const int n = pm.SectorCount() < (int)m.sectors.size() ? pm.SectorCount() : (int)m.sectors.size();
	pm.doors.clear();
	for (int i = 0; i < n; i++)
	{
		const Sector &s = m.sectors[i];
		pm.SetSectorHeights(i, s.ceilingHeight, s.floorHeight);
		pm.SetSectorTextureOverride(i, s.textureMapOverride);
		if (s.platformIndex >= 0 && (size_t)s.platformIndex < m.platforms.size())
			pm.SetPlatformHeights(i, m.platforms[s.platformIndex].undersideZ, m.platforms[s.platformIndex].topZ);
	}
	// THE DOOR POOL, as the original's collision reads it: roth_doors owns the records and the sectors' +0x16 door
	// tag (it writes that byte into this image itself, doors.c:529-536, 1149-1152, 1185-1197), so nothing here
	// guesses either from the engine's polyobjects.
	for (int r = 0, n2 = RealmsDoorPoolCount(); r < n2; r++)
	{
		MoveDoor d;
		if (RealmsDoorPoolEntry(r, d.sector, d.sectorB, d.x, d.y)) pm.doors.push_back(d);
	}
	// the objects buffer (0x90aa4) rebuilt from the live objects: a word per sector from +2 (the
	// sector's list offset, 0 = none), then each list: a count byte, a pad byte, 16 bytes an object
	std::vector<uint8_t> &ob = pm.ob;
	ob.assign(2 + (size_t)n * 2, 0);
	g_move.host.obAt.clear();
	std::map<std::pair<int, int>, uint32_t> where;
	for (int i = 0; i < n && (size_t)i < m.objects.size(); i++)
	{
		const std::vector<Object> &os = m.objects[i];
		if (os.empty()) continue;
		const size_t at = ob.size();
		if (at > 0xffff) break;
		ob[2 + i * 2] = (uint8_t)at; ob[3 + i * 2] = (uint8_t)(at >> 8);
		ob.push_back((uint8_t)(os.size() > 255 ? 255 : os.size()));
		ob.push_back(0);
		for (size_t k = 0; k < os.size() && k < 255; k++)
		{
			const Object &o = os[k];
			uint8_t r[16];
			auto put = [&](int off, uint16_t v) { r[off] = (uint8_t)v; r[off + 1] = (uint8_t)(v >> 8); };
			put(0, (uint16_t)(o.x - g_move.wrapX)); put(2, (uint16_t)(o.y - g_move.wrapY));
			r[4] = o.textureIndex; r[5] = o.textureSource; r[6] = o.rotation; r[7] = o.flags; r[8] = o.light; r[9] = o.renderType;
			put(0xa, (uint16_t)o.z); put(0xc, o.unk0C); put(0xe, o.commandID);
			where[std::make_pair(i, (int)k)] = (uint32_t)ob.size();
			g_move.host.obAt[(uint32_t)ob.size()] = std::make_pair(i, (int)k);
			ob.insert(ob.end(), r, r + 16);
		}
	}
	std::vector<std::pair<int, int>> pool;
	ActorsPoolObjects(pool);
	pm.pool.clear();
	for (const auto &p : pool)
	{
		auto it = where.find(p);
		pm.pool.push_back(it != where.end() ? it->second : 0);
	}
	if (const std::vector<uint8_t> *d = ActorsCollisionDims()) pm.dims = *d;
	pm.speedShift = RealmsSpeedShift();
	RealmsDialogueFreeze(pm.dialogueBusy, pm.freezeGate);
	pm.health = PlayerHealth();
	pm.movementMode = 1;
	pm.runToggle = cl_run ? 1u : 0u;
}

// Take the pawn as it stands: the first tic, and after anything else moved it (an arrival, a warp,
// a savegame).
void Resync(AActor *mo)
{
	PlayerMove &pm = g_move.pm;
	const int si = mo->Sector != nullptr ? mo->Sector->Index() : -1;
	double ox, oy;
	ToOriginal(si, mo->X(), mo->Y(), ox, oy);
	const int16_t ix = W16((int)floor(ox)), iy = W16((int)floor(oy)), iz = W16((int)floor(mo->Z()));
	const uint16_t hint = (si >= 0 && si < pm.SectorCount()) ? pm.SectorOffset(si) : 0;
	const uint16_t found = pm.Locate(ix, iy, iz, hint);
	// THE ORIGINAL'S PLAYER IS ALWAYS IN A SECTOR. A pawn put where its own sector search finds none (a
	// test pose in the void, a door's annulus) cannot be taken: the original's movement then runs on
	// sector 0's offset, which crashed the first click proof run. Keep the last place the original
	// held instead, and say so.
	if (found == 0 && g_move.synced)
	{
		Printf("[roth_move] REFUSED: the pawn was put at x=%d y=%d z=%d, in no sector the original finds; kept at the last place\n", ix, iy, iz);
		mo->SetOrigin(g_move.lastPos, false);
		mo->Vel.Zero();
		return;
	}
	pm.sector = found;
	pm.sectorCache = pm.sector;
	pm.x = (uint32_t)(int32_t)lround(ox * 65536.);
	pm.y = (uint32_t)(int32_t)lround(oy * 65536.);
	pm.z = (uint32_t)(int32_t)lround(mo->Z() * 65536.);
	const double a = (mo->Angles.Yaw.Degrees() - 90.) * 512. / 360.;
	const double whole = floor(a);
	// The original's angle is a 16-bit word that only ever turns by adding (renderer.c:1223-1230); every
	// reader masks it (the sine lookups & 0x3fe of twice it, fire_sector_trigger & 0x1ff), so only the
	// low 9 bits mean anything. A re-take starts it in 0..511, as a map's start angle is.
	pm.angle = (uint16_t)((int)whole & 0x1ff);
	g_move.yawFrac = a - whole;
	pm.ResetQueues();
	g_move.lastYaw = mo->Angles.Yaw;
	g_move.synced = true;
	g_move.roomX = g_move.roomY = 0.;
	Printf("[roth_move] taken from the pawn: x=%d y=%d z=%d angle=%u sector %d\n", ix, iy, iz, pm.angle, pm.SectorIndex(pm.sector));
}

void WritePawn(AActor *mo, bool teleported)
{
	PlayerMove &pm = g_move.pm;
	const int si = pm.SectorIndex(pm.sector);
	double dx = 0., dy = 0.;
	if (si >= 0) SectorShift(si, dx, dy);
	const DVector3 pos((int32_t)pm.x / 65536. + g_move.wrapX + dx, (int32_t)pm.y / 65536. + g_move.wrapY + dy, (int32_t)pm.z / 65536.);
	mo->SetOrigin(pos, true);
	if (teleported || dx != g_move.lastShiftX || dy != g_move.lastShiftY) mo->ClearInterpolation();
	g_move.lastShiftX = dx; g_move.lastShiftY = dy;
	mo->Vel.Zero();
	mo->Angles.Yaw = DAngle::fromDeg(90. + ((int16_t)pm.angle + g_move.yawFrac) * 360. / 512.);
	if (player_t *p = mo->player)
	{
		// the eye: player_z + 0x8c112 (update_view_transform_params, player.c:80-81). In VR without the walk bob
		// (owner in the headset, 2026-11-24: "movement has massive headbobbing"): the headset is the eye.
		const uint16_t eye = VRMode::GetVRModeCached(true)->IsVR() ? pm.EyeNoBob() : pm.camHeight;
		p->viewheight = eye;
		p->deltaviewheight = 0;
		p->viewz = pos.Z + eye;
	}
	g_move.lastPos = mo->Pos();
	g_move.lastYaw = mo->Angles.Yaw;
}

} // namespace

void PlayerMoveSetRaw(const std::vector<uint8_t> &bytes) { g_move.raw = bytes; }

void PlayerMoveBeginLevel(const Map &map, FLevelLocals *level, Log *log)
{
	g_move.active = false;
	g_move.synced = false;
	g_move.level = level;
	g_move.map = &map;
	g_move.wrapX = map.wrapShiftX; g_move.wrapY = map.wrapShiftY;
	g_move.held = 0; g_move.shift = false; g_move.crouchToggle = false;
	g_move.roomX = g_move.roomY = 0.;
	g_move.tics = 0;
	// The player's state is the game's, not the map's (the original's globals live across maps): only
	// the image is rebuilt here. Position, angle and sector are taken from the pawn on the first tic.
	PlayerMove &pm = g_move.pm;
	pm.host = &g_move.host;
	if (!pm.BuildImage(g_move.raw.data(), g_move.raw.size()))
	{
		if (log != nullptr) log->Line("player movement: the RAW image could not be built; the engine's own movement stays");
		Printf("[roth_move] the RAW image could not be built: the engine's own movement stays\n");
		return;
	}
	g_move.tuned = false;
	g_move.active = true;
	if (log != nullptr) log->Line("player movement: the original's (roth_playermove), %d sectors in its image", pm.SectorCount());
}

void PlayerMoveEndLevel()
{
	g_move.active = false;
	g_move.synced = false;
	g_move.level = nullptr;
	g_move.map = nullptr;
}

bool PlayerMoveOwns(const player_t *player)
{
	return g_move.active && player != nullptr && player->mo != nullptr && player->mo->Level == g_move.level
		&& player == &players[consoleplayer];
}

bool PlayerMoveOwnsTurnKeys() { return g_move.active; }
int PlayerMoveSpeedAccum() { return (int)g_move.pm.speedAccum; }

void PlayerMoveFaceChanged(int faceIndex)
{
	if (g_move.map == nullptr) return;
	const Map &m = *g_move.map;
	if (faceIndex < 0 || (size_t)faceIndex >= m.faces.size()) return;
	static const Map *built = nullptr;
	static std::vector<uint32_t> faceOffset;
	if (built != &m || faceOffset.size() != m.faces.size())
	{
		faceOffset.assign(m.faces.size(), 0);
		for (const auto &kv : m.faceByOffset) if (kv.second >= 0 && (size_t)kv.second < faceOffset.size()) faceOffset[kv.second] = kv.first;
		built = &m;
	}
	const Face &f = m.faces[faceIndex];
	const uint32_t fo = faceOffset[faceIndex];
	if (fo != 0) g_move.pm.SetImageByte(fo + 0x0a, (uint8_t)(f.collisionFlags & 0xff));
	if (f.textureMap >= 0 && (size_t)f.textureMap < m.textureMaps.size() && f.textureMapOffset != 0)
	{
		const TextureMap &tm = m.textureMaps[f.textureMap];
		const uint32_t to = f.textureMapOffset;
		g_move.pm.SetImageWord(to + 2, tm.midTexture);
		g_move.pm.SetImageWord(to + 4, tm.upperTexture);
		g_move.pm.SetImageWord(to + 6, tm.lowerTexture);
		g_move.pm.SetImageByte(to + 8, tm.flags);
		if (tm.extended) g_move.pm.SetImageWord(to + 0x0a, (uint16_t)(tm.shiftX | (tm.shiftY << 8)));
	}
}   // g_move_speed_accum (0x7e8d8): walk-in triggers' +0x07 & 4

void PlayerMoveTakeCmd(player_t *player)
{
	if (!PlayerMoveOwns(player)) return;
	usercmd_t &cmd = player->cmd;
	const int DZ = 0x1000;      // a stick's or key's move counts as the key when past 1/8 of full
	uint32_t h = 0;
	if (cmd.forwardmove > DZ) h |= 1u << MK_FORWARD;
	if (cmd.forwardmove < -DZ) h |= 1u << MK_BACK;
	if (cmd.sidemove > DZ) h |= 1u << MK_STRAFE_RIGHT;
	if (cmd.sidemove < -DZ) h |= 1u << MK_STRAFE_LEFT;
	if (!(cmd.buttons & BT_STRAFE))
	{
		if (cmd.buttons & BT_LEFT) h |= 1u << MK_TURN_LEFT;
		if (cmd.buttons & BT_RIGHT) h |= 1u << MK_TURN_RIGHT;
	}
	if (cmd.buttons & BT_JUMP) h |= 1u << MK_JUMP;
	// crouch: the held key, the engine's crouch toggle (consumed here)
	if (player->crouching != 0 && player->crouching != 10) { g_move.crouchToggle = !g_move.crouchToggle; }
	player->crouching = 0;
	bool crouch = (cmd.buttons & BT_CROUCH) != 0 || g_move.crouchToggle;
	if (crouch) h |= 1u << MK_CROUCH;
	// THE ANALOG STICK in VR (MoveInput::analog; owner in the headset, 2026-11-24: "no analog movement"). The device's
	// own movement-stick values (vk_openxrdevice.cpp: the movement hand's stick, its dead zone and curve, zero while
	// the grip modifier suppresses locomotion), not the command: the stick also reaches the bindings as four
	// exclusive virtual keys (+forward ... on axis1/axis2, no diagonals), which made it a 4-way switch. In VR the
	// move keys are replaced by the stick: one held bit while it is pushed (the original's key path runs, its
	// dialogue freeze included), its direction and push from the stick.
	g_move.analog = VRMode::GetVRModeCached(true)->IsVR();
	if (g_move.analog)
	{
		g_move.fwd = std::clamp((double)remote_movementForward, -1., 1.);
		g_move.side = std::clamp((double)remote_movementSideways, -1., 1.);
		h &= ~((1u << MK_FORWARD) | (1u << MK_BACK) | (1u << MK_STRAFE_LEFT) | (1u << MK_STRAFE_RIGHT));
		if (g_move.fwd != 0. || g_move.side != 0.) h |= 1u << MK_FORWARD;
	}
	g_move.held = h;
	g_move.shift = (cmd.buttons & BT_SPEED) != 0;

	// the engine moves nothing: no thrust, no jump, no crouch, no gravity (the yaw and pitch stay
	// with the engine; the yaw is folded into the original's angle every tic)
	cmd.forwardmove = cmd.sidemove = cmd.upmove = 0;
	cmd.buttons &= ~(BT_JUMP | BT_CROUCH);
	player->mo->flags |= MF_NOGRAVITY;
	player->mo->Vel.Zero();
}

bool PlayerMoveRenderMove(player_t *player, bool teleport, double dx, double dy)
{
	if (!PlayerMoveOwns(player)) return false;
	if (teleport) return true;     // no teleport: the original moves the player only by walking
	g_move.roomX += dx;            // the headset's own moves in the room (the device's), as the player's
	g_move.roomY += dy;
	return true;
}

void PlayerMoveTick(FLevelLocals *level)
{
	if (!g_move.active || level != g_move.level || g_move.map == nullptr) return;
	AActor *mo = Pawn(level);
	if (mo == nullptr) return;
	PlayerMove &pm = g_move.pm;

	// init_movement_tuning_from_first_map (map_load.c:197-209) runs for the game's FIRST map only, at
	// start-up and on a new game (game_core.c:1071, :467); its MOVE_SPEED, height, climb and fit stay
	// for the whole game. The retail maps disagree (STUDY1 5/72/32/48, CHURCH1 7/72/32/48, MAZE
	// 9/72/32/24 ...), so it matters which map they come from.
	if (!g_move.sessionTuned)
	{
		const std::string first = RealmsFirstMapName();
		std::vector<uint8_t> bytes;
		if (!first.empty()) bytes = Install::ReadWholeFile(TheInstall().MapFile(first.c_str()));
		PlayerMove tmp;
		if (!bytes.empty() && tmp.BuildImage(bytes.data(), bytes.size()))
		{
			tmp.InitTuning();
			pm.moveSpeed = tmp.moveSpeed; pm.maxClimb = tmp.maxClimb; pm.minFit = tmp.minFit; pm.restHeight = tmp.restHeight;
			pm.height = tmp.height; pm.camHeight = tmp.camHeight;
			g_move.sessionTuned = true;
			Printf("[roth_move] tuning from the first map %s: MOVE_SPEED %u, height %d, max climb %u, min fit %u\n",
				first.c_str(), pm.moveSpeed, (int)pm.restHeight, pm.maxClimb, pm.minFit);
		}
		else if (!g_move.tuned)
		{
			// no first map known: this map's own block, said out loud
			pm.InitTuning();
			Printf("[roth_move] the first map is not known: tuning from this map (MOVE_SPEED %u, height %d, max climb %u, min fit %u)\n",
				pm.moveSpeed, (int)pm.restHeight, pm.maxClimb, pm.minFit);
		}
		g_move.tuned = true;
	}

	SyncWorld();

	// Anything but this file moved the pawn (an arrival, a warp, a load, a test command's placement):
	// take it from there. A placement is kept for its tic: the port adopts it and moves nothing, so a
	// test that places the pawn every tic holds it exactly instead of the collision pushing it off a
	// wall and the test putting it back (seen as 340,2340 / 346,2314 alternating). The next tic
	// without a placement moves on from it under the original's rules.
	if (!g_move.synced) Resync(mo);
	else if ((mo->Pos() - g_move.lastPos).Length() > 0.5)
	{
		Resync(mo);
		g_move.lastPos = mo->Pos();
		g_move.lastYaw = mo->Angles.Yaw;
		g_move.tics++;
		if (roth_move_log)
			Printf("[roth_move] tic %d placed: taken as it stands, no movement this tic\n", level->maptime);
		return;
	}

	// The engine's yaw since the last tic (the mouse, the headset, the snap turn) into the angle.
	{
		const double d = deltaangle(g_move.lastYaw, mo->Angles.Yaw).Degrees() * 512. / 360.;
		g_move.yawFrac += d;
		const double whole = floor(g_move.yawFrac);
		pm.angle = (uint16_t)(pm.angle + (int)whole);
		g_move.yawFrac -= whole;
	}

	const bool teleported = false;


	// player_movement_tick twice (the 70 Hz ISR), then one frame of move_player_with_collision with
	// fts 2 (GAME_core.md 2.3 option (a)).
	MoveInput in;
	in.held = g_move.held;
	in.shift = g_move.shift;
	in.analog = g_move.analog;
	in.fwd = g_move.fwd;
	in.side = g_move.side;
	pm.Tick(in);
	pm.Tick(in);
	if (g_move.roomX != 0. || g_move.roomY != 0.)
	{
		if (pm.AddExtraDelta((int32_t)lround(g_move.roomX * 65536.), (int32_t)lround(g_move.roomY * 65536.)))
			g_move.roomX = g_move.roomY = 0.;
	}
	pm.Frame(2);
	pm.ClampViewPitch();
	WritePawn(mo, teleported);
	g_move.tics++;

	if (roth_move_log)
	{
		char bx[32], by[32], bz[32];
		Printf("[roth_move] tic %d x=%s y=%s z=%s angle=%u sector=%d height=%u eye=%u fall=%d,%d jump=%d crouch=%d keys=%03x health=%d\n",
			level->maptime, Fix4(pm.x, bx), Fix4(pm.y, by), Fix4(pm.z, bz), pm.angle & 0x1ff,
			pm.SectorIndex(pm.sector), pm.height, pm.camHeight, pm.fallState, pm.fallAccum, pm.jumpPhase, pm.crouchMode, g_move.held,
			(int)PlayerHealth());
	}
}

bool PlayerMoveOriginalPose(int engineSector, const DVector3 &pos, DAngle yaw, int &x, int &y, int &z, int &angle, int &sectorOffset)
{
	PlayerMove &pm = g_move.pm;
	double ox, oy;
	ToOriginal(engineSector, pos.X, pos.Y, ox, oy);
	x = (int)floor(ox); y = (int)floor(oy); z = (int)floor(pos.Z);
	const uint16_t hint = (engineSector >= 0 && engineSector < pm.SectorCount()) ? pm.SectorOffset(engineSector) : 0;
	sectorOffset = pm.Locate(W16(x), W16(y), W16(z), hint);
	angle = (int)floor((yaw.Degrees() - 90.) * 512. / 360.) & 0x1ff;
	return sectorOffset != 0;
}

// Engine x,y in Realms sector `engineSector` -> the original's map space, exactly (ToOriginal).
void PlayerMoveToOriginal(int engineSector, double ex, double ey, double &ox, double &oy)
{
	ToOriginal(engineSector, ex, ey, ox, oy);
}

// The original's pose as the movement port holds it now: the words a probe of the original reads (0x90a8e x, 0x90a96
// y, 0x90a92 z, 0x90a8a angle, 0x90c12 sector). The view pitch is the pawn's (the pick reads Angles.Pitch), not
// this file's. False before the movement has taken the pawn.
bool PlayerMoveOriginalNow(int &x, int &y, int &z, int &angle, int &sectorOffset)
{
	const PlayerMove &pm = g_move.pm;
	if (!g_move.synced) return false;
	x = (int16_t)(uint16_t)(pm.x >> 16); y = (int16_t)(uint16_t)(pm.y >> 16); z = (int16_t)(uint16_t)(pm.z >> 16);
	angle = pm.angle & 0x1ff; sectorOffset = pm.sector;
	return true;
}

// The original's map place -> the engine's (ToOriginal's inverse): the sector the original's own search finds there,
// then that sector's room shift and the loader's wrap put back. False when the original finds no sector.
bool PlayerMoveFromOriginal(int x, int y, int z, double &ex, double &ey, int &engineSector, int &sectorOffset)
{
	PlayerMove &pm = g_move.pm;
	sectorOffset = pm.Locate(W16(x), W16(y), W16(z), 0);
	if (sectorOffset == 0) return false;
	engineSector = pm.SectorIndex((uint16_t)sectorOffset);
	double dx = 0., dy = 0.;
	if (engineSector >= 0) SectorShift(engineSector, dx, dy);
	ex = x + dx + g_move.wrapX;
	ey = y + dy + g_move.wrapY;
	return true;
}

// THE DOORS' WORLD (roth_doors.h DoorWorld): the original's geometry image (0x90aa8) and vertex image (0x90aac) --
// this file's, the same bytes the collision reads, so the door code's writes to a sector's +0x16 are the
// collision's -- and the player as the original holds it (0x90a8e x, 0x90a96 y, 0x90a92 z, 0x90c12 sector).
bool PlayerMoveDoorWorld(uint8_t *&fs, size_t &fsSize, const uint8_t *&gs, size_t &gsSize,
	int16_t &x, int16_t &y, int16_t &z, uint16_t &sector)
{
	PlayerMove &pm = g_move.pm;
	if (pm.es.empty() || pm.gs.empty()) return false;
	fs = pm.es.data(); fsSize = pm.es.size();
	gs = pm.gs.data(); gsSize = pm.gs.size();
	x = (int16_t)(uint16_t)(pm.x >> 16); y = (int16_t)(uint16_t)(pm.y >> 16); z = (int16_t)(uint16_t)(pm.z >> 16);
	sector = pm.sector;
	return true;
}

// The original's map place in sector `engineSector` -> the engine's (ToOriginal's inverse).
bool PlayerMoveToEngine(int engineSector, double ox, double oy, double &ex, double &ey)
{
	double dx = 0., dy = 0.;
	if (engineSector >= 0) SectorShift(engineSector, dx, dy);
	ex = ox + dx + g_move.wrapX;
	ey = oy + dy + g_move.wrapY;
	return true;
}

// A sector's record offset in the geometry image and back; a face's (the face section starts at the image's word
// +6, 0xc bytes a face, in the file's order -- find_face_record, raw_commands.c).
uint16_t PlayerMoveSectorOffsetOf(int engineSector)
{
	const PlayerMove &pm = g_move.pm;
	return (engineSector >= 0 && engineSector < pm.SectorCount()) ? pm.SectorOffset(engineSector) : 0;
}
int PlayerMoveSectorIndexOf(uint16_t offset) { return g_move.pm.SectorIndex(offset); }
uint16_t PlayerMoveFaceOffset(int faceIndex)
{
	const std::vector<uint8_t> &es = g_move.pm.es;
	if (faceIndex < 0 || es.size() < 8) return 0;
	const uint32_t f0 = (uint32_t)(es[6] | (es[7] << 8));
	const uint32_t off = f0 + (uint32_t)faceIndex * 0xc;
	return off + 0xc <= es.size() ? (uint16_t)off : 0;
}

} // namespace roth
