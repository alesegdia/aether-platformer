#include "DemuxEcs.h"
#include "DemuxFactory.h"

#include "demux/ecs/systems/AIWalkingSystem.h"
#include "demux/ecs/systems/AnimationSystem.h"
#include "demux/ecs/systems/AttackTriggeringSystem.h"
#include "demux/ecs/systems/CountdownDestructionSystem.h"
#include "demux/ecs/systems/DashingSystem.h"
#include "demux/ecs/systems/FlipSystem.h"
#include "demux/ecs/systems/GaugeSystem.h"
#include "demux/ecs/systems/HumanControllerSystem.h"
#include "demux/ecs/systems/MovementSystem.h"
#include "demux/ecs/systems/PainSystem.h"
#include "demux/ecs/systems/PickupSystem.h"
#include "demux/ecs/systems/ShootingSystem.h"
#include "demux/ecs/systems/SineMovementSystem.h"
#include "demux/ecs/systems/SpriteSyncSystem.h"
#include "demux/ecs/systems/TileCollisionSystem.h"
#include "demux/ecs/systems/TriggerSystem.h"
#include "demux/ecs/systems/WallContactSystem.h"

#include "aether/plugin/platformer/ecs/system/GravitySystem.h"
#include "aether/plugin/platformer/ecs/system/MovementSystem.h"

namespace Demux {

DemuxECS::DemuxECS(const DemuxAssets& assets)
    : m_factory(std::make_unique<DemuxFactory>(m_engine, assets))
{
    // GameWorld's system list, in its order (all priority 0: secs keeps push order).
    m_engine.CreateSystem<HumanControllerSystem>(assets);
    m_engine.CreateSystem<AttackTriggeringSystem>();
    m_engine.CreateSystem<GaugeSystem>();
    m_engine.CreateSystem<ShootingSystem>(*m_factory);
    m_engine.CreateSystem<AnimationSystem>();
    m_engine.CreateSystem<DashingSystem>();
    m_engine.CreateSystem<MovementSystem>();
    m_engine.CreateSystem<CountdownDestructionSystem>();
    m_engine.CreateSystem<PainSystem>();
    m_engine.CreateSystem<AIWalkingSystem>();
    // PhysicsSystem: empty process(); its contact callbacks are in WallContactSystem and TriggerSystem.
    // UpdatePhysicsSystem: copied the body position to the drawn one; SpriteSyncSystem draws the AABB.
    m_engine.CreateSystem<SineMovementSystem>();
    m_engine.CreateSystem<PickupSystem>(m_notifications);
    m_engine.CreateSystem<FlipSystem>();

    // physics.step: the platformer plugin's movement, then Demux's contacts. Stepped in Step().
    m_gravity = PushManualSystem<::GravitySystem>();
    m_movement = PushManualSystem<::MovementSystem>();
    m_tileCollision = PushManualSystem<TileCollisionSystem>();
    m_wallContacts = PushManualSystem<WallContactSystem>();
    m_triggers = PushManualSystem<TriggerSystem>();

    // The draw.
    m_spriteSync = PushManualSystem<SpriteSyncSystem>();
}

DemuxECS::~DemuxECS() = default;

secs::Engine& DemuxECS::GetEngine()
{
    return m_engine;
}

const secs::Engine& DemuxECS::GetEngine() const
{
    return m_engine;
}

DemuxFactory& DemuxECS::GetFactory()
{
    return *m_factory;
}

Notifications& DemuxECS::GetNotifications()
{
    return m_notifications;
}

void DemuxECS::SetRoomCollision(RoomCollision* collision)
{
    m_hasRoomCollision = collision != nullptr;
    m_tileCollision->SetRoomCollision(collision);
    m_wallContacts->SetRoomCollision(collision);
}

void DemuxECS::Step(double deltaSeconds)
{
    m_engine.Step(deltaSeconds);
    m_engine.GetEntityProcessor().ForceApplyChanges();

    // The plugin's systems count in updates, not seconds (velocities are pixels per update).
    if (m_hasRoomCollision)
    {
        m_gravity->Step(deltaSeconds);
        m_movement->Step(deltaSeconds);
        m_tileCollision->Step(deltaSeconds);
        m_wallContacts->Step(deltaSeconds);
    }
    m_triggers->Step(deltaSeconds);
    m_triggers->ResolveContacts();
    // Bullets that hit an enemy go before the draw.
    m_engine.GetEntityProcessor().ForceApplyChanges();

    m_spriteSync->Step(deltaSeconds);
}

const TriggerSystem& DemuxECS::GetTriggers() const
{
    return *m_triggers;
}

void DemuxECS::Clear()
{
    auto& processor = m_engine.GetEntityProcessor();
    m_engine.Visit([&processor](const secs::Entity& e) {
        processor.RemoveEntity(e);
    });
    processor.ForceApplyChanges();
}

}
