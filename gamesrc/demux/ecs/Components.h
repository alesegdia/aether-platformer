#pragma once

// secs components of Demux, one per original component (com.alesegdia.demux.components), with the
// same fields and defaults. secs stores components by value and resets them to {} when added, so
// LibGDX objects become plain values or engine handles.
//
// Position, movement and collision use the platformer plugin's components, as enerjim and jojo do
// (global namespace, included here):
//   TransformComponent         position in room pixels; for solid entities the bottom-left corner
//                              of their AABB, else the center of the entity
//   VelocityComponent          pixels per update (the Box2D body velocity of the original)
//   AABBComponent              the solid rect the tile solver moves (the PHYSIC fixture)
//   TilemapCollisionComponent  what the last tile move hit
//   GravityComponent           falls (bodies with gravity)
//   HadronCollisionComponent   trigger box, hadron body owned by TriggerSystem (sensors and the
//                              player's LOGIC fixture); its category / mask are the original's
//                              CollisionLayers bits

#include "aether/plugin/platformer/ecs/component/AABBComponent.h"
#include "aether/plugin/platformer/ecs/component/GravityComponent.h"
#include "aether/plugin/platformer/ecs/component/HadronCollisionComponent.h"
#include "aether/plugin/platformer/ecs/component/TilemapCollisionComponent.h"
#include "aether/plugin/platformer/ecs/component/TransformComponent.h"
#include "aether/plugin/platformer/ecs/component/VelocityComponent.h"

#include "demux/core/Pickups.h"
#include "demux/core/Weapons.h"

#include <secs/secs.h>

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace aether::render {
class TextureRegion;
}

namespace troidgen {
class Link;
}

namespace aether::scene {
class ISpriteNode;
}

namespace Demux {

class FrameAnimation;

struct PlayerComponent
{
    SECS_COMPONENT(PlayerComponent)
    bool jumping = false;
    bool isPressingDown = false;
    bool superJump = false;
    bool showMap = false;
    int accumulatedAbilityPoints = 18;
    /// The door the player walked into (PLAYERLOGIC x LINK contact), a link of the current room:
    /// the world moves the player to the room behind it on the next update. Cleared by the respawn.
    const troidgen::Link* gotoRoom = nullptr;
    // Not ported: prevWasSolid and platforms (never read), platform (the contact tracking is in
    // WallContactSystem), spawnPos and linkEntity (set, never read).
};

/// What is left of the original's PhysicsComponent: the Box2D body became the platformer
/// components (TransformComponent, VelocityComponent, AABBComponent, ...), boxOffset was never read.
struct PhysicsComponent
{
    SECS_COMPONENT(PhysicsComponent)
    /// Set and cleared by the ground contact of the player only (WallContactSystem).
    bool grounded = false;
};

struct LinearVelocityComponent
{
    SECS_COMPONENT(LinearVelocityComponent)
    glm::fvec2 linearVelocity{ 0.f, 0.f };
    glm::fvec2 speed{ 0.f, 0.f };
    glm::fvec2 cap{ 0.f, 0.f };
    //                       top    bot    left   right
    std::array<bool, 4> doCap{ false, false, false, false };
};

/// One afterimage of the trail (ShadowBufferEntry): a copy of the entity's sprite, fading.
struct ShadowBufferEntry
{
    /// Owned, made on the first snapshot shown (SpriteSyncSystem); null until then.
    aether::scene::ISpriteNode* sprite = nullptr;
    float alpha = 0.f;
    bool active = false;
};

struct GraphicsComponent
{
    SECS_COMPONENT(GraphicsComponent)
    /// Owned: removed from the scene with the entity (SpriteSyncSystem).
    aether::scene::ISpriteNode* sprite = nullptr;
    aether::render::TextureRegion* drawElement = nullptr;
    /// Size of the sprite node, pixels (the frame size: LibGDX drew regions at their size).
    glm::fvec2 size{ 16.f, 16.f };
    /// Depth of the sprite; the original drew entities in creation order.
    float z = 0.f;
    bool flipX = false;
    bool allowFlip = true;
    float alpha = 1.f;
    bool isFlipped = false;
    bool hasShadowEffect = false;
    bool shadowEffectEnabled = false;
    /// From the entity's position, meters (as in the original).
    glm::fvec2 offset{ 0.f, 0.f };
    /// TransformComponent.angle of the original, degrees, counterclockwise (bullets point where
    /// they fly).
    float rotation = 0.f;

    // The afterimage trail of DrawingSystem (hasShadowEffect).
    float nextBufferCopy = 0.f;
    std::array<ShadowBufferEntry, 5> shadowBuffer{};
    int currentShadowIndex = 0;

    // State of the LibGDX Sprite the original drew, kept apart from the node.
    /// Sprite.isFlipX: toggled by DrawingSystem, cleared by setRegion in AnimationSystem.
    bool spriteFlipped = false;
    /// Region last given to the node, so it is only set again when it changes.
    aether::render::TextureRegion* shownRegion = nullptr;
    /// Rotation last given to the node, degrees.
    float shownRotation = 0.f;
    /// Alpha last given to the node (0 while a hit blink hides it).
    float shownAlpha = 1.f;
};

struct AnimationComponent
{
    SECS_COMPONENT(AnimationComponent)
    const FrameAnimation* currentAnim = nullptr;
    float currentTime = 0.f;
};

struct DashComponent
{
    SECS_COMPONENT(DashComponent)
    float dashTimer = 0.f;
    float dashIntensity = 0.f;
};

struct StaminaComponent
{
    SECS_COMPONENT(StaminaComponent)
    float regenRate = 1.f;
    float max = 300.f;
    float current = 300.f;
};

/// RoomLinkComponent: the door entity of a link of the current room (GameWorld.makeEntrance).
struct RoomLinkComponent
{
    SECS_COMPONENT(RoomLinkComponent)
    /// Owned by the generated world, which outlives the room's entities.
    const troidgen::Link* link = nullptr;
};

struct UpgradesComponent
{
    SECS_COMPONENT(UpgradesComponent)
    // weapon mods
    bool hasBinary = false;
    bool hasTrivium = false;
    bool hasWavegun = false;
    bool hasDemux = false;
    // abilities
    bool hasDash = false;
    bool hasSJump = false;

