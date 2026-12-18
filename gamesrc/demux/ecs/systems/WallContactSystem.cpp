#include "demux/ecs/systems/WallContactSystem.h"

#include "demux/physics/RoomCollision.h"

namespace Demux {

WallContactSystem::WallContactSystem()
{
    SetStepConfiguration(false, false);
}

void WallContactSystem::SetRoomCollision(const RoomCollision* collision)
{
    m_collision = collision;
}

void WallContactSystem::Process(double /*delta*/, const secs::Entity& e, PhysicsComponent& pc, VelocityComponent& vc,
    AABBComponent& ac, TilemapCollisionComponent& tcc)
{
    const auto& collisionInfo = tcc.lastCollisionInfo;

    if (collisionInfo.yCollision)
    {
        vc.velocity.SetY(0.f);
    }

    const float vx = vc.velocity.GetX();
    if (m_collision != nullptr && vx != 0.f)
    {
        const rzml::Recti& rect = ac.aabb;
        const rzml::Recti ahead(rect.GetX() + (vx > 0.f ? 1 : -1), rect.GetY(), rect.GetW(), rect.GetH());
        const Walls walls = HasComponent<PlayerComponent>(e) ? Walls::Player : Walls::Enemy;
        if (m_collision->OverlapsWalls(ahead, walls))
        {
            vc.velocity.SetX(0.f);
        }
    }

    // The ground callbacks of the original only handled the player.
    if (!HasComponent<PlayerComponent>(e))
    {
        return;
    }

    const bool onGround = collisionInfo.yCollision && collisionInfo.yCollisionNormal == 1;
    if (onGround == pc.grounded)
    {
        return;
    }

    PlayerComponent& plc = GetComponent<PlayerComponent>(e);
    if (onGround)
    {
        // startCollision(player, map) with normal.y close to -1.
        plc.jumping = false;
        pc.grounded = true;
        plc.superJump = false;
    }
    else
    {
        // endCollision(player, map) with map == plc.platform.
        pc.grounded = false;
        plc.jumping = true;
    }
}

}
