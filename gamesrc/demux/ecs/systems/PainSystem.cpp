#include "demux/ecs/systems/PainSystem.h"

#include "demux/core/Rumble.h"

#include <algorithm>

namespace Demux {

void PainSystem::Process(double delta, const secs::Entity& e, PainComponent& pc, HealthComponent& hc)
{
    const float dt = float(delta);
    pc.invulnerableTimer = std::max(0.f, pc.invulnerableTimer - dt);
    pc.blinkTimer = std::max(0.f, pc.blinkTimer - dt);

    if (pc.lastFrameDamage > 0.f && pc.invulnerableTimer <= 0.f)
    {
        hc.currentHP -= pc.lastFrameDamage;
        pc.invulnerableTimer = pc.invulnerabilityTime;
        pc.blinkTimer = pc.blinkTime;

        const bool dead = hc.currentHP <= 0.f;
        if (HasComponent<PlayerComponent>(e))
        {
            rumble::Play(dead ? rumble::Effect::PlayerDeath : rumble::Effect::PlayerHurt);
        }
        else
        {
            rumble::Play(dead ? rumble::Effect::EnemyKilled : rumble::Effect::EnemyHit);
        }
    }
    pc.lastFrameDamage = 0.f;

    if (hc.currentHP <= 0.f && !HasComponent<PlayerComponent>(e))
    {
        DestroyEntity(e);
    }
}

}