    /// The gun pickup of a weapon slot (0-3), by the menu's names (MenuScreen), or nullptr while
    /// the slot has none.
    const char* GunName(int slot) const
    {
        switch (slot)
        {
        case 0: return hasBinary ? "binary" : nullptr;
        case 1: return hasTrivium ? "trivium" : nullptr;
        case 2: return hasWavegun ? "wavegun" : nullptr;
        case 3: return hasDemux ? "demux" : nullptr;
        default: return nullptr;
        }
    }
};

/// Whether the entity's attacks fire (ShootingSystem). Always true in the original.
struct ActiveComponent
{
    SECS_COMPONENT(ActiveComponent)
    bool isActive = true;
};

struct AttackComponent
{
    SECS_COMPONENT(AttackComponent)
    bool canAttack = false;
    /// Time between attacks.
    float attackCooldown = 0.f;
    /// Time to be able to attack.
    float nextAttackAvailable = 0.f;
    /// Did attack last frame?
    bool attackedLastFrame = false;
    /// Will to attack.
    bool wantToAttack = false;
    /// Actually can perform an attack.
    bool doAttack = false;
    bool isAttacking = false;
    float attackDuration = 0.f;
    float attackTimer = 0.f;
    bool cooldownOverriden = false;
    /// 0: shoot where the sprite faces; 1 / -1: force a side. Never set.
    int forceFace = 0;
};

struct ShootComponent
{
    SECS_COMPONENT(ShootComponent)
    /// The bullets of one shot: the active gun's (a copy of its WeaponModel bullet list; the
    /// original pointed at the list itself, which was never changed, only replaced).
    std::vector<BulletEntry> bulletConfigs;
    bool horizontal = true;
    int soundIndex = 1;
};

struct WeaponComponent
{
    SECS_COMPONENT(WeaponComponent)
    /// Gun slots; keys 1-4 pick the first four.
    std::array<WeaponModel, 8> weaponModel{};
    /// The slot picked with keys 1-4. The guns the pickups and the menu rebuild become the active
    /// one (ShootComponent / AttackComponent) without changing it; the shot cost is this slot's.
    int selectedWeapon = 0;

    float ComputeShootCost() const
    {
        return weaponModel[std::size_t(selectedWeapon)].ws.ComputeShootCost();
    }
};

struct GaugeComponent
{
    SECS_COMPONENT(GaugeComponent)
    float maxGauge = 300.f;
    float currentGauge = 300.f;
    float regenRate = 1.f;
};

struct HealthComponent
{
    SECS_COMPONENT(HealthComponent)
    float maxHP = 0.f;
    float currentHP = 0.f;
};

struct PainComponent
{
    SECS_COMPONENT(PainComponent)
    float lastFrameDamage = 0.f;

    // Not in the original (port's combat, PainSystem).
    /// Seconds without taking damage after a hit.
    float invulnerabilityTime = 0.f;
    /// Seconds a hit makes the sprite blink.
    float blinkTime = 0.f;
    /// Time left of each, seconds.
    float invulnerableTimer = 0.f;
    float blinkTimer = 0.f;
};

/// Damage the entity's LOGIC sensor does to the player while touching it (not in the original:
/// every touch took 1).
struct ContactDamageComponent
{
    SECS_COMPONENT(ContactDamageComponent)
    float damage = 0.f;
};

struct BulletComponent
{
    SECS_COMPONENT(BulletComponent)
    float power = 0.f;
    /// Goes on through the enemies it hits (no gun sets it).
    bool trespassingEnabled = false;
    /// Hit an enemy and is being removed: hits nothing else.
    bool spent = false;
};

struct CountdownDestructionComponent
{
    SECS_COMPONENT(CountdownDestructionComponent)
    float timeToLive = 0.f;
};

struct SineMovementComponent
{
    SECS_COMPONENT(SineMovementComponent)
    float timer = 0.f;
    /// Meters.
    float baseY = 0.f;
};

struct AIWalkComponent
{
    SECS_COMPONENT(AIWalkComponent)
    bool walkingLeft = false;
    /// m/s.
    float walkingSpeed = 2.f;
};

struct PickupItemComponent
{
    SECS_COMPONENT(PickupItemComponent)
    PickupType pickupType = PickupType::Heal;
    /// The slot of the generated world it was made from (marked collected when picked).
    PickupEntry* pickupEntry = nullptr;
};

struct PickupEffectComponent
{
    SECS_COMPONENT(PickupEffectComponent)
    /// Pickup entities touched in the last movement step (PICKUP x PLAYERLOGIC), handled by
    /// PickupSystem in the next update.
    std::vector<secs::Entity> pickupsCollectedLastFrame;
};

}
