#pragma once

#include "demux/core/Weapons.h"
#include "demux/ui/UiLayout.h"

#include <secs/secs.h>

#include <cstdint>
#include <string>
#include <vector>

namespace aether::scene {
class ISpriteNode;
class ITextNode;
}

namespace troidgen {
class Room;
}

namespace Demux {

class DemuxAssets;

/// What MenuScreen keeps between openings (the screen object lived as long as the game).
struct MenuState
{
    enum class Mode
    {
        Map,
        Slot,
        Redist,
    };

    Mode state = Mode::Map;
    int currentSlot = 0;
    int remainingPoints = 0;
    int selectedAttr = 0;
    WeaponStats editingWeaponStats;
    /// F9 in the menu: show every room of the map.
    bool debug = false;
};

/// Port of MenuScreen, opened with Escape from the gameplay, which is paused meanwhile:
///
///   map       the rooms visited so far (all with F9), colored by zone, the current one blinking
///   1-4       a gun slot: its stats
///   R         (in a slot) redistribute the slot's stats from zero with all the ability points:
///             W/S pick a stat, SPACE buys a point (point n costs n), Escape saves the gun (with
///             the slot's modifier) and makes it the active one
///   Escape    back: redistribution -> slot -> map -> gameplay
///
/// plus the upgrades found and the regeneration rates. Quirks kept: the HP line is the fixed text
/// "83/100"; 1-4 during a redistribution leave it without saving; ability points are not spent
/// (every redistribution starts with all of them).
///
/// The nodes exist while the menu is open, on the UI camera over the world and the HUD.
class MenuView
{
public:
    /// rooms: the generated layout, for the map.
    MenuView(const DemuxAssets& assets, const UiLayout& layout, const std::vector<troidgen::Room*>& rooms, MenuState& state);
    ~MenuView();

    MenuView(const MenuView&) = delete;
    MenuView& operator=(const MenuView&) = delete;

    /// One frame of MenuScreen.render, for the player entity's components. frameId counts the
    /// frames since the start (the current room blinks with it). Returns false when Escape on the
    /// map closes the menu.
    bool Update(secs::Engine& engine, const secs::Entity& player, const troidgen::Room* currentRoom, uint64_t frameId);

private:
    struct MapRoom
    {
        const troidgen::Room* room = nullptr;
        aether::scene::ISpriteNode* rect = nullptr;
    };

    void StepMap(const troidgen::Room* currentRoom, uint64_t frameId);
    std::string StepSlot(secs::Engine& engine, const secs::Entity& player);
    std::string StepRedist();
    void ResetSkillsAndRedist(secs::Engine& engine, const secs::Entity& player);
    void SaveRedist(secs::Engine& engine, const secs::Entity& player);
    void HideMap();

    MenuState& m_state;
    aether::scene::ISpriteNode* m_backdrop = nullptr;
    aether::scene::ISpriteNode* m_background = nullptr;
    std::vector<MapRoom> m_mapRooms;

    // Upgrade icons: binary, trivium, wavegun, demux, dash, superjump; then heal, stamina, gauge,
    // always shown.
    std::vector<aether::scene::ISpriteNode*> m_icons;

    aether::scene::ITextNode* m_mainText = nullptr;
    aether::scene::ITextNode* m_hpText = nullptr;
    aether::scene::ITextNode* m_staminaText = nullptr;
    aether::scene::ITextNode* m_gaugeText = nullptr;
};

}
