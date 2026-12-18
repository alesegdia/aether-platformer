#pragma once

#include <troidgen/Room.h>

#include <glm/glm.hpp>

#include <array>

// Where the doors of a room are: com.alesegdia.demux.DirectionUtils plus the door math of
// GameWorld.makeEntrance and MapGameplayScreen's room transition.
//
// A link (troidgen::Link) is a door on one side of one block of its room. Each block is 12 x 10
// tiles of 8 px; the door slot is two tiles wide, in the middle of the top and bottom rows, or two
// tiles tall, just above the floor row of the left and right columns.

namespace Demux {

/// DirectionUtils.GetOffsetForDirection: center of the door slot from the bottom-left corner of
/// its block, in tiles. Top (6, 9.5), down (6, 0.5), left (0.5, 2), right (11.5, 2).
glm::fvec2 GetLinkOffsetTiles(troidgen::Direction direction);

/// DirectionUtils.GetIndexForDirection: frame of the door art. Right 0, left 1, top 2, down 3;
/// -1 for NoDir.
int GetLinkAnimIndex(troidgen::Direction direction);

/// Center of the door of a link of the current room, room pixels (the LINK sensor position of
/// makeEntrance).
glm::fvec2 GetLinkCenterPx(const troidgen::Link& link);

/// Size of the LINK sensor (Physics.createLinkBody), room pixels: 0.6 x 0.2 m for top and down
/// doors, 0.2 x 0.6 m for left and right ones.
glm::fvec2 GetLinkSensorSizePx(troidgen::Direction direction);

/// Offset of the door sprite from the door center (makeEntrance gc.offset), meters: a quarter
/// meter towards the inside of the room.
glm::fvec2 GetLinkSpriteOffset(troidgen::Direction direction);

/// The two cells of a door slot, tile coordinates of the room, y-up.
std::array<glm::ivec2, 2> GetLinkSlotCells(const troidgen::Link& link);

/// Where the player appears when it comes in through arrivalLink (a link of the room it enters),
/// room pixels, as MapGameplayScreen computed it: just inside the door, nudged one tile down from a
/// top door, one up from a bottom door, and 0.8 tiles in and 0.2 down from a side door. The
/// original truncated the result to whole pixels when it made the player; so does this.
glm::ivec2 GetArrivalSpawnPx(const troidgen::Link& arrivalLink);

/// Whether the link's door is locked: the room behind it is in the "1000" zone and the player has
/// not got both dash and superjump (GameWorld.lvl1Opened). Locked doors show closed and stay solid.
bool IsLinkLocked(const troidgen::Link& link, bool hasDash, bool hasSJump);

}
