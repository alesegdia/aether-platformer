#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of FlipSystem: flipX follows the sign of the body velocity, which MovementSystem has just
/// set from the input, so it changes even while pushing against a wall.
class FlipSystem : public secs::TypedEntitySystem<GraphicsComponent, VelocityComponent>
{
public:
    SECS_SYSTEM(FlipSystem)

    void Process(double delta, const secs::Entity& e, GraphicsComponent& gc, VelocityComponent& vc) override;
};

}
