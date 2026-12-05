#pragma once
//
// The original's player movement (roth_playermove.h) driving the engine's Realms player.
// Called from roth_runtime.cpp (the level, the tic), p_user.cpp (the command), g_game.cpp
// (keyboard turning) and p_vrdemo.cpp (the headset's roomscale steps and teleports).
//
// What it replaces: for the Realms player the engine's own thrust, friction, gravity, step-up,
// jump, crouch and line collision do nothing (the command's moves are taken off it before the
// pawn thinks); the position, angle, eye height and sector come from the port every tic.
//
//---------------------------------------------------------------------------
// SPDX-License-Identifier: GPL-3.0-or-later
//---------------------------------------------------------------------------
//

#include <stdint.h>
#include <vector>
#include "vectors.h"   // DVector3, DAngle (PlayerMoveOriginalPose)

struct FLevelLocals;
class player_t;

namespace roth
{

struct Map;
class Log;

// The RAW file's bytes, kept by the loader before it parses them.
void PlayerMoveSetRaw(const std::vector<uint8_t> &bytes);
// After the actors (their tables give the collision dimensions). `map` is the live map.
void PlayerMoveBeginLevel(const Map &map, FLevelLocals *level, Log *log);
void PlayerMoveEndLevel();
// A command changed face `faceIndex`'s flags (+0x0a) or the mapping record it points at (0x0c, 0x34): the
// collision's image of the geometry takes the live values (the original has one memory; this port has two).
void PlayerMoveFaceChanged(int faceIndex);
// Does the port move this player? (a Realms level is up and this is its player)
bool PlayerMoveOwns(const player_t *player);
// Flat keyboard turning is the original's turn ramp, so the engine must not turn as well.
bool PlayerMoveOwnsTurnKeys();
// P_PlayerThink, before the pawn thinks: read the held keys, the sticks, jump and crouch from the
// command, then take the moves off it so the engine does not move the pawn too.
void PlayerMoveTakeCmd(player_t *player);
// Once a tic (TickLevelLogic): two 70 Hz ticks, one frame of the original, the pawn written.
void PlayerMoveTick(FLevelLocals *level);

// Where the original would hold a pawn put at `pos` facing `yaw`: its x, y, z, 512-step angle and the
// sector record's offset its own search finds (0: none). Read only; for test poses the oracle must
// copy (roth_aim, tools/clickproof).
bool PlayerMoveOriginalPose(int engineSector, const DVector3 &pos, DAngle yaw, int &x, int &y, int &z, int &angle, int &sectorOffset);
void PlayerMoveToOriginal(int engineSector, double ex, double ey, double &ox, double &oy);
bool PlayerMoveOriginalNow(int &x, int &y, int &z, int &angle, int &sectorOffset);
bool PlayerMoveFromOriginal(int x, int y, int z, double &ex, double &ey, int &engineSector, int &sectorOffset);
bool PlayerMoveDoorWorld(uint8_t *&fs, size_t &fsSize, const uint8_t *&gs, size_t &gsSize,
	int16_t &x, int16_t &y, int16_t &z, uint16_t &sector);
bool PlayerMoveToEngine(int engineSector, double ox, double oy, double &ex, double &ey);
uint16_t PlayerMoveSectorOffsetOf(int engineSector);
int PlayerMoveSectorIndexOf(uint16_t offset);
uint16_t PlayerMoveFaceOffset(int faceIndex);
// VR_ApplyRenderMove: a roomscale step (through the original's collision) or a teleport.
// Returns false when the port does not own the player (the engine's own path runs).
bool PlayerMoveRenderMove(player_t *player, bool teleport, double dx, double dy);

} // namespace roth
