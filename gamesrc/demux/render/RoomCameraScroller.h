#pragma once

namespace Demux {

/// Port of com.alesegdia.demux.CameraScroller: keeps the world camera inside the current room.
///
/// The camera center is in meters, y-up, like the original's OrthographicCamera.position. On an
/// axis where the room is at most twice the view (in tiles: 21 x 15.75, which is what the original
/// compared), the camera stays on the room's center; otherwise it follows the given center,
/// clamped so the view never leaves the room.
class RoomCameraScroller
{
public:
    RoomCameraScroller() = default;

    /// Map size in tiles (the TMX "width" / "height" the original read).
    RoomCameraScroller(int mapWidthInTiles, int mapHeightInTiles);

    /// CameraScroller.step: x / y in, the camera center to use out.
    void Step(float& x, float& y) const;

private:
    float m_mapWidth = 0.f;
    float m_mapHeight = 0.f;
    bool m_scrollHoriz = false;
    bool m_scrollVert = false;
};

}
