#include "troidgen/Room.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>

namespace troidgen {

namespace {

std::vector<std::string> Split(const std::string& s, char separator)
{
    std::vector<std::string> parts;
    std::string current;
    for (const char c : s)
    {
        if (c == separator)
        {
            parts.push_back(current);
            current.clear();
        }
        else
        {
            current += c;
        }
    }
    parts.push_back(current);
    return parts;
}

int ParseInt(const std::string& s)
{
    std::size_t consumed = 0;
    const int value = std::stoi(s, &consumed);
    if (consumed != s.size())
    {
        throw std::invalid_argument("troidgen: not an integer: '" + s + "'");
    }
    return value;
}

float ParseFloat(const std::string& s)
{
    std::size_t consumed = 0;
    const float value = std::stof(s, &consumed);
    if (consumed != s.size())
    {
        throw std::invalid_argument("troidgen: not a number: '" + s + "'");
    }
    return value;
}

}

Direction DirectionFromChar(char c)
{
    switch (c)
    {
    case 'T':
        return Direction::Top;
    case 'B':
        return Direction::Down;
    case 'L':
        return Direction::Left;
    case 'R':
        return Direction::Right;
    default:
        return Direction::NoDir;
    }
}

Direction OppositeDirection(Direction direction)
{
    switch (direction)
    {
    case Direction::Top:
        return Direction::Down;
    case Direction::Down:
        return Direction::Top;
    case Direction::Left:
        return Direction::Right;
    case Direction::Right:
        return Direction::Left;
    case Direction::NoDir:
        break;
    }
    return Direction::NoDir;
}

RoomType RoomTypeFromString(const std::string& s)
{
    if (s == "passage")
    {
        return RoomType::Passage;
    }
    if (s == "ability")
    {
        return RoomType::Ability;
    }
    return RoomType::Common;
}

Vec2 ParseRoomSize(const std::string& size)
{
    const std::vector<std::string> parts = Split(size, 'x');
    if (parts.size() < 2)
    {
        throw std::invalid_argument("troidgen: bad room size '" + size + "', expected WxH");
    }
    return Vec2(ParseFloat(parts[0]), ParseFloat(parts[1]));
}

std::vector<LinkInfo> ParseRoomLinks(const std::string& links)
{
    std::vector<LinkInfo> result;
    for (const std::string& entry : Split(links, ' '))
    {
        if (entry.empty())
        {
            continue;
        }
        const std::vector<std::string> parts = Split(entry, '-');
        if (parts.size() < 3)
        {
            throw std::invalid_argument("troidgen: bad link '" + entry + "', expected X-Y-SIDES");
        }
        const int xblock = ParseInt(parts[0]);
        const int yblock = ParseInt(parts[1]);
        for (const char side : parts[2])
        {
            if (side == 'T' || side == 'B' || side == 'L' || side == 'R')
            {
                LinkInfo info;
                info.relativeCoordinate.Set(static_cast<float>(xblock), static_cast<float>(yblock));
                info.direction = DirectionFromChar(side);
                result.push_back(info);
            }
        }
    }
    return result;
}

// ------------------------------------------------------------------------------------------------
// Link

Link::Link(float x, float y, Direction side, Room* owner)
    : relCoord(x, y)
    , direction(side)
    , ownerRoom(owner)
{
}

Link::Link(const Link& source, Room* owner)
    : relCoord(source.relCoord)
    , direction(source.direction)
    , ownerRoom(owner)
{
}

Vec2 Link::GetAbsCoords() const
{
    return Vec2(ownerRoom->position.x + relCoord.x, ownerRoom->position.y + relCoord.y);
}

void Link::Disconnect()
{
    if (connectedLink != nullptr)
    {
        connectedLink->connectedRoom = nullptr;
        connectedLink->connectedLink = nullptr;
    }
    connectedRoom = nullptr;
    connectedLink = nullptr;
}

Direction Link::GetOppositeDirection() const
{
    return OppositeDirection(direction);
}

void Link::ConnectTo(Link& other)
{
    connectedRoom = other.ownerRoom;
    connectedLink = &other;
    other.connectedRoom = ownerRoom;
    other.connectedLink = this;
}

bool Link::IsConnected() const
{
    return connectedRoom != nullptr && connectedLink != nullptr;
}

bool Link::CanConnect(const Link& other) const
{
    if (other.ownerRoom != ownerRoom && other.ownerRoom->IsTouching(*ownerRoom)
        && GetOppositeDirection() == other.direction)
    {
        const Vec2 myAbs = GetAbsCoords();
        const Vec2 otherAbs = other.GetAbsCoords();

        const float dx = myAbs.x - otherAbs.x;
        const float dy = myAbs.y - otherAbs.y;

        switch (direction)
        {
        case Direction::Top:
            return dx == 0.f && dy == -1.f;
        case Direction::Down:
            return dx == 0.f && dy == 1.f;
        case Direction::Left:
            return dx == 1.f && dy == 0.f;
        case Direction::Right:
            return dx == -1.f && dy == 0.f;
        case Direction::NoDir:
            return false;
        }
    }
    return false;
}

void LinkPair::Connect()
{
    lA->ConnectTo(*lB);
    lB->ConnectTo(*lA);
}

// ------------------------------------------------------------------------------------------------
// Room

Room::Room(const RoomInfo& info)
    : Rect(0.f, 0.f, info.size.x, info.size.y)
    , restrictionSet(&info.restriction)
    , rtype(info.rtype)
    , rinfo(&info)
{
    links.reserve(info.linkInfo.size());
    for (const LinkInfo& linkInfo : info.linkInfo)
    {
        links.emplace_back(linkInfo.relativeCoordinate.x, linkInfo.relativeCoordinate.y, linkInfo.direction, this);
    }
}

Room::Room(float width, float height, const RestrictionSet* restriction)
    : Rect(0.f, 0.f, width, height)
    , restrictionSet(restriction)
{
    ComputeAllLinks();
}

Room::Room(float x, float y, float width, float height)
    : Rect(x, y, width, height)
{
    ComputeAllLinks();
}

Room::Room(CloneTag, const Room& source)
    : Rect(source.position.x, source.position.y, source.size.x, source.size.y)
    , rinfo(source.rinfo)
{
    links.reserve(source.links.size());
    for (const Link& link : source.links)
    {
        links.emplace_back(link, this);
    }
}

void Room::ComputeAllLinks()
{
    links.clear();
    for (int x = 0; static_cast<float>(x) < size.x; ++x)
    {
        for (int y = 0; static_cast<float>(y) < size.y; ++y)
        {
            const float fx = static_cast<float>(x);
            const float fy = static_cast<float>(y);
            if (y == 0)
            {
                links.emplace_back(fx, fy, Direction::Down, this);
            }
            if (fy == size.y - 1.f)
            {
                links.emplace_back(fx, fy, Direction::Top, this);
            }
            if (x == 0)
            {
                links.emplace_back(fx, fy, Direction::Left, this);
            }
            if (fx == size.x - 1.f)
            {
                links.emplace_back(fx, fy, Direction::Right, this);
            }
        }
    }
}

std::vector<LinkPair> Room::GetPossibleConnections(Room& other)
{
    std::vector<LinkPair> pairs;
    for (Link& link : links)
    {
        for (Link& otherLink : other.links)
        {
            if (link.CanConnect(otherLink))
            {
                pairs.push_back(LinkPair { &link, &otherLink });
            }
        }
    }
    return pairs;
}

bool Room::HasPossibleConnection(const Room& other) const
{
    for (const Link& link : links)
    {
        for (const Link& otherLink : other.links)
        {
            if (link.CanConnect(otherLink))
            {
                return true;
            }
        }
    }
    return false;
}

std::vector<Link*> Room::LinksFacing(Direction direction)
{
    std::vector<Link*> facing;
    for (Link& link : links)
    {
        if (link.direction == direction)
        {
            facing.push_back(&link);
        }
    }
    return facing;
}

bool Room::HasLinkFacing(Direction direction) const
{
    return std::any_of(links.begin(), links.end(), [direction](const Link& link) { return link.direction == direction; });
}

bool Room::DirectlyConnectedWith(const Room* other) const
{
    return std::any_of(links.begin(), links.end(),
        [other](const Link& link) { return link.IsConnected() && link.connectedRoom == other; });
}

Vec2 Room::Centroid() const
{
    return Vec2(position.x + size.x / 2.f, position.y + size.y / 2.f);
}

// ------------------------------------------------------------------------------------------------
// RoomPool

Room& RoomPool::Clone(const Room& source)
{
    return Create(Room::CloneTag {}, source);
}

void RoomPool::Adopt(RoomPool& other)
{
    m_rooms.reserve(m_rooms.size() + other.m_rooms.size());
    for (std::unique_ptr<Room>& room : other.m_rooms)
    {
        m_rooms.push_back(std::move(room));
    }
    other.m_rooms.clear();
}

void RoomPool::RetainOnly(const std::vector<Room*>& keep)
{
    const std::unordered_set<const Room*> kept(keep.begin(), keep.end());
    m_rooms.erase(std::remove_if(m_rooms.begin(), m_rooms.end(),
                      [&kept](const std::unique_ptr<Room>& room) { return kept.count(room.get()) == 0; }),
        m_rooms.end());
}

void RoomPool::Clear()
{
    m_rooms.clear();
}

std::size_t RoomPool::Size() const
{
    return m_rooms.size();
}

}
