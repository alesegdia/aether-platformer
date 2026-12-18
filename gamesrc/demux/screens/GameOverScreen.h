#pragma once

#include <aether/aether.h>

namespace Demux {

/// Port's game over screen (the original had none): a big "GAME OVER" until confirm (SPACE /
/// Enter, or A / Start) goes back to the splash screen. Confirm is ignored for a moment, so a
/// button still being mashed when the player died does not skip it.
class GameOverScreen : public aether::core::IScreen
{
public:
    int Load() final;
    int Unload() final;
    void Update(uint64_t delta) final;

private:
    aether::scene::ITextNode* m_text = nullptr;
    /// Time until confirm is read, microseconds.
    int64_t m_lockout = 0;
};

}
