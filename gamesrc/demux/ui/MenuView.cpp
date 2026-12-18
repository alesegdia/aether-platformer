#include "demux/ui/MenuView.h"

#include "demux/assets/DemuxAssets.h"
#include "demux/core/GameConfig.h"
#include "demux/core/InputBindings.h"
#include "demux/ecs/Components.h"

#include <aether/aether.h>
#include <troidgen/RestrictionSet.h>
#include <troidgen/FloatMath.h>
#include <troidgen/Room.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <string>

namespace Demux {

namespace {

const glm::fvec2 kMenuSize{ 168.f, 128.f };
const glm::fvec2 kIconSize{ 7.f, 7.f };

// Pickups sheet frames and where MenuScreen drew them (menuCam): the six upgrades, then heal,
// stamina and gauge, always drawn.
struct IconPlace
{
    std::size_t frame;
    float x;
    float y;
};
const IconPlace kIcons[] = {
    { 8, 14.f, 66.f }, // binary
    { 3, 24.f, 66.f }, // trivium
    { 4, 34.f, 66.f }, // wavegun
    { 5, 44.f, 66.f }, // demux
    { 2, 24.f, 58.f }, // dash
    { 6, 34.f, 58.f }, // superjump
    { 0, 14.f, 48.f }, // heal
    { 7, 14.f, 38.f }, // stamina
    { 9, 14.f, 28.f }, // gauge
};

// stepMap: 20 px per block, around (500, 250) of the 800 x 600 space.
constexpr float kMapBlockSize = 20.f;
constexpr float kMapCenterX = 500.f;
constexpr float kMapCenterY = 250.f;

const glm::fvec4 kHidden{ 1.f, 1.f, 1.f, 0.f };

glm::fvec4 Visible(bool visible)
{
    return { 1.f, 1.f, 1.f, visible ? 1.f : 0.f };
}

// computeMidPoint: the mean of the room positions.
glm::fvec2 ComputeMidPoint(const std::vector<troidgen::Room*>& rooms)
{
    glm::fvec2 ret{ 0.f, 0.f };
    for (const troidgen::Room* r : rooms)
    {
        ret.x += r->position.x;
        ret.y += r->position.y;
    }
    if (!rooms.empty())
    {
        ret.x /= float(rooms.size());
        ret.y /= float(rooms.size());
    }
    return ret;
}

// One stat line of stepRedist: "power 3 < " when selected.
std::string RedistLine(const char* label, int value, bool selected)
{
    std::string line = std::string(label) + std::to_string(value);
    if (selected)
    {
        line += " < ";
    }
    return line;
}

// The SPACE of stepRedist for one stat: point n costs n.
void BuyPoint(int& stat, int limit, int& remainingPoints)
{
    if (stat + 1 <= limit)
    {
        const int pointsToUpgrade = stat + 1;
        if (remainingPoints - pointsToUpgrade >= 0)
        {
            ++stat;
            remainingPoints -= pointsToUpgrade;
        }
    }
}

}

MenuView::MenuView(const DemuxAssets& assets, const UiLayout& layout, const std::vector<troidgen::Room*>& rooms, MenuState& state)
    : m_state(state)
{
    // glClear(black) then g.batch.draw(Gfx.menuTexture, 0, 0). menu.png is transparent around the
    // minimap and the texts, and the world stays drawn under the menu here, so an opaque black
    // rect stands in for the clear (oversized: it covers any window aspect).
    m_backdrop = layout.MakeRect(assets.white, -200.f, -200.f, 1200.f, 1000.f, config::kMenuZ - config::kDepthGap, { 0.f, 0.f, 0.f, 1.f });
    m_background = layout.MakePicture(assets.menu, kMenuSize, 0.f, 0.f, config::kMenuZ);

    const glm::fvec2 offset = ComputeMidPoint(rooms);
    for (const troidgen::Room* r : rooms)
    {
        const float s = kMapBlockSize;
        MapRoom mapRoom;
        mapRoom.room = r;
        mapRoom.rect = layout.MakeRect(assets.white, kMapCenterX + -offset.x * s + r->position.x * s,
            kMapCenterY + -offset.y * s + r->position.y * s, r->size.x * s, r->size.y * s, config::kMenuZ + config::kDepthGap, kHidden);
        m_mapRooms.push_back(mapRoom);
    }

    for (const IconPlace& icon : kIcons)
    {
        m_icons.push_back(layout.MakePicture(assets.pickupIcons[icon.frame], kIconSize, icon.x, icon.y, config::kMenuZ + 2.f * config::kDepthGap));
    }

    m_mainText = layout.MakeText(320.f, 460.f, config::kMenuZ + 3.f * config::kDepthGap);
    m_hpText = layout.MakeText(120.f, 254.f, config::kMenuZ + 3.f * config::kDepthGap);
    m_staminaText = layout.MakeText(120.f, 206.f, config::kMenuZ + 3.f * config::kDepthGap);
    m_gaugeText = layout.MakeText(120.f, 158.f, config::kMenuZ + 3.f * config::kDepthGap);
}

MenuView::~MenuView()
{
    aether::GEngine->RemoveNode(m_backdrop);
    aether::GEngine->RemoveNode(m_background);
    for (MapRoom& mapRoom : m_mapRooms)
    {
        aether::GEngine->RemoveNode(mapRoom.rect);
    }
    for (aether::scene::ISpriteNode* icon : m_icons)
    {
        aether::GEngine->RemoveNode(icon);
    }
    aether::GEngine->RemoveNode(m_mainText);
    aether::GEngine->RemoveNode(m_hpText);
    aether::GEngine->RemoveNode(m_staminaText);
    aether::GEngine->RemoveNode(m_gaugeText);
}

bool MenuView::Update(secs::Engine& engine, const secs::Entity& player, const troidgen::Room* currentRoom, uint64_t frameId)
{
    using input::Action;
    using input::IsJustPressed;
    using Mode = MenuState::Mode;

    if (IsJustPressed(Action::MenuShowAllRooms))
    {
        m_state.debug = !m_state.debug;
    }

    if (IsJustPressed(Action::MenuBack))
    {
        if (m_state.state == Mode::Map)
        {
            // Returning to the gameplay screen.
            return false;
        }
        else if (m_state.state == Mode::Slot)
        {
            m_state.state = Mode::Map;
        }
        else if (m_state.state == Mode::Redist)
        {
            SaveRedist(engine, player);
            m_state.state = Mode::Slot;
        }
    }

    // handleInput: 1-4 open a slot, in any state.
    for (std::size_t i = 0; i < input::kWeaponSlots.size(); ++i)
    {
        if (IsJustPressed(input::kWeaponSlots[i]))
        {
            m_state.state = Mode::Slot;
            m_state.currentSlot = int(i);
        }
    }

    // Gamepad: the shoulders open the last slot shown, then cycle through the four. Not from the
    // redistribution, which would drop its unsaved points.
    const bool nextSlot = IsJustPressed(Action::MenuNextSlot);
    const bool previousSlot = IsJustPressed(Action::MenuPreviousSlot);
    if (nextSlot != previousSlot && m_state.state != Mode::Redist)
    {
        if (m_state.state == Mode::Slot)
        {
            const int slots = int(input::kWeaponSlots.size());
            m_state.currentSlot = (m_state.currentSlot + (nextSlot ? 1 : slots - 1)) % slots;
        }
        m_state.state = Mode::Slot;
    }

    std::string mainText;
    if (m_state.state == Mode::Map)
    {
        StepMap(currentRoom, frameId);
    }
    else
    {
        HideMap();
        mainText = m_state.state == Mode::Slot ? StepSlot(engine, player) : StepRedist();
    }
    SetTextIfChanged(m_mainText, mainText);

    const UpgradesComponent& uc = engine.GetComponent<UpgradesComponent>(player);
    const bool upgrades[] = { uc.hasBinary, uc.hasTrivium, uc.hasWavegun, uc.hasDemux, uc.hasDash, uc.hasSJump };
    for (std::size_t i = 0; i < m_icons.size(); ++i)
    {
        m_icons[i]->SetColor(Visible(i >= std::size(upgrades) || upgrades[i]));
    }

    const HealthComponent& hc = engine.GetComponent<HealthComponent>(player);
    const StaminaComponent& stc = engine.GetComponent<StaminaComponent>(player);
    const GaugeComponent& gc = engine.GetComponent<GaugeComponent>(player);
    // The original showed a placeholder, "83/100".
    const int hp = std::max(0, int(troidgen::fmath::Round(hc.currentHP)));
    SetTextIfChanged(m_hpText, std::to_string(hp) + "/" + std::to_string(int(hc.maxHP)));
    SetTextIfChanged(m_staminaText, std::to_string(int(stc.regenRate)) + "/sec");
    SetTextIfChanged(m_gaugeText, std::to_string(int(gc.regenRate)) + "/sec");

    return true;
}

void MenuView::StepMap(const troidgen::Room* currentRoom, uint64_t frameId)
{
    const troidgen::RestrictionSet level0{ false, false, false, false };
    const troidgen::RestrictionSet level1{ true, false, false, false };

    for (MapRoom& mapRoom : m_mapRooms)
    {
        const troidgen::Room& r = *mapRoom.room;
        if (!r.isVisited && !m_state.debug)
        {
            mapRoom.rect->SetColor(kHidden);
            continue;
        }

        glm::fvec4 color;
        if (&r == currentRoom && !m_state.debug)
        {
            // Blinks: alpha (sin(frame / 10) + 1) / 2.
            const float sine = float(std::sin(double(float(frameId) / 10.f)));
            color = { 1.f, 1.f, 1.f, (sine + 1.f) / 2.f };
        }
        else if (r.rinfo != nullptr && r.rinfo->restriction == level0)
        {
            color = { 0.3f, 0.3f, 0.4f, 1.f };
        }
        else if (r.rinfo != nullptr && r.rinfo->restriction == level1)
        {
            color = { 0.2f, 0.2f, 0.4f, 1.f };
        }
        else
        {
            color = { 0.5f, 0.5f, 0.5f, 0.5f };
        }
        mapRoom.rect->SetColor(color);
    }
}

void MenuView::HideMap()
{
    for (MapRoom& mapRoom : m_mapRooms)
    {
        mapRoom.rect->SetColor(kHidden);
    }
}

std::string MenuView::StepSlot(secs::Engine& engine, const secs::Entity& player)
{
    if (input::IsJustPressed(input::Action::MenuRedistribute))
    {
        ResetSkillsAndRedist(engine, player);
    }

    const UpgradesComponent& uc = engine.GetComponent<UpgradesComponent>(player);
    const WeaponComponent& wc = engine.GetComponent<WeaponComponent>(player);
    const int slot = m_state.currentSlot;
    const WeaponModel& wm = wc.weaponModel[std::size_t(slot)];

    const char* gunName = uc.GunName(slot);
    std::string str = gunName != nullptr ? std::string(gunName) : "slot " + std::to_string(slot);

    str += "\n======\n\n";

    // One value per bullet of the gun, all the same (the stats' points).
    std::string powerStr = "power ";
    std::string ttlStr = "ttl   ";
    std::string speedStr = "speed ";
    const std::size_t bullets = wm.bulletEntries.size();
    for (std::size_t i = 0; i < bullets; ++i)
    {
        powerStr += std::to_string(wm.ws.power);
        ttlStr += std::to_string(wm.ws.ttl);
        speedStr += std::to_string(wm.ws.speed);
        if (i + 1 < bullets)
        {
            powerStr += " + ";
            ttlStr += " + ";
            speedStr += " + ";
        }
    }

    str += powerStr + "\n";
    str += ttlStr + "\n";
    str += speedStr + "\n";
    str += "rate  " + std::to_string(wm.ws.rate) + "\n";

    str += "\n<R> - reset points";
    return str;
}

std::string MenuView::StepRedist()
{
    using input::Action;
    using input::IsJustPressed;

    // The text shows the values before this frame's keys, as the original built it first.
    WeaponStats& ws = m_state.editingWeaponStats;
    const int sel = m_state.selectedAttr;
    const std::string str = RedistLine("power ", ws.power, sel == 0) + "\n" + RedistLine("ttl   ", ws.ttl, sel == 1) + "\n"
        + RedistLine("speed ", ws.speed, sel == 2) + "\n" + RedistLine("rate  ", ws.rate, sel == 3) + "\n\n" + "["
        + std::to_string(m_state.remainingPoints) + "] sp left" + "\n\n<space> - assign point\n<escape> - save and quit";

    if (IsJustPressed(Action::MenuSelectDown))
    {
        m_state.selectedAttr = std::min(m_state.selectedAttr + 1, 3);
    }

    if (IsJustPressed(Action::MenuSelectUp))
    {
        m_state.selectedAttr = std::max(m_state.selectedAttr - 1, 0);
    }

    if (IsJustPressed(Action::MenuAssignPoint))
    {
        // Selection order on screen: power, ttl, speed, rate.
        switch (m_state.selectedAttr)
        {
        case 0: BuyPoint(ws.power, ws.powerLimit, m_state.remainingPoints); break;
        case 1: BuyPoint(ws.ttl, ws.ttlLimit, m_state.remainingPoints); break;
        case 2: BuyPoint(ws.speed, ws.speedLimit, m_state.remainingPoints); break;
        case 3: BuyPoint(ws.rate, ws.rateLimit, m_state.remainingPoints); break;
        default: break;
        }
    }

    return str;
}

void MenuView::ResetSkillsAndRedist(secs::Engine& engine, const secs::Entity& player)
{
    m_state.state = MenuState::Mode::Redist;
    m_state.remainingPoints = engine.GetComponent<PlayerComponent>(player).accumulatedAbilityPoints;
    m_state.selectedAttr = 0;
    m_state.editingWeaponStats = WeaponStats(0, 0, 0, 0);
}

void MenuView::SaveRedist(secs::Engine& engine, const secs::Entity& player)
{
    // create weapon with new stats
    WeaponComponent& wc = engine.GetComponent<WeaponComponent>(player);
    AttackComponent& atc = engine.GetComponent<AttackComponent>(player);
    ShootComponent& sc = engine.GetComponent<ShootComponent>(player);

    // change weapon
    const std::size_t slot = std::size_t(m_state.currentSlot);
    m_state.editingWeaponStats.modifier = wc.weaponModel[slot].ws.modifier;
    wc.weaponModel[slot] = m_state.editingWeaponStats.MakeModel();

    atc.attackCooldown = wc.weaponModel[slot].rate;
    sc.bulletConfigs = wc.weaponModel[slot].bulletEntries;
}

}
