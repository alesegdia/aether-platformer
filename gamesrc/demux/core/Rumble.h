#pragma once

// Gamepad rumble (port's addition; the original had no gamepad). Every connected pad rumbles.

#include <array>
#include <cstddef>
#include <cstdint>

namespace Demux::rumble {

/// In priority order, lowest first. A pad plays one rumble at a time and a new one replaces it,
/// so an effect does not start while a higher one is still playing.
enum class Effect
{
    Shot,
    Dash,
    EnemyHit,
    Pickup,
    EnemyKilled,
    SuperJump,
    PlayerHurt,
    PlayerDeath,

    Count,
};

/// Motor strengths in [0, 1]: low = the heavy motor, high = the light, buzzy one.
struct Pattern
{
    Effect effect;
    float low;
    float high;
    uint32_t durationMs;
};

// The defaults, one row per effect, in Effect order. tuning.ini [rumble] overrides them, and can
// turn rumble off or scale it.
inline constexpr std::array<Pattern, std::size_t(Effect::Count)> kDefaultPatterns = { {
    // effect                 low     high    ms
    { Effect::Shot,           0.00f,  0.12f,  35 },
    { Effect::Dash,           0.25f,  0.10f,  90 },
    { Effect::EnemyHit,       0.10f,  0.30f,  50 },
    { Effect::Pickup,         0.20f,  0.45f,  120 },
    { Effect::EnemyKilled,    0.40f,  0.35f,  110 },
    { Effect::SuperJump,      0.55f,  0.25f,  160 },
    { Effect::PlayerHurt,     0.75f,  0.60f,  220 },
    { Effect::PlayerDeath,    1.00f,  0.80f,  600 },
} };

/// Rumbles every connected pad with the effect's pattern, unless a higher effect is still playing.
void Play(Effect effect);

}
