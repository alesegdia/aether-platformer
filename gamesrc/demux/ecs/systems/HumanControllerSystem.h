#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

class DemuxAssets;

/// Port of HumanControllerSystem: input of the player (keys of the original, A/D walk, SPACE jump, E/Q dash,
/// superjump while dashing), stamina regeneration, the choice of animation, attack (C pressed or V
/// held) and gun slots (1-4). TAB (showMap) is not ported: aether has no Tab key code and the
/// original never read showMap. Gamepad bindings and the gamepad-only "next gun": core/InputBindings.h.
class HumanControllerSystem : public secs::TypedEntitySystem<PlayerComponent, PhysicsComponent, VelocityComponent,
    LinearVelocityComponent, AnimationComponent, GraphicsComponent, StaminaComponent, DashComponent, UpgradesComponent,
    AttackComponent, ShootComponent, WeaponComponent>
{
public:
    SECS_SYSTEM(HumanControllerSystem)

    explicit HumanControllerSystem(const DemuxAssets& assets);

    void Process(double delta, const secs::Entity& e, PlayerComponent& plc, PhysicsComponent& phc, VelocityComponent& vc,
        LinearVelocityComponent& lvc, AnimationComponent& ac, GraphicsComponent& gc, StaminaComponent& stc, DashComponent& dc,
        UpgradesComponent& uc, AttackComponent& atc, ShootComponent& sc, WeaponComponent& wep) override;

private:
    const DemuxAssets& m_assets;
};

}
