#include "demux/core/Rumble.h"

#include "demux/core/InputBindings.h"
#include "demux/core/Tuning.h"

#include <aether/core/input.h>

#include <chrono>

namespace Demux::rumble {

namespace {

constexpr bool RowsFollowEffectOrder()
{
    for (std::size_t i = 0; i < kDefaultPatterns.size(); ++i)
    {
        if (kDefaultPatterns[i].effect != Effect(i))
        {
            return false;
        }
    }
    return true;
}

static_assert(RowsFollowEffectOrder(), "kDefaultPatterns must have one row per Effect, in Effect order.");

using Clock = std::chrono::steady_clock;

// The rumble playing now (the pads are shared by the whole game, as the engine's input is).
Effect g_playing = Effect::Shot;
Clock::time_point g_playingUntil{};

}

void Play(Effect effect)
{
    const RumbleTuning& tuning = Tuning::Get().rumble;
    const Pattern& pattern = tuning.patterns[std::size_t(effect)];
    if (!tuning.enabled || tuning.strength <= 0.f || pattern.durationMs == 0)
    {
        return;
    }

    const Clock::time_point now = Clock::now();
    if (now < g_playingUntil && effect < g_playing)
    {
        return;
    }

    g_playing = effect;
    g_playingUntil = now + std::chrono::milliseconds(pattern.durationMs);

    // Pads that are not connected ignore it.
    for (int gamepad = 0; gamepad < input::kGamepadSlots; ++gamepad)
    {
        aether::core::rumble_gamepad(pattern.low * tuning.strength, pattern.high * tuning.strength, pattern.durationMs, gamepad);
    }
}

}
