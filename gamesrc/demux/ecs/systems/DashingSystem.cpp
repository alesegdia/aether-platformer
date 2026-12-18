#include "demux/ecs/systems/DashingSystem.h"

namespace Demux {

void DashingSystem::Process(double delta, const secs::Entity& /*e*/, LinearVelocityComponent& lvc, DashComponent& dc)
{
    if (dc.dashTimer > 0.f)
    {
        lvc.linearVelocity.x = dc.dashIntensity;
        dc.dashTimer -= float(delta);
    }
}

}
