#include "demux/debug/RoomDebugDraw.h"

#include "demux/assets/RoomCatalog.h"
#include "demux/core/GameConfig.h"
#include "demux/physics/CollisionLayers.h"
#include "demux/physics/RoomCollision.h"

#include <aether/aether.h>
#include <aether/math/AABB.h>
#include <aether/render/IInstantRenderer.h>

#include <cstddef>
#include <vector>

namespace Demux {

namespace {

void DrawRect(aether::render::IInstantRenderer& renderer, const RoomRect& rect, const glm::fvec3& color)
{
    // A flat box at the overlay depth; a zero width or height draws as a line.
    const float z = config::kDebugOverlayZ;
    renderer.DrawAABB(aether::math::AABB({ rect.x, rect.y, z }, { rect.x + rect.w, rect.y + rect.h, z }), color, -1.f);
}

void DrawPath(aether::render::IInstantRenderer& renderer, const std::vector<RoomPoint>& points, bool closed, const glm::fvec3& color)
{
    const float z = config::kDebugOverlayZ;
    for (std::size_t i = 1; i < points.size(); ++i)
    {
        renderer.DrawLine({ points[i - 1].x, points[i - 1].y, z }, { points[i].x, points[i].y, z }, color);
    }
    if (closed && points.size() > 2)
    {
        renderer.DrawLine({ points.back().x, points.back().y, z }, { points.front().x, points.front().y, z }, color);
    }
}

void DrawLayer(aether::render::IInstantRenderer& renderer, const RoomObjectLayer& layer, const glm::fvec3& color)
{
    for (const RoomRect& rect : layer.rects)
    {
        DrawRect(renderer, rect, color);
    }
    for (const RoomRect& ellipse : layer.ellipses)
    {
        DrawRect(renderer, ellipse, color);
    }
    for (const auto& polyline : layer.polylines)
    {
        DrawPath(renderer, polyline, false, color);
    }
    for (const auto& polygon : layer.polygons)
    {
        DrawPath(renderer, polygon, true, color);
    }
}

}

void DrawRoomGeometry(const RoomGeometry& geometry)
{
    aether::render::IInstantRenderer* renderer = aether::GEngine->GetInstantRenderer();
    if (renderer == nullptr)
    {
        return;
    }

    DrawLayer(*renderer, geometry.enemyLimits, { 1.f, 0.3f, 0.3f });
    DrawLayer(*renderer, geometry.enemySpawns, { 1.f, 0.9f, 0.2f });
    DrawLayer(*renderer, geometry.abilityPickups, { 0.3f, 0.9f, 1.f });
    DrawLayer(*renderer, geometry.pickups, { 1.f, 0.3f, 1.f });
}

void DrawSolidCells(const RoomCollisionQuery& query)
{
    aether::render::IInstantRenderer* renderer = aether::GEngine->GetInstantRenderer();
    if (renderer == nullptr)
    {
        return;
    }

    const int width = query.GetMapWidthInTiles();
    const int height = query.GetMapHeightInTiles();
    const int tileWidth = query.GetTileWidth();
    const int tileHeight = query.GetTileHeight();

    // Greedy merge: a horizontal run of solid cells, grown upwards while the rows above have the
    // same run. Each cell is covered once.
    std::vector<bool> covered(std::size_t(width) * std::size_t(height), false);
    auto index = [width](int x, int y) { return std::size_t(y) * std::size_t(width) + std::size_t(x); };
    auto isFree = [&](int x, int y) { return !covered[index(x, y)] && query.IsSolid(x, y); };

    const glm::fvec3 color{ 0.5f, 0.9f, 0.5f };
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            if (!isFree(x, y))
            {
                continue;
            }

            int runEnd = x + 1;
            while (runEnd < width && isFree(runEnd, y))
            {
                ++runEnd;
            }

            int top = y + 1;
            for (; top < height; ++top)
            {
                bool fullRow = true;
                for (int cx = x; cx < runEnd && fullRow; ++cx)
                {
                    fullRow = isFree(cx, top);
                }
                if (!fullRow)
                {
                    break;
                }
            }

            for (int cy = y; cy < top; ++cy)
            {
                for (int cx = x; cx < runEnd; ++cx)
                {
                    covered[index(cx, cy)] = true;
                }
            }

            const RoomRect rect{ float(x * tileWidth), float(y * tileHeight), float((runEnd - x) * tileWidth), float((top - y) * tileHeight) };
            DrawRect(*renderer, rect, color);
            x = runEnd - 1;
        }
    }
}

void DrawSolidRect(const rzml::Recti& rect)
{
    aether::render::IInstantRenderer* renderer = aether::GEngine->GetInstantRenderer();
    if (renderer == nullptr)
    {
        return;
    }

    DrawRect(*renderer, { float(rect.GetX()), float(rect.GetY()), float(rect.GetW()), float(rect.GetH()) }, { 1.f, 1.f, 1.f });
}

void DrawTriggerBox(float x, float y, float w, float h, uint32_t category)
{
    aether::render::IInstantRenderer* renderer = aether::GEngine->GetInstantRenderer();
    if (renderer == nullptr)
    {
        return;
    }

    glm::fvec3 color{ 0.6f, 0.6f, 0.6f };
    if (category == collision_layers::kCategoryPlayerLogic)
    {
        color = { 0.3f, 0.5f, 1.f };
    }
    else if (category == collision_layers::kCategoryLink)
    {
        color = { 1.f, 0.6f, 0.1f };
    }
    DrawRect(*renderer, { x, y, w, h }, color);
}

}
