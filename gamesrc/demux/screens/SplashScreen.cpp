#include "demux/screens/SplashScreen.h"

#include "demux/core/DemuxLog.h"
#include "demux/core/GameConfig.h"
#include "demux/core/InputBindings.h"
#include "demux/screens/GameplayScreen.h"
#include "demux/ui/UiLayout.h"

#include <memory>

namespace Demux {

int SplashScreen::Load()
{
    const char* path = "assets/demux/splash.png";
    auto* texture = aether::GEngine->GetAssetsManager()->GetAsset<aether::render::Texture>(path);
    if (texture == nullptr)
    {
        AETHER_LOG(LogDemux, Error, "Missing texture '{}'.", path);
        return -1;
    }
    m_sheet.Reset(1, 1, texture);

    aether::GEngine->GetRenderModuleAccessor()->SetClearColor({ 0.f, 0.f, 0.f, 1.f });

    // g.batch.draw(Gfx.splashTexture, 0, 0) in menuCam: 168 x 128 art pixels from the bottom-left.
    m_splash = UiLayout::FromConfig().MakePicture(m_sheet.GetFrame(0), { 168.f, 128.f }, 0.f, 0.f, config::kMenuZ);
    return 0;
}

int SplashScreen::Unload()
{
    aether::GEngine->RemoveNode(m_splash);
    m_splash = nullptr;
    return 0;
}

void SplashScreen::Update(uint64_t /*delta*/)
{
    if (input::IsJustPressed(input::Action::StartGame))
    {
        GoToScreen(std::make_shared<GameplayScreen>());
    }
}

}
