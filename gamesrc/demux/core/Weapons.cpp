#include "demux/core/Weapons.h"

#include "demux/core/Tuning.h"

namespace Demux {

namespace {

// WeaponStats.provideStats: what every player bullet shares. The original left the power at 0
// (bullets hurt nothing then); the port maps the power stat like the others (port's combat).
void ProvideStats(const WeaponStats& ws, BulletEntry& be)
{
    const GunTuning& guns = Tuning::Get().guns;
    be.bm.power = guns.damage.Get(ws.power);
    be.bm.destructionTime = guns.bulletLifetime.Get(ws.ttl);
    be.bm.h = 5.f;
    be.bm.w = 5.f;
    be.bm.horizontal = true;
    be.bm.isPlayer = true;
    be.bm.trespassingEnabled = false;
    be.bm.speed = guns.bulletSpeed.Get(ws.speed);
}

BulletEntry MakeEntry(const WeaponStats& ws, glm::fvec2 origin)
{
    BulletEntry be;
    be.origin = origin;
    ProvideStats(ws, be);
    return be;
}

// makeDefaultType: one bullet.
std::vector<BulletEntry> MakeDefaultType(const WeaponStats& ws)
{
    return { MakeEntry(ws, { -.40f, .02f }) };
}

// makeBinaryType: two bullets, one above the other.
std::vector<BulletEntry> MakeBinaryType(const WeaponStats& ws)
{
    return { MakeEntry(ws, { -.40f, -.1f }), MakeEntry(ws, { -.40f, .1f }) };
}

// makeTriviumType: up, straight, down.
std::vector<BulletEntry> MakeTriviumType(const WeaponStats& ws)
{
    const float spread = Tuning::Get().guns.triviumSpread;

    BulletEntry up = MakeEntry(ws, { -.40f, .02f });
    up.bm.dir = { 1.f, spread };
    up.bm.horizontal = false;

    BulletEntry straight = MakeEntry(ws, { -.40f, .02f });

    BulletEntry down = MakeEntry(ws, { -.40f, .02f });
    down.bm.dir = { 1.f, -spread };
    down.bm.horizontal = false;

    return { up, straight, down };
}

// makeWavegunType: one bullet that waves.
std::vector<BulletEntry> MakeWavegunType(const WeaponStats& ws)
{
    BulletEntry be = MakeEntry(ws, { -.40f, .02f });
    be.bm.sinegun = true;
    return { be };
}

}

WeaponStats::WeaponStats(int p, int r, int t, int s)
    : power(p)
    , rate(r)
    , ttl(t)
    , speed(s)
{
}

WeaponModel WeaponStats::MakeModel() const
{
    WeaponModel wm;
    wm.rate = Tuning::Get().guns.shotInterval.Get(rate);
    wm.ws = *this;

    switch (modifier)
    {
    case 0: wm.bulletEntries = MakeDefaultType(*this); break;
    case 1: wm.bulletEntries = MakeBinaryType(*this); break;
    case 2: wm.bulletEntries = MakeTriviumType(*this); break;
    case 3: wm.bulletEntries = MakeWavegunType(*this); break;
    default: break;
    }

    return wm;
}

float WeaponStats::ComputeShootCost() const
{
    return float(power + rate + speed + ttl);
}

}
