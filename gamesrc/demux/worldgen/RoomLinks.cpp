#include "demux/worldgen/RoomLinks.h"

#include "demux/core/GameConfig.h"

namespace Demux {

using troidgen::Direction;

glm::fvec2 GetLinkOffsetTiles(Direction direction)
{
    switch (direction)
    {
    case Direction::Top: return { config::kBlockX / 2.f, config::kBlockY - 0.5f };
    case Direction::Down: return { config::kBlockX / 2.f, 0.5f };
    case Direction::Left: return { 0.5f, 2.f };
    case Direction::Right: return { config::kBlockX - 0.5f, 2.f };
    case Direction::NoDir: break;
    }
    return { 0.f, 0.f };
}

int GetLinkAnimIndex(Direction direction)
{
    switch (direction)
    {
    case Direction::Top: return 2;
    case Direction::Down: return 3;
    case Direction::Left: return 1;
    case Direction::Right: return 0;
    case Direction::NoDir: break;
    }
    return -1;
}

glm::fvec2 GetLinkCenterPx(const troidgen::Link& link)
{
    // Tiles, then 8 px per tile (METERS_TO_PIXELS / 2), in the original's float order.
    glm::fvec2 position{ link.relCoord.x * config::kBlockX, link.relCoord.y * config::kBlockY };
    position += GetLinkOffsetTiles(link.direction);
    position.x *= config::kMetersToPixels / 2.f;
    position.y *= config::kMetersToPixels / 2.f;
    return position;
}

glm::fvec2 GetLinkSensorSizePx(Direction direction)
{
    // setAsBox(w, h) takes half sizes: 0.3 x 0.1 m, or 0.1 x 0.3 m.
    float halfWidth = 0.1f;
    float halfHeight = 0.1f;
    switch (direction)
    {
    case Direction::Down:
    case Direction::Top:
        halfWidth = 0.3f;
        break;
    case Direction::Left:
    case Direction::Right:
        halfHeight = 0.3f;
        break;
    case Direction::NoDir:
        break;
    }
    return { 2.f * halfWidth * config::kMetersToPixels, 2.f * halfHeight * config::kMetersToPixels };
}

glm::fvec2 GetLinkSpriteOffset(Direction direction)
{
    switch (direction)
    {
    case Direction::Down: return { 0.f, 0.25f };
    case Direction::Left: return { 0.25f, 0.f };
    case Direction::Right: return { -0.25f, 0.f };
    case Direction::Top: return { 0.f, -0.25f };
    case Direction::NoDir: break;
    }
    return { 0.f, 0.f };
}

std::array<glm::ivec2, 2> GetLinkSlotCells(const troidgen::Link& link)
{
    const int blockX = int(config::kBlockX);
    const int blockY = int(config::kBlockY);
    const int left = int(link.relCoord.x) * blockX;
    const int bottom = int(link.relCoord.y) * blockY;
    const int middle = left + blockX / 2;

    switch (link.direction)
    {
    case Direction::Top: return { glm::ivec2{ middle - 1, bottom + blockY - 1 }, glm::ivec2{ middle, bottom + blockY - 1 } };
    case Direction::Down: return { glm::ivec2{ middle - 1, bottom }, glm::ivec2{ middle, bottom } };
    case Direction::Left: return { glm::ivec2{ left, bottom + 1 }, glm::ivec2{ left, bottom + 2 } };
    case Direction::Right: return { glm::ivec2{ left + blockX - 1, bottom + 1 }, glm::ivec2{ left + blockX - 1, bottom + 2 } };
    case Direction::NoDir: break;
    }
    // Outside every map: overriding it does nothing.
    return { glm::ivec2{ -1, -1 }, glm::ivec2{ -1, -1 } };
}

glm::ivec2 GetArrivalSpawnPx(const troidgen::Link& arrivalLink)
{
    glm::fvec2 position{ arrivalLink.relCoord.x * config::kBlockX, arrivalLink.relCoord.y * config::kBlockY };
    glm::fvec2 offset = GetLinkOffsetTiles(arrivalLink.direction);
    switch (arrivalLink.direction)
    {
    case Direction::Top:
        offset.y -= 1.f;
        break;
    case Direction::Down:
        offset.y += 1.f;
        break;
    case Direction::Right:
        offset.x -= 0.8f;
        offset.y -= 0.2f;
        break;
    case Direction::Left:
        offset.x += 0.8f;
        offset.y -= 0.2f;
        break;
    case Direction::NoDir:
        break;
    }
    position += offset;
    position.x *= config::kMetersToPixels / 2.f;
    position.y *= config::kMetersToPixels / 2.f;

    // makePlayer((int) x, (int) y).
    return { int(position.x), int(position.y) };
}

bool IsLinkLocked(const troidgen::Link& link, bool hasDash, bool hasSJump)
{
    if (!link.IsConnected() || link.connectedRoom->rinfo == nullptr)
    {
        return false;
    }
    const troidgen::RestrictionSet level1 { true, false, false, false };
    return link.connectedRoom->rinfo->restriction == level1 && !(hasDash && hasSJump);
}

}
