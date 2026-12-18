#pragma once

#include <glm/glm.hpp>

#include <string>

namespace aether::render {
class TextureRegion;
}

namespace aether::scene {
class ISpriteNode;
class ITextNode;
}

namespace Demux {

/// Where the original's screen-space pictures and text go in the window, and the nodes that show
/// them (aether's UI camera: window pixels, y-up, origin bottom-left; "ui" render layer).
///
/// The original used two spaces: text in 800 x 600 (textCam, and the ShapeRenderer's default
/// projection), pictures in the 168 x 126 art view (menuCam). The port scales the first by window
/// width / 800 and the second by the orthographic scale (boot.lua).
class UiLayout
{
public:
    /// From boot.lua's window width and orthographic scale.
    static UiLayout FromConfig();

    UiLayout(float textScale, float artScale);

    float GetTextScale() const;
    float GetArtScale() const;

    /// A text node drawn like BitmapFont.draw(text, x, y) in the 800 x 600 space: (x, y) is the
    /// top-left of the first line. White, the game font, empty until SetText.
    aether::scene::ITextNode* MakeText(float x, float y, float z) const;

    /// A sprite node drawn like batch.draw(region, x, y) in the 168 x 126 art space: (x, y) is
    /// the bottom-left corner, size the region's size in art pixels.
    aether::scene::ISpriteNode* MakePicture(aether::render::TextureRegion* region, glm::fvec2 size, float x, float y, float z) const;

    /// A filled rectangle like ShapeRenderer.rect(x, y, w, h) in the 800 x 600 space, made from
    /// the white pixel and tinted with color.
    aether::scene::ISpriteNode* MakeRect(aether::render::TextureRegion* white, float x, float y, float w, float h, float z,
        const glm::fvec4& color) const;

private:
    float m_textScale = 1.f;
    float m_artScale = 1.f;
};

/// Sets the text of a node only when it changes (a text node rebuilds its glyphs on every SetText).
void SetTextIfChanged(aether::scene::ITextNode* node, const std::string& text);

}
