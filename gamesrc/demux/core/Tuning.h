#pragma once

// Gameplay numbers (speeds, damages, costs, pickups, rumble...) read from
// assets/demux/tuning.ini, so they can be tweaked without rebuilding. The defaults below are the
// game's own values: they stay in use for anything the file lacks or gets wrong.
//
// The file is read when a run starts and again with the reload debug key (F4). Values read every
// update (speeds, costs, bonuses, effects, rumble) apply at once; values given to entities when
// they are made (gravity, invulnerability, slime stats) apply from the next room; the player's
// starting values (max HP, stamina, gauge, ability points) and the pickup counts apply from the
// next run. F4 also rebuilds the player's guns, so the gun numbers apply to the next shot.
//
// Units are the original's: meters (16 art pixels; a tile is 0.5 m), seconds, meters per second.

#include "demux/core/Rumble.h"

#include <array>
#include <cstddef>

namespace Demux {

/// A gun stat curve (com.alesegdia.demux.interp.Lerper): the value at 0 points and at 10 points
/// of the stat, linear in between.
struct StatCurve
{
    float atZero = 0.f;
    float atTen = 0.f;

    float Get(int points) const
    {
        return atZero + ((atTen - atZero) * (float(points) * 0.1f));
    }
};

struct PlayerTuning
{
    float maxHP = 100.f;
    float walkSpeed = 2.5f;
    float jumpSpeed = 5.75f;
    /// Seconds without taking damage after a hit; the player blinks meanwhile.
    float invulnerabilityTime = 1.f;
    int startingAbilityPoints = 18;
    float maxStamina = 300.f;
    /// Per second. (The original added it twice per update, so it played at twice this rate.)
    float staminaRegen = 1.f;
    float maxGauge = 300.f;
    float gaugeRegen = 1.f;
};

struct DashTuning
{
    float speed = 6.f;
    float time = 0.3f;
    float staminaCost = 10.f;
    float superJumpSpeed = 8.f;
    float superJumpStaminaCost = 10.f;
};

struct PhysicsTuning
{
    /// m/s^2, downwards.
    float gravity = 10.f;
    /// The original did not cap falls; the tile solver needs moves under a tile per update.
    float maxFallSpeed = 26.25f;
};

struct SlimeTuning
{
    float maxHP = 20.f;
    /// Taken per touch, and again whenever the player's invulnerability ends while touching.
    float touchDamage = 10.f;
    float walkSpeed = 2.f;
    float hitBlinkTime = 0.2f;
};

/// Interpolators.Instance() and the bullet patterns of WeaponStats.
struct GunTuning
{
    StatCurve damage{ 2.f, 10.f };
    StatCurve bulletSpeed{ 6.f, 30.f };
    StatCurve bulletLifetime{ 0.2f, 0.5f };
    /// Seconds between shots, by the rate stat.
    StatCurve shotInterval{ 0.5f, 0.1f };
    /// Vertical part of trivium's up and down bullets, for a horizontal part of 1.
    float triviumSpread = 0.6f;
    /// The wavegun's bullet: y = base + amplitude * sin(t * frequency), meters and radians/s.
    float wavegunAmplitude = 1.f;
    float wavegunFrequency = 40.f;
};

/// The pickups placed in one zone of the world, besides its unique ones (abilities and guns).
struct ZonePickups
{
    int heals = 0;
    int gaugeUpgrades = 5;
    int staminaUpgrades = 5;
    int abilityPoints = 10;
};

struct PickupTuning
{
    float healAmount = 25.f;
    float staminaRegenBonus = 4.f;
    float gaugeRegenBonus = 4.f;
    int abilityPointsBonus = 18;
    /// The "0000" rooms, reachable from the start, and the "1000" ones behind the locked doors.
    ZonePickups startZone{ 5, 5, 5, 10 };
    ZonePickups lockedZone{ 8, 5, 5, 10 };
};

struct EffectTuning
{
    /// A blinking sprite is hidden and shown in turns of this long.
    float blinkStep = 0.05f;
    /// The dash trail: a copy of the sprite this often, starting at this alpha.
    float afterimageInterval = 0.05f;
    float afterimageAlpha = 0.5f;
};

struct RumbleTuning
{
    bool enabled = true;
    /// Scales both motors of every effect.
    float strength = 1.f;
    std::array<rumble::Pattern, std::size_t(rumble::Effect::Count)> patterns = rumble::kDefaultPatterns;
};

struct UiTuning
{
    /// How long a pickup message stays on screen.
    float notificationTime = 3.f;
    /// Confirm is ignored this long after the game over screen shows.
    float gameOverConfirmDelay = 1.f;
};

struct Tuning
{
    PlayerTuning player;
    DashTuning dash;
    PhysicsTuning physics;
    SlimeTuning slime;
    GunTuning guns;
    PickupTuning pickups;
    EffectTuning effects;
    RumbleTuning rumble;
    UiTuning ui;

    /// The values in use: the defaults until the first Load.
    static const Tuning& Get();

    /// Reads assets/demux/tuning.ini again. Logs every line or value it cannot use.
    static void Load();
};

}
