#pragma once

#include "demux/core/Pickups.h"
#include "demux/render/FrameAnimation.h"

#include <aether/aether.h>

#include <array>

namespace Demux {

/// Textures and animations of the game: the port of the static Gfx class (Gfx.Initialize), kept by
/// the world instead of globals. Spritesheets own their frame regions, which sprites and
/// animations point to, so an instance never moves. Filled in as the phases need them.
class DemuxAssets
{
public:
    DemuxAssets() = default;
    DemuxAssets(const DemuxAssets&) = delete;
    DemuxAssets& operator=(const DemuxAssets&) = delete;

    /// Loads everything. Returns false with the error logged when a texture is missing.
    bool Load();

    /// tiacascoanim2.png, 3x3 frames of 16x16: stand 0, jump 1, walk 2-4, dash 6.
    aether::render::Spritesheet playerSheet;
    FrameAnimation playerStand;
    FrameAnimation playerJumpUp;
    FrameAnimation playerJumpDown;
    FrameAnimation playerDash;
    FrameAnimation playerWalk;

    /// entrance-sheet.png, 4x2 frames of 16x16: closed doors 0-3, open doors 4-7.
    aether::render::Spritesheet entranceSheet;
    /// Gfx.entranceAnims / entranceOpenedAnims, indexed by DirectionUtils.GetIndexForDirection
    /// (right 0, left 1, top 2, down 3).
    std::array<FrameAnimation, 4> entranceClosed;
    std::array<FrameAnimation, 4> entranceOpened;

    /// bala.png, 4x3: every bullet (Gfx.playerBulletTexture).
    aether::render::Spritesheet bulletSheet;
    aether::render::TextureRegion* playerBullet = nullptr;

    /// pickups-sheet.png, 3x4 frames of 7x7: heal 0, sp 1, dash 2, trivium 3, wavegun 4, demux 5,
    /// superjump 6, stamina 7, binary 8, gauge 9. Also the HUD and menu icons.
    aether::render::Spritesheet pickupsSheet;
    std::array<aether::render::TextureRegion*, 10> pickupIcons{};
    /// Gfx.healPickupAnim ... incGaugeAnim, indexed by PickupType.
    std::array<FrameAnimation, 10> pickupAnims;
    const FrameAnimation& GetPickupAnim(PickupType type) const;

    /// enemy-slime-sheet.png, 2x1 frames of 16x7.
    aether::render::Spritesheet slimeSheet;
    FrameAnimation slimeAnim;

    /// enemy-jumper-sheet.png, 4x1 frames of 16x16: loaded by the original, never used.
    aether::render::Spritesheet jumperSheet;
    FrameAnimation jumperAnim;

    /// menu.png and splash.png, 168x128, drawn whole.
    aether::render::Spritesheet menuSheet;
    aether::render::TextureRegion* menu = nullptr;
    aether::render::Spritesheet splashSheet;
    aether::render::TextureRegion* splash = nullptr;

    /// white.png, one white pixel: filled rectangles (the original's ShapeRenderer), tinted.
    aether::render::Spritesheet whiteSheet;
    aether::render::TextureRegion* white = nullptr;
};

}
