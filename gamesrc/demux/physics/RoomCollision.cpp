#include "demux/physics/RoomCollision.h"

#include "demux/assets/RoomCatalog.h"

#include <cstddef>
#include <utility>

namespace Demux {

using aether::tilemap::TileCollisionBehaviour;
using aether::tilemap::TileCollisionBehaviourType;

RoomCollisionQuery::RoomCollisionQuery(std::shared_ptr<aether::tilemap::TileLayer> layer)
    : m_layer(std::move(layer))
    , m_widthInTiles(m_layer->GetMapWidthInTiles())
    , m_heightInTiles(m_layer->GetMapHeightInTiles())
    , m_overrides(std::size_t(m_widthInTiles) * std::size_t(m_heightInTiles))
{
    // The layer is flipped here, not with SetInvertedY, so overrides use the same y-up cells.
}

int RoomCollisionQuery::GetTileWidth() const
{
    return m_layer->GetTileWidth();
}

int RoomCollisionQuery::GetTileHeight() const
{
    return m_layer->GetTileHeight();
}

int RoomCollisionQuery::GetMapWidthInTiles() const
{
    return m_widthInTiles;
}

int RoomCollisionQuery::GetMapHeightInTiles() const
{
    return m_heightInTiles;
}

void RoomCollisionQuery::SetCellOverride(int x, int y, TileCollisionBehaviourType type)
{
    if (x < 0 || y < 0 || x >= m_widthInTiles || y >= m_heightInTiles)
    {
        return;
    }
    m_overrides[std::size_t(y) * std::size_t(m_widthInTiles) + std::size_t(x)] = type;
}

void RoomCollisionQuery::ClearCellOverrides()
{
    for (auto& cell : m_overrides)
    {
        cell.reset();
    }
}

TileCollisionBehaviour RoomCollisionQuery::GetTileCollisionBehaviourImpl(int x, int y) const
{
    if (x < 0 || y < 0 || x >= m_widthInTiles || y >= m_heightInTiles)
    {
        return { TileCollisionBehaviourType::Empty };
    }

    const auto& cell = m_overrides[std::size_t(y) * std::size_t(m_widthInTiles) + std::size_t(x)];
    if (cell.has_value())
    {
        return { *cell };
    }

    const int tmxRow = m_heightInTiles - 1 - y;
    return m_layer->GetTileCollisionBehaviour(std::size_t(x), std::size_t(tmxRow));
}

RoomCollision::RoomCollision(const RoomMap& room)
    : m_player(MakeWallSet(room))
    , m_enemy(MakeWallSet(room))
{
}

RoomCollision::WallSet RoomCollision::MakeWallSet(const RoomMap& room)
{
    WallSet set;
    set.query = std::make_shared<RoomCollisionQuery>(room.collisionLayer);
    set.solver = std::make_shared<aether::tilemap::LegacyTilemapMovementSolver>(set.query);
    return set;
}

const RoomCollision::WallSet& RoomCollision::Get(Walls walls) const
{
    return walls == Walls::Player ? m_player : m_enemy;
}

RoomCollisionQuery& RoomCollision::GetQuery(Walls walls)
{
    return *Get(walls).query;
}

const RoomCollisionQuery& RoomCollision::GetQuery(Walls walls) const
{
    return *Get(walls).query;
}

const std::shared_ptr<aether::tilemap::LegacyTilemapMovementSolver>& RoomCollision::GetSolver(Walls walls) const
{
    return Get(walls).solver;
}

bool RoomCollision::OverlapsWalls(const rzml::Recti& rect, Walls walls) const
{
    const RoomCollisionQuery& query = GetQuery(walls);
    const int tileWidth = query.GetTileWidth();
    const int tileHeight = query.GetTileHeight();
    // Floor division, so rects partly left of or below the map find the cells outside it.
    auto cellOf = [](int px, int size) { return px >= 0 ? px / size : (px + 1) / size - 1; };

    const int firstColumn = cellOf(rect.GetX(), tileWidth);
    const int lastColumn = cellOf(rect.GetX() + rect.GetW() - 1, tileWidth);
    const int firstRow = cellOf(rect.GetY(), tileHeight);
    const int lastRow = cellOf(rect.GetY() + rect.GetH() - 1, tileHeight);
    for (int row = firstRow; row <= lastRow; ++row)
    {
        for (int column = firstColumn; column <= lastColumn; ++column)
        {
            if (query.IsSolid(column, row))
            {
                return true;
            }
        }
    }
    return false;
}

rzml::Recti RoomCollision::FindFreeSpot(const rzml::Recti& rect, Walls walls) const
{
    const RoomCollisionQuery& query = GetQuery(walls);
    const int mapHeightPx = query.GetMapHeightInTiles() * query.GetTileHeight();
    for (int dy = 0; rect.GetY() + dy + rect.GetH() <= mapHeightPx; ++dy)
    {
        const rzml::Recti moved(rect.GetX(), rect.GetY() + dy, rect.GetW(), rect.GetH());
        if (!OverlapsWalls(moved, walls))
        {
            return moved;
        }
    }
    return rect;
}

}
