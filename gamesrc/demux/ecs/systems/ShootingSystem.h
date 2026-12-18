#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

class DemuxFactory;

/// Port of ShootingSystem: when the attack goes off (doAttack, already paid with gauge), fires
/// every bullet of the active gun from the shooter's center, towards where its sprite faces.
/// Horizontal bullets fly straight; the others (trivium) along their direction, mirrored when
/// facing left. Wavegun bullets get a SineMovementComponent.
///
/// Bullets are added to the ECS at the end of the logic systems: they move and show in this
/// update, but the systems after this one (countdown, sine movement) only see them from the next
/// one, where the original ran them in the same frame. Only the player shoots: the original's
/// branch for enemy bullets (aimed at the player) had no user and is not ported.
class ShootingSystem : public secs::TypedEntitySystem<ShootComponent, TransformComponent, GraphicsComponent, AttackComponent, ActiveComponent>
{
public:
    SECS_SYSTEM(ShootingSystem)

    explicit ShootingSystem(DemuxFactory& factory);

    void Process(double delta, const secs::Entity& e, ShootComponent& sc, TransformComponent& tc, GraphicsComponent& gc,
        AttackComponent& ac, ActiveComponent& actc) override;

private:
    DemuxFactory& m_factory;
};

}
