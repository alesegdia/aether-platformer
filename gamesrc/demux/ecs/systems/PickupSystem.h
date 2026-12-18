#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

struct Notifications;

/// Port of PickupSystem: applies the pickups the player touched in the last movement step, marks
/// their slots collected (they do not come back), removes them and shows a notification.
///
///   HEAL           port's: restores health, up to the max (the original's did nothing and was
///                  never placed); not taken at full health, but as soon as health drops while
///                  the player still touches it
///   INC_STAMINA    stamina regeneration +4/s       INC_GAUGE   gauge regeneration +4/s
///   INC_SP         18 more ability points (spent in the menu)
///
/// The amounts are the defaults of tuning.ini [pickups].
///   ABILITY_DASH   dash (E/Q)                      ABILITY_SJUMP   superjump (jump while dashing)
///   BI_MOD         binary gun in slot 1 (key 1)    TRI_MOD     trivium gun in slot 2
///   SINE_MOD       wavegun in slot 3               DEMUX_MOD   only the flag (no gun)
///
/// Quirks kept: BI_MOD also sets the modifier of slot 2's stats to trivium (it shows when that
/// slot's gun is next rebuilt: a stat redistribution, or the tuning reload key); a new gun becomes the active one without changing the
/// selected slot (whose cost the shots keep paying).
class PickupSystem : public secs::TypedEntitySystem<PickupEffectComponent, GaugeComponent, UpgradesComponent>
{
public:
    SECS_SYSTEM(PickupSystem)

    explicit PickupSystem(Notifications& notifications);

    void Process(double delta, const secs::Entity& e, PickupEffectComponent& pec, GaugeComponent& gc, UpgradesComponent& uc) override;

private:
    // PickupSystem.updateWeapon: rebuilds a slot's gun with a modifier and makes it the active one.
    void UpdateWeapon(const secs::Entity& player, int slot, int modifier);

    Notifications& m_notifications;
};

}
