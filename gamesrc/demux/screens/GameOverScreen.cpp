#include "demux/screens/GameOverScreen.h"

#include "demux/core/GameConfig.h"
#include "demux/core/InputBindings.h"
#include "demux/core/Tuning.h"
#include "demux/screens/SplashScreen.h"
#include "demux/ui/UiLayout.h"

#include <memory>

namespace Demux {

int GameOverScreen::Load()
{
    aether::GEngine->GetRenderModuleAccessor()->SetClearColor({ 0.f, 0.f, 0.f, 1.f });

    // Centered in the window: each line is centered within the max width, from the node's x.
    const UiLayout layout = UiLayout::FromConfig();
    const float width = config::kTextSpaceWidth * layout.GetTextScale();
    const float height = 600.f * layout.GetTextScale();

    m_text = aether::GEngine->CreateTextNode("ui");
    m_text->SetFont(config::kBigFontPath);
    m_text->SetColor({ 1.f, 1.f, 1.f, 1.f });
    m_text->SetCameraFlags(aether::render::CameraFlags::UI);
    m_text->SetMaxWidth(width);
    m_text->SetAlignment(aether::render::TextAlign::Center);
    m_text->SetText("GAME OVER");
    m_text->SetRelativePosition(0.f, (height - config::kBigFontCapHeightPx) / 2.f, config::kMenuZ);

    // Engine time is in microseconds.
    m_lockout = int64_t(double(Tuning::Get().ui.gameOverConfirmDelay) * 1000000.0);
    return 0;
}

int GameOverScreen::Unload()
{
    aether::GEngine->RemoveNode(m_text);
    m_text = nullptr;
    return 0;
}

void GameOverScreen::Update(uint64_t delta)
{
    if (m_lockout > 0)
    {
        m_lockout -= int64_t(delta);
        return;
    }

    if (input::IsJustPressed(input::Action::GameOverConfirm))
    {
        GoToScreen(std::make_shared<SplashScreen>());
    }
}

}
