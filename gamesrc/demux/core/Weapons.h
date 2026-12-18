#pragma once

// The player's guns: com.alesegdia.demux.WeaponStats, ShootComponent.BulletModel / BulletEntry,
// WeaponComponent.WeaponModel and the Interpolators curves. Plain values: the original shared
// WeaponStats objects between a stats editor and the models made from it, but every place that
// changed one also rebuilt the model, so copies behave the same. The curves the stats map through
// (Interpolators) are in the tuning (GunTuning).

#include <glm/glm.hpp>

#include <vector>

namespace Demux {

/// ShootComponent.BulletModel. Its texture region (always Gfx.playerBulletTexture) is not kept:
/// the factory draws every bullet with the bullet art.
struct BulletModel
{
    bool isPlayer = false;
    /// Seconds the bullet lives.
    float destructionTime = 0.f;
    /// Damage per hit. The original never set it (bullets did not hurt anything).
    float power = 0.f;
    /// m/s.
    float speed = 0.f;
    /// Bullet size in pixels; the body radius was w / 4.
    float w = 0.f;
    float h = 0.f;
    /// Direction of the bullets that are not horizontal (trivium), before normalizing.
    glm::fvec2 dir{ 0.f, 0.f };
    bool horizontal = true;
    bool sinegun = false;
    bool trespassingEnabled = false;
};

/// ShootComponent.BulletEntry: one bullet of a shot, fired from origin (meters from the shooter's
/// center; x is mirrored by the facing).
struct BulletEntry
{
    glm::fvec2 origin{ 0.f, 0.f };
    BulletModel bm;
};

struct WeaponModel;

/// com.alesegdia.demux.WeaponStats: the points of a gun slot and its modifier (0 default,
/// 1 binary, 2 trivium, 3 wavegun, 4 demux).
struct WeaponStats
{
    WeaponStats() = default;
    WeaponStats(int p, int r, int t, int s);

    int powerLimit = 10;
    int power = 0;

    int rateLimit = 10;
    int rate = 0;

    int ttlLimit = 10;
    int ttl = 0;

    int speedLimit = 10;
    int speed = 0;

    // triple gun, sine gun, 5-gun
    int modifier = 0;

    /// WeaponStats.makeModel. The demux modifier (4) made a null bullet list in the original (a
    /// crash when fired, but nothing ever set it); here it makes an empty one.
    WeaponModel MakeModel() const;

    /// WeaponStats.computeShootCost: the gauge a shot costs, power + rate + speed + ttl.
    float ComputeShootCost() const;
};

/// WeaponComponent.WeaponModel: a gun as fired, built from its stats.
struct WeaponModel
{
    /// Seconds between shots (AttackComponent.attackCooldown).
    float rate = 0.f;
    std::vector<BulletEntry> bulletEntries;
    /// The stats it was made from.
    WeaponStats ws;
};

}
