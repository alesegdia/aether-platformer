#include "troidgen/Validators.h"

#include "troidgen/Room.h"
#include "troidgen/RoomProviders.h"

#include <utility>

namespace troidgen {

ExactRoomProviderValidator::ExactRoomProviderValidator(const ExactRoomProvider& provider)
    : m_provider(provider)
{
}

bool ExactRoomProviderValidator::Validate(const std::vector<Room*>& /*group*/)
{
    return m_provider.IsOk();
}

MinSizeRoomGroupValidator::MinSizeRoomGroupValidator(int min)
    : m_min(min)
{
}

bool MinSizeRoomGroupValidator::Validate(const std::vector<Room*>& group)
{
    return static_cast<long long>(group.size()) > static_cast<long long>(m_min);
}

MinSpaceRoomGroupValidator::MinSpaceRoomGroupValidator(float min)
    : m_min(min)
{
}

bool MinSpaceRoomGroupValidator::Validate(const std::vector<Room*>& group)
{
    float area = 0.f;
    for (const Room* room : group)
    {
        const float roomArea = room->size.x * room->size.y;
        area += roomArea;
    }
    return area > m_min;
}

RoomRestrictionValidator::RoomRestrictionValidator(RestrictionSet restriction)
    : m_restriction(std::move(restriction))
{
}

bool RoomRestrictionValidator::Validate(const Room& room)
{
    return room.rinfo != nullptr && m_restriction == room.rinfo->restriction;
}

std::vector<Room*> BiggestGroupFilter::Filter(const std::vector<std::vector<Room*>>& groups)
{
    if (groups.empty())
    {
        return {};
    }

    const std::vector<Room*>* best = &groups.front();
    for (const std::vector<Room*>& group : groups)
    {
        if (group.size() > best->size())
        {
            best = &group;
        }
    }
    return *best;
}

}
