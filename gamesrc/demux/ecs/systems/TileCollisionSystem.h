#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

class RoomCollision;

/// The platformer plugin's TilemapCollisionSystem (moves the AABB of an entity to its transform
/// position through the room's tile solver, snaps the transform back on a hit and stores what the
/// move hit), with the walls chosen per entity: the player moves against Walls::Player, every other
/// solid entity against Walls::Enemy, as the original's MASK_PLAYERPHYSIC and MASK_ENEMYPHYSIC
/// chose what each body collided with. The plugin's system takes one solver for every entity.
///
/// Not run by secs::Engine::Step: DemuxEcs steps it.
class TileCollisionSystem : public secs::TypedEntitySystem<AABBComponent, TransformComponent, TilemapCollisionComponent>
{
public:
    SECS_SYSTEM(TileCollisionSystem)

    /// Walls of the current room; null: none (nothing is moved).
    void SetRoomCollision(const RoomCollision* collision);

    void Process(double delta, const secs::Entity& e, AABBComponent& ac, TransformComponent& tc,
        TilemapCollisionComponent& tcc) override;

private:
    const RoomCollision* m_collision = nullptr;
};

}
