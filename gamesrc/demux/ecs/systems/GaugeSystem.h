#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of GaugeSystem: a shot costs gauge (the selected slot's cost); without enough gauge the
/// attack is cancelled. The gauge regenerates every frame.
class GaugeSystem : public secs::TypedEntitySystem<GaugeComponent, AttackComponent, WeaponComponent>
{
public:
    SECS_SYSTEM(GaugeSystem)

    void Process(double delta, const secs::Entity& e, GaugeComponent& gc, AttackComponent& ac, WeaponComponent& wc) override;
};

}
