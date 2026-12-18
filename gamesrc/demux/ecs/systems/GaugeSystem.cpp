#include "demux/ecs/systems/GaugeSystem.h"

#include <algorithm>

namespace Demux {

void GaugeSystem::Process(double delta, const secs::Entity& /*e*/, GaugeComponent& gc, AttackComponent& ac, WeaponComponent& wc)
{
    if (ac.doAttack)
    {
        // Strictly more than the cost: a shot never empties the gauge.
        if (gc.currentGauge > wc.ComputeShootCost())
        {
            gc.currentGauge = std::max(0.f, gc.currentGauge - wc.ComputeShootCost());
        }
        else
        {
            ac.doAttack = false;
        }
    }

    gc.currentGauge = std::min(gc.currentGauge + float(delta) * gc.regenRate, gc.maxGauge);
}

}
