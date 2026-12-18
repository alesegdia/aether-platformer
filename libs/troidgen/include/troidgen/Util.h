#pragma once

#include "troidgen/Random.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace troidgen {

class Rect;
class Room;

/// Util.shuffle: for every element, swaps two random positions. Biased (not Fisher-Yates), kept
/// as is because it decides which rooms and pickups go where. Draws 2 * size numbers.
template <typename T>
void Shuffle(std::vector<T>& list, Random& rng)
{
    const auto count = static_cast<int32_t>(list.size());
    for (int32_t i = 0; i < count; ++i)
    {
        const int32_t i1 = rng.NextInt(count);
        const int32_t i2 = rng.NextInt(count);

        T tmp = list[static_cast<std::size_t>(i1)];
        list[static_cast<std::size_t>(i1)] = list[static_cast<std::size_t>(i2)];
        list[static_cast<std::size_t>(i2)] = tmp;
    }
}

/// MiscRoomUtils.RandomPlaceInRange: puts every room at a random whole-block position inside
/// enclosing (bounds truncated toward zero, both ends inclusive; x drawn before y).
void RandomPlaceInRange(const std::vector<Room*>& rooms, const Rect& enclosing, Random& rng);

}
