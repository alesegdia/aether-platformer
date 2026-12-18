#include "troidgen/OverlapSolver.h"

#include "troidgen/FloatMath.h"
#include "troidgen/GenerationError.h"
#include "troidgen/Random.h"
#include "troidgen/Room.h"

#include <cmath>
#include <cstddef>
#include <string>

namespace troidgen {

float OverlapSolverConfig::EnclosingLeft() const
{
    return enclosingRect.position.x * static_cast<float>(resolution);
}

float OverlapSolverConfig::EnclosingRight() const
{
    return (enclosingRect.position.x + enclosingRect.size.x) * static_cast<float>(resolution);
}

float OverlapSolverConfig::EnclosingTop() const
{
    return enclosingRect.position.y * static_cast<float>(resolution);
}

float OverlapSolverConfig::EnclosingBottom() const
{
    return (enclosingRect.position.y + enclosingRect.size.y) * static_cast<float>(resolution);
}

namespace {

float NonZeroRnd(int32_t min, int32_t max, Random& rng)
{
    int32_t rnd = 0;
    while (rnd == 0)
    {
        rnd = rng.NextInt(min, max);
    }
    return static_cast<float>(rnd);
}

void Repulse(Rect& r1, Vec2 push, float separationParameter)
{
    // The original also computes max(1, push.mod()) here and never uses it.
    push.Nor();
    push.Scale(separationParameter / fmath::Max(push.Mod(), 1.f));

    if (std::fabs(push.x) < 1.f)
    {
        push.x = fmath::Signum(push.x);
    }

    if (std::fabs(push.y) < 1.f)
    {
        push.y = fmath::Signum(push.y);
    }

    r1.position.x += push.x;
    r1.position.y += push.y;
}

}

std::vector<Room*> OverlapSolver::Solve(const OverlapSolverConfig& config, const std::vector<Room*>& testRects,
    const std::vector<Room*>* fixedRooms, RoomPool& pool, Random& rng) const
{
    const auto resolution = static_cast<float>(config.resolution);

    std::vector<Room*> rects;
    rects.reserve(testRects.size() + (fixedRooms != nullptr ? fixedRooms->size() : 0));
    for (const Room* room : testRects)
    {
        Room& clone = pool.Clone(*room);
        rects.push_back(&clone);
        clone.position.x *= resolution;
        clone.position.y *= resolution;
        clone.size.x *= resolution;
        clone.size.y *= resolution;
    }

    // The clones are new rooms, so "r1 is in the fixed list" is exactly "r1 comes after the clones".
    const std::size_t cloneCount = rects.size();
    if (fixedRooms != nullptr)
    {
        rects.insert(rects.end(), fixedRooms->begin(), fixedRooms->end());
    }

    int passes = 0;
    bool overlap = true;
    while (overlap)
    {
        if (passes >= config.maxPasses)
        {
            throw GenerationError("OverlapSolver: rooms still overlap after " + std::to_string(passes)
                + " passes (maxPasses)");
        }
        ++passes;

        overlap = false;
        for (std::size_t i = 0; i < cloneCount; ++i)
        {
            Room* r1 = rects[i];

            Vec2 push(0.f, 0.f);
            bool thisOverlap = false;

            // Sum of the centroid offsets from every room r1 overlaps.
            for (const Room* r2 : rects)
            {
                if (r1 != r2 && r1->CollideWith(*r2))
                {
                    overlap = true;
                    thisOverlap = true;
                    const Vec2 normal = r1->Centroid().Sub(r2->Centroid());
                    push.x += normal.x;
                    push.y += normal.y;
                }
            }

            if (!thisOverlap)
            {
                continue;
            }

            float separation = config.separationParameter;
            if (config.enableTweakNearSeparation)
            {
                separation = config.separationParameter * (r1->size.x + r1->size.y);
            }

            if (push.x != 0.f || push.y != 0.f)
            {
                if (config.enableRandomDisplacement)
                {
                    push.x += rng.NextFloat() / 5.f;
                    push.y += rng.NextFloat() / 5.f;
                }
                Repulse(*r1, push, separation);
            }
            else if (config.enableRandomPushIfZero)
            {
                const float px = NonZeroRnd(-1, 1, rng);
                const float py = NonZeroRnd(-1, 1, rng);
                Repulse(*r1, Vec2(px, py), separation);
            }

            if (r1->position.x < config.EnclosingLeft())
            {
                r1->position.x = config.EnclosingLeft();
            }
            if (r1->position.x + r1->size.x > config.EnclosingRight())
            {
                r1->position.x = config.EnclosingRight();
            }
            if (r1->position.y < config.EnclosingTop())
            {
                r1->position.y = config.EnclosingTop();
            }
            if (r1->position.y + r1->size.y > config.EnclosingBottom())
            {
                r1->position.y = config.EnclosingBottom();
            }

            if (config.earlyBreak)
            {
                break;
            }
        }
    }

    for (Room* room : rects)
    {
        room->position.x = static_cast<float>(fmath::Round(room->position.x / resolution));
        room->position.y = static_cast<float>(fmath::Round(room->position.y / resolution));
        room->size.x /= resolution;
        room->size.y /= resolution;
    }

    return rects;
}

}
