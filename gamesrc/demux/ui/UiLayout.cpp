#include "demux/ui/UiLayout.h"

#include "demux/DemuxConfig.h"
#include "demux/core/GameConfig.h"

#include <aether/aether.h>

#include <algorithm>

namespace Demux {

UiLayout UiLayout::FromConfig()
{
    const auto& demuxConfig = DemuxConfig::instance();
    return UiLayout(float(demuxConfig.GetWindowWidth()) / config::kTextSpaceWidth, float(std::max(demuxConfig.GetOrthoScale(), 1)));
}

UiLayout::UiLayout(float textScale, float artScale)
    : m_textScale(textScale)
    , m_artScale(artScale)
{
}

float UiLayout::GetTextScale() const
{
    return m_textScale;
}

float UiLayout::GetArtScale() const
{
    return m_artScale;
}

aether::scene::ITextNode* UiLayout::MakeText(float x, float y, float z) const
{
    aether::scene::ITextNode* node = aether::GEngine->CreateTextNode("ui");
    node->SetFont(config::kFontPath);
    node->SetColor({ 1.f, 1.f, 1.f, 1.f });
    node->SetLineHeight(config::kFontLineHeightPx);
    node->SetCameraFlags(aether::render::CameraFlags::UI);
    node->SetRelativePosition(x * m_textScale, y * m_textScale - config::kFontAscentPx, z);
    return node;
}

aether::scene::ISpriteNode* UiLayout::MakePicture(aether::render::TextureRegion* region, glm::fvec2 size, float x, float y, float z) const
{
    aether::scene::ISpriteNode* node = aether::GEngine->CreateSpriteNode(size * m_artScale, "ui");
    node->SetTextureRegion(region);
    node->SetCameraFlags(aether::render::CameraFlags::UI);
    // Sprite nodes are placed by their center.
    node->SetRelativePosition((x + size.x / 2.f) * m_artScale, (y + size.y / 2.f) * m_artScale, z);
    return node;
}

aether::scene::ISpriteNode* UiLayout::MakeRect(aether::render::TextureRegion* white, float x, float y, float w, float h, float z,
    const glm::fvec4& color) const
{
    aether::scene::ISpriteNode* node = aether::GEngine->CreateSpriteNode(glm::fvec2(w, h) * m_textScale, "ui");
    node->SetTextureRegion(white);
    node->SetCameraFlags(aether::render::CameraFlags::UI);
    node->SetColor(color);
    node->SetRelativePosition((x + w / 2.f) * m_textScale, (y + h / 2.f) * m_textScale, z);
    return node;
}

void SetTextIfChanged(aether::scene::ITextNode* node, const std::string& text)
{
    if (node != nullptr && node->GetText() != text)
    {
        node->SetText(text);
    }
}

}
