#include "DemuxFactory.h"

#include "demux/assets/DemuxAssets.h"
#include "demux/assets/RoomCatalog.h"
#include "demux/core/GameConfig.h"
#include "demux/core/Pickups.h"
#include "demux/core/Tuning.h"
#include "demux/physics/CollisionLayers.h"
#include "demux/worldgen/RoomLinks.h"

#include <aether/aether.h>

#include <cmath>
#include <cstddef>

namespace Demux {

namespace {

// Size of the player and door sprite frames.
const glm::fvec2 kSpriteSizePx{ 16.f, 16.f };
// Frame sizes of the slime sheet, the pickups sheet and bala.png.
const glm::fvec2 kSlimeSpriteSizePx{ 16.f, 7.f };
const glm::fvec2 kPickupSpriteSizePx{ 7.f, 7.f };
const glm::fvec2 kBulletSpriteSizePx{ 4.f, 3.f };

// Depth between sprites made one after the other.
constexpr float kSpriteZStep = 0.01f;

// The player's LOGIC fixture: setAsBox(0.15, 0.36), a 0.30 x 0.72 m box on the body center.
const glm::fvec2 kPlayerLogicSizePx{ 0.30f * config::kMetersToPixels, 0.72f * config::kMetersToPixels };

// Physics.createEnemyBody: a 4 px circle, the same for the solid and the LOGIC fixture.
constexpr int kSlimeRadiusPx = 4;

// createBulletBody(x, y, w / 4, h / 4): a circle of radius w / 4 px; every bullet was 5 px wide.
constexpr float kBulletRadiusPx = 5.f / 4.f;

// createPickupBody(..., 2): a 2 px circle, a quarter meter in from the slot's corner.
constexpr float kPickupRadiusPx = 2.f;
constexpr float kPickupSlotToCenterMeters = 0.25f;

// A trigger box of the given size, centered on the point offset from the entity position, owned
// by the TriggerSystem once the entity is added (as the platformer plugin's factories do it).
void SetTrigger(HadronCollisionComponent& hcc, const TransformComponent& tc, glm::fvec2 centerOffset, glm::fvec2 size,
    uint32_t category, uint32_t mask)
{
    hcc.offset.Set(centerOffset.x - size.x / 2.f, centerOffset.y - size.y / 2.f);
    hcc.body = new hadron::Body(tc.position.GetX() + hcc.offset.GetX(), tc.position.GetY() + hcc.offset.GetY(), size.x, size.y);
    hcc.body->SetFilter(category, mask);
}

// GameWorld.configAlive, plus how the entity reacts to hits (port's combat).
HealthComponent& ConfigAlive(secs::EntityProcessor& processor, const secs::Entity& e, float hp, float invulnerabilityTime, float blinkTime)
{
    auto& pc = processor.AddComponent<PainComponent>(e);
    pc.invulnerabilityTime = invulnerabilityTime;
    pc.blinkTime = blinkTime;
    auto& hc = processor.AddComponent<HealthComponent>(e);
    hc.maxHP = hp;
    hc.currentHP = hp;
    return hc;
}

// The platformer plugin's GravitySystem works in pixels per update: the speed lost every update
// (about 0.044 px for the original's 10 m/s^2) and the falling speed cap.
GravityConfig MakeGravityConfig()
{
    const PhysicsTuning& physics = Tuning::Get().physics;
    const float perTickSquared = config::kUpdatesPerSecond * config::kUpdatesPerSecond;
    return GravityConfig{ physics.gravity * config::kMetersToPixels / perTickSquared, config::ToPixelsPerTick(physics.maxFallSpeed) };
}

// Vector2.angle(): degrees counterclockwise from +x, in [0, 360).
float AngleDegrees(glm::fvec2 v)
{
    float angle = float(std::atan2(double(v.y), double(v.x))) * (180.f / 3.1415927f);
    if (angle < 0.f)
    {
        angle += 360.f;
    }
    return angle;
}

}

DemuxFactory::DemuxFactory(secs::Engine& world, const DemuxAssets& assets)
    : m_world(world)
    , m_assets(assets)
{
}

void DemuxFactory::ResetDrawOrder()
{
    m_spritesMade = 0;
}

float DemuxFactory::NextSpriteZ()
{
    return config::kEntityZ + float(m_spritesMade++) * kSpriteZStep;
}

void DemuxFactory::SetSprite(GraphicsComponent& gc, aether::render::TextureRegion* region, glm::fvec2 size, float z)
{
    gc.drawElement = region;
    gc.size = size;
    gc.sprite = aether::GEngine->CreateSpriteNode(size);
    gc.sprite->SetTextureRegion(region);
    gc.shownRegion = region;
    gc.z = z;
}

rzml::Recti DemuxFactory::GetPlayerRectAt(int x, int y)
{
    return rzml::Recti(x - config::kPlayerMoverWidthPx / 2, y - config::kPlayerMoverHeightPx / 2,
        config::kPlayerMoverWidthPx, config::kPlayerMoverHeightPx);
}

rzml::Recti DemuxFactory::GetSlimeRectAt(int x, int y)
{
    return rzml::Recti(x - kSlimeRadiusPx, y - kSlimeRadiusPx, 2 * kSlimeRadiusPx, 2 * kSlimeRadiusPx);
}

secs::Entity DemuxFactory::MakePlayer(int x, int y, const PlayerState& state)
{
    auto& processor = m_world.GetEntityProcessor();
    const secs::Entity player = processor.AddEntity();

    // createPlayerBody(x, y): the body is the platformer set of components, as enerjim's
    // addBasicTilemapEntity makes it. The transform is the bottom-left corner of the AABB.
    const rzml::Recti rect = GetPlayerRectAt(x, y);
    auto& tc = processor.AddComponent<TransformComponent>(player);
    tc.position.Set(float(rect.GetX()), float(rect.GetY()));
    processor.AddComponent<AABBComponent>(player).aabb = rect;
    processor.AddComponent<TilemapCollisionComponent>(player);
    processor.AddComponent<GravityComponent>(player).SetConfig(MakeGravityConfig());

    auto& vc = processor.AddComponent<VelocityComponent>(player);
    if (state.prevlvc.has_value())
    {
        vc.velocity.Set(config::ToPixelsPerTick(state.prevlvc->x), config::ToPixelsPerTick(state.prevlvc->y));
    }

    // The LOGIC fixture, on the center of the body.
    const glm::fvec2 bodyCenter{ float(rect.GetW()) / 2.f, float(rect.GetH()) / 2.f };
    SetTrigger(processor.AddComponent<HadronCollisionComponent>(player), tc, bodyCenter, kPlayerLogicSizePx,
        collision_layers::kCategoryPlayerLogic, collision_layers::kMaskPlayerLogic);

    auto& pc = processor.AddComponent<PhysicsComponent>(player);
    pc.grounded = false;

    auto& gc = processor.AddComponent<GraphicsComponent>(player);
    // Gfx.playerSheet.get(0): the stand frame.
    SetSprite(gc, m_assets.playerStand.GetKeyFrame(0.f, false), kSpriteSizePx, NextSpriteZ());
    gc.hasShadowEffect = true;

    auto& ac = processor.AddComponent<AnimationComponent>(player);
    ac.currentAnim = &m_assets.playerWalk;

    const PlayerTuning& tuning = Tuning::Get().player;

    auto& plc = processor.AddComponent<PlayerComponent>(player);
    if (state.plc.has_value())
    {
        plc = *state.plc;
        plc.gotoRoom = nullptr;
    }
    else
    {
        plc.accumulatedAbilityPoints = tuning.startingAbilityPoints;
    }

    auto& lvc = processor.AddComponent<LinearVelocityComponent>(player);
    lvc.speed = { 0.5f, 0.25f };
    lvc.cap.y = 10.f;
    lvc.doCap[1] = false;
    if (state.prevlvc.has_value())
    {
        lvc.linearVelocity = *state.prevlvc;
    }

    processor.AddComponent<ActiveComponent>(player).isActive = true;
    processor.AddComponent<DashComponent>(player);

    auto& atc = processor.AddComponent<AttackComponent>(player);
    auto& sc = processor.AddComponent<ShootComponent>(player);
    auto& wep = processor.AddComponent<WeaponComponent>(player);
    if (state.ac.has_value() && state.sc.has_value() && state.wc.has_value())
    {
        atc = *state.ac;
        sc = *state.sc;
        wep = *state.wc;
    }
    else
    {
        // Slot i starts with i points in every stat.
        for (std::size_t i = 0; i < wep.weaponModel.size(); ++i)
        {
            const int points = int(i);
            wep.weaponModel[i] = WeaponStats(points, points, points, points).MakeModel();
        }

        // change weapon (attackCooldown was 2 before this)
        atc.attackCooldown = wep.weaponModel[0].rate;
        sc.bulletConfigs = wep.weaponModel[0].bulletEntries;
    }

    auto& gac = processor.AddComponent<GaugeComponent>(player);
    if (state.gc.has_value())
    {
        gac = *state.gc;
    }
    else
    {
        gac.maxGauge = tuning.maxGauge;
        gac.currentGauge = tuning.maxGauge;
        gac.regenRate = tuning.gaugeRegen;
    }

    processor.AddComponent<PickupEffectComponent>(player);

    auto& stc = processor.AddComponent<StaminaComponent>(player);
    if (state.stc.has_value())
    {
        stc = *state.stc;
    }
    else
    {
        stc.max = tuning.maxStamina;
        stc.current = tuning.maxStamina;
        stc.regenRate = tuning.staminaRegen;
    }

    auto& uc = processor.AddComponent<UpgradesComponent>(player);
    if (state.uc.has_value())
    {
        uc = *state.uc;
    }

    // configAlive(player, 100); blinks for as long as it is invulnerable. The original reset the
    // health in every room; the port carries it over (PlayerState).
    auto& hc = ConfigAlive(processor, player, tuning.maxHP, tuning.invulnerabilityTime, tuning.invulnerabilityTime);
    if (state.hc.has_value())
    {
        hc = *state.hc;
    }
    return player;
}

secs::Entity DemuxFactory::MakeSlime(const rzml::Recti& rect, bool walkingLeft)
{
    auto& processor = m_world.GetEntityProcessor();
    const secs::Entity slime = processor.AddEntity();

    processor.AddComponent<PhysicsComponent>(slime).grounded = false;
    processor.AddComponent<LinearVelocityComponent>(slime);

    auto& gc = processor.AddComponent<GraphicsComponent>(slime);
    // Gfx.slimeSheet.get(0)
    SetSprite(gc, m_assets.slimeAnim.GetKeyFrame(0.f, false), kSlimeSpriteSizePx, NextSpriteZ());
    gc.hasShadowEffect = true;

    // createEnemyBody: dynamic, falls, collides with the walls only (MASK_ENEMYPHYSIC = MAP).
    auto& tc = processor.AddComponent<TransformComponent>(slime);
    tc.position.Set(float(rect.GetX()), float(rect.GetY()));
    processor.AddComponent<AABBComponent>(slime).aabb = rect;
    processor.AddComponent<TilemapCollisionComponent>(slime);
    processor.AddComponent<GravityComponent>(slime).SetConfig(MakeGravityConfig());
    processor.AddComponent<VelocityComponent>(slime);

    // Its LOGIC sensor, the same circle.
    const glm::fvec2 bodyCenter{ float(rect.GetW()) / 2.f, float(rect.GetH()) / 2.f };
    SetTrigger(processor.AddComponent<HadronCollisionComponent>(slime), tc, bodyCenter,
        { float(rect.GetW()), float(rect.GetH()) }, collision_layers::kCategoryEnemyLogic, collision_layers::kMaskEnemyLogic);

    processor.AddComponent<AnimationComponent>(slime).currentAnim = &m_assets.slimeAnim;
    const SlimeTuning& tuning = Tuning::Get().slime;

    auto& aiwc = processor.AddComponent<AIWalkComponent>(slime);
    aiwc.walkingLeft = walkingLeft;
    aiwc.walkingSpeed = tuning.walkSpeed;

    // configAlive(slime, 100) in the original, which nothing could hurt.
    ConfigAlive(processor, slime, tuning.maxHP, 0.f, tuning.hitBlinkTime);
    processor.AddComponent<ContactDamageComponent>(slime).damage = tuning.touchDamage;
    return slime;
}

secs::Entity DemuxFactory::MakeEntrance(const troidgen::Link& link, bool locked)
{
    auto& processor = m_world.GetEntityProcessor();
    const secs::Entity entrance = processor.AddEntity();

    // createLinkBody: a static sensor at the door center. Not solid, so no AABB: the transform is
    // the center. (The original first set a meaningless transform, block coordinates * 8 in
    // meters, that UpdatePhysicsSystem replaced with the body position before the first draw.)
    const glm::fvec2 center = GetLinkCenterPx(link);
    auto& tc = processor.AddComponent<TransformComponent>(entrance);
    tc.position.Set(center.x, center.y);

    SetTrigger(processor.AddComponent<HadronCollisionComponent>(entrance), tc, { 0.f, 0.f }, GetLinkSensorSizePx(link.direction),
        collision_layers::kCategoryLink, collision_layers::kMaskLink);

    const int animIndex = GetLinkAnimIndex(link.direction);
    const std::size_t frame = animIndex < 0 ? 0 : std::size_t(animIndex);

    auto& gc = processor.AddComponent<GraphicsComponent>(entrance);
    // Gfx.entranceSheet.get(0) (the first closed frame). flipX stays false, so the door is drawn
    // mirrored, as it was.
    SetSprite(gc, m_assets.entranceClosed[0].GetKeyFrame(0.f, false), kSpriteSizePx, NextSpriteZ());
    gc.offset = GetLinkSpriteOffset(link.direction);

    auto& ac = processor.AddComponent<AnimationComponent>(entrance);
    ac.currentAnim = locked ? &m_assets.entranceClosed[frame] : &m_assets.entranceOpened[frame];

    processor.AddComponent<RoomLinkComponent>(entrance).link = &link;

    return entrance;
}

secs::Entity DemuxFactory::MakeEnemyLimit(const RoomRect& rect)
{
    auto& processor = m_world.GetEntityProcessor();
    const secs::Entity limit = processor.AddEntity();

    // MapBodyBuilder: a static box over the rect. Only enemies' LOGIC sensors met it.
    auto& tc = processor.AddComponent<TransformComponent>(limit);
    tc.position.Set(rect.x, rect.y);
    SetTrigger(processor.AddComponent<HadronCollisionComponent>(limit), tc, { rect.w / 2.f, rect.h / 2.f }, { rect.w, rect.h },
        collision_layers::kCategoryEnemyLimit, collision_layers::kMaskEnemyLimit);

    return limit;
}

secs::Entity DemuxFactory::MakeBullet(glm::fvec2 position, glm::fvec2 velocity, bool player, float destructionTime, float power,
    bool trespassingEnabled, std::optional<float> sineBaseY)
{
    auto& processor = m_world.GetEntityProcessor();
    const secs::Entity bullet = processor.AddEntity();

    auto& bc = processor.AddComponent<BulletComponent>(bullet);
    bc.power = power;
    bc.trespassingEnabled = trespassingEnabled;

    // Bullets are drawn after everything else, never mirrored, pointing where they fly
    // (setTransform with dir.angle()).
    auto& gc = processor.AddComponent<GraphicsComponent>(bullet);
    SetSprite(gc, m_assets.playerBullet, kBulletSpriteSizePx, config::kBulletZ);
    gc.allowFlip = false;
    gc.rotation = AngleDegrees(velocity);

    // A sensor without gravity (createDirectionalBullet): no solid rect, the transform is the center.
    auto& tc = processor.AddComponent<TransformComponent>(bullet);
    tc.position.Set(position.x * config::kMetersToPixels, position.y * config::kMetersToPixels);

    const float diameter = 2.f * kBulletRadiusPx;
    SetTrigger(processor.AddComponent<HadronCollisionComponent>(bullet), tc, { 0.f, 0.f }, { diameter, diameter },
        player ? collision_layers::kCategoryPlayerBullets : collision_layers::kCategoryEnemyBullets,
        player ? collision_layers::kMaskPlayerBullets : collision_layers::kMaskEnemyBullets);

    auto& lvc = processor.AddComponent<LinearVelocityComponent>(bullet);
    lvc.speed = { 0.5f, 0.f };
    lvc.linearVelocity = velocity;

    // body.setLinearVelocity(dir): the bullet moves in the movement step of the update it is made
    // in, before MovementSystem sees it.
    processor.AddComponent<VelocityComponent>(bullet).velocity.Set(config::ToPixelsPerTick(velocity.x), config::ToPixelsPerTick(velocity.y));

    processor.AddComponent<CountdownDestructionComponent>(bullet).timeToLive = destructionTime;

    if (sineBaseY.has_value())
    {
        processor.AddComponent<SineMovementComponent>(bullet).baseY = *sineBaseY;
    }

    return bullet;
}

secs::Entity DemuxFactory::MakePickup(PickupEntry& entry)
{
    auto& processor = m_world.GetEntityProcessor();
    const secs::Entity pickup = processor.AddEntity();

    // createPickupBody(position + 0.25, 2): a sensor without gravity, the transform is its center.
    auto& tc = processor.AddComponent<TransformComponent>(pickup);
    tc.position.Set((entry.position.x + kPickupSlotToCenterMeters) * config::kMetersToPixels,
        (entry.position.y + kPickupSlotToCenterMeters) * config::kMetersToPixels);

    const float diameter = 2.f * kPickupRadiusPx;
    SetTrigger(processor.AddComponent<HadronCollisionComponent>(pickup), tc, { 0.f, 0.f }, { diameter, diameter },
        collision_layers::kCategoryPickup, collision_layers::kMaskPickup);

    const PickupType type = entry.pickupType.value_or(PickupType::Heal);

    auto& gc = processor.AddComponent<GraphicsComponent>(pickup);
    // Gfx.pickupsSheet.get(0) until the animation picks the type's frame.
    SetSprite(gc, m_assets.pickupIcons[0], kPickupSpriteSizePx, NextSpriteZ());

    processor.AddComponent<AnimationComponent>(pickup).currentAnim = &m_assets.GetPickupAnim(type);

    auto& pic = processor.AddComponent<PickupItemComponent>(pickup);
    pic.pickupType = type;
    pic.pickupEntry = &entry;

    return pickup;
}

}
