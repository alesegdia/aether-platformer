#include "demux/ecs/systems/AIWalkingSystem.h"

#include "demux/core/GameConfig.h"

namespace Demux {

void AIWalkingSystem::Process(double /*delta*/, const secs::Entity& /*e*/, AIWalkComponent& aiwc, VelocityComponent& vc)
{
    // body.setLinearVelocity(walkingSpeed * (walkingLeft ? -1 : 1), 0)
    vc.velocity.Set(config::ToPixelsPerTick(aiwc.walkingSpeed * (aiwc.walkingLeft ? -1.f : 1.f)), 0.f);
}

}
