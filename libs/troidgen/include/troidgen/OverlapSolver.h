#pragma once

#include "troidgen/Geometry.h"

#include <vector>

namespace troidgen {

class Random;
class Room;
class RoomPool;

struct OverlapSolverConfig
{
    /// Push distance per pass (times the room's width + height when enableTweakNearSeparation).
    float separationParameter = 1.f;
    /// Rooms are scaled up by this while solving and scaled back (rounded) at the end.
    int resolution = 64;
    /// Adds [0, 0.2) to both push components, so the push is biased toward +x/+y.
    bool enableRandomDisplacement = true;
    /// Rooms with exactly opposed pushes move by a random (+-1, +-1).
    bool enableRandomPushIfZero = true;
    bool enableTweakNearSeparation = true;
    /// Rooms are kept inside this rectangle (in blocks). The original clamps the right and top
    /// edges by moving the room's *origin* to the bound, which can push a room outside and lock
    /// the solver in an endless loop; kept as is and bounded by maxPasses.
    Rect enclosingRect { -400.f, -400.f, 800.f, 800.f };
    /// Stop a pass after the first moved room.
    bool earlyBreak = false;
    /// Port only: passes before Solve gives up with GenerationError (the original loops forever).
    int maxPasses = 100000;

    float EnclosingLeft() const;
    float EnclosingRight() const;
    /// Lower y bound (named after the original, where it is called "top").
    float EnclosingTop() const;
    /// Upper y bound (named after the original, where it is called "bottom").
    float EnclosingBottom() const;
};

/// Pushes overlapping rooms apart.
class OverlapSolver
{
public:
    /// Clones testRects (in pool), scales the clones by the resolution and moves them until no
    /// room overlaps another; fixedRooms (may be null) take part as obstacles but do not move.
    /// Returns the clones followed by the fixed rooms, all rounded to whole blocks. Like the
    /// original, the fixed rooms are also divided by the resolution at the end although they were
    /// never scaled up, so they shrink when the resolution is not 1 (Demux uses 1).
    /// Throws GenerationError after config.maxPasses passes.
    std::vector<Room*> Solve(const OverlapSolverConfig& config, const std::vector<Room*>& testRects,
        const std::vector<Room*>* fixedRooms, RoomPool& pool, Random& rng) const;
};

}
