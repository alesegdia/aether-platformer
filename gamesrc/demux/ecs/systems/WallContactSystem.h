#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

class RoomCollision;

/// Wall contacts after the move of an update, on top of TileCollisionSystem (which moves the AABB
/// and stores what it hit):
///
/// - Velocity into a wall is zeroed. Box2D's contact solver stopped bodies against what they hit;
///   the platformer systems keep the velocity. A floor or ceiling hit is in the last collision
///   info (gravity moves every body every update, so it is always fresh). A side wall is probed
///   one pixel ahead instead: the solver only moves, and reports hits, on updates that change the
///   pixel column, so pushing a wall at walking speed would hit it every other update. The probe
///   uses the walls the entity moves against (player or enemy walls).
/// - Ground contacts of the player become its grounded / jumping flags, as the PLAYERPHYSIC x MAP
///   callbacks of the original's PhysicsSystem set them. On the ground means the last move landed
///   on a floor (yCollisionNormal 1), the grounded test of the platformer games.
///
/// Not run by secs::Engine::Step: DemuxEcs steps it right after the tile collision step.
class WallContactSystem : public secs::TypedEntitySystem<PhysicsComponent, VelocityComponent, AABBComponent, TilemapCollisionComponent>
{
public:
    SECS_SYSTEM(WallContactSystem)

    WallContactSystem();

    /// Walls of the current room, for the side probes; null: none.
    void SetRoomCollision(const RoomCollision* collision);

    void Process(double delta, const secs::Entity& e, PhysicsComponent& pc, VelocityComponent& vc, AABBComponent& ac,
        TilemapCollisionComponent& tcc) override;

private:
    const RoomCollision* m_collision = nullptr;
};

}
