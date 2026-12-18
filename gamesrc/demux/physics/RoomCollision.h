#pragma once

#include <aether/aether.h>

#include <memory>
#include <optional>
#include <vector>

namespace Demux {

struct RoomMap;

/// Walls of one room for aether's tile movement solver: the "collision" tile layer of its map,
/// whose tiles carry the aether "collision" tile property (maps/tiles.tsx), the same convention
/// enerjim and jojo use.
///
/// Cells are addressed y-up, row 0 being the bottom row of the map, like the room pixels the solver
/// moves rects in (the layer itself stores TMX rows, top first). Cells outside the map are empty.
///
/// A cell can be overridden, which is how the door slots of unlocked doors are opened: the maps
/// draw a wall in every door slot, and the original added a solid blocker there for unconnected
/// and locked doors, so a closed slot is simply the wall tiles of the map.
class RoomCollisionQuery final : public aether::tilemap::TileBasedCollisionQueryInterface
{
public:
    explicit RoomCollisionQuery(std::shared_ptr<aether::tilemap::TileLayer> layer);

    int GetTileWidth() const override;
    int GetTileHeight() const override;
    int GetMapWidthInTiles() const override;
    int GetMapHeightInTiles() const override;

    /// Replaces the behaviour of cell (x, y), y-up. Ignored outside the map.
    void SetCellOverride(int x, int y, aether::tilemap::TileCollisionBehaviourType type);
    void ClearCellOverrides();

private:
    aether::tilemap::TileCollisionBehaviour GetTileCollisionBehaviourImpl(int x, int y) const override;

    std::shared_ptr<aether::tilemap::TileLayer> m_layer;
    int m_widthInTiles = 0;
    int m_heightInTiles = 0;
    std::vector<std::optional<aether::tilemap::TileCollisionBehaviourType>> m_overrides;
};

/// Which walls of a room an entity moves against.
enum class Walls
{
    /// The map's walls with the slots of the open doors cleared (DemuxWorld opens them).
    Player,
    /// The map's walls as drawn: every door slot stays closed, so enemies can not walk or fall out
    /// of the room through a door. Port's: the original gave enemies the player's walls
    /// (MASK_ENEMYPHYSIC = MAP), and a slime walking over a floor door dropped out of the room.
    Enemy,
};

/// The walls of the current room and the solvers that move rects against them, the pair enerjim
/// and jojo build per map and hand to the platformer plugin's TilemapCollisionSystem; here one
/// pair per kind of walls (RoomCollisionSystem picks them per entity).
class RoomCollision
{
public:
    explicit RoomCollision(const RoomMap& room);

    RoomCollisionQuery& GetQuery(Walls walls);
    const RoomCollisionQuery& GetQuery(Walls walls) const;
    const std::shared_ptr<aether::tilemap::LegacyTilemapMovementSolver>& GetSolver(Walls walls) const;

    /// Whether a rect (room pixels, bottom-left corner, y-up) overlaps any solid cell.
    bool OverlapsWalls(const rzml::Recti& rect, Walls walls) const;

    /// The lowest place at or above rect, moving it up one pixel at a time, where it overlaps no
    /// wall. Box2D pushed bodies created inside walls out; the tile solver can not, and the default
    /// spawn (32, 40) px is inside the stairs of 0000-common_2x2, a possible start room. Returns
    /// rect unchanged when there is no such place below the top of the map.
    rzml::Recti FindFreeSpot(const rzml::Recti& rect, Walls walls) const;

private:
    struct WallSet
    {
        std::shared_ptr<RoomCollisionQuery> query;
        std::shared_ptr<aether::tilemap::LegacyTilemapMovementSolver> solver;
    };

    static WallSet MakeWallSet(const RoomMap& room);
    const WallSet& Get(Walls walls) const;

    WallSet m_player;
    WallSet m_enemy;
};

}
