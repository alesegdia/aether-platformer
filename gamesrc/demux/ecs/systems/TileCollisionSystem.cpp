#include "demux/ecs/systems/TileCollisionSystem.h"

#include "demux/physics/RoomCollision.h"

#include "aether/map/TilemapMovementSolver.h"

namespace Demux {

void TileCollisionSystem::SetRoomCollision(const RoomCollision* collision)
{
    m_collision = collision;
}

void TileCollisionSystem::Process(double /*delta*/, const secs::Entity& e, AABBComponent& ac, TransformComponent& tc,
    TilemapCollisionComponent& tcc)
{
    auto& position = tc.position;
    // As the plugin's system: the solver only runs when the pixel position changes.
    if (m_collision == nullptr || position.Cast<int>() == ac.aabb.GetPosition())
    {
        return;
    }

    const Walls walls = HasComponent<PlayerComponent>(e) ? Walls::Player : Walls::Enemy;
    const auto collisionInfo = m_collision->GetSolver(walls)->Move(ac.aabb, int(position.GetX()), int(position.GetY()));
    if (collisionInfo.yCollision)
    {
        position.SetY(float(ac.aabb.GetY()));
    }
    if (collisionInfo.xCollision)
    {
        position.SetX(float(ac.aabb.GetX()));
    }
    ac.aabb.SetPosition(rzml::Vec2i(int(position.GetX()), int(position.GetY())));
    tcc.lastCollisionInfo = collisionInfo;
}

}
