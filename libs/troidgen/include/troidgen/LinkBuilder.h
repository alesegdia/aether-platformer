#pragma once

#include <vector>

namespace troidgen {

class Random;
class Room;

/// Creates the doors: for every room and each of its neighbours (GraphBuilder) not yet directly
/// connected to it, connects one random pair of links that can connect. A link already connected
/// elsewhere can be taken again, leaving its old partner pointing at it (original behaviour).
/// Does nothing for rooms without neighbours.
class LinkBuilder
{
public:
    void Generate(const std::vector<Room*>& rooms, Random& rng) const;
};

}
