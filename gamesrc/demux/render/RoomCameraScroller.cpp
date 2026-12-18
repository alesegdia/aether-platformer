#include "demux/render/RoomCameraScroller.h"

#include "demux/core/GameConfig.h"

namespace Demux {

namespace {

// The original's fields, from GameConfig. Map sizes are in tiles (2 per meter), so the view is
// doubled to compare it with them, while the clamps below work in meters.
constexpr float kViewWidthInTiles = config::kViewportWidth * 2;   // vw, 21
constexpr float kViewHeightInTiles = config::kViewportHeight * 2; // vh, 15.75
constexpr float kHalfViewWidth = config::kViewportWidth / 2;      // vw2, 5.25
constexpr float kHalfViewHeight = config::kViewportHeight / 2;    // vh2, 3.9375

}

RoomCameraScroller::RoomCameraScroller(int mapWidthInTiles, int mapHeightInTiles)
    : m_mapWidth(float(mapWidthInTiles))
    , m_mapHeight(float(mapHeightInTiles))
    , m_scrollHoriz(kViewWidthInTiles < float(mapWidthInTiles))
    , m_scrollVert(kViewHeightInTiles < float(mapHeightInTiles))
{
}

void RoomCameraScroller::Step(float& x, float& y) const
{
    // Same statements and order as CameraScroller.step. mapWidth / 4 (tiles) is the room's center
    // in meters, mapWidth / 2 its width in meters.
    if (!m_scrollVert)
    {
        y = m_mapHeight / 4.f;
    }
    if (!m_scrollHoriz)
    {
        x = m_mapWidth / 4.f;
    }

    // The original compared against the literal 5.25, which is vw2.
    if (x < 5.25f && m_scrollHoriz)
    {
        x = 5.25f;
    }

    const float kx = m_mapWidth / 2 - kHalfViewWidth;
    if (x > kx && m_scrollHoriz)
    {
        x = kx;
    }

    if (y < kHalfViewHeight && m_scrollVert)
    {
        y = kHalfViewHeight;
    }

    const float ky = m_mapHeight / 2 - config::kViewportHeight / 2.f;
    if (y > ky && m_scrollVert)
    {
        y = ky;
    }
}

}
