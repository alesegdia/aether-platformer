#pragma once

#include <aether/aether.h>

namespace Demux {

/// Port of SplashScreen: shows splash.png until SPACE starts a game (the gameplay screen
/// generates the world when it loads, as RestartGameScreen did).
class SplashScreen : public aether::core::IScreen
{
public:
    int Load() final;
    int Unload() final;
    void Update(uint64_t delta) final;

private:
    aether::render::Spritesheet m_sheet;
    aether::scene::ISpriteNode* m_splash = nullptr;
};

}
