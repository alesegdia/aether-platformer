#pragma once

#include "troidgen/Matrix2D.h"

#include <vector>

namespace troidgen {

class Room;

class GraphBuilder
{
public:
    /// Appends every touching room to each room's neighbours (without clearing them first, as
    /// the original) and returns the distance between the positions of touching rooms, indexed
    /// by room order, float max elsewhere. Both (i, j) and (j, i) are written with plain Set.
    UpperMatrix2D<float> Build(const std::vector<Room*>& rooms) const;
};

}
