#pragma once

#include "demux/ecs/Components.h"

#include <hadron/hadron.h>
#include <secs/secs.h>

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Demux {

/// The overlap half of the original physics: the sensor fixtures of its Box2D bodies and the
/// begin-contact callbacks of its PhysicsSystem that were not about walls.
///
/// Works like the platformer plugin's HadronCollisionSystem: the factory makes the hadron body of
/// a HadronCollisionComponent, with the original's CollisionLayers category / mask as its filter;
/// this system registers it, owns it from then on (deleted with the entity) and keeps it at the
/// entity's TransformComponent position plus the component's offset. ResolveContacts() then runs
/// one hadron update and, for every pair that started to overlap, the handler chosen by the
/// categories of the two bodies, as the original chose its callbacks:
///
///   PLAYERLOGIC x LINK        the player's gotoRoom is set to the door's link (the room changes on
///                             the next update, as the original changed it after the frame)
///   PICKUP x PLAYERLOGIC      the pickup joins the player's pickupsCollectedLastFrame; also on
///                             every update the two keep overlapping, for the pickups PickupSystem
///                             leaves (a heal at full health)
///   ENEMYLOGIC x ENEMYLIMIT   a walking enemy turns around
///   PLAYERLOGIC x ENEMYLOGIC  the player takes the enemy's contact damage; also on every update
///                             the two keep overlapping (PainSystem drops it while the player is
///                             invulnerable), so staying on an enemy hurts again. The original took
///                             1 HP once per touch.
///   PLBULLETS x ENEMYLOGIC    the enemy takes the bullet's power and the bullet is removed (unless
///                             trespassing). The original had no callback: bullets hurt nothing.
///
/// Handlers set fields, as in the original, and only remove bullets (deferred: every recorded body
/// keeps its owner until ResolveContacts returns). End-contact callbacks of the original did
/// nothing for these pairs, so overlaps that end are not reported. (The plugin's own
/// HadronCollisionSystem is not used: it only knows its doors.)
///
/// Not run by secs::Engine::Step: DemuxEcs steps it after the movement step, where Box2D reported
/// its contacts.
class TriggerSystem : public secs::TypedEntitySystem<HadronCollisionComponent, TransformComponent>
{
public:
    SECS_SYSTEM(TriggerSystem)

    TriggerSystem();
    ~TriggerSystem() override;

    TriggerSystem(const TriggerSystem&) = delete;
    TriggerSystem& operator=(const TriggerSystem&) = delete;

    void Process(double delta, const secs::Entity& e, HadronCollisionComponent& hcc, TransformComponent& tc) override;
    void OnEntityAdded(const secs::Entity& e) override;
    void OnEntityRemoved(const secs::Entity& e) override;

    /// After Step(): finds the pairs that started or kept overlapping and runs their handlers.
    void ResolveContacts();

    /// Visits the box of every trigger, room pixels (x, y the bottom-left corner), and its category.
    void VisitTriggers(const std::function<void(float x, float y, float w, float h, uint32_t category)>& visitor) const;

private:
    using BodyPair = std::pair<const hadron::Body*, const hadron::Body*>;

    // Records the pairs hadron reports as starting, and as still, overlapping during one update.
    class ContactRecorder : public hadron::ICollisionListener
    {
    public:
        void OnCollisionEnter(hadron::Body& b1, hadron::Body& b2, hadron::CollisionResult cr) override;
        void OnCollisionStay(hadron::Body& b1, hadron::Body& b2) override;

        void Clear();

        std::vector<BodyPair> entered;
        std::vector<BodyPair> staying;
    };

    void OnContact(const hadron::Body& a, const hadron::Body& b, bool started);
    void OnPlayerEntersLink(const secs::Entity& player, const secs::Entity& link);
    void OnPickupTouchesPlayer(const secs::Entity& pickup, const secs::Entity& player);
    void OnEnemyEntersLimit(const secs::Entity& enemy);
    void OnPlayerTouchesEnemy(const secs::Entity& player, const secs::Entity& enemy);
    void OnBulletHitsEnemy(const secs::Entity& bullet, const secs::Entity& enemy);

    hadron::collision::World m_world;
    ContactRecorder m_recorder;
    std::unordered_map<const hadron::Body*, secs::Entity> m_owners;
};

}
