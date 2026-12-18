#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of SineMovementSystem: wavegun bullets are placed on a sine around the height they were
/// fired at, 1 m (16 px) up and down, 40 rad/s (body.setTransform, before the movement step).
/// Like setTransform with the drawn (pixel-rounded) x, it snaps x to whole pixels and resets the
/// bullet's angle.
class SineMovementSystem : public secs::TypedEntitySystem<SineMovementComponent, TransformComponent, GraphicsComponent>
{
public:
    SECS_SYSTEM(SineMovementSystem)

    void Process(double delta, const secs::Entity& e, SineMovementComponent& smc, TransformComponent& tc, GraphicsComponent& gc) override;
};

}
