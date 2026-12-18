#include "demux/ui/Hud.h"

#include "demux/assets/DemuxAssets.h"
#include "demux/core/GameConfig.h"
#include "demux/core/InputBindings.h"
#include "demux/core/Notifications.h"

#include <aether/aether.h>
#include <troidgen/FloatMath.h>

#include <algorithm>
#include <array>
#include <cstddef>

namespace Demux {

namespace {

// Pickups sheet frames: heal 0, incGauge 9, incStamina 7. 7x7 art pixels.
constexpr std::size_t kHealIconFrame = 0;
constexpr std::size_t kGaugeIconFrame = 9;
constexpr std::size_t kStaminaIconFrame = 7;
// The gun pickups of slots 0-3: binary, trivium, wavegun, demux (as in the menu).
constexpr std::array<int, 4> kGunIconFrames = { 8, 3, 4, 5 };
const glm::fvec2 kIconSize{ 7.f, 7.f };

// Alpha 0 draws nothing (translucent path of the sprite shader, engine change E3).
const glm::fvec4 kShown{ 1.f, 1.f, 1.f, 1.f };
const glm::fvec4 kHidden{ 1.f, 1.f, 1.f, 0.f };

}

Hud::Hud(const DemuxAssets& assets, const UiLayout& layout)
    : m_assets(assets)
{
    // g.font.draw(gauge, 50, 30), (stamina, 690, 30), (notification, 10, 580) in textCam.
    m_gaugeText = layout.MakeText(50.f, 30.f, config::kHudZ);
    m_staminaText = layout.MakeText(690.f, 30.f, config::kHudZ);
    m_notificationText = layout.MakeText(10.f, 580.f, config::kHudZ);
    // Port's: health at the bottom center and the weapon at the top right, laid out like the
    // gauge (text ~9.5 art px right of the icon's left edge).
    m_hpText = layout.MakeText(398.f, 30.f, config::kHudZ);
    m_weaponText = layout.MakeText(616.f, 580.f, config::kHudZ);

    // g.batch.draw(pickupsSheet.get(9), 1, 1) and (get(7), 160, 1) in menuCam.
    m_gaugeIcon = layout.MakePicture(assets.pickupIcons[kGaugeIconFrame], kIconSize, 1.f, 1.f, config::kHudZ);
    m_staminaIcon = layout.MakePicture(assets.pickupIcons[kStaminaIconFrame], kIconSize, 160.f, 1.f, config::kHudZ);
    m_hpIcon = layout.MakePicture(assets.pickupIcons[kHealIconFrame], kIconSize, 74.f, 1.f, config::kHudZ);
    m_gunIcon = layout.MakePicture(assets.pickupIcons[std::size_t(kGunIconFrames[0])], kIconSize, 120.f, 118.f, config::kHudZ);
    m_gunIcon->SetColor(kHidden);
}

Hud::~Hud()
{
    aether::GEngine->RemoveNode(m_hpText);
    aether::GEngine->RemoveNode(m_gaugeText);
    aether::GEngine->RemoveNode(m_staminaText);
    aether::GEngine->RemoveNode(m_weaponText);
    aether::GEngine->RemoveNode(m_notificationText);
    aether::GEngine->RemoveNode(m_hpIcon);
    aether::GEngine->RemoveNode(m_gaugeIcon);
    aether::GEngine->RemoveNode(m_staminaIcon);
    aether::GEngine->RemoveNode(m_gunIcon);
}

std::string Hud::Percent(float current, float max)
{
    return std::to_string(troidgen::fmath::Round(current * 100.f / max)) + "%";
}

std::string Hud::WeaponLine(int weaponSlot, const char* gunName)
{
    std::string line;
    for (std::size_t i = 0; i < input::kWeaponSlots.size(); ++i)
    {
        if (i > 0)
        {
            line += ' ';
        }

        const std::string key = std::to_string(i + 1);
        line += int(i) == weaponSlot ? "[" + key + "]" : key;
    }

    if (gunName != nullptr)
    {
        line += '\n';
        line += gunName;
    }
    return line;
}

void Hud::Show(const Values& values, const Notifications& notifications)
{
    if (!m_visible)
    {
        return;
    }

    SetTextIfChanged(m_hpText, Percent(std::max(values.hp, 0.f), values.maxHP));
    SetTextIfChanged(m_gaugeText, Percent(values.gauge, values.maxGauge));
    SetTextIfChanged(m_staminaText, Percent(values.stamina, values.maxStamina));
    SetTextIfChanged(m_weaponText, WeaponLine(values.weaponSlot, values.gunName));
    SetTextIfChanged(m_notificationText, notifications.ttl > 0.f ? notifications.text : std::string());
    ShowGunIcon(values.weaponSlot, values.gunName != nullptr);
}

void Hud::ShowGunIcon(int weaponSlot, bool hasGun)
{
    const bool valid = weaponSlot >= 0 && std::size_t(weaponSlot) < kGunIconFrames.size();
    const int frame = hasGun && valid ? kGunIconFrames[std::size_t(weaponSlot)] : -1;
    if (frame == m_shownGunFrame)
    {
        return;
    }

    if (frame >= 0)
    {
        m_gunIcon->SetTextureRegion(m_assets.pickupIcons[std::size_t(frame)]);
    }
    m_gunIcon->SetColor(frame >= 0 ? kShown : kHidden);
    m_shownGunFrame = frame;
}

void Hud::SetVisible(bool visible)
{
    m_visible = visible;
    if (!visible)
    {
        SetTextIfChanged(m_hpText, "");
        SetTextIfChanged(m_gaugeText, "");
        SetTextIfChanged(m_staminaText, "");
        SetTextIfChanged(m_weaponText, "");
        SetTextIfChanged(m_notificationText, "");
    }

    const glm::fvec4 color = visible ? kShown : kHidden;
    m_hpIcon->SetColor(color);
    m_gaugeIcon->SetColor(color);
    m_staminaIcon->SetColor(color);

    // The gun icon follows the slot: hidden now, the next Show() puts it back if the slot has a gun.
    m_gunIcon->SetColor(kHidden);
    m_shownGunFrame = -1;
}

}
