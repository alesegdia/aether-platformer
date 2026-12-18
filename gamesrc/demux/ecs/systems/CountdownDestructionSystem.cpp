#include "demux/ecs/systems/CountdownDestructionSystem.h"

namespace Demux {

void CountdownDestructionSystem::Process(double delta, const secs::Entity& e, CountdownDestructionComponent& cdc)
{
    if (cdc.timeToLive <= 0.f)
    {
        // e.isDead: removed after the logic systems, before the movement step.
        DestroyEntity(e);
    }
    else
    {
        cdc.timeToLive -= float(delta);
    }
}

}
