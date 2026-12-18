#include "troidgen/GraphBuilder.h"

#include "troidgen/Room.h"

#include <algorithm>
#include <limits>

namespace troidgen {

namespace {

int IndexOf(const std::vector<Room*>& rooms, const Room* room)
{
    const auto it = std::find(rooms.begin(), rooms.end(), room);
    return it == rooms.end() ? -1 : static_cast<int>(it - rooms.begin());
}

}

UpperMatrix2D<float> GraphBuilder::Build(const std::vector<Room*>& rooms) const
{
    const int count = static_cast<int>(rooms.size());
    UpperMatrix2D<float> distances(count, count, std::numeric_limits<float>::max());
    for (Room* outer : rooms)
    {
        for (Room* inner : rooms)
        {
            if (outer != inner && outer->IsTouching(*inner))
            {
                outer->neighbours.push_back(inner);
                distances.Set(IndexOf(rooms, outer), IndexOf(rooms, inner), outer->position.Distance(inner->position));
            }
        }
    }
    return distances;
}

}
