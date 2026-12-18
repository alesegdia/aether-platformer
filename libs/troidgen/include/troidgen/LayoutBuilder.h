#pragma once

#include "troidgen/Geometry.h"
#include "troidgen/OverlapSolver.h"

#include <vector>

namespace troidgen {

class IRoomGroupValidator;
class IRoomProvider;
class Random;
class Room;
class RoomPool;

struct LayoutBuilderConfig
{
    /// Passed to IRoomProvider::ProvideList (ExactRoomProvider ignores it).
    int numRooms = 20;
    /// Not used by the algorithm (it was not in the original either); kept for parity.
    int numIterations = 5;
    /// New rooms start at random whole-block positions inside this rectangle.
    Rect spawnRect { -4.f, -4.f, 8.f, 8.f };
    OverlapSolverConfig osc;
    /// Port only: attempts before Generate gives up with GenerationError (the original loops
    /// until the validator passes).
    int maxIterations = 10000;
};

/// Grows a layout: each attempt places provided rooms at random around the spawn rectangle,
/// pushes them apart from each other and from the current layout, and keeps the biggest
/// connected group as the new layout, until the validator accepts the rooms added over
/// fixedGroup.
///
/// All random numbers come from rng, which is never reseeded (the original replaced its global
/// generator with an unseeded one on every call). The temporary rooms of each attempt live in a
/// scratch pool; the rooms of the returned layout that are not in fixedGroup are moved into pool.
class LayoutBuilder
{
public:
    std::vector<Room*> Generate(const LayoutBuilderConfig& config, IRoomProvider& provider,
        IRoomGroupValidator& validator, RoomPool& pool, Random& rng) const;

    /// fixedGroup rooms are obstacles that do not move; they stay in the layout only if they are
    /// part of the biggest group (the original drops them otherwise, and so does the port).
    /// Throws GenerationError when config.maxIterations attempts were not enough, when an attempt
    /// has no rooms at all, or when the overlap solver gives up.
    std::vector<Room*> Generate(const LayoutBuilderConfig& config, IRoomProvider& provider,
        IRoomGroupValidator& validator, const std::vector<Room*>& fixedGroup, RoomPool& pool, Random& rng) const;
};

}
