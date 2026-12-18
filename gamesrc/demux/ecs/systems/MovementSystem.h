#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of MovementSystem: caps the vertical velocity when asked to and overwrites the body
/// velocity with it (body.setLinearVelocity), every frame. The body velocity is the platformer
/// VelocityComponent, in pixels per update; LinearVelocityComponent keeps the original's m/s.
///
/// Not the platformer plugin's MovementSystem (::MovementSystem), which then moves the entity by
/// that velocity.
class MovementSystem : public secs::TypedEntitySystem<LinearVelocityComponent, VelocityComponent>
{
public:
    SECS_SYSTEM(MovementSystem)

    void Process(double delta, const secs::Entity& e, LinearVelocityComponent& lvc, VelocityComponent& vc) override;
};

}
