#pragma once

#include "demux/ui/UiLayout.h"

#include <string>

namespace aether::scene {
class ISpriteNode;
class ITextNode;
}

namespace Demux {

class DemuxAssets;
struct Notifications;

/// The gameplay HUD of MapGameplayScreen.render: the gauge and stamina percentages at the bottom
/// corners with their pickup icons, and the notification line at the top left while it lasts.
/// Port's additions (the original showed neither in the gameplay):
///   - the health percentage at the bottom center, with the heal pickup icon;
///   - the weapon slots at the top right, the selected one in brackets ("1 [2] 3 4"), with the
///     slot's gun name and pickup icon once its gun pickup is taken.
class Hud
{
public:
    /// What the HUD shows this frame.
    struct Values
    {
        float hp = 0.f;
        float maxHP = 1.f;
        float gauge = 0.f;
        float maxGauge = 1.f;
        float stamina = 0.f;
        float maxStamina = 1.f;
        /// WeaponComponent.selectedWeapon, 0-3.
        int weaponSlot = 0;
        /// UpgradesComponent::GunName of that slot, or nullptr.
        const char* gunName = nullptr;
    };

    Hud(const DemuxAssets& assets, const UiLayout& layout);
    ~Hud();

    Hud(const Hud&) = delete;
    Hud& operator=(const Hud&) = delete;

    /// GaugeComponent.gauge() / StaminaComponent.stamina(): Math.round(current * 100 / max) + "%".
    static std::string Percent(float current, float max);

    /// The weapon line: the slots 1-4 with the selected one in brackets, then the gun name if any.
    static std::string WeaponLine(int weaponSlot, const char* gunName);

    void Show(const Values& values, const Notifications& notifications);

    /// The original drew no HUD over the menu.
    void SetVisible(bool visible);

private:
    // Shows the icon of the slot's gun, or hides it (no gun).
    void ShowGunIcon(int weaponSlot, bool hasGun);

    const DemuxAssets& m_assets;
    aether::scene::ITextNode* m_hpText = nullptr;
    aether::scene::ITextNode* m_gaugeText = nullptr;
    aether::scene::ITextNode* m_staminaText = nullptr;
    aether::scene::ITextNode* m_weaponText = nullptr;
    aether::scene::ITextNode* m_notificationText = nullptr;
    aether::scene::ISpriteNode* m_hpIcon = nullptr;
    aether::scene::ISpriteNode* m_gaugeIcon = nullptr;
    aether::scene::ISpriteNode* m_staminaIcon = nullptr;
    aether::scene::ISpriteNode* m_gunIcon = nullptr;
    /// Pickups sheet frame the gun icon shows, -1 while hidden.
    int m_shownGunFrame = -1;
    bool m_visible = true;
};

}
