#include "demux/ecs/systems/ShootingSystem.h"

#include "demux/DemuxFactory.h"
#include "demux/core/GameConfig.h"
#include "demux/core/Rumble.h"

#include <cmath>
#include <optional>
#include <vector>

namespace Demux {

namespace {

// Vector2.nor().scl(speed), in float as LibGDX did it (len computed in double, then truncated).
glm::fvec2 NormalizedTimes(glm::fvec2 v, float speed)
{
    const float len = float(std::sqrt(double(v.x * v.x + v.y * v.y)));
    if (len != 0.f)
    {
        v.x /= len;
        v.y /= len;
    }
    return { v.x * speed, v.y * speed };
}

}

ShootingSystem::ShootingSystem(DemuxFactory& factory)
    : m_factory(factory)
{
}

void ShootingSystem::Process(double /*delta*/, const secs::Entity& e, ShootComponent& sc, TransformComponent& tc, GraphicsComponent& gc,
    AttackComponent& ac, ActiveComponent& actc)
{
    if (!ac.doAttack || !actc.isActive)
    {
        return;
    }

    ac.attackedLastFrame = true;
    if (HasComponent<PlayerComponent>(e))
    {
        rumble::Play(rumble::Effect::Shot);
    }

    bool flip = false;
    if (ac.forceFace != 0)
    {
        flip = ac.forceFace == 1;
    }
    else
    {
        flip = !gc.flipX;
    }

    // The shooter's position (TransformComponent.position of the original: the body center, in
    // meters). Read before any bullet is made: making entities can move the components of this
    // one in memory (tc, gc), so neither is used after.
    glm::fvec2 position{ tc.position.GetX(), tc.position.GetY() };
    if (HasComponent<AABBComponent>(e))
    {
        const rzml::Recti& aabb = GetComponent<AABBComponent>(e).aabb;
        position = { float(aabb.GetX() + aabb.GetW() / 2), float(aabb.GetY() + aabb.GetH() / 2) };
    }
    position *= config::kPixelsToMeters;

    // Copied for the same reason (no bullet has a ShootComponent, but this keeps it obvious).
    const std::vector<BulletEntry> bulletConfigs = sc.bulletConfigs;
    for (const BulletEntry& be : bulletConfigs)
    {
        const BulletModel& bm = be.bm;
        const glm::fvec2 origin{ position.x + be.origin.x * (flip ? 1.f : -1.f), position.y + be.origin.y };

        glm::fvec2 dir;
        if (bm.horizontal)
        {
            // makeHorizontalBullet(..., flipX = flip): speed * (flipX ? -1 : 1).
            dir = { bm.speed * (flip ? -1.f : 1.f), 0.f };
        }
        else
        {
            dir = NormalizedTimes(bm.dir, bm.speed);
            if (flip)
            {
                dir.x *= -1.f;
            }
        }

        // smc.baseY = pc.position.y + be.origin.y
        const std::optional<float> sineBaseY = bm.sinegun ? std::optional<float>(origin.y) : std::nullopt;
        m_factory.MakeBullet(origin, dir, bm.isPlayer, bm.destructionTime, bm.power, bm.trespassingEnabled, sineBaseY);
    }
}

}
