#include "troidgen/GroupExtractor.h"

#include "troidgen/GenerationError.h"
#include "troidgen/Interfaces.h"
#include "troidgen/Room.h"

#include <cstddef>
#include <utility>

namespace troidgen {

std::vector<std::vector<Room*>> GroupExtractor::Solve(const std::vector<Room*>& rooms, IRoomValidator* validator) const
{
    std::vector<std::vector<Room*>> groups;
    std::unordered_set<const Room*> assigned;

    while (assigned.size() < rooms.size())
    {
        const std::size_t assignedBefore = assigned.size();

        // One group per room not yet reached from an earlier one.
        for (Room* outerRoom : rooms)
        {
            if (assigned.count(outerRoom) != 0)
            {
                continue;
            }

            if (validator == nullptr || validator->Validate(*outerRoom))
            {
                std::vector<Room*> currentGroup;
                currentGroup.push_back(outerRoom);
                assigned.insert(outerRoom);

                CollectConnected(rooms, assigned, currentGroup, *outerRoom, validator);

                groups.push_back(std::move(currentGroup));
            }

            if (validator != nullptr && !validator->Validate(*outerRoom) && assigned.count(outerRoom) == 0)
            {
                assigned.insert(outerRoom);
            }
        }

        // A pass assigns every distinct room, so only duplicates keep the count short, and the
        // original would spin forever on them.
        if (assigned.size() == assignedBefore)
        {
            throw GenerationError("GroupExtractor: a room is listed more than once");
        }
    }

    return groups;
}

void GroupExtractor::CollectConnected(const std::vector<Room*>& rooms, std::unordered_set<const Room*>& assigned,
    std::vector<Room*>& currentGroup, const Room& room, IRoomValidator* validator) const
{
    for (Room* innerRoom : rooms)
    {
        if (validator == nullptr || validator->Validate(*innerRoom))
        {
            if (&room != innerRoom && assigned.count(innerRoom) == 0 && room.IsTouching(*innerRoom)
                && room.HasPossibleConnection(*innerRoom) && !innerRoom->CollideWith(room))
            {
                currentGroup.push_back(innerRoom);
                assigned.insert(innerRoom);

                CollectConnected(rooms, assigned, currentGroup, *innerRoom, validator);
            }
        }

        if (validator != nullptr && !validator->Validate(*innerRoom) && assigned.count(innerRoom) == 0)
        {
            assigned.insert(innerRoom);
        }
    }
}

}
