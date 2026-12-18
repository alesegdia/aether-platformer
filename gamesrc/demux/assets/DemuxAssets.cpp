#include "demux/assets/DemuxAssets.h"

#include "demux/core/DemuxLog.h"

#include <cstddef>
#include <string>

namespace Demux {

namespace {

aether::render::Texture* GetTexture(const std::string& path)
{
    auto* texture = aether::GEngine->GetAssetsManager()->GetAsset<aether::render::Texture>(path);
    if (texture == nullptr)
    {
        AETHER_LOG(LogDemux, Error, "Missing texture '{}'.", path);
    }
    return texture;
}

// Spritesheet(path, a, b) in the original swapped its arguments (loadSheet(b, a)): b is the
// number of columns. Frames are numbered row by row from the top-left, as in aether.
bool LoadSheet(aether::render::Spritesheet& sheet, const std::string& path, std::size_t columns, std::size_t rows)
{
    aether::render::Texture* texture = GetTexture(path);
    if (texture == nullptr)
    {
        return false;
    }
    sheet.Reset(columns, rows, texture);
    return true;
}

}

bool DemuxAssets::Load()
{
    using PlayMode = FrameAnimation::PlayMode;

    // playerSheet = new Spritesheet("tiacascoanim2.png", 3, 3)
    if (!LoadSheet(playerSheet, "assets/demux/tiacascoanim2.png", 3, 3))
    {
        return false;
    }
    playerStand = FrameAnimation(0.2f, { playerSheet.GetFrame(0) });
    playerJumpUp = FrameAnimation(0.2f, { playerSheet.GetFrame(1) });
    playerJumpDown = FrameAnimation(0.2f, { playerSheet.GetFrame(1) });
    playerDash = FrameAnimation(0.2f, { playerSheet.GetFrame(6) });
    playerWalk = FrameAnimation(0.1f, playerSheet.getFrames(2, 4), PlayMode::LoopPingPong);

    // entranceSheet = new Spritesheet("entrance-sheet.png", 2, 4)
    if (!LoadSheet(entranceSheet, "assets/demux/entrance-sheet.png", 4, 2))
    {
        return false;
    }
    for (std::size_t i = 0; i < entranceClosed.size(); ++i)
    {
        entranceClosed[i] = FrameAnimation(0.2f, { entranceSheet.GetFrame(i) });
        entranceOpened[i] = FrameAnimation(0.2f, { entranceSheet.GetFrame(i + 4) });
    }

    // playerBulletTexture: the whole of bala.png.
    if (!LoadSheet(bulletSheet, "assets/demux/bala.png", 1, 1))
    {
        return false;
    }
    playerBullet = bulletSheet.GetFrame(0);

    // pickupsSheet = new Spritesheet("pickups-sheet.png", 4, 3)
    if (!LoadSheet(pickupsSheet, "assets/demux/pickups-sheet.png", 3, 4))
    {
        return false;
    }
    for (std::size_t i = 0; i < pickupIcons.size(); ++i)
    {
        pickupIcons[i] = pickupsSheet.GetFrame(i);
    }
    // In PickupType order: HEAL, INC_SP, INC_STAMINA, INC_GAUGE, ABILITY_DASH, ABILITY_SJUMP,
    // TRI_MOD, SINE_MOD, DEMUX_MOD, BI_MOD.
    const std::size_t pickupFrames[] = { 0, 1, 7, 9, 2, 6, 3, 4, 5, 8 };
    for (std::size_t i = 0; i < pickupAnims.size(); ++i)
    {
        pickupAnims[i] = FrameAnimation(0.2f, { pickupIcons[pickupFrames[i]] });
    }

    // slimeSheet = new Spritesheet("enemy-slime-sheet.png", 1, 2)
    if (!LoadSheet(slimeSheet, "assets/demux/enemy-slime-sheet.png", 2, 1))
    {
        return false;
    }
    slimeAnim = FrameAnimation(0.2f, slimeSheet.getFrames(0, 1));

    // jumperSheet = new Spritesheet("enemy-jumper-sheet.png", 1, 4)
    if (!LoadSheet(jumperSheet, "assets/demux/enemy-jumper-sheet.png", 4, 1))
    {
        return false;
    }
    jumperAnim = FrameAnimation(0.2f, jumperSheet.getFrames(2, 3));

    if (!LoadSheet(menuSheet, "assets/demux/menu.png", 1, 1) || !LoadSheet(splashSheet, "assets/demux/splash.png", 1, 1)
        || !LoadSheet(whiteSheet, "assets/demux/white.png", 1, 1))
    {
        return false;
    }
    menu = menuSheet.GetFrame(0);
    splash = splashSheet.GetFrame(0);
    white = whiteSheet.GetFrame(0);

    return true;
}

const FrameAnimation& DemuxAssets::GetPickupAnim(PickupType type) const
{
    return pickupAnims[std::size_t(type)];
}

}
