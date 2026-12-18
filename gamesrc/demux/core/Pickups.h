#pragma once

#include <glm/glm.hpp>

#include <optional>

namespace Demux {

/// com.alesegdia.demux.PickupType, in the original order. The original never placed HEAL; the port
/// does (tuning.ini [start_zone] / [locked_zone] heals).
enum class PickupType
{
    Heal,
    IncSp,
    IncStamina,
    IncGauge,
    AbilityDash,
    AbilitySJump,
    TriMod,
    SineMod,
    DemuxMod,
    BiMod,
};

/// Enum name of the original ("ABILITY_DASH"), for logs.
const char* ToString(PickupType type);

/// com.alesegdia.demux.PickupEntry: one pickup slot of a placed room (an "ability-pickups"
/// ellipse of its map) and what was placed there.
struct PickupEntry
{
    /// Bottom-left corner of the ellipse, meters from the room's bottom-left corner.
    glm::fvec2 position{ 0.f, 0.f };
    /// Empty: no pickup in this slot.
    std::optional<PickupType> pickupType;
    bool collected = false;
};

}
