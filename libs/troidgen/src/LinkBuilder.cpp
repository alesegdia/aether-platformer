#include "troidgen/LinkBuilder.h"

#include "troidgen/Random.h"
#include "troidgen/Room.h"

#include <cstddef>

namespace troidgen {

void LinkBuilder::Generate(const std::vector<Room*>& rooms, Random& rng) const
{
    for (Room* r1 : rooms)
    {
        for (Room* r2 : r1->neighbours)
        {
            if (r1 != r2 && r1->IsTouching(*r2) && !r1->DirectlyConnectedWith(r2))
            {
                std::vector<LinkPair> possibleLinks = r1->GetPossibleConnections(*r2);
                if (!possibleLinks.empty())
                {
                    const int32_t pick = rng.NextInt(0, static_cast<int32_t>(possibleLinks.size()) - 1);
                    possibleLinks[static_cast<std::size_t>(pick)].Connect();
                }
            }
        }
    }
}

}
