#pragma once

// Constants of the original game (com.alesegdia.demux.GameConfig and the values its code
// assumed), plus the render layout of the port. The gameplay numbers meant for tweaking (speeds,
// damages, costs, pickups...) are in Tuning.h, read from assets/demux/tuning.ini.
//
// The simulation keeps the original units: meters, y-up, 16 art pixels per meter. Pixels are
// used only for maps, collision grids and rendering.

namespace Demux::config {

// GameConfig.METERS_TO_PIXELS / PIXELS_TO_METERS.
inline constexpr float kMetersToPixels = 16.f;
inline constexpr float kPixelsToMeters = 1.f / kMetersToPixels;

// Map tiles are 8 px (0.5 m).
inline constexpr int kTileSizePx = 8;

// GameConfig.BLOCK_X / BLOCK_Y: one room block (troidgen's unit) is 12 x 10 tiles, 6 x 5 m.
inline constexpr float kBlockX = 12.f;
inline constexpr float kBlockY = 10.f;

// GameConfig.VIEWPORT_WIDTH / VIEWPORT_HEIGHT: the world camera view in meters. The height is
// VIEWPORT_WIDTH / (800f / 600f), which is exactly 7.875 in float.
inline constexpr float kViewportWidth = 7.f * 1.5f;
inline constexpr float kViewportHeight = 7.875f;

// The same view in art pixels (168 x 126). The port shows it at an integer scale (boot.lua
// orthoScale), 840 x 630 at 5x.
inline constexpr int kViewWidthPx = 168;
inline constexpr int kViewHeightPx = 126;

// Physics.createPlayerBody: a 0.28 x 0.72 m box (setAsBox(0.14, 0.36)). Box2D kept a 0.01 m skin
// around it and around the walls, so it stopped about 0.32 px short of them: a 5 x 12 px rect for
// the tile solver (AABBComponent).
inline constexpr int kPlayerMoverWidthPx = 5;
inline constexpr int kPlayerMoverHeightPx = 12;

// Spawn position of the player when it enters a room without a door (GameWorld.makePlayer(32, 40)
// in MapGameplayScreen.reset), in pixels.
inline constexpr float kDefaultSpawnXPx = 32.f;
inline constexpr float kDefaultSpawnYPx = 40.f;

// Movement works as in the platformer games of this repo (enerjim, jojo): no physics simulation,
// an integer pixel rect per solid entity moved once per update by aether's tile solver, with
// velocities in pixels per update. The engine runs 60 updates per second, the rate of the
// original's fixed Box2D step, so the gameplay code keeps the original's m/s values and converts
// them where they become velocities.
inline constexpr float kUpdatesPerSecond = 60.f;
inline constexpr float kMetersPerSecondToPixelsPerTick = kMetersToPixels / kUpdatesPerSecond;

inline constexpr float ToPixelsPerTick(float metersPerSecond)
{
    return metersPerSecond * kMetersPerSecondToPixelsPerTick;
}

inline constexpr float ToMetersPerSecond(float pixelsPerTick)
{
    return pixelsPerTick / kMetersPerSecondToPixelsPerTick;
}

// Render depth. Higher z is drawn in front (orthographic cameras, depth test GL_LEQUAL).
// The engine clips depth to [0, 1] (glClipControl GL_ZERO_TO_ONE) while glm::ortho maps eye z
// to [-1, 1], so only eye z <= 0 is drawn: with a camera at z = 0, everything at z > 0 is
// clipped away (a black screen). Both cameras sit at kCameraZ instead, as enerjim (-500) and
// jojo (-500) do: every z below -kCameraZ is visible.
inline constexpr float kCameraZ = -10000.f;
// The cameras' depth range is 2e6 units, and SDL's default depth buffer has only 16 bits: depths
// closer than about 16 units can tie, and a tie goes to whatever is drawn later. Things that must
// stack in a given order stay kDepthGap apart.
inline constexpr float kDepthGap = 32.f;
// Tile layers are drawn at layer index * kTileLayerZStep: bg 0, collision 32.
inline constexpr float kTileLayerZStep = kDepthGap;
// Entity sprites, in front of the tiles. The original drew them in entity order after the map;
// here each sprite made is a little further in front (DemuxFactory::NextSpriteZ), but steps
// that small can tie in the depth buffer, so overlapping entities may stack in a different order.
inline constexpr float kEntityZ = 4.f * kDepthGap;
// Bullets, in front of the other entities: the original made them last, so drew them last.
inline constexpr float kBulletZ = 6.f * kDepthGap;
// Afterimages of the trail: behind their entity (the original drew them right before it), in
// front of the tiles.
inline constexpr float kAfterimageZOffset = -kDepthGap;
// Debug overlays, in front of everything in the world.
inline constexpr float kDebugOverlayZ = 10.f * kDepthGap;

// Screen layout. The HUD, the menu and the splash use aether's UI camera (window pixels, y-up,
// origin at the bottom-left corner) in the "ui" render layer, which is drawn after the world. The
// original laid them out in two spaces: text in 800 x 600 (textCam) and pictures in the 168 x 126
// art view (menuCam). They are scaled to the window: text by window width / 800 (1.05 at 840 x
// 630), pictures by the orthographic scale (5).
inline constexpr float kTextSpaceWidth = 800.f;
// In front of the world (sprites, debug overlay), sharing its depth buffer.
inline constexpr float kHudZ = 16.f * kDepthGap;
// The menu covers the world and the HUD. Its parts stack kDepthGap apart above it (minimap,
// icons, texts).
inline constexpr float kMenuZ = 24.f * kDepthGap;
// visitor1 at 32 px (GdxGame.font). LibGDX placed text by the top of its first line, aether by its
// baseline: the baseline is this far below. And the distance between lines. Both measured by eye
// on the original; adjust if the text sits off.
inline constexpr float kFontAscentPx = 20.f;
inline constexpr float kFontLineHeightPx = 32.f;
inline constexpr const char* kFontPath = "assets/demux/visitor1.font";
// The same font at 96 px (port's game over screen). Its baseline sits about this far below the
// top of a capital letter.
inline constexpr const char* kBigFontPath = "assets/demux/visitor1-big.font";
inline constexpr float kBigFontCapHeightPx = 60.f;

}
