#include "demux/ecs/systems/PickupSystem.h"

#include "demux/core/Notifications.h"
#include "demux/core/Rumble.h"
#include "demux/core/Tuning.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

namespace Demux {

PickupSystem::PickupSystem(Notifications& notifications)
    : m_notifications(notifications)
{
}

void PickupSystem::Process(double /*delta*/, const secs::Entity& e, PickupEffectComponent& pec, GaugeComponent& gc, UpgradesComponent& uc)
{
    const PickupTuning& tuning = Tuning::Get().pickups;
    for (const secs::Entity& pt : pec.pickupsCollectedLastFrame)
    {
        if (!HasComponent<PickupItemComponent>(pt))
        {
            continue;
        }

        PickupItemComponent& pic = GetComponent<PickupItemComponent>(pt);
        bool wasPicked = false;

        switch (pic.pickupType)
        {
        case PickupType::Heal:
        {
            // Port's: the original's heal did nothing (and was never placed). At full health the
            // player leaves it where it is, for later.
            HealthComponent& hc = GetComponent<HealthComponent>(e);
            if (hc.currentHP >= hc.maxHP)
            {
                break;
            }
            wasPicked = true;
            const float before = hc.currentHP;
            hc.currentHP = std::min(hc.maxHP, hc.currentHP + tuning.healAmount);
            m_notifications.Notify("heal +" + std::to_string(std::lround(hc.currentHP - before)));
            pic.pickupEntry->collected = true;
            break;
        }
        case PickupType::IncStamina:
        {
            wasPicked = true;
            StaminaComponent& sc = GetComponent<StaminaComponent>(e);
            sc.regenRate += tuning.staminaRegenBonus;
            pic.pickupEntry->collected = true;
            m_notifications.Notify("stamina regen " + std::to_string(int(sc.regenRate)));
            break;
        }
        case PickupType::TriMod:
            wasPicked = true;
            m_notifications.Notify("trivium");
            pic.pickupEntry->collected = true;
            uc.hasTrivium = true;
            GetComponent<WeaponComponent>(e).weaponModel[1].ws.modifier = 2;
            UpdateWeapon(e, 1, 2);
            break;
        case PickupType::IncSp:
        {
            wasPicked = true;
            pic.pickupEntry->collected = true;
            PlayerComponent& plc = GetComponent<PlayerComponent>(e);
            plc.accumulatedAbilityPoints += tuning.abilityPointsBonus;
            m_notifications.Notify("sp " + std::to_string(plc.accumulatedAbilityPoints));
            break;
        }
        case PickupType::AbilityDash:
            wasPicked = true;
            m_notifications.Notify("dash (press e/q for dashing)");
            pic.pickupEntry->collected = true;
            uc.hasDash = true;
            break;
        case PickupType::AbilitySJump:
            wasPicked = true;
            m_notifications.Notify("dash jump");
            pic.pickupEntry->collected = true;
            uc.hasSJump = true;
            break;
        case PickupType::BiMod:
            wasPicked = true;
            m_notifications.Notify("binary");
            pic.pickupEntry->collected = true;
            uc.hasBinary = true;
            // Slot 1 (index 1), not 0: the original's bug, kept.
            GetComponent<WeaponComponent>(e).weaponModel[1].ws.modifier = 2;
            UpdateWeapon(e, 0, 1);
            break;
        case PickupType::DemuxMod:
            wasPicked = true;
            m_notifications.Notify("demux");
            pic.pickupEntry->collected = true;
            uc.hasDemux = true;
            break;
        case PickupType::IncGauge:
            wasPicked = true;
            pic.pickupEntry->collected = true;
            gc.regenRate += tuning.gaugeRegenBonus;
            m_notifications.Notify("gauge regen " + std::to_string(int(gc.regenRate)));
            break;
        case PickupType::SineMod:
            wasPicked = true;
            m_notifications.Notify("wavegun");
            pic.pickupEntry->collected = true;
            uc.hasWavegun = true;
            UpdateWeapon(e, 2, 3);
            break;
        }

        if (wasPicked)
        {
            // pt.isDead
            DestroyEntity(pt);
            rumble::Play(rumble::Effect::Pickup);
        }
    }
    pec.pickupsCollectedLastFrame.clear();
}

void PickupSystem::UpdateWeapon(const secs::Entity& player, int slot, int modifier)
{
    WeaponComponent& wc = GetComponent<WeaponComponent>(player);
    AttackComponent& atc = GetComponent<AttackComponent>(player);
    ShootComponent& sc = GetComponent<ShootComponent>(player);

    // change weapon
    WeaponModel& model = wc.weaponModel[std::size_t(slot)];
    model.ws.modifier = modifier;
    model = model.ws.MakeModel();

    atc.attackCooldown = model.rate;
    sc.bulletConfigs = model.bulletEntries;
}

}
