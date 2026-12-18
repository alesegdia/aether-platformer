#pragma once

#include "troidgen/Interfaces.h"

#include <unordered_map>
#include <utility>
#include <vector>

namespace troidgen {

class Room;
struct RoomInfo;

/// Places exactly RoomInfo::neededRooms copies of every added template. The first attempt
/// provides all copies; later attempts provide only the copies missing from the last selected
/// group (which counts every room in it, fixed rooms included), and IsOk() turns true on the
/// attempt that finds nothing missing (so it lags one attempt, as in the original).
///
/// Templates are walked in the order they were first added. The original kept them in a
/// Hashtable keyed by object identity, so its order changed from run to run.
class ExactRoomProvider : public IRoomProvider
{
public:
    /// Adds room.rinfo. Throws std::invalid_argument if the room has no template.
    void Add(const Room& room);
    void Add(const RoomInfo& info);
    void AddAll(const std::vector<Room*>& rooms);

    std::vector<Room*> ProvideList(int numRooms, RoomPool& pool, Random& rng) override;
    void NotifySelected(const std::vector<Room*>& rooms) override;
    bool IsOk() const override;

    /// Sum of neededRooms over every Add call (a template added twice counts twice).
    int TotalNeeded() const;

private:
    /// One entry per Add call. Only shuffled, which consumes random numbers like the original.
    std::vector<const RoomInfo*> m_availableGeom;
    std::vector<std::pair<const RoomInfo*, int>> m_neededRooms;
    std::unordered_map<const RoomInfo*, int> m_lastCount;
    bool m_hasLastCount = false;
    bool m_isOk = false;
    int m_totalNeeded = 0;
};

/// Picks numRooms rooms at random (with repetition) from the added ones. Returns the added rooms
/// themselves, so the caller keeps them alive; LayoutBuilder places copies of them.
class ManualRoomProvider : public IRoomProvider
{
public:
    void Add(Room& room);
    void AddAll(const std::vector<Room*>& rooms);

    std::vector<Room*> ProvideList(int numRooms, RoomPool& pool, Random& rng) override;
    void NotifySelected(const std::vector<Room*>& rooms) override;
    bool IsOk() const override;

private:
    std::vector<Room*> m_availableGeom;
};

/// numRooms rooms of random size, width and height in [min, max] blocks, links on every side.
class RandomRoomProvider : public IRoomProvider
{
public:
    RandomRoomProvider(int min, int max);

    Room& CreateRandomRoom(RoomPool& pool, Random& rng) const;

    std::vector<Room*> ProvideList(int numRooms, RoomPool& pool, Random& rng) override;
    void NotifySelected(const std::vector<Room*>& rooms) override;
    bool IsOk() const override;

private:
    int m_min;
    int m_max;
};

}
