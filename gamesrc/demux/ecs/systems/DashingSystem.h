#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of DashingSystem: while dashing, the horizontal velocity is the dash intensity.
class DashingSystem : public secs::TypedEntitySystem<LinearVelocityComponent, DashComponent>
{
public:
    SECS_SYSTEM(DashingSystem)

    void Process(double delta, const secs::Entity& e, LinearVelocityComponent& lvc, DashComponent& dc) override;
};

}
