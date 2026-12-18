#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of PainSystem: the damage taken since the last frame comes off the health; an entity left
/// without health is removed.
///
/// Port's combat on top: a hit starts the entity's blink (SpriteSyncSystem shows it) and its
/// invulnerability, during which further damage is dropped. The player is never removed: at 0 HP
/// DemuxWorld ends the run (the original removed it, and the game froze).
class PainSystem : public secs::TypedEntitySystem<PainComponent, HealthComponent>
{
public:
    SECS_SYSTEM(PainSystem)

    void Process(double delta, const secs::Entity& e, PainComponent& pc, HealthComponent& hc) override;
};

}
