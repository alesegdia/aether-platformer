#include "demux/ecs/systems/FlipSystem.h"

#include "demux/core/GameConfig.h"

namespace Demux {

void FlipSystem::Process(double /*delta*/, const secs::Entity& /*e*/, GraphicsComponent& gc, VelocityComponent& vc)
{
    // The original's threshold, in m/s.
    const float vx = config::ToMetersPerSecond(vc.velocity.GetX());
    if (vx > 0.0001f)
    {
        gc.flipX = true;
    }
    else if (vx < -0.0001f)
    {
        gc.flipX = false;
    }
}

}
