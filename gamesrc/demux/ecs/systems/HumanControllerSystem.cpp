#include "demux/ecs/systems/HumanControllerSystem.h"

#include "demux/assets/DemuxAssets.h"
#include "demux/core/GameConfig.h"
#include "demux/core/InputBindings.h"
#include "demux/core/Rumble.h"
#include "demux/core/Tuning.h"

#include <aether/aether.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace Demux {

HumanControllerSystem::HumanControllerSystem(const DemuxAssets& assets)
    : m_assets(assets)
{
}

void HumanControllerSystem::Process(double delta, const secs::Entity& /*e*/, PlayerComponent& plc, PhysicsComponent& phc,
    VelocityComponent& vc, LinearVelocityComponent& lvc, AnimationComponent& ac, GraphicsComponent& gc, StaminaComponent& stc,
    DashComponent& dc, UpgradesComponent& uc, AttackComponent& atc, ShootComponent& sc, WeaponComponent& wep)
{
    using input::Action;
    using input::IsDown;
    using input::IsJustPressed;

    const float dt = float(delta);
    // DASH_COST, SUPERJUMP_COST and the other numbers of HumanControllerSystem.process.
    const PlayerTuning& player = Tuning::Get().player;
    const DashTuning& dash = Tuning::Get().dash;

    int dx = 0;
    // body.getLinearVelocity().y, in the original's m/s.
    float prevYlinear = config::ToMetersPerSecond(vc.velocity.GetY());

    if (IsDown(Action::MoveLeft))
    {
        dx = -1;
    }
    else if (IsDown(Action::MoveRight))
    {
        dx = 1;
    }

    bool dashed = false;
    if (IsJustPressed(Action::DashRight) && stc.current - dash.staminaCost >= 0.f && uc.hasDash)
    {
        dc.dashTimer = dash.time;
        dc.dashIntensity = dash.speed;
        stc.current -= dash.staminaCost;
        dashed = true;
    }

    if (IsJustPressed(Action::DashLeft) && stc.current - dash.staminaCost >= 0.f && uc.hasDash)
    {
        dc.dashTimer = dash.time;
        dc.dashIntensity = -dash.speed;
        stc.current -= dash.staminaCost;
        dashed = true;
    }

    if (!phc.grounded)
    {
        dc.dashTimer = 0.f;
    }
    else if (dashed)
    {
        rumble::Play(rumble::Effect::Dash);
    }

    if (IsJustPressed(Action::Jump))
    {
        if (phc.grounded)
        {
            plc.jumping = true;
            lvc.doCap[1] = false;
            if (dc.dashTimer > 0.f && stc.current - dash.superJumpStaminaCost >= 0.f && uc.hasSJump)
            {
                prevYlinear = dash.superJumpSpeed;
                plc.superJump = true;
                stc.current -= dash.superJumpStaminaCost;
                rumble::Play(rumble::Effect::SuperJump);
            }
            else
            {
                prevYlinear = player.jumpSpeed;
            }
        }
    }

    // The original added the regeneration twice per frame (the second time capped); fixed: once.
    stc.current = std::min(stc.max, stc.current + stc.regenRate * dt);

    if (plc.jumping)
    {
        lvc.doCap[1] = false;
    }

    // "float vx = 5" times lvc.speed.x (0.5) in the original: the walk speed.
    lvc.linearVelocity.x = float(dx) * player.walkSpeed;
    lvc.linearVelocity.y = prevYlinear;
    // body.setGravityScale(1): the player always falls (GravityComponent).

    plc.isPressingDown = IsDown(Action::Down);

    // The body velocity here is the one left by the last movement step (walls zero it).
    if (phc.grounded)
    {
        ac.currentAnim = std::abs(vc.velocity.GetX()) > 0.f ? &m_assets.playerWalk : &m_assets.playerStand;
    }
    else if (plc.jumping)
    {
        ac.currentAnim = config::ToMetersPerSecond(vc.velocity.GetY()) > 0.01f ? &m_assets.playerJumpUp : &m_assets.playerJumpDown;
    }

    if (dc.dashTimer > 0.f)
    {
        ac.currentAnim = &m_assets.playerDash;
        gc.shadowEffectEnabled = true;
    }
    else
    {
        gc.shadowEffectEnabled = false;
    }

    if (plc.superJump)
    {
        gc.shadowEffectEnabled = true;
    }

    atc.wantToAttack = IsJustPressed(Action::ShootPress) || IsDown(Action::ShootHold);

    // change weapon
    const auto selectWeapon = [&atc, &sc, &wep](std::size_t slot) {
        const WeaponModel& model = wep.weaponModel[slot];
        atc.attackCooldown = model.rate;
        sc.bulletConfigs = model.bulletEntries;
        wep.selectedWeapon = int(slot);
    };

    for (std::size_t i = 0; i < input::kWeaponSlots.size(); ++i)
    {
        if (IsJustPressed(input::kWeaponSlots[i]))
        {
            selectWeapon(i);
        }
    }

    // Gamepad: cycle through the four slots.
    if (IsJustPressed(Action::NextWeapon))
    {
        selectWeapon((std::size_t(wep.selectedWeapon) + 1) % input::kWeaponSlots.size());
    }
}

}
