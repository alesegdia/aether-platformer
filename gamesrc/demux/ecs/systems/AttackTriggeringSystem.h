#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of AttackTriggeringSystem: the attack cooldown. An attack happens (doAttack) when the
/// entity wants to attack and the cooldown since its last attack is over.
class AttackTriggeringSystem : public secs::TypedEntitySystem<AttackComponent>
{
public:
    SECS_SYSTEM(AttackTriggeringSystem)

    void Process(double delta, const secs::Entity& e, AttackComponent& ac) override;
};

}
