#pragma once

#include <aether/aether.h>
#include <secs/secs.h>

#include "demux/assets/DemuxAssets.h"
#include "demux/assets/RoomCatalog.h"
#include "demux/ecs/PlayerState.h"
#include "demux/render/RoomCameraScroller.h"
#include "demux/ui/MenuView.h"
#include "demux/ui/UiLayout.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <memory>
#include <optional>


namespace aether::scene {
class ITilemapNode;
}

namespace troidgen {
class Room;
}

namespace Demux {


class DemuxECS;
class Hud;
class RoomCollision;
struct GeneratedWorld;

/// The game once started (RestartGameScreen + MapGameplayScreen + MenuScreen + GameWorld).
///
/// Init generates the world (troidgen, seed from boot.lua) and enters its start room. Walking into
/// an open door moves the player to the connected room, with its state, at the door it comes in
/// through. Escape opens the menu (MenuView), which pauses the game. The player's state (health
/// included) lasts the whole run (PlayerState). When the player dies the run is over: IsGameOver()
/// turns true and GameplayScreen shows the game over screen, then the splash screen (the original
/// froze: it had no game over).
///
/// Debug keys:
///   F5 / F6  previous / next room of the generated layout (the player keeps its state and
///            appears at the default spawn)
///   F3       toggle dash + superjump (the pickups grant them); doors show the change from the
///            next room on
///   F4       read assets/demux/tuning.ini again (Tuning.h says when each value applies); it is
///            also read at the start of every run
///   F7       swap the depth of the tile layers (z-direction check: bg in front hides the walls)
///   F9       collision overlay: solid cells green, solid entities white, triggers (player blue,
///            doors orange, others gray), object layers
class DemuxWorld
{
public:
    DemuxWorld();
    ~DemuxWorld();

    /// Loads the assets and the room catalog, reads the tuning, generates the world and enters its
    /// start room.
    /// Nonzero on failure (logged).
    int Init();

    /// Removes the entities and scene nodes this world created. Call while the engine is still alive.
    void Dispose();

    /// Nothing to do: the scene is retained (sprite, tilemap and text nodes).
    void Render();

    /// One frame. delta in microseconds, as the screen gets it.
    void Update(double delta);

    const secs::Engine& GetECSWorld() const;

    /// The player died: the run is over and Update does nothing more.
    bool IsGameOver() const;

private:
    // MapGameplayScreen.reset: clears the entities, loads the room, makes the player from the run's
    // state (at spawnPx, its body center in room pixels, or at the default spawn), the enemy limits,
    // the slimes, the doors and the pickups still in the room, and marks it visited. Save the
    // player's state first when leaving a room (SavePlayerState).
    void EnterRoom(troidgen::Room& room, std::optional<glm::ivec2> spawnPx);

    // The slimes of the room's "enemy-spawn-easy" ellipses (makeSlimeEnemy at their corner).
    void MakeSlimes();

    // GameWorld.buildMapEntities: a door entity for every connected link, and the door slot opened
    // in the room's collision unless the link is unconnected or locked.
    void BuildMapEntities(troidgen::Room& room, bool hasDash, bool hasSJump);

    // The room transition of MapGameplayScreen.render: when the player has touched a door, enter
    // the room behind it.
    void ChangeRoomIfRequested();

    // Copies the player entity's state into the run's (m_playerState): what the original's
    // PlayerRespawnData took into the next room, plus the health.
    void SavePlayerState();

    // Whether the player entity exists. PainSystem never removes it (at 0 HP the run ends); it is
    // only missing before the first room.
    bool IsPlayerAlive() const;

    void BuildTilemapNode();
    void HandleDebugKeys();

    // Camera center = player center, clamped by the room's scroller (GameWorld.setCam).
    void UpdateCamera();

    // The HUD of MapGameplayScreen.render; the notification time runs down here.
    void UpdateHud(float dt);

    void OpenMenu();
    void CloseMenu();

    void DrawOverlay();

    void LogCatalog() const;

    DemuxAssets m_assets;
    RoomCatalog m_catalog;
    std::unique_ptr<GeneratedWorld> m_generated;
    std::unique_ptr<DemuxECS> m_ecs;

    troidgen::Room* m_currentRoom = nullptr;
    const RoomMap* m_room = nullptr;
    std::unique_ptr<RoomCollision> m_roomCollision;
    aether::scene::ITilemapNode* m_tilemapNode = nullptr;
    RoomCameraScroller m_scroller;

    secs::Entity m_player;
    /// The player's state for the run; the entity is made from it in every room.
    PlayerState m_playerState;
    bool m_gameOver = false;

    UiLayout m_layout{ 1.f, 1.f };
    std::unique_ptr<Hud> m_hud;
    MenuState m_menuState;
    std::unique_ptr<MenuView> m_menu;
    /// Gdx.graphics.getFrameId(): updates since the game started (the menu's blinking room).
    uint64_t m_frameId = 0;

    bool m_showOverlay = false;
    bool m_invertTileLayerZ = false;

};


}
