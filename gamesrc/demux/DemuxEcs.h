#pragma once

#include "demux/core/Notifications.h"

#include <secs/secs.h>

#include <memory>
#include <utility>

class GravitySystem;
class MovementSystem;

namespace Demux {

class DemuxAssets;
class DemuxFactory;
class RoomCollision;
class SpriteSyncSystem;
class TileCollisionSystem;
class TriggerSystem;
class WallContactSystem;

/// The ECS of the game: a plain secs::Engine with the ported Demux systems (the GameWorld system
/// list), in the original order, followed by the movement of the platformer games (the platformer
/// plugin's gravity and movement systems, as enerjim and jojo use them, and TileCollisionSystem,
/// its tile collision system with player and enemy walls) where the original stepped Box2D. Also owns the entity factory (bullets are made by a system) and the
/// notification line (set by pickups).
class DemuxECS
{
public:
    explicit DemuxECS(const DemuxAssets& assets);
    ~DemuxECS();

    secs::Engine& GetEngine();
    const secs::Engine& GetEngine() const;

    DemuxFactory& GetFactory();

    Notifications& GetNotifications();

    /// Walls entities move against; null: none (nothing is moved then).
    void SetRoomCollision(RoomCollision* collision);

    /// One frame: the logic systems (gw.step), removal of the entities they killed (the original
    /// cleanupEntities: removed entities never reach the physics step), one movement step where
    /// the original stepped Box2D (gravity, velocity, tile collision, wall contacts, then the
    /// triggers report their contacts), then the sprites take the positions (the draw).
    void Step(double deltaSeconds);

    /// The triggers, for the debug overlay.
    const TriggerSystem& GetTriggers() const;

    /// Removes every entity now (GameWorld.clear), with their scene nodes and trigger bodies.
    void Clear();

private:
    // A system DemuxECS steps itself, outside secs::Engine::Step.
    template <typename T, typename... Args>
    std::shared_ptr<T> PushManualSystem(Args&&... args)
    {
        auto system = std::make_shared<T>(std::forward<Args>(args)...);
        system->SetStepConfiguration(false, false);
        m_engine.PushSystem(system);
        return system;
    }

    secs::Engine m_engine;
    Notifications m_notifications;
    std::unique_ptr<DemuxFactory> m_factory;
    bool m_hasRoomCollision = false;

    std::shared_ptr<::GravitySystem> m_gravity;
    std::shared_ptr<::MovementSystem> m_movement;
    std::shared_ptr<TileCollisionSystem> m_tileCollision;
    std::shared_ptr<WallContactSystem> m_wallContacts;
    std::shared_ptr<TriggerSystem> m_triggers;
    std::shared_ptr<SpriteSyncSystem> m_spriteSync;
};

}
