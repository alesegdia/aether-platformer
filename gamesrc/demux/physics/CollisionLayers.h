#pragma once

#include <cstdint>

// Collision filter bits of the original (com.alesegdia.demux.physics.CollisionLayers), the Box2D
// category / mask pairs of every fixture. Two fixtures met when each one's category was in the
// other's mask; the port uses the same rule for its triggers (hadron::Body::SetFilter).
//
// Walls are not fixtures any more (MAP, 1WAYPLATS: the room's collision tile layer, see
// RoomCollision), and neither are the PHYSIC fixtures (the AABBComponent the tile solver moves). The bits
// are all kept so the masks read as in the original. The Box2D group indices are not: every
// category had its own negative group, which only stopped fixtures of one category from meeting
// each other, and no mask lets that happen anyway.

namespace Demux::collision_layers {

inline constexpr uint32_t kCategoryMap = 0x0001;
inline constexpr uint32_t kCategoryPlayerPhysic = 0x0002;
inline constexpr uint32_t kCategoryPlayerLogic = 0x0004;
inline constexpr uint32_t kCategoryPlayerBullets = 0x0008;
inline constexpr uint32_t kCategoryEnemyPhysic = 0x0010;
inline constexpr uint32_t kCategoryEnemyLogic = 0x0020;
inline constexpr uint32_t kCategoryEnemyBullets = 0x0040;
inline constexpr uint32_t kCategoryOneWayPlatforms = 0x0080;
inline constexpr uint32_t kCategoryEnemyLimit = 0x0100;
inline constexpr uint32_t kCategoryPickup = 0x0200;
inline constexpr uint32_t kCategoryLink = 0x0400;
inline constexpr uint32_t kCategoryPortal = 0x0800;

// Map physics.
inline constexpr uint32_t kMaskMap = kCategoryPlayerPhysic | kCategoryPlayerBullets | kCategoryEnemyBullets | kCategoryEnemyPhysic;
inline constexpr uint32_t kMaskOneWayPlatforms = kCategoryPlayerPhysic;
inline constexpr uint32_t kMaskEnemyLimit = kCategoryEnemyPhysic | kCategoryEnemyLogic;

// Player physics.
inline constexpr uint32_t kMaskPlayerPhysic = kCategoryEnemyBullets | kCategoryOneWayPlatforms | kCategoryMap;
inline constexpr uint32_t kMaskPlayerLogic = kCategoryEnemyLogic | kCategoryEnemyBullets | kCategoryPickup | kCategoryLink | kCategoryPortal;
inline constexpr uint32_t kMaskPlayerBullets = kCategoryEnemyLogic | kCategoryMap | kCategoryLink;

// Enemy physics.
inline constexpr uint32_t kMaskEnemyPhysic = kCategoryMap;
inline constexpr uint32_t kMaskEnemyLogic = kCategoryPlayerLogic | kCategoryPlayerBullets | kCategoryEnemyLimit;
inline constexpr uint32_t kMaskEnemyBullets = kCategoryPlayerLogic | kCategoryMap;

// Pickups.
inline constexpr uint32_t kMaskPickup = kCategoryPlayerLogic;

// Room links (doors).
inline constexpr uint32_t kMaskLink = kCategoryPlayerLogic;

}
