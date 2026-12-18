#pragma once

#include <troidgen/Room.h>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace aether::tilemap {
class TileLayer;
class TileMap;
}

namespace Demux {

/// Rectangle in room pixels, y-up, (x, y) its bottom-left corner: the com.badlogic.gdx.math
/// Rectangle LibGDX's TmxMapLoader built (TMX y flipped against the map height).
struct RoomRect
{
    float x = 0.f;
    float y = 0.f;
    float w = 0.f;
    float h = 0.f;
};

struct RoomPoint
{
    float x = 0.f;
    float y = 0.f;
};

/// Shapes of one TMX object group, in room pixels, y-up, origin at the bottom-left corner of the
/// map. Values are the floats written in the TMX, as LibGDX read them (tmxparser stores ints; the
/// removed collision objects had fractional values, the remaining objects are pixel aligned).
struct RoomObjectLayer
{
    /// RectangleMapObject: objects without a shape element. A missing width or height is 0.
    std::vector<RoomRect> rects;
    /// EllipseMapObject bounds. The original only used their x / y (bottom-left corner).
    std::vector<RoomRect> ellipses;
    /// PolylineMapObject: transformed vertices (object position + points, y flipped).
    std::vector<std::vector<RoomPoint>> polylines;
    /// PolygonMapObject: transformed vertices. No map has any.
    std::vector<std::vector<RoomPoint>> polygons;
};

/// The object layers of a room map the game reads. The original crashed when a map lacked one of
/// them, so loading fails instead.
///
/// Walls are not objects any more: the original "collision" object layer was replaced by the
/// "collision" tile layer (RoomMap::collisionLayer), see docs/demux-port.md.
struct RoomGeometry
{
    /// "enemy-limits": rects that turn walking enemies around. They were Box2D bodies only the
    /// enemies' logic sensor touched (MASK_ENEMYPHYSIC is MAP only), so they are triggers, not walls.
    RoomObjectLayer enemyLimits;
    /// "enemy-spawn-easy": ellipses, one slime each.
    RoomObjectLayer enemySpawns;
    /// "ability-pickups": ellipses, the pickup slots.
    RoomObjectLayer abilityPickups;
    /// "pickups": ellipses, read by the original but never used.
    RoomObjectLayer pickups;
};

/// One hand-made room: assets/demux/maps/<id>.tmx.
struct RoomMap
{
    /// File name without extension, also info.id.
    std::string id;
    std::string path;
    /// troidgen template (TmxRoomInfoLoader). Rooms keep its address, so a RoomMap never moves.
    troidgen::RoomInfo info;
    /// Tiles, for rendering.
    std::shared_ptr<aether::tilemap::TileMap> tilemap;
    /// The "collision" tile layer of tilemap (the original "blocks" layer): the walls. Its tiles
    /// carry the aether "collision" tile property (maps/tiles.tsx), read by the tile movement solver.
    std::shared_ptr<aether::tilemap::TileLayer> collisionLayer;
    RoomGeometry geometry;
    int widthInTiles = 0;
    int heightInTiles = 0;

    int WidthPx() const;
    int HeightPx() const;
};

/// Every room map of the game, parsed once at startup (Tmx.Initialize + TmxRoomInfoLoader).
class RoomCatalog
{
public:
    /// Loads every .tmx file in folder, sorted by id (byte order): the room order, and with it
    /// world generation, is then the same on every machine, and matches troidgen's golden tests.
    /// The original iterated a Hashtable. Returns false, with the errors logged and nothing kept,
    /// when the folder can not be read, has no maps, or any map fails to load. Call it once.
    bool Load(const std::string& folder);

    std::size_t Size() const;
    const RoomMap& At(std::size_t index) const;

    /// Map by id (Tmx.GetMap); nullptr when missing.
    const RoomMap* Find(const std::string& id) const;

    /// Map a troidgen room was made from (room.rinfo); nullptr when not from this catalog.
    const RoomMap* Find(const troidgen::RoomInfo* info) const;

    /// Templates in catalog order, for troidgen (what the original's Tmx.GetRoomsOf* iterated).
    std::vector<const troidgen::RoomInfo*> GetRoomInfos() const;

private:
    std::vector<std::unique_ptr<RoomMap>> m_rooms;
};

}
