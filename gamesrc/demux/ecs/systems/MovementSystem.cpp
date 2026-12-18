#include "demux/ecs/systems/MovementSystem.h"

#include "demux/core/GameConfig.h"

#include <algorithm>

namespace Demux {

void MovementSystem::Process(double /*delta*/, const secs::Entity& /*e*/, LinearVelocityComponent& lvc, VelocityComponent& vc)
{
    const float prevLinearY = lvc.linearVelocity.y;

    // top
    if (prevLinearY > 0.f && lvc.doCap[0])
    {
        lvc.linearVelocity.y = std::min(lvc.cap.y, prevLinearY);
    }

    // bot
    if (prevLinearY < 0.f && lvc.doCap[1])
    {
        lvc.linearVelocity.y = std::max(-lvc.cap.y, prevLinearY);
    }

    // left / right caps were empty in the original.

    vc.velocity.Set(config::ToPixelsPerTick(lvc.linearVelocity.x), config::ToPixelsPerTick(lvc.linearVelocity.y));
}

}
