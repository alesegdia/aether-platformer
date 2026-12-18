#include "demux/core/Pickups.h"

namespace Demux {

const char* ToString(PickupType type)
{
    switch (type)
    {
    case PickupType::Heal: return "HEAL";
    case PickupType::IncSp: return "INC_SP";
    case PickupType::IncStamina: return "INC_STAMINA";
    case PickupType::IncGauge: return "INC_GAUGE";
    case PickupType::AbilityDash: return "ABILITY_DASH";
    case PickupType::AbilitySJump: return "ABILITY_SJUMP";
    case PickupType::TriMod: return "TRI_MOD";
    case PickupType::SineMod: return "SINE_MOD";
    case PickupType::DemuxMod: return "DEMUX_MOD";
    case PickupType::BiMod: return "BI_MOD";
    }
    return "?";
}

}
