#pragma once

#include <rzml/rzml.h>

#include <cstdint>

namespace Demux {

struct RoomGeometry;
class RoomCollisionQuery;

// F9 overlay, the counterpart of the original's Box2DDebugRenderer. Each call queues outlines for
// the next rendered frame only, in room pixels, in front of everything: call them every update
// while the overlay is on. (The instant renderer frees each shape's GL topology once it has been
// drawn, engine change E5.)

/// Object layers of a room. Colors: enemy limits red, enemy spawns yellow, ability pickup slots
/// cyan, unused "pickups" slots magenta.
void DrawRoomGeometry(const RoomGeometry& geometry);

/// Solid cells of the room (walls), merged into as few green rectangles as possible.
void DrawSolidCells(const RoomCollisionQuery& query);

/// A solid entity's AABB (AABBComponent), white.
void DrawSolidRect(const rzml::Recti& rect);

/// A trigger box (room pixels, x, y the bottom-left corner), colored by its collision_layers
/// category: player logic blue, links orange, anything else gray.
void DrawTriggerBox(float x, float y, float w, float h, uint32_t category);

}
