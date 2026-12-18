#pragma once

#include <unordered_set>
#include <vector>

namespace troidgen {

class IRoomValidator;
class Room;

/// Splits rooms into connected groups: two rooms are connected when they touch, do not overlap
/// and have a pair of links that can connect (links are not connected here).
class GroupExtractor
{
public:
    /// Groups in room order, each starting at its first room and growing depth-first. With a
    /// validator, rooms it rejects are left out of every group and do not connect others.
    /// Throws GenerationError if a room is listed twice (the original loops forever).
    std::vector<std::vector<Room*>> Solve(const std::vector<Room*>& rooms, IRoomValidator* validator = nullptr) const;

private:
    void CollectConnected(const std::vector<Room*>& rooms, std::unordered_set<const Room*>& assigned,
        std::vector<Room*>& currentGroup, const Room& room, IRoomValidator* validator) const;
};

}
