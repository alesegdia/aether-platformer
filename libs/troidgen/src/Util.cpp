#include "troidgen/Util.h"

#include "troidgen/FloatMath.h"
#include "troidgen/Room.h"

namespace troidgen {

void RandomPlaceInRange(const std::vector<Room*>& rooms, const Rect& enclosing, Random& rng)
{
    for (Room* room : rooms)
    {
        const int32_t x = rng.NextInt(fmath::FloatToInt(enclosing.position.x),
            fmath::FloatToInt(enclosing.position.x + enclosing.size.x));
        room->position.x = static_cast<float>(x);

        const int32_t y = rng.NextInt(fmath::FloatToInt(enclosing.position.y),
            fmath::FloatToInt(enclosing.position.y + enclosing.size.y));
        room->position.y = static_cast<float>(y);
    }
}

}
