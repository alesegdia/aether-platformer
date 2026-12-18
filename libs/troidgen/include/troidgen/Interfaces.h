#pragma once

#include <vector>

namespace troidgen {

class Random;
class Room;
class RoomPool;

/// Supplies the rooms of one layout attempt.
class IRoomProvider
{
public:
    virtual ~IRoomProvider() = default;

    /// Rooms to place in this attempt. Rooms the provider makes are created in pool; it may also
    /// return rooms it owns. numRooms is a hint some providers ignore.
    virtual std::vector<Room*> ProvideList(int numRooms, RoomPool& pool, Random& rng) = 0;

    /// Called with the group kept after each attempt.
    virtual void NotifySelected(const std::vector<Room*>& rooms) = 0;

    virtual bool IsOk() const = 0;
};

/// Decides whether a generated group is good enough to stop.
class IRoomGroupValidator
{
public:
    virtual ~IRoomGroupValidator() = default;

    virtual bool Validate(const std::vector<Room*>& group) = 0;
};

/// Decides whether a single room takes part (GroupExtractor).
class IRoomValidator
{
public:
    virtual ~IRoomValidator() = default;

    virtual bool Validate(const Room& room) = 0;
};

/// Picks one group out of several.
class IRoomGroupFilter
{
public:
    virtual ~IRoomGroupFilter() = default;

    virtual std::vector<Room*> Filter(const std::vector<std::vector<Room*>>& groups) = 0;
};

}
