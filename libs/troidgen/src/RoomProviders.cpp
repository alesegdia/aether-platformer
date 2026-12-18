#include "troidgen/RoomProviders.h"

#include "troidgen/Room.h"
#include "troidgen/Util.h"

#include <stdexcept>

namespace troidgen {

// ------------------------------------------------------------------------------------------------
// ExactRoomProvider

void ExactRoomProvider::Add(const Room& room)
{
    if (room.rinfo == nullptr)
    {
        throw std::invalid_argument("ExactRoomProvider::Add: room has no RoomInfo");
    }
    Add(*room.rinfo);
}

void ExactRoomProvider::Add(const RoomInfo& info)
{
    m_availableGeom.push_back(&info);
    m_totalNeeded += info.neededRooms;
    for (const auto& entry : m_neededRooms)
    {
        if (entry.first == &info)
        {
            return;
        }
    }
    m_neededRooms.emplace_back(&info, info.neededRooms);
}

void ExactRoomProvider::AddAll(const std::vector<Room*>& rooms)
{
    for (const Room* room : rooms)
    {
        Add(*room);
    }
}

std::vector<Room*> ExactRoomProvider::ProvideList(int /*numRooms*/, RoomPool& pool, Random& rng)
{
    // The original shuffles a copy of the added rooms and never uses it. Kept for the random
    // numbers it consumes.
    std::vector<const RoomInfo*> feasibleRooms = m_availableGeom;
    Shuffle(feasibleRooms, rng);

    std::vector<Room*> result;

    if (m_hasLastCount)
    {
        m_isOk = true;
        for (const auto& [info, needed] : m_neededRooms)
        {
            int present = 0;
            const auto it = m_lastCount.find(info);
            if (it != m_lastCount.end())
            {
                present = it->second;
            }

            const int diff = needed - present;
            for (int i = 0; i < diff; ++i)
            {
                m_isOk = false;
                result.push_back(&pool.Create(*info));
            }
        }
    }
    else
    {
        for (const auto& [info, needed] : m_neededRooms)
        {
            for (int i = 0; i < needed; ++i)
            {
                result.push_back(&pool.Create(*info));
            }
        }
    }

    Shuffle(result, rng);
    return result;
}

void ExactRoomProvider::NotifySelected(const std::vector<Room*>& rooms)
{
    m_lastCount.clear();
    m_hasLastCount = true;
    for (const Room* room : rooms)
    {
        ++m_lastCount[room->rinfo];
    }
}

bool ExactRoomProvider::IsOk() const
{
    return m_isOk;
}

int ExactRoomProvider::TotalNeeded() const
{
    return m_totalNeeded;
}

// ------------------------------------------------------------------------------------------------
// ManualRoomProvider

void ManualRoomProvider::Add(Room& room)
{
    m_availableGeom.push_back(&room);
}

void ManualRoomProvider::AddAll(const std::vector<Room*>& rooms)
{
    for (Room* room : rooms)
    {
        Add(*room);
    }
}

std::vector<Room*> ManualRoomProvider::ProvideList(int numRooms, RoomPool& /*pool*/, Random& rng)
{
    std::vector<Room*> feasibleRooms = m_availableGeom;
    Shuffle(feasibleRooms, rng);

    std::vector<Room*> result;
    for (int i = 0; i < numRooms; ++i)
    {
        // Throws (bound 0) when no room was added, like the original.
        const int max = static_cast<int>(feasibleRooms.size()) - 1;
        result.push_back(feasibleRooms[static_cast<std::size_t>(rng.NextInt(0, max))]);
    }
    return result;
}

void ManualRoomProvider::NotifySelected(const std::vector<Room*>& /*rooms*/)
{
}

bool ManualRoomProvider::IsOk() const
{
    return false;
}

// ------------------------------------------------------------------------------------------------
// RandomRoomProvider

RandomRoomProvider::RandomRoomProvider(int min, int max)
    : m_min(min)
    , m_max(max)
{
}

Room& RandomRoomProvider::CreateRandomRoom(RoomPool& pool, Random& rng) const
{
    const int32_t width = rng.NextInt(m_min, m_max);
    const int32_t height = rng.NextInt(m_min, m_max);
    return pool.Create(static_cast<float>(width), static_cast<float>(height), static_cast<const RestrictionSet*>(nullptr));
}

std::vector<Room*> RandomRoomProvider::ProvideList(int numRooms, RoomPool& pool, Random& rng)
{
    std::vector<Room*> result;
    for (int i = 0; i < numRooms; ++i)
    {
        result.push_back(&CreateRandomRoom(pool, rng));
    }
    return result;
}

void RandomRoomProvider::NotifySelected(const std::vector<Room*>& /*rooms*/)
{
}

bool RandomRoomProvider::IsOk() const
{
    return false;
}

}
