#pragma once

#include "demux/ecs/Components.h"
#include "demux/ecs/PlayerState.h"

#include <secs/secs.h>

#include <glm/glm.hpp>
#include <rzml/rzml.h>

#include <optional>

namespace troidgen {
class Link;
}

namespace Demux {

class DemuxAssets;
struct PickupEntry;
struct RoomRect;

/// Entity factories of GameWorld: makePlayer, makeSlimeEnemy, makeEntrance, makeBullet and
/// makePickup, plus the enemy limits MapBodyBuilder made from the map.
class DemuxFactory
{
public:
    DemuxFactory(secs::Engine& world, const DemuxAssets& assets);

    /// Entities are drawn in creation order, as the original drew its entity list: call when a
    /// room is (re)built, before its entities are made.
    void ResetDrawOrder();

    /// GameWorld.makePlayer with its body centered on (x, y) room pixels, from the run's state.
    secs::Entity MakePlayer(int x, int y, const PlayerState& state);

    /// The solid rect (AABBComponent) MakePlayer gives a player centered on (x, y).
    static rzml::Recti GetPlayerRectAt(int x, int y);

    /// GameWorld.makeSlimeEnemy: a slime whose solid rect is rect (GetSlimeRectAt, lifted out of
    /// the walls by the caller), walking left or right.
    secs::Entity MakeSlime(const rzml::Recti& rect, bool walkingLeft);

    /// The solid rect of a slime centered on (x, y) room pixels: its body was a 4 px circle.
    static rzml::Recti GetSlimeRectAt(int x, int y);

    /// GameWorld.makeEntrance: the door of a connected link of the current room, a LINK trigger
    /// with the door art, closed when locked (IsLinkLocked) and open otherwise. It does not move.
    /// Whether the player can pass is decided by the room's collision (the slot is opened for
    /// unlocked doors), not by this entity.
    secs::Entity MakeEntrance(const troidgen::Link& link, bool locked);

    /// An "enemy-limits" rect of the map (room pixels): a static ENEMYLIMIT trigger.
    secs::Entity MakeEnemyLimit(const RoomRect& rect);

    /// GameWorld.makeBullet: a bullet centered on position (meters), flying at velocity (m/s,
    /// it also points the bullet), removed after destructionTime seconds. Player bullets are
    /// PLBULLETS triggers, enemy ones ENBULLETS; nothing reacts to either. With sineBaseY
    /// (meters), it waves around that height (SineMovementComponent).
    secs::Entity MakeBullet(glm::fvec2 position, glm::fvec2 velocity, bool player, float destructionTime, float power,
        bool trespassingEnabled, std::optional<float> sineBaseY);

    /// GameWorld.makePickup: the pickup placed in a slot (entry.pickupType must be set).
    secs::Entity MakePickup(PickupEntry& entry);

private:
    float NextSpriteZ();

    // A sprite node showing region, size pixels, at depth z, owned by gc.
    void SetSprite(GraphicsComponent& gc, aether::render::TextureRegion* region, glm::fvec2 size, float z);

    secs::Engine& m_world;
    const DemuxAssets& m_assets;
    int m_spritesMade = 0;
};

}
