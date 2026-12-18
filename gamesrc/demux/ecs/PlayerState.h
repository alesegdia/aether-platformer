#pragma once

#include "demux/ecs/Components.h"

#include <glm/glm.hpp>

#include <optional>

namespace Demux {

/// The player's state for the whole run. The original's PlayerRespawnData only carried part of it
/// from one room to the next (health was reset to 100 in every room); the port keeps one for the
/// run in DemuxWorld: each room's player entity is made from it (DemuxFactory::MakePlayer) and it
/// is updated from the entity when the player leaves the room. A new run (new GameplayScreen)
/// starts from an empty one.
///
/// Missing parts are made fresh, as for the first room. Dash, the graphics, the pain timers and
/// the pickups touched in the last frame are always fresh.
struct PlayerState
{
    /// Copied with gotoRoom cleared.
    std::optional<PlayerComponent> plc;
    /// LinearVelocityComponent.linearVelocity of the previous room: both the body and the
    /// component start with it.
    std::optional<glm::fvec2> prevlvc;
    /// The guns: taken only when all three are given.
    std::optional<AttackComponent> ac;
    std::optional<ShootComponent> sc;
    std::optional<WeaponComponent> wc;
    std::optional<GaugeComponent> gc;
    std::optional<StaminaComponent> stc;
    std::optional<UpgradesComponent> uc;
    /// Port's: health carries over rooms.
    std::optional<HealthComponent> hc;
};

}
