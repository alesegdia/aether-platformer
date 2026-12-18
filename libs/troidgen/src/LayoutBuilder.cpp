#include "troidgen/LayoutBuilder.h"

#include "troidgen/GenerationError.h"
#include "troidgen/GroupExtractor.h"
#include "troidgen/Interfaces.h"
#include "troidgen/LinkBuilder.h"
#include "troidgen/Room.h"
#include "troidgen/Util.h"

#include <string>
#include <unordered_set>

namespace troidgen {

namespace {

std::vector<Room*> Subtraction(const std::vector<Room*>& a, const std::unordered_set<const Room*>& b)
{
    std::vector<Room*> result;
    for (Room* room : a)
    {
        if (b.count(room) == 0)
        {
            result.push_back(room);
        }
    }
    return result;
}

const std::vector<Room*>& GetBestGroup(const std::vector<std::vector<Room*>>& groups)
{
    if (groups.empty())
    {
        // The original throws IndexOutOfBoundsException here.
        throw GenerationError("LayoutBuilder: no rooms to build a layout from");
    }

    const std::vector<Room*>* best = &groups.front();
    for (const std::vector<Room*>& group : groups)
    {
        if (group.size() > best->size())
        {
            best = &group;
        }
    }
    return *best;
}

}

std::vector<Room*> LayoutBuilder::Generate(const LayoutBuilderConfig& config, IRoomProvider& provider,
    IRoomGroupValidator& validator, RoomPool& pool, Random& rng) const
{
    return Generate(config, provider, validator, {}, pool, rng);
}

std::vector<Room*> LayoutBuilder::Generate(const LayoutBuilderConfig& config, IRoomProvider& provider,
    IRoomGroupValidator& validator, const std::vector<Room*>& fixedGroup, RoomPool& pool, Random& rng) const
{
    const std::unordered_set<const Room*> fixedSet(fixedGroup.begin(), fixedGroup.end());

    // Rooms made during this call: provided rooms and solver clones. After every attempt only the
    // ones in the current layout are kept.
    RoomPool scratch;

    const OverlapSolver solver {};
    const GroupExtractor extractor {};
    const LinkBuilder linkBuilder {};

    std::vector<Room*> outputLayout = fixedGroup;
    std::vector<Room*> checkGroup = Subtraction(outputLayout, fixedSet);

    int iterations = 0;
    while (!validator.Validate(checkGroup))
    {
        if (iterations >= config.maxIterations)
        {
            throw GenerationError("LayoutBuilder: layout not accepted after " + std::to_string(iterations)
                + " attempts (maxIterations)");
        }
        ++iterations;

        std::vector<Room*> testRects = provider.ProvideList(config.numRooms, scratch, rng);
        RandomPlaceInRange(testRects, config.spawnRect, rng);

        testRects = solver.Solve(config.osc, testRects, &outputLayout, scratch, rng);

        const std::vector<std::vector<Room*>> groups = extractor.Solve(testRects);

        // Rooms have no neighbours yet (GraphBuilder runs later), so this connects nothing; it is
        // kept because the original calls it.
        for (const std::vector<Room*>& group : groups)
        {
            linkBuilder.Generate(group, rng);
        }

        outputLayout = GetBestGroup(groups);
        provider.NotifySelected(outputLayout);

        scratch.RetainOnly(outputLayout);

        checkGroup = Subtraction(outputLayout, fixedSet);
    }

    pool.Adopt(scratch);
    return outputLayout;
}

}
