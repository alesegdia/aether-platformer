#include "demux/ecs/systems/AttackTriggeringSystem.h"

namespace Demux {

void AttackTriggeringSystem::Process(double delta, const secs::Entity& /*e*/, AttackComponent& ac)
{
    const float dt = float(delta);
    ac.nextAttackAvailable -= dt;

    if (ac.attackedLastFrame)
    {
        // reset attack
        ac.isAttacking = true;
        ac.nextAttackAvailable = ac.attackCooldown;
        ac.attackedLastFrame = false;
        if (!ac.cooldownOverriden)
        {
            ac.attackTimer = ac.attackDuration;
        }
    }

    if (ac.isAttacking)
    {
        ac.attackTimer -= dt;
    }

    ac.isAttacking = ac.attackTimer >= 0.f;
    ac.canAttack = ac.nextAttackAvailable <= 0.f;
    ac.doAttack = ac.canAttack && ac.wantToAttack;
}

}
