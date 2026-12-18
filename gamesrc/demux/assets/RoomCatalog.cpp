#include "demux/assets/RoomCatalog.h"

#include "demux/core/DemuxLog.h"
#include "demux/core/GameConfig.h"

#include <aether/aether.h>

#include <Tmx.h>
#include <tinyxml2.h>

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace Demux {

namespace {

// Integer.parseInt: the whole text must be a decimal int.
bool ParseInt(const std::string& text, int& value)
{
    const char* first = text.data();
    const char* last = first + text.size();
    const auto [end, error] = std::from_chars(first, last, value);
    return error == std::errc() && end == last && first != last;
}

// A map property the original read with props.get(): it crashed when one was missing.
bool GetRequiredProperty(const Tmx::PropertySet& props, const std::string& path, const char* name, std::string& value)
{
    if (!props.HasProperty(name))
    {
        AETHER_LOG(LogDemux, Error, "{}: missing map property '{}'.", path, name);
        return false;
    }
    value = props.GetStringProperty(name);
    return true;
}

// TmxRoomInfoLoader.load.
bool ParseRoomInfo(const Tmx::PropertySet& props, const std::string& id, const std::string& path, troidgen::RoomInfo& info)
{
    std::string size;
    std::string links;
    std::string constraint;
    std::string type;
    std::string needed;
    if (!GetRequiredProperty(props, path, "size", size)
        || !GetRequiredProperty(props, path, "links", links)
        || !GetRequiredProperty(props, path, "constraint", constraint)
        || !GetRequiredProperty(props, path, "type", type)
        || !GetRequiredProperty(props, path, "needed", needed))
    {
        return false;
    }

    try
    {
        info.size = troidgen::ParseRoomSize(size);
        info.linkInfo = troidgen::ParseRoomLinks(links);
    }
    catch (const std::invalid_argument& e)
    {
        AETHER_LOG(LogDemux, Error, "{}: bad 'size' or 'links' map property: {}", path, e.what());
        return false;
    }

    info.restriction = troidgen::RestrictionSet::FromString(constraint);
    info.rtype = troidgen::RoomTypeFromString(type);

    if (!ParseInt(needed, info.neededRooms))
    {
        AETHER_LOG(LogDemux, Error, "{}: map property 'needed' is not an integer: '{}'.", path, needed);
        return false;
    }

    if (info.rtype == troidgen::RoomType::Passage)
    {
        std::string nextConstraint;
        if (!GetRequiredProperty(props, path, "needed-constraint", nextConstraint))
        {
            return false;
        }
        info.passageNextRestriction = troidgen::RestrictionSet::FromString(nextConstraint);
    }
    else if (info.rtype == troidgen::RoomType::Ability)
    {
        std::string solved;
        if (!GetRequiredProperty(props, path, "constraint-solved", solved))
        {
            return false;
        }
        if (!ParseInt(solved, info.constraintSolved))
        {
            AETHER_LOG(LogDemux, Error, "{}: map property 'constraint-solved' is not an integer: '{}'.", path, solved);
            return false;
        }
    }

    info.id = id;
    return true;
}

// Vertices of a polygon / polyline element at object position (x, y), y-up: LibGDX keeps the
// points with y negated and adds the position (Polyline.getTransformedVertices, no rotation or
// scale).
bool ParsePoints(const tinyxml2::XMLElement& shape, float x, float y, const std::string& path, std::vector<RoomPoint>& out)
{
    const char* text = shape.Attribute("points");
    if (text == nullptr)
    {
        AETHER_LOG(LogDemux, Error, "{}: {} without points.", path, shape.Name());
        return false;
    }

    const std::string points = text;
    std::size_t pos = 0;
    while (pos < points.size())
    {
        const std::size_t end = std::min(points.find(' ', pos), points.size());
        const std::string pair = points.substr(pos, end - pos);
        pos = end + 1;
        if (pair.empty())
        {
            continue;
        }

        const std::size_t comma = pair.find(',');
        if (comma == std::string::npos)
        {
            AETHER_LOG(LogDemux, Error, "{}: bad {} point '{}'.", path, shape.Name(), pair);
            return false;
        }
        const float px = std::strtof(pair.c_str(), nullptr);
        const float py = std::strtof(pair.c_str() + comma + 1, nullptr);
        out.push_back({ x + px, y - py });
    }
    return true;
}

// The objects of one object group, as LibGDX 1.7.2's TmxMapLoader.loadObject built them with
// flipY (y-up, origin at the bottom-left corner of the map).
bool ParseObjectLayer(const tinyxml2::XMLElement& group, float mapHeightPx, const std::string& path, RoomObjectLayer& layer)
{
    for (const tinyxml2::XMLElement* object = group.FirstChildElement("object"); object != nullptr;
         object = object->NextSiblingElement("object"))
    {
        const float x = object->FloatAttribute("x", 0.f);
        const float y = mapHeightPx - object->FloatAttribute("y", 0.f);
        const float width = object->FloatAttribute("width", 0.f);
        const float height = object->FloatAttribute("height", 0.f);

        if (const tinyxml2::XMLElement* polygon = object->FirstChildElement("polygon"))
        {
            layer.polygons.emplace_back();
            if (!ParsePoints(*polygon, x, y, path, layer.polygons.back()))
            {
                return false;
            }
        }
        else if (const tinyxml2::XMLElement* polyline = object->FirstChildElement("polyline"))
        {
            layer.polylines.emplace_back();
            if (!ParsePoints(*polyline, x, y, path, layer.polylines.back()))
            {
                return false;
            }
        }
        else if (object->FirstChildElement("ellipse") != nullptr)
        {
            layer.ellipses.push_back({ x, y - height, width, height });
        }
        else if (object->Attribute("gid") != nullptr)
        {
            // Tile object (TextureMapObject): every reader in the original skipped them.
        }
        else
        {
            layer.rects.push_back({ x, y - height, width, height });
        }
    }
    return true;
}

// Object geometry of a room. Read with tinyxml2 rather than tmxparser, which stores object
// positions and sizes as int, so the values are the floats LibGDX read. (The fractional ones were
// all in the old collision object layer, now replaced by the collision tile layer.)
bool LoadGeometry(const std::string& path, float mapHeightPx, RoomGeometry& geometry)
{
    tinyxml2::XMLDocument doc;
    if (doc.LoadFile(path.c_str()) != tinyxml2::XML_SUCCESS)
    {
        AETHER_LOG(LogDemux, Error, "{}: {}", path, doc.ErrorStr());
        return false;
    }

    const tinyxml2::XMLElement* map = doc.FirstChildElement("map");
    if (map == nullptr)
    {
        AETHER_LOG(LogDemux, Error, "{}: no <map> element.", path);
        return false;
    }

    struct Slot
    {
        const char* name;
        RoomObjectLayer* layer;
        bool found;
    };
    Slot slots[] = {
        { "enemy-limits", &geometry.enemyLimits, false },
        { "enemy-spawn-easy", &geometry.enemySpawns, false },
        { "ability-pickups", &geometry.abilityPickups, false },
        { "pickups", &geometry.pickups, false },
    };

    for (const tinyxml2::XMLElement* group = map->FirstChildElement("objectgroup"); group != nullptr;
         group = group->NextSiblingElement("objectgroup"))
    {
        const char* name = group->Attribute("name");
        if (name == nullptr)
        {
            continue;
        }
        for (Slot& slot : slots)
        {
            // LibGDX's MapLayers.get(name) returns the first layer with that name.
            if (!slot.found && std::string(name) == slot.name)
            {
                slot.found = true;
                if (!ParseObjectLayer(*group, mapHeightPx, path, *slot.layer))
                {
                    return false;
                }
                break;
            }
        }
    }

    bool ok = true;
    for (const Slot& slot : slots)
    {
        if (!slot.found)
        {
            AETHER_LOG(LogDemux, Error, "{}: missing object layer '{}'.", path, slot.name);
            ok = false;
        }
    }
    return ok;
}

// The walls: tiles with collision=solid in maps/tiles.tsx (the original "blocks" layer).
constexpr const char* kCollisionLayerName = "collision";

int CountSolidTiles(const aether::tilemap::TileLayer& layer)
{
    int count = 0;
    for (int y = 0; y < layer.GetMapHeightInTiles(); ++y)
    {
        for (int x = 0; x < layer.GetMapWidthInTiles(); ++x)
        {
            if (layer.GetTileCollisionBehaviour(std::size_t(x), std::size_t(y)).GetType() == aether::tilemap::TileCollisionBehaviourType::Solid)
            {
                ++count;
            }
        }
    }
    return count;
}

std::unique_ptr<RoomMap> LoadRoom(const std::string& path, const std::string& id)
{
    Tmx::Map tmx;
    tmx.ParseFile(path);
    if (tmx.HasError())
    {
        AETHER_LOG(LogDemux, Error, "{}: [{}] {}", path, int(tmx.GetErrorCode()), tmx.GetErrorText());
        return nullptr;
    }

    auto room = std::make_unique<RoomMap>();
    room->id = id;
    room->path = path;
    room->widthInTiles = tmx.GetWidth();
    room->heightInTiles = tmx.GetHeight();

    if (tmx.GetTileWidth() != config::kTileSizePx || tmx.GetTileHeight() != config::kTileSizePx)
    {
        AETHER_LOG(LogDemux, Error, "{}: tiles are {}x{} px, the game expects {} px.",
            path, tmx.GetTileWidth(), tmx.GetTileHeight(), config::kTileSizePx);
        return nullptr;
    }

    if (!ParseRoomInfo(tmx.GetProperties(), id, path, room->info))
    {
        return nullptr;
    }

    // The original never checked this; the map size and the troidgen size must agree for doors
    // and room transitions to line up.
    const float expectedWidth = room->info.size.x * config::kBlockX;
    const float expectedHeight = room->info.size.y * config::kBlockY;
    if (float(room->widthInTiles) != expectedWidth || float(room->heightInTiles) != expectedHeight)
    {
        AETHER_LOG(LogDemux, Warning, "{}: map is {}x{} tiles but its size property asks for {}x{}.",
            path, room->widthInTiles, room->heightInTiles, expectedWidth, expectedHeight);
    }

    room->tilemap = aether::tilemap::BuildMap(tmx);
    if (room->tilemap == nullptr)
    {
        AETHER_LOG(LogDemux, Error, "{}: could not build the tilemap.", path);
        return nullptr;
    }

    room->collisionLayer = room->tilemap->GetTileLayer(kCollisionLayerName);
    if (room->collisionLayer == nullptr)
    {
        AETHER_LOG(LogDemux, Error, "{}: missing tile layer '{}'.", path, kCollisionLayerName);
        return nullptr;
    }
    if (CountSolidTiles(*room->collisionLayer) == 0)
    {
        // Most likely the tileset lost its "collision" tile properties: the room would have no walls.
        AETHER_LOG(LogDemux, Error, "{}: tile layer '{}' has no solid tiles; check the collision properties in its tileset.",
            path, kCollisionLayerName);
        return nullptr;
    }

    // LibGDX flipped object y against the map height in pixels (int, used as float).
    const float mapHeightPx = float(room->HeightPx());
    if (!LoadGeometry(path, mapHeightPx, room->geometry))
    {
        return nullptr;
    }

    return room;
}

}

int RoomMap::WidthPx() const
{
    return widthInTiles * config::kTileSizePx;
}

int RoomMap::HeightPx() const
{
    return heightInTiles * config::kTileSizePx;
}

bool RoomCatalog::Load(const std::string& folder)
{
    if (!m_rooms.empty())
    {
        AETHER_LOG(LogDemux, Error, "RoomCatalog::Load called twice.");
        return false;
    }

    std::vector<std::pair<std::string, std::string>> files; // (id, path)
    std::error_code error;
    for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
    {
        const std::filesystem::path& file = it->path();
        if (it->is_regular_file(error) && file.extension() == ".tmx")
        {
            files.emplace_back(file.stem().string(), file.generic_string());
        }
    }
    if (error)
    {
        AETHER_LOG(LogDemux, Error, "Can not read room maps from '{}': {}", folder, error.message());
        return false;
    }
    if (files.empty())
    {
        AETHER_LOG(LogDemux, Error, "No room maps (.tmx) in '{}'.", folder);
        return false;
    }

    std::sort(files.begin(), files.end());

    bool ok = true;
    for (const auto& [id, path] : files)
    {
        std::unique_ptr<RoomMap> room = LoadRoom(path, id);
        if (room == nullptr)
        {
            ok = false;
            continue;
        }
        m_rooms.push_back(std::move(room));
    }

    if (!ok)
    {
        m_rooms.clear();
    }
    return ok;
}

std::size_t RoomCatalog::Size() const
{
    return m_rooms.size();
}

const RoomMap& RoomCatalog::At(std::size_t index) const
{
    return *m_rooms.at(index);
}

const RoomMap* RoomCatalog::Find(const std::string& id) const
{
    for (const auto& room : m_rooms)
    {
        if (room->id == id)
        {
            return room.get();
        }
    }
    return nullptr;
}

const RoomMap* RoomCatalog::Find(const troidgen::RoomInfo* info) const
{
    for (const auto& room : m_rooms)
    {
        if (&room->info == info)
        {
            return room.get();
        }
    }
    return nullptr;
}

std::vector<const troidgen::RoomInfo*> RoomCatalog::GetRoomInfos() const
{
    std::vector<const troidgen::RoomInfo*> infos;
    infos.reserve(m_rooms.size());
    for (const auto& room : m_rooms)
    {
        infos.push_back(&room->info);
    }
    return infos;
}

}
