#pragma once

#include "troidgen/Geometry.h"
#include "troidgen/RestrictionSet.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Rooms, links and room templates (com.alesegdia.troidgen.room).
//
// Units are room blocks (one block is one screen-sized cell of a hand-made map), y-up. Rooms and
// links are compared by identity, as in the original, so they are handled through pointers and
// never copied: a Room lives in a RoomPool and keeps its address for its whole life.

namespace troidgen {

class Room;

/// Side of a room a link (door) is on. Top is +y.
enum class Direction
{
    Top,
    Down,
    Left,
    Right,
    NoDir,
};

/// Direction.getFromChar: 'T' Top, 'B' Down, 'L' Left, 'R' Right, anything else NoDir.
Direction DirectionFromChar(char c);

/// Top <-> Down, Left <-> Right, NoDir stays NoDir.
Direction OppositeDirection(Direction direction);

enum class RoomType
{
    Passage,
    Ability,
    Common,
};

/// RoomType.FromString: "common", "passage", "ability"; anything else is Common.
RoomType RoomTypeFromString(const std::string& s);

/// One door slot of a room template: a block of the room and the side the door is on.
struct LinkInfo
{
    Vec2 relativeCoordinate;
    Direction direction = Direction::NoDir;
};

/// Template a room is made from (one per hand-made map). Rooms keep a pointer to their template
/// and ExactRoomProvider counts rooms per template address, so templates must not move once
/// rooms exist: build the whole catalog first, then make rooms from it.
struct RoomInfo
{
    /// Size in blocks.
    Vec2 size;
    std::vector<LinkInfo> linkInfo;
    RestrictionSet restriction;
    std::optional<RoomType> rtype;
    RestrictionSet passageNextRestriction;
    int constraintSolved = 0;
    std::string id;
    /// How many copies ExactRoomProvider places.
    int neededRooms = 5;
};

/// Parses a "WxH" size map property ("2x1"). Throws std::invalid_argument on bad input.
Vec2 ParseRoomSize(const std::string& size);

/// Parses a "links" map property: space-separated "X-Y-SIDES" entries ("0-0-TLB 1-0-TRB"),
/// X/Y the block inside the room (y-up) and SIDES any of T, B, L, R. Gives one LinkInfo per side
/// letter, in the order written; other letters are skipped. Throws std::invalid_argument on a
/// malformed entry. Repeated spaces are skipped (the original would throw on them).
std::vector<LinkInfo> ParseRoomLinks(const std::string& links);

/// One door of a placed room.
class Link
{
public:
    Link(float x, float y, Direction side, Room* owner);

    /// Same block and side as source, for another owner, not connected (the original's Link(Link, Room)).
    Link(const Link& source, Room* owner);

    /// Block coordinate in the world: owner position + relCoord.
    Vec2 GetAbsCoords() const;

    /// Clears this link and the one it is connected to. No-op when not connected.
    void Disconnect();

    Direction GetOppositeDirection() const;

    /// Connects both ways. Overwrites any previous connection of either link without clearing the
    /// other end of it (as the original does).
    void ConnectTo(Link& other);

    bool IsConnected() const;

    /// True when other belongs to another room that touches this one, faces the opposite way and
    /// sits on the adjacent block.
    bool CanConnect(const Link& other) const;

    Vec2 relCoord;
    Direction direction = Direction::NoDir;
    Room* ownerRoom = nullptr;
    Room* connectedRoom = nullptr;
    Link* connectedLink = nullptr;
};

/// A pair of links that can be connected.
struct LinkPair
{
    Link* lA = nullptr;
    Link* lB = nullptr;

    void Connect();
};

/// A placed room. Non-copyable: rooms are compared by identity and links point back at them.
/// Create rooms through a RoomPool.
class Room : public Rect
{
public:
    struct CloneTag
    {
    };

    /// Room at (0, 0) from a template: its size, links, type and restriction set.
    explicit Room(const RoomInfo& info);

    /// Room at (0, 0) with a link on every outer side of every border block.
    Room(float width, float height, const RestrictionSet* restriction);

    /// Room with a link on every outer side of every border block.
    Room(float x, float y, float width, float height);

    /// The original's Room(Room): same position, size, links (unconnected) and template. Like the original
    /// it does not copy rtype, restrictionSet, neighbours or the visited/opened flags.
    Room(CloneTag, const Room& source);

    Room(const Room&) = delete;
    Room& operator=(const Room&) = delete;
    Room(Room&&) = delete;
    Room& operator=(Room&&) = delete;

    /// Every (link of this, link of other) pair that CanConnect, in link order.
    std::vector<LinkPair> GetPossibleConnections(Room& other);

    /// Same as !GetPossibleConnections(other).empty(), without building the list.
    bool HasPossibleConnection(const Room& other) const;

    std::vector<Link*> LinksFacing(Direction direction);

    bool HasLinkFacing(Direction direction) const;

    /// True when one of this room's links is connected to other.
    bool DirectlyConnectedWith(const Room* other) const;

    Vec2 Centroid() const;

    /// Built by the constructor and never resized afterwards, so Link pointers stay valid.
    std::vector<Link> links;
    const RestrictionSet* restrictionSet = nullptr;
    /// Filled by GraphBuilder.
    std::vector<Room*> neighbours;
    std::optional<RoomType> rtype;
    const RoomInfo* rinfo = nullptr;
    /// Game-side state, not used by the generator.
    bool isVisited = false;
    bool opened = true;

private:
    void ComputeAllLinks();
};

/// Owns rooms. Rooms keep their address until the pool destroys them.
class RoomPool
{
public:
    RoomPool() = default;
    RoomPool(const RoomPool&) = delete;
    RoomPool& operator=(const RoomPool&) = delete;
    RoomPool(RoomPool&&) = default;
    RoomPool& operator=(RoomPool&&) = default;

    /// Constructs a Room with any of its constructors.
    template <typename... Args>
    Room& Create(Args&&... args)
    {
        m_rooms.push_back(std::make_unique<Room>(std::forward<Args>(args)...));
        return *m_rooms.back();
    }

    Room& Clone(const Room& source);

    /// Moves every room of other into this pool. Addresses do not change.
    void Adopt(RoomPool& other);

    /// Destroys every room of this pool that is not in keep.
    void RetainOnly(const std::vector<Room*>& keep);

    void Clear();

    std::size_t Size() const;

private:
    std::vector<std::unique_ptr<Room>> m_rooms;
};

}
